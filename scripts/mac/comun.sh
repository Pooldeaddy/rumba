# Rumba · variables y funciones comunes de los scripts de Mac. Se carga con «source».
# shellcheck shell=bash

# El bash de macOS es el 3.2: con «set -u», una lista vacía da error si se escribe "${lista[@]}".
# Si puede estar vacía, se escribe ${lista[@]+"${lista[@]}"}.

RUTA="${RUTA:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)}"
DT="$RUTA/depot_tools"
CR="$RUTA/chromium"
SRC="$CR/src"
CORE="$RUTA/core"
PARCHES="$RUTA/parches"
export PATH="$DT:$PATH"

titulo() { printf '\n\033[1m%s\033[0m\n' "$*"; }
bien()   { printf '\033[32m%s\033[0m\n' "$*"; }
aviso()  { printf '\033[33m%s\033[0m\n' "$*"; }
error()  { printf '\033[31m%s\033[0m\n' "$*" >&2; }
gris()   { printf '\033[90m%s\033[0m\n' "$*"; }

version_chromium() { grep -E '^[0-9]' "$RUTA/CHROMIUM_VERSION" | head -1 | tr -d '[:space:]'; }

# Archivos de textos que reescribe core/herramientas/marca.py (los mismos que en
# scripts/windows/aplicar-parches.ps1: si cambias uno, cambia el otro).
TEXTOS_MARCA=(
  'chrome/app/*chromium_strings*' 'components/*chromium_strings*'
  'chrome/app/generated_resources.grd' 'chrome/app/*.grdp' 'chrome/app/resources/generated_resources_*.xtb'
  'components/components_strings.grd' 'components/*.grdp' 'components/strings/components_strings_*.xtb'
  'components/privacy_sandbox_strings.grd' 'components/strings/privacy_sandbox_strings_*.xtb'
  'extensions/strings/extensions_strings.grd' 'extensions/strings/*.grdp' 'extensions/strings/extensions_strings_*.xtb'
)
