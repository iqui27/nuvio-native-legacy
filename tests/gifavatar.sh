#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
work=$(mktemp -d "$TMPDIR/nuvio-gifavatar.XXXXXX")
trap 'rm -rf "$work"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/perfilsel.c|src/menu.c|src/gif.c) continue;; esac
  sources+=("$source")
done
flags=(-Isrc -O1 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2
       -Wno-deprecated-declarations -Wno-macro-redefined)
# Use the native TV worker. Android disables animation without /proc/meminfo
# on the macOS test host. Exercise real multi-frame GIFs of both aspect ratios.
if [[ -z "${NUVIO_GIF621_DIR:-}" ]]; then
  export NUVIO_GIF621_DIR="$work"
  for shape in a1-500x207 a2-280x498; do
    ffmpeg -nostdin -v error -f lavfi -i "testsrc=size=${shape#*-}:rate=10:duration=0.6" \
      -filter_complex 'split[m][p];[p]palettegen=reserve_transparent=0[pal];[m][pal]paletteuse' \
      -loop 0 -y "$work/$shape.gif"
  done
fi
cc "${flags[@]}" -DNV_TPK -c src/gif.c -o "$work/gif.o"
cc "${flags[@]}" -DNV_PERFILSEL_TEST "${sources[@]}" tests/gifavatar.c tests/gifavatar_menu.c "$work/gif.o" \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -o "$work/test"
export NUVIO_GIFAVATAR_PNG_DIR="${NUVIO_GIFAVATAR_PNG_DIR:-$work/prints}"
mkdir -p "$work/data" "$NUVIO_GIFAVATAR_PNG_DIR"
set +e
NUVIO_DADOS="$work/data" NUVIO_TESTE_DIR="$work/data" "$work/test" "${1:-after}"
rc=$?
set -e
if [[ "$rc" -ne 0 ]]; then exit "$rc"; fi
for shape in wide tall; do
  sips -s format png "$NUVIO_GIFAVATAR_PNG_DIR/${1:-after}-$shape.bmp" \
    --out "$NUVIO_GIFAVATAR_PNG_DIR/${1:-after}-$shape.png" >/dev/null
  rm "$NUVIO_GIFAVATAR_PNG_DIR/${1:-after}-$shape.bmp"
done
exit "$rc"
