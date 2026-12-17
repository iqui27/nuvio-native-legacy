#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ialegenda.XXXXXX")
trap 'rm -rf "$work"' EXIT
case "$(uname -s)" in Darwin) strip=-Wl,-dead_strip ;; *) strip=-Wl,--gc-sections ;; esac
flags=(-std=gnu11 -pthread -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-function -Wno-unused-parameter -DNV_TESTE_IALEGENDA=1)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" tests/ialegenda.c src/aiojson.c -Isrc \
  $(pkg-config --cflags sdl2 2>/dev/null || true) \
  "$strip" -o "$work/t" -lm
"$work/t" && echo "PASS: ialegenda"
