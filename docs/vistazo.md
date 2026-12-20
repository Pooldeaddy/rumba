# Vistazo a un enlace

Con el ratón encima de un enlace, pulsa **Mayúsculas** (sola): sale una tarjeta debajo del enlace con la web, el título de la página y un resumen de 2 o 3 frases hecho por la IA de este equipo. Como las «5-Second Previews» de Arc.

(En la lista de ideas ponía Alt: en Windows, Alt sola abre el menú de la ventana, así que se usa Mayúsculas, como hacía Arc.)

## Cómo funciona

- La página del enlace se descarga **sin cookies** (como si no tuvieras sesión) y se lee su texto a lo bruto, sin ejecutar nada de ella. No se abre ni queda en el historial.
- El resumen lo hace un motor **local** (Ollama u otro en este equipo). Sin motor local, la tarjeta enseña el título y la descripción que da la propia web, y dice cómo activar el resumen.
- Se cierra al alejar el ratón del enlace y de la tarjeta, al pulsar otra tecla, al cambiar de pestaña o con Mayúsculas otra vez.
- No salta escribiendo: si estás en un cuadro de texto, Mayúsculas no hace nada. Solo enlaces `http`/`https` a otra página (no anclas de la misma).
- Los últimos 40 resúmenes se guardan en memoria mientras el navegador está abierto: volver a mirar el mismo enlace es inmediato.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Tarjeta, descarga y resumen | `core/vistazo/vistazo.cc`, compilado con `chrome/browser/ui/views/frame/BUILD.gn` |
| Texto, título y descripción de un HTML | `core/vistazo/texto_html.cc` (pruebas: `rumba_vistazo_unittests`) |
| La tecla | `browser_view.cc` → `PreHandleKeyboardEvent()` |

## Comprobado (2026-12-20, out/Default, con un modelo de prueba local)

- Pruebas del texto HTML: pasan.
- Mayúsculas sobre «Receta de la semana»: tarjeta debajo del enlace con «127.0.0.1», «Paella valenciana: la receta de siempre» y el resumen.
