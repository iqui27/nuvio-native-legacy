#!/bin/bash
# Public trail API, real watched history; dead-strip rendering for headless use.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d /tmp/nuvio-trilhas.XXXXXX)
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Wall -Wextra -Isrc -ffunction-sections -fdata-sections)
if [[ $(uname -s) == Darwin ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  linker=(-Wl,-dead_strip)
else
  read -r -a sdl_flags <<< "$(pkg-config --cflags sdl2)"
  flags+=(-DNV_LINUX_DESKTOP "${sdl_flags[@]}")
  linker=(-Wl,--gc-sections)
fi
cc "${flags[@]}" \
  -Dclock_gettime=nv_test_clock_gettime -c src/catalogo.c -o "$dir/catalogo.o"
cc "${flags[@]}" \
  tests/trilhas.c "${TRILHAS_CONQUISTAS_SRC:-src/conquistas.c}" src/trilhas.c \
  src/conquistasdados.c src/conquistasregra.c src/progresso.c "$dir/catalogo.o" \
  "${linker[@]}" -pthread -lm -o "$dir/test"
(cd "$dir" && NUVIO_DADOS="$dir" ./test)
