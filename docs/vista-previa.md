# Vista previa de enlaces

Como el «peek» de Arc: con el botón derecho sobre un enlace, **«Vista previa del enlace»** lo abre en una ventana flotante, centrada sobre la ventana actual y algo más pequeña. Se cierra con Ctrl+W o la X. Para quedártela, arrástrala o usa el menú de la ventana para pasarla a una pestaña.

Es una ventana emergente normal de Chromium, así que no añade nada que mantener en memoria cuando no se usa.

| Qué | Dónde |
| --- | --- |
| Elemento del menú y abrir la ventana | `chrome/browser/renderer_context_menu/render_view_context_menu.cc` (parche 0009) |

Pendiente: abrirla también con Mayús+clic, y un botón para pasarla a la vista dividida.
