#!/usr/bin/env python3
"""Genera los iconos de Rumba a partir de core/marca/logo.svg.

Para cada icono de Chromium de la lista, lee sus tamaños en chromium/src y dibuja el logotipo con esos
mismos tamaños, usando Edge (o cualquier Chromium) en modo sin ventana. El resultado va a
parches/archivos/<misma ruta>, de donde lo copia aplicar-parches.ps1.

Uso:  python3 generar_iconos.py <raíz del proyecto> [ruta a msedge.exe o chrome.exe]
"""
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import time

ICONOS = [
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
    # Windows: icono del ejecutable, de la lista de aplicaciones y mosaicos del menú Inicio
    'chrome/app/theme/chromium/win/chromium.ico',
    'chrome/app/theme/chromium/win/app_list.ico',
    'chrome/app/theme/chromium/win/tiles/Logo.png',
    'chrome/app/theme/chromium/win/tiles/SmallLogo.png',
]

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


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    raiz = os.path.abspath(sys.argv[1])
    src = os.path.join(raiz, 'chromium', 'src')
    svg = os.path.join(raiz, 'core', 'marca', 'logo.svg')
    destino = os.path.join(raiz, 'parches', 'archivos')
    navegador = sys.argv[2] if len(sys.argv) > 2 else next((n for n in NAVEGADORES if os.path.exists(n)), None)
    if not navegador:
        raise SystemExit('No encuentro Edge ni Chrome para dibujar los iconos.')

    tmp = os.path.realpath(tempfile.mkdtemp(prefix='rumba-iconos-'))  # sin nombres cortos 8.3
    cache = {}
    try:
        def png(tam):
            if tam not in cache:
                cache[tam] = dibujar(navegador, svg, tam, tmp)
            return cache[tam]

        for rel in ICONOS:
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
            salida = os.path.join(destino, rel.replace('/', os.sep))
            os.makedirs(os.path.dirname(salida), exist_ok=True)
            with open(salida, 'wb') as f:
                f.write(datos)
            print(f'  >>  {rel} ({desc} px)')
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())
