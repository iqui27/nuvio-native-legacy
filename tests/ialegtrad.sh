#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ialegtrad.XXXXXX")
trap 'rm -rf "$work"' EXIT
case "$(uname -s)" in Darwin) strip=-Wl,-dead_strip ;; *) strip=-Wl,--gc-sections ;; esac
sdl=$(pkg-config --variable=prefix sdl2 2>/dev/null || sdl2-config --prefix 2>/dev/null || echo /usr)
flags=(-std=gnu11 -pthread -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-function -Wno-unused-parameter -DNV_TESTE_IALEGENDA=1)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" -DNV_TESTE_CACHE_TRAD tests/ialegtrad.c src/ialegtrad_arquivos.c src/ialegtrad_base.c src/ialegtrad_lote.c src/aiojson.c src/legenda.c src/linguas.c src/js.c src/assrender.c src/assperf.c src/asspeso.c src/assfios.c src/watchstate.c -Isrc \
  -I"$sdl/include" $(pkg-config --cflags sdl2 2>/dev/null || true) \
  "$strip" -o "$work/t" -lm 2>&1 | grep -E "error" | head -5 || true
[ -x "$work/t" ] && PASTA_TRAD="$work" "$work/t" && echo "PASS: ialegtrad"
