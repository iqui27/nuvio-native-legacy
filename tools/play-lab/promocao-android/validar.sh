#!/usr/bin/env bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
source dependencias.sh
cache="${GRADLE_USER_HOME:-$HOME/.gradle}/caches/modules-2/files-2.1"
junit=$(find "$cache/junit/junit/4.13.2" -name junit-4.13.2.jar | head -1)
hamcrest=$(find "$cache/org.hamcrest/hamcrest-core/1.3" -name hamcrest-core-1.3.jar | head -1)
test -s "$junit" && test -s "$hamcrest" || exit 1
bash stubs.sh
cp="$junit:$hamcrest:$basecp"
"${K2[@]}" -classpath "$cp" -d jvm/product common/*.kt controle/*.kt PromocaoTest.kt
java -Djava.net.preferIPv4Stack=true -XX:ActiveProcessorCount=2 -XX:+UseSerialGC -Xmx300m \
    -cp "jvm/framework:jvm/product:$cp" org.junit.runner.JUnitCore \
    space.nuvio.nativelegacy.{Promocao,HttpPreparo,ContinuacaoPreparo,ParaleloCauda,ParaleloDataSource,MediaHttpBudget,MediaHttpBudgetBorrow}Test
