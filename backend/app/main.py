from __future__ import annotations
import logging
from contextlib import asynccontextmanager
from typing import AsyncIterator
from fastapi import FastAPI, WebSocket
from .config import Settings, get_settings
from .logging_setup import configure_logging
from .stt import STTService
from .websocket import WebSocketHandler

logger = logging.getLogger(__name__)

@asynccontextmanager
async def lifespan(app: FastAPI) -> AsyncIterator[None]:
    settings: Settings = get_settings()
    configure_logging(settings.log_level)
    stt = STTService(settings)
    try:
        stt.load()
    except Exception:
        logger.exception("Failed to initialise Groq STT client — check GROQ_API_KEY")
        raise

    app.state.settings = settings
    app.state.stt = stt
    logger.info(
        "VoiceOS backend ready on %s:%d (provider=groq, model=%s, sample_rate=%d)",
        settings.host,
        settings.port,
        settings.groq_model,
        settings.sample_rate,
    )
    try:
        yield
    finally:
        logger.info("VoiceOS backend shutting down")


app = FastAPI(
    title="VoiceOS Backend",
    description="Phase 1 — ESP32 voice capture + faster-whisper STT over WebSockets.",
    version="0.1.0",
    lifespan=lifespan,
)


@app.get("/health", tags=["meta"])
async def health() -> dict:
    settings: Settings = app.state.settings
    return {
        "status": "ok",
        "provider": "groq",
        "model": settings.groq_model,
        "sample_rate": settings.sample_rate,
    }


@app.websocket("/ws/stt")
async def stt_endpoint(websocket: WebSocket) -> None:
    settings: Settings = app.state.settings
    stt: STTService = app.state.stt
    await WebSocketHandler(websocket, settings, stt).run()