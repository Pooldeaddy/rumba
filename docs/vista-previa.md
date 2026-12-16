# Vista previa de enlaces

Como el «peek» de Arc: **Mayús+clic** en un enlace, o clic derecho → **«Vista previa del enlace»**, lo abre en una ventana flotante, centrada sobre la ventana actual y algo más pequeña. Se cierra con Ctrl+W o la X. Para quedártela, el botón «Abrir en *Trabajo*» la pasa al espacio en el que estabas; con la flecha se elige otro espacio o la vista dividida.

Es una ventana emergente normal de Chromium, así que no añade nada que mantener en memoria cuando no se usa.

| Qué | Dónde |
| --- | --- |
| Elemento del menú y abrir la ventana | `chrome/browser/renderer_context_menu/render_view_context_menu.cc` (parche 0009) |
| Mayús+clic | `chrome/browser/ui/browser_web_contents_delegate/browser_web_contents_delegate.cc`, con `MayusAbreVistaPrevia()` y `ZonaVistaPrevia()` de `core/enlaces/enlaces.cc` |
| Botón «Abrir en…» | `core/enlaces/boton_mini.cc`, el mismo que el de los [enlaces de otras aplicaciones](enlaces.md) |

Con Mayús+clic funciona también en los enlaces que se abren en otra pestaña (`target="_blank"`). Solo con la barra lateral y en webs (`http` y `https`); en lo demás, Mayús+clic abre una ventana normal, como en Chromium. Para abrir siempre una ventana normal: clic derecho → «Abrir enlace en una ventana nueva».
