# Actualizaciones de Rumba (plan)

Estado: **en marcha**. Hecho: el instalador de Windows sin firmar ([instalador-windows.md](instalador-windows.md)) y los scripts del `.dmg` de Mac ([compilar-chromium-mac.md](compilar-chromium-mac.md)). Falta el actualizador: una versión instalada todavía no se actualiza sola.

## Qué hay que actualizar

Rumba es un único programa: Chromium, nuestros parches y nuestras funciones van compilados juntos. No hay actualizaciones de funciones aparte; cada versión nueva lleva todo.

- **Chromium estable sale cada 4 semanas**, y entre medias hay arreglos de seguridad casi cada semana, a veces de fallos que ya se están explotando. Rumba tiene que poder publicar un arreglo de seguridad en uno o dos días, en Windows y en Mac.
- **Nuestras funciones** van en esas mismas versiones.
- **Lo que sí puede ir aparte** son los datos que no son código, como las listas de los escudos. Para eso está el actualizador de componentes de Chromium, con un servidor propio (pendiente también en [privacidad.md](privacidad.md)).

Por eso el actualizador tiene que estar en la **primera versión publicada**: sin él, quien instale Rumba se queda en una versión que acumula fallos de seguridad.

## Cómo: el actualizador de Chromium

Chromium trae su propio actualizador, `chrome/updater`. Es el que usa Chrome en Windows y Mac, está hecho para que otros navegadores lo adapten (Edge lo usa) y se compila con el resto de Chromium.

- **Uno solo para Windows y Mac**, con el mismo código.
- **Actualiza en segundo plano aunque Rumba esté cerrado**, que es lo importante con los arreglos de seguridad.
- **Se adapta en un archivo**, `chrome/updater/branding.gni`: nombre, empresa, identificadores y dirección del servidor.
- **Respuestas firmadas** (protocolo CUP): aunque alguien se meta en medio de la conexión, no puede colar una actualización falsa.
- **La página «Acerca de» muestra el progreso** y el botón de reiniciar.

Alternativa descartada: Sparkle en Mac y WinSparkle en Windows. Son más sencillos (el servidor es un XML estático), pero son dos sistemas distintos, y WinSparkle solo actualiza con el navegador abierto.

## Piezas

### 1. Instaladores
- **Windows** (hecho, sin firmar): `mini_installer` de Chromium (`chrome/installer`), con el nombre y los iconos de Rumba, `rumba.exe` y `rumba_escudos.dat`.
- **Mac** (scripts hechos, sin probar): `.app` dentro de un `.dmg` (`scripts/mac/empaquetar.sh`, que usa `chrome/installer/mac`).
- El instalador lleva el actualizador, que se registra al instalar.

### 2. Firma del código
Sin firma, los sistemas avisan o directamente no dejan abrir Rumba. **Hay que contratarlo a nombre de quien publique Rumba**:
- **Windows**: certificado de firma de código, o Azure Trusted Signing. Sin él, SmartScreen avisa de que el programa no es de fiar.
- **Mac**: cuenta de Apple Developer (99 $ al año) para firmar con «Developer ID» y notarizar en Apple. Sin ella, macOS no deja abrir Rumba. Su identificador de equipo va en `mac_team_identifier`.

### 3. Servidor de actualizaciones
Responde a «tengo Rumba X en Windows» con «hay la Y: descárgala de aquí, esta es su huella». Habla el protocolo Omaha 3.1/4 (documentado en `docs/updater/` de Chromium) y firma sus respuestas con CUP. Es un servicio pequeño, más el almacén de los instaladores.

- **Alojado en Europa**.
- **Sin identificar a nadie**: el protocolo solo lleva números aleatorios por petición. No se guardan las IP más allá de lo imprescindible.
- Lo escribimos nosotros (es poco código) o usamos uno libre que hable el protocolo.

### 4. Compilar y publicar
- **Hace falta un Mac**: Chromium no se puede compilar para macOS desde Windows. Uno con Apple Silicon y al menos 32 GB de RAM.
- **Máquinas de compilación** para no tardar 3 horas en cada arreglo: una por sistema, propias o alquiladas. Los ejecutores normales de GitHub Actions no tienen disco ni memoria suficientes para Chromium.
- **Un script de publicación** que compile, firme, suba los instaladores y avise al servidor.

### 5. Canales
- **Beta**: unos días antes, para quien quiera probar (los primeros que vengan de Arc).
- **Estable**: para todos.

El actualizador los distingue con el «cohort» del protocolo.

### 6. Número de versión
El actualizador compara versiones, así que cada publicación tiene que tener un número mayor que la anterior, también cuando solo cambia Rumba.

- Propuesta: los tres primeros números son los de Chromium y el cuarto es `parche de Chromium × 100 + revisión de Rumba`. Por ejemplo, `160.0.8195.1903` es Chromium 160.0.8195.19 con la tercera revisión de Rumba.
- El agente de usuario solo muestra el primer número (`160.0.0.0`). La versión completa solo la recibe una web que la pida expresamente (Client Hints), y ahí convendría mandar la de Chromium sin la revisión de Rumba, para no distinguir a sus usuarios.
- Para la gente se muestra un nombre propio, «Rumba 1.0», con la versión de Chromium al lado en «Acerca de».

## Privacidad del actualizador

En `branding.gni` hay que cambiar o vaciar todo lo que apunta a Google:
- `update_check_url`;
- `crash_upload_url` (informes de errores: desactivado de serie);
- `updater_event_logging_url` (registro de eventos);
- `app_logo_url` y `help_center_url`.

Además hay que generar identificadores propios del actualizador (`updater_appid`, `browser_appid` y sus GUID de COM) para no chocar con Chromium ni con Chrome instalados en el mismo equipo. Los del navegador ya son propios: los GUID de Windows (parche 0002) y el identificador de paquete de Mac, `com.codingvibe.rumba` (parche 0001). Este sigue la costumbre de Apple de usar el dominio del editor al revés: conviene que Codingvibe tenga `codingvibe.com`.

## Orden propuesto

1. ~~Instalador de Windows sin firmar, para probar en local.~~ Hecho. Falta lo del actualizador: identificadores, nombres y URL de Rumba en `branding.gni`.
2. Servidor de actualizaciones de pruebas. Comprobar que una versión instalada se actualiza a otra.
3. Firma en Windows.
4. Compilación, `.dmg`, firma y notarización en Mac.
5. Script de publicación y canales Beta y Estable.
6. Listas de los escudos por el actualizador de componentes, con nuestro servidor.

## Qué hace falta decidir o contratar

- [x] Quién publica Rumba: **Codingvibe**. Aparece en la firma, en el instalador y en las propiedades del ejecutable (ya en `BRANDING`, parche 0001). Los certificados y la cuenta de Apple van a su nombre.
- [ ] Certificado de firma para Windows.
- [ ] Cuenta de Apple Developer.
- [ ] Un Mac para compilar.
- [ ] Dominio y alojamiento del servidor de actualizaciones y de las descargas.
- [ ] Máquinas de compilación.
