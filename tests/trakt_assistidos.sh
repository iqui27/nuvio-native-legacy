#!/usr/bin/env bash
# IBM Linux. Exercita o importador e a grade real com transporte sintético.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-trakt-assistidos.XXXXXX")
trap 'rm -rf "$dir"' EXIT
sources=()
for arquivo in src/*.c src/dts/*.c; do
  case "$arquivo" in src/main.c|src/trakt.c|src/biblioteca.c) ;; *) sources+=("$arquivo");; esac
done
if [[ "$OSTYPE" == darwin* ]]; then
  # Sem AppKit no ensaio de modelo: desktop_native.h fornece os stubs. O shim
  # do transporte está no próprio fonte porque o ld do macOS não tem --wrap.
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
  ui=(-DNV_LINUX_DESKTOP)
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  ui=(-DNV_LINUX_DESKTOP -DNV_DESKTOP_UI -DNV_DESKTOP_RELEASE)
fi
cc -std=gnu11 -O1 "${ui[@]}" -DNV_TOUCH_UI \
  -Isrc "${cflags[@]}" tests/trakt_assistidos.c "${sources[@]}" \
  "${libs[@]}" -ldl -pthread -lm -o "$dir/teste"
mkdir "$dir/dados"
NUVIO_DADOS="$dir/dados" "$dir/teste"
