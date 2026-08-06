from __future__ import annotations
from typing import Literal
from pydantic import BaseModel, Field

class ServerMessage(BaseModel):
    type: Literal["ready", "transcript", "error", "info"]
    text: str = Field(default="", description="For transcript / error / info payloads")

class ClientControl(BaseModel):
    type: Literal["start", "stop", "ping"] = "ping"
