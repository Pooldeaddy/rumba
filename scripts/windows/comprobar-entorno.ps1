<#
.SYNOPSIS
  Comprueba si este equipo está listo para compilar Chromium (base de Rumba) en Windows.

.DESCRIPTION
  Solo lee: no instala ni cambia nada. Requisitos tomados de la guía oficial de Chromium
  (docs/windows_build_instructions.md, consultada el 13-12-2026). Ver docs/compilar-chromium-windows.md.

.PARAMETER Ruta
  Carpeta donde viven depot_tools\ y chromium\ (sin espacios). Por defecto, la raíz del proyecto.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\windows\comprobar-entorno.ps1
#>
param([string]$Ruta = (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent))

$script:fallos = 0
$script:avisos = 0

function Write-Check {
    param([ValidateSet('ok', 'aviso', 'fallo', 'info')][string]$Estado, [string]$Titulo, [string]$Detalle = '', [string]$Solucion = '')
    switch ($Estado) {
        'ok'    { Write-Host '  [OK] ' -ForegroundColor Green -NoNewline }
        'aviso' { Write-Host '  [!!] ' -ForegroundColor Yellow -NoNewline; $script:avisos++ }
        'fallo' { Write-Host '  [XX] ' -ForegroundColor Red -NoNewline; $script:fallos++ }
        'info'  { Write-Host '  [--] ' -ForegroundColor Gray -NoNewline }
    }
    Write-Host $Titulo -NoNewline
    if ($Detalle) { Write-Host " - $Detalle" -ForegroundColor Gray } else { Write-Host '' }
    if ($Solucion -and $Estado -ne 'ok') { Write-Host "       -> $Solucion" -ForegroundColor Cyan }
}

function Get-RegistryPathEntries {
    # Windows construye el PATH efectivo como: sistema y después usuario.
    $machine = [Environment]::GetEnvironmentVariable('Path', 'Machine')
    $user = [Environment]::GetEnvironmentVariable('Path', 'User')
    (($machine, $user) -join ';') -split ';' | Where-Object { $_ } | ForEach-Object { [Environment]::ExpandEnvironmentVariables($_).TrimEnd('\') }
}

Write-Host ''
Write-Host 'Rumba · comprobación del entorno para compilar Chromium' -ForegroundColor White
Write-Host "Ruta de trabajo: $Ruta" -ForegroundColor Gray
Write-Host ''

# --- Sistema -----------------------------------------------------------------
Write-Host 'Sistema' -ForegroundColor White
$os = Get-CimInstance Win32_OperatingSystem
if ([Environment]::Is64BitOperatingSystem -and [int]$os.BuildNumber -ge 10240) {
    Write-Check ok 'Windows de 64 bits' "$($os.Caption) (compilación $($os.BuildNumber))"
} else {
    Write-Check fallo 'Windows 10 u 11 de 64 bits' "$($os.Caption) $($os.OSArchitecture)" 'Chromium necesita Windows 10 o posterior de 64 bits.'
}

$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1
$hilos = [int]$cpu.NumberOfLogicalProcessors
if ($hilos -ge 20) { Write-Check ok 'Procesador' "$($cpu.Name.Trim()), $hilos hilos" }
else { Write-Check aviso 'Procesador' "$($cpu.Name.Trim()), $hilos hilos" 'Funciona, pero cada compilación completa tardará bastante más.' }

$ram = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB)
if ($ram -ge 64) { Write-Check ok 'Memoria' "$ram GB" }
elseif ($ram -ge 16) { Write-Check aviso 'Memoria' "$ram GB (la guía oficial considera razonables 64 GB)" 'Suficiente. Si una compilación falla por falta de memoria, usa: autoninja -j 16 -C out\Default chrome' }
else { Write-Check fallo 'Memoria' "$ram GB" 'Con menos de 16 GB la compilación será muy lenta o fallará.' }

$lp = (Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\FileSystem' -Name LongPathsEnabled -ErrorAction SilentlyContinue).LongPathsEnabled
if ($lp -eq 1) { Write-Check ok 'Rutas largas de Windows activadas' }
else { Write-Check aviso 'Rutas largas de Windows desactivadas' '' 'Recomendado: activa LongPathsEnabled (requiere administrador).' }

# --- Disco -------------------------------------------------------------------
Write-Host ''
Write-Host 'Disco' -ForegroundColor White
if ($Ruta -match '\s') { Write-Check fallo 'Ruta sin espacios' $Ruta 'La ruta completa del código no puede contener espacios.' }
else { Write-Check ok 'Ruta sin espacios' }

$letra = $Ruta.Substring(0, 1)
$vol = Get-Volume -DriveLetter $letra -ErrorAction SilentlyContinue
if (-not $vol) {
    Write-Check fallo "Unidad $($letra):" 'no existe' 'Elige otra unidad con el parámetro -Ruta.'
} else {
    if ($vol.FileSystemType -eq 'NTFS' -or $vol.FileSystemType -eq 'ReFS') { Write-Check ok 'Sistema de archivos' $vol.FileSystemType }
    else { Write-Check fallo 'Sistema de archivos' $vol.FileSystemType 'Usa una unidad NTFS. FAT32 no sirve (hay archivos de más de 4 GB).' }

    $libre = [math]::Round($vol.SizeRemaining / 1GB)
    if ($libre -ge 200) { Write-Check ok 'Espacio libre' "$libre GB" }
    elseif ($libre -ge 100) { Write-Check aviso 'Espacio libre' "$libre GB" 'Es el mínimo oficial; con varias carpetas de compilación se queda corto. Mejor 200 GB o más.' }
    else { Write-Check fallo 'Espacio libre' "$libre GB" 'Se necesitan al menos 100 GB libres.' }

    $tipo = $null
    try {
        $part = Get-Partition -DriveLetter $letra -ErrorAction Stop
        $tipo = (Get-PhysicalDisk | Where-Object { $_.DeviceId -eq [string]$part.DiskNumber }).MediaType
    } catch { }
    if ($tipo -eq 'SSD') { Write-Check ok 'Tipo de disco' 'SSD' }
    elseif ($tipo -eq 'HDD') { Write-Check fallo 'Tipo de disco' 'disco duro mecánico' 'Usa un SSD: en un disco mecánico la compilación es muchísimo más lenta.' }
    else { Write-Check info 'Tipo de disco' 'no se pudo determinar' }
}

# --- Visual Studio y SDK -------------------------------------------------------
Write-Host ''
Write-Host 'Visual Studio y SDK de Windows' -ForegroundColor White
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = $null
if (Test-Path $vswhere) {
    $vs = (& $vswhere -products * -version '[18.0,19.0)' -requires Microsoft.VisualStudio.Workload.NativeDesktop Microsoft.VisualStudio.Component.VC.ATLMFC -latest -format json -utf8) -join "`n" | ConvertFrom-Json | Select-Object -First 1
}
if ($vs) {
    Write-Check ok 'Visual Studio 2026 con C++ y MFC/ATL' "$($vs.displayName) $($vs.installationVersion)"
} else {
    $cualquiera = $null
    if (Test-Path $vswhere) { $cualquiera = (& $vswhere -products * -version '[18.0,19.0)' -latest -format json -utf8) -join "`n" | ConvertFrom-Json | Select-Object -First 1 }
    if ($cualquiera -and $cualquiera.productId -eq 'Microsoft.VisualStudio.Product.BuildTools') {
        Write-Check fallo 'Visual Studio 2026 con C++ y MFC/ATL' "solo está $($cualquiera.displayName) $($cualquiera.installationVersion)" 'La guía oficial de Chromium pide Visual Studio (Community sirve). Instálalo: puede convivir con Build Tools (guía, sección 3).'
    } elseif ($cualquiera) {
        Write-Check fallo 'Visual Studio 2026 con C++ y MFC/ATL' "$($cualquiera.displayName) instalado, pero le faltan componentes" 'Añade la carga "Desarrollo para el escritorio con C++" y "Compatibilidad con MFC/ATL" desde el Visual Studio Installer.'
    } else {
        Write-Check fallo 'Visual Studio 2026 (versión 18 o posterior)' 'no encontrado' 'Instálalo como se explica en la guía, sección 3.'
    }
}

$sdks = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\Include" -Directory -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Name
$sdkOk = $sdks | Where-Object { $_ -like '10.0.28000.*' }
if ($sdkOk) { Write-Check ok 'SDK de Windows 10.0.28000' ($sdkOk -join ', ') }
else {
    $lista = if ($sdks) { $sdks -join ', ' } else { 'ninguno' }
    Write-Check fallo 'SDK de Windows 10.0.28000' "instalados: $lista" 'Instala el SDK 10.0.28000.2270 (guía, sección 3).'
}

$cdb = "${env:ProgramFiles(x86)}\Windows Kits\10\Debuggers\x64\cdb.exe"
if (Test-Path $cdb) {
    $ver = [version]((Get-Item $cdb).VersionInfo.ProductVersion -replace '[^\d\.].*$', '')
    if ($ver -ge [version]'10.0.26100.3323') { Write-Check ok 'Debugging Tools for Windows' $ver }
    else { Write-Check fallo 'Debugging Tools for Windows' "versión $ver" 'Se necesita 10.0.26100.3323 o posterior.' }
} else {
    Write-Check fallo 'Debugging Tools for Windows' 'no encontradas' 'Panel de control > Programas > Windows Software Development Kit > Cambiar > marca "Debugging Tools for Windows".'
}

# --- Git, Python y depot_tools --------------------------------------------------
Write-Host ''
Write-Host 'Git, Python y depot_tools' -ForegroundColor White
$gitVer = $null
try { $gitVer = (& git --version) 2>$null } catch { }
if ($gitVer) { Write-Check ok 'Git' $gitVer } else { Write-Check fallo 'Git' 'no encontrado' 'Instala Git para Windows: https://git-scm.com/download/win' }

$dt = Join-Path $Ruta 'depot_tools'
$entradas = @(Get-RegistryPathEntries)
$idxDt = -1
for ($i = 0; $i -lt $entradas.Count; $i++) { if ($entradas[$i] -ieq $dt) { $idxDt = $i; break } }
if (-not (Test-Path $dt)) {
    Write-Check fallo 'depot_tools descargado' "no existe $dt" 'Guía, sección 5.'
} else {
    Write-Check ok 'depot_tools descargado' $dt
}
if ($idxDt -lt 0) {
    Write-Check fallo 'depot_tools en el PATH' 'no está' "Añade $dt al PRINCIPIO del PATH del sistema (guía, sección 5)."
} else {
    $antes = @()
    for ($i = 0; $i -lt $idxDt; $i++) {
        $d = $entradas[$i]
        foreach ($exe in 'python.exe', 'python3.exe', 'git.exe', 'git.cmd') {
            if (Test-Path (Join-Path $d $exe)) { $antes += "$d\$exe" }
        }
    }
    if ($antes.Count -eq 0) { Write-Check ok 'depot_tools va antes que cualquier git o Python en el PATH' }
    else { Write-Check fallo 'depot_tools va antes que git y Python en el PATH' ("por delante: " + (($antes | Select-Object -Unique) -join '; ')) "Mueve $dt a la primera posición del PATH del sistema." }
}

if (Test-Path "$env:LOCALAPPDATA\Microsoft\WindowsApps\python.exe") {
    Write-Check aviso 'Alias de ejecución de python.exe de la Microsoft Store activos' '' 'Configuración > Aplicaciones > Configuración avanzada de aplicaciones > Alias de ejecución: desactiva python.exe y python3.exe.'
} else {
    Write-Check ok 'Sin alias de python de la Microsoft Store'
}

$tc = [Environment]::GetEnvironmentVariable('DEPOT_TOOLS_WIN_TOOLCHAIN', 'User')
if ($null -eq $tc) { $tc = [Environment]::GetEnvironmentVariable('DEPOT_TOOLS_WIN_TOOLCHAIN', 'Machine') }
if ($tc -eq '0') { Write-Check ok 'DEPOT_TOOLS_WIN_TOOLCHAIN=0' }
else { Write-Check fallo 'DEPOT_TOOLS_WIN_TOOLCHAIN=0' "valor actual: '$tc'" 'Sin esto, depot_tools intenta usar el compilador interno de Google (guía, sección 5).' }

$vsi = [Environment]::GetEnvironmentVariable('vs2026_install', 'User')
if ($null -eq $vsi) { $vsi = [Environment]::GetEnvironmentVariable('vs2026_install', 'Machine') }
if ($vsi) { Write-Check info 'vs2026_install' $vsi } else { Write-Check info 'vs2026_install sin definir' 'Solo hace falta si GN no encuentra Visual Studio.' }

# --- Configuración de git ---------------------------------------------------------
Write-Host ''
Write-Host 'Configuración global de git' -ForegroundColor White
$esperado = [ordered]@{
    'core.autocrlf' = 'false'; 'core.filemode' = 'false'; 'core.preloadindex' = 'true'
    'core.fscache' = 'true'; 'branch.autosetuprebase' = 'always'; 'core.longpaths' = 'true'
}
if ($gitVer) {
    foreach ($k in $esperado.Keys) {
        $v = (& git config --global --get $k) 2>$null
        if ($v -eq $esperado[$k]) { Write-Check ok "$k = $v" }
        else { Write-Check aviso "$k" "actual: '$v', recomendado: '$($esperado[$k])'" "git config --global $k $($esperado[$k])" }
    }
}

# --- Antivirus --------------------------------------------------------------------
Write-Host ''
Write-Host 'Antivirus' -ForegroundColor White
$defenderActivo = $false
try { $defenderActivo = (Get-MpComputerStatus -ErrorAction Stop).AMRunningMode -eq 'Normal' } catch { }
$otrosAv = @(Get-CimInstance -Namespace root/SecurityCenter2 -ClassName AntiVirusProduct -ErrorAction SilentlyContinue |
    Where-Object { (($_.productState -shr 8) -band 0x10) -and $_.displayName -notmatch '^(Windows|Microsoft) Defender' } | ForEach-Object { $_.displayName })
if (-not $defenderActivo) {
    $nombre = if ($otrosAv.Count) { $otrosAv -join ', ' } else { 'otro antivirus' }
    Write-Check aviso "Antivirus activo: $nombre" 'este script no puede ver sus exclusiones' "Asegúrate de que $Ruta\chromium y $Ruta\depot_tools están en las excepciones de $nombre (guía, sección 2.1)."
} else { try {
    $excl = (Get-MpPreference -ErrorAction Stop).ExclusionPath
    if ($excl -and ($excl -join ' ') -match '^N/A') {
        Write-Check info 'Exclusiones de Microsoft Defender' 'ejecuta este script como administrador para comprobarlas'
    } elseif ($excl | Where-Object { $Ruta.TrimEnd('\') -like ($_.TrimEnd('\') + '*') }) {
        Write-Check ok 'Microsoft Defender excluye la carpeta de trabajo'
    } else {
        Write-Check aviso 'Microsoft Defender analiza la carpeta de trabajo' '' "Añade $Ruta a las exclusiones (guía, sección 2). Acelera mucho la compilación."
    }
} catch {
    Write-Check info 'Microsoft Defender' 'no se pudo consultar'
} }

# --- Resumen ------------------------------------------------------------------------
Write-Host ''
if ($script:fallos -eq 0 -and $script:avisos -eq 0) {
    Write-Host 'Todo listo para compilar.' -ForegroundColor Green
} elseif ($script:fallos -eq 0) {
    Write-Host "Se puede compilar. Hay $($script:avisos) aviso(s) que conviene revisar." -ForegroundColor Yellow
} else {
    Write-Host "Faltan $($script:fallos) requisito(s) y hay $($script:avisos) aviso(s). Sigue la guía: docs\compilar-chromium-windows.md" -ForegroundColor Red
}
Write-Host ''
