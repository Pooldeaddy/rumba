# Paneles web

Webs que se abren encima de la página sin ser pestañas: WhatsApp, música, el calendario…

## Cómo se usa

- **WhatsApp y Telegram**: clic derecho en el lateral → «Paneles web» → «WhatsApp» o «Telegram», o en la barra de comandos (Ctrl+T) «WhatsApp en un panel del lateral». Se añade y se abre; si ya estaba, se abre.
- **Cualquier otra web**: ábrela y, en el mismo menú, «Añadir esta web como panel» (también en la barra de comandos). Hasta 8, uno por web.
- Sus iconos salen al pie del lateral, entre el mini reproductor y los espacios. Con el lateral en iconos van en columna, al pie. Un clic abre el panel encima de la página, pegado a la izquierda; otro clic lo minimiza. El ancho se cambia arrastrando el borde derecho, y se recuerda el de cada web. Empieza en 420 píxeles, y WhatsApp en 760, porque su web no se adapta a menos.
- **No leídos**: el icono lleva el número que la web pone en su título («(3) WhatsApp»), como los pines. Sale en todas las ventanas del perfil. Al entrar en el chat se va: la web lo da por leído porque el panel tiene el foco (`document.hasFocus()`), también al volver a él desde la página principal o al minimizarlo y abrirlo. Comprobado en Windows el 2026-12-25 con una página de prueba que hace lo mismo que WhatsApp.
- **Avisos, micrófono y cámara**: la web los pide con el aviso normal, bajo la barra de direcciones, y solo con el panel abierto. Pulsar un aviso de Windows abre el panel. También se pueden adjuntar archivos.
- En la cabecera del panel: el nombre, **abrir en una pestaña** (la web pasa a ser una pestaña tal cual, sin recargar), **minimizar** (vuelve a su icono, tal como está) y **cerrar** (la descarga de la memoria: la próxima vez carga de nuevo).
- El icono lleva una raya con el panel abierto y un punto si está minimizado con la web cargada. Sin marca, no gasta memoria.
- La web sigue viva al minimizar el panel, mientras quede abierta una ventana de ese perfil: WhatsApp sigue conectado y la música sigue sonando. Si se abre en otra ventana, pasa a esa, porque WhatsApp solo funciona en un sitio a la vez.
- Las webs con permiso para avisar se cargan solas a los 8 segundos de abrir Rumba, para que lleguen los avisos sin tener que abrir el panel. Las demás, al abrirlas.
- Los enlaces que abren otra pestaña se abren en la ventana, en el espacio actual.
- Clic derecho en un icono → «Volver a cargar», «Cerrar y liberar memoria», «Avisos, micrófono y otros permisos» (los de esa web, en Configuración) y «Quitar el panel».
- Con el lateral oculto, los paneles no se ven.

La lista está en la preferencia `rumba.paneles.webs` (dirección y nombre), y los anchos, en `rumba.paneles.ancho`.

**Por qué webs y no clientes propios**: WhatsApp no da acceso a las cuentas personales, y los clientes no oficiales pueden acabar en bloqueo del número. Telegram sí lo permite, pero sería un programa entero.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Lista de paneles, y WhatsApp y Telegram | `core/paneles/paneles.cc` |
| Iconos, panel y sus webs | `core/paneles/paneles_web.cc`, compilado con `chrome/browser/ui/views/tabs/vertical/BUILD.gn` |
| Menús de WhatsApp | `core/paneles/menus_whatsapp.cc` |
| Sitio en el lateral | `vertical_tab_strip_bottom_container.cc` (parche 0008) |
| Añadir | `core/carpetas/menu_lateral.cc` y `core/barra_comandos/barra_comandos.cc` (`kPanelWeb`) |

## Límites

- Los menús de WhatsApp solo se abren hacia arriba si ahí caben enteros; si no caben ni arriba ni abajo, los cortaba el borde. `MenusWhatsApp` los mueve lo justo y, si ni así caben, su lista se desplaza. Busca `data-menu-content` y `role=menu`: si WhatsApp cambia eso, deja de actuar y vuelve el corte. Solo en los paneles: en una pestaña baja se cortan igual que en Chrome.
- En Mac, el panel es una ventana hija, y eso pide dos cosas. Una, que acepte el primer clic, que macOS gastaba en activarla: `acceptsMouseEventsOption` (`chrome_render_widget_host_view_mac_delegate.mm`). Otra, que tenga su propio gestor de foco (`TYPE_WINDOW_FRAMELESS`, no `TYPE_CONTROL`): si comparte el de la ventana del navegador, esta le quita el teclado en cuanto lo gana y no se puede escribir (le pasaba a la 1916). **Al tocar esto, prueba siempre el clic y el teclado juntos**: panel, página de detrás y otra vez panel. Comprobado así el 2026-12-26 con una página de prueba.
- La web de un panel no es una pestaña: no tiene las extensiones que actúan sobre la pestaña activa.
- No se guardan entre sesiones: al abrir el navegador, cada panel carga su web de nuevo.

## Comprobado (2026-12-20, out/Default)

- Añadida la Wikipedia desde la barra de comandos: sale su icono al pie del lateral.
- Un clic abre el panel con la web en su versión estrecha; otro lo cierra.
