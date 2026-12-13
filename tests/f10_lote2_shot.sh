#!/usr/bin/env bash
# Linux, SDL/GLES2. Ex.: tests/f10_lote2_shot.sh /tmp/f10 /caminho/fundos --pose 12
# Copie componentes2.lib-assets-2/f01/severance-hero.jpg para FUNDOS.
# Só P-12 usa os dois P3-pausa-sem-ilha-pt-* do F11, dispensando o JPEG.
set -euo pipefail
if (( $# < 2 || $# > 4 )); then
  echo "Uso: $0 SAIDA FUNDOS [--pose 1..23 | --motion [M1b|M1c|M2|M6|M7|M8|M9-M11|M10]]" >&2
  exit 2
fi
if [[ ${3:-} == --motion ]]; then command -v ffmpeg >/dev/null; fi
if [[ ${3:-} != --pose || ${4:-} != 12 ]]; then
  if [[ ! -r $2/severance-hero.jpg ]]; then
    echo "Falta a arte de componentes2.lib-assets-2/f01 em $2/severance-hero.jpg" >&2
    exit 1
  fi
fi
mkdir -p -- "$1"
saida=$(realpath "$1")
fundos=$(realpath "$2")
shift 2
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f10-l2.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS" "$work/obj"

flags=(-std=gnu11 -O1 -g -Isrc -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO -DNV_SHOT_HOOKS -DNV_LINUX_DESKTOP
       -Wall -Wextra -Wno-deprecated-declarations -Wno-unused-parameter -Wno-format-truncation)
read -r -a cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
# O harness fornece main e inclui juntos.c para controlar o motor sintético.
for fonte in src/*.c src/dts/*.c; do
  case "$fonte" in src/main.c|src/juntos.c) continue ;; esac
  printf '%s\0' "$fonte"
done | xargs -0 -n1 -P "${NUVIO_SHOT_JOBS:-4}" bash -c '
  destino=$1
  shift
  fonte=${!#}
  "$@" -c -o "$destino/${fonte//\//_}.o"
' compilar "$work/obj" "${CC:-cc}" "${flags[@]}" "${cflags[@]}"
"${CC:-cc}" "${flags[@]}" "${cflags[@]}" tests/f10_lote2_shot.c "$work/obj"/*.o \
  -o "$work/f10-shot" "${libs[@]}" -lz -pthread -lm -ldl

if [[ ${SDL_VIDEODRIVER:-} == dummy ]]; then unset SDL_VIDEODRIVER; fi
runner=()
if [[ -z ${DISPLAY:-} ]]; then runner=(xvfb-run -a -s '-screen 0 1920x1080x24'); fi
"${runner[@]}" "$work/f10-shot" "$saida" "$fundos" "$@"
