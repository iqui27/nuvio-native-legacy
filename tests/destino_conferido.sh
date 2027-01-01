#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-destino.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-std=gnu11 -O1 -g -Wall -Wextra -Werror -Isrc -pthread)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/destino_conferido.c -o "$dir/test"
"$dir/test"
# A ponte entrega o destino antes de abrir e antes de preparar.
[ "$(grep -c '^ *destinoEntregar(env, ' src/video_android.c)" = 2 ]
grep -q 'stream_cdn_lembrar = video_android_destino_lembrar;' src/android.c
