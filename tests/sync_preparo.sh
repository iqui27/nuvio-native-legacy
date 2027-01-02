#!/bin/bash
# O ciclo de sync inteiro, lendo no fio e adotando no desenho. Ver tests/sync_preparo.c.
#   SANITIZE=1 (ASan+UBSan) | SANITIZE=thread
set -eu
cd "$(dirname "$0")/.."
flags=(-O1 -g -std=gnu11 -Isrc -Itests -pthread -Wall -Wno-misleading-indentation -Wno-format-truncation -Wno-address -Wno-unused-function -Wno-unused-parameter)
read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
flags+=("${sdl[@]}")
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer);;
  thread) flags+=(-fsanitize=thread -fno-omit-frame-pointer);;
esac
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-sync-preparo.XXXXXXXX")"
dir="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sync-preparo-dir.XXXXXXXX")"
trap 'rm -rf "$bin" "$dir"' EXIT
"${CC:-cc}" "${flags[@]}" src/sync.c tests/stub_contapend.c src/contalib.c src/vistoep.c src/colecoes.c src/colfileiras.c src/fileiras.c tests/dados_ler_estado_stub.c \
  src/redeurl.c src/catordem.c src/catordemcache.c src/contacache.c src/js.c src/jsw.c tests/sync_preparo.c -o "$bin"
if [ -n "${NV_BIN:-}" ]; then cp "$bin" "$NV_BIN"; exit; fi
NV_T_DIR="$dir" "$bin" >/dev/null
