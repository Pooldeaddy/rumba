#!/usr/bin/env python3
"""Cambia el nombre del producto (Chromium -> Rumba) en los textos de la interfaz y en sus traducciones.

En Chromium, cada traducción (.xtb) se identifica por una huella del texto original en inglés (.grd).
Si solo se cambiara el .grd, las huellas dejarían de coincidir y toda la interfaz saldría en inglés.
Esta herramienta reescribe el .grd, recalcula cada huella con grit y actualiza los .xtb para que sigan casando.

Uso:  python3 marca.py <ruta a chromium/src>
Debe ejecutarse sobre los archivos originales: aplicar-parches.ps1 los restaura con git antes de llamarla,
y -Revertir los deja como estaban.
"""
import glob
import os
import re
import sys

NOMBRE = 'Rumba'

# Archivos de textos con el nombre del producto, y dónde están sus traducciones.
GRDS = [
    ('chrome/app/chromium_strings.grd', 'chrome/app/resources/chromium_strings_*.xtb'),
    ('components/components_chromium_strings.grd', 'components/strings/components_chromium_strings_*.xtb'),
    # Textos generales (contraseñas, autocompletar, información de la página, avisos de seguridad…) que
    # en las compilaciones sin marca dicen «Chromium».
    ('chrome/app/generated_resources.grd', 'chrome/app/resources/generated_resources_*.xtb'),
    ('components/components_strings.grd', 'components/strings/components_strings_*.xtb'),
    ('components/privacy_sandbox_strings.grd', 'components/strings/privacy_sandbox_strings_*.xtb'),
    ('extensions/strings/extensions_strings.grd', 'extensions/strings/extensions_strings_*.xtb'),
]

# «Chromium» como nombre del navegador. No se toca cuando habla del proyecto o del sistema operativo:
# «The Chromium Authors», «Chromium OS», «ChromiumOS», «the Chromium open source project», chromium.org, ni el enlace al proyecto en
# «Acerca de» («…gracias al proyecto de software libre <enlace>Chromium</enlace>…»).
PATRON = re.compile(r'(?<![\w./-])Chromium(?!\s?OS\b|\s+Authors|\s+open[ -]source|\.org|[\w-]|<ph name="END_LINK_CHROMIUM")')


def cambiar(texto):
    # Lo que va dentro de <ph>…</ph> son marcadores y ejemplos para los traductores: no se ven y se dejan.
    partes = re.split(r'(<ph\b.*?</ph>)', texto, flags=re.S)
    # re.split deja los <ph>…</ph> en las posiciones impares.
    return ''.join(p if i % 2 else PATRON.sub(NOMBRE, p) for i, p in enumerate(partes))


def huellas(src, grd):
    """Devuelve [(nombre, id)] de todos los mensajes del .grd, en orden de documento."""
    sys.path.insert(0, os.path.join(src, 'tools', 'grit'))
    from grit import grd_reader
    from grit.node import message
    # grit evalúa algunas condiciones <if> al leer. Aquí solo importa la lista de mensajes y sus huellas,
    # así que cualquier variable no indicada vale False (como en una compilación de Chromium sin marca).
    class Variables(dict):
        def __contains__(self, clave):
            return True

        def __missing__(self, clave):
            return False

    defines = Variables(_google_chrome=False, _is_chrome_for_testing_branded=False)
    raiz = grd_reader.Parse(os.path.join(src, grd), debug=False, defines=defines, target_platform='win32')
    salida = []
    for nodo in raiz.Preorder():
        if isinstance(nodo, message.MessageNode):
            salida.append((nodo.attrs['name'], nodo.GetCliques()[0].GetMessage().GetId()))
    return salida


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    src = os.path.abspath(sys.argv[1])
    for grd, patron_xtb in GRDS:
        ruta = os.path.join(src, grd)
        if not os.path.exists(ruta):
            print(f'  !!  no existe {grd}; se salta')
            continue
        with open(ruta, encoding='utf-8') as f:
            original = f.read()
        # El .grd y sus partes (<part file="…">), que guardan mensajes en archivos aparte.
        textos = [ruta] + [os.path.join(os.path.dirname(ruta), parte)
                           for parte in re.findall(r'<part\s+file="([^"]+)"', original)]

        antes = huellas(src, grd)
        for archivo in textos:
            with open(archivo, encoding='utf-8') as f:
                contenido = f.read()
            # Solo se cambia el texto de los <message>, no comentarios ni atributos.
            contenido = re.sub(r'(<message\b[^>]*>)(.*?)(</message>)',
                               lambda m: m.group(1) + cambiar(m.group(2)) + m.group(3),
                               contenido, flags=re.S)
            with open(archivo, 'w', encoding='utf-8', newline='') as f:
                f.write(contenido)
        despues = huellas(src, grd)
        if [n for n, _ in antes] != [n for n, _ in despues]:
            raise SystemExit(f'  XX  {grd}: la lista de mensajes ha cambiado; no se tocan las traducciones')
        mapa = {a: d for (_, a), (_, d) in zip(antes, despues) if a != d}

        n_xtb = 0
        for xtb in sorted(glob.glob(os.path.join(src, patron_xtb))):
            with open(xtb, encoding='utf-8') as f:
                contenido = f.read()

            def traducir(m):
                # Solo las traducciones de los textos que han cambiado: las demás pueden hablar del
                # proyecto Chromium y se quedan como están.
                id_viejo = m.group(2)
                if id_viejo not in mapa:
                    return m.group(0)
                return m.group(1) + mapa[id_viejo] + m.group(3) + cambiar(m.group(4)) + m.group(5)

            contenido_nuevo = re.sub(r'(<translation id=")(\d+)(">)(.*?)(</translation>)',
                                     traducir, contenido, flags=re.S)
            if contenido_nuevo != contenido:
                with open(xtb, 'w', encoding='utf-8', newline='') as f:
                    f.write(contenido_nuevo)
                n_xtb += 1
        print(f'  >>  {grd}: {len(mapa)} textos con la marca, {n_xtb} idiomas actualizados')
    return 0


if __name__ == '__main__':
    sys.exit(main())
