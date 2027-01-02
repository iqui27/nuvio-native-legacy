#!/bin/bash
# Atraso do áudio por saída: grupos, soma, limite, rota e arquivo por TV.
#
#   bash tests/atraso_saida.sh
set -eu
cd "$(dirname "$0")/.."
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-atraso-saida.XXXXXX")"
trap 'rm -f "$bin"' EXIT
${CC:-cc} -std=gnu11 -O1 -g -Wall -Wextra -Werror -Isrc -I/opt/homebrew/include tests/atraso_saida.c -pthread -o "$bin"
"$bin"
