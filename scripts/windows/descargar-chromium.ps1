<#
.SYNOPSIS
  Descarga el código de Chromium en chromium\ dentro del proyecto (guía, sección 6). Si ya existe, lo actualiza.

.DESCRIPTION
  - Usa el depot_tools del proyecto aunque esta terminal se abriera antes de cambiar el PATH.
  - Impide que el equipo se suspenda mientras dura la descarga.
  - Primera vez: fetch --nohooks --no-history chromium.
  - Después fija src\ en la versión de CHROMIUM_VERSION (etiqueta estable) y sincroniza sus
    dependencias con gclient sync -D. Si hay parches aplicados, los retira antes y los vuelve a aplicar después.

.PARAMETER Ruta
  Raíz del proyecto (donde están depot_tools\ y chromium\). Por defecto, dos niveles por encima de este script.

.PARAMETER ConHistorial
  Descarga también el historial de git (mucho más lento y pesado).

.PARAMETER Trabajos
  Descargas en paralelo de gclient. Si los servidores de Google responden 429 (límite de peticiones), usa 4.

.PARAMETER Si
  No pide confirmación.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\windows\descargar-chromium.ps1
#>
param(
    [string]$Ruta = (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent),
    [switch]$ConHistorial,
    [int]$Trabajos = 0,
    [switch]$Si
)

$ErrorActionPreference = 'Stop'
$Ruta = $Ruta.TrimEnd('\')
$dt = Join-Path $Ruta 'depot_tools'
$cr = Join-Path $Ruta 'chromium'
$existe = Test-Path (Join-Path $cr '.gclient')
$version = (Get-Content (Join-Path $Ruta 'CHROMIUM_VERSION') -ErrorAction Stop | Where-Object { $_ -match '^\d' } | Select-Object -First 1).Trim()
$parches = Join-Path $PSScriptRoot 'aplicar-parches.ps1'

Write-Host ''
Write-Host 'Rumba · descarga del código de Chromium' -ForegroundColor White
Write-Host "Destino: $cr" -ForegroundColor Gray
Write-Host "Versión de Chromium: $version (archivo CHROMIUM_VERSION)" -ForegroundColor Gray

if (-not (Test-Path (Join-Path $dt 'gclient.bat'))) {
    Write-Host "No está depot_tools en $dt. Ejecuta antes configurar-entorno.ps1." -ForegroundColor Red; exit 1
}

Write-Host ''
if ($existe) { Write-Host "Ya hay una copia de Chromium: se pondrá en la versión $version y se sincronizarán sus dependencias." }
else {
    $modo = if ($ConHistorial) { 'con historial completo' } else { 'sin historial (--no-history)' }
    Write-Host "Se descargará Chromium $version $modo. Tarda más de una hora y ocupa decenas de GB."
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
$sinHist = if ($ConHistorial) { '' } else { '--no-history' }
New-Item -ItemType Directory -Force -Path $cr | Out-Null
Push-Location $cr
try {
    if (-not $existe) {
        Write-Host ''; Write-Host '[1/3] Descarga inicial' -ForegroundColor White
        & cmd.exe /c "fetch --nohooks $sinHist chromium"
        if ($LASTEXITCODE -ne 0) { throw "fetch ha fallado (código $LASTEXITCODE)." }
    }

    $src = Join-Path $cr 'src'
    $habiaParches = $false
    if (Test-Path $parches) {
        & $parches -Ruta $Ruta -Comprobar *> $null
        if ($LASTEXITCODE -eq 0) { $habiaParches = $true; Write-Host ''; Write-Host 'Retirando los parches de Rumba antes de cambiar de versión' -ForegroundColor White; & $parches -Ruta $Ruta -Revertir }
    }

    # publicar.ps1 cambia el cuarto número de la versión: se deshace antes de cambiar de versión.
    & git -C $src checkout -- chrome/VERSION 2>$null
    Write-Host ''; Write-Host "[2/3] Fijando src\ en Chromium $version" -ForegroundColor White
    $prof = @(if (-not $ConHistorial) { '--depth=1' })
    & git -C $src fetch @prof origin "+refs/tags/${version}:refs/tags/${version}"
    if ($LASTEXITCODE -ne 0) { throw "No se pudo descargar la etiqueta $version." }
    $hash = (& git -C $src rev-parse "refs/tags/${version}~0").Trim()
    & git -C $src -c advice.detachedHead=false checkout $hash
    if ($LASTEXITCODE -ne 0) { throw "No se pudo cambiar src\ a $version (¿hay cambios a mano en src\? Revisa git -C $src status)." }

    Write-Host ''; Write-Host '[3/3] Sincronizando dependencias (gclient sync -D)' -ForegroundColor White
    $jobs = if ($Trabajos -gt 0) { "--jobs $Trabajos" } else { '' }
    & cmd.exe /c "gclient sync -D $sinHist $jobs --revision src@$hash"
    $codigo = $LASTEXITCODE

    if ($codigo -eq 0 -and $habiaParches) { Write-Host ''; Write-Host 'Volviendo a aplicar los parches de Rumba' -ForegroundColor White; & $parches -Ruta $Ruta }
} catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
} finally {
    Pop-Location
    [void][Rumba.Energia]::SetThreadExecutionState([uint32]'0x80000000')
}

$dur = (Get-Date) - $inicio
Write-Host ''
if ($codigo -eq 0 -and (Test-Path (Join-Path $cr 'src\chrome'))) {
    $v = (Get-Content (Join-Path $cr 'src\chrome\VERSION')) -replace '^[A-Z]+=', '' -join '.'
    Write-Host ("Descarga terminada en {0:hh\:mm\:ss}. Chromium {1}." -f $dur, $v) -ForegroundColor Green
    if ($v -ne $version) { Write-Host "Atención: se esperaba $version." -ForegroundColor Yellow }
    Write-Host 'Siguiente paso: scripts\windows\aplicar-parches.ps1 y después compilar-chromium.ps1' -ForegroundColor Green
} else {
    Write-Host ("La descarga no terminó bien (código {0}, {1:hh\:mm\:ss})." -f $codigo, $dur) -ForegroundColor Red
    Write-Host 'Vuelve a ejecutar este script: retoma desde donde se quedó.' -ForegroundColor Red
    Write-Host 'Si ves errores 429 (límite de peticiones de Google), espera unos minutos y usa -Trabajos 4.' -ForegroundColor Red
    exit 1
}
