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
            if event.type != "WINDOW_CHANGED":
                return None
            app = event.data.get("application")
            if not app or app.lower() in session.whitelist:
                return None
            return Alert(                            
                client_id=client.client_id,
                event_id=event.event_id,
                rule="ForbiddenApplicationRule",
                motivo=f"L'applicazione {app} non è permessa",
                gravita="HIGH",
                points=30,
                time=event.timestamp
            )

class ForbiddenProcessRule:
     def evaluate(self, event, client, session):
          if event.type != "PROCESS_STARTED":
               return None
          app = event.data.get("application")
          if not app or app.lower() not in session.blacklist:
               return None
          return Alert(
               client_id=client.client_id,
                event_id=event.event_id,
                rule="ForbiddenProcessRule",
                motivo=f"L'applicazione {app} non è permessa",
                gravita="HIGH",
                points=30,
                time=event.timestamp
          )

class FrequentingWindowChangeRule:
    def evaluate(self, event, client, session):
        if event.type != "WINDOW_CHANGED":
            return None

        changed = 0
        for old_event in client.events:
            seconds = (event.timestamp - old_event.timestamp).total_seconds()
            if old_event.type == "WINDOW_CHANGED" and 0 <= seconds <= 60:
                changed += 1

        if changed <= 5:
            return None
        return Alert(
            client_id=client.client_id,
            event_id=event.event_id,
            rule="FrequentingWindowChangeRule",
            motivo=f"{client.client_id} ha fatto {changed} cambi di finestra in 60 secondi",
            gravita="MEDIUM",
            points=15,
            time=event.timestamp
        )

class RepeatedShortcutRule:
    def evaluate(self, event, client, session):
        if event.type != "SHORTCUT_PRESSED":
            return None
        shortcut = event.data.get("shortcut")
        if not shortcut:
            return None

        ripetizioni = 0
        for oldEvents in client.events:
            secondi = (event.timestamp - oldEvents.timestamp).total_seconds()
            if (oldEvents.type == "SHORTCUT_PRESSED"
                    and oldEvents.data.get("shortcut") == shortcut
                    and secondi <= 30):
                ripetizioni += 1

        if ripetizioni <= 5:
            return None
        return Alert(
            client_id=client.client_id,
            event_id=event.event_id,
            rule="RepeatedShortcutRule",
            motivo=f"Scorciatoia {shortcut} ripetuta {ripetizioni} volte in 30 secondi",
            gravita="LOW",
            points=5,
            time=event.timestamp
        )