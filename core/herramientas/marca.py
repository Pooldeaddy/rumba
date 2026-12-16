#!/usr/bin/env python3
"""Cambia el nombre del producto (Chromium y Chrome -> Rumba) en los textos de la interfaz y en sus traducciones.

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


# Textos que se sustituyen enteros, en inglés y en todos los idiomas: el editor de Rumba. Es lo que
# muestran «Acerca de» y la lista de aplicaciones instaladas de Windows (el instalador lo toma de
# IDS_ABOUT_VERSION_COMPANY_NAME). Los créditos de Chromium siguen en chrome://credits y en «Acerca de».
EDITOR = 'Codingvibe'
FIJOS = {
    'IDS_ABOUT_VERSION_COMPANY_NAME': EDITOR,
    'IDS_ABOUT_VERSION_COPYRIGHT': 'Copyright <ph name="YEAR">{0,date,y}<ex>2016</ex></ph> ' + EDITOR + '.',
    'IDS_FRIENDLY_COMPANY_NAME': EDITOR,
}
# «Chrome» como nombre del navegador, que aparece en muchos textos aunque la compilación no lleve
# marca («IA en Chrome», «Personalizar Chrome», «Chrome bloqueará…»). Se respetan los nombres que
# no son el navegador: Chrome Web Store, Google Chrome, Chrome Enterprise, ChromeOS, las aplicaciones
# de Chrome, Chrome Remote Desktop, el programa de certificados raíz y la gestión en la nube.
PATRON_CHROME = re.compile(
    r'(?<![\w./-])(?<!Google )(?<!Google\xa0)Chrome(?![\w-])'
    r'(?!\s+(?:Web\s+Store|Enterprise|OS\b|Apps?\b|apps?\b|Remote\s+Desktop|Root|Browser\s+Cloud|for\s+Testing))')

FIJOS_XTB = {
    'IDS_ABOUT_VERSION_COMPANY_NAME': EDITOR,
    'IDS_ABOUT_VERSION_COPYRIGHT': 'Copyright <ph name="YEAR" /> ' + EDITOR + '.',
}

# Textos propios de Rumba que se sustituyen enteros. Van en inglés (el .grd) y en español; los demás
# idiomas se quedan con el inglés hasta que se traduzcan.
TEXTOS = {
    # Ajustes: la sección de perfil (nombre, foto, importar) se llamaba «Tú y Google».
    'IDS_SETTINGS_PEOPLE': (
        'You and Rumba',
        'Tú y Rumba'),
    # Escudos. Chromium usa el filtro de anuncios solo en las webs con «anuncios intrusivos o
    # engañosos»; en Rumba son los escudos y actúan en todas.
    # Ajustes > Privacidad > Ajustes de sitios > Anuncios.
    'IDS_SITE_SETTINGS_TYPE_ADS': (
        'Shields (ads and trackers)',
        'Escudos (anuncios y rastreadores)'),
    'IDS_SITE_SETTINGS_TYPE_ADS_MID_SENTENCE': (
        'shields',
        'escudos'),
    'IDS_SETTINGS_TAG_SITE_SETTINGS_ADS': (
        'adblock, ads, trackers, shields, banners, popups, spam, block',
        'adblock, anuncios, rastreadores, escudos, publicidad, bloquear'),
    'IDS_SETTINGS_SITE_SETTINGS_ADS_DESCRIPTION': (
        "Rumba's shields block ads and trackers on every site. If a site doesn't work properly, you can turn them off just for that site.",
        'Los escudos de Rumba bloquean anuncios y rastreadores en todas las webs. Si una web no funciona bien, puedes quitarlos solo en ella.'),
    'IDS_SETTINGS_SITE_SETTINGS_ADS_BLOCKED': (
        'Block ads and trackers (shields on)',
        'Bloquear anuncios y rastreadores (escudos activados)'),
    'IDS_SETTINGS_SITE_SETTINGS_ADS_ALLOWED': (
        "Don't block ads (shields off)",
        'No bloquear anuncios (escudos quitados)'),
    'IDS_SETTINGS_SITE_SETTINGS_ADS_BLOCKED_EXCEPTIONS': (
        'Shields on',
        'Con los escudos activados'),
    'IDS_SETTINGS_SITE_SETTINGS_ADS_ALLOWED_EXCEPTIONS': (
        'Shields off',
        'Con los escudos quitados'),
    # Ajustes de una web concreta.
    'IDS_SETTINGS_SITE_SETTINGS_ADS_BLOCK_BLOCKLISTED_SINGULAR': (
        'Block ads and trackers',
        'Bloquear anuncios y rastreadores'),
    'IDS_SETTINGS_SITE_SETTINGS_ADS_BLOCK_NOT_BLOCKLISTED_SINGULAR': (
        'Block ads and trackers',
        'Bloquear anuncios y rastreadores'),
    # Información de la página (el candado).
    'IDS_PAGE_INFO_PERMISSION_ADS_SUBTITLE': (
        "Rumba's shields",
        'Escudos de Rumba'),
    # Aviso del icono de anuncios bloqueados, en la barra de direcciones.
    'IDS_BLOCKED_ADS_PROMPT_EXPLANATION': (
        "Rumba's shields blocked ads and trackers on this site.",
        'Los escudos de Rumba han bloqueado anuncios y rastreadores en esta web.'),
    'IDS_ALWAYS_ALLOW_ADS': (
        'Turn off shields on this site',
        'Quitar los escudos en esta web'),
}
FIJOS.update({n: en for n, (en, es) in TEXTOS.items()})


def fijo_xtb(nombre, idioma):
    """Texto fijo de un mensaje en un idioma, o None si se traduce con cambiar()."""
    if nombre in TEXTOS:
        en, es = TEXTOS[nombre]
        return es if idioma.split('-')[0] == 'es' else en
    return FIJOS_XTB.get(nombre)


def cambiar(texto):
    # Lo que va dentro de <ph>…</ph> son marcadores y ejemplos para los traductores: no se ven y se dejan.
    partes = re.split(r'(<ph\b.*?</ph>)', texto, flags=re.S)

    def marca(p):
        # Las páginas internas se llaman rumba:// (docs/direcciones-rumba.md). Los enlaces van dentro
        # de <ph> y siguen siendo chrome://, que es como las abre el navegador.
        p = p.replace('chrome://', 'rumba://')
        return PATRON_CHROME.sub(NOMBRE, PATRON.sub(NOMBRE, p))

    # re.split deja los <ph>…</ph> en las posiciones impares.
    return ''.join(p if i % 2 else marca(p) for i, p in enumerate(partes))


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
            def mensaje(m):
                nombre = re.search(r'\bname="([^"]+)"', m.group(1))
                if nombre and nombre.group(1) in FIJOS:
                    antes = re.match(r'\s*', m.group(2)).group(0)
                    despues = re.search(r'\s*$', m.group(2)).group(0)
                    return m.group(1) + antes + FIJOS[nombre.group(1)] + despues + m.group(3)
                return m.group(1) + cambiar(m.group(2)) + m.group(3)

            contenido = re.sub(r'(<message\b[^>]*>)(.*?)(</message>)', mensaje, contenido, flags=re.S)
            with open(archivo, 'w', encoding='utf-8', newline='') as f:
                f.write(contenido)
        despues = huellas(src, grd)
        if [n for n, _ in antes] != [n for n, _ in despues]:
            raise SystemExit(f'  XX  {grd}: la lista de mensajes ha cambiado; no se tocan las traducciones')
        mapa = {a: d for (_, a), (_, d) in zip(antes, despues) if a != d}
        nombres = {a: n for (n, a) in antes if a in mapa}

        n_xtb = 0
        for xtb in sorted(glob.glob(os.path.join(src, patron_xtb))):
            with open(xtb, encoding='utf-8') as f:
                contenido = f.read()
            idioma = re.search(r'_([A-Za-z0-9-]+)\.xtb$', xtb).group(1)
            fijos = {a: t for a, n in nombres.items() if (t := fijo_xtb(n, idioma)) is not None}

            patron_tr = r'(<translation id=")(\d+)(">)(.*?)(</translation>)'
            # Dos textos distintos pueden quedar iguales (por ejemplo, los dos IDS_ABOUT_VERSION_COMPANY_NAME
            # pasan a «Codingvibe»): tendrían el mismo id y grit no admite dos traducciones con el mismo.
            vistos = {m.group(2) for m in re.finditer(patron_tr, contenido, flags=re.S) if m.group(2) not in mapa}

            def traducir(m):
                # Solo las traducciones de los textos que han cambiado: las demás pueden hablar del
                # proyecto Chromium y se quedan como están.
                id_viejo = m.group(2)
                if id_viejo not in mapa:
                    return m.group(0)
                id_nuevo = mapa[id_viejo]
                if id_nuevo in vistos:
                    return ''
                vistos.add(id_nuevo)
                texto = fijos[id_viejo] if id_viejo in fijos else cambiar(m.group(4))
                return m.group(1) + id_nuevo + m.group(3) + texto + m.group(5)

            contenido_nuevo = re.sub(patron_tr, traducir, contenido, flags=re.S)
            if contenido_nuevo != contenido:
                with open(xtb, 'w', encoding='utf-8', newline='') as f:
                    f.write(contenido_nuevo)
                n_xtb += 1
        print(f'  >>  {grd}: {len(mapa)} textos con la marca, {n_xtb} idiomas actualizados')
    return 0


if __name__ == '__main__':
    sys.exit(main())
