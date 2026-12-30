#!/usr/bin/env bash
# Executar somente em uma pasta descartável com os arquivos desta prova.
set -euo pipefail
umask 077
ulimit -c 0
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
export TMPDIR="$PWD"
for f in ref base nova amostras .git src tests; do
  [[ ! -e "$f" && ! -L "$f" ]] || { echo "Use uma pasta vazia." >&2; exit 2; }
done
tar --no-same-owner --no-same-permissions -xf fontes.tar
cp -rp ref base
cp -rp ref nova
patch -p1 -d nova --batch <oposicao.patch
echo 'oposicao1' >nova/revisao
sha256sum -c <<'CHECK'
a1f2c4da9bfcab1a7e43d3c92c698f126af2b6e48826d4f8afb0bc1dff2170c8  base/src/faixas.c
814ea7bfa6a4c42a1eb20e3b97c8c66225c41f1d46a8a078d01d9810435781c1  nova/src/faixas.c
CHECK
bash compilar.sh base nova
bash compilar.sh --android base nova
python3 -B gerar.py
python3 -B -m unittest -v test_verificar
python3 -B comparar.py base nova
python3 -B comparar.py --android base nova
bash compilar-controles.sh
python3 -B controles.py
python3 -B contraprovas.py
for alvo in desktop tpk webos; do
  modo="$alvo"
  if [[ "$modo" == desktop ]]; then modo=''; fi
  LEGMEM_ALVO="$modo" bash nova/tests/legmem_ordem.sh >"ordem-$alvo.log"
  awk '/^LEGMEM /{n++;if($3!=$4)err++} END{print FILENAME,n,err+0}' "ordem-$alvo.log"
done
for f in matriz.csv contraprovas.csv amostras/escolhas.csv amostras/escolhas_android.csv; do
  cmp "$f" "provas/$f"
done
