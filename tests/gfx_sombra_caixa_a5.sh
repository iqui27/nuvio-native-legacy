#!/usr/bin/env bash
set -euo pipefail

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

OUT="${1:-}"
CC_BIN="${CC:-cc}"
SAN="${SANITIZE:-0}"
SO=$(uname -s)

SAN_FLAGS=""
case "$SAN" in
  0) ;;
  1)
    SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all"
    export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
    export UBSAN_OPTIONS="${UBSAN_OPTIONS:-print_stacktrace=1:halt_on_error=1}"
    ;;
  *)
    echo "SANITIZE invalido: $SAN" >&2
    exit 1
    ;;
esac

if [ "$SO" = Darwin ]; then
  INC="-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  LIBS="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL -Wl,-dead_strip"
  PLT=""
else
  INC="-Isrc $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  LIBS="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -Wl,--gc-sections -ldl -pthread -lm"
  PLT="-DNV_LINUX_DESKTOP"
fi

WORK=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-a5-test.XXXXXX")
DADOS="$WORK/dados"
OBJ="$WORK/obj"
mkdir -p "$DADOS" "$OBJ"
trap 'rm -rf "$WORK" /tmp/nuvio-opt-off' EXIT

FLAGS="$PLT -O1 -std=gnu11 -g $SAN_FLAGS -ffunction-sections -fdata-sections -Wno-deprecated-declarations -w"
MODS=(src/gfx.c src/homem6.c src/text.c src/bidi.c src/idioma.c src/dobra.c)
OBJS=()
for src in "${MODS[@]}"; do
  obj="$OBJ/$(echo "$src" | tr / _).o"
  OBJS+=("$obj")
  $CC_BIN $FLAGS $INC -c "$src" -o "$obj"
done

BIN="$WORK/gfx_sombra_caixa_a5"
$CC_BIN $PLT -O1 -std=gnu11 -g $SAN_FLAGS -ffunction-sections -fdata-sections   -Wall -Wextra -Werror -Wno-deprecated-declarations   $INC "${OBJS[@]}" tests/gfx_sombra_caixa_a5.c -o "$BIN" $LIBS

export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
export NUVIO_DADOS="$DADOS"
export NUVIO_TESTE_DIR="$DADOS"
export NUVIO_SHOT_VIDRO_FOSCO=1
export NUVIO_SHOT_VIDRO_QUALIDADE=2

if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi
if [ "$SO" != Darwin ] && [ -z "${DISPLAY:-}" ] && command -v xvfb-run >/dev/null 2>&1; then
  xvfb-run -a -s "-screen 0 1920x1080x24" "$BIN" "$OUT"
else
  "$BIN" "$OUT"
fi
