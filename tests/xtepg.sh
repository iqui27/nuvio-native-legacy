#!/bin/bash
# Fila da grade curta do Xtream (src/xtepg.c) contra um painel falso com
# limite de pedidos por segundo. Ver tests/xtepg.c.
set -euo pipefail
cd "$(dirname "$0")/.."
bin=$(mktemp "${TMPDIR:-/tmp}/nuvio-xtepg.XXXXXX")
trap '[ ! -f "$bin" ] || rm "$bin"' EXIT
cc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra tests/xtepg.c -Isrc -lpthread -o "$bin"
"$bin"
