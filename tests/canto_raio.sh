#!/bin/bash
# Canto em pixels das peças em retrato: o shader mede o raio pela altura.
#
# Uso:
#   SANITIZE=0 bash tests/canto_raio.sh [saida_png_dir]
#   CC=clang SANITIZE=1 bash tests/canto_raio.sh [saida_png_dir]
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO_ROOT"

SAIDA="${1:-}"
SAN="${SANITIZE:-0}"
COMPILER="${CC:-cc}"

if [ -z "${NV_IN_DOCKER:-}" ] && [ ! -f /.dockerenv ] && command -v docker >/dev/null 2>&1 && docker image inspect nuvio-build:2.1 >/dev/null 2>&1; then
  MOUNTS=(-v "$REPO_ROOT:$REPO_ROOT")
  SAIDA_ARG=""
  if [ -n "$SAIDA" ]; then
    mkdir -p "$SAIDA"
    SAIDA_ARG="$(cd "$SAIDA" && pwd)"
    case "$SAIDA_ARG" in
      "$REPO_ROOT"*) ;;
      *) MOUNTS+=(-v "$SAIDA_ARG:$SAIDA_ARG") ;;
    esac
  fi
  exec docker run --rm --network none \
    -u "$(id -u):$(id -g)" \
    -e NV_IN_DOCKER=1 \
    -e NV_TEST_OPT_FILE=1 \
    -e SANITIZE="$SAN" \
    -e CC="$COMPILER" \
    -e LIBGL_ALWAYS_SOFTWARE=1 \
    -e HOME=/tmp \
    "${MOUNTS[@]}" \
    -w "$REPO_ROOT" \
    nuvio-build:2.1 \
    bash "$REPO_ROOT/tests/canto_raio.sh" "$SAIDA_ARG"
fi

export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"

if [ -z "${DISPLAY:-}" ] && [ "$(uname -s)" != "Darwin" ] && command -v xvfb-run >/dev/null 2>&1; then
  xvfb-run -a -s "-screen 0 1920x1080x24" bash "$REPO_ROOT/tests/canto_raio.sh" "$SAIDA"
  exit $?
fi

if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi

build="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-canto-raio-build.XXXXXX")"
dados="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-canto-raio-dados.XXXXXX")"
cleanup() { rm -rf "$build" "$dados"; }
trap cleanup EXIT

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/paraagora.c|src/explorar.c|src/avisos.c|src/conquistas.c) continue ;; esac
  sources+=("$source")
done
sources+=(tests/canto_raio.c tests/canto_paraagora.c tests/canto_explorar.c tests/canto_avisos.c tests/canto_conquistas.c tests/canto_colecao.c)

case "$(uname -s)" in
  Darwin)
    libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
    incs=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
    defs=(-DNV_SHOT_HOOKS)
    ;;
  *)
    libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl)
    incs=($(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib))
    defs=(-DNV_LINUX_DESKTOP -DNV_SHOT_HOOKS)
    ;;
esac

san_cflags=()
san_ldflags=()
if [ "$SAN" = "1" ]; then
  san_cflags=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  san_ldflags=(-fsanitize=address,undefined)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
  export UBSAN_OPTIONS="${UBSAN_OPTIONS:-print_stacktrace=1:halt_on_error=1}"
fi

jobs="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"
if ! printf '%s\n' "${sources[@]}" | xargs -P "$jobs" -I{} sh -c \
    'comp="$1"; b="$2"; src="$3"; shift 3; o="$b/$(echo "$src" | tr / _).o"; "$comp" -c "$src" -o "$o" "$@"' \
    _ "$COMPILER" "$build" {} \
    -Isrc "${incs[@]}" ${defs[@]+"${defs[@]}"} -O1 -g \
    ${san_cflags[@]+"${san_cflags[@]}"} \
    -Wno-deprecated-declarations -Wno-macro-redefined \
    >"$build/build.log" 2>&1 ||
   ! "$COMPILER" "$build"/*.o -o "$build/canto_raio" \
     ${san_ldflags[@]+"${san_ldflags[@]}"} "${libs[@]}" >>"$build/build.log" 2>&1; then
  cat "$build/build.log" >&2
  exit 1
fi

NUVIO_DADOS="$dados" "$build/canto_raio" "$SAIDA"
