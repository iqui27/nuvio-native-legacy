#!/bin/bash
# O ponto pela legenda (src/pontoleg.c): contratos, a inversa do mapa do
# AutoSync e o corpus sintetico. Falha com um unico aceite errado.
# SEMENTES=n por caso (padrao 40; 6 com SANITIZE), a partir de DESDE (padrao 0); CASO=texto roda so os casos com esse nome;
# VERBOSO=1 mostra cada rodada; SANITIZE=1 liga ASan/UBSan.
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -euo pipefail
cd "$(dirname "$0")/.."
D=$(mktemp -d "$TMPDIR/nuvio-pontoleg.XXXXXX")
trap 'rm -rf "$D"' EXIT
flags=(); padrao=40
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all); padrao=6; fi
# o motor e C99 e nao puxa nada do app
cc -std=c99 -D_GNU_SOURCE -Isrc -O2 -Wall -Wextra -Werror -c src/pontoleg.c -o "$D/pontoleg.o"
if nm -u "$D/pontoleg.o" | grep -E 'SDL_|rede_|player_|gl[A-Z]'; then echo "pontoleg deixou de ser puro"; exit 1; fi
cc ${flags[@]+"${flags[@]}"} -Isrc -O2 -g -Wall -Wextra src/pontoleg.c src/autosync.c src/legenda.c src/assrender.c src/assperf.c \
  src/asspeso.c src/assfios.c tests/pontoleg.c -pthread -lm -o "$D/teste"
"$D/teste" "${SEMENTES:-$padrao}" ${VERBOSO:+v}
