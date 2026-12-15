# Sesión separada por espacio

Un espacio puede tener sus propias cookies e inicios de sesión. Sirve para tener dos cuentas de la misma web a la vez: la del trabajo en un espacio y la personal en otro, en la misma ventana.

## Cómo se usa

- Biblioteca → «Espacios y enlaces» → interruptor del espacio. O Ctrl+T → «Sesión separada para este espacio».
- Al encenderla, sus pestañas se recargan sin ninguna cuenta abierta. Al apagarla **se borran sus datos** y se recargan con la sesión normal.
- Los favoritos usan siempre la sesión normal, porque son comunes a todos los espacios.
- Una pestaña que se arrastra a otro espacio toma la sesión de ese espacio y se recarga.
- Son comunes a todos: historial, marcadores, contraseñas guardadas, permisos de las webs, escudos y extensiones.
- «Borrar datos de navegación» borra también los de estas sesiones.

## Límites

- Las extensiones funcionan en las páginas del espacio, pero cuando piden las cookies de una web (`chrome.cookies`) reciben las de la sesión normal. Un gestor de contraseñas rellena bien; una extensión que gestione cookies, no.
- Las webs no pueden pedir USB, HID, puerto serie o Bluetooth, ni recordar el permiso para editar archivos, en un espacio con sesión separada.
- La página de datos de las webs de Configuración solo enseña los de la sesión normal.

## Cómo está hecho

Cada sesión es una partición de almacenamiento de Chromium, lo mismo que usa para aislar aplicaciones: carpeta propia en el disco, con su red y sus cookies. El identificador son letras al azar; cada pestaña lleva puesto el suyo y la navegación lo usa al elegir partición. Va con la pestaña en la sesión guardada, así que vuelve al abrir Rumba y al recuperar una pestaña cerrada. Las ventanas que abre una web heredan la sesión de la pestaña que las abre.

Chromium borra al arrancar las particiones que no son de ninguna extensión: el parche le enseña las de Rumba. Las que llevan un mes sin que ningún espacio las use se borran solas.

| Qué | Dónde |
| --- | --- |
| Identificadores, uso y borrado | `core/sesiones/sesiones.cc` |
| Poner a cada pestaña la de su espacio | `core/sesiones/sesiones_ventana.cc` |
| Elegir la partición en la navegación | `content/browser/rumba_particion.cc`, `navigation_request.cc` (parche 0024) |
