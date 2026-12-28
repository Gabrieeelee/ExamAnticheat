import asyncio
from tcp_server import read_data, send_data

PC = "PC-02"

HELLO = {"version": 1, "message_type": "HELLO", "payload": {"client_id": PC}}
HEARTBEAT = {"version": 1, "message_type": "HEARTBEAT",
             "payload": {"client_id": PC, "status": "MONITORING"}}
EVENT = {"version": 1, "message_type": "EVENT", "payload": {
    "session_id": "APL-01", "client_id": PC, "event_id": "E-017",
    "timestamp": "2026-06-10T09:15:00Z", "type": "WINDOW_CHANGED",
    "data": {"previous_application": "Code.exe", "application": "chrome.exe"}}}
SBAGLIATO = {"version": 1, "message_type": "HELLO", "payload": {}}   # manca client_id


async def prova(reader, writer, titolo, messaggio, atteso):
    print(f"\n--- {titolo} ---")
    print("PC     ->", messaggio["message_type"], messaggio["payload"])
    await send_data(writer, messaggio)
    if atteso is None:
        print("SERVER -> (nessuna risposta prevista)")
        return True
    risposta = await asyncio.wait_for(read_data(reader), timeout=2)
    print("SERVER ->", risposta["message_type"], risposta["payload"])
    giusto = risposta["message_type"] == atteso
    print("✅ corretto" if giusto else f"❌ mi aspettavo {atteso}")
    return giusto


async def main():
    try:
        reader, writer = await asyncio.open_connection("localhost", 9000)
    except ConnectionRefusedError:
        print("Il server è spento: accendilo con python3 tcp_server.py")
        return
    try:
        esiti = [
            await prova(reader, writer, "1. Il PC si presenta", HELLO, "WELCOME"),
            await prova(reader, writer, "2. Il PC dice che è vivo", HEARTBEAT, None),
            await prova(reader, writer, "3. Lo studente apre Chrome", EVENT, "ACK"),
            await prova(reader, writer, "4. Messaggio sbagliato", SBAGLIATO, "ERROR"),
            await prova(reader, writer, "5. Dopo l'errore funziona ancora", HELLO, "WELCOME"),
        ]
        print("\nTUTTO CORRETTO ✅" if all(esiti) else "\nQualcosa non va ❌")
    except (asyncio.TimeoutError, asyncio.IncompleteReadError, ConnectionError):
        print("❌ il server non ha risposto o ha chiuso la connessione")
    finally:
        writer.close()


asyncio.run(main())