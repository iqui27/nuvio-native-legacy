#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
work=$(mktemp -d "$TMPDIR/nv-escala100.XXXXXX")
trap 'rm -rf "$work"' EXIT

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c) continue;; esac
  sources+=("$source")
done

if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -D_GNU_SOURCE"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl"
fi

if [ -n "${NUVIO_TEST_OBJS:-}" ]; then
  objs=("$NUVIO_TEST_OBJS"/*.o)
else
  mkdir -p "$work/objs"
  jobs=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
  printf "%s\0" "${sources[@]}" | xargs -0 -P "$jobs" -I{} bash -c '
    src="$1"; out="$2/objs/$(echo "$1" | tr "/." "__").o"; shift 2
    ${CC:-cc} -c "$src" -Isrc -O1 -g ${EXTRA_CFLAGS:-} "$@" -Wno-deprecated-declarations -Wno-macro-redefined -o "$out"
  ' _ {} "$work" "${cflags[@]}"
  objs=("$work/objs"/*.o)
fi

${CC:-cc} "${objs[@]}" tests/ajustes_escala_padrao_100.c -Isrc -o "$work/test" \
  -O1 -g ${EXTRA_CFLAGS:-} "${cflags[@]}" "${libs[@]}" -Wno-deprecated-declarations -Wno-macro-redefined

"$work/test"
for pair in "0 1" "43 1.15" "55 1" "65 1" "75 1" "77 1" "83 1" "85 1" "98 1"; do
  read -r inches factor <<< "$pair"
  "$work/test" --panel "$inches" "$factor"
done
for pair in "OLED83C4 1" "UN85CU7700GXZD 1" "55C9PLA 1" "TV-4K-2026 1"; do
  read -r model factor <<< "$pair"
  "$work/test" --model "$model" "$factor"
done
for caso in 0 1 2 3 4 5 6; do
  "$work/test" --troca "$caso"
done
"$work/test" --presets-rt
"$work/test" --padrao-duplo
echo "ajustes_escala_padrao_100.sh: PASS"
