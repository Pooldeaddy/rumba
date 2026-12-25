#!/usr/bin/env python3
"""Publica una versión de Rumba para Mac en el canal Beta o Estable.

Es la pareja de scripts/windows/publicar.ps1 (docs/actualizaciones.md):

  1. Pone el número de versión: el de Chromium, con el cuarto número igual a
     parche de Chromium x 100 + revisión de Rumba.
  2. Compila la versión de distribución.
  3. La firma y la notariza (scripts/mac/empaquetar.sh), que deja el .dmg en
     el escritorio. Usa la firma «Developer ID Application» del llavero y
     las credenciales «rumba-notario»; se cambian con RUMBA_IDENTIDAD y
     RUMBA_NOTARIO.
  4. Hace los paquetes CRX3 de Rumba y de su actualizador, firmados con la
     clave de Rumba (claves/crx-rumba.pkcs8.der), y los apunta en
     publicaciones/publicaciones.json.
  5. Con --servidor, los sube por SSH. Sin él, quedan en publicaciones/.

  python3 scripts/mac/publicar.py --canal beta --revision 1
  python3 scripts/mac/publicar.py --canal estable --revision 1 --sin-compilar
"""

import argparse
import base64
import datetime
import hashlib
import json
import os
import plistlib
import re
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(RAIZ, "chromium", "src")
OUT = os.path.join(SRC, "out", "Release")
PUBLICACIONES = os.path.join(RAIZ, "publicaciones")
DESCARGAS = os.path.join(PUBLICACIONES, "descargas")
DATOS = os.path.join(PUBLICACIONES, "publicaciones.json")
# Identificadores de chrome/updater/branding.gni.
APP_RUMBA = "{7f77bd1d-90b5-4d44-a3b8-c3b989d72d3c}"
# En Mac, Rumba pregunta con su identificador de aplicación (GetAppId(), en
# browser_updater_client_mac.mm). Con el de arriba se apunta también, para el
# botón de la web (/descargar/mac).
APP_RUMBA_MAC = "com.codingvibe.rumba"
APP_ACTUALIZADOR = "{b724f876-1b2b-412d-ab8e-b251329a3b1e}"
PLATAFORMA = "mac-arm64"
OBJETIVOS = [
    "chrome", "chrome/installer/mac", "chrome/updater/mac/signing",
    "chrome/updater/tools:RumbaUpdaterUtil",
    "chrome/updater/mac:updater_install_script",
    "chrome/updater/mac:browser_install_script",
]


def fallo(texto):
    sys.exit(f"\033[31m{texto}\033[0m")


def paso(texto):
    print(f"\n\033[1m{texto}\033[0m", flush=True)


def ejecutar(*orden, **opciones):
    if subprocess.run(orden, **opciones).returncode:
        fallo(f"Ha fallado: {' '.join(orden[:3])}…")


def numeros(version):
    return tuple(int(n) for n in version.split("."))


# CRX3 (components/crx_file/crx_creator.cc) ----------------------------------

def _campo(numero, datos):
    """Un campo de bytes de protobuf."""
    def varint(n):
        salida = bytearray()
        while n > 127:
            salida.append(n & 127 | 128)
            n >>= 7
        return bytes(salida + bytes([n]))
    return varint(numero << 3 | 2) + varint(len(datos)) + datos


def crear_crx(zip_, crx, clave):
    """Firma `zip_` con la clave RSA `clave` (PKCS#8 en DER)."""
    publica = subprocess.run(
        ["/usr/bin/openssl", "rsa", "-inform", "DER", "-in", clave, "-pubout",
         "-outform", "DER"], check=True, capture_output=True).stdout
    firmado = _campo(1, hashlib.sha256(publica).digest()[:16])
    # openssl solo firma con la clave desde un archivo en PEM: va a una carpeta
    # que solo puede leer el usuario, y se borra.
    with tempfile.TemporaryDirectory() as carpeta:
        pem = os.path.join(carpeta, "clave")
        subprocess.run(["/usr/bin/openssl", "rsa", "-inform", "DER", "-in", clave,
                        "-out", pem], check=True, capture_output=True)
        firmador = subprocess.Popen(
            ["/usr/bin/openssl", "dgst", "-sha256", "-sign", pem],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        firmador.stdin.write(b"CRX3 SignedData\0" + struct.pack("<I", len(firmado))
                             + firmado)
        with open(zip_, "rb") as f:
            shutil.copyfileobj(f, firmador.stdin)
        firma, _ = firmador.communicate()
    if firmador.returncode:
        fallo("No se pudo firmar el paquete.")
    cabecera = (_campo(2, _campo(1, publica) + _campo(2, firma))
                + _campo(10000, firmado))
    with open(zip_, "rb") as f, open(crx, "wb") as salida:
        salida.write(b"Cr24" + struct.pack("<II", 3, len(cabecera)) + cabecera)
        shutil.copyfileobj(f, salida)


def huella_publica(clave):
    publica = subprocess.run(
        ["/usr/bin/openssl", "rsa", "-inform", "DER", "-in", clave, "-pubout",
         "-outform", "DER"], check=True, capture_output=True).stdout
    return base64.b64encode(hashlib.sha256(publica).digest()).decode()


def datos_de(archivo):
    sha = hashlib.sha256()
    with open(archivo, "rb") as f:
        for trozo in iter(lambda: f.read(1 << 20), b""):
            sha.update(trozo)
    print(f"  {os.path.basename(archivo)} "
          f"({os.path.getsize(archivo) / 1e6:.1f} MB)")
    return {"archivo": os.path.basename(archivo), "sha256": sha.hexdigest(),
            "tamano": os.path.getsize(archivo)}


# ----------------------------------------------------------------------------

def poner_version(revision):
    texto = subprocess.run(["git", "-C", SRC, "show", "HEAD:chrome/VERSION"],
                           check=True, capture_output=True, text=True).stdout
    p = dict(linea.split("=") for linea in texto.split())
    parche = int(p["PATCH"]) * 100 + revision
    if parche > 65535:
        fallo(f"El cuarto número ({parche}) no cabe en la versión.")
    nuevo = (f"MAJOR={p['MAJOR']}\nMINOR={p['MINOR']}\nBUILD={p['BUILD']}\n"
             f"PATCH={parche}\n")
    ruta = os.path.join(SRC, "chrome", "VERSION")
    with open(ruta, encoding="ascii") as f:
        actual = f.read()
    if actual != nuevo:
        with open(ruta, "w", encoding="ascii") as f:
            f.write(nuevo)
    return f"{p['MAJOR']}.{p['MINOR']}.{p['BUILD']}.{parche}"


def identidad():
    """La firma «Developer ID Application» del llavero, o RUMBA_IDENTIDAD."""
    salida = subprocess.run(
        ["security", "find-identity", "-v", "-p", "codesigning"],
        check=True, capture_output=True, text=True).stdout
    hay = sorted(set(re.findall(r'"(Developer ID Application: [^"]+)"', salida)))
    pedida = os.environ.get("RUMBA_IDENTIDAD")
    if pedida:
        if pedida not in hay:
            fallo(f"En el llavero no está la firma «{pedida}». "
                  "Quita RUMBA_IDENTIDAD para usar la que haya.")
        return pedida
    if len(hay) != 1:
        fallo(f"Hay {len(hay)} firmas «Developer ID Application» en el llavero: "
              "indica una con RUMBA_IDENTIDAD (docs/compilar-chromium-mac.md).")
    return hay[0]


def leer_datos():
    if not os.path.isfile(DATOS):
        return {"apps": {}}
    with open(DATOS, encoding="utf-8") as f:
        return json.load(f)


def poner(datos, appid, nombre, canal, paquete):
    app = datos["apps"].setdefault(appid, {"nombre": nombre, "canales": {}})
    app["canales"].setdefault(canal, {})[PLATAFORMA] = paquete


def main():
    opciones = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    opciones.add_argument("--canal", required=True, choices=["beta", "estable"])
    opciones.add_argument("--revision", required=True, type=int,
                          choices=range(100), metavar="0-99")
    opciones.add_argument("--servidor", help="destino SSH: usuario@servidor")
    opciones.add_argument(
        "--carpeta-remota",
        default="/var/www/vhosts/rumbabrowser.com/actualizaciones.rumbabrowser.com/actualizaciones")
    opciones.add_argument("--sin-compilar", action="store_true",
                          help="usa el .dmg firmado que ya hay en out/Release")
    o = opciones.parse_args()

    clave = os.path.join(RAIZ, "claves", "crx-rumba.pkcs8.der")
    if not os.path.isfile(clave):
        fallo("Falta claves/crx-rumba.pkcs8.der: cópiala desde el equipo de "
              "Windows (docs/actualizaciones.md, «Claves»).")
    with open(os.path.join(RAIZ, "core", "actualizador", "actualizador.gni"),
              encoding="utf-8") as f:
        esperada = re.search(r'rumba_crx_pkhash = "([^"]+)"', f.read()).group(1)
    if huella_publica(clave) != esperada:
        fallo("Esa clave no es la de Rumba: los equipos rechazarían el paquete.")
    if not o.sin_compilar:
        # Antes de compilar: si falta algo, que se sepa ya.
        os.environ["RUMBA_IDENTIDAD"] = identidad()
        os.environ.setdefault("RUMBA_NOTARIO", "rumba-notario")
        if subprocess.run(["xcrun", "notarytool", "history", "--keychain-profile",
                           os.environ["RUMBA_NOTARIO"]],
                          capture_output=True).returncode:
            fallo("El notario de Apple no responde con las credenciales "
                  f"«{os.environ['RUMBA_NOTARIO']}» "
                  "(docs/compilar-chromium-mac.md).")

    paso("[1/5] Versión")
    version = poner_version(o.revision)
    print(f"  Rumba {version}, canal {o.canal}")
    datos = leer_datos()
    anterior = (datos["apps"].get(APP_RUMBA, {}).get("canales", {})
                .get(o.canal, {}).get(PLATAFORMA))
    if anterior and numeros(anterior["version"]) >= numeros(version):
        fallo(f"En {o.canal} ya está la {anterior['version']}. Sube la revisión.")

    if o.sin_compilar:
        paso("[2/5] Compilar y firmar: no (--sin-compilar)")
    else:
        # Lo que se enseña al actualizar, que va dentro (docs/novedades.md).
        ejecutar(sys.executable, os.path.join(RAIZ, "scripts", "novedades.py"),
                 "--publicar", version)
        paso("[2/5] Compilar")
        aqui = os.path.join(RAIZ, "scripts", "mac")
        ejecutar(os.path.join(aqui, "sincronizar-core.sh"))
        entorno = dict(os.environ, PATH=os.path.join(RAIZ, "depot_tools")
                       + ":" + os.environ["PATH"])
        ejecutar("caffeinate", "-i", "autoninja", "-local_jobs=6", "-C",
                 "out/Release", *OBJETIVOS, cwd=SRC, env=entorno)
        paso("[3/5] Firmar y notarizar")
        ejecutar("caffeinate", "-i", os.path.join(aqui, "empaquetar.sh"))
    firmado = os.path.join(OUT, "firmado")
    dmg = os.path.join(firmado, f"Rumba-{version}.dmg")
    actualizador = os.path.join(firmado, "actualizador.zip")
    for archivo in (dmg, actualizador):
        if not os.path.isfile(archivo):
            fallo(f"Falta {archivo}.")
    if subprocess.run(["xcrun", "stapler", "validate", "-q", dmg]).returncode:
        fallo("El .dmg no está notarizado.")

    paso("[4/5] Paquetes CRX")
    os.makedirs(DESCARGAS, exist_ok=True)
    with zipfile.ZipFile(actualizador) as z:
        info = plistlib.loads(z.read("RumbaUpdater.app/Contents/Info.plist"))
        if ".install" not in z.namelist():
            fallo("El actualizador no lleva .install.")
    version_act = info["CFBundleShortVersionString"]
    crx_rumba = os.path.join(DESCARGAS, f"rumba-{version}-{PLATAFORMA}.crx")
    crx_act = os.path.join(DESCARGAS,
                           f"actualizador-{version_act}-{PLATAFORMA}.crx")
    with tempfile.TemporaryDirectory() as carpeta:
        zip_ = os.path.join(carpeta, "rumba.zip")
        with zipfile.ZipFile(zip_, "w", zipfile.ZIP_STORED) as z:
            z.write(dmg, "Rumba.dmg")  # Ya va comprimido.
        crear_crx(zip_, crx_rumba, clave)
    crear_crx(actualizador, crx_act, clave)
    instalador = f"Rumba-{version}.dmg"
    shutil.copyfile(dmg, os.path.join(DESCARGAS, instalador))

    hoy = datetime.date.today().isoformat()
    paquete = dict(
        datos_de(crx_rumba), version=version, ejecutar="Rumba.dmg", argumentos="",
        publicada=hoy, instalador=instalador)
    poner(datos, APP_RUMBA_MAC, "Rumba para Mac", o.canal, paquete)
    poner(datos, APP_RUMBA, "Rumba", o.canal, paquete)
    poner(datos, APP_ACTUALIZADOR, "Actualizador de Rumba", o.canal, dict(
        datos_de(crx_act), version=version_act, ejecutar="RumbaUpdater.app",
        argumentos="--update", argumentos_sistema="--update --system",
        publicada=hoy))
    with open(DATOS, "w", encoding="utf-8") as f:
        json.dump(datos, f, ensure_ascii=False, indent=2)
        f.write("\n")

    if not o.servidor:
        paso("[5/5] Subir: no (sin --servidor). Todo está en publicaciones/.")
        return
    paso("[5/5] Subir")
    destino = o.carpeta_remota.rstrip("/")
    ejecutar("scp", crx_rumba, crx_act, os.path.join(DESCARGAS, instalador),
             f"{o.servidor}:{destino}/publico/descargas/")
    # Se cambia de golpe, cuando los paquetes ya están.
    json_remoto = f"{destino}/datos/publicaciones.json"
    ejecutar("scp", DATOS, f"{o.servidor}:{json_remoto}.nuevo")
    ejecutar("ssh", o.servidor, "mv {0}.nuevo {0}".format(shlex.quote(json_remoto)))
    print(f"\n\033[32mPublicada Rumba {version} en {o.canal}.\033[0m")


if __name__ == "__main__":
    main()
