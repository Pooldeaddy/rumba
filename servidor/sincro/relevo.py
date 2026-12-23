#!/usr/bin/env python3
"""Relevo de la sincronización de Rumba: el cartero entre dispositivos.

Junta por WebSocket a los dispositivos de una misma cadena («sala») y reenvía
a los demás lo que manda cada uno. Los mensajes van cifrados de extremo a
extremo (AES-256-GCM con una clave que solo tienen los dispositivos): el relevo
no puede leerlos.

Privacidad: no guarda nada. No escribe en disco, no registra IPs ni salas, y
cada mensaje se olvida en cuanto se entrega. Si un dispositivo está solo en su
sala, lo que mande se descarta.

Protocolo (ver docs/sincronizacion.md):
  - El dispositivo abre  wss://sincro.rumbabrowser.com/sala/<64 hex>
    (la huella de la cadena, derivada del secreto; no sirve para descifrar).
  - Mensajes binarios: se reenvían tal cual a los demás de la sala.
  - Mensajes de texto del relevo: {"dispositivos": n} cada vez que cambia
    cuántos hay conectados, para que se pongan al día al coincidir.

Solo usa la biblioteca estándar de Python 3.10+. Va detrás de Caddy o de nginx
(Plesk), que ponen el HTTPS.

Uso:
  python3 relevo.py --direccion 127.0.0.1 --puerto 8090
"""

from __future__ import annotations

import argparse
import asyncio
import base64
import hashlib
import json
import re
import struct
import time

GUID = b"258EAFA5-E914-47DA-95CA-C5AB0DC85B11"
RUTA = re.compile(rb"^GET /sala/([0-9a-f]{64}) HTTP/1\.1\r\n", re.I)
MAXIMO_MENSAJE = 1024 * 1024          # 1 MB por mensaje
MAXIMO_POR_SALA = 20                  # dispositivos de una cadena
MAXIMO_CONEXIONES = 20000
MENSAJES_POR_SEGUNDO = 40             # por conexión, de media
RAFAGA = 200
SIN_NOTICIAS = 90                     # segundos sin nada: se cierra
LATIDO = 30                           # ping cada 30 s

OP_TEXTO, OP_BINARIO, OP_CIERRE, OP_PING, OP_PONG = 0x1, 0x2, 0x8, 0x9, 0xA


class Cerrar(Exception):
    pass


class Conexion:
    def __init__(self, lector: asyncio.StreamReader, escritor: asyncio.StreamWriter):
        self.lector = lector
        self.escritor = escritor
        self.fichas = float(RAFAGA)
        self.ultima_recarga = time.monotonic()
        self.bloqueo = asyncio.Lock()

    async def enviar(self, opcode: int, datos: bytes) -> None:
        cabecera = bytes([0x80 | opcode])
        n = len(datos)
        if n < 126:
            cabecera += bytes([n])
        elif n < 65536:
            cabecera += bytes([126]) + struct.pack("!H", n)
        else:
            cabecera += bytes([127]) + struct.pack("!Q", n)
        async with self.bloqueo:
            self.escritor.write(cabecera + datos)
            await self.escritor.drain()

    def gastar_ficha(self) -> bool:
        ahora = time.monotonic()
        self.fichas = min(RAFAGA, self.fichas + (ahora - self.ultima_recarga) * MENSAJES_POR_SEGUNDO)
        self.ultima_recarga = ahora
        if self.fichas < 1:
            return False
        self.fichas -= 1
        return True

    async def leer_trama(self) -> tuple[bool, int, bytes]:
        b1, b2 = await self.lector.readexactly(2)
        fin, opcode = bool(b1 & 0x80), b1 & 0x0F
        if not b2 & 0x80:
            raise Cerrar("trama sin máscara")
        n = b2 & 0x7F
        if n == 126:
            (n,) = struct.unpack("!H", await self.lector.readexactly(2))
        elif n == 127:
            (n,) = struct.unpack("!Q", await self.lector.readexactly(8))
        if n > MAXIMO_MENSAJE:
            raise Cerrar("mensaje demasiado grande")
        mascara = await self.lector.readexactly(4)
        datos = bytearray(await self.lector.readexactly(n))
        for i in range(n):
            datos[i] ^= mascara[i % 4]
        return fin, opcode, bytes(datos)

    async def leer_mensaje(self) -> tuple[int, bytes]:
        partes: list[bytes] = []
        tipo = None
        while True:
            # El plazo va por trama: la respuesta a un latido también es dar
            # señales de vida, aunque no traiga ningún mensaje.
            fin, opcode, datos = await asyncio.wait_for(self.leer_trama(), SIN_NOTICIAS)
            if opcode == OP_PING:
                await self.enviar(OP_PONG, datos[:125])
                continue
            if opcode == OP_PONG:
                continue
            if opcode == OP_CIERRE:
                raise Cerrar("cierre")
            if opcode in (OP_TEXTO, OP_BINARIO):
                if tipo is not None:
                    raise Cerrar("fragmentos mezclados")
                tipo = opcode
            elif opcode != 0 or tipo is None:
                raise Cerrar("trama no válida")
            partes.append(datos)
            if sum(map(len, partes)) > MAXIMO_MENSAJE:
                raise Cerrar("mensaje demasiado grande")
            if fin:
                return tipo, b"".join(partes)


class Relevo:
    def __init__(self) -> None:
        self.salas: dict[bytes, set[Conexion]] = {}
        self.conexiones = 0

    async def avisar(self, sala: bytes) -> None:
        miembros = list(self.salas.get(sala, ()))
        aviso = json.dumps({"dispositivos": len(miembros)}).encode()
        await asyncio.gather(*(m.enviar(OP_TEXTO, aviso) for m in miembros),
                             return_exceptions=True)

    async def atender(self, lector: asyncio.StreamReader, escritor: asyncio.StreamWriter) -> None:
        conexion = Conexion(lector, escritor)
        sala = None
        latido = None
        self.conexiones += 1
        try:
            if self.conexiones > MAXIMO_CONEXIONES:
                return
            peticion = await asyncio.wait_for(lector.readuntil(b"\r\n\r\n"), 10)
            if len(peticion) > 8192:
                return
            ruta = RUTA.match(peticion)
            clave = re.search(rb"\r\nSec-WebSocket-Key:\s*([A-Za-z0-9+/=]{24})\r\n", peticion, re.I)
            if not ruta or not clave or not re.search(rb"\r\nUpgrade:\s*websocket\r\n", peticion, re.I):
                escritor.write(b"HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n")
                return
            sala = ruta.group(1).lower()
            miembros = self.salas.setdefault(sala, set())
            if len(miembros) >= MAXIMO_POR_SALA:
                escritor.write(b"HTTP/1.1 429 Too Many Requests\r\nContent-Length: 0\r\nConnection: close\r\n\r\n")
                sala = None
                return
            aceptar = base64.b64encode(hashlib.sha1(clave.group(1) + GUID).digest())
            escritor.write(b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
                           b"Connection: Upgrade\r\nSec-WebSocket-Accept: " + aceptar + b"\r\n\r\n")
            await escritor.drain()
            miembros.add(conexion)
            await self.avisar(sala)
            latido = asyncio.create_task(self.latir(conexion))

            while True:
                tipo, datos = await conexion.leer_mensaje()
                if tipo != OP_BINARIO or not conexion.gastar_ficha():
                    continue
                otros = [m for m in self.salas.get(sala, ()) if m is not conexion]
                await asyncio.gather(*(m.enviar(OP_BINARIO, datos) for m in otros),
                                     return_exceptions=True)
        except (Cerrar, asyncio.IncompleteReadError, asyncio.TimeoutError,
                asyncio.LimitOverrunError, ConnectionError, OSError):
            pass
        finally:
            if latido:
                latido.cancel()
            if sala is not None and conexion in self.salas.get(sala, ()):
                self.salas[sala].discard(conexion)
                if not self.salas[sala]:
                    del self.salas[sala]
                else:
                    await self.avisar(sala)
            self.conexiones -= 1
            try:
                escritor.close()
            except Exception:
                pass

    async def latir(self, conexion: Conexion) -> None:
        while True:
            await asyncio.sleep(LATIDO)
            await conexion.enviar(OP_PING, b"")


async def principal(direccion: str, puerto: int) -> None:
    relevo = Relevo()
    servidor = await asyncio.start_server(relevo.atender, direccion, puerto, limit=16384)
    async with servidor:
        await servidor.serve_forever()


if __name__ == "__main__":
    opciones = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    opciones.add_argument("--direccion", default="127.0.0.1")
    opciones.add_argument("--puerto", type=int, default=8090)
    argumentos = opciones.parse_args()
    asyncio.run(principal(argumentos.direccion, argumentos.puerto))
