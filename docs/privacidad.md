# Privacidad en Rumba

Qué cambia Rumba respecto a Chromium para que la privacidad venga de serie. Todo son valores por defecto: el usuario puede cambiarlos en Configuración.

## Buscador

- **Por defecto: DuckDuckGo.** En los pocos países donde no está en la lista (China, Corea, Vietnam…), el primero de la lista del país.
- **Elección al primer arranque.** Al abrir Rumba por primera vez, la bienvenida de Rumba pide elegir buscador, en todos los países. Propone los habituales del país: en España, por ejemplo, Google, Brave, Perplexity, DuckDuckGo, Bing, Ecosia, Yahoo y PrivacyWall, en orden aleatorio, como exige la normativa europea. Fuera de la UE salen los cinco primeros de la lista del país. Ver [bienvenida.md](bienvenida.md).
- Parche: `0004-privacidad-buscador-duckduckgo-y-eleccion.patch`.
- Para probarla hace falta un perfil nuevo y abrir Rumba **sin** `--no-first-run`, que la desactiva.
- Chromium se saltaba el primer arranque si el inicio de sesión de Google estaba desactivado, como si lo hubiera fijado una empresa. En Rumba viene desactivado de serie, así que el parche 0006 hace que solo cuente si lo fija una política.

## Preferencias

En `core/preferencias/`, enganchado con `0003-privacidad-preferencias-por-defecto.patch`.

| Preferencia | Chromium | Rumba | Por qué |
|---|---|---|---|
| Cookies de terceros | Permitidas (salvo en incógnito) | Bloqueadas | Son la base del rastreo entre sitios. |
| Precargar páginas | Estándar | Desactivado | La precarga conecta con sitios que quizá no visites. |
| Aviso de enlaces (`<a ping>`) | Activado | Desactivado | Avisa a terceros de cada clic. |
| Sugerencias en errores de carga | Activado | Desactivado | Envía a Google la dirección que no cargó. |
| Inicio de sesión con Google | Permitido | Desactivado | Sin claves de Google no funciona; Rumba tendrá su propia sincronización. |

## Funciones de Chromium

En `core/funciones/`, enganchado con `0005-privacidad-funciones-por-defecto.patch`. Se añaden a `--enable-features` y `--disable-features` al arrancar; si se pasan a mano en la línea de órdenes, manda lo que se pase.

| Función | Rumba | Por qué |
|---|---|---|
| `AutofillServerCommunication` | Desactivada | Autocompletar enviaba a `content-autofill.googleapis.com` las huellas de los formularios de cada página. |
| `SkipListAccountsWithoutGaiaCookies`, `AvoidAutoTriggerListAccountsOnStale` | Activadas | Chromium preguntaba a `accounts.google.com` por las cuentas de Google aunque no hubiera ninguna. |

Además, `disable_fieldtrial_testing_config = true` en `args.gn`: sin él, las compilaciones de desarrollo activan los experimentos de prueba de Google. Uno de ellos bloqueaba la pantalla de elección de buscador.

## Lo que ya venía desactivado en Chromium

Al no ser Google Chrome, Chromium no envía estadísticas de uso ni informes de errores, y las funciones que necesitan claves de Google (sincronización, traducción en la nube, autocompletado en la nube, Safe Browsing) no hacen nada. Chromium avisa al arrancar de que faltan esas claves; Rumba quita el aviso porque no las lleva a propósito (`chrome/browser/ui/startup/infobar_utils.cc`, parche 0005).

## Lo que Rumba guarda de más

Todo se queda en el perfil, en este equipo. En incógnito no se guarda nada de esto.

| Qué | Dónde | «Borrar datos de navegación» |
|---|---|---|
| Pestañas archivadas ([archivo.md](archivo.md)) | `Rumba archivo.json`, sin cifrar, como el historial | Las borra con el historial |
| Notas ([notas.md](notas.md)) | `Rumba notas.json`, sin cifrar | No las toca |
| Cookies y datos de los espacios con sesión propia ([sesiones-por-espacio.md](sesiones-por-espacio.md)) | Una carpeta por sesión | Los borra con las cookies |
| Ollama y sus modelos, si se prepara desde Rumba ([asistente.md](asistente.md)) | Carpeta `Ollama` de los datos de Rumba | No los toca: se borran con «Quitar Ollama y sus modelos» |
| Claves del asistente ([asistente.md](asistente.md)) | Preferencias, cifradas por el sistema | No las toca: se quitan con «Olvidar» |

El asistente viene apagado. Solo se conecta cuando preguntas, y solo al servicio que hayas elegido y con tu clave, o a un programa de tu propio equipo.

Al pulsar «Preparar todo» con Ollama, Rumba descarga el programa de `github.com` y Ollama descarga el modelo de `registry.ollama.ai`. Esos servidores ven la dirección IP y qué se descarga; no se les manda nada más. Después, lo que preguntas no sale del equipo.

## Conexiones que se mantienen

Medidas con `--log-net-log` durante un minuto con un perfil nuevo. Antes de estos cambios, la mayor parte iba a Google por su página de nueva pestaña (`www.google.com`, `ogads-pa.clients6.google.com`, `play.google.com`, `gstatic.com`); con DuckDuckGo por defecto, casi todo va a `duckduckgo.com`.

| Servidor | Para qué | Decisión |
|---|---|---|
| `update.googleapis.com`, `edgedl.me.gvt1.com` | Actualizador de componentes: Widevine (Netflix, Spotify…), listas de certificados revocados, etc. | Se mantiene. Más adelante, servidor propio. |
| `clients2.google.com` | Actualizaciones de extensiones de la Chrome Web Store. | Se mantiene: necesaria para las extensiones. |
| `dns.google` | DNS seguro: Chromium usa la versión cifrada del DNS que tenga configurado el equipo. | Del equipo, no de Rumba. |

## Pendiente

- Servidor propio para el actualizador de componentes (Widevine y certificados siguen viniendo de Google).
- Algunos textos de Configuración hablan de servicios de Google: se dejan donde el servicio es de verdad de Google (Traductor de Google, subtítulos traducidos, «Servicios de Google»), para que se sepa adónde van los datos.

## Hecho

- Escudos (anuncios, rastreadores, huecos de anuncios y webs peligrosas) sin Google ni extensiones: ver `escudos.md`. Sustituyen a Safe Browsing con listas públicas que van con Rumba y se actualizan desde su servidor.
- Configuración: «Tú y Google» se llama «Tú y Rumba» y no sale la página «IA» (funciones de Google que mandan datos a Google y no van sin sus claves; `settings_ui.cc`, parche 0019).
