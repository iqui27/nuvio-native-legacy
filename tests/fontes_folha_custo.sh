#!/bin/bash
# Folha de Fontes parada: a chave completa e conferida poucas vezes por quadro, a
# linha guardada muda junto com a fonte e subir anda linha a linha.
# Com uma pasta como argumento, grava ali os quadros para comparar duas versoes.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fontes-custo.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-DNV_SHOT_HOOKS -Isrc -O1 -g -Wno-deprecated-declarations -Wno-macro-redefined)
if [[ "$(uname -s)" == Darwin ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=(-DNV_LINUX_DESKTOP -std=gnu11 -w $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf) ${EXTRA:-})
  libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf) -lz -lGLESv2 -pthread -lm -ldl)
fi
mkdir -p "$work/obj" "$work/dados"
for s in src/*.c src/dts/*.c; do [[ $s != src/main.c && $s != src/streams.c ]] && echo "$s"; done |
  xargs -P 8 -I{} sh -c 'cc "$@" -c {} -o "$0/$(echo {} | tr / _).o"' "$work/obj" "${flags[@]}"
cc "${flags[@]}" tests/fontes_folha_custo.c "$work/obj/"*.o -o "$work/test" "${libs[@]}"
NUVIO_DADOS="$work/dados" "$work/test" "$@"
