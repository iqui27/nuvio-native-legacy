#!/bin/bash
# "Continuar assistindo" refeita sem segurar a trava do catalogo. Ver tests/cwtrava.c.
#   SANITIZE=1 (ASan+UBSan) | NV_BANCADA=1 (so mede a espera do desenho)
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-cwtrava.XXXXXXXX")"
trap 'rm -f "$bin"' EXIT
"${CC:-cc}" ${flags[@]+"${flags[@]}"} -DNV_CAT_TEST_CW_MEIO=nv_cat_teste_cw_meio \
  "${CATALOGO_C:-src/catalogo.c}" tests/cwtrava.c tests/catalogo_boundary_stub.c \
  -Isrc -o "$bin" -O1 -g -pthread -Wall -Wno-deprecated-declarations -Wno-macro-redefined -Wno-format-truncation
"$bin" >/dev/null
