from dataclasses import dataclass
from datetime import datetime

@dataclass
class Alert:
    client_id: str
    event_id: str
    rule: str
    motivo: str
    gravita: int
    points: int
    time: datetime

class ForbiddenApplicationRule:

    def evaluate(self, event, client, session):
        if event.type == "WINDOW_CHANGED":
            app = event.data.get("application")
            if app.lower() in session.blacklist:
                return Alert(
                    client_id=client.client_id,
                    event_id=event.event_id,
                    rule="ForbiddenApplicationRule",
                    motivo=f"L'applicazione {app} è vietata",
                    gravita=5,
                    points=10,
                    time=datetime.now()
                )