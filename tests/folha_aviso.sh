#!/bin/bash
# A folha com o aviso das regras (O27-7): frase inteira em cada apresentacao,
# sem nome na frente, e a linha do episodio de volta ao reabrir. PNGs em <dir>.
#   bash tests/folha_aviso.sh [dir]
set -eu
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nv-folha-aviso.XXXXXX")
trap 'rm -rf "$D"' EXIT
out="${1:-$D/png}"
mkdir -p "$out" "$D/data"
sources=()
for source in src/*.c src/dts/*.c; do
  [[ "$source" != src/main.c && "$source" != src/streams.c ]] && sources+=("$source")
done
if [ "$(uname -s)" = Darwin ]; then
  libs=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib
    -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
  run=()
else
  read -r -a libs <<< "$(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  libs+=(-std=gnu11 -DNV_LINUX_DESKTOP -Itests -lm -lpthread -ldl)
  run=(); [ -n "${DISPLAY:-}" ] || run=(xvfb-run -a)
fi
cc "${sources[@]}" tests/folha_aviso.c -Isrc -o "$D/test" -O1 -g -DNV_SHOT_HOOKS \
  "${libs[@]}" -Wno-deprecated-declarations -Wno-macro-redefined
for modo in player sala antiga classica; do
  for texto in 0 1; do
    NUVIO_DADOS="$D/data" NUVIO_TESTE_DIR="$D/data" ${run[@]+"${run[@]}"} "$D/test" "$out" "$modo" "$texto"
  done
done
