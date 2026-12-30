#!/usr/bin/env bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
mkdir -p jars common stubs jvm
source dependencias.sh
cache="${GRADLE_USER_HOME:-$HOME/.gradle}/caches/modules-2/files-2.1"
junit=$(find "$cache/junit/junit/4.13.2" -name junit-4.13.2.jar | head -1)
hamcrest=$(find "$cache/org.hamcrest/hamcrest-core/1.3" -name hamcrest-core-1.3.jar | head -1)
test -s "$junit" && test -s "$hamcrest" || exit 1
export CLASSPATH_LAB="jvm/framework:$junit:$hamcrest:$basecp"
if [[ ! -e jvm/compilado ]]; then
    JAVA_TOOL_OPTIONS="-XX:ActiveProcessorCount=1 -XX:+UseSerialGC" bash stubs.sh
    for lado in B J; do
        nice -n 12 "${K2[@]/ActiveProcessorCount=2/ActiveProcessorCount=1}" -classpath "$junit:$hamcrest:$basecp" \
            -d "jvm/$lado" common/AudioFeedDiagnostics.kt "$lado"/*.kt Medir.kt PromocaoTest.kt controle/*.kt
    done
    touch jvm/compilado
fi
if [[ "$1" == "testes" ]]; then
    rc=0
    for lado in B J; do
        echo "$lado"
        nice -n 12 java -Djava.net.preferIPv4Stack=true -XX:ActiveProcessorCount=1 -XX:+UseSerialGC -Xmx280m \
            -cp "jvm/$lado:$CLASSPATH_LAB" org.junit.runner.JUnitCore \
            space.nuvio.nativelegacy.{Promocao,HttpPreparo,ContinuacaoPreparo,ParaleloCauda,ParaleloDataSource,MediaHttpBudget,MediaHttpBudgetBorrow}Test || rc=1
    done
    exit "$rc"
fi
nice -n 12 python3 -B rodar.py "$@"
