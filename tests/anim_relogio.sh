#!/bin/bash
# As pecas da Ilha e do player andam no passo do quadro, nao em ms inteiros.
set -eu
cd "$(dirname "$0")/.."
bin=$(mktemp "${TMPDIR:-/tmp}/nuvio-anim-relogio.XXXXXX")
trap 'rm -f "$bin"' EXIT
cc tests/anim_relogio.c -Isrc -o "$bin" -O1 -g -Wall -Wextra -lm
"$bin"
