#!/usr/bin/env bash
# No host de ensaio. Os CSVs e a mídia são sempre locais e privados.
set -euo pipefail
umask 077
[[ $# == 1 || $# == 2 ]] || exit 2
remux=""
if [[ $# == 2 ]]; then
    [[ "$1" == preparar ]] || exit 2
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
            common/AudioFeedDiagnostics.kt R/*.kt ServidorBloco.kt MedirBloco.kt Janelas.kt
        touch jvm/compilado
        exit 0 ;;
    gerar_alta)
        mkdir -p alta
        cp gerar_alta.sh fixture.py server.py verify.py remux_alta.py referencia.py alta/
        cd alta
        if [[ ! -e source.mkv ]]; then bash gerar_alta.sh; fi
        nice -n 12 python3 -B remux_alta.py
        nice -n 12 python3 -B referencia.py
        exit 0 ;;
esac
test -e jvm/compilado
export CLASSPATH_LAB="jvm/framework:jvm/extrator:jvm/R:$basecp"
case "$1" in
    perfis.csv)
        nice -n 12 python3 -S -B perfis.py --medir perfis.csv ;;
    janelas.csv)
        set -o noclobber
        nice -n 12 java -Djava.net.preferIPv4Stack=true -XX:ActiveProcessorCount=1 \
            -XX:+UseSerialGC -XX:TieredStopAtLevel=1 -Xms96m -Xmx384m -cp "$CLASSPATH_LAB" \
            space.nuvio.nativelegacy.JanelasKt > janelas.csv
        python3 -S -B janelas.py janelas.csv ;;
    regular.csv|alta.csv|controles.csv|--verificar|--verificar-alta)
        nice -n 12 python3 -S -B serie.py "$1"
        if [[ "$1" == *.csv ]]; then python3 -S -B analise.py "$1"; fi ;;
    *)
        echo "Uso: bash $0 {preparar [LAB_REMUX] | gerar_alta | perfis.csv | --verificar | --verificar-alta | janelas.csv | controles.csv | regular.csv | alta.csv}" >&2
        exit 2 ;;
esac
