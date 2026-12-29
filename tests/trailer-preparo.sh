#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-trailer-preparo.XXXXXX")
trap 'rm -rf "$dir"' EXIT
if [[ $(uname -s) == Darwin ]]; then
  sdk=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  linker=(-Wl,-dead_strip)
else
  read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
  linker=(-Wl,--gc-sections)
fi
sed -n '/^static void preparoObservarBuffer(void) {/,/^}/p
        /^static void preparoBufferTentar(void) {/,/^}/p' src/app.c > "$dir/preparo-app.inc"
for teste in trailer-preparo detail-retomar; do
  "${CC:-cc}" -std=gnu11 -O0 -Isrc -I"$dir" -DNV_ANDROID -DNV_TOUCH_UI -ffunction-sections -fdata-sections \
    "${sdk[@]}" "tests/$teste.c" "${linker[@]}" -lm -o "$dir/$teste"
  "$dir/$teste"
done
