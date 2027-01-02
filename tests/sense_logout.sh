#!/bin/bash
# Logout com dados temporários e sem rede, com e sem sofá ativo.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sense-logout.XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
flags=(-O1 -g -pthread -Wall -Wextra -DNV_DESKTOP_UI)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi
cc "${flags[@]}" -Isrc tests/sense_logout.c src/sensesofa.c \
  src/sessao.c src/perfis.c src/perfilinfantil.c src/admin.c src/dados.c \
  src/js.c src/jsw.c src/farolgosto.c -lm -o "$tmp/sense_logout"
for caso in sem-sofa sofa-ativo; do
  mkdir "$tmp/$caso"
  HOME="$tmp/$caso" NV_CAPTURA=1 NUVIO_DADOS="$tmp/$caso" "$tmp/sense_logout" "$tmp/$caso" "$caso"
done
