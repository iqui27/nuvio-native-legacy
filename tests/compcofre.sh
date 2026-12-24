#!/usr/bin/env bash
# Cofre do Companion: ida, volta, repeticao, adulteracao e lixo, contra o proprio C.
set -euo pipefail
cd "$(dirname "$0")/.."
T=$(mktemp -d "${TMPDIR:-/tmp}/nv-cofre.XXXXXX"); trap 'rm -rf "$T"' EXIT
# O TweetNaCl vai sem o UBSan: ele desloca negativos de proposito (car25519).
${CC:-cc} -std=gnu11 -O1 -g -Isrc -c src/tweetnacl.c -o "$T/nacl.o"
${CC:-cc} -std=gnu11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc tests/compcofre.c src/compcofre.c "$T/nacl.o" src/js.c -o "$T/cofre"
"$T/cofre" auto
