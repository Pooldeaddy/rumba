#!/usr/bin/env bash
# Construye la web y la deja en la rama «web-publicada», que solo lleva la web ya
# hecha: Plesk la despliega con su extensión de Git (docs/web.md).
# No toca la rama en la que estás ni sus archivos. Solo sube con --subir.
#
#   bash web/publicar.sh           # construye y crea el commit
#   bash web/publicar.sh --subir   # además, lo sube a GitHub
set -euo pipefail
cd "$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
rama=web-publicada
py=python; command -v python >/dev/null || py=python3
"$py" -X utf8 web/construir.py

git fetch -q origin "+refs/heads/$rama:refs/remotes/origin/$rama" 2>/dev/null || true
padre=$(git rev-parse -q --verify "refs/remotes/origin/$rama" || git rev-parse -q --verify "refs/heads/$rama" || true)
indice=$(git rev-parse --absolute-git-dir)/indice-web
rm -f "$indice"
GIT_INDEX_FILE="$indice" git --work-tree=web/publicar add -A -f .
arbol=$(GIT_INDEX_FILE="$indice" git write-tree)
rm -f "$indice"

if [ -n "$padre" ] && [ "$(git rev-parse "$padre^{tree}")" = "$arbol" ]; then
  echo "La web no ha cambiado."
  git update-ref "refs/heads/$rama" "$padre"
else
  commit=$(git commit-tree "$arbol" ${padre:+-p "$padre"} -m "Web construida desde $(git rev-parse --short HEAD)")
  git update-ref "refs/heads/$rama" "$commit"
  echo "Rama $rama: $(git rev-parse --short "$commit")"
fi
if [ "${1:-}" = "--subir" ]; then git push origin "$rama"; fi
