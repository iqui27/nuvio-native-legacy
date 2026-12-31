#!/bin/bash
# Token renovado com um pedido de IPTV em voo. Ver tests/iptv_token.c.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-iptv-token.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-std=gnu11 -O1 -g -Wall -Wextra -Isrc)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all); fi
"${CC:-cc}" "${flags[@]}" tests/iptv_token.c src/xtream.c src/m3u.c src/m3u_parse.c src/stalker.c src/js.c -lpthread -o "$work/t"
for alvo in stalker xtream m3u; do "$work/t" "$alvo"; done
