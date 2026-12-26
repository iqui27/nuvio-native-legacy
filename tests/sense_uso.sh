#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
bin="$(mktemp -d)/t"
W=-Wl,--unresolved-symbols=ignore-all; [ "$(uname)" = Darwin ] && W=-Wl,-undefined,dynamic_lookup
cc tests/sense_uso.c src/usofil.c src/farolfio.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -I/usr/include/SDL2 -Wall -Wno-deprecated-declarations -pthread "$W" -o "$bin"
"$bin"
