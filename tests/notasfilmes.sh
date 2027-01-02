#!/bin/bash
# Notas aprovadas: tabela em dia com o JSON, ordenada e completa. Sem SDL/rede.
set -eu
cd "$(dirname "$0")/.."
python3 tools/notas-filmes.py --conferir
out="$(mktemp "${TMPDIR:-/tmp}/nuvio-notas-XXXXXX")"; trap 'rm -f "$out"' EXIT
flags=(); command -v sdl2-config >/dev/null && read -r -a flags <<< "$(sdl2-config --cflags)"
"${CC:-cc}" -std=gnu11 -Wall -Wextra -fsanitize=address,undefined tests/notasfilmes.c -Isrc -I/opt/homebrew/include ${flags[@]+"${flags[@]}"} -o "$out"
"$out"
