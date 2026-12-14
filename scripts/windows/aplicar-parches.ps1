<#
.SYNOPSIS
  Convierte el Chromium descargado en Rumba: copia core\ y aplica parches\.

.DESCRIPTION
  1. Copia core\ en chromium\src\rumba (sincronizar-core.ps1).
  2. Aplica en orden los parches\*.patch con git apply. Si un parche ya está aplicado, lo salta.
  3. Copia encima los archivos de parches\archivos\ (iconos y otros binarios), con la misma ruta que en src\.
  4. Cambia Chromium por Rumba en los textos de la interfaz y sus traducciones (core\herramientas\marca.py).
  Se puede ejecutar todas las veces que haga falta.

.PARAMETER Revertir
  Deja src\ como lo publicó Google: deshace los parches y restaura los archivos sustituidos.

.PARAMETER Comprobar
  No cambia nada. Sale con código 0 si hay algún parche aplicado y 1 si no.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\windows\aplicar-parches.ps1
#>
param(
    [string]$Ruta = (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent),
    [switch]$Revertir,
    [switch]$Comprobar
)

$ErrorActionPreference = 'Stop'
$Ruta = $Ruta.TrimEnd('\')
$src = Join-Path $Ruta 'chromium\src'
$core = Join-Path $Ruta 'core'
$dirParches = Join-Path $Ruta 'parches'
$dirArchivos = Join-Path $dirParches 'archivos'
$python = Join-Path $Ruta 'depot_tools\python3.bat'
# Archivos de textos que reescribe marca.py (patrones de git: * también cruza carpetas).
# Archivos que cambia core/herramientas/marca.py: los textos, sus partes (.grdp) y sus traducciones (.xtb).
$textosMarca = @('chrome/app/*chromium_strings*', 'components/*chromium_strings*',
    'chrome/app/generated_resources.grd', 'chrome/app/*.grdp', 'chrome/app/resources/generated_resources_*.xtb',
    'components/components_strings.grd', 'components/*.grdp', 'components/strings/components_strings_*.xtb',
    'components/privacy_sandbox_strings.grd', 'components/strings/privacy_sandbox_strings_*.xtb',
    'extensions/strings/extensions_strings.grd', 'extensions/strings/*.grdp', 'extensions/strings/extensions_strings_*.xtb')

if (-not (Test-Path (Join-Path $src '.git'))) { Write-Host "No está el código de Chromium en $src." -ForegroundColor Red; exit 1 }

$parches = @(Get-ChildItem $dirParches -Filter *.patch -File -ErrorAction SilentlyContinue | Sort-Object Name)
$archivos = @()
if (Test-Path $dirArchivos) {
    $archivos = @(Get-ChildItem $dirArchivos -Recurse -File | ForEach-Object { $_.FullName.Substring($dirArchivos.Length + 1) })
}

function Get-Estado([string]$parche) {
    # En PowerShell 5.1, con 'Stop', una línea de error de un programa externo detiene el script
    # aunque esté redirigida; aquí esos errores son la respuesta esperada.
    $ErrorActionPreference = 'Continue'
    & git -C $src apply --check $parche 2>&1 | Out-Null
    if ($LASTEXITCODE -eq 0) { return 'pendiente' }
    & git -C $src apply --reverse --check $parche 2>&1 | Out-Null
    if ($LASTEXITCODE -eq 0) { return 'aplicado' }
    return 'conflicto'
}

if ($Comprobar) {
    foreach ($p in $parches) { if ((Get-Estado $p.FullName) -eq 'aplicado') { exit 0 } }
    exit 1
}

Write-Host ''
Write-Host ('Rumba · ' + $(if ($Revertir) { 'retirar parches' } else { 'aplicar parches' })) -ForegroundColor White
$errores = 0

if ($Revertir) {
    [array]::Reverse($parches)
    foreach ($p in $parches) {
        $e = Get-Estado $p.FullName
        if ($e -eq 'aplicado') {
            & git -C $src apply --reverse $p.FullName
            if ($LASTEXITCODE -eq 0) { Write-Host "  <<  $($p.Name)" } else { Write-Host "  XX  $($p.Name): no se pudo deshacer" -ForegroundColor Red; $errores++ }
        } elseif ($e -eq 'pendiente') { Write-Host "  --  $($p.Name) (no estaba aplicado)" -ForegroundColor Gray }
        else { Write-Host "  XX  $($p.Name): el archivo se ha cambiado a mano; revísalo con git -C $src status" -ForegroundColor Red; $errores++ }
    }
    foreach ($a in $archivos) {
        $rel = $a -replace '\\', '/'
        & git -C $src ls-files --error-unmatch $rel *> $null
        if ($LASTEXITCODE -eq 0) { & git -C $src checkout -- $rel } else { Remove-Item -LiteralPath (Join-Path $src $a) -Force -ErrorAction SilentlyContinue }
        Write-Host "  <<  archivos\$a"
    }
    & git -C $src checkout -- @textosMarca
    Write-Host '  <<  textos con la marca'
    # src\rumba se deja: no es un archivo de Chromium (está excluida en .git\info\exclude).
} else {
    # 1. Copia core\ -> src\rumba
    & (Join-Path $PSScriptRoot 'sincronizar-core.ps1') -Ruta $Ruta

    # 2. Parches de texto
    foreach ($p in $parches) {
        $e = Get-Estado $p.FullName
        if ($e -eq 'pendiente') {
            & git -C $src apply --whitespace=nowarn $p.FullName
            if ($LASTEXITCODE -eq 0) { Write-Host "  >>  $($p.Name)" } else { Write-Host "  XX  $($p.Name): no se pudo aplicar" -ForegroundColor Red; $errores++ }
        } elseif ($e -eq 'aplicado') { Write-Host "  --  $($p.Name) (ya aplicado)" -ForegroundColor Gray }
        else {
            Write-Host "  XX  $($p.Name): no encaja con esta versión de Chromium. Hay que rehacerlo." -ForegroundColor Red
            & git -C $src apply --check $p.FullName
            $errores++
        }
    }

    # 3. Archivos sustituidos (iconos…)
    # Solo se copian los que han cambiado, con la fecha de ahora: Copy-Item conserva la fecha
    # del original y la compilación no vería el archivo nuevo si es más antiguo que lo ya compilado.
    $copiados = 0
    foreach ($a in $archivos) {
        $origen = Join-Path $dirArchivos $a
        $destino = Join-Path $src $a
        if ((Test-Path -LiteralPath $destino) -and
            (Get-FileHash -LiteralPath $origen).Hash -eq (Get-FileHash -LiteralPath $destino).Hash) { continue }
        New-Item -ItemType Directory -Force -Path (Split-Path $destino -Parent) | Out-Null
        Copy-Item -LiteralPath $origen -Destination $destino -Force
        (Get-Item -LiteralPath $destino).LastWriteTime = Get-Date
        $copiados++
    }
    if ($archivos.Count) { Write-Host "  >>  parches\archivos: $copiados de $($archivos.Count) archivo(s) actualizados" }

    # 4. Textos: siempre desde los originales, para que se pueda repetir sin acumular cambios
    & git -C $src checkout -- @textosMarca
    & $python (Join-Path $core 'herramientas\marca.py') $src
    if ($LASTEXITCODE -ne 0) { Write-Host '  XX  marca.py ha fallado' -ForegroundColor Red; $errores++ }
}

Write-Host ''
if ($errores) { Write-Host "Terminado con $errores error(es)." -ForegroundColor Red; exit 1 }
Write-Host 'Terminado.' -ForegroundColor Green
exit 0
