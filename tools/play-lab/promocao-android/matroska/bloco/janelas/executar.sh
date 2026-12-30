#!/usr/bin/env bash
# No host de ensaio. Os CSVs e a mídia são sempre locais e privados.
set -euo pipefail
umask 077
[[ $# == 1 || $# == 2 ]] || exit 2
remux=""
if [[ $# == 2 ]]; then
    [[ "$1" == preparar || "$1" == vincular_alta ]] || exit 2
    remux=$(cd "$2" && pwd -P)
fi
cd "$(dirname "$0")"
mkdir -p jars common stubs jvm
source dependencias.sh
case "$1" in
    preparar)
        if [[ -n "$remux" ]]; then
            for nome in source final frente; do
                test -s "$remux/$nome.mkv"
                if [[ ! -e "$nome.mkv" ]]; then ln -s "$remux/$nome.mkv" .; fi
            done
        fi
        if [[ ! -e source.mkv ]]; then bash gerar.sh; fi
        nice -n 12 python3 -B remux.py
        nice -n 12 python3 -B referencia.py
        JAVA_TOOL_OPTIONS="-XX:ActiveProcessorCount=1 -XX:+UseSerialGC" bash stubs.sh
        nice -n 12 javac -J-XX:ActiveProcessorCount=1 -proc:none -nowarn --release 17 \
            -cp "$basecp" -d jvm/extrator ExtracaoBloco.java
        nice -n 12 "${K2[@]/ActiveProcessorCount=2/ActiveProcessorCount=1}" \
            -classpath "jvm/extrator:$basecp" -d jvm/R \
            common/AudioFeedDiagnostics.kt R/*.kt ServidorBloco.kt MedirBloco.kt Faixas.kt
        touch jvm/compilado
        exit 0 ;;
esac
test -e jvm/compilado
export CLASSPATH_LAB="jvm/framework:jvm/extrator:jvm/R:$basecp"
case "$1" in
    vincular_alta)
        [[ -n "$remux" ]] || exit 2
        mkdir -m700 alta
        for arquivo in final.mkv final.layout ordem.bin; do
            test -s "$remux/$arquivo"
            ln -s "$remux/$arquivo" "alta/$arquivo"
        done ;;
    controles.csv|janelas.csv|mkv.csv|--verificar)
        nice -n 12 python3 -S -B serie.py "$1"
        if [[ "$1" == *.csv ]]; then python3 -S -B analise.py "$1"; fi ;;
    *)
        echo "Uso: bash $0 {preparar [LAB_REMUX] | vincular_alta DIRETORIO | --verificar | controles.csv | janelas.csv | mkv.csv}" >&2
        exit 2 ;;
esac
