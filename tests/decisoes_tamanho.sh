#!/bin/bash
# Decisoes de tamanho do dono: D1 (foco 8 %) e D11 (ano em 20 px) e D12 (degrau de texto).
set -euo pipefail
cd "$(dirname "$0")/.."
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-decisoes.XXXXXX")"
trap 'rm -f "$bin"' EXIT
${CC:-cc} -Isrc $(pkg-config --cflags sdl2) tests/decisoes_tamanho.c -o "$bin" -lm
"$bin"
