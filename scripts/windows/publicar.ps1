<#
.SYNOPSIS
  Publica una versión de Rumba para Windows en el canal Beta o Estable (docs/actualizaciones.md).

.DESCRIPTION
  1. Pone el número de versión: los tres primeros de Chromium y el cuarto,
     parche de Chromium × 100 + revisión de Rumba (160.0.8195.19 + revisión 3 = 160.0.8195.1903).
  2. Compila la versión de distribución (compilar-chromium.ps1 -Distribucion): mini_installer.exe,
     que ya lleva UpdaterSetup.exe (el actualizador).
  3. Empaqueta en CRX3, firmados con la clave de Rumba (claves\crx-rumba.pkcs8.der):
     - Rumba: mini_installer.exe, que el actualizador ejecuta con --do-not-launch-chrome;
     - el actualizador: UpdaterSetup.exe, que se ejecuta con --update.
  4. Apunta las dos versiones en publicaciones\publicaciones.json, en el canal pedido.
  5. Si se indica -Servidor, sube los paquetes y publicaciones.json al servidor por SSH.

  Los paquetes y el instalador quedan en publicaciones\descargas\. publicaciones.json se versiona en git:
  es el registro de lo publicado.

.PARAMETER Canal
  Beta o Estable. Quien está en Beta recibe la más nueva de las dos.

.PARAMETER Revision
  Revisión de Rumba sobre la misma versión de Chromium, de 0 a 99. Cada publicación necesita un número
  mayor que la anterior.

.PARAMETER Servidor
  Destino SSH, por ejemplo rumba@actualizaciones.ejemplo.com. Sin él no se sube nada.

.PARAMETER CarpetaRemota
  Carpeta del servidor con datos/ y publico/descargas/ (docs/actualizaciones.md, «Montar el servidor»).

.PARAMETER SinCompilar
  Usa lo que ya hay en out\Release (para repetir una subida).

.EXAMPLE
  .\scripts\windows\publicar.ps1 -Canal Beta -Revision 1
  .\scripts\windows\publicar.ps1 -Canal Estable -Revision 1 -Servidor rumba@actualizaciones.ejemplo.com
#>
param(
    [Parameter(Mandatory = $true)][ValidateSet('Beta', 'Estable')][string]$Canal,
    [Parameter(Mandatory = $true)][ValidateRange(0, 99)][int]$Revision,
    [string]$Servidor = '',
    [string]$CarpetaRemota = '/var/www/vhosts/rumbabrowser.com/actualizaciones.rumbabrowser.com/actualizaciones',
    [switch]$SinCompilar,
    [string]$Ruta = ''
)

$ErrorActionPreference = 'Stop'
# Aquí y no en param(): con «powershell -File», PowerShell 5.1 aún no tiene $PSScriptRoot allí.
if (-not $Ruta) { $Ruta = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent }
$Ruta = $Ruta.TrimEnd('\')
$src = Join-Path $Ruta 'chromium\src'
$out = Join-Path $src 'out\Release'
$dt = Join-Path $Ruta 'depot_tools'
$publicaciones = Join-Path $Ruta 'publicaciones'
$descargas = Join-Path $publicaciones 'descargas'
$claveCrx = Join-Path $Ruta 'claves\crx-rumba.pkcs8.der'
$sinBom = [Text.UTF8Encoding]::new($false)

# Identificadores de chrome/updater/branding.gni (browser_appid y updater_appid).
$appRumba = '{7f77bd1d-90b5-4d44-a3b8-c3b989d72d3c}'
$appActualizador = '{b724f876-1b2b-412d-ab8e-b251329a3b1e}'

function Paso($texto) { Write-Host ''; Write-Host $texto -ForegroundColor White }
function Fallo($texto) { Write-Host $texto -ForegroundColor Red; exit 1 }

Write-Host ''
Write-Host "Rumba · publicar en el canal $Canal" -ForegroundColor White
if (-not (Test-Path $claveCrx)) { Fallo "Falta la clave de los paquetes: $claveCrx (docs/actualizaciones.md, «Claves»)." }

# 1. Versión ------------------------------------------------------------------------------------------
Paso '[1/5] Versión'
$versionChromium = & git -C $src show HEAD:chrome/VERSION
if ($LASTEXITCODE -ne 0) { Fallo 'No se pudo leer la versión de Chromium (git show HEAD:chrome/VERSION).' }
$partes = @{}
foreach ($linea in $versionChromium) { if ($linea -match '^(\w+)=(\d+)$') { $partes[$Matches[1]] = [int]$Matches[2] } }
$parche = $partes['PATCH'] * 100 + $Revision
if ($parche -gt 65535) { Fallo "El cuarto número ($parche) no cabe en la versión." }
$version = "$($partes['MAJOR']).$($partes['MINOR']).$($partes['BUILD']).$parche"
$archivoVersion = Join-Path $src 'chrome\VERSION'
$textoVersion = "MAJOR=$($partes['MAJOR'])`nMINOR=$($partes['MINOR'])`nBUILD=$($partes['BUILD'])`nPATCH=$parche`n"
if ((Get-Content $archivoVersion -Raw) -ne $textoVersion) {
    [IO.File]::WriteAllText($archivoVersion, $textoVersion, $sinBom)
}
Write-Host "  Rumba $version (Chromium $($partes['MAJOR']).$($partes['MINOR']).$($partes['BUILD']).$($partes['PATCH']), revisión $Revision)"

$datosJson = Join-Path $publicaciones 'publicaciones.json'
if (Test-Path $datosJson) {
    $anterior = (Get-Content $datosJson -Raw -Encoding UTF8 | ConvertFrom-Json)
    $canalAnterior = $anterior.apps.$appRumba.canales.($Canal.ToLower()).'win-x64'
    if ($canalAnterior -and ([version]$canalAnterior.version -ge [version]$version)) {
        Fallo "En $Canal ya está la $($canalAnterior.version). Sube la revisión."
    }
}
# Lo que se enseña al actualizar (docs/novedades.md). Antes de compilar: va dentro.
if (-not $SinCompilar) {
    & python -X utf8 (Join-Path $Ruta 'scripts\novedades.py') --publicar $version
    if ($LASTEXITCODE -ne 0) { Fallo 'Faltan las novedades de esta versión (docs/novedades.md).' }
}

# 2. Compilar -----------------------------------------------------------------------------------------
if (-not $SinCompilar) {
    Paso '[2/5] Compilar (compilar-chromium.ps1 -Distribucion)'
    & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'sincronizar-core.ps1')
    & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'compilar-chromium.ps1') -Distribucion
    if ($LASTEXITCODE -ne 0) { Fallo 'La compilación ha fallado.' }
    $env:Path = "$dt;" + $env:Path
    $env:DEPOT_TOOLS_WIN_TOOLCHAIN = '0'
    Push-Location $src
    try {
        & cmd.exe /c autoninja -C out\Release components/crx_file:crx3_build_action
        if ($LASTEXITCODE -ne 0) { Fallo 'No se pudo compilar crx3_build_action.' }
    } finally { Pop-Location }
} else {
    Paso '[2/5] Compilar: no (-SinCompilar)'
}
foreach ($f in 'mini_installer.exe', 'UpdaterSetup.exe', 'crx3_build_action.exe') {
    if (-not (Test-Path (Join-Path $out $f))) { Fallo "Falta out\Release\$f." }
}
$versionCompilada = (Get-Item (Join-Path $out 'mini_installer.exe')).VersionInfo.ProductVersion
if ($versionCompilada -ne $version) { Fallo "mini_installer.exe es la $versionCompilada, no la $version. Compila de nuevo." }
$versionActualizador = (Get-Item (Join-Path $out 'UpdaterSetup.exe')).VersionInfo.ProductVersion

# 3. Paquetes CRX -------------------------------------------------------------------------------------
Paso '[3/5] Paquetes CRX firmados con la clave de Rumba'
New-Item -ItemType Directory -Force $descargas | Out-Null
$temporal = Join-Path ([IO.Path]::GetTempPath()) ("rumba-publicar-" + [guid]::NewGuid())
New-Item -ItemType Directory -Force $temporal | Out-Null

function Nuevo-Crx($programa, $nombre) {
    $carpeta = Join-Path $temporal $nombre
    New-Item -ItemType Directory -Force $carpeta | Out-Null
    Copy-Item (Join-Path $out $programa) $carpeta
    $zip = Join-Path $temporal "$nombre.zip"
    Compress-Archive -Path (Join-Path $carpeta '*') -DestinationPath $zip -Force
    $crx = Join-Path $descargas "$nombre.crx"
    & (Join-Path $out 'crx3_build_action.exe') $crx $zip $claveCrx
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $crx)) { Fallo "No se pudo crear $nombre.crx." }
    $item = Get-Item $crx
    Write-Host "  $($item.Name) ($([math]::Round($item.Length / 1MB, 1)) MB)"
    return [ordered]@{
        archivo = $item.Name
        sha256  = (Get-FileHash $crx -Algorithm SHA256).Hash.ToLower()
        tamano  = $item.Length
    }
}

try {
    $crxRumba = Nuevo-Crx 'mini_installer.exe' "rumba-$version-win-x64"
    $crxActualizador = Nuevo-Crx 'UpdaterSetup.exe' "actualizador-$versionActualizador-win-x64"
} finally {
    Remove-Item -Recurse -Force $temporal -ErrorAction SilentlyContinue
}
$instalador = Join-Path $descargas "Rumba-$version-instalador.exe"
Copy-Item (Join-Path $out 'mini_installer.exe') $instalador -Force
Write-Host "  Instalador para la web: $(Split-Path $instalador -Leaf)"

# 4. publicaciones.json -------------------------------------------------------------------------------
Paso "[4/5] publicaciones.json (canal $Canal)"
$datos = if (Test-Path $datosJson) { Get-Content $datosJson -Raw -Encoding UTF8 | ConvertFrom-Json } else { $null }

# ConvertFrom-Json devuelve objetos; se pasan a tablas para poder añadir claves.
function A-Tabla($objeto) {
    if ($objeto -is [System.Management.Automation.PSCustomObject]) {
        $tabla = [ordered]@{}
        foreach ($p in $objeto.PSObject.Properties) { $tabla[$p.Name] = A-Tabla $p.Value }
        return $tabla
    }
    return $objeto
}
$datos = if ($datos) { A-Tabla $datos } else { [ordered]@{ apps = [ordered]@{} } }

function Poner($appid, $nombre, $paquete) {
    if (-not $datos.apps.Contains($appid)) { $datos.apps[$appid] = [ordered]@{ nombre = $nombre; canales = [ordered]@{} } }
    $canales = $datos.apps[$appid].canales
    $clave = $Canal.ToLower()
    if (-not $canales.Contains($clave)) { $canales[$clave] = [ordered]@{} }
    $canales[$clave]['win-x64'] = $paquete
}

$paqueteRumba = $crxRumba
$paqueteRumba['version'] = $version
$paqueteRumba['ejecutar'] = 'mini_installer.exe'
$paqueteRumba['argumentos'] = '--do-not-launch-chrome'
$paqueteRumba['argumentos_sistema'] = '--do-not-launch-chrome --system-level'
$paqueteRumba['publicada'] = (Get-Date).ToString('yyyy-MM-dd')
# Para la web: /descargar/windows lleva al instalador de la última estable (servidor.py).
$paqueteRumba['instalador'] = Split-Path $instalador -Leaf
Poner $appRumba 'Rumba' $paqueteRumba

$paqueteActualizador = $crxActualizador
$paqueteActualizador['version'] = $versionActualizador
$paqueteActualizador['ejecutar'] = 'UpdaterSetup.exe'
$paqueteActualizador['argumentos'] = '--update'
$paqueteActualizador['argumentos_sistema'] = '--update --system'
$paqueteActualizador['publicada'] = (Get-Date).ToString('yyyy-MM-dd')
Poner $appActualizador 'Actualizador de Rumba' $paqueteActualizador

[IO.File]::WriteAllText($datosJson, ($datos | ConvertTo-Json -Depth 10), $sinBom)
Write-Host "  $datosJson"

# 5. Subir --------------------------------------------------------------------------------------------
if (-not $Servidor) {
    Paso '[5/5] Subir: no (sin -Servidor). Todo está en publicaciones\.'
    exit 0
}
Paso "[5/5] Subir a $Servidor"
foreach ($f in @($crxRumba.archivo, $crxActualizador.archivo, (Split-Path $instalador -Leaf))) {
    & scp (Join-Path $descargas $f) "${Servidor}:$CarpetaRemota/publico/descargas/$f"
    if ($LASTEXITCODE -ne 0) { Fallo "No se pudo subir $f." }
}
# publicaciones.json se cambia de golpe (mv) para que el servidor nunca lea uno a medias.
& scp $datosJson "${Servidor}:$CarpetaRemota/datos/publicaciones.json.nuevo"
if ($LASTEXITCODE -ne 0) { Fallo 'No se pudo subir publicaciones.json.' }
& ssh $Servidor "mv '$CarpetaRemota/datos/publicaciones.json.nuevo' '$CarpetaRemota/datos/publicaciones.json'"
if ($LASTEXITCODE -ne 0) { Fallo 'No se pudo activar publicaciones.json.' }
Write-Host ''
Write-Host "Publicada Rumba $version en $Canal." -ForegroundColor Green
