from rules import ForbiddenApplicationRule, ForbiddenProcessRule, FrequentingWindowChangeRule, RepeatedShortcutRule

class EventProcessor:
    def __init__(self, client_manager, session_manager):
        self.client_manager = client_manager
        self.session_manager = session_manager
        self.rules = [ForbiddenApplicationRule(), ForbiddenProcessRule(), FrequentingWindowChangeRule(), RepeatedShortcutRule()]

    def process(self, client_id, event):
        client = self.client_manager.get(client_id)
        if not client:
            print(f"[EventProcessor] Client {client_id} non trovato")
            return

        session = self.session_manager.get_active()
        if not session:
            print(f"[EventProcessor] Nessuna sessione attiva per il client {client_id}")
            return

        print(f"Processo evento {event.event_id} per client {client_id} nella sessione {event.session_id}")
        client.events.append(event)
        for rule in self.rules:
            sv = rule.evaluate(event, client, session)
            if sv:
                client.alerts.append(sv)
                print(f"[EventProcessor] Alert generato: {sv.motivo} per client {client_id}")

