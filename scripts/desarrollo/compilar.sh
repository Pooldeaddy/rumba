#!/bin/bash
# Compilación de desarrollo en Windows (Git Bash): copia core/ y compila out\Default.
# Uso: scripts/desarrollo/compilar.sh [objetivo]   (por defecto, chrome)
# Solo escribe «OK» o los errores; el registro completo queda en
# chromium/src/out/Default/rumba-build.log.
cd "$(dirname "$0")/../.." || exit 1
RAIZ=$PWD
SALIDA=chromium/src/out/Default
REGISTRO=$RAIZ/$SALIDA/rumba-build.log
# robocopy conserva la fecha: lo editado durante la compilación anterior quedaría
# más viejo que su .obj y no se recompilaría. Se le pone la fecha de ahora.
SELLO=$SALIDA/rumba-inicio.sello
[ -f "$SELLO" ] && find core -type f -newer "$SELLO" -not -path '*/__pycache__/*' -exec touch {} +
touch "$SELLO"
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/windows/sincronizar-core.ps1 > /dev/null || {
  echo "No se pudo copiar core/"; exit 1; }
cd chromium/src || exit 1
export PATH="$RAIZ/depot_tools:$PATH" DEPOT_TOOLS_WIN_TOOLCHAIN=0
if cmd //c "autoninja.bat -k 0 -C out\\Default ${*:-chrome}" > "$REGISTRO" 2>&1; then
  echo OK
else
  tr '\r' '\n' < "$REGISTRO" | grep -a -A3 'error:\|error C\|FAILED\|ERROR' | cut -c1-300 | head -60
  echo "Ha fallado; registro: $SALIDA/rumba-build.log"
  exit 1
fi
