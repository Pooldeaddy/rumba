#!/usr/bin/env python3
"""Construye la web de Rumba en todos los idiomas.

Lee fuente/plantilla.html y fuente/textos.py y escribe publicar/<idioma>/index.html
y publicar/<idioma>/novedades/index.html (con los textos del navegador, de
core/novedades/novedades.json), más estilos.css y marca/. Lo que hay en publicar/ es lo que se sube al servidor
(ver docs/web.md).

Uso:  python web/construir.py
"""
import datetime
import html
import json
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
NOVEDADES = os.path.join(AQUI, '..', 'core', 'novedades', 'novedades.json')
MESES = {
    'es': 'enero febrero marzo abril mayo junio julio agosto septiembre octubre noviembre diciembre',
    'en': 'January February March April May June July August September October November December',
    'pt': 'janeiro fevereiro março abril maio junho julho agosto setembro outubro novembro dezembro',
    'fr': 'janvier février mars avril mai juin juillet août septembre octobre novembre décembre',
    'de': 'Januar Februar März April Mai Juni Juli August September Oktober November Dezember',
}
FECHA = {'es': '{d} de {m} de {a}', 'en': '{m} {d}, {a}', 'pt': '{d} de {m} de {a}',
         'fr': '{d} {m} {a}', 'de': '{d}. {m} {a}'}
# Lo que pone el guion; el resto de {{…}} de la plantilla sale de textos.py.
PUESTAS = {'lang', 'ruta', 'portada', 'descarga', 'descarga_mac', 'alternativas',
           'menu_idiomas', 'nombre_idioma'}


def alternativas(ruta=''):
    lineas = [f'  <link rel="alternate" hreflang="{i}" href="{DOMINIO}/{i}/{ruta}">'
              for i in IDIOMAS]
    # La raíz manda a cada uno a su idioma; las novedades no tienen una así.
    general = f'/en/{ruta}' if ruta else '/'
    lineas.append(f'  <link rel="alternate" hreflang="x-default" href="{DOMINIO}{general}">')
    return '\n'.join(lineas)


def menu_idiomas(actual, ruta=''):
    lineas = []
    for i in IDIOMAS:
        marca = ' aria-current="page"' if i == actual else ''
        lineas.append(f'          <li><a href="/{i}/{ruta}" hreflang="{i}" lang="{i}"{marca}>'
                      f'{NOMBRES[i]}</a></li>')
    return '\n'.join(lineas)


def fecha(texto, idioma):
    d = datetime.date.fromisoformat(texto)
    return FECHA[idioma].format(d=d.day, m=MESES[idioma].split()[d.month - 1], a=d.year)


def novedades(idioma, textos):
    """El <main> de la página de novedades: las versiones ya publicadas."""
    with open(NOVEDADES, encoding='utf-8') as f:
        versiones = [v for v in json.load(f)['versiones'] if v['fecha']]
    e = html.escape
    lineas = ['<main class="novedades">', '  <div class="ancho">',
              f'    <h1>{e(textos["novedades_h1"])}</h1>',
              f'    <p class="intro">{e(textos["novedades_intro"])}</p>']
    for v in versiones:
        corta = v['version'].split('.')[-1]
        lineas += [f'    <section id="v{corta}">',
                   f'      <h2>{textos["version"]} {corta}</h2>',
                   f'      <p class="fecha"><time datetime="{v["fecha"]}">{fecha(v["fecha"], idioma)}</time></p>']
        for clase in ('nuevo', 'corregido'):
            if not v[clase]:
                continue
            lineas += [f'      <h3>{textos[clase]}</h3>', '      <ul>']
            for punto in v[clase]:
                solo = {'windows': 'Windows', 'mac': 'Mac'}.get(punto.get('solo'))
                marca = f' <small>{solo}</small>' if solo else ''
                if 'titulo' in punto:
                    lineas.append(f'        <li><b>{e(punto["titulo"][idioma])}{marca}</b> '
                                  f'<span>{e(punto["texto"][idioma])}</span></li>')
                else:
                    lineas.append(f'        <li>{e(punto["texto"][idioma])}{marca}</li>')
            lineas.append('      </ul>')
        lineas.append('    </section>')
    return '\n'.join(lineas + ['  </div>', '</main>'])


def rellenar(plantilla, textos, idioma, ruta=''):
    textos = dict(textos, lang=idioma, ruta=ruta, portada=f'/{idioma}/' if ruta else '',
                  descarga=DESCARGA, descarga_mac=DESCARGA_MAC,
                  alternativas=alternativas(ruta), menu_idiomas=menu_idiomas(idioma, ruta),
                  nombre_idioma=NOMBRES[idioma])
    carpeta = os.path.join(SALIDA, idioma, ruta)
    os.makedirs(carpeta, exist_ok=True)
    with open(os.path.join(carpeta, 'index.html'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(re.sub(r'\{\{(\w+)\}\}', lambda m: textos[m.group(1)], plantilla))


def construir():
    plantilla = open(os.path.join(AQUI, 'fuente', 'plantilla.html'), encoding='utf-8').read()
    claves = set(re.findall(r'\{\{(\w+)\}\}', plantilla))
    base = set(TEXTOS['es'])
    for idioma in IDIOMAS:
        textos = dict(TEXTOS[idioma])
        faltan = claves - PUESTAS - set(textos)
        sobran = set(textos) - base
        if faltan or sobran:
            sys.exit(f'{idioma}: faltan {sorted(faltan)}, sobran {sorted(sobran)}')
        # Los títulos van también en atributos: sin comillas sueltas.
        for clave in ('titulo', 'descripcion', 'og_descripcion', 'inicio', 'idioma'):
            textos[clave] = html.escape(textos[clave], quote=True)
        rellenar(plantilla, textos, idioma)
        # La misma cabecera y el mismo pie, con las novedades en medio.
        titulo = html.escape(textos['novedades_h1'], quote=True)
        intro = html.escape(textos['novedades_intro'], quote=True)
        cuerpo = novedades(idioma, textos)
        rellenar(re.sub(r'<main>.*</main>', lambda m: cuerpo, plantilla, flags=re.S),
                 dict(textos, titulo=titulo, descripcion=intro, og_descripcion=intro),
                 idioma, 'novedades/')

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
