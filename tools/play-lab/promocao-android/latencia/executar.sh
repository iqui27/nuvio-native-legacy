#!/usr/bin/env bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
mkdir -p jars common stubs jvm
source dependencias.sh
if [[ ! -e jvm/compilado ]]; then
    JAVA_TOOL_OPTIONS="-XX:ActiveProcessorCount=1 -XX:+UseSerialGC" bash stubs.sh
    for lado in A B; do
        nice -n 12 "${K2[@]/ActiveProcessorCount=2/ActiveProcessorCount=1}" -classpath "$basecp" -d "jvm/$lado" \
            common/AudioFeedDiagnostics.kt "$lado"/*.kt Medir.kt
    done
    touch jvm/compilado
fi
export CLASSPATH_LAB="jvm/framework:$basecp"
nice -n 12 python3 -B rodadas.py "$@"
