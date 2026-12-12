#!/usr/bin/env bash
# Teste isolado de retomada de "Onde o + salva?" apos reinicio e fila remota
# (src/salvos.c + src/ilhasalvar.c sem rede, disco real ou GL).
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ilhasalvar-retomada.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

flags=(-O1 -g -Wall -Wextra -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

if [ "$(uname -s)" = Darwin ] && [ -d /opt/homebrew/include/SDL2 ]; then
  cc "${flags[@]}" -ffunction-sections -fdata-sections src/salvos.c tests/ilhasalvar_retomada.c \
    -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -Wl,-dead_strip -o "$tmp/retomada"
  "$tmp/retomada"
elif [ -d /usr/include/SDL2 ] && command -v cc >/dev/null 2>&1; then
  cc "${flags[@]}" -ffunction-sections -fdata-sections src/salvos.c tests/ilhasalvar_retomada.c \
    -Isrc -I/usr/include/SDL2 \
    -Wl,--gc-sections -lm -o "$tmp/retomada"
  "$tmp/retomada"
elif command -v docker >/dev/null 2>&1; then
  docker run --rm -v "$PWD":/work -v "$tmp":/out -w /work --user "$(id -u):$(id -g)" \
    nuvio-build:2.1 bash -c 'set -euo pipefail
      cc -O1 -g -Wall -Wextra -Wno-deprecated-declarations \
        -ffunction-sections -fdata-sections \
        src/salvos.c tests/ilhasalvar_retomada.c -Isrc -I/usr/include/SDL2 \
        -Wl,--gc-sections -lm -o /out/retomada
      /out/retomada
    '
else
  echo "ilhasalvar_retomada: SDL2 headers ou docker indisponiveis" >&2
  exit 2
fi
