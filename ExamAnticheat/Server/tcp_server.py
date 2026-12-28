import asyncio, json

async def read_data(reader):
    # Leggi la lunghezza del messaggio (4 byte)
    length_bytes = await reader.readexactly(4)
    length = int.from_bytes(length_bytes, byteorder='big')
    
    message_bytes = await reader.readexactly(length)
    message = message_bytes.decode('utf-8')
    return json.loads(message)

async def send_data(writer, message):
    # Converti il messaggio in byte
    message_bytes = json.dumps(message).encode('utf-8')
    length = len(message_bytes)

    writer.write(length.to_bytes(4, byteorder='big') + message_bytes)
    await writer.drain()

async def gestisci_pc(reader, writer):
    # Gestisci la connessione con il PC qui
    print("Connessione stabilita con il PC.")
    message = await read_data(reader)
    print(f"Messaggio ricevuto: {message}")
    writer.close()
    await writer.wait_closed()

async def main():
    server = await asyncio.start_server(gestisci_pc, "localhost", 9000)
    print("Server in ascolto sulla porta 9000...")
    async with server:
        await server.serve_forever()

if __name__ == "__main__":
    asyncio.run(main())