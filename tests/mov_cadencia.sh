#!/bin/bash
# O mesmo movimento em 24, 30, 50, 60 e 120 Hz e com quadros irregulares.
set -eu
cd "$(dirname "$0")/.."
bin=$(mktemp "${TMPDIR:-/tmp}/nuvio-mov-cadencia.XXXXXX")
trap 'rm -f "$bin"' EXIT
read -r -a sdl <<< "$(pkg-config --cflags sdl2 2>/dev/null || true)"   # so os tipos de ajustes.h
cc tests/mov_cadencia.c -Isrc -I/opt/homebrew/include ${sdl[@]+"${sdl[@]}"} -o "$bin" -O1 -g -Wall -Wextra -lm
"$bin"
# A mola da ilha mora em anim.h: nenhuma copia volta a dividir o quadro por quatro,
# e nenhuma aproximacao volta a usar `dt * k` cru preso em 1.
if grep -rnE 'h = dt \* 0\.25f|\(dt \* [0-9.]+f > 1\.0f|MovClamp\(dt \* [0-9.]+f' src; then
  echo "FALHA: passo que depende da taxa de atualizacao" >&2; exit 1
fi
echo "ok: sem passo dependente da taxa em src/"
