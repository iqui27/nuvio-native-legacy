#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

OUT="${1:-/home/ubuntu/nuvio-capturas-privado/fluxo11-lote1}"
mkdir -p "$OUT" "$OUT/motion"

SO=$(uname -s)
OBJ="${TMPDIR:-/tmp}/nuvio-f11-lote1-render-obj"
mkdir -p "$OBJ"

if [ "$SO" = Darwin ]; then
  INC="-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  LIBS="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL"
  PLT=""
else
  INC=$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  INC="-Isrc $INC"
  LIBS=$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  LIBS="$LIBS -ldl -pthread -lm"
  PLT="-DNV_LINUX_DESKTOP"
fi

FLAGS="$PLT -DAJUSTES_TESTE -DNV_SHOT_HOOKS -O1 -std=gnu11 -g -Wno-deprecated-declarations -w"
HDR=$(find src -type f \( -name "*.h" -o -name "*.inc" \) -newer "$OBJ/.stamp" 2>/dev/null | head -n1 || true)
[ -f "$OBJ/.stamp" ] || HDR=init

OBJS=""
PIDS=""
NJOBS=0
for src in src/*.c src/dts/*.c; do
  case "$src" in src/main.c|src/player.c) continue ;; esac
  o="$OBJ/$(echo "$src" | tr / _).o"
  OBJS="$OBJS $o"
  if [ ! -f "$o" ] || [ "$src" -nt "$o" ] || [ -n "$HDR" ]; then
    cc $FLAGS $INC -c "$src" -o "$o" &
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

BIN=$(mktemp "${TMPDIR:-/tmp}/nuvio-f11-lote1-render.XXXXXX")
DADOS=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f11-lote1-render-data.XXXXXX")
trap 'rm -rf "$BIN" "$DADOS"' EXIT

cc $PLT -DAJUSTES_TESTE -DNV_SHOT_HOOKS -O1 -std=gnu11 -g -Wall -Wextra -Werror -Wno-format-truncation \
  -Wno-deprecated-declarations $INC $OBJS tests/f11_lote1_render.c -o "$BIN" $LIBS

export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
export NUVIO_DADOS="$DADOS"
export NUVIO_TESTE_DIR="$DADOS"
export NUVIO_SHOT_VIDRO_FOSCO=1
export NUVIO_SHOT_VIDRO_QUALIDADE=2
if [ "$SO" != Darwin ] && [ -z "${DISPLAY:-}" ] && command -v xvfb-run >/dev/null 2>&1; then
  export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-x11}"
  xvfb-run -a -s "-screen 0 1920x1080x24" "$BIN" "$OUT"
else
  "$BIN" "$OUT"
fi

(
  cd "$OUT"
  rm -f SHA256SUMS.txt
  sha256sum after-f11-*.png motion/* > SHA256SUMS.txt
  sha256sum -c SHA256SUMS.txt
)
