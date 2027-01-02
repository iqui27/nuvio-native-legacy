#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $(uname -s) != Darwin ]] && ! pkg-config --exists sdl2 &&
   [[ -z ${NUVIO_SEM_DOCKER:-} ]]; then
  exec docker run --rm -v "$PWD":/work -w /work --user "$(id -u):$(id -g)" \
    -e NUVIO_SEM_DOCKER=1 nuvio-build:2.1 bash tests/entrada_texto.sh
fi
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-entrada-texto.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
if [[ $(uname -s) == Darwin ]]; then
  sdl=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2)
else
  read -r -a sdl <<< "$(pkg-config --cflags --libs sdl2)"
fi
cc -O1 -Wall -Wextra -DNV_TEXTO_SDL_TESTE \
  tests/entrada_texto.c src/entrada_texto.c "${sdl[@]}" -pthread -o "$tmp/t"
"$tmp/t" | grep -v '^\[texto\]'
