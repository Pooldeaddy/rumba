#!/bin/bash
# Rumba · descarga el código de Chromium en chromium/ dentro del proyecto. Si ya existe, lo actualiza.
# Igual que scripts/windows/descargar-chromium.ps1:
# - Primera vez: fetch --nohooks --no-history chromium.
# - Fija src/ en la versión de CHROMIUM_VERSION y sincroniza sus dependencias (gclient sync -D).
# - Si hay parches aplicados, los retira antes y los vuelve a aplicar después.
# - El Mac no se duerme mientras tanto (caffeinate).
#
# Uso: scripts/mac/descargar-chromium.sh [--con-historial] [--trabajos N] [--si]
set -uo pipefail
source "$(dirname "$0")/comun.sh"

historial=0; trabajos=0; si=0
while (( $# )); do
  case "$1" in
    --con-historial) historial=1 ;;
    --trabajos) trabajos="$2"; shift ;;
    --si) si=1 ;;
    *) error "Opción desconocida: $1"; exit 2 ;;
  esac; shift
done

version="$(version_chromium)"
titulo 'Rumba · descarga del código de Chromium'
gris "Destino: $CR"
gris "Versión de Chromium: $version (archivo CHROMIUM_VERSION)"
[[ -x "$DT/gclient" ]] || { error "No está depot_tools en $DT. Ejecuta antes configurar-entorno.sh."; exit 1; }

existe=0; [[ -f "$CR/.gclient" ]] && existe=1
echo
if (( existe )); then echo "Ya hay una copia de Chromium: se pondrá en la versión $version y se sincronizarán sus dependencias."
else echo "Se descargará Chromium $version. Tarda más de una hora y ocupa unos 100 GB."; fi
if (( ! si )); then read -r -p '¿Empezar? (S/N) ' r; [[ "$r" =~ ^[sSyY] ]] || { echo 'Cancelado.'; exit 0; }; fi

caffeinate -i -w $$ &
inicio=$SECONDS
sin_hist=(); (( historial )) || sin_hist=(--no-history)
mkdir -p "$CR"; cd "$CR"

fallo() { error "$1"; error 'Vuelve a ejecutar este script: retoma desde donde se quedó.'; exit 1; }

if (( ! existe )); then
  titulo '[1/3] Descarga inicial'
  fetch --nohooks ${sin_hist[@]+"${sin_hist[@]}"} chromium || fallo 'fetch ha fallado.'
fi

habia_parches=0
if "$(dirname "$0")/aplicar-parches.sh" --comprobar >/dev/null 2>&1; then
  habia_parches=1
  titulo 'Retirando los parches de Rumba antes de cambiar de versión'
  "$(dirname "$0")/aplicar-parches.sh" --revertir
fi

titulo "[2/3] Fijando src/ en Chromium $version"
prof=(); (( historial )) || prof=(--depth=1)
git -C "$SRC" fetch ${prof[@]+"${prof[@]}"} origin "+refs/tags/$version:refs/tags/$version" || fallo "No se pudo descargar la etiqueta $version."
hash="$(git -C "$SRC" rev-parse "refs/tags/$version~0")"
git -C "$SRC" -c advice.detachedHead=false checkout "$hash" || fallo "No se pudo cambiar src/ a $version (¿hay cambios a mano? git -C $SRC status)."

titulo '[3/3] Sincronizando dependencias (gclient sync -D)'
jobs=(); (( trabajos > 0 )) && jobs=(--jobs "$trabajos")
gclient sync -D ${sin_hist[@]+"${sin_hist[@]}"} ${jobs[@]+"${jobs[@]}"} --revision "src@$hash" || fallo 'gclient sync ha fallado (si ves errores 429, espera y usa --trabajos 4).'

(( habia_parches )) && { titulo 'Volviendo a aplicar los parches de Rumba'; "$(dirname "$0")/aplicar-parches.sh"; }

v="$(sed 's/^[A-Z]*=//' "$SRC/chrome/VERSION" | paste -sd. -)"
echo
bien "Descarga terminada en $(( (SECONDS-inicio)/60 )) min. Chromium $v."
[[ "$v" == "$version" ]] || aviso "Atención: se esperaba $version."
bien 'Siguiente paso: scripts/mac/aplicar-parches.sh y después scripts/mac/compilar-chromium.sh'
