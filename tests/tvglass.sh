#!/bin/bash
# Offline GL regression and PNG proof; isolated settings, never device deployment.
set -euo pipefail
cd "$(dirname "$0")/.."
out="${1:-$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tvglass-out.XXXXXX")}"
mkdir -p "$out"
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tvglass.XXXXXX")
export NUVIO_DADOS="$work/data" TZ=UTC
mkdir -p "$NUVIO_DADOS"
trap 'rm -rf "$work"' EXIT
compiler=${CC:-cc}
flags=(-O1 -Isrc -Wno-deprecated-declarations)
if [[ $(uname -s) == Darwin ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  packages=(sdl2 SDL2_image SDL2_ttf glesv2)
  pkg-config --exists "${packages[@]}"
  read -r -a includes <<< "$(pkg-config --cflags "${packages[@]}")"
  read -r -a libs <<< "$(pkg-config --libs "${packages[@]}")"
  flags+=(-DNV_LINUX_DESKTOP "${includes[@]}")
  libs+=(-lz -pthread -lm -ldl)
fi
objects=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/menu.c|src/biblioteca.c|src/guia.c) continue;; esac
  objects+=("$source")
done
"$compiler" "${flags[@]}" -DNV_TVGLASS_LIBRARY -c tests/tvglass.c -o "$work/library.o"
"$compiler" "${flags[@]}" -DNV_TVGLASS_GUIDE -c tests/tvglass.c -o "$work/guide.o"
"$compiler" "${flags[@]}" "${objects[@]}" tests/tvglass.c "$work/library.o" "$work/guide.o" \
  "${libs[@]}" -o "$work/test"
if [[ $(uname -s) == Linux && -z ${DISPLAY:-} ]]; then
  unset SDL_VIDEODRIVER
  xvfb-run -a -s "-screen 0 1920x1080x24" "$work/test" "$out"
else
  "$work/test" "$out"
fi
echo "tvglass: $out"
