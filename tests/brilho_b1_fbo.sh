#!/bin/bash
# Teste FBO GLES2 1920x1080 da otimizacao B1 (brilho do cartao em foco).
#   bash tests/brilho_b1_fbo.sh [pasta_png]
#   CC=clang SANITIZE=1 bash tests/brilho_b1_fbo.sh
set -euo pipefail
cd "$(dirname "$0")/.."

CC="${CC:-cc}"
OUT_DIR="${1:-${NUVIO_B1_OUT_DIR:-}}"
WORK=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-b1-fbo.XXXXXX")
trap 'rm -rf "$WORK"' EXIT

SAN_FLAGS=()
if [ "${SANITIZE:-0}" = 1 ]; then
  SAN_FLAGS=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
  export UBSAN_OPTIONS="${UBSAN_OPTIONS:-halt_on_error=1:print_stacktrace=1}"
fi

FLAGS=("${SAN_FLAGS[@]}" -O1 -g -Isrc -Wno-deprecated-declarations)
if [ "$(uname -s)" = Darwin ]; then
  FLAGS+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  LIBS=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  DEPS=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  read -r -a DEP_CFLAGS <<< "$(pkg-config --cflags "${DEPS[@]}")"
  read -r -a DEP_LIBS <<< "$(pkg-config --libs "${DEPS[@]}")"
  FLAGS+=(-DNV_LINUX_DESKTOP "${DEP_CFLAGS[@]}")
  LIBS=("${DEP_LIBS[@]}" -ldl -pthread -lm)
  export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"
  export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
fi

OBJDIR="$WORK/obj"
mkdir -p "$OBJDIR"
ls src/*.c src/dts/*.c | grep -v '/main\.c$' > "$WORK/fontes"
printf '%s\0' "${FLAGS[@]}" > "$WORK/flags"
MAX_JOBS="${NUVIO_SHOT_JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 8)}"
export CC OBJDIR
xargs -P "$MAX_JOBS" -I{} bash -c '
  f=(); while IFS= read -r -d "" x; do f+=("$x"); done < "$0"
  o="$OBJDIR/$(echo "{}" | tr / _).o"
  "$CC" "${f[@]}" -c "{}" -o "$o"' "$WORK/flags" < "$WORK/fontes"

"$CC" "${FLAGS[@]}" "$OBJDIR"/*.o tests/brilho_b1_fbo.c -o "$WORK/brilho_b1_fbo" "${LIBS[@]}"

if [ -n "$OUT_DIR" ]; then
  mkdir -p "$OUT_DIR"
fi

if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi
RUNNER=()
if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ]; then
  if command -v xvfb-run >/dev/null 2>&1; then
    RUNNER=(xvfb-run -a -s "-screen 0 1920x1080x24")
  else
    export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-offscreen}"
  fi
fi

if [ -n "$OUT_DIR" ]; then
  "${RUNNER[@]+"${RUNNER[@]}"}" "$WORK/brilho_b1_fbo" "$OUT_DIR"
else
  "${RUNNER[@]+"${RUNNER[@]}"}" "$WORK/brilho_b1_fbo"
fi
