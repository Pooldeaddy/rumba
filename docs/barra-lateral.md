# Barra lateral de Rumba

La ventana de Rumba sigue el prototipo de `diseno/prototipo/project/Main.dc.html`, inspirado en Arc: todo lo del navegador va en una barra lateral a la izquierda y la web ocupa el resto de la ventana, en un recuadro con las esquinas redondeadas.

Se construye sobre la barra lateral de pestañas nativa de Chromium 160. Es nativa, no una página web, así que no gasta un proceso más de memoria.

## Qué hay ya (parche 0008)

- **Pestañas en el lateral de serie.** Preferencia `vertical_tabs.enabled` en `core/preferencias/`. Se puede volver a las pestañas de arriba en Configuración > Aspecto > Posición de las pestañas.
- **Botones y barra de direcciones en el lateral.** Atrás, adelante y recargar arriba a la izquierda; el menú, las extensiones y los botones fijados arriba a la derecha (los que no caben se ocultan); la barra de direcciones debajo, a todo el ancho. Ya no hay fila de herramientas encima de la web.
- **La web en un recuadro.** Separada 8 px de los bordes, con las esquinas redondeadas (10 px). El fondo alrededor es del mismo color que el lateral.
- **Barra lateral plegada.** Al plegarla (botón de arriba del lateral), la barra de herramientas vuelve encima de la web, como en Chromium. Lo mismo en pantalla completa.

Para ver la ventana de Chromium tal cual, arranca con `--rumba-barra-clasica`.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Medidas y colocación en dos filas | `core/barra_lateral/` |
| Colocación de la ventana | `chrome/browser/ui/views/frame/layout/browser_view_tabbed_layout_impl.cc` (parche 0008) |
| Barra de herramientas en dos filas | `chrome/browser/ui/views/toolbar/toolbar_view.cc` (parche 0008) |

El parche marca con `rumba_lateral` cuándo se usa la barra lateral. Solo se usa con las pestañas en el lateral, desplegadas, sin animación en curso y en ventana normal o maximizada.

## Pendiente, según el prototipo

1. Fondo degradado con los colores de Rumba (o los del espacio) en lugar del gris del tema.
2. Favoritos: las pestañas fijadas, en una cuadrícula de 4 con iconos grandes.
3. Espacios (Personal, Trabajo…) con su color, y sus puntos en la parte de abajo del lateral.
4. Barra de comandos (Ctrl+T / Ctrl+L) centrada sobre la web.
5. «Limpiar»: archivar las pestañas de hoy.
6. Vista previa de enlaces (peek) y vista dividida desde el lateral.
7. Escudos (bloqueo de anuncios y rastreadores) y modo oscuro para webs, junto a la barra de direcciones.
8. Botón para ocultar la barra lateral del todo, como en Arc.
