<#
.SYNOPSIS
  Configura (si hace falta) y compila Chromium en chromium\src\out\Default (guía, secciones 7 y 8),
  o la versión de distribución en out\Release con -Distribucion (docs/instalador-windows.md).

.DESCRIPTION
  - Si out\Default no existe, lo crea con la configuración de desarrollo de la guía.
  - Ejecuta gn gen y después autoninja -C out\Default chrome.
  - Impide que el equipo se suspenda mientras compila.
  - Se puede interrumpir con Ctrl+C y volver a lanzar: continúa donde lo dejó.

.PARAMETER Ruta
  Raíz del proyecto. Por defecto, dos niveles por encima de este script.

.PARAMETER Trabajos
  Número de trabajos en paralelo. Por defecto lo decide autoninja. Con 32 GB de RAM, 16 si falta memoria.

.PARAMETER Objetivo
  Qué compilar. Por defecto chrome; con -Distribucion, mini_installer (el instalador).

.PARAMETER Distribucion
  Compilación para publicar: out\Release, oficial (optimizada, sin comprobaciones de depuración,
  sin DLL sueltas). La primera vez tarda varias horas; las siguientes, lo que cambie.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\windows\compilar-chromium.ps1
  powershell -ExecutionPolicy Bypass -File scripts\windows\compilar-chromium.ps1 -Trabajos 16
#>
param(
    [string]$Ruta = (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent),
    [int]$Trabajos = 0,
    [string]$Objetivo = '',
    [switch]$Distribucion
)

$ErrorActionPreference = 'Stop'
$Ruta = $Ruta.TrimEnd('\')
$dt = Join-Path $Ruta 'depot_tools'
$src = Join-Path $Ruta 'chromium\src'
$carpeta = if ($Distribucion) { 'Release' } else { 'Default' }
$out = Join-Path $src "out\$carpeta"
if (-not $Objetivo) { $Objetivo = if ($Distribucion) { 'mini_installer' } else { 'chrome' } }

Write-Host ''
Write-Host 'Rumba · compilación de Chromium' -ForegroundColor White
if (-not (Test-Path (Join-Path $src 'chrome'))) { Write-Host "No está el código en $src. Ejecuta antes descargar-chromium.ps1." -ForegroundColor Red; exit 1 }

$env:Path = "$dt;" + $env:Path
$env:DEPOT_TOOLS_WIN_TOOLCHAIN = '0'

Add-Type -Namespace Rumba -Name Energia -MemberDefinition '[DllImport("kernel32.dll")] public static extern uint SetThreadExecutionState(uint esFlags);'
[void][Rumba.Energia]::SetThreadExecutionState([uint32]'0x80000001')

$inicio = Get-Date
$codigo = 1
Push-Location $src
try {
    $argsGn = Join-Path $out 'args.gn'
    $marcaVersion = Join-Path $out 'rumba-version.txt'   # versión de Chromium compilada la última vez
    $sinBom = [Text.UTF8Encoding]::new($false)
    $version = (Get-Content (Join-Path $src 'chrome\VERSION') | ForEach-Object { ($_ -split '=')[1] }) -join '.'

    # Ajustes para compilar más rápido en desarrollo: quitan herramientas de depuración que no usamos.
    # No valen para las versiones de distribución (esas usarán is_official_build).
    $ajustes = [ordered]@{
        'angle_enable_vulkan_validation_layers' = 'angle_enable_vulkan_validation_layers = false   # capas de validación de Vulkan: solo para depurar gráficos'
        'dawn_enable_vulkan_validation_layers'  = 'dawn_enable_vulkan_validation_layers = false'
        'optimize_webui'                        = 'optimize_webui = false   # no empaqueta ni minimiza las páginas internas: compila antes y se depuran mejor'
        'enable_webui_generate_code_cache'      = 'enable_webui_generate_code_cache = false'
    }

    # Ajustes que cambian cómo se comporta Rumba: se añaden siempre que falten.
    $obligatorios = [ordered]@{
        # Sin esto, las compilaciones de desarrollo activan los experimentos de prueba de Google
        # (testing/variations), que cambian funciones al azar respecto a una versión normal.
        'disable_fieldtrial_testing_config' = 'disable_fieldtrial_testing_config = true   # sin experimentos de prueba de Google'
    }

    # Ajustes de las versiones de distribución: vídeo con H.264 y AAC y vídeo
    # protegido (Widevine). Cambian mucho código, así que solo se ponen al
    # compilar con -Distribucion (docs/codecs.md).
    $ajustesVideo = [ordered]@{
        'proprietary_codecs' = 'proprietary_codecs = true   # H.264, AAC y MP4 (docs/codecs.md)'
        'ffmpeg_branding'    = 'ffmpeg_branding = "Chrome"  # incluye los decodificadores de H.264 y AAC en ffmpeg'
        'enable_widevine'    = 'enable_widevine = true      # vídeo protegido (Netflix, Disney+…); el módulo llega por el actualizador de componentes'
    }

    if ($Distribucion -and (Test-Path $argsGn)) {
        $actual = Get-Content $argsGn
        $faltan = @($ajustesVideo.Keys | Where-Object { $n = $_; -not ($actual -match "^\s*$n\s*=") })
        if ($faltan.Count -gt 0) {
            $nuevas = @($actual) + @('', '# Vídeo') + @($faltan | ForEach-Object { $ajustesVideo[$_] })
            [IO.File]::WriteAllLines($argsGn, [string[]]$nuevas, $sinBom)
            Write-Host "Añadidos $($faltan.Count) ajustes de vídeo a args.gn (recompila buena parte de Chromium)." -ForegroundColor Green
        }
    }

    if ($Distribucion -and -not (Test-Path $argsGn)) {
        New-Item -ItemType Directory -Force -Path $out | Out-Null
        $lineas = @(
            '# Compilación de distribución de Rumba (docs/instalador-windows.md)'
            'is_official_build = true   # optimizada (ThinLTO), sin comprobaciones de depuración, un solo chrome.dll'
            'chrome_pgo_phase = 0       # sin PGO: los perfiles de Google no están descargados (checkout_pgo_profiles)'
            'symbol_level = 0           # sin símbolos de depuración: enlaza con menos memoria'
            'blink_symbol_level = 0'
            'v8_symbol_level = 0'
            ''
            '# Comportamiento de Rumba'
        ) + @($obligatorios.Values) + @('', '# Vídeo') + @($ajustesVideo.Values)
        [IO.File]::WriteAllLines($argsGn, [string[]]$lineas, $sinBom)
        Write-Host "Configuración de distribución creada: $argsGn" -ForegroundColor Green
    } elseif (-not (Test-Path $argsGn)) {
        New-Item -ItemType Directory -Force -Path $out | Out-Null
        $lineas = @(
            '# Compilación de desarrollo de Rumba/Chromium (guía, sección 7)'
            'is_debug = false            # binario optimizado: el navegador va fluido al probarlo'
            'is_component_build = true   # muchas DLL pequeñas: enlazado mucho más rápido tras cada cambio'
            'symbol_level = 0            # solo nombres de funciones; súbelo a 1 o 2 para depurar (recompila todo)'
            'blink_symbol_level = 0'
            'v8_symbol_level = 0'
            ''
            '# Comportamiento de Rumba'
        ) + @($obligatorios.Values) + @('', '# Para compilar más rápido') + @($ajustes.Values)
        [IO.File]::WriteAllLines($argsGn, [string[]]$lineas, $sinBom)   # UTF-8 sin BOM
        Write-Host "Configuración creada: $argsGn" -ForegroundColor Green
    } else {
        Write-Host "Usando la configuración existente: $argsGn" -ForegroundColor Gray
        $actual = Get-Content $argsGn
        $faltan = @($obligatorios.Keys | Where-Object { $n = $_; -not ($actual -match "^\s*$n\s*=") })
        if ($faltan.Count -gt 0) {
            $nuevas = @($actual) + @('', '# Comportamiento de Rumba') + @($faltan | ForEach-Object { $obligatorios[$_] })
            [IO.File]::WriteAllLines($argsGn, [string[]]$nuevas, $sinBom)
            Write-Host "Añadidos $($faltan.Count) ajustes de comportamiento de Rumba a args.gn." -ForegroundColor Green
        }
        # Si ha cambiado la versión de Chromium se recompila casi todo de todas formas:
        # es el momento de añadir los ajustes que falten sin coste extra.
        $anterior = if (Test-Path $marcaVersion) { (Get-Content $marcaVersion -Raw).Trim() } else { $version }
        if ($anterior -ne $version -and -not $Distribucion) {
            $actual = Get-Content $argsGn
            $faltan = @($ajustes.Keys | Where-Object { $n = $_; -not ($actual -match "^\s*$n\s*=") })
            if ($faltan.Count -gt 0) {
                $nuevas = @($actual) + @('', '# Para compilar más rápido (añadido al cambiar de versión)') + @($faltan | ForEach-Object { $ajustes[$_] })
                [IO.File]::WriteAllLines($argsGn, [string[]]$nuevas, $sinBom)
                Write-Host "Chromium $anterior -> $version`: añadidos $($faltan.Count) ajustes para compilar más rápido." -ForegroundColor Green
            }
        }
    }

    # El código propio de core\ se copia en src\rumba antes de compilar.
    & (Join-Path $PSScriptRoot 'sincronizar-core.ps1') -Ruta $Ruta

    Write-Host ''
    Write-Host "[1/2] gn gen out\$carpeta" -ForegroundColor White
    & cmd.exe /c gn gen "out\$carpeta"
    if ($LASTEXITCODE -ne 0) { throw 'gn gen ha fallado (mira el mensaje de arriba).' }

    Write-Host ''
    Write-Host "[2/2] autoninja -C out\$carpeta $Objetivo" -ForegroundColor White
    Write-Host '      La primera vez tarda varias horas. Puedes parar con Ctrl+C y relanzar: sigue donde lo dejó.' -ForegroundColor Gray
    $env:NINJA_SUMMARIZE_BUILD = '1'
    if ($Trabajos -gt 0) { & cmd.exe /c autoninja -j $Trabajos -C "out\$carpeta" $Objetivo }
    else { & cmd.exe /c autoninja -C "out\$carpeta" $Objetivo }
    $codigo = $LASTEXITCODE
    if ($codigo -eq 0) { [IO.File]::WriteAllText($marcaVersion, $version, $sinBom) }
} catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
} finally {
    Pop-Location
    [void][Rumba.Energia]::SetThreadExecutionState([uint32]'0x80000000')
}

$dur = (Get-Date) - $inicio
Write-Host ''
if ($codigo -eq 0) {
    Write-Host ("Compilación terminada en {0:hh\:mm\:ss}." -f $dur) -ForegroundColor Green
    if ($Objetivo -eq 'mini_installer') {
        Write-Host "Instalador: $out\mini_installer.exe" -ForegroundColor Green
    } else {
        Write-Host 'Para abrirlo con un perfil de pruebas:' -ForegroundColor Green
        Write-Host "  & `"$out\rumba.exe`" --user-data-dir=`"$Ruta\chromium\perfil-rumba`""
    }
} else {
    Write-Host ("La compilación se detuvo (código {0}, {1:hh\:mm\:ss})." -f $codigo, $dur) -ForegroundColor Red
    Write-Host 'Si fue por falta de memoria, relanza con: -Trabajos 16' -ForegroundColor Red
    exit 1
}
