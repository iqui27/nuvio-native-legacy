#!/bin/bash
# Series, pessoas e sagas: a frase vira pedido, e o pedido vira resposta com dados fixos.
#   bash tests/sense_peca.sh
#   SANITIZE=1 bash tests/sense_peca.sh
set -euo pipefail
cd "$(dirname "$0")/.."
TMPDIR="${TMPDIR:-/tmp}"; TMPDIR="${TMPDIR%/}"
work="$(mktemp -d "$TMPDIR/nuvio-sense-peca.XXXXXX")"
trap 'rm -rf "$work"' EXIT
flags=(-O1 -g -Isrc -D_GNU_SOURCE -Wall -Wextra -Werror)
[ "${SANITIZE:-0}" = "1" ] && flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
[ -f /opt/homebrew/include/SDL2/SDL.h ] && flags+=(-I/opt/homebrew/include)
link=()
[ "$(uname -s)" = Darwin ] && link+=(-Wl,-undefined,dynamic_lookup)
cc "${flags[@]}" tests/sense_peca_frase.c src/sensepecafrase.c "${link[@]}" -lm -o "$work/frase"
cc "${flags[@]}" -Wno-format-truncation -Wno-unknown-warning-option tests/sense_peca.c src/sensepeca.c src/sensepecafrase.c src/js.c src/idioma.c "${link[@]}" -lm -o "$work/peca"
"$work/frase"
"$work/peca"
