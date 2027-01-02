#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

CC="${CC:-cc}"
: "${F09_C4_ASSETS:?Indique a pasta com os cartazes e fundos F08/F04}"
: "${F09_C4_STAGE:?Indique o diretorio de saida dos PNGs}"
SO=$(uname -s)
OBJ="${TMPDIR:-/tmp}/nuvio-f09-c4-render-obj"
if [ "${SANITIZE:-0}" = 1 ]; then
  OBJ="${OBJ}-san"
  SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
  export UBSAN_OPTIONS="${UBSAN_OPTIONS:-halt_on_error=1:print_stacktrace=1}"
else
  SAN_FLAGS=""
fi
mkdir -p "$OBJ"

if [ "$SO" = Darwin ]; then
  INC="-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  LIBS="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL"
  PLT="-DNV_TOUCH_UI"
  export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-cocoa}"
else
  INC=$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  INC="-Isrc $INC"
  LIBS=$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  LIBS="$LIBS -ldl -pthread -lm"
  PLT="-DNV_LINUX_DESKTOP"
fi

FLAGS="$SAN_FLAGS $PLT -std=gnu11 -DAJUSTES_TESTE -O1 -Wno-deprecated-declarations -w"
HDR=$(find src -type f \( -name "*.h" -o -name "*.inc" \) -newer "$OBJ/.stamp" 2>/dev/null | head -n1 || true)
[ -f "$OBJ/.stamp" ] || HDR=init

OBJS=""
PIDS=""
NJOBS=0
for src in src/*.c src/dts/*.c; do
  case "$src" in src/main.c|src/ajustes.c|src/salaui.c) continue ;; esac
  o="$OBJ/$(echo "$src" | tr / _).o"
  OBJS="$OBJS $o"
  if [ ! -f "$o" ] || [ "$src" -nt "$o" ] || [ -n "$HDR" ]; then
    "$CC" $FLAGS $INC -c "$src" -o "$o" &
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
touch "$OBJ/.stamp"

BIN=$(mktemp "${TMPDIR:-/tmp}/nuvio-f09-c4-render.XXXXXX")
trap 'rm -f "$BIN"' EXIT
"$CC" $FLAGS $INC $OBJS tests/f09_c4_render.c -o "$BIN" $LIBS

STAGE="${F09_C4_STAGE:-}"
export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"
export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-x11}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
if [ -n "$STAGE" ]; then mkdir -p "$STAGE"; fi
if command -v xvfb-run >/dev/null 2>&1 && [ -z "${DISPLAY:-}" ]; then
  xvfb-run -a -s "-screen 0 1920x1080x24" "$BIN"
else
  "$BIN"
fi
