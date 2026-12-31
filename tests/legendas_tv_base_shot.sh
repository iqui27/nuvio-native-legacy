#!/bin/bash
# Capturas 1920x1080 da escolha da faixa-base da traducao na TV (#1538/#1732).
# Janela GL escondida, fora da suite (*_shot.sh).
#   bash tests/legendas_tv_base_shot.sh <dir>
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do [ "$source" != src/main.c ] && sources+=("$source"); done
bin="${TMPDIR:-/tmp}/nuvio-legendas-tv-base-shot"
if [ "$(uname -s)" = Darwin ]; then
  cc -DNV_SHOT_HOOKS "${sources[@]}" tests/legendas_tv_base_shot.c -Isrc -o "$bin" \
    -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
    -Wl,-wrap,farolsinal_recomendar -Wl,-wrap,ialegenda_servico_disponivel \
    -Wno-deprecated-declarations -Wno-macro-redefined
else
  read -r -a nvsdl <<< "$(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf)"
  cc -DNV_SHOT_HOOKS -DNV_LINUX_DESKTOP -DNV_TRAKT_CLIENT_ID='"chave-de-teste"' "${sources[@]}" tests/legendas_tv_base_shot.c -Isrc -o "$bin" \
    -O1 -g "${nvsdl[@]}" -lz -lGLESv2 -lm -ldl -lpthread \
    -Wl,--wrap=farolsinal_recomendar -Wl,--wrap=ialegenda_servico_disponivel \
    -Wno-deprecated-declarations -Wno-macro-redefined
fi
D=$(mktemp -d); trap 'rm -rf "$D" "$bin"' EXIT
mkdir -p "$1"
NUVIO_DADOS="$D" NUVIO_TESTE_DIR="$D" "$bin" "$1"
