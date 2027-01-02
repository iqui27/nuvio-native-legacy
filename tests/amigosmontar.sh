#!/bin/bash
# Ordem e conteudo da fileira de amigos "Em alta" (afMontar), sem GL.
#
#   bash tests/amigosmontar.sh          SANITIZE=1
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-amigosmontar.XXXXXX")
trap 'rm -rf "$work"' EXIT
fonte=src/amigosfil_estilos.inc
{ sed -n '/^#define AF_FEED_MAX/,/^static int afPonteOk/p' "$fonte"
  for f in 'void afPrimeiroNome' 'int afEventoElegivel' 'int afEventoGostou' \
           'int afAcharAmigoPorId' 'void afAcumularB' 'void afMontar'; do
    sed -n "/^static $f(.*{\$/,/^}/p" "$fonte"
  done; } > "$work/af.inc"
cc ${flags[@]+"${flags[@]}"} -O1 -g -w -Isrc -DAMIGOS_INC="\"$work/af.inc\"" \
  tests/amigosmontar.c -o "$work/t"
"$work/t"
