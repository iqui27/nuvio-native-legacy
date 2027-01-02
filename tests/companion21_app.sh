#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/companion21.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
flags=(-std=gnu11 -Wall -Wextra -Werror)
if [[ ${SANITIZE:-0} == 1 ]]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" -DCOMP_MOTOR_PURO -Isrc \
  tests/companion21_app.c src/companion.c src/js.c src/jsw.c -o "$tmp/app"
for caso in novo visto ativo legado consulta falha indisponivel; do "$tmp/app" "$caso"; done
node tests/companion21_ponte.mjs "$tmp/app"
