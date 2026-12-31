#!/bin/bash
# render da cena no Mac: $1 = pasta de saida
set -eu
cd "$(dirname "$0")/fonte"; O=../obj-mac; mkdir -p $O "$1"
F="-O1 -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -w"
ls src/*.c src/dts/*.c | grep -vE '^src/(main|home)\.c$' | xargs -P "${J:-6}" -I{} bash -c 'o='$O'/$(echo {} | tr / _).o; [ "$o" -nt {} ] || cc '"$F"' -c {} -o $o'
cc $O/*.o -o $O/prova -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
P=$(mktemp -d /tmp/prova-fidelidade.XXXXXX); trap 'rm -rf "$P"' EXIT
env -i PATH=/usr/bin:/bin HOME="$P" TMPDIR="$P" NUVIO_DADOS="$P" $O/prova "$(cd "$1" && pwd)" 2>&1 | grep -E '^\[(fid|cena|calibra)\]|ssert'
