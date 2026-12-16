#!/usr/bin/env python3
"""Une las listas de webs peligrosas en core/escudos/listas/peligrosas.txt.

Uso: peligrosas.py SALIDA CHROMIUM_SRC NOMBRE=ARCHIVO [NOMBRE=ARCHIVO...]

De cada archivo toma un dominio por línea. Deja fuera, para no parar webs buenas por un error de la lista:
  - los sufijos públicos (com.pl, vercel.app...): pararían a todas las webs que cuelgan de ellos;
  - las webs más visitadas, según la lista que trae Chromium.
Quita también los subdominios de un dominio que ya está, porque Rumba para todo lo que cuelga de él.
Lo usa actualizar_escudos.ps1.
"""

import datetime
import pathlib
import re
import sys

DOMINIO = re.compile(r'^(?=.{4,253}$)([a-z0-9_]([a-z0-9_-]{0,61}[a-z0-9_])?\.)+[a-z][a-z0-9-]*[a-z0-9]$')
MINIMO = 1000

# Avisos que hay que repartir con los datos.
AVISOS = {
    'CERT Polska': ['Datos de la lista de avisos de CERT Polska (NASK-PIB), https://cert.pl/en/warning-list/.'],
    'Phishing.Database': [
        'Datos de Phishing.Database, https://github.com/Phishing-Database/Phishing.Database, con licencia MIT:',
        'Copyright (c) 2018-2025 Mitchell Krog, Nissar Chababy and Phishing.Database Contributors.',
        'Permission is hereby granted, free of charge, to any person obtaining a copy of this software and',
        'associated documentation files (the "Software"), to deal in the Software without restriction,',
        'including without limitation the rights to use, copy, modify, merge, publish, distribute,',
        'sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is',
        'furnished to do so, subject to the following conditions: The above copyright notice and this',
        'permission notice shall be included in all copies or substantial portions of the Software.',
        'THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT',
        'NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND',
        'NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,',
        'DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT',
        'OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.',
    ],
}


def lineas(ruta, comentario):
    with open(ruta, encoding='utf-8', errors='replace') as f:
        for linea in f:
            linea = linea.strip().lower()
            if linea and not linea.startswith(comentario):
                yield linea


def padres(dominio):
    while '.' in dominio:
        dominio = dominio.split('.', 1)[1]
        if '.' in dominio:
            yield dominio


def main():
    salida, src = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
    sufijos = set()
    for regla in lineas(src / 'net/base/registry_controlled_domains/effective_tld_names.dat', '//'):
        regla = regla.split()[0]
        if not regla.startswith('!'):
            sufijos.add(regla.removeprefix('*.'))
    populares = set(lineas(src / 'components/url_formatter/spoof_checks/top_domains/domains.list', '#'))
    populares |= {'www.' + p for p in populares}

    todos, avisos = set(), []
    for argumento in sys.argv[3:]:
        nombre, ruta = argumento.split('=', 1)
        dominios = {d for d in lineas(ruta, '#') if DOMINIO.match(d)}
        if len(dominios) < MINIMO:
            sys.exit(f'{nombre}: solo {len(dominios)} dominios; no parece la lista')
        print(f'{nombre}: {len(dominios)} dominios')
        todos |= dominios
        avisos += ['#'] + ['# ' + a for a in AVISOS[nombre]]

    fuera = {d for d in todos if d in sufijos or d in populares}
    if fuera:
        print(f'Fuera por ser sufijos públicos o webs muy visitadas: {len(fuera)} ({", ".join(sorted(fuera)[:20])})')
    todos -= fuera
    finales = sorted(d for d in todos if not any(p in todos for p in padres(d)))

    cabecera = [
        '# Webs peligrosas (estafa y suplantación) para core/escudos/peligrosas.cc.',
        '# Un dominio por línea; también cuentan sus subdominios. Generado por',
        f'# core/herramientas/actualizar_escudos.ps1 el {datetime.date.today()}. Más en listas/LEEME.md.',
        *avisos,
        '#',
        '# Web de prueba de Rumba (no existe): http://peligrosa.rumba.invalid/',
        'peligrosa.rumba.invalid',
    ]
    salida.write_text('\n'.join(cabecera + finales) + '\n', encoding='utf-8', newline='\n')
    print(f'Webs peligrosas: {len(finales)} ({salida.stat().st_size / 1e6:.1f} MB)')


main()
