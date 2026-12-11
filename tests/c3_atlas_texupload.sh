#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

saida="${1:-}"
if [ -n "$saida" ]; then
  mkdir -p "$saida"
  saida="$(cd "$saida" && pwd)"
fi

work="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-c3-test.XXXXXX")"
trap 'rm -rf "$work"' EXIT
NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS"
export NUVIO_DADOS

ccbin="${CC:-cc}"
fl=(-O1 -g -Isrc -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO -DRESOLVER_TESTE
    -Wno-deprecated-declarations)
case "$("$ccbin" --version 2>/dev/null | head -n1)" in
  *clang*|*Clang*) fl+=(-Wno-macro-redefined) ;;
esac
if [ "${SANITIZE:-0}" = 1 ]; then
  fl+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

libs=()
if [ "$(uname -s)" = "Darwin" ]; then
  fl+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a cf <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  read -r -a lf <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
  fl+=("${cf[@]}" -DNV_LINUX_DESKTOP)
  libs=("${lf[@]}" -lz -pthread -lm -ldl)
fi

if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi
runner=()
if [ "$(uname -s)" != "Darwin" ] && [ -z "${DISPLAY:-}" ]; then
  runner=(xvfb-run -a -s "-screen 0 1920x1080x24")
fi

objdir="$work/obj"
mkdir -p "$objdir"
ls src/*.c src/dts/*.c | grep -v '/main\.c$' > "$work/fontes"
export ccbin objdir
printf '%s\0' "${fl[@]}" > "$work/flags"
jobs="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"
# shellcheck disable=SC2016
xargs -P "$jobs" -I{} bash -c '
  f=(); while IFS= read -r -d "" x; do f+=("$x"); done < "$0"
  o="$objdir/$(echo "{}" | tr / _).o"
  "$ccbin" "${f[@]}" -c "{}" -o "$o"' "$work/flags" < "$work/fontes"

"$ccbin" "${fl[@]}" -Wall -Wextra tests/c3_atlas_texupload.c "$objdir"/*.o -o "$work/c3-test" "${libs[@]}"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}" \
UBSAN_OPTIONS="${UBSAN_OPTIONS:-print_stacktrace=1:halt_on_error=1}" \
  "${runner[@]+"${runner[@]}"}" "$work/c3-test" ${saida:+"$saida"}
