# Paneles web

Webs que se abren encima de la página sin ser pestañas: WhatsApp, música, el calendario…

## Cómo se usa

- **Añadir**: en la web que quieras, clic derecho en el lateral → «Añadir esta web como panel», o en la barra de comandos (Ctrl+T) «Añadir esta web como panel del lateral». Hasta 8, uno por web.
- Sus iconos salen al pie del lateral, entre el mini reproductor y los espacios. Un clic abre el panel encima de la página, pegado a la izquierda (420 píxeles de ancho); otro clic lo cierra.
- En la cabecera del panel: el nombre, **abrir en una pestaña** (la web pasa a ser una pestaña tal cual, sin recargar) y **cerrar**.
- La web sigue viva al cerrar el panel, mientras la ventana esté abierta: WhatsApp sigue conectado y la música sigue sonando.
- Los enlaces que abren otra pestaña se abren en la ventana, en el espacio actual.
- Clic derecho en un icono → «Quitar el panel».
- Con el lateral en iconos u oculto, los paneles no se ven.

La lista está en la preferencia `rumba.paneles.webs` (dirección y nombre).

## Dónde está

| Qué | Dónde |
| --- | --- |
| Lista de paneles | `core/paneles/paneles.cc` |
| Iconos, panel y sus webs | `core/paneles/paneles_web.cc`, compilado con `chrome/browser/ui/views/tabs/vertical/BUILD.gn` |
| Sitio en el lateral | `vertical_tab_strip_bottom_container.cc` (parche 0008) |
| Añadir | `core/carpetas/menu_lateral.cc` y `core/barra_comandos/barra_comandos.cc` (`kPanelWeb`) |

## Límites

- Las webs de los paneles no piden permisos (notificaciones, micrófono): se deniegan. Para eso, ábrela en una pestaña.
- No se guardan entre sesiones: al abrir el navegador, cada panel carga su web de nuevo.

## Comprobado (2026-12-20, out/Default)

- Añadida la Wikipedia desde la barra de comandos: sale su icono al pie del lateral.
- Un clic abre el panel con la web en su versión estrecha; otro lo cierra.
