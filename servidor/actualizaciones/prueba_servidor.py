#!/usr/bin/env python3
"""Prueba del servidor de actualizaciones, en local y con una clave inventada.

  python3 servidor/actualizaciones/prueba_servidor.py

Arranca servidor.py como en el VPS y le pregunta como lo hace el actualizador.
La firma se comprueba además con la que hizo OpenSSL 3.5 con la clave de Rumba
(core/actualizador/prueba_cup.h) y, si está Chromium, con los vectores del NIST.
"""

import base64
import hashlib
import json
import os
import re
import socket
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(AQUI))
sys.path.insert(0, AQUI)
import mldsa  # noqa: E402

RUMBA = "{7f77bd1d-90b5-4d44-a3b8-c3b989d72d3c}"
VECTORES = os.path.join(RAIZ, "chromium", "src", "third_party", "boringssl",
                        "src", "crypto", "mldsa")
fallos = 0


def espera(nombre, real, esperado):
    global fallos
    bien = real == esperado
    fallos += not bien
    print(f"  {'bien' if bien else 'MAL '} {nombre}"
          + ("" if bien else f": {real!r}, no {esperado!r}"))


def sha(datos):
    return hashlib.sha256(datos).digest()


def casos(archivo):
    caso = {}
    with open(os.path.join(VECTORES, archivo), encoding="ascii") as f:
        for linea in list(f) + ["\n"]:
            linea = linea.strip()
            if linea.startswith("#"):
                continue
            if linea:
                clave, _, valor = linea.partition(":")
                caso[clave] = bytes.fromhex(valor.strip())
            elif caso:
                yield caso
                caso = {}


def probar_firma():
    print("Firma ML-DSA-44")
    if os.path.isdir(VECTORES):
        espera("claves del NIST", all(
            mldsa.Clave.de_semilla(c["seed"]).publica == c["pub"]
            for c in casos("mldsa_nist_keygen_44_tests.txt")), True)
        espera("firmas del NIST", all(
            mldsa.Clave.de_expandida(c["sk"]).firmar_interno(
                c["message"], bytes(32)) == c["signature"]
            for c in casos("mldsa_nist_siggen_44_tests.txt")), True)
    with open(os.path.join(RAIZ, "core", "actualizador", "clave_cup.h"),
              encoding="utf-8") as f:
        publica = bytes(int(x, 16) for x in re.findall(
            r"0x([0-9a-f]{2})\b", f.read()))[-1312:]
    with open(os.path.join(RAIZ, "core", "actualizador", "prueba_cup.h"),
              encoding="utf-8") as f:
        texto = f.read()
    peticion, respuesta, prueba = (
        "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', trozo))
        .encode().decode("unicode_escape").encode()
        for trozo in texto.split("inline constexpr char ")[1:4])
    firma, _, huella = prueba.decode().partition(":")
    mensaje = sha(sha(peticion) + sha(respuesta) + b"ML-DSA-44-1:42")
    espera("huella de la petición", huella, sha(peticion).hex())
    espera("la firma de OpenSSL con la clave de Rumba",
           mldsa.verificar(publica, mensaje, bytes.fromhex(firma)), True)
    espera("no vale para otro mensaje",
           mldsa.verificar(publica, sha(mensaje), bytes.fromhex(firma)), False)


def pem(semilla):
    clave = b"\x80\x20" + semilla
    cuerpo = (b"\x02\x01\x00\x30\x0b\x06\x09\x60\x86\x48\x01\x65\x03\x04\x03\x11"
              + b"\x04" + bytes([len(clave)]) + clave)
    der = b"\x30" + bytes([len(cuerpo)]) + cuerpo
    return ("-----BEGIN PRIVATE KEY-----\n" + base64.b64encode(der).decode()
            + "\n-----END PRIVATE KEY-----\n")


def probar_servidor():
    print("Servidor")
    semilla = os.urandom(32)
    publica = mldsa.Clave.de_semilla(semilla).publica

    def paquete(version, archivo):
        return {"version": version, "archivo": archivo, "sha256": "ab" * 32,
                "tamano": 5, "ejecutar": "Rumba.dmg", "argumentos": "",
                "instalador": f"Rumba-{version}.dmg"}

    with tempfile.TemporaryDirectory() as carpeta:
        os.mkdir(os.path.join(carpeta, "datos"))
        os.mkdir(os.path.join(carpeta, "claves"))
        ruta_clave = os.path.join(carpeta, "claves", "cup-1.pem")
        with open(ruta_clave, "w", encoding="ascii") as f:
            f.write(pem(semilla))
        os.chmod(ruta_clave, 0o600)
        publicaciones = os.path.join(carpeta, "datos", "publicaciones.json")
        datos = {"apps": {RUMBA: {"nombre": "Rumba", "canales": {
            "estable": {"mac-arm64": paquete("160.0.1.200", "e.crx")},
            "beta": {"mac-arm64": paquete("160.0.1.300", "b.crx")}}}}}
        with open(publicaciones, "w", encoding="utf-8") as f:
            json.dump(datos, f)
        with socket.socket() as s:
            s.bind(("127.0.0.1", 0))
            puerto = s.getsockname()[1]
        orden = [sys.executable, os.path.join(AQUI, "servidor.py"),
                 "--datos", os.path.join(carpeta, "datos"),
                 "--claves", os.path.join(carpeta, "claves"),
                 "--descargas", "https://ejemplo.invalid/descargas",
                 "--puerto", str(puerto)]
        espera("--comprobar", subprocess.run(
            orden + ["--comprobar"], stdout=subprocess.DEVNULL).returncode, 0)
        proceso = subprocess.Popen(orden, stdout=subprocess.PIPE)
        try:
            proceso.stdout.readline()
            base = f"http://127.0.0.1:{puerto}"

            def pedir(ruta, cuerpo=None):
                class SinSaltar(urllib.request.HTTPRedirectHandler):
                    def redirect_request(self, *args):
                        return None
                try:
                    r = urllib.request.build_opener(SinSaltar).open(
                        base + ruta, cuerpo, timeout=10)
                except urllib.error.HTTPError as error:
                    r = error
                with r:
                    return r.status, r.headers, r.read()

            def buscar(version, ap="", arquitectura="arm64"):
                cuerpo = json.dumps({"request": {
                    "protocol": "4.0", "@os": "mac", "arch": arquitectura,
                    "apps": [{"appid": RUMBA.upper(), "version": version,
                              "ap": ap, "updatecheck": {}}]}}).encode()
                clave = "ML-DSA-44-1:aZ_9-x"
                estado, cabeceras, respuesta = pedir(
                    f"/service/update2/json?cup2key={clave}&cup2hreq="
                    + sha(cuerpo).hex(), cuerpo)
                firma, _, huella = cabeceras["ETag"].strip('"').partition(":")
                espera("respuesta firmada", (
                    estado, huella == sha(cuerpo).hex(),
                    mldsa.verificar(publica, sha(
                        sha(cuerpo) + sha(respuesta) + clave.encode()),
                        bytes.fromhex(firma))), (200, True, True))
                app = json.loads(respuesta[5:])["response"]["apps"][0]
                return app["updatecheck"]

            espera("salud", pedir("/salud")[2], b'{"ok":true}')
            nueva = buscar("160.0.1.19")
            espera("ofrece la estable", nueva.get("nextversion"), "160.0.1.200")
            descarga, instala = nueva["pipelines"][0]["operations"]
            espera("dónde está", descarga["urls"][0]["url"],
                   "https://ejemplo.invalid/descargas/e.crx")
            espera("qué ejecuta", instala["path"], "Rumba.dmg")
            espera("en beta, la beta",
                   buscar("160.0.1.19", "beta").get("nextversion"), "160.0.1.300")
            espera("ya al día", buscar("160.0.1.200")["status"], "noupdate")
            espera("Intel, nada", buscar("160.0.1.19", "", "x64")["status"],
                   "noupdate")
            espera("botón de Mac", pedir("/descargar/mac")[1]["Location"],
                   "https://ejemplo.invalid/descargas/Rumba-160.0.1.200.dmg")
            espera("botón de Windows, aún nada",
                   pedir("/descargar/windows")[0], 404)
            espera("clave que no existe", pedir(
                "/service/update2/json?cup2key=ML-DSA-44-7:a",
                b'{"request":{"apps":[]}}')[0], 400)
            espera("basura", pedir("/service/update2/json", b"hola")[0], 400)
            with open(publicaciones, "w", encoding="utf-8") as f:
                f.write('{"apps": ')
            os.utime(publicaciones, (time.time() + 5, time.time() + 5))
            espera("publicaciones.json a medias: vale el anterior",
                   buscar("160.0.1.19").get("nextversion"), "160.0.1.200")
        finally:
            proceso.terminate()
            proceso.wait()


if __name__ == "__main__":
    probar_firma()
    probar_servidor()
    print("Todo bien." if not fallos else f"{fallos} fallos.")
    sys.exit(bool(fallos))
