#!/usr/bin/env bash
# Navegacao da folha de traducao com D-pad e alvos de toque.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-traducao-ui.XXXXXX")
trap 'rm -rf "$dir"' EXIT
if [[ $(uname -s) == Darwin ]]; then gc=-Wl,-dead_strip; else gc=-Wl,--gc-sections; fi
flags=(-std=gnu11 -O1 -g -Wall -Wextra -Wno-unused-function -ffunction-sections -fdata-sections)
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
fi
for alvo in NV_WEBOS NV_TPK NV_TOUCH_UI NV_ANDROID; do
  defs=(-D"$alvo")
  if [[ $alvo == NV_ANDROID ]]; then defs+=(-DNV_TOUCH_UI); fi
  "${CC:-cc}" "${flags[@]}" "${defs[@]}" -Isrc -Itests/audioext_ui_sdk \
    tests/legendas_traducao_ui.c src/audioext.c src/audioextlista.c src/audioextaddons.c src/audioextep.c \
    "$gc" -pthread -lm -o "$dir/$alvo"
  "$dir/$alvo"
done

# A original e a traducao usam a mesma amostra de tempo do player.
sdl=$(pkg-config --variable=prefix sdl2 2>/dev/null || sdl2-config --prefix 2>/dev/null || echo /usr)
"${CC:-cc}" "${flags[@]}" -Wno-macro-redefined -Wno-deprecated-declarations -Wno-address \
  -Isrc -I"$sdl/include" -I"$sdl/include/SDL2" \
  tests/legendas_traducao_tempo.c src/relogio.c "$gc" -pthread -lm -o "$dir/tempo"
"$dir/tempo"
