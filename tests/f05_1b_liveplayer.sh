#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Trilha 1B (Fluxo 05): Player ao vivo, Timeshift T9, D-06 USB e Lembrete E-04/T10.
#   bash tests/f05_1b_liveplayer.sh
#   CC=clang SANITIZE=1 bash tests/f05_1b_liveplayer.sh
set -euo pipefail
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Isrc -ffunction-sections -fdata-sections)
if command -v sdl2-config >/dev/null 2>&1; then
  # shellcheck disable=SC2207
  flags+=($(sdl2-config --cflags))
else
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
if [ "$(uname -s)" = Darwin ]; then
  linkflags=(-Wl,-dead_strip)
else
  linkflags=(-Wl,--gc-sections)
fi
sdl_libs=()
if command -v sdl2-config >/dev/null 2>&1; then
  # shellcheck disable=SC2207
  sdl_libs=($(sdl2-config --libs))
else
  sdl_libs=(-L/opt/homebrew/lib -lSDL2)
fi
w=$(mktemp -d "${TMPDIR}/nuvio-f05-1b.XXXXXX")
trap 'rm -rf "$w"' EXIT
"$CC" "${flags[@]}" tests/f05_1b_liveplayer.c src/guialembrete.c src/lembrete.c src/aovivoui.c \
  "${linkflags[@]}" "${sdl_libs[@]}" -lm -o "$w/f05_1b_liveplayer"
"$w/f05_1b_liveplayer"

# Integracao real app_evento() + app_atualizar() + guiav5ui.c (Codex P1: parental-pin vs E-04)
mkdir -p "$w/obj" "$w/data"
pin_sources=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/app.c|src/guiav5ui.c|src/qjs.c) continue;; esac
  pin_sources+=("$s")
done
pin_sources=(src/qjs.c "${pin_sources[@]}")
pin_flags=(-std=gnu11 -O1 -g -Isrc -Wno-deprecated-declarations -Wno-macro-redefined)
if [ "$(uname -s)" = Darwin ]; then
  pin_flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  pin_libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  pin_flags+=(-DNV_LINUX_DESKTOP)
  read -r -a pin_sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a pin_sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  pin_flags+=("${pin_sdk_flags[@]}")
  pin_libs=("${pin_sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  pin_flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
jobs=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
printf '%s\0' "${pin_sources[@]}" tests/f05_1b_pin_app.c tests/f05_1b_pin_guia.c | xargs -0 -n 1 -P "$jobs" bash -c '
  cc_bin="$1"; w="$2"; shift 2
  src="${@: -1}"
  set -- "${@:1:$#-1}"
  obj="$w/obj/${src//\//_}.o"
  "$cc_bin" "$@" -c "$src" -o "$obj"
' _ "$CC" "$w" "${pin_flags[@]}"
"$CC" "${pin_flags[@]}" "$w"/obj/*.o -o "$w/f05_1b_pin_app" "${pin_libs[@]}"
env NUVIO_DADOS="$w/data" http_proxy=http://127.0.0.1:9 https_proxy=http://127.0.0.1:9 no_proxy=127.0.0.1,localhost \
  "$w/f05_1b_pin_app"
