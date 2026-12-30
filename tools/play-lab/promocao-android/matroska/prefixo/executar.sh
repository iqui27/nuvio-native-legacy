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
if [[ ! -e source.mkv ]]; then bash gerar.sh; fi
if [[ ! -e trechos.bin ]]; then python3 -B midia.py; fi
if [[ ! -e jvm/compilado ]]; then
    JAVA_TOOL_OPTIONS="-XX:ActiveProcessorCount=1 -XX:+UseSerialGC" bash stubs.sh
    nice -n 12 javac -J-XX:ActiveProcessorCount=1 -proc:none -nowarn --release 17 \
        -cp "$basecp" -d jvm/extrator Extracao.java
    for lado in B M A; do
        nice -n 12 "${K2[@]/ActiveProcessorCount=2/ActiveProcessorCount=1}" \
            -classpath "jvm/extrator:$basecp" -d "jvm/$lado" \
            common/AudioFeedDiagnostics.kt "$lado"/*.kt Medir.kt MedirMkv.kt
    done
    touch jvm/compilado
fi
export CLASSPATH_LAB="jvm/framework:jvm/extrator:$basecp"
if [[ "$1" == "testes" ]]; then
    cp="jvm/M:$junit:$hamcrest:$CLASSPATH_LAB"
    nice -n 12 "${K2[@]/ActiveProcessorCount=2/ActiveProcessorCount=1}" \
        -classpath "$cp" -Xfriend-paths=jvm/M -d jvm/testes controle/*.kt PromocaoTest.kt PrefixoTest.kt
    nice -n 12 java -Djava.net.preferIPv4Stack=true -XX:ActiveProcessorCount=1 -XX:+UseSerialGC -Xmx300m \
        -cp "jvm/testes:$cp" org.junit.runner.JUnitCore \
        space.nuvio.nativelegacy.{Promocao,HttpPreparo,ContinuacaoPreparo,ParaleloCauda,ParaleloDataSource,MediaHttpBudget,MediaHttpBudgetBorrow,Prefixo}Test
else
    nice -n 12 python3 -B serie.py "$@"
    python3 -B analise.py "$1"
fi
