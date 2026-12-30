#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
d=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-durabilidade-21.XXXXXX")
trap 'rm -rf "$d"' EXIT
flags=(-Isrc -std=gnu11 -Wall -Wextra -Werror -pthread)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" tests/estreia21_durabilidade.c -o "$d/disco"
mkdir "$d/instalacao"
"$d/disco" "$d/instalacao"
