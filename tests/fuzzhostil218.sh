#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
DIR=$(mktemp -d "$TMPDIR/nuvio-fuzzhostil218.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
# Regressao eterna do fuzz hostil das auditorias (TASK-218): existe para
# UB/overflow/leitura fora, entao o sanitizador nao e opcional aqui.
# detect_leaks: o ASan do macOS nao implementa — so no Linux (ver dvr_corrompido).
leak=0; [ "$(uname -s)" = Linux ] && leak=1
flags=(-O1 -g -Wall -Wextra -Wno-unused-parameter -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
cc "${flags[@]}" -Isrc \
  tests/fuzzhostil218.c \
  src/bidi.c src/buscanorm.c src/aiojson.c src/corviva.c \
  -pthread -lm -o "$DIR/teste"
ASAN_OPTIONS="detect_leaks=$leak" UBSAN_OPTIONS="print_stacktrace=1" "$DIR/teste"
