#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
bin="$(mktemp -d)/t"
cc tests/sense_fatos.c src/sensefatos.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -I/usr/include/SDL2 -Wall -Wno-deprecated-declarations -pthread -o "$bin"
"$bin"
