import asyncio, json
from pydantic import ValidationError
from messages import BaseMessage, HelloPayload, EventPayload, HeartbeatMessage, SnapshotPayload
from client_manager import ClientManager
from scoring import calculate_score
from datetime import datetime, timedelta, timezone
from session_manager import SessionManager
from protocol import read_data, send_data, TIMEOUT, MAX_MESSAGE_SIZE
from event_processor import EventProcessor

client_manager = ClientManager() 
session_manager = SessionManager(client_manager)
event_processor = EventProcessor(client_manager=client_manager, session_manager=session_manager)
async def manage_users_agent(reader, writer):
    print("Connessione stabilita con il PC.")
    client_id = None  
    try:
        while True: 
            try:
                message =await asyncio.wait_for(read_data(reader), timeout=TIMEOUT)  
                data = BaseMessage.model_validate(message)  

                if data.message_type == "HELLO":
                    hello_data = HelloPayload.model_validate(data.payload)
                    print(f"HELLO ricevuto dal client {hello_data.client_id}")

                    response = {
                        "version": 1,
                        "message_type": "WELCOME",
                        "payload": {
                            "client_id": hello_data.client_id,
                            "active_session_id": session_manager.get_active().session_id if session_manager.get_active() else None
                        }
                    }
                    client_id = hello_data.client_id
                    client_manager.add(hello_data.client_id, writer)
                    
                    await send_data(writer, response)

                elif data.message_type == "EVENT":
                    event_data = EventPayload.model_validate(data.payload)
                    print(f"Evento ricevuto: {event_data}")
                    # TODO: salvare l'evento nel database prima di mandare ACK
                    response = {
                        "version": 1,
                        "message_type": "ACK",
                        "payload": {
                            "ref_type": "EVENT",
                            "ref_id": event_data.event_id
                        }
                    }

                    if event_data.type=="WINDOW_CHANGED":
                         client_manager.change_app(client_id, event_data.data["application"])
                    event_processor.process(client_id=client_id, event=event_data)
                    await send_data(writer, response)

                elif data.message_type == "HEARTBEAT":
                    heartbeat_data = HeartbeatMessage.model_validate(data.payload)
                    print(f"Heartbeat ricevuto dal client {heartbeat_data.client_id} con status {heartbeat_data.status}")
    

                elif data.message_type == "SNAPSHOT":
                    snapshot_data = SnapshotPayload.model_validate(data.payload)
                    print(f"Snapshot ricevuto: {snapshot_data}")
                    client_manager.update_snapshot(client_id, snapshot_data.active_application, snapshot_data.processes)
                else:
                    print(f"Messaggio non ancora gestito: {data.message_type}")

            except (ValidationError, json.JSONDecodeError, UnicodeDecodeError) as ve:
                print(f"Messaggio non valido: {ve}")
                response = {
                    "version": 1,
                    "message_type": "ERROR",
                    "payload": {"reason": str(ve)}
                }
                await send_data(writer, response)
            
    except asyncio.TimeoutError:
                    print(f"Timeout: il PC {client_id if client_id else 'sconosciuto'} non ha inviato messaggi per troppo tempo.")
    except ValueError as ve:
        print(f"Chiudo la connessione: {ve}")
    except (asyncio.IncompleteReadError, ConnectionError):
         print(f"Connessione chiusa dal PC: {client_id if client_id else 'sconosciuto'}")
    finally:
        if client_id:
            client_manager.disconnect(client_id, writer)
        writer.close()  
        try:
            await writer.wait_closed()
        except ConnectionError:
            pass  # il PC era già caduto


async def main():
    server = await asyncio.start_server(manage_users_agent, "localhost", 9000)
    print("Server in ascolto sulla porta 9000...")
    async with server:
        session_manager.create("APL-01", {"code.exe", "notepad.exe"}, {"discord.exe"})
        print("Hai 10 secondi per collegare i PC...")
        await asyncio.sleep(10)
        await session_manager.start("APL-01", datetime.now(timezone.utc) + timedelta(hours=2))
        print("Prova iniziata")
        await asyncio.sleep(5)
        await session_manager.stop("APL-01")
        print("Prova finita")
        for client in client_manager.clients.values():
            score = calculate_score(client.alerts, datetime.now(timezone.utc))      # ← nuova
            print("SCHEDA", client.client_id, "| app:", client.app, "| alert:", len(client.alerts), "| rischio:", round(score, 1))      # ← cambiata
        await server.serve_forever()


if __name__ == "__main__":
    asyncio.run(main())