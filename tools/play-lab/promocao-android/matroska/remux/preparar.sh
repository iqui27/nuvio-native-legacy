#!/usr/bin/env bash
# Separa B, o servidor de laboratório e as ferramentas para o remux físico.
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
mkdir -m 700 -- "$1"
cd "$1"
tmp=$(mktemp -d "$PWD/extrair.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
bash "$base/../preparar.sh" "$tmp/ab"
mv "$tmp/ab"/{B,Medir.kt,dependencias.sh,stubs.sh,fixture.py,verify.py,server.py,gerar.sh} .
cp "$base"/{MedirFisico.kt,ExtracaoFisica.java,executar.sh,remux.py,serie.py,analise.py} .
# Mesmos pacotes, atraso e limite do servidor de referência.
python3 -B - <<'PY'
from pathlib import Path
p = Path("Medir.kt")
s = p.read_text()
for a, b in [
    ("private const val TOTAL = 5_490_455_272L", "private val TOTAL get() = Midia.total"),
    ("private const val INDICE = 2_497\n", ""),
    ("val inicio: Long, val instante: Long", "val inicio: Long, val fim: Long, val instante: Long"),
    ("Pedido(inicio, System.nanoTime())", "Pedido(inicio, fim, System.nanoTime())"),
]:
    if s.count(a) != 1:
        raise RuntimeError("Servidor de referência mudou")
    s = s.replace(a, b)
p.write_text(s)
PY
