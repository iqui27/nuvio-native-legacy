#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-quadrotv.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
unset QTV_OUTRA_PARTIDA
compilar() {
  "${CC:-cc}" -std=c11 -Wall -Wextra -Werror -O2 -Isrc -I/opt/homebrew/include tests/quadrotv.c "$@"
}
compilar -o "$tmp/quadrotv"
"$tmp/quadrotv"
"$tmp/quadrotv" log > "$tmp/inteiro"
compilar -DNV_TPK -DNV_LAB_QUADRO_TV_CAP=4096 -o "$tmp/tizen"
"$tmp/tizen" log > "$tmp/longo"
python3 -I -B tools/quadrotv.py "$tmp/longo" --csv "$tmp/longo.csv"
test "$(wc -l < "$tmp/longo.csv")" -eq 4097
compilar -DNV_ANDROID -o "$tmp/android"
NUVIO_CACHE_ROOT="$tmp/sem-diretorio" "$tmp/android" log > "$tmp/alternativo"
cmp "$tmp/inteiro" "$tmp/alternativo"
mkdir "$tmp/quadrotv.log"
NUVIO_CACHE_ROOT="$tmp" "$tmp/android" log > "$tmp/falha"
cmp "$tmp/inteiro" "$tmp/falha"
test ! -e "$tmp/quadrotv.log.tmp"
rmdir "$tmp/quadrotv.log"
QTV_OUTRA_PARTIDA=1 NUVIO_CACHE_ROOT="$tmp" "$tmp/android" log > "$tmp/anterior"
NUVIO_CACHE_ROOT="$tmp" "$tmp/android" log > "$tmp/marcador"
grep -Fxq '[qtv1-arquivo] fim 12003 1539' "$tmp/marcador"
tail -n +2 "$tmp/quadrotv.log" > "$tmp/conteudo"
cmp "$tmp/inteiro" "$tmp/conteudo"
test ! -e "$tmp/quadrotv.log.tmp"
python3 -I -B tools/quadrotv.py "$tmp/inteiro" --csv "$tmp/serie.csv"
python3 -I -B tools/quadrotv.py "$tmp/quadrotv.log" --marcador "$tmp/marcador" --csv "$tmp/android.csv"
cmp "$tmp/serie.csv" "$tmp/android.csv"
recusar() {
  if python3 -I -B tools/quadrotv.py "$@" --csv "$tmp/invalido.csv" > /dev/null 2>&1; then
    echo "Sessão inválida aceita" >&2
    exit 1
  fi
  test ! -e "$tmp/invalido.csv"
}
recusar "$tmp/quadrotv.log"
cat "$tmp/marcador" "$tmp/marcador" > "$tmp/duplo"
for marca in anterior duplo; do
  recusar "$tmp/quadrotv.log" --marcador "$tmp/$marca"
done
recusar "$tmp/inteiro" --marcador "$tmp/marcador"
for campo in 7 10 11 24 25 26 27 28; do
  awk -F, -v col="$campo" 'BEGIN{OFS=","} NR==9{$col=col==10?2:99999} {print}' "$tmp/inteiro" > "$tmp/adulterado"
  recusar "$tmp/adulterado"
done
cut -d, -f1-24 "$tmp/inteiro" > "$tmp/curto"
recusar "$tmp/curto"
sed '1s/ 28$//' "$tmp/curto" > "$tmp/anterior24"
python3 -I -B tools/quadrotv.py "$tmp/anterior24" --csv "$tmp/anterior24.csv"
cut -d, -f1-24 "$tmp/serie.csv" > "$tmp/serie24.csv"
cmp "$tmp/serie24.csv" "$tmp/anterior24.csv"
awk -F, 'NR == 2 && $9 != -1 { exit 1 }
         NR == 2 && ($25 != 100 || $26 != 4 || $27 != 13003000 || $28 != 5) { exit 1 }
         NR == 3 && ($9 != 16000 || $11 != 8000 || $13 != 11990) { exit 1 }
         NR >= 4 && NR <= 6 && $9 != -1 { exit 1 }
         NR == 5 && ($11 != -1 || $12 != 12000) { exit 1 }
         END { if (NR != 513) exit 1 }' "$tmp/serie.csv"
for trecho in '1d' '90d' '$d' '8p' '9s/,16000,/,-1,/'; do
  sed "$trecho" "$tmp/inteiro" > "$tmp/incompleto"
  recusar "$tmp/incompleto"
done
echo "PASS quadrotv CSV"
