#!/usr/bin/env python3
"""Sube al servidor la versión de Rumba preparada en este equipo.

Vale igual en Windows y en Mac. Antes hay que prepararla con
scripts/windows/publicar.ps1 o scripts/mac/publicar.py, sin servidor: dejan los
paquetes en publicaciones/descargas y sus datos en
publicaciones/publicaciones.json (docs/actualizaciones.md).

  python scripts/subir.py            # sube lo de este sistema
  python scripts/subir.py --ver      # dice qué subiría, sin conectarse
  python scripts/subir.py --solo-datos   # los paquetes ya están en el servidor

Va todo por una sola conexión SSH, así que la contraseña se pide una vez. La
pide ssh, no este guion: ni se ve ni se guarda. El usuario y el servidor se
preguntan la primera vez y quedan en claves/servidor.txt, que no va a git.

En el servidor, por este orden: guarda los paquetes, comprueba que han llegado
enteros y solo entonces los anuncia. Los datos se unen con los que ya hay: no se
toca lo del otro sistema.
"""

import argparse
import base64
import hashlib
import io
import json
import os
import subprocess
import sys
import tarfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PUBLICACIONES = os.path.join(RAIZ, "publicaciones")
DESCARGAS = os.path.join(PUBLICACIONES, "descargas")
DATOS = os.path.join(PUBLICACIONES, "publicaciones.json")
SERVIDOR = os.path.join(RAIZ, "claves", "servidor.txt")
# Dentro de ella se busca la del servidor de actualizaciones: la que tiene
# servidor.py, datos/ y publico/descargas/. Su sitio depende de cómo se creó el
# subdominio en Plesk.
CARPETA = "/var/www/vhosts/rumbabrowser.com"
PLATAFORMAS = {"win32": "win-x64", "darwin": "mac-arm64"}

# Lo que se ejecuta en el servidor, con BASE ya definida. Lee un tar por la
# entrada: primero datos.json y luego los paquetes. Python 3.8.
REMOTO = r'''
import hashlib, json, os, sys, tarfile

def es_la_carpeta(c):
    return (os.path.isfile(os.path.join(c, "servidor.py"))
            and os.path.isdir(os.path.join(c, "datos"))
            and os.path.isdir(os.path.join(c, "publico", "descargas")))

def buscar(base):
    vistas = []
    for c, dentro, _ in os.walk(base):
        if es_la_carpeta(c):
            vistas.append(c)
            dentro[:] = []
        elif c[len(base):].count(os.sep) >= 3:
            dentro[:] = []
        else:
            dentro[:] = [d for d in dentro if not d.startswith(".")]
    return vistas

vistas = buscar(BASE.rstrip("/"))
if len(vistas) != 1:
    sys.exit("Dentro de " + BASE + " tiene que haber una sola carpeta con servidor.py,"
             " datos/ y publico/descargas/. Encontradas: " + (", ".join(vistas) or "ninguna")
             + ". Indica cual con --carpeta-remota.")
BASE = vistas[0]
sys.stderr.write("\n  Carpeta del servidor: " + BASE + "\n")
sys.stderr.flush()
PUB = os.path.join(BASE, "publico", "descargas")
DAT = os.path.join(BASE, "datos", "publicaciones.json")

def huella(ruta):
    h = hashlib.sha256()
    with open(ruta, "rb") as f:
        for t in iter(lambda: f.read(1 << 20), b""):
            h.update(t)
    return h.hexdigest()

def numeros(v):
    return tuple(int(n) for n in v.split("."))

def propio(ruta, modo):
    os.chmod(ruta, modo)
    if hasattr(os, "getuid") and os.getuid() == 0:
        d = os.stat(os.path.dirname(ruta))
        os.chown(ruta, d.st_uid, d.st_gid)

tar = tarfile.open(fileobj=sys.stdin.buffer, mode="r|")
nuevo = None
for m in tar:
    f = tar.extractfile(m)
    if nuevo is None:
        nuevo = json.loads(f.read().decode("utf-8"))
        continue
    if m.name not in nuevo["huellas"] or "/" in m.name or m.name.startswith("."):
        sys.exit("Archivo inesperado: " + m.name)
    fin = os.path.join(PUB, m.name)
    tmp = os.path.join(PUB, ".subiendo-" + m.name)
    h = hashlib.sha256()
    try:
        with open(tmp, "wb") as s:
            for t in iter(lambda: f.read(1 << 20), b""):
                h.update(t)
                s.write(t)
        if h.hexdigest() != nuevo["huellas"][m.name]:
            sys.exit("Ha llegado mal: " + m.name)
        if os.path.exists(fin) and huella(fin) != h.hexdigest():
            sys.exit("Ya hay otro archivo distinto que se llama " + m.name
                     + ": sube la revision.")
        propio(tmp, 0o644)
        os.replace(tmp, fin)
    finally:
        if os.path.exists(tmp):
            os.remove(tmp)

datos = {"apps": {}}
antes = None
if os.path.exists(DAT):
    with open(DAT, "rb") as f:
        antes = f.read()
    datos = json.loads(antes.decode("utf-8-sig"))
for appid, app in nuevo["apps"].items():
    mia = datos.setdefault("apps", {}).setdefault(
        appid, {"nombre": app["nombre"], "canales": {}})
    for canal, por in app["canales"].items():
        for plataforma, paquete in por.items():
            for clave in ("archivo", "instalador"):
                if paquete.get(clave) and not os.path.isfile(
                        os.path.join(PUB, paquete[clave])):
                    sys.exit("Falta en el servidor " + paquete[clave])
            hay = mia["canales"].setdefault(canal, {}).get(plataforma)
            if hay and numeros(hay["version"]) > numeros(paquete["version"]):
                sys.exit("En " + canal + " ya hay una mas nueva: " + hay["version"])
            mia["canales"][canal][plataforma] = paquete
texto = (json.dumps(datos, ensure_ascii=False, indent=2) + "\n").encode("utf-8")
if antes is not None and antes != texto:
    with open(DAT + ".anterior", "wb") as f:
        f.write(antes)
    propio(DAT + ".anterior", 0o644)
with open(DAT + ".nuevo", "wb") as f:
    f.write(texto)
propio(DAT + ".nuevo", 0o644)
os.replace(DAT + ".nuevo", DAT)
sys.stdout.buffer.write(texto)
'''


def fallo(texto):
    sys.exit(f"\n{texto}")


def huella(ruta):
    h = hashlib.sha256()
    with open(ruta, "rb") as f:
        for trozo in iter(lambda: f.read(1 << 20), b""):
            h.update(trozo)
    return h.hexdigest()


def preparar(plataforma):
    """Los datos de este sistema y los archivos que hay que subir."""
    if not os.path.isfile(DATOS):
        fallo("No hay publicaciones/publicaciones.json: prepara antes la versión.")
    with open(DATOS, encoding="utf-8-sig") as f:
        datos = json.load(f)
    apps, huellas, resumen = {}, {}, []
    for appid, app in datos["apps"].items():
        for canal, por in app["canales"].items():
            paquete = por.get(plataforma)
            if not paquete:
                continue
            apps.setdefault(appid, {"nombre": app["nombre"], "canales": {}})[
                "canales"][canal] = {plataforma: paquete}
            resumen.append(f"  {app['nombre']} {paquete['version']}, canal {canal}")
            for clave in ("archivo", "instalador"):
                nombre = paquete.get(clave)
                ruta = os.path.join(DESCARGAS, nombre or "")
                # Los que ya no están aquí tienen que estar en el servidor: allí
                # se comprueba.
                if not nombre or nombre in huellas or not os.path.isfile(ruta):
                    continue
                huellas[nombre] = huella(ruta)
                if clave == "archivo" and huellas[nombre] != paquete["sha256"]:
                    fallo(f"{nombre} no es el que se apuntó: prepara la versión "
                          "otra vez.")
    if not apps:
        fallo(f"En publicaciones.json no hay nada de {plataforma}.")
    return {"apps": apps, "huellas": huellas}, resumen


def destino():
    if os.path.isfile(SERVIDOR):
        with open(SERVIDOR, encoding="utf-8-sig") as f:
            return f.read().strip()
    print("La primera vez hace falta saber dónde se sube. Queda en "
          "claves/servidor.txt, que no va a git.")
    servidor = input("Servidor (IP o dominio): ").strip()
    usuario = input("Usuario SSH: ").strip()
    if not servidor or not usuario or "@" in servidor + usuario:
        fallo("Faltan datos.")
    os.makedirs(os.path.dirname(SERVIDOR), exist_ok=True)
    with open(SERVIDOR, "w", encoding="utf-8") as f:
        f.write(f"{usuario}@{servidor}\n")
    return f"{usuario}@{servidor}"


class ConProgreso:
    """La entrada de ssh, que va diciendo el porcentaje."""

    def __init__(self, salida, total):
        self._salida, self._total = salida, max(total, 1)
        self._van, self._dicho = 0, 0

    def write(self, datos):
        self._salida.write(datos)
        self._van += len(datos)
        por_ciento = min(100, self._van * 100 // self._total)
        if por_ciento > self._dicho:
            self._dicho = por_ciento
            print(f"\r  Subiendo: {por_ciento} %", end="", flush=True)
        return len(datos)


def enviar(orden, nuevo):
    """Ejecuta `orden`, le pasa el tar y devuelve su salida."""
    total = sum(os.path.getsize(os.path.join(DESCARGAS, n))
                for n in nuevo["huellas"])
    proceso = subprocess.Popen(orden, stdin=subprocess.PIPE,
                               stdout=subprocess.PIPE)
    try:
        with tarfile.open(fileobj=ConProgreso(proceso.stdin, total),
                          mode="w|") as tar:
            cuerpo = json.dumps(nuevo, ensure_ascii=False).encode("utf-8")
            ficha = tarfile.TarInfo("datos.json")
            ficha.size = len(cuerpo)
            tar.addfile(ficha, io.BytesIO(cuerpo))
            for nombre in nuevo["huellas"]:
                tar.add(os.path.join(DESCARGAS, nombre), arcname=nombre)
        proceso.stdin.close()
    except OSError:
        # Se ha cortado: lo cuenta el código de salida.
        try:
            proceso.stdin.close()
        except OSError:
            pass
    print("\n  Comprobando en el servidor…", flush=True)
    salida = proceso.stdout.read()
    if proceso.wait():
        fallo("No se ha publicado. El motivo está más arriba; lo que ya "
              "estaba publicado sigue igual.")
    return salida


def programa(base):
    texto = f"BASE = {base!r}\n{REMOTO}"
    return ("import base64;exec(base64.b64decode('"
            + base64.b64encode(texto.encode("utf-8")).decode() + "'))")


def main():
    for flujo in (sys.stdout, sys.stderr):
        flujo.reconfigure(encoding="utf-8", errors="replace")
    opciones = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    opciones.add_argument("--ver", action="store_true",
                          help="dice qué subiría, sin conectarse")
    opciones.add_argument("--carpeta-remota", default=CARPETA)
    opciones.add_argument("--plataforma", choices=sorted(PLATAFORMAS.values()),
                          default=PLATAFORMAS.get(sys.platform))
    opciones.add_argument("--solo-datos", action="store_true",
                          help="no sube los paquetes: tienen que estar ya allí")
    o = opciones.parse_args()

    nuevo, resumen = preparar(o.plataforma)
    if o.solo_datos:
        nuevo["huellas"] = {}
    print("Se va a publicar:", *resumen, "Archivos:", sep="\n")
    for nombre in nuevo["huellas"]:
        megas = os.path.getsize(os.path.join(DESCARGAS, nombre)) / 1e6
        print(f"  {nombre} ({megas:.1f} MB)")
    if o.ver:
        return
    ssh = "ssh"
    if sys.platform == "win32":
        ssh = os.path.join(os.environ["SystemRoot"], "System32", "OpenSSH", "ssh.exe")
    servidor = destino()
    print(f"\nConectando con {servidor}. Si pide la contraseña, escríbela y pulsa "
          "Intro: no se ve al escribir.", flush=True)
    salida = enviar([ssh, "-o", "ServerAliveInterval=30", servidor,
                     f'python3 -c "{programa(o.carpeta_remota)}"'], nuevo)
    json.loads(salida)
    with open(DATOS, "wb") as f:
        f.write(salida)
    print("\nPublicado. publicaciones/publicaciones.json tiene ya lo de los dos "
          "sistemas: guárdalo en git.")


if __name__ == "__main__":
    main()
