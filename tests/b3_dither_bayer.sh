#!/bin/bash
# B3: FBO GLES2 1920x1080 verification of mediump Bayer 4x4 dither vs highp
# Jimenez on GFX_VINHETA and GFX_GRAD4, plus runtime toggle (NUVIO_OPT_OFF /
# /tmp/nuvio-opt-off). Supports SANITIZE=0 and CC=clang SANITIZE=1.
set -euo pipefail
cd "$(dirname "$0")/.."

CC="${CC:-cc}"
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-b3-dither.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/obj"

sources=(tests/b3_dither_bayer.c)
for source in src/*.c src/dts/*.c; do
  [ "$source" != src/main.c ] && sources+=("$source")
done

flags=(-O1 -g -Isrc -Wno-deprecated-declarations)
if "$CC" --version 2>&1 | grep -qi clang; then
  flags+=(-Wno-macro-redefined)
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
  export UBSAN_OPTIONS="${UBSAN_OPTIONS:-halt_on_error=1:print_stacktrace=1}"
fi

if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL -lm)
  runner=()
  jobs="${JOBS:-$(sysctl -n hw.ncpu 2>/dev/null || echo 4)}"
else
  DEPS=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  read -r -a DEP_CFLAGS <<< "$(pkg-config --cflags "${DEPS[@]}")"
  read -r -a DEP_LIBS <<< "$(pkg-config --libs "${DEPS[@]}")"
  flags+=(-DNV_LINUX_DESKTOP "${DEP_CFLAGS[@]}")
  libs=("${DEP_LIBS[@]}" -ldl -pthread -lm)
  if [ -z "${DISPLAY:-}" ] && command -v xvfb-run >/dev/null 2>&1; then
    runner=(xvfb-run -a -s "-screen 0 1920x1080x24")
  else
    runner=()
  fi
  jobs="${JOBS:-$(nproc 2>/dev/null || echo 4)}"
fi

# Compile test file first so test-side compile errors surface immediately.
"$CC" -c tests/b3_dither_bayer.c -o "$work/obj/tests__b3_dither_bayer.c.o" "${flags[@]}"

# Build remaining translation units in parallel.
printf "%s\0" "${sources[@]:1}" | xargs -0 -n 1 -P "$jobs" bash -c '
  set -euo pipefail
  cc="$1"; work="$2"; shift 2
  src="${@: -1}"
  n=$(( $# - 1 ))
  obj="$work/obj/${src//\//__}.o"
  exec "$cc" -c "$src" -o "$obj" "${@:1:$n}"
' _ "$CC" "$work" "${flags[@]}"

objs=()
for src in "${sources[@]}"; do
  objs+=("$work/obj/${src//\//__}.o")
done

"$CC" "${objs[@]}" -o "$work/test" "${flags[@]}" "${libs[@]}"

export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
if [ "$(uname -s)" != Darwin ] && [ "${SDL_VIDEODRIVER:-}" = dummy -o -z "${SDL_VIDEODRIVER:-}" ]; then
  export SDL_VIDEODRIVER=x11
fi
"${runner[@]}" "$work/test" 2>&1 |
  grep -vE "^\[(tex|arte|cat|desc|home|txt|corviva|ajustes|dados|perfil|badges)[a-z-]*\]"
exit "${PIPESTATUS[0]}"
