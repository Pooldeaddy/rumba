#!/usr/bin/env python3
"""Une las listas de webs peligrosas en core/escudos/listas/peligrosas.txt.

Uso: peligrosas.py SALIDA CHROMIUM_SRC NOMBRE=ARCHIVO [NOMBRE=ARCHIVO...]

De cada archivo toma un dominio por línea. Deja fuera, para no parar webs buenas por un error de la lista:
  - los sufijos públicos (com.pl, vercel.app...): pararían a todas las webs que cuelgan de ellos;
  - las webs más visitadas, según la lista que trae Chromium, y sus subdominios.

Phishing.Database guarda además miles de webs buenas que alguien pirateó alguna vez (ayuntamientos, pequeños
negocios...). De ella solo se toman los dominios que parecen creados para engañar: ver `creada_para_enganar`.
Quita también los subdominios de un dominio que ya está, porque Rumba para todo lo que cuelga de él.
Lo usa actualizar_escudos.ps1.
"""

import collections
import datetime
import pathlib
import re
import sys

DOMINIO = re.compile(r'^(?=.{4,253}$)([a-z0-9_]([a-z0-9_-]{0,61}[a-z0-9_])?\.)+[a-z][a-z0-9-]*[a-z0-9]$')
MINIMO = 1000
HIJOS_DE_ALOJAMIENTO = 5

# Sufijos «privados» que en realidad se venden como dominios corrientes (CentralNic y parecidos).
COMO_DOMINIO = set('br.com cn.com co.com com.de com.se de.com eu.com gb.net gr.com hu.net in.net jp.net jpn.com '
                   'mex.com ru.com sa.com se.net uk.com uk.net us.com us.org za.bz za.com ae.org co.nl co.no '
                   'com.ai com.im'.split())

# Terminaciones gratuitas o muy baratas: casi todo lo que hay en la lista con ellas es de usar y tirar.
BARATAS = set('bond buzz cf cfd cyou ga gq icu ml monster quest rest sbs tk top xyz'.split())

# Marcas que se suplantan: las primeras bastan por sí solas; las otras son también palabras corrientes y tienen
# que ir con una palabra de engaño.
MARCAS = re.compile(
    r'paypal|facebook|instagram|whatsapp|microsoft|office365|microsoftonline|hotmail|netflix|amazon(?![ai])|icloud|'
    r'appleid|findmy|coinbase|binance|metamask|trezor|trustwallet|opensea|pancakeswap|uniswap|bbva|caixabank|'
    r'bankinter|unicaja|ibercaja|kutxabank|openbank|wellsfargo|bankofamerica|hsbc|barclays|natwest|halifax-|'
    r'creditagricole|labanquepostale|intesasanpaolo|postepay|sparkasse|commerzbank|steamcommun|roblox|docusign|'
    r'mercadopago|royalmail|ameli-|correos-|-correos|fedex|rakuten|onedrive|sharepoint|linkedin')
AMBIGUAS = re.compile(
    r'apple|santander|sabadell|orange|correos|dhl|usps|\bups\b|\bing\b|chase|steam|ebay|ledger|outlook|movistar|'
    r'vodafone|telegram|discord|tiktok|google|gmail|yahoo|dropbox|adobe|abanca|lacaixa|citi|hacienda|agenciatributaria|'
    r'seguridadsocial|\bdgt\b|endesa|iberdrola|blockchain|wallet|crypto|free-?fire|pubg')
ENGANO = re.compile(
    r'log-?in|sign-?in|log-?on|secur|segur|verif|account|cuenta|soporte|support|confirm|update|actualiz|unlock|'
    r'desbloq|recover|recuper|alert|aviso|billing|factura|invoice|refund|reembols|suspend|restrict|validat|validac|'
    r'acceso|clientes?\b|customer|helpdesk|service-|servic(e|io)s?-|-online|online-|bank|banc|connect|claim|airdrop|'
    r'event|redeem|tracking|paquete|package|entrega|delivery|notific')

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


class Sufijos:
    """La lista de sufijos públicos de Chromium (publicsuffix.org)."""

    def __init__(self, ruta):
        self.todos, self.comodines, self.privados = set(), set(), set()
        privado = False
        for regla in lineas(ruta, '\0'):
            if 'begin private domains' in regla:
                privado = True
            if regla.startswith(('//', '!')):
                continue
            regla = regla.split()[0]
            base = regla.removeprefix('*.')
            self.todos.add(base)
            if regla != base:
                self.comodines.add(base)
            if privado and base not in COMO_DOMINIO:
                self.privados.add(base)

    def es(self, dominio):
        return dominio in self.todos or dominio.partition('.')[2] in self.comodines

    def de(self, dominio):
        """El sufijo público del que cuelga el dominio."""
        for padre in padres(dominio):
            if self.es(padre):
                return padre
        return dominio.rsplit('.', 1)[1]

    def alojado(self, dominio):
        """Si cuelga de un servicio donde cualquiera crea una web (weebly.com, web.app...)."""
        return any(p in self.privados for p in padres(dominio))


def creada_para_enganar(dominio, sufijos):
    """Si el propio nombre delata una web hecha para engañar, y no una web buena que piratearon."""
    sufijo = sufijos.de(dominio)
    nombre = dominio.removesuffix('.' + sufijo).replace('.', '-')
    if MARCAS.fullmatch(nombre) and sufijo not in BARATAS:
        return False  # amazon.ie: suele ser de la propia marca.
    # En github.io hay muchas páginas personales con prácticas de programación: hace falta algo más.
    if sufijos.alojado(dominio) and sufijo != 'github.io':
        return True
    if sufijo in BARATAS:
        return True
    return bool(MARCAS.search(nombre) or (AMBIGUAS.search(nombre) and ENGANO.search(nombre)))


def main():
    salida, src = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
    sufijos = Sufijos(src / 'net/base/registry_controlled_domains/effective_tld_names.dat')
    populares = set(lineas(src / 'components/url_formatter/spoof_checks/top_domains/domains.list', '#'))

    todos, avisos = set(), []
    for argumento in sys.argv[3:]:
        nombre, ruta = argumento.split('=', 1)
        dominios = {d for d in lineas(ruta, '#') if DOMINIO.match(d)}
        if len(dominios) < MINIMO:
            sys.exit(f'{nombre}: solo {len(dominios)} dominios; no parece la lista')
        print(f'{nombre}: {len(dominios)} dominios')
        if nombre == 'Phishing.Database':
            dominios = {d for d in dominios if creada_para_enganar(d, sufijos)}
            # Un alojado con muchos subdominios en la lista es a su vez un alojamiento compartido: él no, ellos sí.
            hijos = collections.Counter(d.partition('.')[2] for d in dominios)
            dominios -= {d for d in dominios if hijos[d] >= HIJOS_DE_ALOJAMIENTO and sufijos.alojado(d)}
            print(f'  creados para engañar: {len(dominios)}; el resto no se usa')
        todos |= dominios
        avisos += ['#'] + ['# ' + a for a in AVISOS[nombre]]

    # Una web muy visitada que además es un alojamiento (weebly.com) está en los sufijos públicos: lo que
    # cuelga de ella sí se para.
    def visitada(d):
        if d in populares:
            return True
        return any(p in populares and not sufijos.es(p) for p in padres(d))

    razones = {
        'sufijos públicos': {d for d in todos if sufijos.es(d)},
        'webs muy visitadas': {d for d in todos if visitada(d)},
    }
    for razon, fuera in razones.items():
        if fuera:
            print(f'Fuera por ser {razon}: {len(fuera)} ({", ".join(sorted(fuera)[:8])}...)')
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
