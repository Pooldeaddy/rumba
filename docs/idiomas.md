# Idiomas de Rumba

Rumba se escribe primero en español. Sus textos propios (barra de comandos, lateral, carpetas, Biblioteca, asistente, bienvenida, avisos y páginas de los escudos) están también en **inglés, portugués y francés**. Lo que viene de Chromium (menús, Configuración…) ya trae sus traducciones a todos los idiomas.

- El idioma es el de la interfaz del navegador: español, portugués (`pt`, `pt-BR`, `pt-PT`) o francés; cualquier otro, en inglés.
- El portugués es el de Brasil («guia», «baixar»), que entiende también Portugal.

## Cómo funciona

- En el código se sigue escribiendo cada texto en español y en inglés donde se usa: `idioma::Texto(u"…", u"…")` en C++ (`core/idioma/idioma.h`) y `t('…', '…')` o `data-es`/`data-en` en las páginas (`core/paginas/comun.ts`).
- El portugués y el francés salen de una tabla única, **`core/idioma/traducciones.json`**, buscando por el texto en español. Si falta, sale el inglés.
- `python scripts/traducciones.py` genera desde el JSON `core/idioma/traducciones.cc` y `core/paginas/traducciones.ts`. Hay que ejecutarlo después de tocar el JSON (los dos generados van en git).
- Textos con valores (`${…}` en las páginas): la tabla guarda la plantilla tal cual está en el código, y la traducción lleva los mismos `${…}` en el mismo orden. Solo casan si tienen al menos 5 letras fijas, para no confundirse con cualquier frase.
- En C++, los textos con números usan `$1` (`idioma::Texto(u"hace $1 días", u"$1 days ago")`) y se sustituye después.
- La bienvenida tiene sus propios objetos `ES`, `EN`, `PT` y `FR` en `core/bienvenida/recursos/textos.ts`.
- El instalador (`core/instalador/progreso.cc`) sigue en español e inglés.

## Al añadir un texto nuevo

1. Escribirlo en español y en inglés en el código, como siempre.
2. Añadirlo a `core/idioma/traducciones.json` con `pt` y `fr`.
3. `python scripts/traducciones.py`.

Probado el 2026-12-20 con la interfaz en portugués de Brasil: barra de comandos, Biblioteca (menú, atajos, escudos).
