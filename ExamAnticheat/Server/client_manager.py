import asyncio
from dataclasses import dataclass, field
from datetime import datetime

@dataclass
class ClientState:
    client_id: str
    connected: bool = True
    app: str | None = None
    writer: asyncio.StreamWriter | None = None
    processes: dict[int, dict] = field(default_factory=dict)
    alerts: list[dict] = field(default_factory=list)
    events: list[dict] = field(default_factory=list)

class ClientManager:
    def __init__(self):
        self.clients = {}

    def add(self, client_id: str, writer):
        if client_id not in self.clients:
            self.clients[client_id] = ClientState(client_id, writer=writer)
        else:
            self.clients[client_id].connected = True
            self.clients[client_id].writer = writer
        return self.clients[client_id]

    def change_app(self, client_id: str, app: str):
        if client_id in self.clients:
            self.clients[client_id].app = app

    def disconnect(self, client_id: str, writer):
        client = self.clients.get(client_id)
        if client and client.writer == writer:
            client.connected = False

    def get(self, client_id: str):
        return self.clients.get(client_id, None)

    def update_heartbeat(self, client_id: str):
        client = self.clients.get(client_id)
        if client:
            client.last_heartbeat = datetime.now()

    def update_snapshot(self, client_id, app, proccess):
        client = self.clients.get(client_id)
        if client:
            client.app = app
            client.processes = proccess

if __name__ == "__main__":
    manager = ClientManager()
    manager.add("PC-01")
    manager.add("PC-02")
    manager.change_app("PC-02", "chrome.exe")
    print(manager.clients["PC-01"])
    print(manager.clients["PC-02"])