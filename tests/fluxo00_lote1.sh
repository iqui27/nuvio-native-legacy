#!/bin/bash
# Login [spec] (Fluxo 00, Lote 1): transicoes, foco e erros. Ver o cabecalho de
# tests/fluxo00_lote1.c. Sem janela, sem rede, sem conta. Sem SDL no host,
# reexecuta no Docker nuvio-build:2.1 (NUVIO_SEM_DOCKER=1 desliga).
#   bash tests/fluxo00_lote1.sh
set -eu
cd "$(dirname "$0")/.."
if ! pkg-config --exists sdl2 2>/dev/null && [ -z "${NUVIO_SEM_DOCKER:-}" ] && command -v docker >/dev/null; then
  exec docker run --rm -v "$PWD":/work -w /work --user "$(id -u):$(id -g)" -e NUVIO_SEM_DOCKER=1 \
    nuvio-build:2.1 bash tests/fluxo00_lote1.sh
fi
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fluxo00-lote1-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
flags=(-O1 -g -Isrc -Wall -Wextra -Werror)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
# ld64 nao tem --gc-sections; -dead_strip e o equivalente.
if [ "$(uname -s)" = Darwin ]; then gc=-Wl,-dead_strip; else gc=-Wl,--gc-sections; fi
cc "${flags[@]}" -ffunction-sections -fdata-sections $(pkg-config --cflags sdl2 SDL2_image) \
  tests/fluxo00_lote1.c src/qr.c "$gc" -o "$tmp/fluxo00-lote1" -lm
"$tmp/fluxo00-lote1"
