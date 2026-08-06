from __future__ import annotations
from functools import lru_cache
from pydantic import Field
from pydantic_settings import BaseSettings, SettingsConfigDict

class Settings(BaseSettings):
    model_config = SettingsConfigDict(
        env_file=".env",
        env_file_encoding="utf-8",
        case_sensitive=False,
        extra="ignore",
    )

    # --- Server ---
    host: str = Field(default="0.0.0.0", description="Bind address")
    port: int = Field(default=8000, ge=1, le=65535)

    # --- Groq STT ---
    groq_api_key: str = Field(
        default="",
        description="Groq API key (https://console.groq.com/keys)",
    )
    groq_model: str = Field(
        default="whisper-large-v3-turbo",
        description=(
            "Groq Whisper model id. "
            "Options: whisper-large-v3-turbo, whisper-large-v3, distil-whisper-large-v3-en"
        ),
    )
    groq_language: str = Field(
        default="en",
        description=(
            "ISO 639-1 language code (e.g. 'en', 'fr'). Empty string enables "
            "auto-detect."
        ),
    )
    groq_timeout_seconds: float = Field(
        default=30.0,
        ge=1.0,
        le=120.0,
        description="HTTP timeout for Groq transcription requests",
    )

    # --- Audio format (must match ESP32 firmware) ---
    sample_rate: int = Field(default=16000, description="Hz")
    channels: int = Field(default=1, description="1 = mono")
    sample_width_bytes: int = Field(default=2, description="Bytes per sample (2 = int16)")
    max_recording_seconds: int = Field(
        default=30,
        ge=1,
        le=600,
        description="Hard cap on recording length to prevent runaway buffers",
    )

    # --- Silence detection (optional) ---
    silence_threshold: float = Field(
        default=0.0,
        ge=0.0,
        le=1.0,
        description="RMS threshold; 0 disables silence auto-stop",
    )
    silence_duration: float = Field(
        default=1.5,
        ge=0.1,
        le=10.0,
        description="Seconds of silence required to auto-stop",
    )

    # --- Logging ---
    log_level: str = Field(default="INFO")

    @property
    def bytes_per_second(self) -> int:
        return self.sample_rate * self.channels * self.sample_width_bytes

    @property
    def max_buffer_bytes(self) -> int:
        return self.bytes_per_second * self.max_recording_seconds


@lru_cache(maxsize=1)
def get_settings() -> Settings:
    return Settings()