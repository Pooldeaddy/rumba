<#
.SYNOPSIS
  Descarga el código de Chromium en chromium\ dentro del proyecto (guía, sección 6). Si ya existe, lo actualiza.

.DESCRIPTION
  - Usa el depot_tools del proyecto aunque esta terminal se abriera antes de cambiar el PATH.
  - Impide que el equipo se suspenda mientras dura la descarga.
  - Primera vez: fetch --no-history chromium. Si ya hay una copia: gclient sync -D.

.PARAMETER Ruta
  Raíz del proyecto (donde están depot_tools\ y chromium\). Por defecto, dos niveles por encima de este script.

.PARAMETER ConHistorial
  Descarga también el historial de git (mucho más lento y pesado).

.PARAMETER Si
  No pide confirmación.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\windows\descargar-chromium.ps1
#>
param(
    [string]$Ruta = (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent),
    [switch]$ConHistorial,
    [switch]$Si
)

$ErrorActionPreference = 'Stop'
$Ruta = $Ruta.TrimEnd('\')
$dt = Join-Path $Ruta 'depot_tools'
$cr = Join-Path $Ruta 'chromium'
$existe = Test-Path (Join-Path $cr '.gclient')

Write-Host ''
Write-Host 'Rumba · descarga del código de Chromium' -ForegroundColor White
Write-Host "Destino: $cr" -ForegroundColor Gray

if (-not (Test-Path (Join-Path $dt 'gclient.bat'))) {
    Write-Host "No está depot_tools en $dt. Ejecuta antes configurar-entorno.ps1." -ForegroundColor Red; exit 1
}

Write-Host ''
if ($existe) { Write-Host 'Ya hay una copia de Chromium: se actualizará con gclient sync -D.' }
else {
    $modo = if ($ConHistorial) { 'con historial completo' } else { 'sin historial (--no-history)' }
    Write-Host "Se descargará Chromium $modo. Tarda más de una hora y ocupa decenas de GB."
}
Write-Host 'Mientras dure, el equipo no se suspenderá.'
Write-Host "Recuerda: añade $cr y $dt a las excepciones de tu antivirus (Bitdefender) o irá mucho más lento." -ForegroundColor Yellow
if (-not $Si) {
    $r = Read-Host '¿Empezar? (S/N)'
    if ($r -notmatch '^[sSyY]') { Write-Host 'Cancelado.'; exit 0 }
}

# Mantener el equipo despierto (ES_CONTINUOUS | ES_SYSTEM_REQUIRED) hasta terminar.
Add-Type -Namespace Rumba -Name Energia -MemberDefinition '[DllImport("kernel32.dll")] public static extern uint SetThreadExecutionState(uint esFlags);'
[void][Rumba.Energia]::SetThreadExecutionState([uint32]'0x80000001')

$env:Path = "$dt;" + $env:Path
$env:DEPOT_TOOLS_WIN_TOOLCHAIN = '0'
$inicio = Get-Date
$codigo = 1
try {
    if ($existe) {
        Push-Location $cr   # gclient sync funciona desde la carpeta del .gclient, aunque src\ esté a medias
        & cmd.exe /c gclient sync -D
        $codigo = $LASTEXITCODE
    } else {
        New-Item -ItemType Directory -Force -Path $cr | Out-Null
        Push-Location $cr
        if ($ConHistorial) { & cmd.exe /c fetch chromium } else { & cmd.exe /c fetch --no-history chromium }
        $codigo = $LASTEXITCODE
    }
} finally {
    Pop-Location
    [void][Rumba.Energia]::SetThreadExecutionState([uint32]'0x80000000')
}

$dur = (Get-Date) - $inicio
Write-Host ''
if ($codigo -eq 0 -and (Test-Path (Join-Path $cr 'src\chrome'))) {
    $v = (Get-Content (Join-Path $cr 'src\chrome\VERSION')) -replace '^[A-Z]+=', '' -join '.'
    Write-Host ("Descarga terminada en {0:hh\:mm\:ss}. Chromium {1}." -f $dur, $v) -ForegroundColor Green
    Write-Host 'Siguiente paso: scripts\windows\compilar-chromium.ps1' -ForegroundColor Green
} else {
    Write-Host ("La descarga no terminó bien (código {0}, {1:hh\:mm\:ss})." -f $codigo, $dur) -ForegroundColor Red
    Write-Host 'Vuelve a ejecutar este script: retoma desde donde se quedó con gclient sync.' -ForegroundColor Red
    exit 1
}
