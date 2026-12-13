<#
.SYNOPSIS
  Copia core\ en chromium\src\rumba para que Chromium lo compile como //rumba.

.DESCRIPTION
  Es una copia y no un enlace porque siso, el motor de compilación, no sigue las uniones de
  directorios de Windows. Solo copia lo que ha cambiado (robocopy /MIR), así que es rápido.
  Lo llaman aplicar-parches.ps1 y compilar-chromium.ps1: edita siempre en core\, nunca en
  src\rumba, porque se sobrescribe.
#>
param(
    [string]$Ruta = (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent)
)

$ErrorActionPreference = 'Stop'
$Ruta = $Ruta.TrimEnd('\')
$src = Join-Path $Ruta 'chromium\src'
$core = Join-Path $Ruta 'core'
$destino = Join-Path $src 'rumba'

# Versiones anteriores enlazaban src\rumba con una unión: se quita solo el enlace, no core\.
if ((Test-Path $destino) -and ((Get-Item $destino -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
    [IO.Directory]::Delete($destino)
    Write-Host '  >>  quitada la unión antigua src\rumba'
}

& robocopy $core $destino /MIR /XD __pycache__ /NJH /NJS /NFL /NDL /NP | Out-Null
if ($LASTEXITCODE -ge 8) { throw "No se pudo copiar core\ en $destino (robocopy $LASTEXITCODE)." }
$cambios = $LASTEXITCODE -band 3
Write-Host ('  >>  core\ -> src\rumba' + $(if ($cambios) { ' (actualizado)' } else { ' (sin cambios)' }))

$exclude = Join-Path $src '.git\info\exclude'
if (-not (Select-String -Path $exclude -Pattern '^/rumba$' -Quiet -ErrorAction SilentlyContinue)) {
    Add-Content -Path $exclude -Value '/rumba' -Encoding ASCII
}
exit 0
