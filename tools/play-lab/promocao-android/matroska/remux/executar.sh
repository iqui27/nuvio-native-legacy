#!/usr/bin/env bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
mkdir -p jars common stubs jvm
source dependencias.sh
if [[ ! -e source.mkv ]]; then bash gerar.sh; fi
nice -n 12 python3 -B remux.py
if [[ ! -e jvm/compilado ]]; then
    JAVA_TOOL_OPTIONS="-XX:ActiveProcessorCount=1 -XX:+UseSerialGC" bash stubs.sh
    nice -n 12 javac -J-XX:ActiveProcessorCount=1 -proc:none -nowarn --release 17 \
        -cp "$basecp" -d jvm/extrator ExtracaoFisica.java
    nice -n 12 "${K2[@]/ActiveProcessorCount=2/ActiveProcessorCount=1}" \
        -classpath "jvm/extrator:$basecp" -d jvm/B \
        common/AudioFeedDiagnostics.kt B/*.kt Medir.kt MedirFisico.kt
    touch jvm/compilado
fi
export CLASSPATH_LAB="jvm/framework:jvm/extrator:jvm/B:$basecp"
nice -n 12 python3 -B serie.py "$@"
python3 -B analise.py "$1"
