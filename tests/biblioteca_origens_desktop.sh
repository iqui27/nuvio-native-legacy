#!/bin/bash
# Prova desktop sintética do painel de origem da Biblioteca. Sem rede.
# BIB_REV=<commit> compila o mesmo teste com src/biblioteca.c daquela revisão.
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
tmp=$(mktemp -d "${TMPDIR}/nuvio-biborig-desktop.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
flags=(-DNV_DESKTOP_RELEASE -DNV_DESKTOP_UI -DNV_TOUCH_UI -Isrc -Itests -O0 -g
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2
  -Wno-deprecated-declarations -Wno-macro-redefined -ffunction-sections -fdata-sections)
if [ -n "${BIB_REV:-}" ]; then
  git show "$BIB_REV:src/biblioteca.c" > "$tmp/biblioteca.c"
  flags+=("-DBIB_FONTE=\"$tmp/biblioteca.c\"")
fi
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/biblioteca.c) continue;; esac
  sources+=("$source")
done
cc tests/biblioteca_origens_desktop.c "${sources[@]}" "${flags[@]}" \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz \
  -framework OpenGL -framework Cocoa -framework QuartzCore -Wl,-dead_strip \
  -o "$tmp/teste"
mkdir -p "$tmp/dados"
NUVIO_DADOS="$tmp/dados" "$tmp/teste"
