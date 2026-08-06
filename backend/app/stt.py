from __future__ import annotations
import io
import logging
from typing import Optional
from groq import AsyncGroq
from .audio import AudioBuffer
from .config import Settings

logger = logging.getLogger(__name__)

class STTService:
    def __init__(self, settings: Settings) -> None:
        self._settings = settings
        self._client: Optional[AsyncGroq] = None

    def load(self) -> None:
        if not self._settings.groq_api_key:
            raise RuntimeError(
                "GROQ_API_KEY is not set — copy .env.example to .env and "
                "add your key from https://console.groq.com/keys"
            )
        # Construct the client once so connection issues surface at boot.
        self._client = AsyncGroq(
            api_key=self._settings.groq_api_key,
            timeout=self._settings.groq_timeout_seconds,
        )
        logger.info(
            "Groq STT ready (model=%s, language=%s)",
            self._settings.groq_model,
            self._settings.groq_language or "auto",
        )

    def _require_client(self) -> AsyncGroq:
        if self._client is None:
            self.load()
        assert self._client is not None
        return self._client

    async def transcribe(self, buffer: AudioBuffer) -> str:
        if buffer.is_empty():
            return ""

        client = self._require_client()
        wav_bytes = buffer.to_wav_bytes()
        duration = buffer.duration_seconds()
        logger.info(
            "Uploading %.2fs of audio to Groq (%d bytes, model=%s)",
            duration,
            len(wav_bytes),
            self._settings.groq_model,
        )
        
        file_tuple = ("audio.wav", io.BytesIO(wav_bytes), "audio/wav")

        kwargs: dict = {
            "model": self._settings.groq_model,
            "file": file_tuple,
            "response_format": "json",
        }
        language = self._settings.groq_language
        if language:
            kwargs["language"] = language

        response = await client.audio.transcriptions.create(**kwargs)
        text = (getattr(response, "text", "") or "").strip()
        return text