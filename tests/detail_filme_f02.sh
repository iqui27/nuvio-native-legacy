#!/bin/bash
# F02 · ficha de FILME: ordem/chips, Ratings, More e ancora da 1a secao, mais
# o limpador de HTML dos comentarios e os logos de bancada sem borda vazia.
# Linux (pkg-config) ou macOS (Homebrew). SANITIZE=1 liga ASan+UBSan.
#   bash tests/detail_filme_f02.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nv-f02-filme.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc=${CC:-cc}
fl=(-O1 -g -Isrc -std=gnu11 -Wno-deprecated-declarations)
case "$("$cc" --version 2>/dev/null | head -n1)" in *clang*|*Clang*) fl+=(-Wno-macro-redefined) ;; esac
[ "${SANITIZE:-0}" = 1 ] && fl+=(-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
if [ "$(uname -s)" = Darwin ]; then
  fl+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a cf <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  read -r -a lf <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
  fl+=("${cf[@]}" -DNV_LINUX_DESKTOP)
  libs=("${lf[@]}" -lz -pthread -lm -ldl)
fi

"$cc" "${fl[@]}" tests/semhtml.c -o "$work/semhtml"
"$work/semhtml"
python3 tests/logos_sem_margem.py

objs=()
jobs=${F02_JOBS:-8}
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/detail.c) continue;; esac
  o="$work/$(echo "$s" | tr / _).o"
  objs+=("$o")
  "$cc" "${fl[@]}" -c "$s" -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge "$jobs" ]; do wait -n; done
done
while [ "$(jobs -rp | wc -l)" -gt 0 ]; do wait -n; done
"$cc" "${fl[@]}" tests/detail_filme_f02.c "${objs[@]}" -o "$work/detail_filme_f02" "${libs[@]}"
D="$work/dados"; mkdir -p "$D"
NUVIO_DADOS="$D" SDL_VIDEODRIVER=dummy "$work/detail_filme_f02"
