#!/bin/bash
# Veu e folha do player sobre video: menos camadas, mesmo pixel. Janela GL.
#   bash tests/player_veu_clear.sh          NV_OBJ=<dir> guarda os objetos
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-veu-clear-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
obj="${NV_OBJ:-$tmp/obj}"; mkdir -p "$obj" "$tmp/dados"
flags="-O1 -w -Isrc"; runner=()
if [ "$(uname -s)" = Darwin ]; then
  flags+=" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=" -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm"
  runner=(xvfb-run -a -s "-screen 0 1920x1080x24")
fi
export flags obj
ls src/*.c src/dts/*.c tests/player_veu_clear.c | grep -v '^src/main.c$' | xargs -P "${J:-4}" -I{} bash -c \
  'o="$obj/$(echo {} | tr / _).o"; [ "$o" -nt {} ] || cc $flags -c {} -o "$o"'
cc "$obj"/*.o -o "$tmp/t" "${libs[@]}"
HOME="$tmp/dados" NUVIO_DADOS="$tmp/dados" ${runner[@]+"${runner[@]}"} "$tmp/t"
