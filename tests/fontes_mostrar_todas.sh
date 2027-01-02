#!/bin/bash
# "Mostrar todas" revela as fontes que os filtros gravados esconderam. Ver o .c.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-mostrar-todas.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/obj" "$work/dados"
flags=(-Isrc -O1 -g -Wno-deprecated-declarations -Wno-macro-redefined)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  flags+=(-DNV_LINUX_DESKTOP "${sdk[@]}")
  libs+=(-lz -lGLESv2 -pthread -lm -ldl)
fi
export NV_OBJ="${NV_OBJDIR:-$work/obj}"
mkdir -p "$NV_OBJ"
for source in src/*.c src/dts/*.c; do
  [[ "$source" == src/main.c || "$source" == src/streams.c ]] && continue
  [[ "$NV_OBJ/$(basename "$source").o" -nt "$source" ]] || printf '%s\n' "$source"
done | xargs -P "${JOBS:-8}" -I{} sh -c 'cc "$@" -c "$0" -o "$NV_OBJ/$(basename "$0").o"' '{}' "${flags[@]}"
cc "${flags[@]}" tests/fontes_mostrar_todas.c "$NV_OBJ"/*.o -o "$work/test" "${libs[@]}"
NUVIO_DADOS="$work/dados" "$work/test"
