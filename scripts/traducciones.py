"""Genera las tablas de traducciones de Rumba a partir de
core/idioma/traducciones.json ({texto en español: {"pt": …, "fr": …}}):

- core/idioma/traducciones.cc, para el código del navegador.
- core/paginas/traducciones.ts, para las páginas propias.

Uso: python scripts/traducciones.py (desde la raíz del repositorio).
Ver docs/idiomas.md.
"""
import json
import os

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
JSON = os.path.join(RAIZ, 'core', 'idioma', 'traducciones.json')


def cadena_cc(texto):
  return 'u"' + texto.replace('\\', '\\\\').replace('"', '\\"').replace(
      '\n', '\\n') + '"'


def main():
  with open(JSON, encoding='utf8') as f:
    tabla = json.load(f)
  claves = sorted(tabla, key=lambda s: s.encode('utf-16-be'))
  lineas = [
      '// Generado por scripts/traducciones.py a partir de traducciones.json.',
      '// No se edita a mano.',
      '',
      '#include "rumba/idioma/traducciones.h"',
      '',
      '#include <algorithm>',
      '#include <iterator>',
      '#include <string_view>',
      '',
      'namespace rumba::idioma {',
      'namespace {',
      '',
      '// Ordenadas por el texto en español (UTF-16), para buscar por mitades.',
      'constexpr Traduccion kTabla[] = {',
  ]
  for es in claves:
    t = tabla[es]
    lineas.append('    {%s,\n     %s,\n     %s},' %
                  (cadena_cc(es), cadena_cc(t['pt']), cadena_cc(t['fr'])))
  lineas += [
      '};',
      '',
      '}  // namespace',
      '',
      'const Traduccion* BuscarTraduccion(const char16_t* es) {',
      '  const std::u16string_view clave(es);',
      '  const auto* it = std::lower_bound(',
      '      std::begin(kTabla), std::end(kTabla), clave,',
      '      [](const Traduccion& t, std::u16string_view c) {',
      '        return std::u16string_view(t.es) < c;',
      '      });',
      '  return it != std::end(kTabla) && std::u16string_view(it->es) == clave',
      '             ? it',
      '             : nullptr;',
      '}',
      '',
      '}  // namespace rumba::idioma',
      '',
  ]
  with open(os.path.join(RAIZ, 'core', 'idioma', 'traducciones.cc'), 'w',
            encoding='utf8', newline='\n') as f:
    f.write('\n'.join(lineas))

  ts = [
      '// Generado por scripts/traducciones.py a partir de',
      '// core/idioma/traducciones.json. No se edita a mano.',
      '',
      '// Por el texto en español: [portugués, francés].',
      'export const TRADUCCIONES: Record<string, [string, string]> = {',
  ]
  for es in sorted(tabla):
    t = tabla[es]
    ts.append('  %s: [%s, %s],' % (json.dumps(es, ensure_ascii=False),
                                   json.dumps(t['pt'], ensure_ascii=False),
                                   json.dumps(t['fr'], ensure_ascii=False)))
  ts += ['};', '']
  with open(os.path.join(RAIZ, 'core', 'paginas', 'traducciones.ts'), 'w',
            encoding='utf8', newline='\n') as f:
    f.write('\n'.join(ts))
  print(len(tabla), 'textos')


if __name__ == '__main__':
  main()
