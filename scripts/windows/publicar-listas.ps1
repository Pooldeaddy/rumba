<#
.SYNOPSIS
  Publica en el servidor las listas de los escudos, para que Rumba las descargue sin esperar a una
  versión nueva (docs/escudos.md, «Listas al día»).

.DESCRIPTION
  1. Rehace las listas con core\herramientas\actualizar_escudos.ps1 (descarga EasyList, EasyPrivacy y
     las de webs peligrosas), salvo con -SinActualizar.
  2. Las copia a publicaciones\listas\ con el nombre que usa Rumba (rumba_escudos.dat,
     rumba_cosmetico.json, rumba_peligrosas.txt) y escribe indice.json con la huella SHA-256 de cada una.
  3. Si se indica -Servidor, las sube por SSH a <CarpetaRemota>/publico/listas (se sirven en /listas/).
     Primero las listas y al final el índice, para que nadie vea un índice de listas que aún no están.

  Rumba mira el índice a los 2 minutos de arrancar y cada 6 horas, y baja solo las que han cambiado.
  Conviene ejecutarlo a diario (las de webs peligrosas cambian cada día).

.EXAMPLE
  .\scripts\windows\publicar-listas.ps1 -Servidor rumba@actualizaciones.ejemplo.com
#>
param(
    [string]$Servidor = '',
    [string]$CarpetaRemota = '/var/www/vhosts/rumbabrowser.com/actualizaciones.rumbabrowser.com/actualizaciones',
    [switch]$SinActualizar
)
$ErrorActionPreference = 'Stop'
$raiz = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$origen = Join-Path $raiz 'core\escudos\listas'
$destino = Join-Path $raiz 'publicaciones\listas'

if (-not $SinActualizar) {
    & (Join-Path $raiz 'core\herramientas\actualizar_escudos.ps1')
}

New-Item -ItemType Directory -Force $destino | Out-Null
$listas = [ordered]@{
    'rumba_escudos.dat'    = 'escudos.dat'
    'rumba_cosmetico.json' = 'cosmetico.json'
    'rumba_peligrosas.txt' = 'peligrosas.txt'
}
$archivos = [ordered]@{}
foreach ($nombre in $listas.Keys) {
    $de = Join-Path $origen $listas[$nombre]
    if (-not (Test-Path $de)) { throw "Falta $de" }
    Copy-Item $de (Join-Path $destino $nombre) -Force
    $archivos[$nombre] = [ordered]@{
        sha256 = (Get-FileHash -Algorithm SHA256 $de).Hash.ToLowerInvariant()
        tamano = (Get-Item $de).Length
    }
}
$indice = [ordered]@{
    formato  = 'rumba-listas'
    version  = (Get-Date).ToUniversalTime().ToString('yyyyMMddHHmm')
    archivos = $archivos
}
[IO.File]::WriteAllText((Join-Path $destino 'indice.json'), ($indice | ConvertTo-Json -Depth 4),
    [Text.UTF8Encoding]::new($false))
Write-Host "Listas en publicaciones\listas (versión $($indice.version))." -ForegroundColor Green

if (-not $Servidor) {
    Write-Host 'Sin -Servidor: no se sube nada.'
    return
}
& ssh $Servidor "mkdir -p '$CarpetaRemota/publico/listas'"
if ($LASTEXITCODE -ne 0) { throw 'ssh falló' }
foreach ($nombre in $listas.Keys) {
    & scp (Join-Path $destino $nombre) "${Servidor}:$CarpetaRemota/publico/listas/$nombre.nuevo"
    if ($LASTEXITCODE -ne 0) { throw "scp de $nombre falló" }
}
& scp (Join-Path $destino 'indice.json') "${Servidor}:$CarpetaRemota/publico/listas/indice.json.nuevo"
if ($LASTEXITCODE -ne 0) { throw 'scp del índice falló' }
$mover = (@($listas.Keys) + 'indice.json' | ForEach-Object { "mv '$CarpetaRemota/publico/listas/$_.nuevo' '$CarpetaRemota/publico/listas/$_'" }) -join ' && '
& ssh $Servidor $mover
if ($LASTEXITCODE -ne 0) { throw 'No se han podido poner las listas en su sitio' }
Write-Host "Listas publicadas en $Servidor." -ForegroundColor Green
