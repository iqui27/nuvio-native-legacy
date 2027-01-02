#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-usenet-nzb.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
flags=(-O1 -g -Wall -Wextra -Werror -Isrc -ffunction-sections -fdata-sections)
if [[ $(uname -s) == Darwin ]]; then
  flags+=(-I/opt/homebrew/include)
  link=(-Wl,-dead_strip)
else
  link=(-Wl,--gc-sections)
fi
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
  if [[ $(uname -s) == Linux ]]; then link+=(-no-pie); fi
fi
compiler=${CC:-clang}
# Only badges_detectar is linked. Legacy drawing code shares its file.
"$compiler" "${flags[@]}" -Wno-misleading-indentation -c src/badges.c -o "$tmp/badges.o"
"$compiler" "${flags[@]}" "${link[@]}" tests/usenet_nzb.c src/naovideo.c src/stream_parse.c \
  src/cachemarca.c src/dobra.c src/fontefiltro.c src/linguas.c src/js.c "$tmp/badges.o" -o "$tmp/test"
"$tmp/test"
"$compiler" "${flags[@]}" "${link[@]}" -Wno-unused-function -Wno-misleading-indentation \
  tests/addons_usenet_extras.c -pthread -o "$tmp/test-extras"
"$tmp/test-extras"
