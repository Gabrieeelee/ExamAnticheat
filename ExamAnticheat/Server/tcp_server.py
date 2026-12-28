import asyncio, json
from pydantic import ValidationError
from messages import BaseMessage, HelloPayload, EventPayload, HeartbeatMessage


MAX_MESSAGE_SIZE = 1024 * 1024  # 1 MB




async def read_data(reader):
    # Leggi la lunghezza del messaggio (4 byte)
    length_bytes = await reader.readexactly(4)
    length = int.from_bytes(length_bytes, byteorder='big')
    if length > MAX_MESSAGE_SIZE or length <= 0:
        raise ValueError(f"Lunghezza non valida: {length} byte")
    # Leggi il messaggio completo e trasformalo in un dizionario
    message_bytes = await reader.readexactly(length)
    message = message_bytes.decode('utf-8')
    return json.loads(message)


async def send_data(writer, message):
    # Converti il dizionario in byte
    message_bytes = json.dumps(message).encode('utf-8')
    length = len(message_bytes)
    writer.write(length.to_bytes(4, byteorder='big') + message_bytes)
    await writer.drain()


async def gestisci_pc(reader, writer):
    print("Connessione stabilita con il PC.")
    try:
        while True: 
            try:
                message = await read_data(reader)
                data = BaseMessage.model_validate(message)  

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

                elif data.message_type == "HEARTBEAT":
                    heartbeat_data = HeartbeatMessage.model_validate(data.payload)
                    print(f"Heartbeat ricevuto: {heartbeat_data}")
                    # TODO: segnare l'ora dell'ultimo heartbeat di questo PC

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

    except ValueError as ve:
        print(f"Chiudo la connessione: {ve}")
    except (asyncio.IncompleteReadError, ConnectionError):
        print("Il PC si è scollegato.")
    finally:
        writer.close()  
        try:
            await writer.wait_closed()
        except ConnectionError:
            pass  # il PC era già caduto


async def main():
    server = await asyncio.start_server(gestisci_pc, "localhost", 9000)
    print("Server in ascolto sulla porta 9000...")
    async with server:
        await server.serve_forever()


if __name__ == "__main__":
    asyncio.run(main())