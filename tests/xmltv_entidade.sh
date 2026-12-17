#!/bin/bash
# Entidades numericas de xmltv_desentidade: surrogate vira UTF-8 invalido.
#   TMPDIR=/caminho SANITIZE=1 bash tests/xmltv_entidade.sh
set -eu
cd "$(dirname "$0")/.."
san="${SANITIZE:-1}"
flags=(-Wall -Wextra -Werror -O1 -g -std=gnu11 -Isrc)
case "$san" in
  0) ;;
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
  *) echo "xmltv_entidade: SANITIZE desconhecido: $san" >&2; exit 2 ;;
esac
bin="${TMPDIR:-/tmp}/nuvio-xmltv-entidade"
cc "${flags[@]}" tests/xmltv_entidade.c src/xmltv.c -lz -o "$bin"
ASAN_OPTIONS=detect_leaks=0 "$bin"
