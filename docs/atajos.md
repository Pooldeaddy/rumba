# Atajos de teclado propios

Cualquier acción de la barra de comandos (Ctrl+T) puede tener la combinación de teclas que se quiera.

## Para quien lo usa

- **Biblioteca → Ajustes → Atajos de teclado**: la lista de acciones, con un buscador. «Poner» o «Cambiar», y luego pulsar la combinación (Esc para cancelar). «Quitar» la borra.
- Hace falta **Ctrl o Alt** (en Mac, ⌘ o ⌥), o una tecla **F**. Así no se pierde ninguna letra al escribir.
- Si la combinación ya era de otra acción, pasa a la nueva y se avisa.
- Los atajos propios mandan sobre los de serie de Chromium, salvo los que el sistema reserva (Ctrl+T, Ctrl+W, Ctrl+N…), que no llegan a la página para poder elegirlos.
- Ojo con Ctrl+Alt en teclados españoles: es AltGr. Si se pone Ctrl+Alt+2, ya no se escribe «@» con AltGr+2.

## En el código

- `core/atajos/atajos.{h,cc}`: las preferencias `rumba.atajos.lista` (`[{c, k, m}]`: comando, código virtual de la tecla y modificadores 1 Ctrl, 2 Mayúsculas, 4 Alt) y `rumba.atajos.acciones` (las acciones con su nombre, para la Biblioteca).
- `core/barra_comandos/barra_comandos.cc`: `PublicarAccionesParaAtajos` (se llama al crear cada ventana, en `BrowserView::AddedToWidget`) y `AtajoPropio`, que hace la acción con `EjecutarAccion`.
- `BrowserView::PreHandleKeyboardEvent`: cada tecla pulsada (sin repetición) se mira en la lista antes que nada. Con la Biblioteca en `#atajos` delante no se hace (la página pone esa dirección al pulsar «Poner» o «Cambiar»), para poder elegir una combinación que ya está puesta.
- La página: sección `#atajos` en `core/paginas/biblioteca.{html,ts,css}`; `ObtenerAtajos`, `PonerAtajo` y `QuitarAtajo` en `biblioteca.mojom`.
- Viajan con la [sincronización](sincronizacion.md).

Probado el 2026-12-20: Ctrl+Alt+J puesto a «Duplicar esta pestaña» desde la Biblioteca, y en una web duplicó la pestaña.
