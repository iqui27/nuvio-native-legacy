#!/bin/bash
# Ver a cena: Farol e troca manual depois do salto. Ver tests/cinemab_fala_reabrir.c.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-cinemab-fala-reabrir.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS" "$work/obj"
fl=(-O1 -g -Isrc -DNV_SHOT_HOOKS -Wno-deprecated-declarations)
if [ "$(uname -s)" = Darwin ]; then
  fl+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
elif pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2 2>/dev/null; then
  read -r -a cf <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  read -r -a lf <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
  fl+=("${cf[@]}" -DNV_LINUX_DESKTOP)
  libs=("${lf[@]}" -lz -pthread -lm -ldl)
else
  echo "cinemab_fala_reabrir: SDL2 ausente" >&2
  exit 1
fi
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/app.c) continue ;; esac
  printf '%s\0' "$f"
done | OBJ="$work/obj" xargs -0 -P "$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)" -I{} \
  bash -c 'f=$1; shift; "${CC:-cc}" "$@" -c "$f" -o "$OBJ/$(echo "$f" | tr / _).o"' _ {} "${fl[@]}"
"${CC:-cc}" "${fl[@]}" tests/cinemab_fala_reabrir.c "$work"/obj/*.o -o "$work/teste" "${libs[@]}"
"$work/teste"
