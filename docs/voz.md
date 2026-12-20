# Leer en voz alta

Rumba lee la página en voz alta con las voces de Windows (en un Windows en español: Helena, Laura, Pablo). Todo se queda en el equipo: el texto no va a ningún servidor.

## Cómo se usa

- Barra de comandos (Ctrl+T) → «Leer en voz alta». Lee lo seleccionado; si no hay nada seleccionado, lo principal de la página (el artículo, sin menús, cabeceras, pies ni formularios), empezando por el título.
- En un PDF lee su texto, página a página.
- Usa la voz del idioma de la página (`lang` del documento), si Windows la tiene.
- Mientras lee, sale una píldora abajo en el centro: **pausa / seguir** y **✕** para parar. También «Dejar de leer en voz alta» en la barra de comandos.
- Se calla sola al acabar, al ir a otra página en esa pestaña o al cerrarla.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Lectura, trozos y píldora | `core/voz/voz.cc`, compilado con `chrome/browser/ui/views/frame/BUILD.gn` |
| Texto de un PDF (compartido con el asistente) | `core/asistente/texto_pdf.cc` |
| Órdenes | `core/barra_comandos/barra_comandos.cc` (`kLeerEnVozAlta`, `kDejarDeLeer`) |

El texto va a `content::TtsController` en trozos de hasta 1.200 letras (por párrafos o frases); se leen hasta 100.000 letras.

## Comprobado (2026-12-20, out/Default)

- PDF de dos páginas leído entero; la píldora se va al acabar.
- Pausa: la píldora pasa a «Lectura en pausa» con el botón de seguir. ✕ para y quita la píldora.
