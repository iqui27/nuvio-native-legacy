#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
work=$(mktemp -d "$TMPDIR/nv-tpk-interface.XXXXXX")
trap 'rm -rf "$work"' EXIT

# SEM_TPK=1: o mesmo ajuste nas outras TVs (LG, Android).
tpk=(-DNV_TPK); [ "${SEM_TPK:-}" = 1 ] && tpk=(-UNV_TPK)

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c) continue;; esac
  sources+=("$source")
done

if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 "${tpk[@]}")
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -D_GNU_SOURCE ${tpk[*]}"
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

${CC:-cc} "${objs[@]}" tests/ajustes_tpk_interface.c -Isrc -o "$work/test" \
  -O1 -g ${EXTRA_CFLAGS:-} "${cflags[@]}" "${libs[@]}" -Wno-deprecated-declarations -Wno-macro-redefined

"$work/test" 43 1.15
"$work/test" 65 1
"$work/test" 0 1
echo "ajustes_tpk_interface.sh: PASS"
