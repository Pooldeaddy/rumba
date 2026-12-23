#!/usr/bin/env python3
"""Prueba del relevo: dos dispositivos en una sala se pasan mensajes, uno de
otra sala no los ve, y lo que se manda estando solo no llega a nadie.

Uso: python3 prueba_relevo.py   (arranca su propio relevo en un puerto libre)
"""
import asyncio
import base64
import hashlib
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import relevo  # noqa: E402


class Cliente:
    async def abrir(self, puerto, sala):
        self.lector, self.escritor = await asyncio.open_connection('127.0.0.1', puerto)
        clave = base64.b64encode(os.urandom(16))
        self.escritor.write(b'GET /sala/' + sala.encode() + b' HTTP/1.1\r\nHost: x\r\n'
                            b'Upgrade: websocket\r\nConnection: Upgrade\r\n'
                            b'Sec-WebSocket-Key: ' + clave + b'\r\nSec-WebSocket-Version: 13\r\n\r\n')
        respuesta = await self.lector.readuntil(b'\r\n\r\n')
        assert respuesta.startswith(b'HTTP/1.1 101'), respuesta
        # La respuesta que comprueban los navegadores (RFC 6455, 4.2.2), con la
        # constante del estándar escrita aquí aparte, no tomada del relevo.
        esperada = base64.b64encode(hashlib.sha1(
            clave + b'258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest())
        assert b'Sec-WebSocket-Accept: ' + esperada + b'\r\n' in respuesta, respuesta
        return self

    async def mandar(self, datos: bytes):
        mascara = os.urandom(4)
        n = len(datos)
        cab = bytes([0x82]) + (bytes([0x80 | n]) if n < 126 else bytes([0x80 | 126]) + struct.pack('!H', n))
        self.escritor.write(cab + mascara + bytes(b ^ mascara[i % 4] for i, b in enumerate(datos)))
        await self.escritor.drain()

    async def recibir(self, espera=1.0):
        b1, b2 = await asyncio.wait_for(self.lector.readexactly(2), espera)
        n = b2 & 0x7F
        if n == 126:
            (n,) = struct.unpack('!H', await self.lector.readexactly(2))
        elif n == 127:
            (n,) = struct.unpack('!Q', await self.lector.readexactly(8))
        return b1 & 0x0F, await self.lector.readexactly(n)

    async def nada(self, espera=0.4):
        try:
            op, datos = await self.recibir(espera)
        except asyncio.TimeoutError:
            return True
        raise AssertionError(f'no debía llegar nada y llegó {op} {datos!r}')

    def cerrar(self):
        self.escritor.close()


async def principal():
    servidor = await asyncio.start_server(relevo.Relevo().atender, '127.0.0.1', 0)
    puerto = servidor.sockets[0].getsockname()[1]
    sala, otra = 'a' * 64, 'b' * 64

    a = await Cliente().abrir(puerto, sala)
    assert json.loads((await a.recibir())[1]) == {'dispositivos': 1}
    await a.mandar(b'solo')                      # estando solo: se descarta

    b = await Cliente().abrir(puerto, sala)
    assert json.loads((await a.recibir())[1]) == {'dispositivos': 2}
    assert json.loads((await b.recibir())[1]) == {'dispositivos': 2}
    await b.nada()                               # «solo» no se guardó

    c = await Cliente().abrir(puerto, otra)
    await c.recibir()

    await a.mandar(b'\x00cifrado' * 100)
    op, datos = await b.recibir()
    assert op == 2 and datos == b'\x00cifrado' * 100
    await a.nada()                               # no vuelve a quien lo manda
    await c.nada()                               # otra sala no lo ve

    b.cerrar()
    assert json.loads((await a.recibir())[1]) == {'dispositivos': 1}

    # Una dirección que no es una sala no abre nada.
    lector, escritor = await asyncio.open_connection('127.0.0.1', puerto)
    escritor.write(b'GET /otra HTTP/1.1\r\nHost: x\r\n\r\n')
    assert (await lector.readuntil(b'\r\n\r\n')).startswith(b'HTTP/1.1 404')
    escritor.close()
    a.cerrar()
    c.cerrar()

    # Quieto pero vivo (contesta a los latidos) sigue conectado; el que no
    # contesta, fuera.
    relevo.SIN_NOTICIAS, relevo.LATIDO = 0.6, 0.2
    vivo = await Cliente().abrir(puerto, sala)
    mudo = await Cliente().abrir(puerto, otra)
    fin = asyncio.get_running_loop().time() + 2
    latidos = 0
    while asyncio.get_running_loop().time() < fin:
        op, _ = await vivo.recibir()
        if op == 0x9:
            latidos += 1
            vivo.escritor.write(bytes([0x8A, 0x80]) + os.urandom(4))
    assert latidos >= 5, latidos
    await asyncio.wait_for(mudo.lector.read(-1), 1)   # cerrado por el relevo
    vivo.cerrar()
    servidor.close()
    print('Relevo: todo bien')


asyncio.run(principal())
