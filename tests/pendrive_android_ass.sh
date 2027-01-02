#!/bin/bash
#   bash tests/pendrive_android_ass.sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-pass-t.XXXXXX")
trap 'rm -rf "$work"' EXIT
awk '/^static int vaiOverlay/{p=1} p{print} p&&/^}/{exit}' src/faixas.c > "$work/vaiOverlay.inc"
grep -q vaiOverlay "$work/vaiOverlay.inc"
SDL=$(pkg-config --cflags sdl2 2>/dev/null || echo "-I/opt/homebrew/include -I/opt/homebrew/include/SDL2")
# So as duas perguntas de codec do faixasmkv.c entram; o resto do arquivo sai na ligacao.
case $(uname) in Darwin) GC=-Wl,-dead_strip;; *) GC=-Wl,--gc-sections;; esac
${CC:-cc} -ffunction-sections -O1 -g -Isrc -I"$work" $SDL -Wall -Werror=implicit-function-declaration \
  tests/pendrive_android_ass.c src/faixasmkv.c -o "$work/test" $GC
"$work/test"
