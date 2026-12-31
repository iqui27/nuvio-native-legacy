#!/bin/bash
# Arte com perfil ICC em sRGB (tests/arte_icc.c) e fuzz do leitor de perfil com
# ASan/UBSan (tests/coricc_fuzz.c, que nao liga a SDL: no Mac ela abre um alerta
# modal quando o binario tem ASan).
set -eu
cd "$(dirname "$0")/.."
dir="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-arte-icc.XXXXXX")"
trap 'rm -rf "$dir"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  inc=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -ljpeg -lz -framework OpenGL)
else
  inc=(-DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib))
  libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ljpeg -ldl -pthread -lm)
fi
cc -std=gnu11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all \
  -Isrc "${inc[@]}" tests/coricc_fuzz.c -lz -lm -o "$dir/fuzz"
"$dir/fuzz"
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/tex_cache.c) continue;; esac
  sources+=("$source")
done
cc -O1 -g "${sources[@]}" tests/arte_icc.c -Isrc "${inc[@]}" "${libs[@]}" \
  -Wno-deprecated-declarations -Wno-macro-redefined -o "$dir/arte"
TMPDIR="$dir" "$dir/arte"
