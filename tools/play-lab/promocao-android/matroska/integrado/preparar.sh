#!/usr/bin/env bash
# A e B permanecem congelados. Substitua apenas o leitor M pelo da revisão
# indicada e use o mesmo pedido de ProgressiveMediaPeriod nos três lados.
set -euo pipefail
umask 077
[[ $# == 1 || $# == 2 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO [REVISAO]" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
rev=$(git -C "$base" rev-parse --verify --end-of-options "${2:-HEAD}^{commit}")
bash "$base/../prefixo/preparar.sh" "$1"
cd "$1"
tmp=$(mktemp -d "$PWD/entrada.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
bash "$base/../../preparar.sh" "$tmp/revisao" "$rev"
mv M "$tmp/prototipo"
mv "$tmp/revisao/common" M
python3 -B "$base/pedido.py"
if grep -q 'var fichaDoInicio = false' M/OrigemPlayer.kt; then
    cp "$base/IntegradoTest.kt" .
else
    git -C "$base" show 8dbe6de45:tools/play-lab/promocao-android/matroska/integrado/IntegradoTest.kt > IntegradoTest.kt
    if ! grep -q 'fun fimMkv(' M/HttpPreparo.kt; then
        sed '/^    private val posIndice/,$d' IntegradoTest.kt > "$tmp/inicial"
        { cat "$tmp/inicial"; echo '}'; } > IntegradoTest.kt
    fi
fi
printf '%s\n' "$rev" > revisao.txt
