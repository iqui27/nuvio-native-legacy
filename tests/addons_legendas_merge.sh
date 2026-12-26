#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-subtitles-merge.XXXXXX")
trap 'rm -rf "$work"' EXIT
for alvo in desktop NV_ANDROID NV_TPK NV_WEBOS; do
  echo "$alvo"
  flags=()
  if [ "$alvo" != desktop ]; then flags+=("-D$alvo"); fi
  if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-sanitize-recover=all); fi
  cc ${flags[@]+"${flags[@]}"} tests/addons_legendas_merge.c tests/addons_legendas_prazo.c src/linguas.c src/js.c src/addonevent.c src/legextras.c src/legenda.c src/assrender.c src/assperf.c src/asspeso.c src/assfios.c src/watchstate.c -Isrc \
    -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -std=gnu11 -pthread -ffunction-sections -fdata-sections -Wl,-dead_strip -Wall -Wextra \
    -Wno-unused-function -Wno-macro-redefined -Wno-missing-field-initializers -o "$work/test"
  "$work/test" > "$work/log"
  test "$(rg -c '^\[legendas\] addon avisou:' "$work/log")" = 2
  if rg -q 'fixture\.invalid|PRIVATE_TOKEN|upstream failed|Internal Server Error' "$work/log"; then
    echo 'subtitle error diagnostic leaked upstream text' >&2
    exit 1
  fi
  rg '^PASS:' "$work/log"
done
