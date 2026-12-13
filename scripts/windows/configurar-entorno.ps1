<#
.SYNOPSIS
  Configura este equipo para compilar Chromium (base de Rumba). Sigue docs/compilar-chromium-windows.md, secciones 2, 4 y 5.

.DESCRIPTION
  Pasos con tu usuario (sin administrador):
    1. Crea la carpeta de trabajo y desactiva su indexación de búsqueda.
    2. Aplica la configuración global de git que recomienda Chromium.
    3. Descarga depot_tools (o lo deja como está si ya existe).
    4. Define DEPOT_TOOLS_WIN_TOOLCHAIN=0 en tus variables de usuario.
    5. Desactiva los alias python.exe y python3.exe de la Microsoft Store.
  Pasos de administrador (una sola confirmación de Windows):
    6. Excluye la carpeta de trabajo de Microsoft Defender.
    7. Pone depot_tools al principio del PATH del sistema.
  Y al final:
    8. Primera ejecución de gclient (descarga el Python y las utilidades de depot_tools).
    9. Ejecuta comprobar-entorno.ps1.

  Se puede repetir sin problema: lo que ya está hecho se deja como está.
  Visual Studio y el SDK de Windows no se instalan aquí (guía, sección 3).

.PARAMETER Ruta
  Carpeta de trabajo, sin espacios. Por defecto, la raíz del proyecto (dos niveles por encima de este script):
  ahí van depot_tools\ y chromium\.

.PARAMETER Si
  No pide confirmación antes de empezar.

.PARAMETER Simular
  Muestra lo que haría sin cambiar nada.

.PARAMETER SinGclient
  Omite la primera ejecución de gclient.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\windows\configurar-entorno.ps1
#>
param(
    [string]$Ruta = (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent),
    [switch]$Si,
    [switch]$Simular,
    [switch]$SinGclient
)

$ErrorActionPreference = 'Stop'
$Ruta = $Ruta.TrimEnd('\')
$dt = Join-Path $Ruta 'depot_tools'
$script:errores = 0

function Write-Paso([string]$n, [string]$texto) { Write-Host ''; Write-Host "[$n] $texto" -ForegroundColor White }
function Write-Hecho([string]$texto) { Write-Host "    OK  $texto" -ForegroundColor Green }
function Write-Ya([string]$texto) { Write-Host "    --  $texto" -ForegroundColor Gray }
function Write-Sim([string]$texto) { Write-Host "    >>  (simulación) $texto" -ForegroundColor Cyan }
function Write-Fallo([string]$texto) { Write-Host "    XX  $texto" -ForegroundColor Red; $script:errores++ }

Write-Host ''
Write-Host 'Rumba · configuración del entorno para compilar Chromium' -ForegroundColor White
Write-Host "Carpeta de trabajo: $Ruta" -ForegroundColor Gray
if ($Simular) { Write-Host 'Modo simulación: no se cambiará nada.' -ForegroundColor Cyan }

if ($Ruta -match '\s') { Write-Host 'La ruta no puede contener espacios.' -ForegroundColor Red; exit 1 }
if (-not (Get-Command git -ErrorAction SilentlyContinue)) { Write-Host 'No se encuentra git. Instala Git para Windows primero.' -ForegroundColor Red; exit 1 }

if (-not $Si -and -not $Simular) {
    Write-Host ''
    Write-Host 'Se va a hacer lo siguiente:' -ForegroundColor White
    Write-Host "  - Crear $Ruta y desactivar su indexación de búsqueda"
    Write-Host '  - Configuración global de git: core.autocrlf=false, core.filemode=false, core.preloadindex=true,'
    Write-Host '    core.fscache=true, branch.autosetuprebase=always, core.longpaths=true (afecta a todos tus repositorios)'
    Write-Host "  - Descargar depot_tools en $dt"
    Write-Host '  - Variable de usuario DEPOT_TOOLS_WIN_TOOLCHAIN=0'
    Write-Host '  - Desactivar los alias python.exe y python3.exe de la Microsoft Store'
    Write-Host "  - Como administrador (Windows pedirá confirmación): excluir $Ruta de Defender y poner depot_tools al principio del PATH del sistema"
    if (-not $SinGclient) { Write-Host '  - Primera ejecución de gclient (unos minutos)' }
    Write-Host ''
    $r = Read-Host '¿Continuar? (S/N)'
    if ($r -notmatch '^[sSyY]') { Write-Host 'Cancelado. No se ha cambiado nada.'; exit 0 }
}

# 1. Carpeta de trabajo ---------------------------------------------------------------
Write-Paso 1 "Carpeta de trabajo $Ruta"
if (Test-Path $Ruta) { Write-Ya 'ya existe' }
elseif ($Simular) { Write-Sim "crear $Ruta" }
else { New-Item -ItemType Directory -Path $Ruta | Out-Null; Write-Hecho 'creada' }

if (Test-Path $Ruta) {
    $item = Get-Item $Ruta
    if ($item.Attributes -band [IO.FileAttributes]::NotContentIndexed) { Write-Ya 'indexación ya desactivada' }
    elseif ($Simular) { Write-Sim 'desactivar indexación de búsqueda' }
    else { $item.Attributes = $item.Attributes -bor [IO.FileAttributes]::NotContentIndexed; Write-Hecho 'indexación de búsqueda desactivada (lo nuevo que se cree dentro la hereda)' }
} elseif ($Simular) { Write-Sim 'desactivar indexación de búsqueda' }

# 2. Configuración de git ---------------------------------------------------------------
Write-Paso 2 'Configuración global de git'
$gitCfg = [ordered]@{
    'core.autocrlf' = 'false'; 'core.filemode' = 'false'; 'core.preloadindex' = 'true'
    'core.fscache' = 'true'; 'branch.autosetuprebase' = 'always'; 'core.longpaths' = 'true'
}
foreach ($k in $gitCfg.Keys) {
    $actual = (& git config --global --get $k) 2>$null
    if ($actual -eq $gitCfg[$k]) { Write-Ya "$k = $actual" }
    elseif ($Simular) { Write-Sim "git config --global $k $($gitCfg[$k])  (ahora: '$actual')" }
    else { & git config --global $k $gitCfg[$k]; Write-Hecho "$k = $($gitCfg[$k])" }
}
foreach ($k in 'user.name', 'user.email') {
    $v = (& git config --global --get $k) 2>$null
    if (-not $v) { Write-Host "    !!  $k no está definido. Defínelo tú: git config --global $k ""...""" -ForegroundColor Yellow }
}

# 3. depot_tools -------------------------------------------------------------------------
Write-Paso 3 "depot_tools en $dt"
if (Test-Path (Join-Path $dt '.git')) { Write-Ya 'ya descargado' }
elseif (Test-Path $dt) { Write-Fallo "$dt existe pero no es una copia de git. Bórrala o renómbrala y repite." }
elseif ($Simular) { Write-Sim "git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git $dt" }
else {
    & git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git $dt
    if ($LASTEXITCODE -eq 0) { Write-Hecho 'descargado' } else { Write-Fallo 'git clone ha fallado' }
}

# 4. Variable DEPOT_TOOLS_WIN_TOOLCHAIN ------------------------------------------------------
Write-Paso 4 'Variable DEPOT_TOOLS_WIN_TOOLCHAIN=0'
if ([Environment]::GetEnvironmentVariable('DEPOT_TOOLS_WIN_TOOLCHAIN', 'User') -eq '0') { Write-Ya 'ya definida' }
elseif ($Simular) { Write-Sim 'definir en las variables de usuario' }
else { [Environment]::SetEnvironmentVariable('DEPOT_TOOLS_WIN_TOOLCHAIN', '0', 'User'); Write-Hecho 'definida en tus variables de usuario' }

# 5. Alias de Python de la Microsoft Store ----------------------------------------------------
Write-Paso 5 'Alias python.exe y python3.exe de la Microsoft Store'
# Desactivar un alias en Configuración borra exactamente este acceso directo; volver a activarlo lo recrea.
$wa = Join-Path $env:LOCALAPPDATA 'Microsoft\WindowsApps'
foreach ($exe in 'python.exe', 'python3.exe') {
    $f = Join-Path $wa $exe
    if (-not (Test-Path $f)) { Write-Ya "$exe ya desactivado" }
    elseif ($Simular) { Write-Sim "desactivar alias $exe" }
    else {
        try { Remove-Item $f -Force; Write-Hecho "alias $exe desactivado" }
        catch { Write-Fallo "no se pudo desactivar $exe. Hazlo en Configuración > Aplicaciones > Configuración avanzada de aplicaciones > Alias de ejecución." }
    }
}

# 6 y 7. Pasos de administrador ---------------------------------------------------------------
Write-Paso '6-7' 'Exclusión de Defender y PATH del sistema (administrador)'
$machinePath = [Environment]::GetEnvironmentVariable('Path', 'Machine')
$entradas = @($machinePath -split ';' | Where-Object { $_ })
$pathOk = $entradas.Count -gt 0 -and ($entradas[0].TrimEnd('\') -ieq $dt)

# ¿Está Defender en marcha? Si otro antivirus lo ha sustituido, la exclusión hay que ponerla en ese otro.
$defenderActivo = $false
try { $defenderActivo = (Get-MpComputerStatus -ErrorAction Stop).AMRunningMode -eq 'Normal' } catch { }
$otrosAv = @(Get-CimInstance -Namespace root/SecurityCenter2 -ClassName AntiVirusProduct -ErrorAction SilentlyContinue |
    Where-Object { (($_.productState -shr 8) -band 0x10) -and $_.displayName -notmatch '^(Windows|Microsoft) Defender' } | ForEach-Object { $_.displayName })
$sinDefender = if ($defenderActivo) { '' } else { ' -SinDefender' }

$elevado = @'
param([string]$Ruta, [string]$Dt, [string]$Salida, [switch]$SinDefender)
$r = @()
if (-not $SinDefender) {
    try { Add-MpPreference -ExclusionPath $Ruta -ErrorAction Stop; $r += "OK|Defender excluye $Ruta" }
    catch { $r += "XX|Defender: $($_.Exception.Message)" }
}
try {
    # Leemos y escribimos el registro tal cual para conservar las entradas %VARIABLE% y el tipo REG_EXPAND_SZ.
    $clave = 'HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager\Environment'
    $p = (Get-Item $clave).GetValue('Path', '', 'DoNotExpandEnvironmentNames')
    # Quitamos cualquier depot_tools anterior (por ejemplo, de otra carpeta) y ponemos el nuevo el primero.
    $resto = @($p -split ';' | Where-Object { $_ -and ($_.TrimEnd('\') -notlike '*\depot_tools') })
    New-ItemProperty -Path $clave -Name Path -Value ((@($Dt) + $resto) -join ';') -PropertyType ExpandString -Force | Out-Null
    # Avisa a Windows del cambio (crear y borrar una variable provoca el aviso a las aplicaciones abiertas).
    [Environment]::SetEnvironmentVariable('RUMBA_AVISO_PATH', '1', 'Machine')
    [Environment]::SetEnvironmentVariable('RUMBA_AVISO_PATH', $null, 'Machine')
    $r += "OK|depot_tools al principio del PATH del sistema"
} catch { $r += "XX|PATH: $($_.Exception.Message)" }
$r | Set-Content -Path $Salida -Encoding UTF8
'@

if (-not $defenderActivo) {
    $nombre = if ($otrosAv.Count) { $otrosAv -join ', ' } else { 'tu antivirus' }
    Write-Host "    !!  Microsoft Defender no está activo; el antivirus en uso es $nombre." -ForegroundColor Yellow
    Write-Host "        Añade $Ruta\chromium y $dt a sus excepciones desde su propia ventana (no se puede hacer por script)." -ForegroundColor Yellow
}
if ($Simular) {
    if ($defenderActivo) { Write-Sim "Add-MpPreference -ExclusionPath $Ruta" }
    if ($pathOk) { Write-Ya 'depot_tools ya es la primera entrada del PATH del sistema' } else { Write-Sim "poner $dt al principio del PATH del sistema" }
} else {
    $tmpScript = Join-Path $env:TEMP 'rumba-elevado.ps1'
    $tmpSalida = Join-Path $env:TEMP 'rumba-elevado.txt'
    Set-Content -Path $tmpScript -Value $elevado -Encoding UTF8
    Remove-Item $tmpSalida -ErrorAction SilentlyContinue
    Write-Host '    Windows va a pedir permiso de administrador...' -ForegroundColor Yellow
    try {
        $argsElev = "-NoProfile -ExecutionPolicy Bypass -File `"$tmpScript`" -Ruta `"$Ruta`" -Dt `"$dt`" -Salida `"$tmpSalida`"$sinDefender"
        Start-Process -FilePath 'powershell.exe' -ArgumentList $argsElev -Verb RunAs -Wait -WindowStyle Hidden
        if (Test-Path $tmpSalida) {
            foreach ($linea in Get-Content $tmpSalida) {
                $partes = $linea -split '\|', 2
                if ($partes[0] -eq 'OK') { Write-Hecho $partes[1] } else { Write-Fallo $partes[1] }
            }
        } else { Write-Fallo 'el proceso de administrador no devolvió resultado' }
    } catch {
        Write-Fallo 'Permiso de administrador cancelado. Repite el script cuando quieras: lo hecho se conserva.'
    }
    Remove-Item $tmpScript, $tmpSalida -ErrorAction SilentlyContinue
}

# 8. Primera ejecución de gclient -------------------------------------------------------------
if (-not $SinGclient) {
    Write-Paso 8 'Primera ejecución de gclient'
    if ($Simular) { Write-Sim 'cmd.exe /c gclient (con depot_tools al principio del PATH)' }
    elseif (-not (Test-Path (Join-Path $dt 'gclient.bat'))) { Write-Fallo 'depot_tools no está descargado; se omite' }
    else {
        # Esta sesión no ve todavía el PATH nuevo: se lo damos solo a este proceso.
        $env:Path = "$dt;" + $env:Path
        $env:DEPOT_TOOLS_WIN_TOOLCHAIN = '0'
        & cmd.exe /c gclient | Out-Null
        $py = (& cmd.exe /c 'where python3' 2>$null) | Select-Object -First 1
        if ($py -and $py -like "$dt*") { Write-Hecho "herramientas listas; python3 de depot_tools: $py" }
        else { Write-Fallo "python3 no apunta a depot_tools (primero: '$py'). Revisa el PATH." }
    }
}

# 9. Comprobación final ------------------------------------------------------------------------
Write-Paso 9 'Comprobación final'
if ($Simular) { Write-Sim 'ejecutar comprobar-entorno.ps1' }
else {
    $check = Join-Path $PSScriptRoot 'comprobar-entorno.ps1'
    if (Test-Path $check) { & powershell -NoProfile -ExecutionPolicy Bypass -File $check -Ruta $Ruta }
}

Write-Host ''
if ($script:errores -gt 0) { Write-Host "Terminado con $($script:errores) problema(s). Revisa los mensajes en rojo." -ForegroundColor Red }
elseif ($Simular) { Write-Host 'Simulación terminada.' -ForegroundColor Cyan }
else { Write-Host 'Configuración terminada. Cierra y vuelve a abrir las terminales para que vean el PATH nuevo.' -ForegroundColor Green }
Write-Host ''
