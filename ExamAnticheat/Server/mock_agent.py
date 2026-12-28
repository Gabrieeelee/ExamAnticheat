import asyncio
import json
import struct

async def main():
    reader, writer = await asyncio.open_connection("127.0.0.1", 9000)
    messaggio = {"version": 1, "message_type": "HELLO", "payload": {"client_id": "PC-02"}}
    dati = json.dumps(messaggio).encode("utf-8")          # dizionario -> testo -> byte
    writer.write(struct.pack("!I", len(dati)) + dati)     # 4 byte di lunghezza + messaggio
    await writer.drain()                                  # aspetta se c'è troppo da inviare
    writer.close()
    await writer.wait_closed()

asyncio.run(main())