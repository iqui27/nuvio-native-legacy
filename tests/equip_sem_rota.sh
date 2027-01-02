#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# O29: teste de canais sem rota de som (a ponte de saída ligada como no Android).
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c) continue;; esac
  sources+=("$source")
done
work="$(mktemp -d ${TMPDIR:-/tmp}/nuvio-eq-rota.XXXXXX)"
trap 'rm -rf "$work"' EXIT
binary="$work/teste"
# Um objeto por fonte (4 por vez): os prontos da suíte não têm NV_SOM_SAIDA_TESTE.
if [ "$(uname -s)" = Darwin ]; then
  flags="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined"
  libs="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL"
else
  flags="-DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  libs="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl"
fi
flags="$flags -DNV_SOM_SAIDA_TESTE -O1 -w -Isrc -Itests"
export flags work
printf '%s\n' "${sources[@]}" tests/equip_sem_rota.c |
  xargs -P 4 -I{} bash -c '${CC:-cc} $flags -c "$1" -o "$work/$(echo "$1" | tr / _).o"' _ {}
${CC:-cc} "$work"/*.o -o "$binary" $libs
"$binary"
