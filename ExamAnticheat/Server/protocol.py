import json

MAX_MESSAGE_SIZE = 1024 * 1024  # 1 MB
TIMEOUT = 15  # Timeout in seconds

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

def build_message(message_type, payload):
    return {"version": 1, "message_type": message_type, "payload": payload}