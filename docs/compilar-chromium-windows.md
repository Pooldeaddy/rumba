# Compilar Chromium en Windows

Guía para preparar un equipo Windows y hacer la primera compilación de Chromium, la base sobre la que construiremos Rumba.

- **Fuente:** guía oficial de Chromium, [`docs/windows_build_instructions.md`](https://chromium.googlesource.com/chromium/src/+/main/docs/windows_build_instructions.md), consultada el 13 de diciembre de 2026. Si algo no cuadra, manda la oficial: cambia a menudo.
- **Comprobación automática:** [`scripts/windows/comprobar-entorno.ps1`](../scripts/windows/comprobar-entorno.ps1) revisa todos los requisitos de esta guía. Solo lee, no cambia nada. Ejecútalo al principio y después de cada sección:

```powershell
powershell -ExecutionPolicy Bypass -File E:\CLAUDE\RUMBA\scripts\windows\comprobar-entorno.ps1
```

- **Configuración automática:** [`scripts/windows/configurar-entorno.ps1`](../scripts/windows/configurar-entorno.ps1) hace por ti las secciones 2, 4 y 5. Visual Studio y el SDK (sección 3) se instalan a mano. Pide confirmación antes de empezar y una sola vez permiso de administrador. Se puede repetir sin problema, y con `-Simular` muestra lo que haría sin cambiar nada:

```powershell
powershell -ExecutionPolicy Bypass -File E:\CLAUDE\RUMBA\scripts\windows\configurar-entorno.ps1
```

---

## 0. Resumen

| Paso | Tiempo aproximado |
|---|---|
| Preparar Windows, Visual Studio y SDK | 1 h |
| depot_tools y git | 15 min |
| Descargar el código (`fetch`) | 1–3 h según la conexión |
| Primera compilación completa | varias horas (orientativo: 2–5 h en un i9 con 32 GB) |
| Compilaciones siguientes (cambios pequeños) | de segundos a minutos |

Durante la descarga y la compilación el equipo **no debe suspenderse ni hibernar**.

## 1. Requisitos

| Requisito oficial | Tu equipo (13-12-2026) | Estado |
|---|---|---|
| Windows 10 o posterior, 64 bits | Windows 11 Pro, compilación 26300 | ✅ |
| Procesador x86-64. «20+ núcleos no es excesivo» | i9-12900KS, 16 núcleos / 24 hilos | ✅ |
| Mínimo 8 GB de RAM; más de 16 GB muy recomendable; «64 GB no es excesivo» | 32 GB | ✅ (puede quedarse justo: ver sección 7) |
| 100 GB libres en NTFS (FAT32 no sirve), en SSD | **E:** NVMe Lexar 2 TB, 567 GB libres | ✅ |
| Visual Studio 2026 (18.0 o posterior) con C++ y MFC/ATL | Solo **Build Tools 2026** 18.7.3, sin esos componentes | ❌ |
| SDK de Windows **10.0.28000.2270** | Solo 10.0.26100.0 | ❌ |
| Debugging Tools for Windows 10.0.26100.3323 o posterior | No instaladas | ❌ |
| Git para Windows | 2.54.0 (en `C:\Program Files\Git`) | ✅ |
| depot_tools al principio del PATH | No instalado | ❌ |

**Dónde va todo:** dentro del propio proyecto, **`E:\CLAUDE\RUMBA`**, en el NVMe. La ruta no tiene espacios, que es lo que exige Chromium. No uses D:, que es un disco duro mecánico. `depot_tools\` y `chromium\` están fuera de git (`.gitignore`) y fuera de las búsquedas de código (`.ignore`). Los scripts usan esta carpeta por defecto.

```
E:\CLAUDE\RUMBA\
├── diseno\  docs\  scripts\   lo nuestro (en git)
├── depot_tools\        herramientas de Google (gclient, gn, autoninja…)
└── chromium\
    ├── .gclient
    └── src\            el código de Chromium
        └── out\Default\   resultado de la compilación
```

## 2. Preparar Windows

Estos pasos necesitan una ventana de **PowerShell como administrador**.

**2.1. Excluir `chromium\` y `depot_tools\` del antivirus.** La guía oficial señala a Defender como un culpable frecuente de compilaciones lentas.

```powershell
Add-MpPreference -ExclusionPath "E:\CLAUDE\RUMBA\chromium", "E:\CLAUDE\RUMBA\depot_tools"
```

> **Si usas otro antivirus** (en tu equipo, **Bitdefender**), Windows apaga Defender y el comando anterior falla con el error `0x800106ba`. En ese caso añade la excepción en el otro antivirus. En Bitdefender: *Protección → Antivirus → Configuración → Administrar excepciones → Añadir una excepción → `E:\CLAUDE\RUMBA\chromium\` y otra para `E:\CLAUDE\RUMBA\depot_tools\`*, activándolas al menos para el análisis al acceder.

**2.2. Desactivar la indexación de búsqueda en `E:\CLAUDE\RUMBA`.** Abre el Explorador, haz clic derecho en `E:\CLAUDE\RUMBA` y entra en *Propiedades → Opciones avanzadas*. Desmarca «Permitir que los archivos de esta carpeta tengan el contenido indizado». La guía oficial dice que la indexación puede provocar errores extraños del sistema de archivos en la primera descarga.

**2.3. Desactivar los alias de Python de la Microsoft Store.** Ve a *Configuración → Aplicaciones → Configuración avanzada de aplicaciones → Alias de ejecución de aplicaciones* y desactiva **python.exe** y **python3.exe** (los de «Instalador de aplicaciones»). depot_tools trae su propio Python y estos alias lo estorban.

**2.4. Evitar que el equipo se duerma** durante la descarga y la compilación (*Configuración → Sistema → Energía*), o al menos mientras dure.

> Las rutas largas de Windows ya están activadas en tu equipo (`LongPathsEnabled = 1`).

## 3. Visual Studio 2026, SDK y herramientas de depuración

**3.1. Visual Studio Community 2026.** Ya tienes *Build Tools 2026*, pero la guía oficial pide Visual Studio, así que instala la edición Community. Las dos pueden convivir.

1. Descarga el instalador de Visual Studio Community 2026 desde la web de Visual Studio de Microsoft.
2. Desde la carpeta de descargas, ejecútalo con los componentes que pide Chromium (el nombre exacto del archivo puede variar):

```powershell
.\VisualStudioSetup.exe --add Microsoft.VisualStudio.Workload.NativeDesktop --add Microsoft.VisualStudio.Component.VC.ATLMFC --includeRecommended
```

Esto equivale a marcar la carga de trabajo **«Desarrollo para el escritorio con C++»** y, dentro de ella, **«Compatibilidad con MFC/ATL»**.

> **Licencia:** Visual Studio Community es gratuito para personas, proyectos de código abierto y organizaciones pequeñas. Si Rumba se desarrolla dentro de una empresa que no cumple esas condiciones, revisa la licencia o usa Professional.

**3.2. SDK de Windows 10.0.28000.2270.** Tienes dos opciones:
- En el instalador de Visual Studio, ve a *Componentes individuales* y marca el **SDK de Windows 11 (10.0.28000)**.
- O descarga el SDK independiente desde la página del Windows SDK de Microsoft (developer.microsoft.com).

**3.3. Debugging Tools for Windows.** Hacen falta para leer los archivos de símbolos grandes (PDB de más de 4 GiB) que genera Chromium. Si el SDK se instaló sin ellas: *Panel de control → Programas y características → Windows Software Development Kit → Cambiar → marca «Debugging Tools for Windows»*.

Vuelve a ejecutar `comprobar-entorno.ps1`: la sección «Visual Studio y SDK» debería salir toda en verde.

## 4. Configurar git

Tienes Git para Windows 2.54. Aplica la configuración recomendada por Chromium. Pon tu nombre y tu correo reales:

```powershell
git config --global user.name "Tu Nombre"
```

```powershell
git config --global user.email "tu-correo@ejemplo.com"
```

```powershell
git config --global core.autocrlf false; git config --global core.filemode false; git config --global core.preloadindex true; git config --global core.fscache true; git config --global branch.autosetuprebase always; git config --global core.longpaths true
```

## 5. depot_tools

depot_tools es el conjunto de herramientas de Google para descargar y compilar Chromium (`fetch`, `gclient`, `gn`, `autoninja`).

**5.1. Descargarlo:**

```powershell
git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git E:\CLAUDE\RUMBA\depot_tools
```

**5.2. Ponerlo al principio del PATH del sistema.** Esto es importante en tu equipo: el PATH del **sistema** ya tiene git (`C:\ServBay\bin`) y Python (`WindowsApps`, `AppData\Local\Python\bin`). Como Windows coloca el PATH del sistema antes que el de usuario, añadir depot_tools solo al de usuario no basta. Necesitas PowerShell **como administrador**:

```powershell
$p = [Environment]::GetEnvironmentVariable('Path','Machine'); [Environment]::SetEnvironmentVariable('Path', 'E:\CLAUDE\RUMBA\depot_tools;' + $p, 'Machine')
```

**5.3. Variables de entorno.** `DEPOT_TOOLS_WIN_TOOLCHAIN=0` hace que se use tu Visual Studio en lugar del compilador interno de Google:

```powershell
[Environment]::SetEnvironmentVariable('DEPOT_TOOLS_WIN_TOOLCHAIN', '0', 'User')
```

Solo si más adelante GN no encuentra Visual Studio, indícale dónde está. La ruta es un ejemplo: compruébala en tu equipo.

```powershell
[Environment]::SetEnvironmentVariable('vs2026_install', 'C:\Program Files\Microsoft Visual Studio\18\Community', 'User')
```

**5.4. Primera ejecución.** Cierra todas las terminales para que se apliquen los cambios. Abre un **Símbolo del sistema (cmd.exe)**, no PowerShell (la guía oficial advierte que otras consolas pueden instalar mal las herramientas), y ejecuta:

```
gclient
```

Descargará el Python y las utilidades que usa depot_tools. Después comprueba que su Python va primero:

```
where python3
```

La primera línea debe ser `E:\CLAUDE\RUMBA\depot_tools\python3.bat`.

## 6. Descargar el código

**Atajo:** [`scripts/windows/descargar-chromium.ps1`](../scripts/windows/descargar-chromium.ps1) hace lo que sigue. Usa el depot_tools del proyecto aunque la terminal se abriera antes de cambiar el PATH, impide que el equipo se suspenda y, si se corta, al relanzarlo continúa con `gclient sync`:

```powershell
powershell -ExecutionPolicy Bypass -File E:\CLAUDE\RUMBA\scripts\windows\descargar-chromium.ps1
```

A mano, en **cmd.exe**:

```
mkdir E:\CLAUDE\RUMBA\chromium
cd /d E:\CLAUDE\RUMBA\chromium
fetch --no-history chromium
```

- `--no-history` ahorra mucho tiempo y espacio, pero descarga solo la versión actual, sin historial. Para esta primera compilación de prueba es lo adecuado. Cuando montemos el fork de Rumba fijaremos una versión estable concreta (ver sección 10).
- La guía oficial avisa de que tarda **más de una hora incluso con buena conexión**.
- Si falla a medias con errores de subrepositorios: `cd src` y luego `gclient sync`.

Al terminar habrá un `.gclient` oculto y la carpeta `src`:

```
cd src
```

## 7. Configurar la compilación

**Atajo para las secciones 7 y 8:** [`scripts/windows/compilar-chromium.ps1`](../scripts/windows/compilar-chromium.ps1) crea `out\Default` con la configuración de abajo (si no existe), ejecuta `gn gen` y compila. Mientras tanto impide que el equipo se suspenda. Admite `-Trabajos 16` si falta memoria:

```powershell
powershell -ExecutionPolicy Bypass -File E:\CLAUDE\RUMBA\scripts\windows\compilar-chromium.ps1
```

A mano:

Crea la carpeta de salida y abre sus opciones:

```
gn gen out\Default
gn args out\Default
```

Se abrirá un editor con el archivo `args.gn`. Para desarrollar en tu equipo, pon esto:

```gn
# Compilación de desarrollo de Rumba/Chromium
is_debug = false            # binario optimizado: el navegador va fluido al probarlo
is_component_build = true   # muchas DLL pequeñas: enlazado mucho más rápido tras cada cambio
symbol_level = 0            # solo nombres de funciones: enlaza más rápido (súbelo a 1 o 2 para depurar)
blink_symbol_level = 0
v8_symbol_level = 0

# Comportamiento de Rumba
disable_fieldtrial_testing_config = true   # sin experimentos de prueba de Google

# Para compilar más rápido
angle_enable_vulkan_validation_layers = false   # capas de validación de Vulkan: solo para depurar gráficos
dawn_enable_vulkan_validation_layers = false
optimize_webui = false   # no empaqueta ni minimiza las páginas internas: compila antes y se depuran mejor
enable_webui_generate_code_cache = false
```

- `is_component_build`, `symbol_level`, `blink_symbol_level` y `v8_symbol_level` vienen de las recomendaciones oficiales para compilar más rápido. `is_debug = false` es elección nuestra: un Chromium en modo debug es muy lento de usar.
- `disable_fieldtrial_testing_config` es obligatorio: sin él, las compilaciones de desarrollo activan los experimentos de prueba de Google (`testing/variations`), que cambian el comportamiento. Por ejemplo, uno de ellos bloquea la pantalla de elección de buscador. El script lo añade siempre que falte.
- Los cuatro últimos quitan herramientas de depuración que no usamos. Ahorran poco: lo que más se nota es la excepción del antivirus.
- `compilar-chromium.ps1` crea este archivo si no existe. Si ya existe, añade los ajustes que falten solo cuando cambia la versión de Chromium, porque entonces se recompila casi todo de todas formas.
- Cambiar `symbol_level` obliga a recompilar todo.
- Las versiones que se publican usan otra carpeta, `out\Release`, con `is_official_build = true`: `compilar-chromium.ps1 -Distribucion`. Ver [instalador-windows.md](instalador-windows.md).

## 8. Compilar y ejecutar

```
autoninja -C out\Default chrome
```

`autoninja` elige solo cuántos trabajos lanzar en paralelo; por debajo usa Siso, el sistema de compilación actual de Chromium. Con 32 GB de RAM puede quedarse sin memoria en los pasos de enlazado. Si ves errores de memoria o el equipo se arrastra, limita los trabajos:

```
autoninja -j 16 -C out\Default chrome
```

Con `set NINJA_SUMMARIZE_BUILD=1` antes de compilar, al final verás un resumen de en qué se fue el tiempo.

Para ejecutar el resultado con un perfil de pruebas aparte:

```
out\Default\rumba.exe --user-data-dir=E:\CLAUDE\RUMBA\chromium\perfil-rumba
```

**Compilación remota:** la compilación distribuida de Google (RBE) es solo para empleados de Google, y la versión para colaboradores externos no admite Windows. Todo se compila en local.

## 9. Mantenerlo al día

Rumba no sigue `main`: usa la versión estable que indica el archivo `CHROMIUM_VERSION`. Para actualizar, cambia ese número y ejecuta:

```powershell
powershell -ExecutionPolicy Bypass -File E:\CLAUDE\RUMBA\scripts\windows\descargar-chromium.ps1
```

El script retira los parches de Rumba, pone `src\` en la etiqueta nueva, sincroniza las dependencias (`gclient sync -D`) y vuelve a aplicar los parches. Los que salgan con `XX` no encajan con la versión nueva y hay que rehacerlos (ver `parches/README.md`).

## 10. Problemas frecuentes

| Síntoma | Solución |
|---|---|
| `gclient` instala mal Python o git | Ejecútalo desde **cmd.exe**, no desde PowerShell ni Git Bash |
| GN recompila cosas sin motivo | Python equivocado en el PATH: `where python3` debe mostrar primero depot_tools |
| Errores extraños de archivos en el primer `fetch` | Desactiva la indexación en `E:\CLAUDE\RUMBA` y repite con `gclient sync` |
| GN no encuentra Visual Studio | Define `vs2026_install` (sección 5.3) |
| Compilación muy lenta | Revisa la exclusión de Defender (sección 2.1) y que el código esté en E: (SSD) |
| `HTTP 429` o `expected flush after ref listing` al sincronizar | Límite de peticiones de Google: espera unos minutos y relanza con `-Trabajos 4` |
| Falta de memoria al enlazar | `autoninja -j 16 …`; cierra otras aplicaciones pesadas |
| Abrir el proyecto en Visual Studio | `gn gen --ide=vs --ninja-executable=autoninja out\Default` y luego `devenv out\Default\all.sln` (tarda en cargar) |

## 11. De Chromium a Rumba

Rumba es Chromium con tres capas encima, todas en el repositorio del proyecto:

| Capa | Dónde | Qué es |
|---|---|---|
| Código propio | `core/` | Se copia en `src\rumba` antes de cada compilación y Chromium lo compila como `//rumba` |
| Parches | `parches/NNNN-*.patch` | Cambios mínimos a archivos de Chromium (nombre del producto, carpeta de perfil…) |
| Archivos sustituidos | `parches/archivos/` | Iconos generados desde `core/marca/logo.svg` con `core/herramientas/generar_iconos.py` |
| Textos | `core/herramientas/marca.py` | Cambia «Chromium» por «Rumba» en la interfaz y sus 81 traducciones, recalculando las huellas que las enlazan |

`marca.py` cambia los textos del navegador (`chromium_strings`), los generales (`generated_resources`, `components_strings`: contraseñas, autocompletar, avisos de seguridad…), los de extensiones y los de Privacy Sandbox. Deja «Chromium» cuando habla del proyecto o de sus autores («The Chromium Authors», «the Chromium open source project», ChromiumOS, chromium.org) y no toca los ejemplos para traductores (`<ph>…</ph>`). Si una actualización de Chromium añade textos con el nombre en otro archivo, se busca con:

```powershell
Select-String -Path E:\CLAUDE\RUMBA\chromium\src\out\Default\locales\es.pak -Pattern 'Chromium' -AllMatches | ForEach-Object { $_.Matches.Count }
```

y se añade el archivo a `GRDS` en `marca.py` y a `$textosMarca` en `aplicar-parches.ps1`.

En este equipo de desarrollo, Windows guardaba en caché el nombre de la primera compilación («Chromium») y lo enseñaba en avisos como el del firewall. Se arregla borrando las entradas de `out\Default\chrome.exe` (hoy `rumba.exe`) en `HKCU:\Software\Classes\Local Settings\Software\Microsoft\Windows\Shell\MuiCache`; Windows las vuelve a crear con el nombre del ejecutable.

Para aplicarlo todo y compilar:

```powershell
powershell -ExecutionPolicy Bypass -File E:\CLAUDE\RUMBA\scripts\windows\aplicar-parches.ps1
```

```powershell
powershell -ExecutionPolicy Bypass -File E:\CLAUDE\RUMBA\scripts\windows\compilar-chromium.ps1
```

Después de un `git pull` basta con repetir las dos órdenes, aunque los parches hayan cambiado: no hace falta `-Revertir` antes. `aplicar-parches.ps1` compara cada archivo de `src\` con lo que dicen los parches de ahora y solo escribe los distintos (`scripts/desarrollo/poner_parches.py`), así que se recompila lo que ha cambiado y nada más. Los textos que quedan igual conservan su fecha.

Si algún archivo de `src\` tiene cambios a mano que no están en ningún parche, avisa, dice cuáles son y no toca ninguno. Para ver qué haría sin escribir nada:

```powershell
E:\CLAUDE\RUMBA\depot_tools\python3.bat -X utf8 E:\CLAUDE\RUMBA\scripts\desarrollo\poner_parches.py parches --ver
```

Cambiar una cabecera muy incluida sigue recompilando muchos archivos.

`aplicar-parches.ps1 -Revertir` deja `src\` como lo publicó Google.

Pendiente: ajustes de privacidad (sin claves de API de Google, telemetría desactivada), configuración de distribución (`out\Release`) y firma del ejecutable.

> **Pendiente de revisar antes de distribuir:** los códecs propietarios (H.264/AAC) y Widevine (DRM para Netflix y similares) tienen implicaciones de licencias. Lo decidiremos cuando lleguemos a la fase de distribución.
