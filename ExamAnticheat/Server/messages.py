from typing import Any, Literal
from xmlrpc import client
from pydantic import BaseModel, AwareDatetime

class BaseMessage(BaseModel):
    version: Literal[1]
    message_type: Literal["HELLO", "WELCOME", "START_SESSION", "STOP_SESSION", "SNAPSHOT", "EVENT", "HEARTBEAT", "WARNING", "ACK", "ERROR"]
    payload: dict[str, Any] 

class HelloPayload(BaseModel):
    client_id: str

class EventPayload(BaseModel):
    session_id: str
    client_id: str
    event_id: str 
    timestamp: AwareDatetime
    type: Literal["WINDOW_CHANGED", "PROCESS_STARTED", "PROCESS_STOPPED", "SHORTCUT_PRESSED"]
    data: dict[str, Any] 


class HeartbeatMessage(BaseModel):
    client_id: str
    status: str # TODO dobbiamo poi configurare quali valori può assumere lo status, per ora lo lasciamo libero


class SnapshotPayload(BaseModel):
    session_id: str
    client_id: str
    timestamp: AwareDatetime
    active_application: str
    processes: list[dict[str, Any]]  


if __name__ == "__main__":
    print(EventPayload.model_validate({
        "session_id": "APL-01", "client_id": "PC-02", "event_id": "E-017",
        "timestamp": "2026-06-10T09:15:00Z", "type": "WINDOW_CHANGED",
        "data": {"previous_application": "Code.exe", "application": "chrome.exe"},
    }))
    print(BaseMessage.model_validate({
        "version": "1", "message_type": "HELLO", "payload": {"client_id": "PC-02"},
    }))