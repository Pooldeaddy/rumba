# Sesión separada por espacio

Un espacio puede tener sus propias cookies e inicios de sesión. Sirve para tener dos cuentas de la misma web a la vez: la del trabajo en un espacio y la personal en otro, en la misma ventana.

## Cómo se usa

- Biblioteca → Ajustes → «Sesión separada por espacio» → interruptor del espacio. O Ctrl+T → «Sesión separada para este espacio».
- Al encenderla, sus pestañas se recargan sin ninguna cuenta abierta. Al apagarla **se borran sus datos** y se recargan con la sesión normal.
- Los pines usan siempre la sesión normal, porque son comunes a todos los espacios.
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

## Al abrir Rumba

En Configuración → **Al iniciar** se elige qué abre Rumba:

| Opción | Qué hace |
| --- | --- |
| **Continuar donde lo dejaste** (de serie) | Todo como estaba: espacios, carpetas y pestañas. |
| **Abrir la página Nueva pestaña** | Vuelven los espacios, las carpetas, los favoritos y los pines. Las demás pestañas pasan a «Pestañas archivadas» (se recuperan con un clic) y se abre una pestaña nueva en el espacio activo. |
| **Abrir una página o un conjunto de páginas** | Igual, pero se abren esas páginas en vez de la pestaña nueva. |

**En Mac, sin salir de Rumba** (desde la 1919): al cerrar la última ventana y abrir otra desde el Dock o el menú, se recupera la sesión, igual que al arrancar. Chromium la abre en blanco a propósito; se cambia en `SessionService::ShouldRestore` (`session_service.cc`). Si lo que se abre es un enlace de otra aplicación, la sesión llega después a esa misma ventana, y el selector de espacios espera a que termine para no crear un espacio de más (`SelectorEspacios::Asegurar`).

Los espacios son grupos de pestañas y se perderían si no se restaurase la sesión. Por eso, con las dos últimas opciones, Rumba restaura igual y después archiva: lo hace el selector de espacios cuando termina la restauración (`core/sesiones/al_abrir.cc`, `SelectorEspacios::DespuesDeRestaurar`, y el arranque de Chromium en `startup_browser_creator.cc`). Como en «Limpiar», cada espacio conserva al menos una pestaña, y tampoco se archivan las que están en una vista dividida. Antes de archivar espera a que cargue el servicio de grupos guardados de Chromium: al unir cada espacio restaurado con su copia guardada repone las pestañas que falten y desharía el archivado. Si en el espacio ya queda una pestaña nueva, va a ella en vez de abrir otra. Solo se aplica con el lateral de Rumba (sin `--rumba-barra-clasica`).
