#!/bin/bash
# Colecoes, biblioteca e vistos lidos no fio do sync == lidos no desenho.
# Ver tests/conta_preparar.c.   SANITIZE=1 (ASan+UBSan) | SANITIZE=thread
set -eu
cd "$(dirname "$0")/.."
flags=(-O1 -g -std=gnu11 -DFIL_TESTE -Isrc -Itests -pthread -Wall -Wno-misleading-indentation -Wno-format-truncation -Wno-format-security -Wno-address)
read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
flags+=("${sdl[@]}" ${NV_FLAGS:-})
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer);;
  thread) flags+=(-fsanitize=thread -fno-omit-frame-pointer);;
esac
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-conta-preparar.XXXXXXXX")"
trap 'rm -f "$bin"' EXIT
"${CC:-cc}" "${flags[@]}" src/contalib.c src/vistoep.c src/colfileiras.c src/colecoes.c src/fileiras.c tests/dados_ler_estado_stub.c src/catordem.c src/js.c src/redeurl.c tests/conta_preparar.c -o "$bin"
if [ -n "${NV_BIN:-}" ]; then cp "$bin" "$NV_BIN"; exit; fi
"$bin" >/dev/null
