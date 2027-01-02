#!/bin/bash
# Prova FBO GLES2 1920x1080 da otimizacao A2 (gfx_degrade em sub-retangulo):
#   SANITIZE=0 bash tests/homem6_a2_veus_subrect.sh
#   CC=clang SANITIZE=1 bash tests/homem6_a2_veus_subrect.sh
#   bash tests/homem6_a2_veus_subrect.sh --capturas <dir>
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO_ROOT"

CC_BIN="${CC:-cc}"
SAN="${SANITIZE:-0}"
CAP_DIR=""
ARGS=("$@")
for ((idx = 0; idx < ${#ARGS[@]}; idx++)); do
  if [ "${ARGS[$idx]}" = "--capturas" ] && [ $((idx + 1)) -lt ${#ARGS[@]} ]; then
    CAP_DIR="${ARGS[$((idx + 1))]}"
  fi
done

if [ -z "${NV_IN_DOCKER:-}" ] && [ ! -f /.dockerenv ] && command -v docker >/dev/null 2>&1; then
  MOUNTS=(-v "$REPO_ROOT:$REPO_ROOT")
  if [ -n "$CAP_DIR" ]; then
    mkdir -p "$CAP_DIR"
    CAP_ABS="$(cd "$CAP_DIR" && pwd)"
    case "$CAP_ABS" in
      "$REPO_ROOT"*) ;;
      *) MOUNTS+=(-v "$CAP_ABS:$CAP_ABS") ;;
    esac
  fi
  exec docker run --rm --network none \
    -u "$(id -u):$(id -g)" \
    -e NV_IN_DOCKER=1 \
    -e CC="$CC_BIN" \
    -e SANITIZE="$SAN" \
    -e LIBGL_ALWAYS_SOFTWARE=1 \
    -e HOME=/tmp \
    "${MOUNTS[@]}" \
    -w "$REPO_ROOT" \
    nuvio-build:2.1 \
    bash "$REPO_ROOT/tests/homem6_a2_veus_subrect.sh" "$@"
fi

if [ -z "${DISPLAY:-}" ] && [ "$(uname -s)" != "Darwin" ] && command -v xvfb-run >/dev/null 2>&1; then
  xvfb-run -a -s "-screen 0 1920x1080x24" bash "$REPO_ROOT/tests/homem6_a2_veus_subrect.sh" "$@"
  exit $?
fi

if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi

build="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-a2-build.XXXXXX")"
dados="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-a2-dados.XXXXXX")"
cleanup() { rm -rf "$build" "$dados"; }
trap cleanup EXIT

sources=()
for source in src/*.c src/dts/*.c; do
  [ "$source" = "src/main.c" ] && continue
  sources+=("$source")
done
sources+=(tests/homem6_a2_veus_subrect.c)

flags=(-O1 -g -Isrc -Wno-deprecated-declarations -Wno-macro-redefined)
if [ "$SAN" = "1" ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

case "$(uname -s)" in
  Darwin)
    incs=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
    libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
    defs=()
    ;;
  *)
    incs=($(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib))
    libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl)
    defs=(-DNV_LINUX_DESKTOP)
    ;;
esac

jobs="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"
if ! printf '%s\n' "${sources[@]}" | xargs -P "$jobs" -I{} sh -c \
    'ccbin="$1"; o="$2/$(echo "$3" | tr / _).o"; shift 3; "$ccbin" -c "$0" -o "$o" "$@"' {} "$CC_BIN" "$build" {} \
    "${flags[@]}" "${incs[@]}" ${defs[@]+"${defs[@]}"} \
    >"$build/build.log" 2>&1 ||
   ! "$CC_BIN" "$build"/*.o -o "$build/teste" "${flags[@]}" "${libs[@]}" >>"$build/build.log" 2>&1; then
  cat "$build/build.log" >&2
  exit 1
fi

if [ "$SAN" = "1" ]; then
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
  export UBSAN_OPTIONS="${UBSAN_OPTIONS:-print_stacktrace=1:halt_on_error=1}"
fi

NUVIO_DADOS="$dados" "$build/teste" "$@"
