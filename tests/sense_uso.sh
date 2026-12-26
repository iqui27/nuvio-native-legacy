#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
# tm_gmtoff nao existe no struct tm do Windows: o arquivo precisa compilar la tambem.
if grep -n '[.>]tm_gmtoff' src/usofil.c src/sensepag*.c src/sensepag*.inc src/sensefatos.c src/sensecard.c src/sensefio.c; then echo "sense_uso: tm_gmtoff nao compila no Windows" >&2; exit 1; fi
bin="$(mktemp -d)/t"
W=-Wl,--unresolved-symbols=ignore-all; [ "$(uname)" = Darwin ] && W=-Wl,-undefined,dynamic_lookup
cc tests/sense_uso.c src/usofil.c src/farolfio.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -I/usr/include/SDL2 -Wall -Wno-deprecated-declarations -pthread "$W" -o "$bin"
"$bin"
