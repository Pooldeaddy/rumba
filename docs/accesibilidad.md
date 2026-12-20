# Accesibilidad

## Teclado

- **Ir al lateral**: barra de comandos (Ctrl+T) → «Ir al lateral con el teclado». Si el lateral estaba oculto, se enseña. Después: flechas para moverse por las pestañas, Tab para pasar a carpetas, espacios y botones, Intro o Espacio para abrir o plegar, Esc para volver a la web.
- **F6** recorre las zonas de la ventana (barra de arriba, lateral, web…), como en Chromium.
- **Ctrl+Mayús+S** oculta o enseña el lateral.
- Cualquier acción de la barra de comandos puede tener su atajo propio (Biblioteca → Atajos de teclado, `docs/atajos.md`); también «Ir al lateral» y «Ocultar o mostrar la barra lateral».

## Lector de pantalla

Las piezas propias de Rumba dicen qué son y en qué estado están:

- Carpetas: «Carpeta <nombre>, N pestañas», como botón, plegada o desplegada.
- Espacios: botones con el nombre del espacio, marcado el activo.
- Paneles web: barra de herramientas «Paneles web», un botón por panel con su nombre.
- Mini reproductor, lectura en voz alta, modo concentración y avisos: botones con su nombre (pausa, seguir, cerrar…).
- Las páginas propias (Biblioteca, asistente, bienvenida) usan etiquetas y nombres accesibles en sus controles, y `lang` con el idioma de la interfaz.

## En el código

- `kIrAlLateral` en `core/barra_comandos/acciones.h`; `EjecutarAccion` lleva el foco con `VerticalTabStripRegionView::SetPaneFocusAndFocusDefault()` (accesor `BrowserView::RumbaLateral()`).

Probado el 2026-12-20: «Ir al lateral» y luego las flechas mueven el foco por las pestañas del lateral.
