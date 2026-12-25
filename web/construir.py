#!/usr/bin/env python3
"""Construye la web de Rumba en todos los idiomas.

Lee fuente/plantilla.html y fuente/textos.py y escribe publicar/<idioma>/index.html,
más estilos.css y marca/. Lo que hay en publicar/ es lo que se sube al servidor
(ver docs/web.md).

Uso:  python web/construir.py
"""
import html
import os
import re
import shutil
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(AQUI, 'fuente'))
from textos import IDIOMAS, NOMBRES, TEXTOS  # noqa: E402

DOMINIO = 'https://rumbabrowser.com'
# El servidor de actualizaciones lleva al instalador de la última Estable
# (docs/actualizaciones.md): al publicar una versión no hay que tocar la web.
DESCARGA = 'https://actualizaciones.rumbabrowser.com/descargar/windows'
DESCARGA_MAC = 'https://actualizaciones.rumbabrowser.com/descargar/mac'
SALIDA = os.path.join(AQUI, 'publicar')


def alternativas():
    lineas = [f'  <link rel="alternate" hreflang="{i}" href="{DOMINIO}/{i}/">'
              for i in IDIOMAS]
    lineas.append(f'  <link rel="alternate" hreflang="x-default" href="{DOMINIO}/">')
    return '\n'.join(lineas)


def menu_idiomas(actual):
    lineas = []
    for i in IDIOMAS:
        marca = ' aria-current="page"' if i == actual else ''
        lineas.append(f'          <li><a href="/{i}/" hreflang="{i}" lang="{i}"{marca}>'
                      f'{NOMBRES[i]}</a></li>')
    return '\n'.join(lineas)


def construir():
    plantilla = open(os.path.join(AQUI, 'fuente', 'plantilla.html'), encoding='utf-8').read()
    claves = set(re.findall(r'\{\{(\w+)\}\}', plantilla))
    base = set(TEXTOS['es'])
    for idioma in IDIOMAS:
        textos = dict(TEXTOS[idioma])
        faltan = (claves - {'lang', 'descarga', 'descarga_mac', 'alternativas', 'menu_idiomas', 'nombre_idioma'}) - set(textos)
        sobran = set(textos) - base
        if faltan or sobran:
            sys.exit(f'{idioma}: faltan {sorted(faltan)}, sobran {sorted(sobran)}')
        # Los títulos van también en atributos: sin comillas sueltas.
        for clave in ('titulo', 'descripcion', 'og_descripcion', 'inicio', 'idioma'):
            textos[clave] = html.escape(textos[clave], quote=True)
        textos.update(lang=idioma, descarga=DESCARGA, descarga_mac=DESCARGA_MAC,
                      alternativas=alternativas(),
                      menu_idiomas=menu_idiomas(idioma), nombre_idioma=NOMBRES[idioma])
        pagina = re.sub(r'\{\{(\w+)\}\}', lambda m: textos[m.group(1)], plantilla)
        carpeta = os.path.join(SALIDA, idioma)
        os.makedirs(carpeta, exist_ok=True)
        with open(os.path.join(carpeta, 'index.html'), 'w', encoding='utf-8', newline='\n') as f:
            f.write(pagina)

    # La raíz: el servidor manda a cada uno a su idioma según el navegador
    # (.htaccess). Esta página solo se ve sin servidor o si eso falla.
    enlaces = '\n'.join(f'    <li><a href="/{i}/" hreflang="{i}" lang="{i}">{NOMBRES[i]}</a></li>'
                        for i in IDIOMAS)
    with open(os.path.join(SALIDA, 'index.html'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(f'''<!doctype html>
<html lang="es">
<head>
  <meta charset="utf-8">
  <meta http-equiv="Content-Security-Policy" content="default-src 'none'; img-src 'self' data:; style-src 'self'; base-uri 'none'; form-action 'none'">
  <meta name="referrer" content="no-referrer">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Rumba</title>
  <meta http-equiv="refresh" content="0; url=/es/">
  <link rel="icon" href="/marca/logo.svg" type="image/svg+xml">
{alternativas()}
</head>
<body>
  <ul>
{enlaces}
  </ul>
</body>
</html>
''')

    shutil.copy(os.path.join(AQUI, 'estilos.css'), SALIDA)
    shutil.copy(os.path.join(AQUI, '.htaccess'), SALIDA)
    shutil.copytree(os.path.join(AQUI, 'marca'), os.path.join(SALIDA, 'marca'), dirs_exist_ok=True)
    print(f'Web construida en {SALIDA}: {", ".join(IDIOMAS)}')


if __name__ == '__main__':
    construir()
