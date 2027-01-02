#!/bin/bash
# colfileiras_sincronizar pulada/por hash == a de antes. Ver tests/colfileiras_equiv.c.
set -eu
cd "$(dirname "$0")/.."
flags=(-O1 -g -std=gnu11 -DFIL_TESTE -Isrc -pthread -Wall -Wno-misleading-indentation -Wno-format-truncation -Wno-format-security)
# ajustes.h (via fileiras.c) inclui <SDL2/SDL.h>: so o cabecalho, sem link.
read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
flags+=("${sdl[@]}")
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-colfileiras-equiv.XXXXXXXX")"
trap 'rm -f "$bin"' EXIT
cc "${flags[@]}" src/colfileiras.c src/colecoes.c src/fileiras.c tests/dados_ler_estado_stub.c src/catordem.c src/js.c src/redeurl.c tests/colfileiras_equiv.c -o "$bin"
"$bin" >/dev/null
