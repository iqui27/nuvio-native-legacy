#!/bin/bash
# A capa do Retomar da Ilha sobrevive ao fechar do modal. Ver o .c.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ilha-retomar-capa.XXXXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Isrc -Wall -Wno-deprecated-declarations -Wno-macro-redefined -Wno-unused-function
       -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2
          -Wl,-undefined,dynamic_lookup -lm)
else
  read -r -a sdk <<< "$(pkg-config --cflags --libs sdl2)"
  flags+=(-DNV_LINUX_DESKTOP "${sdk[@]}" -Wl,--gc-sections -Wl,--unresolved-symbols=ignore-all -lm)
fi
cc tests/ilha_retomar_capa.c "${flags[@]}" -o "$dir/test"
"$dir/test"
