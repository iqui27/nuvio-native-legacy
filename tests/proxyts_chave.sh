#!/bin/bash
# A URL local do proxy de TS exige a chave da sessao (proxyts_chave.c).
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-proxyts-chave.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
[ -n "${SANITIZE:-}" ] && flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
cc -O1 -g -Wall -Isrc tests/proxyts_chave.c -lpthread "${flags[@]}" -o "$dir/teste"
"$dir/teste"
