#!/bin/bash
# Rumba · convierte el Chromium descargado en Rumba (igual que scripts/windows/aplicar-parches.ps1).
#
# 1. Copia core/ en chromium/src/rumba (sincronizar-core.sh).
# 2. Aplica en orden los parches/*.patch con git apply. Si uno ya está aplicado, lo salta.
# 3. Copia encima los archivos de parches/archivos/ (iconos y otros binarios).
# 4. Cambia Chromium por Rumba en los textos de la interfaz y sus traducciones (marca.py).
# Se puede ejecutar todas las veces que haga falta.
#
# Uso: scripts/mac/aplicar-parches.sh [--revertir | --comprobar]
#   --revertir   deja src/ como lo publicó Google
#   --comprobar  no cambia nada; sale con 0 si hay algún parche aplicado y 1 si no
set -uo pipefail
source "$(dirname "$0")/comun.sh"

modo="${1:-}"
[[ -d "$SRC/.git" ]] || { error "No está el código de Chromium en $SRC."; exit 1; }

shopt -s nullglob
parches=("$PARCHES"/*.patch)
archivos=()
if [[ -d "$PARCHES/archivos" ]]; then
  while IFS= read -r -d '' f; do archivos+=("${f#"$PARCHES/archivos/"}"); done \
    < <(find "$PARCHES/archivos" -type f -print0 | sort -z)
fi

estado() {
  if git -C "$SRC" apply --check "$1" >/dev/null 2>&1; then echo pendiente
  elif git -C "$SRC" apply --reverse --check "$1" >/dev/null 2>&1; then echo aplicado
  else echo conflicto; fi
}

if [[ "$modo" == --comprobar ]]; then
  for p in "${parches[@]}"; do [[ "$(estado "$p")" == aplicado ]] && exit 0; done
  exit 1
fi

errores=0
if [[ "$modo" == --revertir ]]; then
  titulo 'Rumba · retirar parches'
  for (( i=${#parches[@]}-1; i>=0; i-- )); do
    p="${parches[$i]}"; n="$(basename "$p")"
    case "$(estado "$p")" in
      aplicado) if git -C "$SRC" apply --reverse "$p"; then echo "  <<  $n"; else error "  XX  $n: no se pudo deshacer"; errores=$((errores+1)); fi ;;
      pendiente) gris "  --  $n (no estaba aplicado)" ;;
      *) error "  XX  $n: el archivo se ha cambiado a mano; revísalo con git -C $SRC status"; errores=$((errores+1)) ;;
    esac
  done
  for a in "${archivos[@]}"; do
    if git -C "$SRC" ls-files --error-unmatch "$a" >/dev/null 2>&1; then git -C "$SRC" checkout -- "$a"; else rm -f "$SRC/$a"; fi
    echo "  <<  archivos/$a"
  done
  git -C "$SRC" checkout -- "${TEXTOS_MARCA[@]}"
  echo '  <<  textos con la marca'
else
  titulo 'Rumba · aplicar parches'
  "$(dirname "$0")/sincronizar-core.sh"

  for p in "${parches[@]}"; do
    n="$(basename "$p")"
    case "$(estado "$p")" in
      pendiente) if git -C "$SRC" apply --whitespace=nowarn "$p"; then echo "  >>  $n"; else error "  XX  $n: no se pudo aplicar"; errores=$((errores+1)); fi ;;
      aplicado) gris "  --  $n (ya aplicado)" ;;
      *) error "  XX  $n: no encaja con esta versión de Chromium. Hay que rehacerlo."
         git -C "$SRC" apply --check "$p"; errores=$((errores+1)) ;;
    esac
  done

  # Solo se copian los que han cambiado; cp sin -p deja la fecha de ahora, para que la
  # compilación vea el archivo nuevo.
  copiados=0
  for a in "${archivos[@]}"; do
    if [[ -f "$SRC/$a" ]] && cmp -s "$PARCHES/archivos/$a" "$SRC/$a"; then continue; fi
    mkdir -p "$(dirname "$SRC/$a")"
    cp "$PARCHES/archivos/$a" "$SRC/$a"
    copiados=$((copiados+1))
  done
  (( ${#archivos[@]} )) && echo "  >>  parches/archivos: $copiados de ${#archivos[@]} archivo(s) actualizados"

  # Textos: siempre desde los originales, para que se pueda repetir sin acumular cambios.
  git -C "$SRC" checkout -- "${TEXTOS_MARCA[@]}"
  if ! python3 "$CORE/herramientas/marca.py" "$SRC"; then error '  XX  marca.py ha fallado'; errores=$((errores+1)); fi
fi

echo
if (( errores )); then error "Terminado con $errores error(es)."; exit 1; fi
bien 'Terminado.'
