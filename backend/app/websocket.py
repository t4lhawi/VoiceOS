from __future__ import annotations
import json
import logging
from typing import Optional
from fastapi import WebSocket, WebSocketDisconnect
from .audio import AudioBuffer
from .config import Settings
from .schemas import ServerMessage
from .stt import STTService

logger = logging.getLogger(__name__)

class WebSocketHandler:
    def __init__(self, websocket: WebSocket, settings: Settings, stt: STTService) -> None:
        self.ws = websocket
        self.settings = settings
        self.stt = stt

    # ------------------------------------------------------------------
    # Public entry point
    # ------------------------------------------------------------------
    async def run(self) -> None:
        await self.ws.accept()
        client = self.ws.client
        logger.info("WebSocket connected from %s", client)

        buffer = AudioBuffer(
            sample_rate=self.settings.sample_rate,
            channels=self.settings.channels,
            sample_width_bytes=self.settings.sample_width_bytes,
            max_bytes=self.settings.max_buffer_bytes,
            silence_threshold=self.settings.silence_threshold,
            silence_duration=self.settings.silence_duration,
        )

        try:
            await self._send(ServerMessage(type="ready", text="ready"))
            await self._receive_loop(buffer)
        except WebSocketDisconnect:
            logger.info("Client disconnected (endpoint=%s)", client)
        except Exception:
            logger.exception("Unhandled error in WebSocket session")
            try:
                await self._send(
                    ServerMessage(type="error", text="internal server error")
                )
            except Exception:
                pass
        finally:
            if not buffer.is_empty():
                logger.info(
                    "Auto-transcribing buffered audio after disconnect (%.2fs)",
                    buffer.duration_seconds(),
                )
                await self._transcribe_and_reply(buffer)

    # ------------------------------------------------------------------
    # Receive loop
    # ------------------------------------------------------------------
    async def _receive_loop(self, buffer: AudioBuffer) -> None:
        explicit_stop = False
        auto_stopped = False

        while not (explicit_stop or auto_stopped):
            message = await self.ws.receive()

            if message.get("type") == "websocket.disconnect":
                break

            if "bytes" in message and message["bytes"] is not None:
                chunk: bytes = message["bytes"]
                try:
                    buffer.append(chunk)
                except ValueError as exc:
                    await self._send(
                        ServerMessage(type="error", text=f"buffer overflow: {exc}")
                    )
                    return

                if buffer.should_auto_stop(chunk):
                    logger.info("Silence threshold reached — auto-stopping")
                    auto_stopped = True
                    break
                continue

            if "text" in message and message["text"] is not None:
                text = message["text"].strip()
                if not text:
                    continue
                try:
                    payload = json.loads(text)
                except json.JSONDecodeError:
                    logger.warning("Ignoring non-JSON text frame: %r", text[:64])
                    continue

                kind = (payload.get("type") or "").lower()
                if kind == "stop":
                    explicit_stop = True
                    break
                if kind == "ping":
                    await self._send(ServerMessage(type="info", text="pong"))
                    continue
                logger.warning("Ignoring unknown control frame: %r", payload)

        if buffer.is_empty():
            await self._send(
                ServerMessage(type="info", text="no audio received")
            )
            return

        await self._transcribe_and_reply(buffer)

    # ------------------------------------------------------------------
    # Transcription
    # ------------------------------------------------------------------
    async def _transcribe_and_reply(self, buffer: AudioBuffer) -> None:
        duration = buffer.duration_seconds()
        logger.info("Transcribing %.2fs of audio…", duration)

        try:
            text = await self.stt.transcribe(buffer)
        except Exception as exc:
            logger.exception("Transcription failed")
            await self._send(
                ServerMessage(type="error", text=f"transcription failed: {exc}")
            )
            return

        text = text.strip()
        if not text:
            await self._send(
                ServerMessage(type="info", text="(no speech detected)")
            )
            return

        logger.info("Transcript: %r", text)
        await self._send(ServerMessage(type="transcript", text=text))

    # ------------------------------------------------------------------
    # Helpers
    # ------------------------------------------------------------------
    async def _send(self, msg: ServerMessage) -> None:
        try:
            await self.ws.send_text(msg.model_dump_json())
        except Exception:
            logger.debug("Failed to send message (client likely gone)")