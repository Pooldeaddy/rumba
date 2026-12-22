#!/bin/bash
# Rumba · copia core/ en chromium/src/rumba para que Chromium lo compile como //rumba.
# Edita siempre en core/, nunca en src/rumba, porque se sobrescribe. Solo copia lo que cambia.
set -euo pipefail
source "$(dirname "$0")/comun.sh"

[[ -L "$SRC/rumba" ]] && rm "$SRC/rumba"   # versiones con enlace: se quita solo el enlace
mkdir -p "$SRC/rumba"
# rsync conserva la fecha: lo editado durante la compilación anterior quedaría más viejo que su
# .o y no se recompilaría. Se le pone la fecha de ahora.
sello="$CR/rumba-core.sello"
[[ -f "$sello" ]] && find "$CORE" -type f -newer "$sello" -not -path '*/__pycache__/*' -exec touch {} +
touch "$sello"
cambios=$(rsync -a --delete --exclude __pycache__ --itemize-changes "$CORE/" "$SRC/rumba/" | wc -l | tr -d ' ')
if (( cambios )); then echo '  >>  core/ -> src/rumba (actualizado)'; else echo '  >>  core/ -> src/rumba (sin cambios)'; fi

# Que git no vea src/rumba como cambios de Chromium.
exclude="$SRC/.git/info/exclude"
if [[ -f "$exclude" ]] && ! grep -qx '/rumba' "$exclude"; then echo '/rumba' >> "$exclude"; fi
