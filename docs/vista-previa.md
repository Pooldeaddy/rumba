# Vista previa de enlaces

Como el «peek» de Arc: con el botón derecho sobre un enlace, **«Vista previa del enlace»** lo abre en una ventana flotante, centrada sobre la ventana actual y algo más pequeña. Se cierra con Ctrl+W o la X. Para quedártela, el botón «Abrir en *Trabajo*» la pasa al espacio en el que estabas; con la flecha se elige otro espacio o la vista dividida.

Es una ventana emergente normal de Chromium, así que no añade nada que mantener en memoria cuando no se usa.

| Qué | Dónde |
| --- | --- |
| Elemento del menú y abrir la ventana | `chrome/browser/renderer_context_menu/render_view_context_menu.cc` (parche 0009) |
| Botón «Abrir en…» | `core/enlaces/boton_mini.cc`, el mismo que el de los [enlaces de otras aplicaciones](enlaces.md) |

Pendiente: abrirla también con Mayús+clic.
