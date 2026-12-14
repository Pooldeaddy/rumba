<#
.SYNOPSIS
  Actualiza la lista de los escudos de Rumba.

.DESCRIPTION
  1. Descarga EasyList y EasyPrivacy de easylist.to (unos 4 MB) a una carpeta
     temporal, salvo con -SinDescargar (usa las de core\escudos\listas).
  2. Las une con la lista propia (core\escudos\listas\rumba.txt) y las
     convierte al formato del filtro de Chromium con ruleset_converter.
  3. Deja el resultado en core\escudos\listas\escudos.dat, que se copia junto
     a rumba.exe al compilar.
  4. Saca las reglas de ocultar elementos a core\escudos\listas\cosmetico.json
     (core\herramientas\cosmetico.py, necesita Python 3).

  Necesita ruleset_converter compilado:
    compilar-chromium.ps1 -Objetivo components/subresource_filter/tools:ruleset_converter
#>
param([switch]$SinDescargar)
$ErrorActionPreference = 'Stop'
$raiz = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$listas = Join-Path $raiz 'core\escudos\listas'
$conversor = Join-Path $raiz 'chromium\src\out\Default\ruleset_converter.exe'
if (-not (Test-Path $conversor)) { throw "Falta $conversor. Compílalo primero (ver la ayuda)." }

if (-not $SinDescargar) {
  $tmp = Join-Path ([IO.Path]::GetTempPath()) ("rumba-listas-" + [guid]::NewGuid())
  New-Item -ItemType Directory $tmp | Out-Null
  foreach ($n in 'easylist', 'easyprivacy') {
    Invoke-WebRequest "https://easylist.to/easylist/$n.txt" -OutFile "$tmp\$n.txt" -UseBasicParsing
    if ((Get-Content "$tmp\$n.txt" -TotalCount 1) -notlike '[Adblock*') { throw "$n.txt no parece una lista" }
    Copy-Item "$tmp\$n.txt" "$listas\$n.txt" -Force
  }
  Remove-Item $tmp -Recurse -Force
}

$entradas = @('easylist.txt', 'easyprivacy.txt', 'rumba.txt') | ForEach-Object { Join-Path $listas $_ }
# Solo las reglas de peticiones (--output_file_url). Las de estilo (ocultar
# huecos) hacen fallar el indexador de Chromium 160, que aún es experimental.
# Avisa de las reglas que el filtro no admite (sobre todo las que bloquean
# páginas enteras, `$document`); se saltan y no pasa nada.
# PowerShell 5.1 convierte cada línea de error del conversor en un error.
$ErrorActionPreference = 'Continue'
$avisos = & $conversor --input_format=filter-list --output_format=unindexed-ruleset `
  "--input_files=$($entradas -join ',')" "--output_file_url=$listas\escudos.dat" 2>&1 |
  Where-Object { "$_" -like '*ERROR:*' }
$ErrorActionPreference = 'Stop'
if ($LASTEXITCODE -ne 0) { throw "ruleset_converter falló ($LASTEXITCODE)" }
Write-Host "Reglas saltadas por no admitidas: $(@($avisos).Count)"
# Reglas de ocultar elementos (los huecos de los anuncios), para core\escudos\cosmetico.cc.
& python (Join-Path $PSScriptRoot 'cosmetico.py') "$listas\cosmetico.json" @entradas
if ($LASTEXITCODE -ne 0) { throw "cosmetico.py falló ($LASTEXITCODE)" }
$tam = [math]::Round((Get-Item "$listas\escudos.dat").Length / 1MB, 2)
Write-Host "Lista lista: core\escudos\listas\escudos.dat ($tam MB). Recompila Rumba." -ForegroundColor Green
