# Actualizaciones de Rumba

Estado: **servidor en marcha en Plesk** desde el 23 de diciembre de 2026. Están el actualizador, el servidor, los guiones para publicar desde Windows y desde Mac, y las firmas, que están probadas. El 23 de diciembre de 2026 una 1910 para todo el equipo descargó e instaló sola la 1911. Falta verlo en una instalación normal.

## Por qué hace falta

Rumba es un único programa: Chromium, nuestros parches y nuestras funciones se compilan juntos y cada versión nueva lo lleva todo. Chromium estable sale cada 4 semanas, y entre medias hay arreglos de seguridad casi cada semana. Sin actualizaciones automáticas, quien instale Rumba se queda en una versión con fallos conocidos. Por eso el actualizador va en la primera versión publicada.

## Cómo funciona

```
Rumba ──registra versión y canal──▶ Actualizador de Rumba (chrome/updater, en segundo plano)
                                          │  cada 5 h, aunque Rumba esté cerrado
                                          ▼
                    https://actualizaciones.rumbabrowser.com/service/update2/json  (servidor.py, firma CUP)
                                          │  «hay la 160.0.8195.1903: aquí está y esta es su huella»
                                          ▼
                    https://actualizaciones.rumbabrowser.com/descargas/rumba-….crx (paquete firmado con la clave de Rumba)
                                          │  comprueba la huella y la firma, y ejecuta
                                          ▼
                    Windows: mini_installer.exe --do-not-launch-chrome
                    Mac: .install, dentro del .dmg (chrome/updater/mac/.install.sh)
```

- **El actualizador** es el de Chromium (`chrome/updater`), el mismo que usa Chrome en Windows y Mac. Se llama «Actualizador de Rumba», es de Codingvibe y tiene identificadores propios, así que no choca con Chrome ni con Chromium instalados en el mismo equipo.
- **Las respuestas van firmadas** con el protocolo CUP (ML-DSA-44). Aunque alguien se meta en medio de la conexión, no puede hacer creer al actualizador que no hay versiones nuevas, ni darle otra versión.
- **Los paquetes van firmados** con la clave de Rumba. El actualizador solo instala paquetes CRX3 firmados con ella (`crx_pkhash`), aunque vengan del servidor correcto.
- **El actualizador de componentes de Chromium** (Widevine y listas de certificados, que vienen de Google) sigue con la clave de Google. Solo las peticiones al servidor de Rumba usan la de Rumba.

### Cómo llega el actualizador a cada equipo

1. El instalador de Rumba (`mini_installer.exe`) deja `UpdaterSetup.exe` en la carpeta de la versión. También apunta Rumba, con su versión, en la clave del actualizador: `HKCU\Software\Codingvibe\Update\Clients\{id de Rumba}`.
2. Al arrancar, y después cada pocas horas, Rumba se registra en el actualizador. Si el actualizador no está, Rumba lo instala para el usuario sin preguntar ni mostrar ventanas, como mucho una vez por sesión.
3. Al desinstalar Rumba se borra esa clave. El actualizador ve que ya no le quedan programas y se desinstala solo.

En las instalaciones para todo el equipo (`--system-level`), el actualizador lo instala el administrador con `UpdaterSetup.exe --install --system` (está en la carpeta de la versión, en `C:\Program Files\Rumba\Application`). Rumba no puede hacerlo sin permisos. Estas instalaciones solo reciben la Estable: la barra de comandos no les ofrece la Beta.

Los actualizadores instalados por versiones anteriores al 17 de diciembre de 2026 preguntan a una dirección provisional que no existe y no se arreglan solos: hay que ejecutar un `UpdaterSetup.exe --install` nuevo.

### Si Rumba está abierta al actualizarse

El instalador no puede cambiar `rumba.exe` mientras se usa: deja la versión nueva al lado, como `new_rumba.exe`, y apunta una orden para cambiarla. Rumba la ejecuta al cerrarse o al abrirse.

- **Instalación normal**: la ejecuta ella misma.
- **Para todo el equipo**: hacen falta permisos, así que se la pide al actualizador, que la busca en `HKLM\…\Codingvibe\Update\Clients\{id de Rumba}\Commands\cmd` (`core/actualizador/orden_cambio.h`) y solo acepta programas de «Archivos de programa». No pregunta nada.

Hasta la 1911, en las instalaciones para todo el equipo la orden no llegaba y Rumba se quedaba en la versión vieja. Como quien pide el cambio es la versión que está abierta, **al pasar de la 1911 (o anterior) a otra hay que hacerlo a mano una vez**, con Rumba cerrada:

```powershell
Start-Process "C:\Program Files\Rumba\Application\<versión nueva>\Installer\setup.exe" -ArgumentList "--rename-chrome-exe --system-level" -Verb RunAs
```

### «Acerca de Rumba»

`rumba://settings/help` busca versiones nuevas a través del actualizador. Muestra el progreso y, cuando hay una versión nueva instalada, el botón para reiniciar. Si el actualizador no está o no responde, muestra el error. Si ya se instaló una más nueva en segundo plano, pide reiniciar en vez de decir que está al día.

## Canales

- **Estable**: para todos.
- **Beta**: sale unos días antes, para quien quiera probar. Recibe la más nueva de las dos, así que cuando una versión pasa a Estable, la Beta no se queda atrás.

El canal se cambia desde la barra de comandos, con «Recibir las versiones beta de Rumba» y «Volver a las versiones estables de Rumba». Las dos acciones abren «Acerca de», que comprueba al momento.

Por dentro, el canal es el valor `ap` en `HKCU\Software\Codingvibe\Update\ClientState\{id de Rumba}` (`beta` o `estable`). El actualizador lo lee en cada comprobación y el servidor da la Beta si `ap` contiene «beta». Volver a Estable no baja de versión: Rumba espera a que Estable alcance a la Beta.

## Número de versión

El actualizador compara versiones, así que cada publicación tiene que tener un número mayor que la anterior, también cuando solo cambia Rumba.

- Los tres primeros números son los de Chromium. El cuarto es `parche de Chromium × 100 + revisión de Rumba`. Por ejemplo, Chromium 160.0.8195.19 con la tercera revisión de Rumba es `160.0.8195.1903`.
- `publicar.ps1` escribe ese número en `chromium\src\chrome\VERSION`, partiendo de la versión de Chromium que hay en git.
- **A las webs no les llega la revisión**, así que no pueden distinguir a quien usa Rumba:
  - el agente de usuario solo dice `160.0.0.0`;
  - la versión completa (Client Hints, `Sec-CH-UA-Full-Version-List`) es la de Chromium, `160.0.8195.19` (`components/embedder_support/user_agent_utils.cc`).
- Para la gente se puede mostrar un nombre propio («Rumba 1.0») con la versión de Chromium al lado.

## Claves

Se crearon el 14 de diciembre de 2026 con OpenSSL 3.5:

| Clave | Para qué | Privada (fuera de git) | Pública (en Rumba) |
|---|---|---|---|
| CRX | Firmar los paquetes | `claves\crx-rumba.pkcs8.der` (RSA 4096) | Su huella, en `core/actualizador/actualizador.gni` (`rumba_crx_pkhash`) |
| CUP versión 1 | Firmar las respuestas del servidor | `claves\cup-rumba-mldsa44.pem` (ML-DSA-44) | `core/actualizador/clave_cup.h` |

- **La carpeta `claves\` no se sube a git** (está en `.gitignore`). Guarda una copia cifrada fuera de este equipo, por ejemplo en un gestor de contraseñas. Si se pierde la clave CRX, las versiones ya instaladas no aceptarán paquetes nuevos y habría que reinstalar Rumba a mano en todos los equipos.
- En el servidor solo va la clave CUP, como `claves/cup-1.pem`. La clave CRX no sube nunca: solo está en los equipos que publican.
- **Para publicar desde el Mac** hace falta `claves/crx-rumba.pkcs8.der` también en el Mac, en la carpeta `claves/` del proyecto. Pásala tú, con un USB o el gestor de contraseñas; nunca por el repositorio, el correo ni el servidor.
- **Cambiar la clave CUP**:
  1. Crea una clave nueva (versión 2).
  2. Ponla en `clave_cup.h` con `kVersionClaveCup = 2`.
  3. Súbela al servidor como `cup-2.pem`, sin quitar la 1.

  El servidor firma con la versión que le pide cada Rumba.

## Montar el servidor

Solo hace falta Python 3.8 o posterior. La firma ML-DSA-44 va en `mldsa.py`: el `openssl` de Ubuntu 24.04 no sabe hacerla (hace falta el 3.5).

### Con Plesk

Todo queda en la carpeta del dominio, como el relevo:

```text
/var/www/vhosts/rumbabrowser.com/actualizaciones.rumbabrowser.com/actualizaciones/
  servidor.py  mldsa.py      de servidor/actualizaciones/
  claves/cup-1.pem           la clave CUP; no se publica
  datos/publicaciones.json   lo pone el guion de publicar
  publico/                   lo único que se ve desde fuera
    descargas/  listas/
```

1. **DNS**: un registro A de `actualizaciones` que apunte a la IP del servidor.
2. **Subdominio** `actualizaciones.rumbabrowser.com` en Plesk, con raíz del documento `actualizaciones.rumbabrowser.com/actualizaciones/publico`, y certificado de Let's Encrypt.
   La raíz tiene que ser `publico`, no la carpeta de arriba: si no, la clave se puede descargar. Antes de subirla, comprueba desde fuera que `/actualizaciones/servidor.py` y `/servidor.py` dan 404.
3. En el administrador de archivos, dentro de `actualizaciones` (al lado de `publico`): sube `servidor.py` y `mldsa.py`, y crea las carpetas `claves` y `datos`; dentro de `publico`, `descargas` y `listas`.
4. Sube `claves\cup-rumba-mldsa44.pem` (está en el equipo de Windows) a `actualizaciones/claves` y llámala `cup-1.pem`. Permisos: solo lectura y escritura para el propietario (600).
5. Comprueba, por SSH. `USUARIO` es el usuario del sistema del dominio (`stat -c %U /var/www/vhosts/rumbabrowser.com/httpdocs`):

   ```bash
   runuser -u USUARIO -- python3 /var/www/vhosts/rumbabrowser.com/actualizaciones.rumbabrowser.com/actualizaciones/servidor.py --comprobar
   ```

   Tiene que decir `BIEN cup-1.pem: firma; pública 2fdab6d5f4f2317f`. Si el número es otro, la clave no es la que lleva Rumba.
6. **Herramientas y configuración → Tareas programadas**: un comando de `root`, cada minuto (`* * * * *`), sin notificaciones. Es lo mismo que en el relevo ([sincronizacion.md](sincronizacion.md)); no uses «Ejecutar ahora»:

   ```text
   /usr/sbin/runuser -u USUARIO -- /usr/bin/flock -n -E 0 /var/www/vhosts/rumbabrowser.com/actualizaciones.rumbabrowser.com/actualizaciones/servidor.lock /usr/bin/python3 /var/www/vhosts/rumbabrowser.com/actualizaciones.rumbabrowser.com/actualizaciones/servidor.py
   ```
7. En el subdominio, «Configuración de Apache y nginx» → «Directivas adicionales de nginx»:

   ```nginx
   location = /service/update2/json {
       proxy_pass http://127.0.0.1:8091;
       # La firma va en las cabeceras y ocupa casi 10 KB: sin esto, nginx da 502.
       proxy_buffer_size 32k;
       proxy_buffers 4 32k;
       proxy_busy_buffers_size 64k;
       access_log off;
       error_log /dev/null crit;
   }
   location = /salud {
       proxy_pass http://127.0.0.1:8091;
       access_log off;
   }
   location ^~ /descargar/ {
       proxy_pass http://127.0.0.1:8091;
       access_log off;
   }
   location ^~ /descargas/ {
       try_files $uri =404;
       add_header Cache-Control "public, max-age=31536000, immutable";
       access_log off;
   }
   location ^~ /listas/ {
       try_files $uri =404;
       add_header Cache-Control "no-cache";
       access_log off;
   }
   ```
8. Desde otro equipo, `https://actualizaciones.rumbabrowser.com/salud` tiene que devolver `{"ok":true}`. Un `502` es que nginx está bien y el servidor no está en marcha.

Para actualizarlo: sube los `.py` nuevos y `pkill -f actualizaciones/servidor.py`; vuelve solo en un minuto. Publicar una versión no pide reiniciar nada.

### Sin Plesk

1. `useradd --system rumba`, la misma carpeta en `/srv/rumba` y `chown -R rumba:rumba /srv/rumba`.
2. `rumba-actualizaciones.service` a `/etc/systemd/system/` y `systemctl enable --now rumba-actualizaciones`.
3. Caddy (pone el HTTPS solo) con `servidor/actualizaciones/Caddyfile`.

La dirección `https://actualizaciones.rumbabrowser.com` está en `core/actualizador/actualizador.gni` y va dentro de Rumba y del actualizador. Si cambia, se cambia ahí y se vuelve a compilar.

El mismo servidor sirve las listas de los escudos en `/listas/` (las sube `scripts/windows/publicar-listas.ps1`; ver docs/escudos.md, «Listas al día»).

El servidor no guarda nada de las peticiones: no tiene registros, y el proxy tampoco (`access_log off`). Solo lee `publicaciones.json` y responde.

### Probar el servidor en local

```bash
python3 servidor/actualizaciones/prueba_servidor.py
```

Arranca el servidor con una clave inventada y le pregunta como el actualizador. Comprueba la firma con los vectores del NIST (los trae Chromium) y con la que hizo OpenSSL 3.5 con la clave de Rumba.

La prueba `core/actualizador/cup_unittest.cc` (`rumba_actualizador_unittests`) usa el código de Chromium para comprobar:

- que una respuesta firmada por este servidor es válida;
- que deja de serlo si cambia la respuesta o el nonce.

La respuesta de la prueba está en `core/actualizador/prueba_cup.h`. Si cambia la clave CUP, hay que generarla de nuevo con el servidor en local.

## Publicar una versión

Antes, escribe lo que trae en `core/novedades/novedades.json` ([novedades.md](novedades.md)): los guiones se paran si falta.

Son dos pasos, iguales en los dos equipos:

1. **Prepararla**, con el guion de cada sistema (abajo) y sin indicar servidor. Los paquetes quedan en `publicaciones/descargas/` y sus datos en `publicaciones/publicaciones.json`.
2. **Subirla**: `python scripts/subir.py` (en Mac, `python3`). Con `--ver` dice qué subiría sin conectarse. Con `--solo-datos` no sube los paquetes, si ya están en el servidor.

`subir.py` va por una sola conexión SSH y la contraseña la pide `ssh` en la terminal: no se guarda. El usuario y el servidor se preguntan la primera vez y quedan en `claves/servidor.txt`, que no va a git. Sirve el usuario del sistema del dominio (con acceso SSH en `/bin/bash`) o `root`; con `root`, los archivos quedan a nombre del dueño de la carpeta.

En el servidor guarda los paquetes, comprueba su huella y solo al final los anuncia. Une los datos con los que ya hay, así que cada equipo publica lo suyo sin borrar lo del otro, y deja el anterior en `publicaciones.json.anterior`. No acepta una versión menor que la publicada ni cambiar un archivo ya publicado por otro con el mismo nombre. Después, haz commit de `publicaciones.json`: queda igual que el del servidor.

`--servidor` / `-Servidor` en los guiones de preparar sube con `scp`, pide la contraseña varias veces y pone el `publicaciones.json` de este equipo encima del que haya: mejor `subir.py`.

### Desde Mac

```bash
python3 scripts/mac/publicar.py --canal beta --revision 1
```

En Mac, Rumba pregunta como `com.codingvibe.rumba`, no con el identificador de Windows: el guion la apunta con los dos, porque el botón de la web usa el otro. Si falta, «Acerca de» da el error `-10006` (aplicación desconocida).

Tras un `git pull` que cambie `parches/`, ejecuta antes `scripts/mac/aplicar-parches.sh`: este guion solo copia `core/`. La firma la busca en el llavero, y para notarizar usa las credenciales `rumba-notario`.

Pone el número de versión, compila, firma y notariza (`empaquetar.sh`), hace los paquetes de Rumba (el `.dmg`) y del actualizador, y los apunta. Para pasar una Beta a Estable: la misma revisión con `--canal estable --sin-compilar`.

### Desde Windows

```powershell
.\scripts\windows\publicar.ps1 -Canal Beta -Revision 1 -Servidor rumba@actualizaciones.rumbabrowser.com
```

Tras un `git pull` que cambie `parches/`, ejecuta antes `scripts\windows\aplicar-parches.ps1`, sin `-Revertir`: solo escribe lo que cambia y la compilación aprovecha lo anterior.

1. Pone el número de versión (`-Revision`, de 0 a 99).
2. Compila la versión de distribución (`compilar-chromium.ps1 -Distribucion`). Si solo cambia Rumba, tarda unos minutos; con un Chromium nuevo, horas.
3. Crea los paquetes CRX de Rumba (`mini_installer.exe`) y del actualizador (`UpdaterSetup.exe`), firmados con la clave de Rumba.
4. Los apunta en `publicaciones\publicaciones.json`, en el canal pedido.
5. Sube por SSH los paquetes, el instalador para la web y `publicaciones.json`. `publicaciones.json` se cambia de golpe, así que el servidor nunca lee uno a medias.

Sin `-Servidor`, lo deja todo en `publicaciones\`. Los paquetes (`publicaciones\descargas\`) no se versionan; `publicaciones.json` sí, porque es el registro de lo publicado.

Para pasar una Beta a Estable, publica la misma revisión con `-Canal Estable -SinCompilar`.

## Piezas en el código

| Qué | Dónde |
|---|---|
| Ajustes: servidor, huella de la clave CRX y activar el actualizador | `core/actualizador/actualizador.gni` (`rumba_servidor_actualizaciones`, `rumba_crx_pkhash`, `rumba_actualizador`) |
| Nombre, empresa e identificadores del actualizador | `chrome/updater/branding.gni` |
| Instalar solo paquetes con la clave de Rumba | `chrome/updater/external_constants_default.cc` |
| Clave CUP según el servidor | `components/update_client/request_sender.cc` y `core/actualizador/clave_cup.h` |
| Identificador de Rumba (`app_guid`) | `chrome/install_static/chromium_install_modes.h` (parche 0002) |
| Activar el actualizador en las versiones de distribución | `chrome/browser/buildflags.gni` (`enable_updater`) |
| «Acerca de» con el actualizador | `core/actualizador/version_updater_win.cc` |
| Cambiar de versión con permisos | `core/actualizador/orden_cambio.cc`, `chrome/browser/first_run/upgrade_util_win.cc`, `install_worker.cc` y `setup_main.cc` |
| Registrar Rumba en el actualizador e instalarlo si falta | `chrome/browser/updater/scheduler_win.cc` |
| Clave del actualizador al instalar y al desinstalar | `chrome/installer/setup/install_worker.cc`, `uninstall.cc` y `core/actualizador/registro.h` |
| `UpdaterSetup.exe` dentro del instalador | `chrome/installer/mini_installer/BUILD.gn` y `chrome.release` (parche 0012) |
| Canal desde la barra de comandos | `core/barra_comandos/barra_comandos.cc` |
| Versión de Chromium para las webs | `components/embedder_support/user_agent_utils.cc` |
| Servidor | `servidor/actualizaciones/` |
| Publicar | `scripts/windows/publicar.ps1` y `scripts/mac/publicar.py` |
| Instalar en Mac: `.install` dentro del `.dmg` | `chrome/updater/mac/.install.sh` y `chrome/installer/mac/signing/pipeline.py` |

Los cambios en archivos de Chromium que no indican parche están en [0017](../parches/0017-actualizador.patch).

`rumba_actualizador` está activado en las compilaciones oficiales (`is_official_build`) de Windows y Mac, es decir, en `out\Release`. En `out\Default` (desarrollo) no hay actualizador.

## Pendiente

- [ ] **Probar el ciclo completo**: instalar una versión, publicar otra mayor y ver que Rumba se actualiza solo y desde «Acerca de». El 16 de diciembre de 2026 se comprobó en local todo menos la instalación: `publicar.ps1` con la revisión 1, los dos paquetes firmados con la clave de Rumba y el servidor ofreciendo la `160.0.8195.1901` a quien tiene la `160.0.8195.19`, con la respuesta firmada. El 26 de diciembre de 2026, en un Mac, una 1914 instalada pasó a la 1915 desde el servidor real, con la firma y la notarización válidas. Falta en Windows.
- **Descartado: que el actualizador se renueve a sí mismo** (26 de diciembre de 2026). Antes de activarse, uno nuevo se prueba actualizando una aplicación de mentira (`qualification_appid`, en `branding.gni`) que el servidor no ofrece. Visto en un Mac real: se descarga el nuevo, pero sigue activo el que se instaló primero, que actualiza Rumba igual. Lo que se arregle en el propio actualizador solo llega con una instalación nueva.
- [ ] **Firma de código en Windows.** Sin ella el actualizador funciona, pero SmartScreen avisa al instalar. Con ella, además, la web puede ofrecer un instalador pequeño que descarga la última versión: `UpdaterSetup.exe` etiquetado con `tag.exe`, porque la etiqueta va dentro de la firma.
- [ ] **La web**: con la primera Estable publicada, los botones de descarga pueden ir a `https://actualizaciones.rumbabrowser.com/descargar/windows` y `/descargar/mac` ([web.md](web.md)).
- [ ] **Listas de los escudos** por el actualizador de componentes, con este mismo servidor, para actualizarlas sin publicar una versión de Rumba.
- [ ] **Máquinas de compilación**, para no tardar horas en cada arreglo de seguridad de Chromium.
