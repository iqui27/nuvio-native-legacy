#!/bin/bash
# Custo do ciclo de sync (colecoes, biblioteca e vistos da conta) no fio principal. Ver
# tests/sync_aplicar_perf.c. Medida, nao passa/falha.
set -euo pipefail
cd "$(dirname "$0")/.."
flags=(-O2 -g -std=gnu11 -DFIL_TESTE -Isrc -pthread -Wno-misleading-indentation ${NV_FLAGS:-} $(pkg-config --cflags sdl2))
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-sync-aplicar-perf.XXXXXXXX")"
dir="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sync-aplicar-perf-dir.XXXXXXXX")"
trap 'rm -rf "$dir" "$bin"' EXIT
cc "${flags[@]}" src/colfileiras.c src/colecoes.c src/fileiras.c tests/dados_ler_estado_stub.c src/catordem.c src/js.c src/redeurl.c src/contalib.c src/vistoep.c tests/sync_aplicar_perf.c -o "$bin"
NV_T_DIR="$dir" "$bin" 2>&1 | grep -vE "^\[(colecoes|collections|fileiras|contalib)\]"
