# Enlaces: a su espacio o en una ventana pequeña

## Abrir siempre en un espacio

En la biblioteca → «Espacios y enlaces» se dice qué webs van a qué espacio. Por ejemplo, `github.com` a Trabajo.

- Vale un dominio (con sus subdominios) o parte de una web (`google.com/maps`). Si valen dos reglas, gana la más concreta.
- Se aplica a los enlaces que abren una pestaña nueva y a los que llegan de otras aplicaciones. Escribir una dirección en la pestaña actual no la mueve de espacio.
- La regla guarda el nombre del espacio. Si no hay ninguno con ese nombre, no hace nada y la página lo dice.

## Ventana pequeña

Un enlace de otra aplicación (el correo, un chat) se abre en una ventana pequeña, sin meterse en ningún espacio: se mira y se cierra. Es el «Little Arc» de Arc.

- El botón «Abrir en *Trabajo*» la pasa al espacio en el que estabas. Con la flecha se elige otro espacio o la vista dividida.
- Las reglas mandan: si la web tiene espacio, va directa a él.
- Se apaga en la biblioteca → «Espacios y enlaces» → «Enlaces de otras aplicaciones, en una ventana pequeña».
- La [vista previa de un enlace](vista-previa.md) tiene el mismo botón.

Los archivos que se abren desde el Explorador y los accesos directos van a una pestaña, como siempre. La ventana pequeña necesita que Rumba sea el navegador predeterminado y que ya esté abierto.

Con Rumba cerrada, el enlace la abre y sale en una pestaña del espacio activo, junto a lo que hubiera. Hasta la 1912 se perdía: al conectar cada espacio con su copia guardada, Chromium cerraba las pestañas que no estaban en ella. Ahora se añaden a la copia. Con «Abrir la página Nueva pestaña» o unas páginas concretas al iniciar, el enlace tampoco se archiva, y sale en vez de ellas.

| Qué | Dónde |
| --- | --- |
| Reglas y sus pruebas (`rumba_enlaces_unittests`) | `core/enlaces/reglas.cc` |
| Enlaces de otras aplicaciones | `core/enlaces/externos.cc` |
| Que no se cierre el enlace que abre Rumba | `RumbaGuardarLasDeMas` en `tab_group_sync_delegate_desktop.cc` y `MarcarEnlace` en `core/sesiones/al_abrir.cc` |
| Botón «Abrir en…» | `core/enlaces/boton_mini.cc` |
| Enganches: navegación, arranque y barra de herramientas | parches 0024 y 0025 |
