#!/bin/bash
# Um grupo de passos por quadro depois da troca de perfil. Ver src/espalha.h.
set -eu
cd "$(dirname "$0")/.."
bin=$(mktemp "${TMPDIR:-/tmp}/nuvio-espalha.XXXXXX")
trap 'rm -f "$bin"' EXIT
cc -Wall -Wextra -Werror -fsanitize=address,undefined tests/espalha.c -o "$bin"
"$bin"
