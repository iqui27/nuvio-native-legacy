#!/usr/bin/env bash
set -euo pipefail
umask 077
[[ $# == 1 || $# == 2 ]] || { echo "Uso: bash $0 CSV_NOVO [LAB_REMUX]" >&2; exit 2; }
remux=""
if [[ $# == 2 ]]; then remux=$(cd "$2" && pwd -P); fi
cd "$(dirname "$0")"
mkdir -p jars common stubs jvm
source dependencias.sh
if [[ ! -e jvm/compilado ]]; then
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
        common/AudioFeedDiagnostics.kt R/*.kt ServidorBloco.kt MedirBloco.kt
    touch jvm/compilado
fi
export CLASSPATH_LAB="jvm/framework:jvm/extrator:jvm/R:$basecp"
nice -n 12 python3 -B serie.py "$1"
if [[ "$1" != "--verificar" ]]; then python3 -B analise.py "$1"; fi
