# Barra lateral de Rumba

La ventana de Rumba sigue el prototipo de `diseno/prototipo/project/Main.dc.html`, inspirado en Arc: todo lo del navegador va en una barra lateral a la izquierda y la web ocupa el resto de la ventana, en un recuadro con las esquinas redondeadas.

Se construye sobre la barra lateral de pestañas nativa de Chromium 160. Es nativa, no una página web, así que no gasta un proceso más de memoria.

## Qué hay ya (parche 0008)

- **Pestañas en el lateral de serie.** Preferencia `vertical_tabs.enabled` en `core/preferencias/`. Se puede volver a las pestañas de arriba en Configuración > Aspecto > Posición de las pestañas.
- **Botones y barra de direcciones en el lateral.** Atrás, adelante y recargar arriba a la izquierda; el menú, las extensiones y los botones fijados arriba a la derecha; si no caben en una fila, siguen en otra, así que salen todos los que tengas configurados (página principal, vista dividida…), igual que con el lateral plegado. La barra de direcciones va debajo, a todo el ancho. Ya no hay fila de herramientas encima de la web.
- **La web en un recuadro.** Separada 8 px de los bordes, con las esquinas redondeadas (10 px). El fondo alrededor es del mismo color que el lateral.
- **Fondo degradado.** El lateral y el marco llevan el color del tema teñido de coral arriba a la izquierda y de violeta abajo a la derecha, los colores de Rumba. En tema claro quedan tonos pastel, como en el prototipo; en oscuro, solo un toque de color. Con la ventana inactiva, el tinte baja a la mitad. Si instalas un tema con imagen, se ve la imagen del tema.
- **Favoritos en cuadrícula.** Las pestañas fijadas van en una cuadrícula de 4 columnas, con casillas más altas (44 px) y 8 px de separación. Con el lateral plegado vuelven a una por fila.
- **Espacios.** Puntos de color abajo del lateral, «Limpiar» y el degradado con el color del espacio. Ver [espacios.md](espacios.md).
- **Ocultar el lateral del todo** con Ctrl+Mayús+S, como en Arc. La barra de herramientas vuelve arriba mientras tanto; se recupera con el mismo atajo.
- **Modo oscuro para webs.** Botón de la luna junto al menú. Ver [modo-oscuro.md](modo-oscuro.md).
- **Barra lateral plegada.** Al plegarla (botón de arriba del lateral), la barra de herramientas vuelve encima de la web, como en Chromium. Lo mismo en pantalla completa.

Para ver la ventana de Chromium tal cual, arranca con `--rumba-barra-clasica`.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Medidas, colocación de los botones en filas y degradado | `core/barra_lateral/` |
| Pintar el degradado en el marco | `chrome/browser/ui/views/frame/themed_background.cc` (parche 0008) |
| Cuadrícula de favoritos | `chrome/browser/ui/views/tabs/common/pinned_tab_container_view_vertical_layout.cc` y alto de casilla en `chrome/browser/ui/layout_constants.cc` (parche 0008) |
| Colocación de la ventTambién: [barra de comandos](barra-comandos.md) (Ctrl+T), [vista previa de enlaces](vista-previa.md) y [escudos](escudos.md).

## Pendiente, según el prototipo

1. Vista dividida desde el lateral.
2. Sugerencias del historial y de las pestañas en la barra de comandos.

rl+T / Ctrl+L) centrada sobre la web.
3. «Limpiar»: archivar las pestañas de hoy.
4. Vista previa de enlaces (peek) y vista dividida desde el lateral.
5. Escudos (bloqueo de anuncios y rastreadores) y modo oscuro para webs, junto a la barra de direcciones.
6. Botón para ocultar la barra lateral del todo, como en Arc.
7. Degradado con el color de cada espacio, cuando haya espacios.

## Cómo probar los favoritos

Las pestañas fijadas al arrancar están protegidas contra cambios externos en el perfil. Para una prueba rápida, fija pestañas con el botón derecho > Fijar, o carga una extensión desempaquetada que llame a `chrome.tabs.create({url, pinned: true})`.
