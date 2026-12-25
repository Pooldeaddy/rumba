"""Las novedades de cada versión, a partir de core/novedades/novedades.json:

- core/novedades/datos.cc, para la ventanita que sale tras actualizar.
- core/paginas/novedades_datos.ts, para rumba://rumba-novedades.

La web lee el JSON directamente (web/construir.py). Ver docs/novedades.md.

Uso, desde la raíz del repositorio:
  python scripts/novedades.py                     # rehace los dos archivos
  python scripts/novedades.py --publicar VERSION  # además, exige que esa
      versión tenga novedades y le pone la fecha de hoy si no tiene. Lo usan
      los guiones de publicar, antes de compilar.
"""
import datetime
import json
import os
import re
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
JSON = os.path.join(RAIZ, 'core', 'novedades', 'novedades.json')
IDIOMAS = ('es', 'en', 'pt', 'fr', 'de')
NAVEGADOR = IDIOMAS[:4]  # Rumba no tiene sus textos en alemán; la web, sí.
SOLO = {None: 'kTodos', 'windows': 'kWindows', 'mac': 'kMac'}


def numeros(version):
  return tuple(int(n) for n in version.split('.'))


def comprobar(datos):
  """La lista de fallos: si hay alguno, no se genera nada."""
  fallos = []
  versiones = [v['version'] for v in datos['versiones']]
  for v in versiones:
    if not re.fullmatch(r'\d+(\.\d+){3}', v):
      fallos.append(f'«{v}» no es una versión de cuatro números')
  if not fallos and versiones != sorted(set(versiones), key=numeros,
                                        reverse=True):
    fallos.append('las versiones van de la más nueva a la más vieja, sin repetir')
  for v in datos['versiones']:
    if v['fecha'] and not re.fullmatch(r'\d{4}-\d\d-\d\d', v['fecha']):
      fallos.append(f"{v['version']}: la fecha «{v['fecha']}» no es AAAA-MM-DD")
    if not v['nuevo'] and not v['corregido']:
      fallos.append(f"{v['version']}: no dice nada")
    for clase, campos in (('nuevo', ('titulo', 'texto')),
                          ('corregido', ('texto',))):
      for i, punto in enumerate(v[clase], 1):
        donde = f"{v['version']}, {clase} {i}"
        if punto.get('solo') not in SOLO:
          fallos.append(f'{donde}: «solo» es "windows" o "mac"')
        for campo in campos:
          faltan = [l for l in IDIOMAS if not punto.get(campo, {}).get(l)]
          if faltan:
            fallos.append(f"{donde}: falta {campo} en {', '.join(faltan)}")
  return fallos


def cadena_cc(texto):
  return 'u"' + texto.replace('\\', '\\\\').replace('"', '\\"') + '"'


def generar(datos):
  lineas = [
      '// Generado por scripts/novedades.py a partir de novedades.json.',
      '// No se edita a mano.',
      '',
      '#include "base/containers/span.h"',
      '#include "rumba/novedades/versiones.h"',
      '',
      'namespace rumba::novedades {',
      'namespace {',
      '',
  ]
  tabla = []
  for v in datos['versiones']:
    sufijo = v['version'].replace('.', '_')
    nombres = []
    for clase in ('nuevo', 'corregido'):
      if not v[clase]:
        nombres.append('{}')
        continue
      nombre = f'k{clase.capitalize()}_{sufijo}'
      nombres.append(nombre)
      lineas.append(f'constexpr Punto {nombre}[] = {{')
      for punto in v[clase]:
        campos = [
            '{' + ',\n      '.join(
                cadena_cc(punto[c][l]) if c in punto else 'u""'
                for l in NAVEGADOR) + '}' for c in ('titulo', 'texto')
        ]
        lineas.append(f"    {{Solo::{SOLO[punto.get('solo')]},\n     " +
                      ',\n     '.join(campos) + '},')
      lineas += ['};', '']
    tabla.append(f"    {{\"{v['version']}\", {nombres[0]}, {nombres[1]}}},")
  lineas += [
      '// De la más nueva a la más vieja.',
      'constexpr Version kVersiones[] = {',
      *tabla,
      '};',
      '',
      '}  // namespace',
      '',
      'base::span<const Version> Todas() {',
      '  return kVersiones;',
      '}',
      '',
      '}  // namespace rumba::novedades',
      '',
  ]
  escribir(os.path.join('core', 'novedades', 'datos.cc'), '\n'.join(lineas))

  def corto(textos):
    return {l: textos[l] for l in NAVEGADOR}

  versiones = [{
      'version': v['version'],
      'fecha': v['fecha'],
      'nuevo': [dict(p, titulo=corto(p['titulo']), texto=corto(p['texto']))
                for p in v['nuevo']],
      'corregido': [dict(p, texto=corto(p['texto'])) for p in v['corregido']],
  } for v in datos['versiones']]
  escribir(os.path.join('core', 'paginas', 'novedades_datos.ts'), '\n'.join([
      '// Generado por scripts/novedades.py a partir de',
      '// core/novedades/novedades.json. No se edita a mano.',
      '',
      "export type Textos = Record<'es'|'en'|'pt'|'fr', string>;",
      '',
      'export interface Punto {',
      '  // Solo en ese sistema.',
      "  solo?: 'windows'|'mac';",
      '  titulo?: Textos;',
      '  texto: Textos;',
      '}',
      '',
      'export interface Version {',
      '  version: string;',
      '  // AAAA-MM-DD, o vacía si aún no se ha publicado.',
      '  fecha: string;',
      '  nuevo: Punto[];',
      '  corregido: Punto[];',
      '}',
      '',
      '// De la más nueva a la más vieja.',
      'export const VERSIONES: Version[] = ' +
      json.dumps(versiones, ensure_ascii=False, indent=2) + ';',
      '',
  ]))


def escribir(ruta, texto):
  with open(os.path.join(RAIZ, ruta), 'w', encoding='utf8', newline='\n') as f:
    f.write(texto)


def main():
  with open(JSON, encoding='utf8') as f:
    datos = json.load(f)
  fallos = comprobar(datos)
  if sys.argv[1:2] == ['--publicar']:
    esta = next((v for v in datos['versiones']
                 if v['version'] == sys.argv[2]), None)
    if not esta:
      fallos.append(f'la {sys.argv[2]} no tiene novedades: escríbelas antes '
                    'de publicarla')
  if fallos:
    sys.exit('core/novedades/novedades.json:\n  ' + '\n  '.join(fallos))
  if sys.argv[1:2] == ['--publicar'] and not esta['fecha']:
    esta['fecha'] = datetime.date.today().isoformat()
    escribir(os.path.join('core', 'novedades', 'novedades.json'),
             json.dumps(datos, ensure_ascii=False, indent=2) + '\n')
  generar(datos)
  print(len(datos['versiones']), 'versiones con novedades')


if __name__ == '__main__':
  main()
