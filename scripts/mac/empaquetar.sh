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

# El instalador terminado se copia al escritorio (o a RUMBA_DESTINO).
destino="${RUMBA_DESTINO:-$HOME/Desktop}"
# Con el nuevo ya copiado, se borran del escritorio los .dmg anteriores de Rumba.
# En RUMBA_DESTINO no se borra nada.
entregar() {
  local nuevo viejo
  nuevo="$(basename "$1")"
  cp -f "$1" "$destino/" && cmp -s "$1" "$destino/$nuevo" || { error "No se ha podido copiar $nuevo a $destino"; return 1; }
  bien "Instalador en $destino/$nuevo"
  [[ -z "${RUMBA_DESTINO:-}" && "$nuevo" == *.dmg ]] || return 0
  for viejo in "$destino"/Rumba-[0-9]*.dmg; do
    [[ -f "$viejo" && "$(basename "$viejo")" != "$nuevo" ]] || continue
    rm -f -- "$viejo" && gris "Borrado el anterior: $(basename "$viejo")"
  done
}

# macOS guarda el icono de cada app y solo lo vuelve a leer si cambia la fecha de la carpeta .app.
# Compilar no la cambia, y con la misma en todas las versiones, al actualizar se quedaba el icono
# viejo. El actualizador (.install) pone en la app instalada la fecha de la que trae el .dmg.
fechar() { touch -c "$1"; }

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
  # sign_chrome.py pide Python 3.11, y el del sistema es el 3.9: va con el de depot_tools.
  python="$DT/python-bin/python3"
  # sign_chrome.py da por firmado el actualizador que va dentro de la app: se firma antes con el
  # suyo y se mete en una copia, para no tocar lo compilado. Apple lo revisa junto con la app.
  firmador_act="$out/Updater Packaging/sign_updater.py"
  [[ -f "$firmador_act" && -f "$out/RumbaUpdaterUtil" ]] || { error 'Falta el firmador del actualizador. Compila: chrome/updater/mac/signing chrome/updater/tools:RumbaUpdaterUtil chrome/updater/mac:updater_install_script'; exit 1; }
  tmp="$(mktemp -d "$out/firma.XXXXXX")"; trap 'rm -rf "$tmp"' EXIT
  mkdir -p "$tmp/actualizador" "$tmp/zip" "$tmp/entrada"
  "$python" "$firmador_act" --input "$out" --output "$tmp/actualizador" --identity "$RUMBA_IDENTIDAD" --notarize none
  ditto -x -k "$tmp"/actualizador/*.zip "$tmp/zip"
  ditto "$app" "$tmp/entrada/Rumba.app"
  fechar "$tmp/entrada/Rumba.app"
  ditto "$out/Rumba Packaging" "$tmp/entrada/Rumba Packaging"
  ayudantes="$tmp/entrada/Rumba.app/Contents/Frameworks/Rumba Framework.framework/Versions/$version/Helpers"
  [[ -d "$ayudantes/RumbaUpdater.app" ]] || { error "No está el actualizador en $ayudantes"; exit 1; }
  rm -rf "$ayudantes/RumbaUpdater.app"
  ditto "$tmp/zip/RumbaUpdater.app" "$ayudantes/RumbaUpdater.app"
  codesign --verify --deep --strict "$ayudantes/RumbaUpdater.app"
  # El firmador pregunta a macOS (spctl) si acepta la app antes de notarizarla, y sin notarizar
  # siempre dice que no. Esa comprobación se hace aquí abajo, con el .dmg ya notarizado.
  cat >> "$tmp/entrada/Rumba Packaging/signing/chromium_config.py" <<'PY'

    @property
    def run_spctl_assess(self):
        return False
PY
  "$python" "$tmp/entrada/Rumba Packaging/sign_chrome.py" --input "$tmp/entrada" --output "$out/firmado" --identity "$RUMBA_IDENTIDAD" "${notarizar[@]}"
  # Para publicar una versión nueva del actualizador (publicar.py).
  cp -f "$tmp"/actualizador/*.zip "$out/firmado/actualizador.zip"
  if [[ -n "${RUMBA_NOTARIO:-}" ]]; then
    titulo 'Comprobando la notarización'
    for dmg in "$out/firmado"/*.dmg; do
      xcrun stapler validate "$dmg"
      mkdir -p "$tmp/montado"
      hdiutil attach "$dmg" -nobrowse -readonly -mountpoint "$tmp/montado" >/dev/null
      resultado="$(spctl --assess -vv "$tmp/montado/Rumba.app" 2>&1 || true)"
      hdiutil detach "$tmp/montado" >/dev/null
      echo "$resultado"
      grep -q 'source=Notarized Developer ID' <<<"$resultado" || { error 'macOS no da la app por notarizada.'; exit 1; }
    done
  fi
  bien "Hecho. El .dmg está en $out/firmado"
  entregar "$out/firmado/Rumba-$version.dmg"  # solo el de esta versión: ahí puede haber de otras
else
  aviso 'Sin RUMBA_IDENTIDAD: .dmg sin firmar, solo para probar en tus propios Mac.'
  tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
  ditto "$app" "$tmp/Rumba/Rumba.app"
  fechar "$tmp/Rumba/Rumba.app"
  codesign --force --deep --sign - "$tmp/Rumba/Rumba.app"   # firma ad hoc, para que el paquete sea coherente
  ln -s /Applications "$tmp/Rumba/Aplicaciones"
  dmg="$out/Rumba-$version-$cpu-sin-firmar.dmg"
  hdiutil create -volname Rumba -srcfolder "$tmp/Rumba" -ov -format ULFO "$dmg" >/dev/null
  bien "Hecho: $dmg"
  entregar "$dmg"
  gris 'Para abrirlo en otro Mac: clic derecho en Rumba › Abrir, o xattr -dr com.apple.quarantine /Applications/Rumba.app'
fi
