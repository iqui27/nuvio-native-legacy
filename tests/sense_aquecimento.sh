#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes Onda 3 Lote B — aquecimento Trakt/Simkl, durabilidade de importacao,
# Escolha 5 e recomposicao offline da Home.
#   bash tests/sense_aquecimento.sh
#   SANITIZE=1 bash tests/sense_aquecimento.sh
set -euo pipefail
cd "$(dirname "$0")/.."

flags=(-O1 -g -Isrc -pthread -Wall -Wextra -Wno-deprecated-declarations -Wno-format-truncation -Wno-unused-function -Wno-macro-redefined)
if [ "${SANITIZE:-0}" = "1" ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

dir="$(mktemp -d "$TMPDIR/nuvio-sense-aq.XXXXXX")"
trap 'rm -rf "$dir"' EXIT

# O teste usa o parser interno do Simkl sem ligar as operações de rede.
if [ "$(uname -s)" = Darwin ]; then
  gc=(-Wl,-dead_strip)
else
  gc=(-Wl,--gc-sections)
fi
cc "${flags[@]}" -ffunction-sections -fdata-sections \
  -c tests/sense_aquecimento_lote.c -o "$dir/lote.o"

cc "${flags[@]}" -DNV_MAPA_PURO -Werror "${gc[@]}" "$dir/lote.o" \
  tests/sense_aquecimento.c \
  src/farolsinal.c src/farolgosto.c src/farolficha.c src/farolanel.c \
  src/farolconsent.c src/farolrec.c src/faroltexto.c src/mapa.c \
  src/js.c src/senseacao.c -lm -o "$dir/core"
"$dir/core"
falhou=0
for data in 2026-02-09T23:59:59Z '' 2026-02-08T23:59:59Z; do
  TMPDIR="$dir" "$dir/core" inedita "$data" || falhou=1
done
for modo in exclusivo inclusivo; do
  for caso in revisao drama; do
    TMPDIR="$dir" "$dir/core" "$modo" 513 600 0 "$caso" || falhou=1
  done
done
TMPDIR="$dir" "$dir/core" inclusivo 513 600 600 revisao || falhou=1
TMPDIR="$dir" "$dir/core" inclusivo 1 513 0 revisao || falhou=1
TMPDIR="$dir" "$dir/core" exclusivo 513 1 0 revisao || falhou=1
TMPDIR="$dir" "$dir/core" janela-local || falhou=1
test "$falhou" = 0

cc "${flags[@]}" \
  tests/sense_aquecimento_simkl.c \
  src/simklbib.c src/js.c src/traktscrobble.c src/metaep.c -lm -o "$dir/simkl"
"$dir/simkl"

cc "${flags[@]}" -DNV_DESC_MIN_MS=0ull -DNV_MAPA_PURO \
  tests/discovery_boundary_stub.c src/cwordem.c \
  tests/sense_aquecimento_home.c src/homeestado.c src/catalogo.c \
  src/progresso.c src/js.c src/metaep.c src/metaprov.c src/colecoes.c \
  src/redeurl.c src/catordem.c src/cotacat.c \
  src/farol.c src/farolcena.c src/farolrec.c src/farolgosto.c src/farolinfo.c \
  src/farolpeca.c src/faroltexto.c src/farolficha.c src/farolanel.c \
  src/mapa.c src/farolcompor.c -lm -o "$dir/home"
"$dir/home"

echo "sense_aquecimento: tudo ok (SANITIZE=${SANITIZE:-0})"
