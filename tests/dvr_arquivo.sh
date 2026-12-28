#!/bin/bash
# Guardar do arquivo do canal.   bash tests/dvr_arquivo.sh
set -eu
cd "$(dirname "$0")/.."
M=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-dav.XXXXXX"); P=
trap '[ -z "$P" ] || kill $P 2>/dev/null; rm -rf "$M"' EXIT
python3 -I tests/dvr_arquivo.py > "$M/porta" & P=$!
for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do [ -s "$M/porta" ] && break; sleep .2; done
flags="-ffunction-sections -fdata-sections"
if [ "$(uname -s)" = Darwin ]; then flags="$flags -Wl,-dead_strip -Wl,-undefined,dynamic_lookup"; else flags="$flags -Wl,--gc-sections -ldl -lm -D_GNU_SOURCE"; fi
cc -O1 -g -w tests/dvr_arquivo.c src/proxyts.c src/usbsonda.c src/dados.c src/rede.c src/redeurl.c src/stream_parse.c \
  src/cachemarca.c src/dobra.c src/fontefiltro.c src/linguas.c src/js.c src/badges.c -Isrc -I/opt/homebrew/include \
  -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2 -lz -lpthread $flags -o "$M/t"
export NUVIO_DADOS="$M/dados"; mkdir "$NUVIO_DADOS"
mkdir "$M/rec"; "$M/t" "$(cat "$M/porta")" "$M/rec"
