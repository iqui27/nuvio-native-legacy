#!/usr/bin/env bash
# Reproduz a série física usando o leitor integrado compilado na bancada de ICY.
set -euo pipefail
umask 077
[[ $# == 3 ]] || { echo "Uso: bash $0 LAB_REMUX LAB_INTEGRADO ARQUIVO_NOVO" >&2; exit 2; }
remux=$(cd "$1" && pwd -P)
produto=$(cd "$2" && pwd -P)
destino=$(cd "$(dirname "$3")" && pwd -P)/$(basename "$3")
test ! -e "$destino" && test -f "$remux/jvm/compilado" && test -f "$produto/jvm/compilado" || exit 1
test "$(cat "$produto/revisao.txt")" = 2df47e742da4454b719df002759f78cd65287243
test "$(shasum -a256 "$produto/M/OrigemPlayer.kt" | cut -d' ' -f1)" = 1a3da817d363be61b3cba5dd67c02ce579682d9249ceb2d96beb72c0e9cec142
test "$(shasum -a256 "$produto/M/HttpPreparo.kt" | cut -d' ' -f1)" = f8ab3b776f8fd0a8cbed90a4fcb281d69c5ec82cf95818b1317603ef6aaef75b
for nome in PassivoMedidor MediaHttpBudget ThumbnailTimeline ProgressiveBodyReader ParaleloDataSource; do
    cmp "$remux/B/$nome.kt" "$produto/M/$nome.kt"
done
cmp "$remux/source.mkv" "$produto/source.mkv"
tmp=$(mktemp -d "$(dirname "$destino")/fisico.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
pacote=space/nuvio/nativelegacy
mkdir -p jars common "adaptador/$pacote"
source "$remux/dependencias.sh"
# O classpath exclui completamente jvm/B, exceto pelas classes do servidor físico.
cp "$remux/jvm/B/$pacote"/{MedirFisicoKt*,MedirKt,Midia,Pedido,Servidor}.class "adaptador/$pacote/"
test -f "$produto/jvm/M/$pacote/OrigemPlayer\$InicioMkv.class"
for nome in final frente; do
    ln -s "$remux/$nome.mkv" .
    ln -s "$remux/$nome.layout" .
done
export CLASSPATH_LAB="adaptador:$produto/jvm/M:$remux/jvm/extrator:$remux/jvm/framework:$basecp"
nice -n 12 python3 -B "$remux/serie.py" "$destino"
python3 -B "$remux/analise.py" "$destino"
