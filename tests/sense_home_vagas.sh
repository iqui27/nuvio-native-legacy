#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
bin="$(mktemp -d)/t"
W=-Wl,--unresolved-symbols=ignore-all; [ "$(uname)" = Darwin ] && W=-Wl,-undefined,dynamic_lookup
cc tests/sense_home_vagas.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -I/usr/include/SDL2 -Wall -Wno-unused-function -Wno-deprecated-declarations -pthread "$W" -lm -o "$bin"
"$bin"
