#!/bin/bash
# Rumba · compila el icono de la aplicación para macOS (Assets.car). Solo funciona en un Mac,
# porque usa actool, la herramienta de Xcode.
#
# Lee los iconos que genera core/herramientas/generar_iconos.py en parches/archivos/:
#   - Assets.xcassets/AppIcon.appiconset: el icono de siempre (macOS 12 a 15).
#   - AppIcon.icon: el icono de macOS 26, con capas (se puede abrir y retocar en Icon Composer).
# Deja el resultado en parches/archivos/chrome/app/theme/chromium/mac/Assets.car: súbelo al
# repositorio y aplica los parches (aplicar-parches.sh) para que entre en la compilación.
#
# Uso: scripts/mac/generar-assets-car.sh
set -euo pipefail
source "$(dirname "$0")/comun.sh"

mac="$PARCHES/archivos/chrome/app/theme/chromium/mac"
[[ -d "$mac/Assets.xcassets" && -d "$mac/AppIcon.icon" ]] || {
  error "Faltan los iconos en $mac. Genéralos con core/herramientas/generar_iconos.py."; exit 1; }
# Assets.xcassets necesita su Contents.json; si no está en parches, se toma el de Chromium.
for f in Assets.xcassets/Contents.json Assets.xcassets/AppIcon.appiconset/Contents.json; do
  [[ -f "$mac/$f" ]] || cp "$SRC/chrome/app/theme/chromium/mac/$f" "$mac/$f"
done

tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
cp -R "$mac/Assets.xcassets" "$mac/AppIcon.icon" "$tmp/"
mkdir -p "$tmp/salida"
titulo 'actool: compilando Assets.car'
xcrun actool --compile "$tmp/salida" --platform macosx --minimum-deployment-target 12.0 \
  --app-icon AppIcon --output-partial-info-plist "$tmp/parcial.plist" \
  --notices --warnings --errors --output-format human-readable-text \
  "$tmp/Assets.xcassets" "$tmp/AppIcon.icon"
cp "$tmp/salida/Assets.car" "$mac/Assets.car"
bien "Hecho: $mac/Assets.car"
gris 'Compruébalo: aplicar-parches.sh, compila y mira el icono en el Dock y en Finder (claro, oscuro y tintado).'
