from __future__ import annotations
import logging
from dataclasses import dataclass, field
from typing import Optional
import numpy as np

logger = logging.getLogger(__name__)

@dataclass
class AudioBuffer:
    sample_rate: int
    channels: int
    sample_width_bytes: int
    max_bytes: int
    silence_threshold: float = 0.0
    silence_duration: float = 1.5

    _chunks: list[bytes] = field(default_factory=list)
    _size: int = 0
    _silence_start: Optional[int] = None  # sample index where silence began

    # ------------------------------------------------------------------
    # Core API
    # ------------------------------------------------------------------
    def append(self, chunk: bytes) -> None:
        if self._size + len(chunk) > self.max_bytes:
            raise ValueError(
                f"Audio buffer would exceed max size of {self.max_bytes} bytes"
            )
        self._chunks.append(chunk)
        self._size += len(chunk)

    def is_empty(self) -> bool:
        return self._size == 0

    def get_bytes(self) -> bytes:
        return b"".join(self._chunks)

    def get_numpy(self) -> np.ndarray:
        if self.sample_width_bytes != 2:
            raise ValueError(
                f"Only int16 PCM supported, got sample_width={self.sample_width_bytes}"
            )
        raw = self.get_bytes()
        if not raw:
            return np.zeros(0, dtype=np.float32)
        # Ensure full frames so we don't mis-interpret tail padding.
        frame_size = self.channels * self.sample_width_bytes
        if len(raw) % frame_size != 0:
            raw = raw[: len(raw) - (len(raw) % frame_size)]
        samples = np.frombuffer(raw, dtype=np.int16)
        if self.channels > 1:
            # Average down to mono (firmware sends mono by default).
            samples = samples.reshape(-1, self.channels).mean(axis=1)
        return samples.astype(np.float32) / 32768.0

    def duration_seconds(self) -> float:
        frame_size = self.channels * self.sample_width_bytes
        if frame_size == 0:
            return 0.0
        return self._size / (self.sample_rate * frame_size)

    def to_wav_bytes(self) -> bytes:
        import struct

        pcm = self.get_bytes()
        byte_rate = self.sample_rate * self.channels * self.sample_width_bytes
        block_align = self.channels * self.sample_width_bytes
        bits_per_sample = self.sample_width_bytes * 8
        data_size = len(pcm)

        # fmt chunk
        fmt = struct.pack(
            "<4sIHHIIHH",
            b"fmt ",
            16,                # chunk size
            1,                 # audio format = PCM
            self.channels,
            self.sample_rate,
            byte_rate,
            block_align,
            bits_per_sample,
        )
        # data chunk
        data = struct.pack("<4sI", b"data", data_size) + pcm
        # RIFF header
        riff = struct.pack("<4sI4s", b"RIFF", 36 + data_size, b"WAVE")
        return riff + fmt + data

    def reset(self) -> None:
        self._chunks.clear()
        self._size = 0
        self._silence_start = None

    # ------------------------------------------------------------------
    # Silence detection
    # ------------------------------------------------------------------
    def should_auto_stop(self, chunk: bytes) -> bool:
        if self.silence_threshold <= 0.0 or not chunk:
            return False

        samples = self._chunk_to_samples(chunk)
        if samples.size == 0:
            return False

        rms = float(np.sqrt(np.mean(samples ** 2)))
        if rms < self.silence_threshold:
            if self._silence_start is None:
                self._silence_start = self._current_sample_index(samples)
            else:
                elapsed = (
                    self._current_sample_index(samples) - self._silence_start
                ) / self.sample_rate
                if elapsed >= self.silence_duration:
                    return True
        else:
            self._silence_start = None
        return False

    # ------------------------------------------------------------------
    # Internals
    # ------------------------------------------------------------------
    def _chunk_to_samples(self, chunk: bytes) -> np.ndarray:
        frame_size = self.channels * self.sample_width_bytes
        if self.sample_width_bytes != 2 or frame_size == 0:
            return np.zeros(0, dtype=np.float32)
        usable = chunk[: len(chunk) - (len(chunk) % frame_size)]
        if not usable:
            return np.zeros(0, dtype=np.float32)
        return np.frombuffer(usable, dtype=np.int16).astype(np.float32) / 32768.0

    def _current_sample_index(self, samples: np.ndarray) -> int:
        return self._size // (self.channels * self.sample_width_bytes)