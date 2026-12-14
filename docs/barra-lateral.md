# Barra lateral de Rumba

La ventana de Rumba sigue el prototipo de `diseno/prototipo/project/Main.dc.html`, inspirado en Arc: las pestañas van en una barra lateral a la izquierda, arriba hay una barra fina con los botones y la dirección, y la web ocupa el resto de la ventana, en un recuadro con las esquinas redondeadas.

Se construye sobre la barra lateral de pestañas nativa de Chromium 160. Es nativa, no una página web, así que no gasta un proceso más de memoria.

## Qué hay ya (parche 0008)

- **Pestañas en el lateral de serie.** Preferencia `vertical_tabs.enabled` en `core/preferencias/`. Se puede volver a las pestañas de arriba en Configuración > Aspecto > Posición de las pestañas.
- **Barra superior fina (34 px).** Va de lado a lado de la ventana, a la altura de los botones de minimizar, maximizar y cerrar, que quedan centrados en ella.
  - A la izquierda, sobre el lateral, van los botones (atrás, adelante, recargar, página principal, vista dividida, extensiones…) y el menú. Caben tantos como permita el ancho del lateral desplegado; los que no caben van al menú «»».
  - Los botones se ordenan arrastrándolos. El orden se guarda en la preferencia `rumba.barra_superior.orden` del perfil.
  - La barra de direcciones va centrada en el espacio que queda a la derecha, con 720 px como mucho.
  - Debajo ya no hay fila de herramientas: la web empieza justo bajo la barra, sin línea de separación.
- **La web en un recuadro.** Separada 8 px de los bordes, con las esquinas redondeadas (10 px). El fondo alrededor es del mismo color que el lateral.
- **Fondo degradado.** El lateral y el marco llevan el color del tema teñido de coral arriba a la izquierda y de violeta abajo a la derecha, los colores de Rumba. En tema claro quedan tonos pastel, como en el prototipo; en oscuro, solo un toque de color. Con la ventana inactiva, el tinte baja a la mitad. Si instalas un tema con imagen, se ve la imagen del tema.
- **Favoritos en cuadrícula.** Las pestañas fijadas van en una cuadrícula de 4 columnas, con casillas más altas (44 px) y 8 px de separación. Con el lateral plegado vuelven a una por fila.
- **Espacios.** Puntos de color abajo del lateral, «Limpiar» y el degradado con el color del espacio. Ver [espacios.md](espacios.md).
- **Ocultar el lateral del todo** con Ctrl+Mayús+S, como en Arc. La barra superior se queda igual; el lateral vuelve con el mismo atajo.
- **Modo oscuro para webs.** Botón de la luna junto al menú. Ver [modo-oscuro.md](modo-oscuro.md).
- **Barra lateral plegada.** Al plegarla (botón de arriba del lateral), la barra superior se queda igual. En pantalla completa vuelve la barra de herramientas de Chromium.

Para ver la ventana de Chromium tal cual, arranca con `--rumba-barra-clasica`.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Medidas y degradado | `core/barra_lateral/barra_lateral.cc` |
| Barra superior: orden de los botones, arrastrar, menú «»» y dirección centrada | `core/barra_lateral/barra_superior.cc` |
| Preferencia del orden | `core/preferencias/` y `chrome/browser/profiles/pref_service_builder_utils.cc` (parche 0003) |
| Usar la barra superior en la barra de herramientas | `chrome/browser/ui/views/toolbar/toolbar_view.cc` (parche 0008) |
| Colocación de la barra superior, el lateral y la web | `chrome/browser/ui/views/frame/layout/browser_view_tabbed_layout_impl.cc` (parche 0008) |
| Altura de botones y dirección (28 px) | `chrome/browser/ui/layout_constants.cc` (parche 0008) |
| Botones de la ventana a la altura de la barra | `chrome/browser/ui/views/frame/browser_frame_view_win.cc` (parche 0008) |
| Pintar el degradado en el marco | `chrome/browser/ui/views/frame/themed_background.cc` (parche 0008) |
| Cuadrícula de favoritos | `chrome/browser/ui/views/tabs/common/pinned_tab_container_view_vertical_layout.cc` y alto de casilla en `chrome/browser/ui/layout_constants.cc` (parche 0008) |

También: [barra de comandos](barra-comandos.md) (Ctrl+T), [vista previa de enlaces](vista-previa.md) y [escudos](escudos.md).

## Pendiente, según el prototipo

1. Vista dividida desde el lateral.
2. En Mac, dejar sitio a los botones de la ventana a la izquierda de la barra superior (hecho en parte, sin probar).
3. Los botones dentro de un grupo (extensiones fijadas) se mueven juntos; no se pueden reordenar uno a uno desde la barra.

## Cómo probar los favoritos

Las pestañas fijadas al arrancar están protegidas contra cambios externos en el perfil. Para una prueba rápida, fija pestañas con el botón derecho > Fijar, o carga una extensión desempaquetada que llame a `chrome.tabs.create({url, pinned: true})`.
