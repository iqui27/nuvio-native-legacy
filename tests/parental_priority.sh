#!/bin/bash
# Offline only; hidden local GL window, no device or remote-control input.
set -eu
cd "$(dirname "$0")/.."
SO=$(uname -s)
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-parental-priority.XXXXXX")
trap 'rm -rf "$work"' EXIT

SAN_FLAGS=""
if [ "${SANITIZE:-0}" = 1 ]; then
  SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
fi

if [ "$SO" = Darwin ]; then
  INC="-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  LIBS="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL"
  PLT=""
else
  INC="-Isrc $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  LIBS="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm"
  PLT="-DNV_LINUX_DESKTOP"
fi

OBJ="${TMPDIR:-/tmp}/nuvio-parental-priority-obj"
[ "${SANITIZE:-0}" = 1 ] && OBJ="${OBJ}-san"
mkdir -p "$OBJ"

OBJS=""
PIDS=""
NJOBS=0
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/player.c|src/plrilha.c) continue;; esac
  o="$OBJ/$(echo "$source" | tr / _).o"
  OBJS="$OBJS $o"
  if [ ! -f "$o" ] || [ "$source" -nt "$o" ]; then
    cc $SAN_FLAGS $PLT -DNV_SHOT_HOOKS -O1 -std=gnu11 -g -Wno-deprecated-declarations -Wno-macro-redefined -w \
      $INC -c "$source" -o "$o" &
    PIDS="$PIDS $!"
    NJOBS=$((NJOBS + 1))
    if [ "$NJOBS" -ge 8 ]; then
      for p in $PIDS; do wait "$p"; done
      PIDS=""
      NJOBS=0
    fi
  fi
done
for p in $PIDS; do wait "$p"; done

cc $SAN_FLAGS $PLT -DNV_SHOT_HOOKS $OBJS tests/parental_priority.c $INC -o "$work/test" \
  -O1 -std=gnu11 -g -Wno-deprecated-declarations -Wno-macro-redefined $LIBS
mkdir "$work/data"
export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
export NUVIO_DADOS="$work/data"
export NUVIO_TESTE_DIR="$work/data"
if [ "$SO" != Darwin ] && [ -z "${DISPLAY:-}" ] && command -v xvfb-run >/dev/null 2>&1; then
  export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-x11}"
  xvfb-run -a -s "-screen 0 1920x1080x24" "$work/test"
else
  "$work/test"
fi
