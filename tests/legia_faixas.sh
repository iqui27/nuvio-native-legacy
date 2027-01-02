#!/bin/bash
# Prova do desempate do worker pelo fluxo real de selecao de legendas.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-legia.XXXXXX")
trap 'rm -rf "$work"' EXIT
case "$(uname -s)" in Darwin) strip=-Wl,-dead_strip ;; *) strip=-Wl,--gc-sections ;; esac
flags=(-std=gnu11 -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-function -Wno-macro-redefined -pthread)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" tests/legia_faixas.c src/legauto.c src/legtemp.c src/linguas.c src/aiojson.c -Isrc \
  $(pkg-config --cflags sdl2 2>/dev/null || true) \
  "$strip" -o "$work/t" -lm
"$work/t"
