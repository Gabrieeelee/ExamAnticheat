from dataclasses import dataclass
from datetime import datetime
from protocol import send_data, build_message


@dataclass
class Session:
    session_id: str
    whitelist: set[str]              # app permesse
    blacklist: set[str]              # programmi vietati
    status: str = "CREATED"          # CREATED -> ACTIVE -> STOPPED
    end: datetime | None = None      # quando deve finire la prova


class SessionManager:
    def __init__(self, client_manager):
        self.sessions = {}
        self.client_manager = client_manager    

    def create(self, session_id: str, whitelist: set[str], blacklist: set[str]):
        if session_id in self.sessions:
            raise ValueError(f"Sessione {session_id} già esistente")
        self.sessions[session_id] = Session(session_id, whitelist, blacklist)

    async def start(self, session_id: str, end: datetime):
        session = self._find(session_id)
        if session.status != "CREATED":
            raise ValueError(f"Sessione {session_id} già avviata o chiusa")
        if self.get_active():
            raise ValueError("C'è già una prova in corso")
        session.status = "ACTIVE"
        session.end = end
        await self._send_to_all(build_message("START_SESSION", {
            "session_id": session_id,
            "ends_at": end.isoformat()
        }))

    async def stop(self, session_id: str):
        session = self._find(session_id)
        if session.status != "ACTIVE":
            raise ValueError(f"Sessione {session_id} non è in corso")
        session.status = "STOPPED"
        await self._send_to_all(build_message("STOP_SESSION", {"session_id": session_id}))

    def get(self, session_id: str):
        return self.sessions.get(session_id)

    def get_active(self):
        for session in self.sessions.values():
            if session.status == "ACTIVE":
                return session
        return None

    def _find(self, session_id: str):
        session = self.sessions.get(session_id)
        if not session:
            raise ValueError(f"Sessione {session_id} non trovata")
        return session

    async def _send_to_all(self, message: dict):
        for client in list(self.client_manager.clients.values()):
            if client.connected:
                try:
                    await send_data(client.writer, message)
                except ConnectionError:      # è appena caduto: passo al prossimo
                    print(f"{client.client_id} non raggiungibile")