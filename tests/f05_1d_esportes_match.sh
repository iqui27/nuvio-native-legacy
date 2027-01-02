#!/bin/bash
# Headless integration & contract test for Fluxo 05 Trilha 1D (Esportes E-01..07,
# Match Center C-01..08, T0/T0b/T0b-R/T1..T3/T5/T6/T7) in S0 and S1 (ASan+UBSan).
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f05-1d.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/data"
mkdir -p "$NUVIO_DADOS" "$work/obj"

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/guia.c|src/guiav5ui.c|src/esportes.c) continue;; esac
  sources+=("$source")
done

cc_bin="${CC:-cc}"
flags=(-std=gnu11 -Isrc -O0 -g -Wno-deprecated-declarations)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=(-DNV_LINUX_DESKTOP)
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  flags+=("${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

jobs=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
printf '%s\0' "${sources[@]}" | xargs -0 -n 1 -P "$jobs" bash -c '
  cc_bin="$1"; work="$2"; shift 2
  src="${@: -1}"
  set -- "${@:1:$#-1}"
  obj="$work/obj/${src//\//_}.o"
  "$cc_bin" "$@" -c "$src" -o "$obj"
' _ "$cc_bin" "$work" "${flags[@]}"

"$cc_bin" "${flags[@]}" -c tests/f05_1d_esportes_match.c -o "$work/obj/test.o"
"$cc_bin" "${flags[@]}" "$work"/obj/*.o -o "$work/test" "${libs[@]}"
"$work/test"
