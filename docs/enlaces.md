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

| Qué | Dónde |
| --- | --- |
| Reglas y sus pruebas (`rumba_enlaces_unittests`) | `core/enlaces/reglas.cc` |
| Enlaces de otras aplicaciones | `core/enlaces/externos.cc` |
| Botón «Abrir en…» | `core/enlaces/boton_mini.cc` |
| Enganches: navegación, arranque y barra de herramientas | parches 0024 y 0025 |
