#!/bin/bash
# Matriz de objetos do caminho de legendas. Requer headers SDL2 e libmpv.
# Em Linux exercita os defines do desktop, sem simular o SDK da Apple.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ialegenda-desktop.XXXXXX")
trap 'rm -rf "$work"' EXIT
case "$(uname -s)" in
  Darwin) prefix=/opt/homebrew ;;
  *) prefix=/usr ;;
esac
sdl=$(pkg-config --variable=prefix sdl2 2>/dev/null || sdl2-config --prefix 2>/dev/null || echo "$prefix")
mpv=$(pkg-config --variable=includedir mpv 2>/dev/null || echo "$prefix/include")
compilar() {
  local alvo=$1 fonte
  shift
  for fonte in src/{mkvass,faixas,faixasmkv,video_mpv,legenda,legendasui,ialegtrad,ialegtrad_base,ialegtrad_lote}.c; do
    "${CC:-cc}" -std=gnu11 -Isrc -I"$sdl/include" -I"$sdl/include/SDL2" -I"$mpv" \
      -Wno-deprecated-declarations "$@" -c "$fonte" -o "$work/${fonte##*/}.o"
  done
  echo "PASS: $alvo"
}
compilar preview -DNV_DESKTOP_MPV -DNV_RUST_MKVCORE
compilar desktop -DNV_DESKTOP_MPV -DNV_DESKTOP_RELEASE -DNV_DESKTOP_UI -DNV_TOUCH_UI
