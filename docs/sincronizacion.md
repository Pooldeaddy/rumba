# Sincronización sin nube (diseño)

> Estado (2026-12-17): diseño aprobado en lo esencial. Hecho: el relevo (`servidor/sincro/relevo.py`, probado con `prueba_relevo.py`) y, en el navegador, `core/sincro/` (cadena, almacén con sus pruebas, conexión y servicio) con la pantalla **Biblioteca → Ajustes → Sincronización**. Viajan los ajustes de aspecto, los espacios (nombre, color, orden, carpetas y favoritos), los pines, los marcadores, las contraseñas y la lista de extensiones (que en los demás se instalan con un clic, no solas). Va antes del lanzamiento.

## En el código

| Pieza | Archivo |
| --- | --- |
| Secreto, código, sala y cifrado | `core/sincro/cadena.{h,cc}` |
| Registros, reloj de Lamport, mezcla, lápidas | `core/sincro/almacen.{h,cc}` (`rumba_sincro_unittests`) |
| WebSocket al relevo, sin cookies | `core/sincro/tubo.{h,cc}` |
| Servicio por perfil (no en incógnito ni invitado) | `core/sincro/servicio.{h,cc}`; se crea en `chrome_browser_main_extra_parts_profiles.cc` |
| Espacios, carpetas, favoritos y pines | `core/sincro/lateral.{h,cc}` (se compila con el lateral y se registra desde el selector de espacios) y `carpetas::Retratar`/`Igualar` en `core/carpetas/carpetas.cc` |
| Qué se manda y qué se repone del lateral | `core/sincro/vigia.{h,cc}`, sin navegador (`vigia_unittest.cc`) |
| Mezcla de dos versiones de un espacio o de los pines | `core/sincro/mezcla.{h,cc}` (`mezcla_unittest.cc`: tres equipos al azar con mensajes perdidos) |
| Configuración y buscadores | `core/sincro/ajustes.{h,cc}` y `core/sincro/buscadores.{h,cc}` |
| Marcadores | `core/sincro/marcadores.{h,cc}`: un registro por marcador y por carpeta, con su uuid de Chromium; las carpetas fijas (barra, otros, móvil) tienen el mismo uuid en todas partes |
| Extensiones | `core/sincro/extensiones.{h,cc}`: solo las de la tienda instaladas a mano; en los demás aparecen en Biblioteca → Ajustes → Sincronización con «Instalar» |
| Contraseñas | `core/sincro/contrasenas.{h,cc}`: un registro por contraseña; el identificador es el SHA-256 de su clave única (web, campos y usuario). No viajan las de «nunca guardar» ni las de inicio con otra cuenta |
| Notas y recordatorios | `Servicio::AlCambiarLista`/`AplicarLista` en `core/sincro/servicio.cc`: un registro por nota o recordatorio, con su id. Las imágenes de las capturas no viajan |
| Pantalla | `core/paginas/biblioteca.{html,ts,css}` y `core/biblioteca/biblioteca_ui.cc` |

- El código de la cadena se guarda en `rumba.sincro.cadena`, cifrado con el cifrado del sistema (DPAPI en Windows, Llavero en Mac).
- Lo sincronizado se guarda en `Rumba sincro.json` dentro del perfil, cifrado con el cifrado del sistema (como la cadena); se escribe dos segundos después del último cambio y al cerrar.
- **El lateral**: cada espacio es un registro con todo su contenido (`{"n","c","o","f":[…]}`), y los pines otro. Cada 4 segundos se compara el lateral con lo último visto y se manda lo que ha cambiado; lo que llega se aplica reaprovechando las pestañas que ya están (por su dirección), abriendo sin cargar las que faltan y cerrando las que sobran. El identificador de cada espacio se guarda con la sesión, junto a sus carpetas; si no se puede leer, se recupera por el nombre.
- **Que algo no se vea no quiere decir que se haya borrado** (`Vigia`). Hasta la 1913, una ventana en blanco podía ocupar el sitio de la que tenía los espacios, y su vacío se mandaba a los demás equipos: así se perdió un lateral entero el 2026-12-25. Desde la 1914:
  - Un espacio, una web o un pin solo cuentan como borrados si desaparecen de una ventana que **sigue abierta**. Cerrar una ventana, o que la sesión no se recupere, no borra nada.
  - Un espacio que acaba de aparecer se compara con lo guardado, y si le faltan webs **se le reponen** antes de mandar nada.
  - Si no queda a la vista ninguno de los espacios guardados, se reponen todos, con los pines.
  - Las ventanas de un equipo enseñan todas lo mismo (desde la 1922, [espacios.md](espacios.md#varias-ventanas)): se mira solo la principal, y lo que llega se pone en ella y pasa a las demás.
  - Al unirse a una cadena se **suma** lo de los dos lados durante los primeros dos minutos: no se cierra ni se borra nada.
  - Los archivos del equipo (`file:`) que haya entre los favoritos no viajan, y lo que llega no los cierra.
  - Antes de aplicar lo que llega se guarda una [copia de los espacios](exportar-importar.md#copias-automáticas).
  - Las versiones anteriores siguen mandando borrados de más: pon todos los equipos en la 1914 **antes** de unirlos.
- Cada web va como `{"u","t"}` y, si se le cambió el nombre, `"n"`. Las versiones anteriores a la 1913 no conocen `"n"`: si una de ellas cambia ese espacio, los nombres de sus pestañas se pierden. Conviene tener todos los equipos al día.
- **Dos cambios al mismo espacio a la vez se juntan** (`mezcla.{h,cc}`, desde la 1916). Cada carpeta y cada web lleva su marca (`"m"`), y el espacio recuerda lo que se ha quitado; el resultado es el mismo en todos los equipos, llegue lo que llegue antes. Hasta la 1915 ganaba el último espacio entero: una carpeta recién creada en un equipo desaparecía si el otro cambiaba algo del mismo espacio (le pasó al usuario el 2026-12-26).
- **Antes de poner lo que llega se apunta lo de aquí**, y lo que se pone es siempre lo que hay en ese momento en el almacén.
- **Una ausencia de menos de 3 segundos no es un borrado** (`kDuda`): un espacio o los pines que se quedan vacíos de golpe se vuelven a mirar antes de contárselo a nadie. La pestaña que se está viendo no se cierra porque se quite en otro equipo: pasa a las del día.
- Lo último visto se guarda con el almacén (`"vistos"`): al volver a abrir Rumba se sabe qué ha cambiado aquí y qué en los demás.
- Un cambio en las carpetas se mira a los 0,6 segundos, sin esperar a la revisión de cada 4.
- **Nada se pierde por el camino**: cada 30 segundos los equipos conectados comparan un resumen de lo que tienen; si no coincide, se dicen qué tienen y se mandan lo que falte.
- **Los mensajes grandes** se escriben por partes (`Tubo::Escribir`). Hasta la 1915, uno que no cabía en la tubería (unos 64 KB) se perdía y dejaba mudos a todos los siguientes hasta volver a conectar.
- Las versiones anteriores siguen mandando el espacio entero y sin marcas: lo que mandan se suma, sin borrar nada. Aun así, pon todos los equipos en la misma versión.
- **La configuración** (`ajustes.{h,cc}`, lista cerrada): aspecto, qué botones se ven y **dónde está cada uno**, paneles web, atajos, reglas de enlaces, archivo, concentración, qué se abre al empezar, idiomas y traducción, ortografía, privacidad, permisos por defecto, webs sin escudos, autocompletar, letra y descargas. También los **buscadores** añadidos a mano y el predeterminado (`buscadores.{h,cc}`).
  - Al unirse, el equipo nuevo **toma la de los demás**: no manda la suya hasta recibir todo, y lo que nadie haya cambiado vuelve a como viene de serie (`Servicio::IgualarAjustes`, a los 8 segundos). Si los demás son de la 1915 o anterior, que no mandan todos sus ajustes, conserva los suyos.
  - No viajan: carpeta de descargas, tamaño de ventanas y paneles, zoom, tipos de letra, icono del Dock, permisos dados a cada web, calendarios, motores del asistente (llevan claves) ni espacios con candado.
- Para probar en un equipo: `python servidor/sincro/relevo.py` y dos perfiles con `--rumba-relevo=ws://127.0.0.1:8090/sala/`.
- Probado así el 2026-12-17 con dos perfiles: espacios y carpetas, marcadores (alta, cambio y borrado), contraseñas (alta y borrado) y ajustes de aspecto, en los dos sentidos. En esa prueba salió que el relevo usaba mal la constante del saludo WebSocket (RFC 6455) y ningún navegador habría podido conectar; corregido, y `prueba_relevo.py` ahora comprueba la respuesta del saludo.
- Mensajes: `{"t":"hola","vector":{…}}` al llegar otro dispositivo y `{"t":"registros","r":[…]}` con lotes de 200 registros o 256 KB como máximo; `{"t":"resumen","h":…}` cada 30 segundos y, si no coincide, `{"t":"inventario","h":[…],"respuesta":…}`; todo cifrado con AES-256-GCM.

## Montar el relevo

Mientras `sincro.rumbabrowser.com` no exista o el relevo no esté en marcha, el código se acepta pero no viaja nada: la pantalla dice «Sin conexión con el servidor».

En los dos casos, primero un registro A de `sincro` que apunte a la IP del servidor.

### Con Plesk (así está montado desde el 2026-12-23)

Todo queda en la carpeta del dominio y se maneja desde el panel. No hace falta `rumba-sincro.service`.

1. En los archivos de `rumbabrowser.com`, una carpeta `relevo` al lado de `httpdocs` (no dentro: ni se publica ni la toca el despliegue de la web), con `relevo.py`. Tiene que ser del usuario del dominio, no de `root`.
2. **Herramientas y configuración → Tareas programadas**: un comando de `root`, cada minuto (`* * * * *`), sin notificaciones. `USUARIO` es el usuario del sistema del dominio (`stat -c %U /var/www/vhosts/rumbabrowser.com/httpdocs`):

   ```text
   /usr/sbin/runuser -u USUARIO -- /usr/bin/flock -n -E 0 /var/www/vhosts/rumbabrowser.com/relevo/relevo.lock /usr/bin/python3 /var/www/vhosts/rumbabrowser.com/relevo/relevo.py
   ```

   `flock` no deja que haya dos a la vez, así que si se cae vuelve en un minuto. `runuser` lo ejecuta sin permisos de administrador. Una tarea del propio dominio no sirve: Plesk la encierra (`chrootsh`) donde no hay Python. No uses «Ejecutar ahora»: no termina nunca.
3. El subdominio `sincro.rumbabrowser.com` con certificado de Let's Encrypt y, en «Configuración de Apache y nginx» → «Directivas adicionales de nginx»:

   ```nginx
   location /sala/ {
       proxy_pass http://127.0.0.1:8090;
       proxy_http_version 1.1;
       proxy_set_header Upgrade $http_upgrade;
       proxy_set_header Connection "upgrade";
       proxy_read_timeout 120s;
       access_log off;
       error_log /dev/null crit;
   }
   ```

Para actualizarlo: sube el `relevo.py` nuevo y `pkill -f relevo/relevo.py`; vuelve solo en un minuto.

### Sin Plesk

1. `useradd --system --user-group --no-create-home rumba`, copia `servidor/sincro/relevo.py` a `/srv/rumba/` y `rumba-sincro.service` a `/etc/systemd/system/`; `systemctl enable --now rumba-sincro`.
2. El `Caddyfile` de `servidor/actualizaciones/` ya lleva `sincro.rumbabrowser.com` (proxy a `127.0.0.1:8090`, sin registros).

### Comprobarlo

Desde otro equipo tiene que responder `101` (se corta sola a los 5 segundos). Un `502` es que nginx está bien, pero el relevo no está en marcha:

```bash
curl -sS -i -m 5 --http1.1 -H 'Connection: Upgrade' -H 'Upgrade: websocket' -H 'Sec-WebSocket-Version: 13' -H 'Sec-WebSocket-Key: AAAAAAAAAAAAAAAAAAAAAA==' "https://sincro.rumbabrowser.com/sala/$(printf '0%.0s' {1..64})"
```

Prueba local: `python servidor/sincro/prueba_relevo.py`. Probado el 2026-12-23 con dos perfiles en un Mac por el servidor real: marcadores y paleta en los dos sentidos, y 100 segundos quietos sin cortes.

El relevo echa a quien pasa 90 segundos sin dar señales; contestar a sus latidos (cada 30) cuenta como señal. Hasta el 2026-12-23 no contaba, y los dispositivos quietos se desconectaban y reconectaban sin parar.

Rumba sincroniza espacios, carpetas, ajustes y contraseñas entre los equipos de una persona **sin que ningún servidor guarde sus datos**. Los datos viajan cifrados de extremo a extremo de un dispositivo a otro y solo viven en ellos.

## Diferencia con Brave

Brave Sync también cifra en el dispositivo, pero **guarda** los datos cifrados en su servidor para que un equipo que se enciende más tarde los recoja. Rumba no guarda nada: el servidor solo hace de cartero entre dispositivos **encendidos a la vez** y olvida cada mensaje al entregarlo.

Consecuencias, explicadas así a quien lo use:

- Los cambios pasan cuando dos dispositivos coinciden encendidos. Si cambias algo en el portátil y lo apagas, el sobremesa lo recibe la próxima vez que coincidan.
- Si se pierden todos los dispositivos, no hay copia en ningún sitio. Para eso sigue el archivo de exportación (`docs/exportar-importar.md`).

## Piezas

```
 Rumba (portátil)                relevo (VPS)                  Rumba (sobremesa)
 ┌──────────────┐   wss://   ┌──────────────────┐   wss://   ┌──────────────┐
 │ registro de  │──cifrado──▶│ sala = huella de │──cifrado──▶│ registro de  │
 │ cambios      │◀───────────│ la cadena; no    │◀───────────│ cambios      │
 └──────────────┘            │ guarda ni anota  │            └──────────────┘
                             └──────────────────┘
```

1. **La cadena** (los dispositivos de una persona). Al crearla, Rumba genera un secreto aleatorio de 32 bytes. Para añadir otro dispositivo se muestra como **código de 55 letras y números** (11 grupos de 5, con comprobación para detectar erratas). También se enseña como QR (el texto `rumba-sincro:` y el código). El secreto nunca sale de los dispositivos.
2. **Claves**, derivadas del secreto con HKDF-SHA256:
   - `sala` = HKDF(secreto, sal "rumba-sincro", info "sala"): identifica la cadena ante el relevo. No permite descifrar nada.
   - `clave` = HKDF(secreto, sal "rumba-sincro", info "clave"): cifra cada mensaje con AES-256-GCM y un nonce aleatorio de 12 bytes.
3. **El relevo** (`servidor/sincro/`, en `sincro.rumbabrowser.com`): un WebSocket que junta a los dispositivos de la misma sala y reenvía los mensajes de uno a los demás.
   - No guarda mensajes, ni IPs, ni registros. No escribe nada en disco.
   - Si un dispositivo está solo en su sala, el mensaje se descarta.
   - Límites: mensajes de 1 MB como máximo, 20 dispositivos por sala y frecuencia limitada por conexión.
4. **El registro de cambios**, en cada dispositivo (`Sincro/` en el perfil): cada cosa sincronizada es un *registro* con su clave, su valor y su marca de tiempo lógica.

## Cómo casan los cambios

- **Cosa a cosa**: cada ajuste, espacio, carpeta, favorito, pin y contraseña es un registro aparte. Cambiar cosas distintas en dos equipos no choca nunca.
- **Gana el más reciente**, con un reloj lógico (Lamport: contador + identificador del dispositivo) en vez de la hora del equipo. Así un equipo con la hora mal no manda sobre los demás.
- **Listas y árboles** (espacios, carpetas, fijadas): cada elemento guarda su padre y su posición (índice fraccionario). Mover, añadir o renombrar son cambios de un solo registro, así que se mezclan sin perder nada.
- **Espacios repetidos**: dos espacios con el mismo nombre y el mismo color son el mismo (`Vigia::UnirIguales`, desde la 1918). Se queda el de identificador menor, para que todos los equipos elijan igual, y recibe las webs del otro sin repetirlas (`UnirEspacios`). Lo que el otro tuviera abierto pasa a él (`QuitarEspacio` y `Mudar`, en `lateral.cc`). Sin nombre, o con otro color, no se unen. Si están en dos ventanas del mismo equipo, el de la otra ventana se queda abierto allí, pero deja de contar como uno más. Hasta la 1917 quedaban repetidos si dos equipos lo creaban por separado, si uno dejaba la cadena y volvía, o si se cerraba y se reabría la ventana sin salir de Rumba: el identificador seguía apuntando al espacio cerrado, y al llegar un cambio se creaba otro.
- **Nombres puestos a mano**: el nombre de cada web lleva su propia marca (`mn` en el texto guardado; si falta, vale `m`), para que un cambio de título o de sitio en un equipo no quite el nombre puesto en otro (desde la 1918). Una web recién añadida sin nombre no quita el que ya tenga en otro equipo. Los pines, además, se comparan con lo que tenía esa ventana: solo se apunta lo que ha cambiado en ella (`PonerLoCambiado`, en `vigia.cc`). Hasta la 1917, al abrir Rumba o al tocar los pines de una segunda ventana se apuntaba su lista entera, y los nombres viejos volvían a todos los equipos.
- **Ventana en blanco** (desde la 1919): en Mac, al cerrar la última ventana Rumba sigue en marcha y descarga el perfil. Al volver desde el Dock, Chromium abría una ventana en blanco en vez de la sesión, y era la sincronización la que reponía los espacios y los pines pasados los 15 segundos de `kEsperaLateral`; las pestañas del día se perdían. Ahora se recupera la sesión ([sesiones-por-espacio.md](sesiones-por-espacio.md#al-abrir-rumba)). Si aun así una ventana sale sin nada fijado habiendo algo guardado (`lateral::EnBlanco`), se repone enseguida (`Servicio::LateralListo`, 0,3 segundos) en vez de esperar.
- **Webs repetidas**: si dos favoritos tienen la misma dirección, cada uno viaja con su propia clave, guardada con él (`k` en el texto guardado), y no con su número de orden. Hasta la 1917 iban numerados: al faltar uno, los de detrás heredaban el nombre del anterior. Al leer una lista, `Emparejar` (`mezcla.cc`) decide cuál es cuál, primero por el nombre y luego por el orden, y `Parejas` (`vigia.cc`) y `Tomar` (`carpetas.cc`) hacen lo mismo al pasarlo a las pestañas.
- **Borrados**: dejan una lápida (registro «borrado») durante 90 días, para que otro equipo no resucite lo borrado.
- **Borrar en un sitio y cambiar en otro**: gana el cambio posterior; si lo último fue editar, el elemento se conserva (propuesto al usuario el 2026-12-17, sin objeción).
- **Contraseñas**: «gana el último», como lo demás. Pendiente: guardar la versión anterior 30 días para poder recuperarla.

## El registro

`core/sincro/diario.{h,cc}` escribe `Rumba sincro registro.txt` en la carpeta del perfil (al pasar de 1 MB, el anterior queda como `… anterior.txt`). Se abre en Biblioteca → Ajustes → Sincronización → «Mostrar el registro». Dice qué cambia aquí y se manda, qué llega, cómo queda y si la ventana tiene lo que se le ha puesto («coincide» o «NO COINCIDE»), y por qué hay que esperar si no se puede poner. Solo cubre los espacios y los pines.

De las direcciones y los nombres solo lleva una huella de seis cifras, hecha con el secreto de la cadena: es la misma en todos sus equipos, así que se pueden comparar dos registros («web d80b52: nombre 3dc8f2 -> 2701b4»). Los números entre corchetes son la marca del cambio y el equipo que lo hizo.

## Al conectarse

1. Cada dispositivo manda su **vector de versiones** (el último contador que ha visto de cada dispositivo).
2. Cada uno responde con los registros que al otro le faltan, en lotes cifrados.
3. A partir de ahí, cada cambio local se manda al momento a los demás dispositivos conectados.

**Al unirse a una cadena** el dispositivo no publica nada suyo hasta recibir la primera ronda de los demás (la respuesta al saludo, aunque venga vacía; queda apuntado en `rumba.sincro.recien_unido` por si se cierra antes). Así su espacio «Personal» de serie no llega a los demás como uno más: al aplicar lo recibido, un espacio de aquí aún sin sincronizar y con el mismo nombre se toma como el mismo. Después de aplicar lo recibido solo se da por visto lo que ha llegado; lo demás de aquí se manda en la siguiente revisión.

## Qué se sincroniza (por orden)

| Fase | Qué | De dónde sale |
| --- | --- | --- |
| 1 | Espacios (nombre, emoji, color, orden), favoritos, carpetas (con su color), pines | `core/espacios`, `core/carpetas` |
| 1 | Ajustes de aspecto y de Rumba (lista cerrada de preferencias) | `core/aspecto`, `core/preferencias` |
| 2 | Marcadores | `BookmarkModel` |
| 2 | Lista de extensiones (se instalan desde la tienda en el otro equipo) | `ExtensionRegistry` |
| 3 | Contraseñas | `PasswordStore` |
| — | Historial y pestañas abiertas | Más adelante, si se pide |

## Dispositivos

- Cada dispositivo publica un registro `dispositivo` con su id: `{"nombre","sistema","visto"}` (`visto` en milisegundos). Se vuelve a publicar al abrir la conexión si cambió el nombre o han pasado 6 horas; así «Visto hace…» es aproximado sin mandar nada a cada rato.
- **Conectado ahora**: al cambiar el número de dispositivos de la sala, cada uno manda `{"t":"presente","de":id}` (cifrado, no se guarda); quien lo recibe lo apunta y contesta una vez con el suyo. La lista se vacía al desconectarse.
- **Cambiar el nombre**: hasta 60 letras; se guarda en `rumba.sincro.nombre` y se publica al momento. Es el nombre que sale en «Pestaña enviada desde…».
- **Quitar** un dispositivo deja un registro `quitado` con su id y borra su registro `dispositivo`. Cuando el quitado lo recibe (al conectarse, o al cargar lo guardado), sale de la cadena él solo: deja de mandar y de recibir y olvida el código. Lo que ya tenía se queda en él. Si se quiere volver a unir, se le da el código otra vez (al salir olvida su id y al volver estrena otro, así que el registro `quitado` ya no le afecta).
- Código: `Servicio::Dispositivos`, `Renombrar`, `Quitar`, `PublicarDispositivo`, `Presentarse` y `MirarSiQuitado` en `core/sincro/servicio.cc`.
- Probado el 2026-12-21 con dos perfiles y el relevo en este equipo: los dos se ven con «Conectado ahora», el nombre cambiado llega al otro, el QR se pinta, y al quitar uno sale de la cadena solo y puede volver a unirse con el código. Nota para probar con CDP: el diálogo de confirmar solo avisa de que se ha cerrado en el siguiente fotograma, así que con la ventana tapada parece que «Quitar» no hace nada.

## Enviar una pestaña

- Barra de comandos (Ctrl+T) → «Enviar esta pestaña a mis otros dispositivos» (solo con la sincronización encendida).
- Viaja como un registro más (`envio`: dirección, título, nombre del equipo que la manda y cuándo), cifrado como todo lo demás. Si el otro dispositivo está apagado, la recibe al conectarse, durante 7 días; luego el que la mandó la borra.
- Al llegar se abre en segundo plano en la última ventana usada, y sale un aviso arriba a la derecha («Pestaña enviada desde <equipo>», el título, **Ver** y **Luego**) que se va solo a los 10 segundos. Cada dispositivo apunta las que ya ha abierto (`rumba.sincro.envios_vistos`) para no abrirlas dos veces.
- Código: `Servicio::EnviarPestana` y `RecibirEnvio` en `core/sincro/servicio.cc`; la pestaña y el aviso, en `core/sincro/pestanas.cc` (se compila con el lateral).
- Probado el 2026-12-20 con dos perfiles y el relevo en este equipo: la pestaña de Oporto mandada desde uno se abrió en el otro. El aviso no se llegó a ver en esa prueba (se capturó pasados los 10 segundos).

## En la interfaz

- **Biblioteca → Ajustes → Sincronización** (hecho): «Empezar en este dispositivo» o «Unirme» con el código de otro; el estado («Esperando a tus otros dispositivos», «Sincronizada con N dispositivos», «Sin conexión»), «Ver el código» y «Dejar de sincronizar este dispositivo».
- **Ver el código** enseña también un QR con el código (`components/qr_code_generator`, hecho en `biblioteca_ui.cc`; la página lo pinta en SVG).
- **Leer el QR con la cámara**, en el formulario de «Unirme»: solo sale donde el navegador tiene `BarcodeDetector`, que hoy es Mac. En Windows Chromium no trae lector de QR propio; haría falta una biblioteca (p. ej. quirc), y para eso hay que pedir permiso para descargarla. Mientras, en Windows se escribe el código.
- **Tus dispositivos** (hecho): cada uno con su nombre, su sistema y «Conectado ahora» o «Visto hace…». El de aquí sale primero, con «Cambiar el nombre»; los demás, con «Quitar».
- Más adelante: qué tipos se sincronizan en cada uno.
- Un indicador discreto en el menú de Rumba: «Sincronizado» o «Esperando a tus otros dispositivos».
- Sin cuentas, sin correo y sin contraseña.

## Lo que se le dice a quien lo use

> Tus datos solo viven en tus dispositivos. Viajan cifrados de uno a otro a través de nuestro servidor, que no puede leerlos y no guarda nada. Nadie más tiene la clave, tampoco nosotros.

## Pendiente de decidir más adelante

- Conexión directa en la misma red (sin pasar por el relevo).
- Móvil: no hay Rumba para móvil; si llega, usa el mismo protocolo.
