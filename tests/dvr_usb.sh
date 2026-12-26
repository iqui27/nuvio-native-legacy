#!/bin/bash
# Gravacoes no pendrive: partes e continuacao nesta TV (dvr_usb.c). Com
# DVR=dvr_smb roda o teste do espelhamento com a mesma ligacao.
set -eu
cd "$(dirname "$0")/.."
T=${DVR:-dvr_usb}
M=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-$T.XXXXXX")
trap 'chmod -R u+w "$M"; rm -rf "$M"' EXIT
flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip -Wl,-undefined,dynamic_lookup); else flags+=(-Wl,--gc-sections -ldl); fi
[ -n "${SANITIZE:-}" ] && flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
[ "$T" = dvr_usb ] && flags+=("-DDVR_PARTE_MAX=(188*400)" -Wl,--wrap=statvfs)
cc -O1 -g -w tests/$T.c src/dvr.c src/proxyts.c src/usbsonda.c src/dados.c src/rede.c src/redeurl.c src/stream_parse.c \
  src/cachemarca.c src/dobra.c src/fontefiltro.c src/linguas.c src/js.c src/badges.c -Isrc -I/opt/homebrew/include \
  -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2 -lz -lpthread "${flags[@]}" -o "$M/t"
"$M/t" "$M"
