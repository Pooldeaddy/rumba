#!/usr/bin/env python3
"""Servidor de actualizaciones de Rumba (protocolo Omaha 4 de Chromium).

Responde a las comprobaciones del actualizador de Rumba (chrome/updater) y
firma las respuestas con CUP (ML-DSA-44), con la clave cuya pública lleva
Rumba en core/actualizador/clave_cup.h.

Solo usa la biblioteca estándar de Python 3.8+ (la firma ML-DSA-44 está en
mldsa.py, al lado). Va detrás de un proxy con HTTPS (nginx o Caddy), que
también sirve los paquetes de /descargas.

Privacidad: no guarda ni registra nada de las peticiones (ni IP, ni
identificadores). Solo lee publicaciones.json y responde.

Uso:
  python3 servidor.py               # con datos/ y claves/ al lado, puerto 8091
  python3 servidor.py --comprobar   # mira que todo esté en su sitio y sale

Ver docs/actualizaciones.md.
"""

from __future__ import annotations

import argparse
import glob
import hashlib
import json
import os
import re
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlsplit

import mldsa

PROTOCOLO = "4.0"
PREFIJO_JSON = ")]}'\n"
TAMANO_MAXIMO_PETICION = 512 * 1024
CUP_CLAVE = re.compile(r"^ML-DSA-44-(\d{1,4}):[A-Za-z0-9_\-]{1,64}$")
# Rumba (browser_appid en chrome/updater/branding.gni), para /descargar.
APP_RUMBA = "{7f77bd1d-90b5-4d44-a3b8-c3b989d72d3c}"
# Qué paquete lleva cada botón de la web.
DESCARGAR = {"/descargar/windows": "win-x64", "/descargar/mac": "mac-arm64"}
INSTALADOR = re.compile(r"^[A-Za-z0-9._-]{1,128}$")


def version(texto: str) -> tuple[int, ...] | None:
    """Convierte «160.0.8195.1903» en (160, 0, 8195, 1903)."""
    try:
        partes = tuple(int(p) for p in texto.split("."))
    except (ValueError, AttributeError):
        return None
    if not partes or any(p < 0 for p in partes):
        return None
    return partes


class Publicaciones:
    """publicaciones.json, que se vuelve a leer cuando cambia en disco.

    {
      "apps": {
        "{appid}": {
          "canales": {
            "estable": {"win-x64": {...}, "mac": {...}},
            "beta": {...}
          }
        }
      }
    }

    Cada paquete: {"version", "archivo", "sha256", "tamano", "ejecutar",
    "argumentos"}. "ejecutar" es el programa dentro del CRX que instala la
    versión (por ejemplo mini_installer.exe).
    """

    def __init__(self, ruta: str):
        self._ruta = ruta
        self._fecha = 0.0
        self._datos: dict = {"apps": {}}
        self._cerrojo = threading.Lock()

    def datos(self) -> dict:
        with self._cerrojo:
            try:
                fecha = os.stat(self._ruta).st_mtime
            except OSError:
                return self._datos
            if fecha != self._fecha:
                try:
                    with open(self._ruta, encoding="utf-8") as f:
                        self._datos = json.load(f)
                    self._fecha = fecha
                except (OSError, ValueError):
                    pass  # A medio subir: vale el anterior y se reintenta.
            return self._datos


def canal_de(ap: str) -> str:
    """El canal va en «ap» (lo pone el instalador): beta o, si no, estable."""
    return "beta" if "beta" in (ap or "").lower() else "estable"


def paquete_para(app: dict, canal: str, plataforma: str, arquitectura: str):
    """El paquete más nuevo que le toca: en beta, el mayor de beta y estable."""
    canales = app.get("canales", {})
    candidatos = []
    for nombre in (["beta", "estable"] if canal == "beta" else ["estable"]):
        por_plataforma = canales.get(nombre, {})
        paquete = (por_plataforma.get(f"{plataforma}-{arquitectura}")
                   or por_plataforma.get(plataforma))
        if paquete and version(paquete.get("version", "")):
            candidatos.append(paquete)
    if not candidatos:
        return None
    return max(candidatos, key=lambda p: version(p["version"]))


def responder_app(peticion_app: dict, datos: dict, global_: dict,
                  descargas: str) -> dict:
    appid = str(peticion_app.get("appid", ""))
    respuesta = {"appid": appid, "status": "ok"}
    app = None
    for clave, valor in datos.get("apps", {}).items():
        if clave.lower() == appid.lower():
            app = valor
            break
    if app is None:
        respuesta["status"] = "error-unknownApplication"
        return respuesta

    if "updatecheck" not in peticion_app:
        return respuesta  # solo eventos o «ping»

    comprobacion = peticion_app.get("updatecheck") or {}
    sin_cambios = {"status": "noupdate"}
    respuesta["updatecheck"] = sin_cambios
    if comprobacion.get("updatedisabled"):
        return respuesta

    os_ = global_.get("os") or {}
    plataforma = str(global_.get("@os") or os_.get("platform", "")).lower()
    plataforma = {"windows": "win", "macos": "mac", "mac os x": "mac"}.get(
        plataforma, plataforma)
    arquitectura = str(global_.get("arch") or os_.get("arch") or "").lower()
    arquitectura = {"x86_64": "x64", "amd64": "x64", "aarch64": "arm64"}.get(
        arquitectura, arquitectura)

    paquete = paquete_para(app, canal_de(peticion_app.get("ap", "")),
                           plataforma, arquitectura)
    actual = version(str(peticion_app.get("version", "0")))
    if paquete is None or actual is None:
        return respuesta
    nueva = version(paquete["version"])
    prefijo = comprobacion.get("targetversionprefix")
    if prefijo and not paquete["version"].startswith(prefijo):
        return respuesta
    if nueva <= actual:
        return respuesta

    argumentos = paquete.get("argumentos", "")
    if global_.get("ismachine") and paquete.get("argumentos_sistema"):
        argumentos = paquete["argumentos_sistema"]
    operacion_crx = {"type": "crx3", "in": {"sha256": paquete["sha256"]}}
    if paquete.get("ejecutar"):
        operacion_crx["path"] = paquete["ejecutar"]
        operacion_crx["arguments"] = argumentos
    respuesta["updatecheck"] = {
        "status": "ok",
        "nextversion": paquete["version"],
        "pipelines": [{
            "pipeline_id": "completo",
            "operations": [
                {
                    "type": "download",
                    "size": int(paquete["tamano"]),
                    "out": {"sha256": paquete["sha256"]},
                    "urls": [{"url": f"{descargas}/{paquete['archivo']}"}],
                },
                operacion_crx,
            ],
        }],
    }
    return respuesta


def responder(cuerpo: bytes, datos: dict, descargas: str) -> bytes:
    """Cuerpo de la respuesta para el cuerpo de una petición."""
    try:
        peticion = json.loads(cuerpo)["request"]
        apps = peticion.get("apps") or []
        if not isinstance(apps, list):
            raise ValueError
    except (ValueError, KeyError, TypeError):
        return b""
    dias = int((time.time() - time.mktime((2007, 1, 1, 0, 0, 0, 0, 0, 0)))
               // 86400)
    respuesta = {
        "response": {
            "protocol": PROTOCOLO,
            "server": "rumba",
            "daystart": {"elapsed_days": dias},
            "apps": [responder_app(a, datos, peticion, descargas)
                     for a in apps if isinstance(a, dict)],
        }
    }
    return (PREFIJO_JSON + json.dumps(respuesta, separators=(",", ":"))).encode()


class Claves:
    """Las claves CUP, cup-<versión>.pem. Se leen una vez y se guardan listas."""

    def __init__(self, carpeta: str):
        self._carpeta = carpeta
        self._claves: dict = {}
        self._cerrojo = threading.Lock()

    def clave(self, version_clave: str):
        ruta = os.path.join(self._carpeta, f"cup-{int(version_clave)}.pem")
        with self._cerrojo:
            if ruta not in self._claves:
                try:
                    with open(ruta, encoding="ascii") as f:
                        self._claves[ruta] = mldsa.Clave.de_pem(f.read())
                except FileNotFoundError:
                    return None
            return self._claves[ruta]


def firmar_cup(clave: mldsa.Clave, cuerpo_peticion: bytes,
               cuerpo_respuesta: bytes, cup2key: str) -> str:
    """Prueba CUP: firma ML-DSA-44 de
    SHA-256(SHA-256(petición) | SHA-256(respuesta) | cup2key), en hexadecimal,
    seguida de «:» y el SHA-256 de la petición (components/client_update_protocol).
    """
    hash_peticion = hashlib.sha256(cuerpo_peticion).digest()
    interior = hashlib.sha256(
        hash_peticion + hashlib.sha256(cuerpo_respuesta).digest() +
        cup2key.encode()).digest()
    return f"{clave.firmar(interior).hex()}:{hash_peticion.hex()}"


class Manejador(BaseHTTPRequestHandler):
    timeout = 30  # Una conexión a medias no se queda ocupando un hilo.
    server_version = "Rumba"
    sys_version = ""

    def log_message(self, *args):  # Sin registros: ni IP ni peticiones.
        pass

    def _enviar(self, codigo: int, cuerpo: bytes = b"", cabeceras=None):
        self.send_response(codigo)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(cuerpo)))
        self.send_header("Cache-Control", "no-store")
        for nombre, valor in (cabeceras or {}).items():
            self.send_header(nombre, valor)
        self.end_headers()
        self.wfile.write(cuerpo)

    def do_GET(self):
        ruta = urlsplit(self.path).path
        if ruta == "/salud":
            self._enviar(200, b'{"ok":true}')
        elif ruta in DESCARGAR:
            # Para los botones de la web: el instalador de la última estable.
            configuracion = self.server.configuracion
            app = next((v for k, v in configuracion["publicaciones"].datos()
                        .get("apps", {}).items()
                        if k.lower() == APP_RUMBA), {})
            paquete = (app.get("canales", {}).get("estable", {})
                       .get(DESCARGAR[ruta], {}))
            instalador = paquete.get("instalador", "")
            if not INSTALADOR.match(instalador):
                self._enviar(404)
                return
            destino = configuracion["descargas"].rstrip("/") + "/" + instalador
            self._enviar(302, b"", {"Location": destino})
        else:
            self._enviar(404)

    def do_POST(self):
        url = urlsplit(self.path)
        if url.path != "/service/update2/json":
            self._enviar(404)
            return
        try:
            longitud = int(self.headers.get("Content-Length", "0"))
        except ValueError:
            longitud = -1
        if longitud <= 0 or longitud > TAMANO_MAXIMO_PETICION:
            self._enviar(400)
            return
        cuerpo = self.rfile.read(longitud)
        configuracion = self.server.configuracion
        respuesta = responder(cuerpo, configuracion["publicaciones"].datos(),
                              configuracion["descargas"])
        if not respuesta:
            self._enviar(400)
            return

        cabeceras = {}
        cup2key = parse_qs(url.query).get("cup2key", [""])[0]
        coincidencia = CUP_CLAVE.match(cup2key)
        if cup2key:
            if not coincidencia:
                self._enviar(400)
                return
            clave = configuracion["claves"].clave(coincidencia.group(1))
            if clave is None:
                self._enviar(400)
                return
            prueba = firmar_cup(clave, cuerpo, respuesta, cup2key)
            cabeceras["X-Cup-Server-Proof"] = prueba
            cabeceras["ETag"] = f'"{prueba}"'
        self._enviar(200, respuesta, cabeceras)


def comprobar(opciones) -> bool:
    """Lo que hace falta para arrancar, dicho en claro."""
    bien = True
    claves = sorted(glob.glob(os.path.join(opciones.claves, "cup-*.pem")))
    if not claves:
        print(f"FALTA la clave: {os.path.join(opciones.claves, 'cup-1.pem')}")
        bien = False
    for ruta in claves:
        nombre = os.path.basename(ruta)
        try:
            with open(ruta, encoding="ascii") as f:
                clave = mldsa.Clave.de_pem(f.read())
        except (OSError, ValueError, IndexError) as error:
            print(f"MAL {nombre}: {error}")
            bien = False
            continue
        firma = clave.firmar(b"prueba")
        bien_firmada = mldsa.verificar(clave.publica, b"prueba", firma)
        huella = hashlib.sha256(clave.publica).hexdigest()[:16]
        print(f"{'BIEN' if bien_firmada else 'MAL'} {nombre}: "
              f"firma; pública {huella}")
        bien = bien and bien_firmada
        if os.name == "posix" and os.stat(ruta).st_mode & 0o077:
            print(f"OJO {nombre}: la puede leer más gente (chmod 600)")
    ruta = os.path.join(opciones.datos, "publicaciones.json")
    try:
        with open(ruta, encoding="utf-8") as f:
            apps = json.load(f)["apps"]
        for app in apps.values():
            for canal, paquetes in app.get("canales", {}).items():
                for plataforma, paquete in paquetes.items():
                    print(f"BIEN {app.get('nombre', '?')} {paquete['version']}"
                          f" en {canal}, {plataforma}")
    except FileNotFoundError:
        print("Aún no hay publicaciones.json: dirá que no hay novedades")
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"MAL publicaciones.json: {error!r}")
        bien = False
    return bien


def main():
    aqui = os.path.dirname(os.path.abspath(__file__))
    argumentos = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    argumentos.add_argument("--datos", default=os.path.join(aqui, "datos"),
                            help="carpeta con publicaciones.json")
    argumentos.add_argument("--claves", default=os.path.join(aqui, "claves"),
                            help="carpeta con cup-<versión>.pem")
    argumentos.add_argument(
        "--descargas",
        default="https://actualizaciones.rumbabrowser.com/descargas",
        help="URL pública de la carpeta de paquetes")
    argumentos.add_argument("--direccion", default="127.0.0.1")
    argumentos.add_argument("--puerto", type=int, default=8091)
    argumentos.add_argument("--comprobar", action="store_true",
                            help="mira que todo esté en su sitio y sale")
    opciones = argumentos.parse_args()
    if opciones.comprobar:
        raise SystemExit(0 if comprobar(opciones) else 1)

    servidor = ThreadingHTTPServer((opciones.direccion, opciones.puerto),
                                   Manejador)
    servidor.configuracion = {
        "publicaciones": Publicaciones(
            os.path.join(opciones.datos, "publicaciones.json")),
        "claves": Claves(opciones.claves),
        "descargas": opciones.descargas.rstrip("/"),
    }
    print(f"Servidor de actualizaciones en "
          f"http://{opciones.direccion}:{opciones.puerto}", flush=True)
    servidor.serve_forever()


if __name__ == "__main__":
    main()
