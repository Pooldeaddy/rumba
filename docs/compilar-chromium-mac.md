# Compilar Rumba en Mac

Guía para preparar un Mac, compilar Rumba y crear su `.dmg`. Es la versión para Mac de [compilar-chromium-windows.md](compilar-chromium-windows.md) y de [instalador-windows.md](instalador-windows.md).

Estado (2026-12-22): **compilan y se abren las dos versiones, la de desarrollo y la de distribución, y hay un `.dmg` firmado y notarizado por Apple** (134 MB, Apple Silicon). Con 16 GB de memoria, compila con `autoninja -local_jobs=6`: con las 10 tareas de serie no cabe y va mucho más lento. Lo que hay que comprobar está en la sección 8.

- **Fuente:** guía oficial de Chromium, [`docs/mac_build_instructions.md`](https://chromium.googlesource.com/chromium/src/+/main/docs/mac_build_instructions.md). Si algo no cuadra, manda la oficial.
- Chromium para Mac **solo se compila en un Mac**: no se puede hacer desde Windows.

---

## 1. Requisitos

| | Mínimo | Recomendado |
|---|---|---|
| Mac | Apple Silicon (M1 o posterior) | M2 Pro/Max o mejor |
| Memoria | 16 GB | 32 GB o más |
| Disco | 150 GB libres en el disco interno | 250 GB |
| macOS | El que pida la versión de Xcode | El último |
| Xcode | El completo, de la App Store (no basta con las Command Line Tools) | El último |

Con Intel también compila, pero mucho más despacio. La primera compilación de distribución puede tardar de 3 a 6 horas según el Mac.

**Dónde va todo:** igual que en Windows, dentro de la carpeta del proyecto: `depot_tools/` y `chromium/` (fuera de git). La ruta no puede tener espacios. Por ejemplo, `~/RUMBA`.

## 2. Xcode

1. Instala **Xcode** desde la App Store y ábrelo una vez para que instale sus componentes.
2. Selecciónalo y acepta la licencia:

```bash
sudo xcode-select -s /Applications/Xcode.app/Contents/Developer
sudo xcodebuild -license accept
sudo xcodebuild -runFirstLaunch
xcodebuild -downloadComponent MetalToolchain   # 839 MB; sin él falla la compilación
```

## 3. Preparar el entorno

```bash
git clone https://github.com/Pooldeaddy/rumba.git ~/RUMBA
cd ~/RUMBA
scripts/mac/configurar-entorno.sh
```

Comprueba memoria, disco y Xcode, y descarga `depot_tools` en `depot_tools/`. Los scripts lo ponen en el `PATH` ellos mismos; si quieres usar `gn` o `autoninja` a mano, añade esto a `~/.zshrc`:

```bash
export PATH="$HOME/RUMBA/depot_tools:$PATH"
```

## 4. Descargar Chromium y convertirlo en Rumba

```bash
scripts/mac/descargar-chromium.sh     # la versión de CHROMIUM_VERSION, sin historial (1–3 h)
scripts/mac/aplicar-parches.sh        # copia core/, aplica parches/, iconos y textos con la marca
```

Hacen lo mismo que sus equivalentes de Windows, con las mismas opciones: `--trabajos 4` si Google responde con errores 429, y `--revertir` para retirar los parches. Tras un `git pull` se repite `aplicar-parches.sh` sin revertir antes: solo escribe los archivos que cambian.

## 5. Compilar

**Desarrollo** (`out/Default`): para probar cambios. Enlaza rápido.

```bash
scripts/mac/compilar-chromium.sh
out=chromium/src/out/Default
"$out/Rumba.app/Contents/MacOS/Rumba" --user-data-dir="$PWD/chromium/perfil-rumba"
```

**Distribución** (`out/Release`): la que se publica. Oficial, optimizada, para Apple Silicon (`target_cpu = "arm64"`). Compila también las herramientas de firma de Chromium (`Rumba Packaging/`).

```bash
scripts/mac/compilar-chromium.sh --distribucion
```

Para Intel haría falta otra carpeta con `target_cpu = "x64"`, y para un único `.app` que valga en los dos, unir ambos con `chrome/installer/mac/universalizer.py`. De momento solo Apple Silicon: es lo que tiene casi todo el que viene de Arc.

## 6. Icono

Los iconos de Mac se generan desde Windows o Mac con `core/herramientas/generar_iconos.py`, a partir de [`core/marca/logo-mac.svg`](../core/marca/logo-mac.svg) (la ola de Rumba en el cuadrado redondeado de macOS):

- `app.icns` y `Assets.xcassets`: el icono hasta macOS 15.
- `AppIcon.icon`: el de macOS 26, con capas (fondo blanco u oscuro y la esfera), que el sistema ilumina y adapta al modo oscuro y tintado.

El `.app` usa un archivo compilado, **`Assets.car`**, que solo se puede crear en un Mac. Hay que volver a hacerlo cada vez que cambian los iconos. **El que hay en git es el de antes del 2026-12-25** (la ola en el cuadrado entero): hasta rehacerlo, Rumba cerrada enseña ese:

```bash
scripts/mac/generar-assets-car.sh     # deja Assets.car en parches/archivos/…/mac/
scripts/mac/aplicar-parches.sh        # lo copia a chromium/src
```

Después hay que subir `Assets.car` a git. Si el icono de macOS 26 no queda bien, ábrelo con Icon Composer (viene con Xcode): `parches/archivos/chrome/app/theme/chromium/mac/AppIcon.icon`.

## 7. Crear el `.dmg`

**Para probar** (sin firma), en tus propios Mac:

```bash
scripts/mac/empaquetar.sh
```

Deja `out/Release/Rumba-<versión>-arm64-sin-firmar.dmg`. En otro Mac, si se descarga de internet, macOS no deja abrirlo: hay que hacer clic derecho › Abrir.

**Para publicar** hace falta la cuenta de Apple Developer de Codingvibe (99 $ al año, ver [actualizaciones.md](actualizaciones.md)):

1. En Xcode › Settings › Accounts, entra con la cuenta y crea un certificado **Developer ID Application**.
2. Guarda las credenciales del notario de Apple en el llavero (una vez):

```bash
xcrun notarytool store-credentials rumba-notario --apple-id <correo> --team-id <EQUIPO>
```

3. El identificador del equipo ya está puesto en `MAC_TEAM_ID` de `chrome/app/theme/chromium/BRANDING` (parche 0001) y en `rumba_mac_team_identifier` (`core/actualizador/actualizador.gni`), que usa el actualizador. Si cambia la cuenta, cambia los dos y recompila.
   Compila también el firmador del actualizador: `autoninja -C out/Release chrome/updater/mac/signing chrome/updater/tools:RumbaUpdaterUtil chrome/updater/mac:updater_install_script`.
4. Firma, empaqueta y notariza:

```bash
RUMBA_IDENTIDAD="Developer ID Application: <NOMBRE> (<EQUIPO>)" \
RUMBA_NOTARIO=rumba-notario \
scripts/mac/empaquetar.sh
```

El nombre exacto lo da `security find-identity -v -p codesigning`. Tarda unos 5 minutos.

Primero firma el actualizador (`sign_updater.py`), que va dentro de la app, y luego usa el firmado de Chromium (`sign_chrome.py`): firma cada parte del `.app` con sus permisos, crea el `.dmg`, lo envía a Apple y le grapa el resultado. El `.dmg` queda en `out/Release/firmado/`, y `empaquetar.sh` deja una copia en el escritorio (o en `RUMBA_DESTINO`), también del que va sin firmar. Con la copia nueva hecha, borra del escritorio los `.dmg` de Rumba anteriores (en `RUMBA_DESTINO` no borra nada).

## 8. Qué está hecho y qué hay que comprobar

Hecho (parches y `parches/archivos`):

| | Valor |
|---|---|
| Nombre de la aplicación | `Rumba.app`, con procesos `Rumba Helper` |
| Identificador del paquete | `com.codingvibe.rumba` (`MAC_BUNDLE_ID`, parche 0001) |
| Carpeta del perfil | `~/Library/Application Support/Rumba` (parche 0013) |
| Preferencias iniciales para administradores | `Rumba/Rumba Initial Preferences` (parche 0013) |
| Llavero | «Rumba Safe Storage»: es lo que enseña macOS al pedir permiso para el llavero (parche 0013) |
| Iconos | `app.icns`, `Assets.xcassets` y `AppIcon.icon` de Rumba |
| Textos | Los mismos de Windows, con la marca (marca.py) |
| Importar desde Arc | Busca `~/Library/Application Support/Arc/StorableSidebar.json` |

Por comprobar en el primer Mac:

- [x] Que compila (`out/Default`).
- [ ] `Assets.car` (sección 6).
- [ ] La barra lateral, los espacios y la barra de comandos con la barra de menús y los atajos de Mac (⌘ en vez de Ctrl).
- [ ] Lo añadido en diciembre: lista en [traspaso-mac.md](traspaso-mac.md).
- [ ] **Aspecto** ([aspecto.md](aspecto.md)): el cristal de la ventana (`browser_native_widget_mac.mm`), los grises del sistema y «Del sistema» con el color de énfasis. Está escrito sin compilar.
- [ ] **Carpetas** ([carpetas.md](carpetas.md)): crear, cambiar el nombre con F2 y arrastrar.
- [ ] **Importar desde Arc**: el formato de Arc para Mac es el original, del que salió el de Windows, pero no lo hemos visto. Hay que probarlo con espacios, carpetas y pestañas reales, y el historial (`User Data/Default/History`).
- [ ] «Usar Rumba» como navegador predeterminado desde la bienvenida.
- [ ] El `.dmg` sin firmar se abre e instala en `/Applications`.
- [ ] **Listas de los escudos dentro de `Rumba.app`**: en Windows van junto a `rumba.exe` (`rumba_escudos.dat`, `rumba_cosmetico.json`, `rumba_peligrosas.txt`, copiadas por `core/escudos/BUILD.gn` a `out/`). En Mac hay que meterlas en el paquete con un `bundle_data` (a `Resources` del framework) y que `RutaLista` (`core/escudos/actualizar_listas.cc`) las busque allí (`base::apple::FrameworkBundlePath()`) en vez de en `DIR_MODULE`. Sin eso, los escudos usan la lista corta de respaldo, sin huecos ni webs peligrosas, hasta la primera descarga del servidor.
- [ ] **Actualizador**: se instala y se registra solo, y desde el 23 de diciembre de 2026 el `.dmg` lleva `.install`, lo que ejecuta para poner la versión nueva. Falta el ciclo completo con el servidor en marcha y el cambio de canal ([actualizaciones.md](actualizaciones.md)).
- [ ] **Vídeo**: H.264/AAC y Widevine (castLabs) en Mac necesitan la firma VMP de castLabs además de la de Apple (`docs/codecs.md`).
- [x] Con cuenta de Apple: firma y notarización sin errores (`spctl -a -vv` dice «Notarized Developer ID»; `empaquetar.sh` lo comprueba solo). `codesign --verify --strict` protesta por atributos `FinderInfo` vacíos del `.dmg`: no afecta, sin `--strict` pasa.
