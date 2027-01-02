#!/bin/bash
# Voz cancelada no Explorar volta de onde abriu (Achados ou Climas), por ESC e
# pelo cancelamento assincrono. Liga so explorar.c de producao (gc-sections,
# como tests/addonurl.sh); o resto e duble em tests/explorar_voz_volta.c.
#   bash tests/explorar_voz_volta.sh             (ASan+UBSan, o padrao)
#   SANITIZE=0 bash tests/explorar_voz_volta.sh
set -eu
cd "$(dirname "$0")/.."
flags=()
case "${SANITIZE:-1}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined) ;;
  0) ;;
  *) echo "explorar_voz_volta: SANITIZE desconhecido" >&2; exit 2 ;;
esac
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-explorar-voz.XXXXXX")
trap 'rm -rf "$work"' EXIT
"${CC:-cc}" ${flags[@]+"${flags[@]}"} -Wall -Wextra -O1 -g \
  -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
  -Isrc -I/usr/include/SDL2 -ffunction-sections -fdata-sections -Wl,--gc-sections \
  tests/explorar_voz_volta.c src/explorar.c -lpthread -lm -o "$work/teste"
"$work/teste"
echo "explorar_voz_volta: tudo ok (SANITIZE=${SANITIZE:-1})"
