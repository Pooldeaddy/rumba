# Renombrar descargas con IA

Cuando bajas un archivo con un nombre que no dice nada («document.pdf», «download (3).zip», «IMG_20261220_123456.jpg», «8f3a2c1e….pdf»), la IA de este equipo propone un nombre claro y Rumba **pregunta antes** de cambiarlo.

## Cómo funciona

- Solo con un motor **local** (Ollama u otro en este equipo) elegido en el asistente: el nombre, el título de la página y las direcciones no salen del equipo. Sin modelo local no hace nada.
- Al terminar la descarga, si el nombre es genérico, se pregunta al modelo con: nombre original, tipo, título y dirección de la página, dirección del archivo y el nombre que sugiere la web. No se lee el contenido del archivo.
- Sale un aviso arriba a la derecha de la web: «¿Le cambio el nombre a la descarga?», el nombre de antes y el propuesto, con **Renombrar**, **Dejarlo así** y **No preguntar más**. Se va solo a los 25 segundos.
- Renombrar cambia el archivo en disco y en la lista de descargas; la extensión se queda. Si ya hay uno con ese nombre, prueba «nombre (2)», «(3)»…
- No pregunta por descargas peligrosas, en incógnito ni con «No preguntar más» (preferencia `rumba.descargas.renombrar`).

## Dónde está

| Qué | Dónde |
| --- | --- |
| Qué nombre es genérico y cómo se limpia el propuesto | `core/descargas/nombres.cc` (pruebas: `rumba_descargas_unittests`) |
| Vigilar las descargas, preguntar al modelo y el aviso | `core/descargas/renombrar.cc`, compilado con `chrome/browser/ui/views/frame/BUILD.gn` |
| Empieza con cada ventana | `browser_view.cc` → `AddedToWidget()` |

## Comprobado (2026-12-20, out/Default, con un modelo de prueba local)

- Pruebas de nombres: todas pasan.
- «document.pdf» bajado de una página «Tu factura de la luz de marzo 2026»: aviso con «Factura luz marzo 2026.pdf»; al pulsar Renombrar, el archivo de la carpeta pasó a llamarse así.
