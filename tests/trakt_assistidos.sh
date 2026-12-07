#!/usr/bin/env bash
# IBM Linux. Exercita o importador e a grade real com transporte sintético.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-trakt-assistidos.XXXXXX")
trap 'rm -rf "$dir"' EXIT
read -r -a cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
sources=()
for arquivo in src/*.c src/dts/*.c; do
  case "$arquivo" in src/main.c|src/trakt.c|src/biblioteca.c) ;; *) sources+=("$arquivo");; esac
done
cc -std=gnu11 -O1 -DNV_LINUX_DESKTOP -DNV_DESKTOP_UI -DNV_DESKTOP_RELEASE -DNV_TOUCH_UI \
  -Isrc "${cflags[@]}" tests/trakt_assistidos.c "${sources[@]}" \
  -Wl,--wrap=rede_baixar_st_retry "${libs[@]}" -ldl -pthread -lm -o "$dir/teste"
mkdir "$dir/dados"
NUVIO_DADOS="$dir/dados" "$dir/teste"
