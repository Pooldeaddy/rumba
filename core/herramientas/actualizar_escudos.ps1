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
  5. Descarga las listas públicas de webs peligrosas (CERT Polska y
     Phishing.Database, unos 14 MB) y las une en
     core\escudos\listas\peligrosas.txt con core\herramientas\peligrosas.py.
     Con -SinDescargar no se toca; con -SoloPeligrosas solo se hace este paso.
     Si Phishing.Database falla, se usa su última copia (carpeta
     fuentes-listas, hasta 7 días) y, si no la hay, se sigue sin ella.

  Necesita ruleset_converter compilado:
    compilar-chromium.ps1 -Objetivo components/subresource_filter/tools:ruleset_converter
#>
param([switch]$SinDescargar, [switch]$SoloPeligrosas)
$ErrorActionPreference = 'Stop'
$raiz = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$listas = Join-Path $raiz 'core\escudos\listas'
$conversor = Join-Path $raiz 'chromium\src\out\Default\ruleset_converter.exe'
if (-not $SoloPeligrosas -and -not (Test-Path $conversor)) { throw "Falta $conversor. Compílalo primero (ver la ayuda)." }

if (-not $SinDescargar -and -not $SoloPeligrosas) {
  $tmp = Join-Path ([IO.Path]::GetTempPath()) ("rumba-listas-" + [guid]::NewGuid())
  New-Item -ItemType Directory $tmp | Out-Null
  foreach ($n in 'easylist', 'easyprivacy') {
    Invoke-WebRequest "https://easylist.to/easylist/$n.txt" -OutFile "$tmp\$n.txt" -UseBasicParsing
    if (-not ([string](Get-Content "$tmp\$n.txt" -TotalCount 1)).StartsWith('[Adblock')) { throw "$n.txt no parece una lista" }
    Copy-Item "$tmp\$n.txt" "$listas\$n.txt" -Force
  }
  Remove-Item $tmp -Recurse -Force
}

if (-not $SinDescargar) {
  # Webs peligrosas: un dominio por línea.
  $fuentes = Join-Path $raiz 'fuentes-listas'
  New-Item -ItemType Directory -Force $fuentes | Out-Null
  $peligrosas = @(
    @{ Nombre = 'CERT Polska'; Archivo = 'cert-polska.txt'; Url = 'https://hole.cert.pl/domains/v2/domains.txt'; Obligatoria = $true }
    @{ Nombre = 'Phishing.Database'; Archivo = 'phishing-database.txt'; Obligatoria = $false
       Url = 'https://raw.githubusercontent.com/Phishing-Database/Phishing.Database/master/phishing-domains-ACTIVE.txt'
       Huella = 'https://raw.githubusercontent.com/Phishing-Database/checksums/refs/heads/master/phishing-domains-ACTIVE.txt.sha256' }
  )
  $usar = @()
  foreach ($l in $peligrosas) {
    $copia = Join-Path $fuentes $l.Archivo
    try {
      Invoke-WebRequest $l.Url -OutFile "$copia.nuevo" -UseBasicParsing
      if ($l.Huella) {
        $huella = ([string](Invoke-WebRequest $l.Huella -UseBasicParsing).Content).Trim().Split(' ')[0]
        if ((Get-FileHash -Algorithm SHA256 "$copia.nuevo").Hash -ne $huella) { throw 'la huella SHA-256 no coincide' }
      }
      Move-Item "$copia.nuevo" $copia -Force
    } catch {
      if ($l.Obligatoria) { throw "No se ha podido descargar la lista de $($l.Nombre): $_" }
      Write-Warning "No se ha podido descargar la lista de $($l.Nombre): $($_.Exception.Message)"
      if (-not (Test-Path $copia) -or (Get-Item $copia).LastWriteTime -lt (Get-Date).AddDays(-7)) {
        Write-Warning "Sin copia reciente de $($l.Nombre): se sigue sin ella."
        continue
      }
      Write-Warning "Se usa la copia del $((Get-Item $copia).LastWriteTime.ToString('yyyy-MM-dd'))."
    }
    $usar += "$($l.Nombre)=$copia"
  }
  & python (Join-Path $PSScriptRoot 'peligrosas.py') "$listas\peligrosas.txt" (Join-Path $raiz 'chromium\src') @usar
  if ($LASTEXITCODE -ne 0) { throw "peligrosas.py falló ($LASTEXITCODE)" }
}
if ($SoloPeligrosas) { return }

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
