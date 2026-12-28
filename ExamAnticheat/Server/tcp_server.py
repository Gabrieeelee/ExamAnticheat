import asyncio, json
from ExamAnticheat.Server.session_manager import SessionManager
from pydantic import ValidationError
from messages import BaseMessage, HelloPayload, EventPayload, HeartbeatMessage
from client_manager import ClientManager
from datetime import datetime, timedelta, timezone
from protocol import read_data, send_data, TIMEOUT, MAX_MESSAGE_SIZE

client_manager = ClientManager() 
session_manager = SessionManager(client_manager) 
async def manage_users_agent(reader, writer):
    print("Connessione stabilita con il PC.")
    client_id = None  
    try:
        while True: 
            try:
                message =await asyncio.wait_for(read_data(reader), timeout=TIMEOUT)  
                data = BaseMessage.model_validate(message)  
                if len(json.dumps(message).encode('utf-8')) > MAX_MESSAGE_SIZE or len(json.dumps(message).encode('utf-8')) <= 0:
                    raise ValueError(f"Messaggio troppo grande: {len(json.dumps(message).encode('utf-8'))} byte")

                if data.message_type == "HELLO":
                    hello_data = HelloPayload.model_validate(data.payload)
                    print(f"HELLO ricevuto dal client {hello_data.client_id}")

                    response = {
                        "version": 1,
                        "message_type": "WELCOME",
                        "payload": {
                            "client_id": hello_data.client_id,
                            "active_session_id": None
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
                    await send_data(writer, response)

                elif data.message_type == "STOP_SESSION":
                    print(f"STOP_SESSION ricevuto: {data.payload}")
                    session_id = data.payload.get("session_id")
                    if session_id:
                        session_manager.stop_session(session_id)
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
        await server.serve_forever()


if __name__ == "__main__":
    asyncio.run(main())