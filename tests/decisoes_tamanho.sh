#!/bin/bash
# Pecas de tamanho que esperam o dono (D1, D11, D12): desligadas por padrao.
set -euo pipefail
cd "$(dirname "$0")/.."
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-decisoes.XXXXXX")"
trap 'rm -f "$bin"' EXIT
${CC:-cc} -Isrc $(pkg-config --cflags sdl2) tests/decisoes_tamanho.c -o "$bin" -lm
env -u NUVIO_D1_FOCO -u NUVIO_D11_ANO20 "$bin"
NUVIO_D1_FOCO=8 NUVIO_D11_ANO20=1 "$bin" ligado
