#!/bin/bash
# Rumba · crea el .dmg de Rumba para Mac a partir de out/Release (compilar-chromium.sh --distribucion).
#
# Con firma (para publicar): define RUMBA_IDENTIDAD con la identidad «Developer ID Application» de
# Codingvibe y, para notarizar, RUMBA_NOTARIO con el perfil del llavero creado con
#   xcrun notarytool store-credentials rumba-notario --apple-id … --team-id …
# Usa el firmado de Chromium (Rumba Packaging/sign_chrome.py): firma cada pieza con sus permisos,
# crea el .dmg, lo envía a Apple y le grapa el resultado.
#
# Sin firma (para probar en tus propios Mac): firma ad hoc y crea el .dmg con hdiutil. macOS no
# deja abrirlo en otros equipos si se descarga de internet.
#
# Uso: scripts/mac/empaquetar.sh
#      RUMBA_IDENTIDAD="Developer ID Application: Codingvibe (EQUIPO)" RUMBA_NOTARIO=rumba-notario scripts/mac/empaquetar.sh
set -euo pipefail
source "$(dirname "$0")/comun.sh"

out="$SRC/out/Release"
app="$out/Rumba.app"
[[ -d "$app" ]] || { error "No está $app. Compila antes con: scripts/mac/compilar-chromium.sh --distribucion"; exit 1; }
version="$(defaults read "$app/Contents/Info.plist" CFBundleShortVersionString)"
cpu="$(lipo -archs "$app/Contents/MacOS/Rumba")"
titulo "Rumba $version para Mac ($cpu)"

if [[ -n "${RUMBA_IDENTIDAD:-}" ]]; then
  firmador="$out/Rumba Packaging/sign_chrome.py"
  [[ -x "$firmador" ]] || { error "Falta $firmador: compila también chrome/installer/mac."; exit 1; }
  notarizar=(--notarize none)
  if [[ -n "${RUMBA_NOTARIO:-}" ]]; then
    notarizar=(--notarize staple --notary-arg=--keychain-profile --notary-arg="$RUMBA_NOTARIO")
  else
    aviso 'Sin RUMBA_NOTARIO: se firma pero no se notariza; macOS avisará al abrirlo.'
  fi
  rm -rf "$out/firmado"; mkdir -p "$out/firmado"
  titulo 'Firmando y empaquetando (sign_chrome.py)'
  "$firmador" --input "$out" --output "$out/firmado" --identity "$RUMBA_IDENTIDAD" "${notarizar[@]}"
  bien "Hecho. El .dmg está en $out/firmado"
  ls -1 "$out/firmado"/*.dmg 2>/dev/null || true
else
  aviso 'Sin RUMBA_IDENTIDAD: .dmg sin firmar, solo para probar en tus propios Mac.'
  tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
  ditto "$app" "$tmp/Rumba/Rumba.app"
  codesign --force --deep --sign - "$tmp/Rumba/Rumba.app"   # firma ad hoc, para que el paquete sea coherente
  ln -s /Applications "$tmp/Rumba/Aplicaciones"
  dmg="$out/Rumba-$version-$cpu-sin-firmar.dmg"
  hdiutil create -volname Rumba -srcfolder "$tmp/Rumba" -ov -format ULFO "$dmg" >/dev/null
  bien "Hecho: $dmg"
  gris 'Para abrirlo en otro Mac: clic derecho en Rumba › Abrir, o xattr -dr com.apple.quarantine /Applications/Rumba.app'
fi
