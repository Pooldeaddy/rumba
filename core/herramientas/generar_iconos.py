#!/usr/bin/env python3
"""Genera los iconos de Rumba a partir de core/marca/logo.svg (y logo-mac.svg para Mac).

Para cada icono de Chromium de la lista, lee sus tamaños en chromium/src y dibuja el logotipo con esos
mismos tamaños, usando Edge (o cualquier Chromium) en modo sin ventana. El resultado va a
parches/archivos/<misma ruta>, de donde lo copia aplicar-parches.ps1.

En Mac también genera app.icns y el icono de macOS 26 (AppIcon.icon, para Icon Composer). El
Assets.car que usa el .app solo se puede compilar en un Mac: scripts/mac/generar-assets-car.sh.

Uso:  python3 generar_iconos.py <raíz del proyecto> [--mac | --documentos | --paginas] [ruta a msedge.exe o chrome.exe]
      Con --mac, solo los de Mac; con --documentos, solo los de .html y .pdf en Windows; con --paginas,
      solo los de las páginas internas (perfiles, elección de buscador, Versión…).
"""
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time

# El de la pestaña de las páginas internas.
FAVICONS = [
    'components/resources/default_100_percent/chromium/favicon_product.png',
    'components/resources/default_200_percent/chromium/favicon_product.png',
]

ICONOS = FAVICONS + [
    # Logotipos de la interfaz (pestaña nueva, Acerca de, diálogos…)
    'chrome/app/theme/chromium/product_logo_16.png',
    'chrome/app/theme/chromium/product_logo_24.png',
    'chrome/app/theme/chromium/product_logo_48.png',
    'chrome/app/theme/chromium/product_logo_64.png',
    'chrome/app/theme/chromium/product_logo_128.png',
    'chrome/app/theme/chromium/product_logo_256.png',
    'chrome/app/theme/default_100_percent/chromium/product_logo_16.png',
    'chrome/app/theme/default_100_percent/chromium/product_logo_32.png',
    'chrome/app/theme/default_200_percent/chromium/product_logo_16.png',
    'chrome/app/theme/default_200_percent/chromium/product_logo_32.png',
    # Icono de la pestaña nueva
    'chrome/app/theme/default_100_percent/common/favicon_ntp.png',
    'chrome/app/theme/default_200_percent/common/favicon_ntp.png',
    # Windows: icono del ejecutable, de la lista de aplicaciones y mosaicos del menú Inicio
    'chrome/app/theme/chromium/win/chromium.ico',
    'chrome/app/theme/chromium/win/app_list.ico',
    'chrome/app/theme/chromium/win/tiles/Logo.png',
    'chrome/app/theme/chromium/win/tiles/SmallLogo.png',
    # Icono del instalador (mini_installer.exe)
    'chrome/installer/mini_installer/mini_installer.ico',
]

# Windows: los archivos que abre Rumba (.html y .pdf), en el Explorador y en «Aplicaciones
# predeterminadas». (ruta, dibujo de core/marca)
DOCUMENTOS = [
    ('chrome/app/theme/chromium/win/chromium_doc.ico', 'documento.svg'),
    ('chrome/app/theme/chromium/win/chromium_pdf.ico', 'documento-pdf.svg'),
]

# Mac: el logotipo dentro del cuadrado redondeado de macOS (logo-mac.svg).
ICONOS_MAC = [
    'chrome/app/theme/chromium/mac/Assets.xcassets/AppIcon.appiconset/appicon_16.png',
    'chrome/app/theme/chromium/mac/Assets.xcassets/AppIcon.appiconset/appicon_32.png',
    'chrome/app/theme/chromium/mac/Assets.xcassets/AppIcon.appiconset/appicon_64.png',
    'chrome/app/theme/chromium/mac/Assets.xcassets/AppIcon.appiconset/appicon_128.png',
    'chrome/app/theme/chromium/mac/Assets.xcassets/AppIcon.appiconset/appicon_256.png',
    'chrome/app/theme/chromium/mac/Assets.xcassets/AppIcon.appiconset/appicon_512.png',
    'chrome/app/theme/chromium/mac/Assets.xcassets/AppIcon.appiconset/appicon_1024.png',
    'chrome/app/theme/chromium/mac/Assets.xcassets/Icon.iconset/icon_256x256.png',
    'chrome/app/theme/chromium/mac/Assets.xcassets/Icon.iconset/icon_256x256@2x.png',
]
ICNS = 'chrome/app/theme/chromium/mac/app.icns'

# Iconos vectoriales del producto (formato .icon de Chromium): la barra de direcciones en las
# páginas internas, avisos, menús y diálogos. (ruta, lienzo, margen, en color)
# Los de un solo color se tiñen con el color del tema: la parte de arriba de la ola va más clara.
VECTORIALES = [
    ('components/vector_icons/chromium/product.icon', 24, 2, False),
    ('components/vector_icons/chromium/product_refresh.icon', 24, 0, True),
    ('components/omnibox/browser/vector_icons/chrome_product.icon', 24, 2, False),
    ('ui/message_center/vector_icons/chrome_product.icon', 24, 2, False),
    ('ui/message_center/vector_icons/product_old.icon', 24, 2, False),
    ('components/omnibox/browser/vector_icons/product_chrome_refresh_old.icon', 15, 1.25, False),
    ('components/omnibox/browser/vector_icons/product_old.icon', 32, 2, False),
    ('chrome/app/vector_icons/chrome_product.icon', 16, 1.33, False),
    ('chrome/app/vector_icons/browser_logo_old.icon', 16, 1.33, False),
]


# Logotipo de las páginas internas (Configuración, Extensiones…) en modo oscuro; en modo claro
# usan product_logo, que ya es el de Rumba.
SVG_LOGOS = [
    ('ui/webui/resources/images/chrome_logo_dark.svg', 24),
    # Perfiles, elección de buscador, primer arranque y navegador predeterminado.
    ('chrome/app/theme/chromium/product_logo.svg', 256),
]

# Los de la caja de búsqueda de las páginas, de un solo color: se usan de máscara.
SVG_MONO = [
    'ui/webui/resources/cr_components/searchbox/icons/chrome_product_cr23.svg',
    'ui/webui/resources/cr_components/searchbox/icons/chrome_product_cr23_old.svg',
]

# El mismo logotipo, que aparece creciendo (primer arranque). Ocupa la mitad del lienzo.
SVG_ANIMADO = 'chrome/app/theme/chromium/product_logo_animation.svg'

# Logotipo con el nombre: (ruta, dibujo de core/marca). Conservan el tamaño del de Chromium.
CON_NOMBRE = [
    (f'{carpeta}/default_{escala}_percent/chromium/{nombre}{blanco}.png',
     'logotipo-blanco.svg' if blanco else 'logotipo-oscuro.svg')
    for carpeta, nombre in (('chrome/app/theme', 'product_logo_name_22'), ('components/resources', 'product_logo'))
    for escala in (100, 200) for blanco in ('', '_white')
]

# Sin color, para la bandeja del sistema.
BANDEJA = 'chrome/app/theme/chromium/product_logo_22_mono.png'

# Ilustración con el icono dentro: se dibuja encima el de Rumba. (ruta, centro x, centro y, radio)
ILUSTRACION = ('chrome/browser/resources/intro/images/refresh_showcase_illustration_chromium.png', 400, 596, 121)

OLA_ABAJO = 'M.36 56C17 40 33 40 50 56S83 72 99.64 56A50 50 0 0 1 .36 56Z'
OLA_ARRIBA = 'M.36 56C17 40 33 40 50 56S83 72 99.64 56A50 50 0 1 0 .36 56Z'


def svg_mono(lado, margen, color='#000'):
    """La ola sin color: la mitad de arriba, a medio tono."""
    e = (lado - 2 * margen) / 100
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{lado}" height="{lado}" viewBox="0 0 {lado} {lado}">'
            f'<g fill="{color}" transform="translate({margen} {margen}) scale({e:g})">'
            f'<path fill-opacity=".5" d="{OLA_ARRIBA}"/><path d="{OLA_ABAJO}"/></g></svg>\n')


SVG_ANIMACION = f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 160">
  <!-- Rumba · el icono de la ola, que aparece creciendo -->
  <g transform="translate(80 80)">
    <g opacity="0">
      <animate attributeName="opacity" values="0;1" dur="0.4s" fill="freeze"/>
      <animateTransform attributeName="transform" type="scale" values="0.6;1.06;1" keyTimes="0;0.6;1"
          calcMode="spline" keySplines="0.5 0.35 0.15 1;0.5 0.35 0.15 1" dur="0.9s" fill="freeze"/>
      <g transform="scale(0.8) translate(-50 -50)">
        <path fill="#FF6B57" d="{OLA_ARRIBA}"/>
        <path fill="#6E56F7" d="{OLA_ABAJO}"/>
      </g>
    </g>
  </g>
</svg>
"""


def icono_vectorial(lienzo, margen, color):
    """La ola de logo.svg (círculo de radio 50 partido por la curva) en el formato .icon."""
    e = (lienzo - 2 * margen) / 100

    def p(x, y):
        return f'{margen + x * e:.2f}f, {margen + y * e:.2f}f'

    radio = f'{50 * e:.2f}f'
    # La curva corta el círculo en (0.36, 56) y (99.64, 56); «S 83 72» es «C 67 72 83 72».
    ola = [f'MOVE_TO, {p(0.36, 56)},',
           f'CUBIC_TO, {p(17, 40)}, {p(33, 40)}, {p(50, 56)},',
           f'CUBIC_TO, {p(67, 72)}, {p(83, 72)}, {p(99.64, 56)},']
    arriba = ola + [f'ARC_TO, {radio}, {radio}, 0, 1, 0, {p(0.36, 56)},', 'CLOSE,']
    abajo = ola + [f'ARC_TO, {radio}, {radio}, 0, 0, 1, {p(0.36, 56)},', 'CLOSE,']
    lineas = ['// Rumba: generado por core/herramientas/generar_iconos.py a partir de core/marca/logo.svg.',
              '', f'CANVAS_DIMENSIONS, {lienzo},']
    if color:
        lineas += ['PATH_COLOR_ARGB, 0xFF, 0xFF, 0x6B, 0x57,'] + arriba
        lineas += ['NEW_PATH,', 'PATH_COLOR_ARGB, 0xFF, 0x6E, 0x56, 0xF7,'] + abajo
    else:
        lineas += ['PATH_COLOR_ALPHA, 0x80,'] + arriba + ['NEW_PATH,'] + abajo
    return '\n'.join(lineas) + '\n'

# Tipos de imagen del .icns, todos en PNG: (tipo, lado en píxeles).
TIPOS_ICNS = [(b'icp4', 16), (b'ic11', 32), (b'icp5', 32), (b'ic12', 64), (b'ic07', 128),
              (b'ic13', 256), (b'ic08', 256), (b'ic14', 512), (b'ic09', 512), (b'ic10', 1024)]

# macOS 26 (Icon Composer): fondo blanco (gris oscuro con el sistema en oscuro) y la esfera como
# capa; el sistema pone la forma, las luces y la variante tintada.
ICON_COMPOSER = 'chrome/app/theme/chromium/mac/AppIcon.icon'
ICON_JSON = """{
  "fill-specializations" : [
    {
      "value" : {
        "solid" : "srgb:1.00000,1.00000,1.00000,1.00000"
      }
    },
    {
      "appearance" : "dark",
      "value" : {
        "solid" : "srgb:0.10588,0.09804,0.13333,1.00000"
      }
    }
  ],
  "groups" : [
    {
      "layers" : [
        {
          "image-name" : "esfera.svg",
          "name" : "esfera"
        }
      ],
      "shadow" : {
        "kind" : "neutral",
        "opacity" : 0.5
      },
      "translucency" : {
        "enabled" : false,
        "value" : 0.5
      }
    }
  ],
  "supported-platforms" : {
    "squares" : "shared"
  }
}
"""
# Solo trazos sencillos: actool no entiende <clipPath> y deja el icono vacío, sin avisar.
ESFERA_SVG = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1024 1024" width="1024" height="1024">
  <circle cx="512" cy="512" r="409.60" fill="#FF6B57"/>
  <path d="M105.07 558.66 C243.34 430.08 373.62 430.92 512.00 561.15 C650.14 691.18 780.24 692.21 918.25 564.28 A409.60 409.60 0 0 1 105.07 558.66 Z" fill="#6E56F7"/>
</svg>
"""

NAVEGADORES = [
    r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe',
    r'C:\Program Files\Microsoft\Edge\Application\msedge.exe',
    r'C:\Program Files\Google\Chrome\Application\chrome.exe',
]


def tam_png(datos):
    return struct.unpack('>II', datos[16:24])


def tams_ico(datos):
    _, _, n = struct.unpack('<HHH', datos[:6])
    tams = []
    for i in range(n):
        w, h = datos[6 + 16 * i], datos[7 + 16 * i]
        tams.append((w or 256, h or 256))
    return sorted(set(tams))


def dibujar(navegador, svg, tam, tmp):
    html = os.path.join(tmp, f'logo_{tam}.html')
    png = os.path.join(tmp, f'logo_{tam}.png')
    with open(html, 'w', encoding='utf-8') as f:
        f.write('<!doctype html><html><head><style>html,body{margin:0;padding:0;background:transparent;'
                f'overflow:hidden}}img{{display:block;width:{tam}px;height:{tam}px}}</style></head>'
                f'<body><img src="file:///{svg.replace(os.sep, "/")}"></body></html>')
    subprocess.run([navegador, '--headless=new', '--disable-gpu', '--hide-scrollbars',
                    f'--user-data-dir={os.path.join(tmp, "perfil")}', '--default-background-color=00000000',
                    f'--window-size={tam},{tam}', f'--screenshot={png}', 'file:///' + html.replace(os.sep, '/')],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=120)
    # msedge.exe puede volver antes de que su proceso hijo termine de guardar la imagen.
    limite = time.time() + 30
    while time.time() < limite:
        if os.path.exists(png) and os.path.getsize(png) > 0:
            time.sleep(0.3)
            break
        time.sleep(0.2)
    with open(png, 'rb') as f:
        datos = f.read()
    if tam_png(datos) != (tam, tam):
        raise SystemExit(f'El navegador devolvió {tam_png(datos)} en vez de {tam}x{tam}')
    return datos


def dibujar_pagina(navegador, cuerpo, ancho, alto, tmp):
    """PNG de `cuerpo` (HTML) sobre fondo transparente."""
    html = os.path.join(tmp, 'pagina.html')
    png = os.path.join(tmp, 'pagina.png')
    if os.path.exists(png):
        os.remove(png)
    with open(html, 'w', encoding='utf-8') as f:
        f.write('<!doctype html><meta charset="utf-8"><style>body{margin:0;overflow:hidden}'
                'body>*{position:absolute;left:0;top:0}</style>' + cuerpo)
    subprocess.run([navegador, '--headless=new', '--disable-gpu', '--hide-scrollbars',
                    f'--user-data-dir={os.path.join(tmp, "perfil")}', '--default-background-color=00000000',
                    f'--window-size={ancho},{alto}', f'--screenshot={png}', 'file:///' + html.replace(os.sep, '/')],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=120)
    limite = time.time() + 30
    while not (os.path.exists(png) and os.path.getsize(png)) and time.time() < limite:
        time.sleep(0.2)
    time.sleep(0.3)
    with open(png, 'rb') as f:
        datos = f.read()
    if tam_png(datos) != (ancho, alto):
        raise SystemExit(f'El navegador devolvió {tam_png(datos)} en vez de {ancho}x{alto}')
    return datos


def logos_de_paginas(raiz, src, destino, navegador, tmp):
    with open(os.path.join(raiz, 'core', 'marca', 'logo.svg'), encoding='utf-8') as f:
        logo = f.read()
    for rel, lado in SVG_LOGOS:
        escribir(destino, rel, re.sub(r'width="\d+" height="\d+"', f'width="{lado}" height="{lado}"', logo,
                                      count=1).encode('utf-8'))
        print(f'  >>  {rel} (svg)')
    for rel in SVG_MONO:
        escribir(destino, rel, svg_mono(16, 1).encode('utf-8'))
        print(f'  >>  {rel} (svg)')
    escribir(destino, SVG_ANIMADO, SVG_ANIMACION.encode('utf-8'))
    print(f'  >>  {SVG_ANIMADO} (svg)')
    for rel, dibujo in CON_NOMBRE:
        with open(os.path.join(src, rel), 'rb') as f:
            ancho, alto = tam_png(f.read())
        with open(os.path.join(raiz, 'core', 'marca', dibujo), encoding='utf-8') as f:
            cuerpo = re.sub(r'width="\d+" height="\d+"',
                            f'width="{ancho}" height="{alto}" preserveAspectRatio="xMinYMid"', f.read(), count=1)
        escribir(destino, rel, dibujar_pagina(navegador, cuerpo, ancho, alto, tmp))
        print(f'  >>  {rel} ({ancho}x{alto} px)')
    escribir(destino, BANDEJA, dibujar_pagina(navegador, svg_mono(22, 1, '#fff'), 22, 22, tmp))
    print(f'  >>  {BANDEJA} (22 px)')
    rel, x, y, radio = ILUSTRACION
    fondo = os.path.join(tmp, 'fondo.png')
    with open(fondo, 'wb') as f:
        f.write(subprocess.run(['git', '-C', src, 'show', 'HEAD:' + rel], check=True, capture_output=True).stdout)
    escribir(destino, rel, dibujar_pagina(
        navegador, '<img src="fondo.png" width="800" height="800"><svg width="800" height="800">'
        f'<g transform="translate({x - radio} {y - radio}) scale({radio / 50})">'
        f'<circle cx="50" cy="50" r="50" fill="#FF6B57"/><path fill="#6E56F7" d="{OLA_ABAJO}"/></g></svg>',
        800, 800, tmp))
    print(f'  >>  {rel}')


def hacer_ico(pngs):
    """ICO con las imágenes en PNG (Windows lo admite desde Vista)."""
    cab = struct.pack('<HHH', 0, 1, len(pngs))
    dirs, cuerpo = b'', b''
    pos = 6 + 16 * len(pngs)
    for tam, datos in pngs:
        lado = 0 if tam >= 256 else tam
        dirs += struct.pack('<BBBBHHII', lado, lado, 0, 0, 1, 32, len(datos), pos + len(cuerpo))
        cuerpo += datos
    return cab + dirs + cuerpo


def hacer_icns(pngs):
    """.icns con imágenes PNG; pngs: {lado: datos}."""
    cuerpo = b''.join(tipo + struct.pack('>I', 8 + len(pngs[lado])) + pngs[lado] for tipo, lado in TIPOS_ICNS)
    return b'icns' + struct.pack('>I', 8 + len(cuerpo)) + cuerpo


def escribir(destino, rel, datos):
    salida = os.path.join(destino, rel.replace('/', os.sep))
    os.makedirs(os.path.dirname(salida), exist_ok=True)
    with open(salida, 'wb') as f:
        f.write(datos)


def main():
    solo_mac = '--mac' in sys.argv
    if solo_mac:
        sys.argv.remove('--mac')
    solo_documentos = '--documentos' in sys.argv
    if solo_documentos:
        sys.argv.remove('--documentos')
    solo_paginas = '--paginas' in sys.argv
    if solo_paginas:
        sys.argv.remove('--paginas')
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    raiz = os.path.abspath(sys.argv[1])
    src = os.path.join(raiz, 'chromium', 'src')
    svg = os.path.join(raiz, 'core', 'marca', 'logo.svg')
    svg_mac = os.path.join(raiz, 'core', 'marca', 'logo-mac.svg')
    destino = os.path.join(raiz, 'parches', 'archivos')
    navegador = sys.argv[2] if len(sys.argv) > 2 else next((n for n in NAVEGADORES if os.path.exists(n)), None)
    if not navegador:
        raise SystemExit('No encuentro Edge ni Chrome para dibujar los iconos.')

    tmp = os.path.realpath(tempfile.mkdtemp(prefix='rumba-iconos-'))  # sin nombres cortos 8.3
    cache = {}
    try:
        def png(tam, origen=svg):
            if (origen, tam) not in cache:
                cache[(origen, tam)] = dibujar(navegador, origen, tam, tmp)
            return cache[(origen, tam)]

        if not solo_mac and not solo_documentos:
            logos_de_paginas(raiz, src, destino, navegador, tmp)
        if solo_paginas:
            for rel in FAVICONS:
                with open(os.path.join(src, rel), 'rb') as f:
                    escribir(destino, rel, png(tam_png(f.read())[0]))
                print(f'  >>  {rel}')
            return 0

        for rel, dibujo in [] if solo_mac else DOCUMENTOS:
            with open(os.path.join(src, rel), 'rb') as f:
                tams = [w for w, h in tams_ico(f.read()) if w == h]
            origen = os.path.join(raiz, 'core', 'marca', dibujo)
            escribir(destino, rel, hacer_ico([(t, png(t, origen)) for t in tams]))
            print(f'  >>  {rel} ({", ".join(str(t) for t in tams)} px)')
        if solo_documentos:
            return 0

        for rel in [] if solo_mac else ICONOS:
            with open(os.path.join(src, rel), 'rb') as f:
                original = f.read()
            if rel.endswith('.ico'):
                tams = [w for w, h in tams_ico(original) if w == h]
                datos = hacer_ico([(t, png(t)) for t in tams])
                desc = ', '.join(str(t) for t in tams)
            else:
                w, h = tam_png(original)
                if w != h:
                    print(f'  !!  {rel} no es cuadrado ({w}x{h}); se salta')
                    continue
                datos, desc = png(w), str(w)
            escribir(destino, rel, datos)
            print(f'  >>  {rel} ({desc} px)')

        for rel in ICONOS_MAC:
            with open(os.path.join(src, rel), 'rb') as f:
                w, _ = tam_png(f.read())
            escribir(destino, rel, png(w, svg_mac))
            print(f'  >>  {rel} ({w} px)')
        lados = sorted({lado for _, lado in TIPOS_ICNS})
        escribir(destino, ICNS, hacer_icns({lado: png(lado, svg_mac) for lado in lados}))
        print(f'  >>  {ICNS} ({", ".join(str(l) for l in lados)} px)')
        for rel, lienzo, margen, color in [] if solo_mac else VECTORIALES:
            escribir(destino, rel, icono_vectorial(lienzo, margen, color).encode('utf-8'))
            print(f'  >>  {rel} (vectorial{", en color" if color else ""})')
        escribir(destino, ICON_COMPOSER + '/icon.json', ICON_JSON.encode('utf-8'))
        escribir(destino, ICON_COMPOSER + '/Assets/esfera.svg', ESFERA_SVG.encode('utf-8'))
        print(f'  >>  {ICON_COMPOSER} (icon.json y Assets/esfera.svg)')
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())
