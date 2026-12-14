#!/bin/bash
# Rumba · prepara un Mac para compilar Chromium (docs/compilar-chromium-mac.md, secciones 1 a 3).
#
# - Comprueba macOS, el procesador, la memoria, el disco y Xcode.
# - Descarga depot_tools en depot_tools/ dentro del proyecto.
# No instala Xcode: hay que instalarlo antes desde la App Store (no basta con las Command Line Tools).
#
# Uso: scripts/mac/configurar-entorno.sh
set -euo pipefail
source "$(dirname "$0")/comun.sh"

titulo 'Rumba · entorno de compilación para Mac'
problemas=0

[[ "$(uname)" == Darwin ]] || { error 'Este script es para macOS.'; exit 1; }
gris "macOS $(sw_vers -productVersion), $(uname -m)"
[[ "$(uname -m)" == arm64 ]] || aviso 'No es un Mac con Apple Silicon: compilará, pero mucho más despacio.'

ram=$(( $(sysctl -n hw.memsize) / 1024 / 1024 / 1024 ))
gris "Memoria: $ram GB, $(sysctl -n hw.ncpu) núcleos"
(( ram >= 16 )) || { error 'Hacen falta al menos 16 GB de memoria (mejor 32).'; problemas=$((problemas+1)); }

libre=$(( $(df -k "$RUTA" | awk 'NR==2 {print $4}') / 1024 / 1024 ))
gris "Disco libre en $RUTA: $libre GB"
(( libre >= 150 )) || { error 'Hacen falta al menos 150 GB libres (código, compilación de desarrollo y de distribución).'; problemas=$((problemas+1)); }

dev=$(xcode-select -p 2>/dev/null || true)
if [[ "$dev" != *Xcode*.app/Contents/Developer ]]; then
  error "Xcode no está seleccionado (xcode-select -p: ${dev:-nada})."
  error 'Instala Xcode desde la App Store y ejecuta: sudo xcode-select -s /Applications/Xcode.app/Contents/Developer'
  problemas=$((problemas+1))
else
  gris "$(xcodebuild -version | head -1) en $dev"
  xcrun --sdk macosx --show-sdk-version >/dev/null 2>&1 || { error 'No encuentro el SDK de macOS (xcrun --sdk macosx).'; problemas=$((problemas+1)); }
  if ! xcodebuild -checkFirstLaunchStatus >/dev/null 2>&1; then
    aviso 'Falta aceptar la licencia de Xcode: sudo xcodebuild -license accept'
  fi
fi

if [[ -x "$DT/gclient" ]]; then
  gris "depot_tools ya está en $DT"
else
  titulo "Descargando depot_tools en $DT"
  git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git "$DT"
fi

echo
if (( problemas )); then error "Hay $problemas problema(s): corrígelos y vuelve a ejecutar este script."; exit 1; fi
bien 'Listo. Siguiente paso: scripts/mac/descargar-chromium.sh'
