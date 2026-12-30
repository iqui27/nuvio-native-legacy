#!/usr/bin/env bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
mkdir -p jars common stubs jvm
source dependencias.sh
if [[ ! -e source.mkv ]]; then bash gerar.sh; fi
if [[ ! -e trechos.bin ]]; then python3 -B midia.py; fi
if [[ ! -e jvm/compilado ]]; then
    JAVA_TOOL_OPTIONS="-XX:ActiveProcessorCount=1 -XX:+UseSerialGC" bash stubs.sh
    nice -n 12 javac -J-XX:ActiveProcessorCount=1 -proc:none -nowarn --release 17 \
        -cp "$basecp" -d jvm/extrator Extracao.java
    for lado in A B; do
        nice -n 12 "${K2[@]/ActiveProcessorCount=2/ActiveProcessorCount=1}" \
            -classpath "jvm/extrator:$basecp" -d "jvm/$lado" \
            common/AudioFeedDiagnostics.kt "$lado"/*.kt Medir.kt MedirMkv.kt
    done
    touch jvm/compilado
fi
export CLASSPATH_LAB="jvm/framework:jvm/extrator:$basecp"
nice -n 12 python3 -B rodadas.py "$@"
python3 -B resumir.py "$1"
