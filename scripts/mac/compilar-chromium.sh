#!/bin/bash
# Rumba · configura (si hace falta) y compila Rumba para Mac.
#
#   Desarrollo (por defecto): out/Default, con muchas bibliotecas pequeñas para enlazar rápido.
#   Distribución (--distribucion): out/Release, oficial y optimizada, para empaquetar en un .dmg
#   con scripts/mac/empaquetar.sh. La primera vez tarda varias horas.
#
# Se puede interrumpir con Ctrl+C y volver a lanzar: continúa donde lo dejó.
# El Mac no se duerme mientras compila (caffeinate).
#
# Uso: scripts/mac/compilar-chromium.sh [--distribucion] [--objetivo X] [--trabajos N]
set -uo pipefail
source "$(dirname "$0")/comun.sh"

distribucion=0; objetivo=''; trabajos=0
while (( $# )); do
  case "$1" in
    --distribucion) distribucion=1 ;;
    --objetivo) objetivo="$2"; shift ;;
    --trabajos) trabajos="$2"; shift ;;
    *) error "Opción desconocida: $1"; exit 2 ;;
  esac; shift
done

if (( distribucion )); then carpeta=Release; else carpeta=Default; fi
# En distribución, «chrome» y las herramientas de empaquetado y firma (Rumba Packaging).
[[ -n "$objetivo" ]] || { if (( distribucion )); then objetivo='chrome chrome/installer/mac'; else objetivo=chrome; fi; }
out="$SRC/out/$carpeta"

titulo 'Rumba · compilación para Mac'
[[ -d "$SRC/chrome" ]] || { error "No está el código en $SRC. Ejecuta antes descargar-chromium.sh."; exit 1; }

if [[ ! -f "$out/args.gn" ]]; then
  mkdir -p "$out"
  if (( distribucion )); then
    cat > "$out/args.gn" <<'ARGS'
# Compilación de distribución de Rumba para Mac (docs/compilar-chromium-mac.md)
is_official_build = true   # optimizada (ThinLTO), sin comprobaciones de depuración
chrome_pgo_phase = 0       # sin PGO: los perfiles de Google no están descargados (checkout_pgo_profiles)
symbol_level = 0           # sin símbolos de depuración
blink_symbol_level = 0
v8_symbol_level = 0
target_cpu = "arm64"       # Apple Silicon; para Intel, otra carpeta con target_cpu = "x64"

# Comportamiento de Rumba
disable_fieldtrial_testing_config = true   # sin experimentos de prueba de Google

# Vídeo con H.264 y AAC, y vídeo protegido (docs/codecs.md)
proprietary_codecs = true
ffmpeg_branding = "Chrome"
enable_widevine = true
ARGS
  else
    cat > "$out/args.gn" <<'ARGS'
# Compilación de desarrollo de Rumba para Mac
is_debug = false            # binario optimizado: el navegador va fluido al probarlo
is_component_build = true   # muchas bibliotecas pequeñas: enlazado mucho más rápido tras cada cambio
symbol_level = 0
blink_symbol_level = 0
v8_symbol_level = 0

# Comportamiento de Rumba
disable_fieldtrial_testing_config = true   # sin experimentos de prueba de Google

# Vídeo con H.264 y AAC, y vídeo protegido (docs/codecs.md)
proprietary_codecs = true
ffmpeg_branding = "Chrome"
enable_widevine = true

# Para compilar más rápido
optimize_webui = false
enable_webui_generate_code_cache = false
ARGS
  fi
  bien "Configuración creada: $out/args.gn"
else
  gris "Usando la configuración existente: $out/args.gn"
fi

"$(dirname "$0")/sincronizar-core.sh"
caffeinate -i -w $$ &
inicio=$SECONDS
cd "$SRC"

titulo "[1/2] gn gen out/$carpeta"
gn gen "out/$carpeta" || { error 'gn gen ha fallado (mira el mensaje de arriba).'; exit 1; }

titulo "[2/2] autoninja -C out/$carpeta $objetivo"
gris 'La primera vez tarda varias horas. Puedes parar con Ctrl+C y relanzar: sigue donde lo dejó.'
j=(); (( trabajos > 0 )) && j=(-j "$trabajos")
# shellcheck disable=SC2086  # $objetivo puede llevar varios objetivos separados por espacios
if ! NINJA_SUMMARIZE_BUILD=1 autoninja ${j[@]+"${j[@]}"} -C "out/$carpeta" $objetivo; then
  error "La compilación se detuvo ($(( (SECONDS-inicio)/60 )) min). Si fue por falta de memoria, relanza con --trabajos 8."
  exit 1
fi

echo
bien "Compilación terminada en $(( (SECONDS-inicio)/60 )) min."
if (( distribucion )); then
  bien "Siguiente paso: scripts/mac/empaquetar.sh (crea el .dmg)."
else
  bien 'Para abrirlo con un perfil de pruebas:'
  echo "  \"$out/Rumba.app/Contents/MacOS/Rumba\" --user-data-dir=\"$CR/perfil-rumba\""
fi
