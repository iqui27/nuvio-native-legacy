#!/bin/bash
# Janela crash-journal-sync com restart de processo real e transporte ficticio.
# Uso: diariosyncw.sh [caminho-alternativo-de-diario.c]
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
DIARIO_SRC="${1:-src/diario.c}"
out="${TMPDIR:-/tmp}/nuvio-diariosyncw-tests"
cc ${flags[@]+"${flags[@]}"} "$DIARIO_SRC" src/diarionomes.c src/js.c src/jsw.c tests/diariosyncw.c tests/dados_ler_estado_stub.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations -DNV_REC_URL='"https://test.invalid"'
SYNCW_DIR="${TMPDIR:-/tmp}/syncw-run"
rm -rf "$SYNCW_DIR"; mkdir -p "$SYNCW_DIR"
export SYNCW_DIR
"$out" 1
"$out" 2

# verificacao decisiva: DEPOIS do arranque da fase 2 tem que existir POST do
# lote com a ultima nota aceita (8), o titulo, a data e a conta/perfil certos
CAP="$SYNCW_DIR/dados/captura.txt"
pos2=$(awk '/== fase2-arranque ==/,0' "$CAP")
echo "$pos2" | grep -q '"chave":"tt6601"' || { echo "FALHOU: payload sem o titulo tt6601"; exit 1; }
echo "$pos2" | grep -q '"quando":1790400000' || { echo "FALHOU: payload sem a data da ocorrencia"; exit 1; }
echo "$pos2" | grep -q '"nota10":8' || { echo "FALHOU: payload sem a ultima nota aceita (8)"; exit 1; }
echo "$pos2" | grep -q 'Bearer tok-conta-ficticia' || { echo "FALHOU: envio sem a conta"; exit 1; }
echo "$pos2" | grep -q 'X-Nuvio-Perfil: 2' || { echo "FALHOU: envio sem o perfil"; exit 1; }
# e nao pode reenviar a nota velha 5 depois do arranque
if echo "$pos2" | grep -q '"nota10":5'; then echo "FALHOU: reenviou nota substituida"; exit 1; fi
echo "diariosyncw: OK — payload com titulo, data, conta/perfil e ultima nota aceita"
