#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Three islands (2.1), review P1s: portrait section rail, utility-route pointer
# targets, scrolling utility lists and the parental chooser without inspector.
# Hidden GL window (real draw registers the targets), touch build, no network.
#   bash tests/ajustes_tri_p1.sh [--baseline <commit>] [png-dir]
# --baseline builds this test against src/ of that commit (proof it failed before).
set -eu
cd "$(dirname "$0")/.."
NUVIO_DADOS="$(mktemp -d ${TMPDIR:-/tmp}/nuvio-ajustes-tri-p1.XXXXXX)"
export NUVIO_DADOS
trap 'rm -rf "$NUVIO_DADOS"' EXIT
source_root="$PWD"
test_flags=()
if [ "${1:-}" = --baseline ]; then
  git archive "$2" src | tar -x -C "$NUVIO_DADOS"
  source_root="$NUVIO_DADOS"
  if ! grep -q 'static DebTesteSlot debTesteSlot' "$source_root/src/ajustes.c"; then
    test_flags+=(-DAJUSTES_TESTE_DEBRID_LEGADO)
  fi
  shift 2
fi
sources=()
for source in "$source_root"/src/*.c "$source_root"/src/dts/*.c; do
  case "$source" in */main.c|*/ajustes.c) continue;; esac
  sources+=("$source")
done
binary="$NUVIO_DADOS/teste"
if [ "${1:-}" = --palco ]; then
  if [ "$#" -gt 1 ]; then mkdir -p "$2"; fi
elif [ "$#" -gt 0 ]; then mkdir -p "$1"; fi
sed "s#../src/ajustes.c#$source_root/src/ajustes.c#" tests/ajustes_tri_p1.c > "$NUVIO_DADOS/ajustes_tri_p1.c"
if [ "$(uname -s)" = Darwin ]; then
  cc "${sources[@]}" "$NUVIO_DADOS/ajustes_tri_p1.c" -DNV_TOUCH_UI -DAJUSTES_TESTE "${test_flags[@]}" -I"$source_root/src" -Itests -o "$binary" \
    -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
    -Wno-deprecated-declarations -Wno-macro-redefined
else
  cflags=$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  libs=$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  objs=("${sources[@]}")
  if [ -n "${NUVIO_TEST_OBJS:-}" ]; then objs=("$NUVIO_TEST_OBJS"/*.o); fi
  ${CC:-gcc} "${objs[@]}" "$NUVIO_DADOS/ajustes_tri_p1.c" -DNV_TOUCH_UI -DAJUSTES_TESTE "${test_flags[@]}" -D_GNU_SOURCE -I"$source_root/src" -Itests -o "$binary" \
    -O1 -g $cflags $libs -lm -lpthread -ldl
fi
"$binary" "$@"
