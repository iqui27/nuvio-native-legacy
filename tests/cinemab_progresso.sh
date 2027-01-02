#!/bin/bash
# Cinema B: the Progress section without Trakt (tests/cinemab_progresso.c).
#
#   bash tests/cinemab_progresso.sh
set -eu
cd "$(dirname "$0")/.."
OBJ=${OBJ:-${TMPDIR:-/tmp}/nv21-obj-$(basename "$PWD")}
mkdir -p "$OBJ"
flags=(-O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined)
libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
if [[ $(uname) == Linux ]]; then
  deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  read -ra includes <<< "$(pkg-config --cflags "${deps[@]}")"
  read -ra libs <<< "$(pkg-config --libs "${deps[@]}")"
  flags+=("${includes[@]}")
  libs+=(-ldl -pthread -lm)
fi
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/detail.c) continue;; esac
  o="$OBJ/$(basename "$s" .c).o"
  objs+=("$o")
  if [[ "$s" == src/app.c && src/buscafala.inc -nt "$o" ]] || [ ! -f "$o" ] || [ "$s" -nt "$o" ] || [ -n "$(find src -name '*.h' -newer "$o" -print -quit)" ]; then
    cc "${flags[@]}" -c "$s" -o "$o"
  fi
done
cc "${flags[@]}" tests/cinemab_progresso.c "${objs[@]}" -o "$OBJ/cinemab_progresso" "${libs[@]}"
"$OBJ/cinemab_progresso"
