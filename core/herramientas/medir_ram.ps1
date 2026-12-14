<#
.SYNOPSIS
  Mide la memoria de Rumba con una prueba fija, para comparar cambios.

.DESCRIPTION
  Arranca chrome.exe de out\Default con un perfil nuevo (chromium\perfil-ram),
  abre siempre las mismas webs, espera y suma la memoria privada (la que no
  comparte con otros procesos) de todos sus procesos, por tipo. Al terminar
  cierra esa instancia y borra el perfil.

  Repite la medida -Veces veces y da la mediana, porque varía de una a otra.

.EXAMPLE
  .\core\herramientas\medir_ram.ps1 -Etiqueta antes
#>
param(
  [string]$Etiqueta = 'medida',
  [int]$Espera = 60,
  [int]$Veces = 3,
  [string[]]$Extra = @()
)
$ErrorActionPreference = 'Stop'
$raiz = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$exe = Join-Path $raiz 'chromium\src\out\Default\chrome.exe'
$perfil = Join-Path $raiz 'chromium\perfil-ram'
$webs = @(
  'https://es.wikipedia.org/wiki/M%C3%A1laga',
  'https://elpais.com/',
  'https://github.com/',
  'https://developer.mozilla.org/es/',
  'https://www.openstreetmap.org/',
  'https://duckduckgo.com/?q=feria+de+malaga'
)

$abiertos = Get-CimInstance Win32_Process -Filter "Name='chrome.exe'" | Where-Object { $_.CommandLine -like "*$perfil*" }
if ($abiertos) { throw "Hay un Rumba abierto con $perfil. Ciérralo antes de medir." }

function Medir-Una {
  if (Test-Path $perfil) { Remove-Item $perfil -Recurse -Force }
  $argumentos = @("--user-data-dir=$perfil", '--no-first-run', '--no-default-browser-check') + $Extra + $webs
  $p = Start-Process -FilePath $exe -ArgumentList $argumentos -PassThru
  Start-Sleep $Espera
  $procs = Get-CimInstance Win32_Process -Filter "Name='chrome.exe'" |
    Where-Object { $_.CommandLine -like "*$perfil*" }
  $porTipo = @{}
  foreach ($c in $procs) {
    $tipo = 'navegador'
    if ($c.CommandLine -match '--type=([a-z-]+)') { $tipo = $Matches[1] }
    if ($tipo -eq 'renderer' -and $c.CommandLine -match '--extension-process') { $tipo = 'extension' }
    if ($tipo -eq 'utility' -and $c.CommandLine -match '--utility-sub-type=([\w.]+)') { $tipo = 'utility ' + ($Matches[1] -replace '\.mojom\.', ':') }
    $gp = Get-Process -Id $c.ProcessId -ErrorAction SilentlyContinue
    if (-not $gp) { continue }
    if (-not $porTipo[$tipo]) { $porTipo[$tipo] = [pscustomobject]@{ n = 0; mb = 0.0 } }
    $porTipo[$tipo].n++
    $porTipo[$tipo].mb += $gp.PrivateMemorySize64 / 1MB
  }
  # Cerrar la instancia que hemos abierto, con todos sus procesos.
  & taskkill.exe /PID $p.Id /T /F 2>&1 | Out-Null
  Start-Sleep 3
  return $porTipo
}

$medidas = @()
for ($i = 1; $i -le $Veces; $i++) {
  Write-Host "Medida $i de $Veces ($Espera s)..."
  $medidas += ,(Medir-Una)
}
if (Test-Path $perfil) { Remove-Item $perfil -Recurse -Force -ErrorAction SilentlyContinue }

$totales = $medidas | ForEach-Object { ($_.Values | Measure-Object -Property mb -Sum).Sum }
$orden = $totales | Sort-Object
$mediana = $orden[[int][math]::Floor(($orden.Count - 1) / 2)]
$i = [array]::IndexOf($totales, $mediana)
$mejor = $medidas[$i]

Write-Host ""
Write-Host "== ${Etiqueta}: memoria privada (mediana de $Veces, $($webs.Count) webs, $Espera s) ==" -ForegroundColor Green
$mejor.GetEnumerator() | Sort-Object { -$_.Value.mb } | ForEach-Object {
  '{0,-40} {1,3} procesos {2,8:N0} MB' -f $_.Key, $_.Value.n, $_.Value.mb
}
'{0,-40} {1,3} procesos {2,8:N0} MB' -f 'TOTAL', (($mejor.Values | Measure-Object -Property n -Sum).Sum), $mediana
'Todas: ' + (($totales | ForEach-Object { '{0:N0}' -f $_ }) -join ', ') + ' MB'
