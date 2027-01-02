#!/bin/bash
# O prazo de abertura depois de uma troca de qualidade (app.c real, sem rede).
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-qualprazo.XXXXXX")
trap 'rm -rf "$dir"' EXIT
if [ "$(uname -s)" = Darwin ]; then gc=-Wl,-dead_strip; else gc=-Wl,--gc-sections; fi
cc -std=gnu11 -O1 -g -Isrc -pthread -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -I/usr/include/SDL2 \
  -ffunction-sections -fdata-sections -Wno-deprecated-declarations -DNV_QUALIDADE_ADAPTAVEL=2 \
  -DFONTEFALHA_PLAYBACK_ISOLADO tests/qualprazo.c \
  src/fontefalha.c src/fontefiltro.c src/linguas.c src/fonteantecipa.c src/inicio.c src/fontesonda.c \
  src/farolacao_fonte.c src/farolconserto.c src/farolanel.c src/faroltexto.c \
  "$gc" -lm -o "$dir/t"
"$dir/t" "$dir"
