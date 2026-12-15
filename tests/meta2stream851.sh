#!/bin/bash
# /meta sintetico -> parser de producao -> cat_id_stream -> pedido /stream,
# antes e depois do patch do fallback (issue #851, caso misto).
set -eu
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-meta2stream.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-O1 -g -Isrc -I/usr/include/SDL2 -Wall -Wno-deprecated-declarations -Wno-macro-redefined)
compilar() {
  cc ${flags[@]+"${flags[@]}"} "$1" src/cwordem.c tests/meta2stream851.c src/cotacat.c \
    src/js.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c \
    src/metaep.c tests/discovery_boundary_stub.c \
    -o "$2" -ffunction-sections -fdata-sections -Wl,--gc-sections 2>>"$work/build.log"
}
# DEPOIS: catalogo.c da arvore (com o patch)
compilar src/catalogo.c "$work/depois"
# ANTES: catalogo.c do HEAD (sem o patch), copiado para compilar o mesmo simbolo
git show HEAD:src/catalogo.c > "$work/catalogo_antes.c" 2>/dev/null || git show iqui/integracao/2.1:src/catalogo.c > "$work/catalogo_antes.c"
compilar "$work/catalogo_antes.c" "$work/antes" || { echo "build antes falhou — ver $work/build.log"; exit 1; }
echo "== ANTES (sem patch) =="
"$work/antes" 2>/dev/null | grep -v perf
echo "== DEPOIS (com patch) =="
"$work/depois" 2>/dev/null | grep -v perf
