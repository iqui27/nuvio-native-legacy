#!/usr/bin/env bash
# Ensaio opcional. Exige a compilação de executar.sh e FFmpeg já instalado.
set -euo pipefail
umask 077
cd "$(dirname "$0")"
export PYTHONDONTWRITEBYTECODE=1
test -d jvm/produto && test -d resultados && test ! -e resultados/extrator.csv
source dependencias.sh
python3 -B gerar.py midia
mkdir -m 700 jvm/extra
cat >stubs/Pair.java <<'JAVA'
package android.util;
public class Pair<F, S> {
    public final F first;
    public final S second;
    public Pair(F a, S b) { first=a; second=b; }
    public static <A, B> Pair<A,B> create(A a, B b) { return new Pair<>(a,b); }
    public int hashCode() { return java.util.Objects.hashCode(first) ^ java.util.Objects.hashCode(second); }
    public boolean equals(Object x) {
        if (!(x instanceof Pair)) return false;
        Pair<?,?> y=(Pair<?,?>)x;
        return java.util.Objects.equals(first,y.first) && java.util.Objects.equals(second,y.second);
    }
}
JAVA
javac -J-XX:ActiveProcessorCount=1 -proc:none -nowarn --release 17 \
    -cp "$basecp" -d jvm/extra stubs/Pair.java ExtratorInit.java
"${K2[@]}" -classpath "jvm/extra:jvm/produto:$basecp" \
    "-Xfriend-paths=$PWD/jvm/produto" -d jvm/fmp4 Fragmentos.kt
java -Djava.net.preferIPv4Stack=true -Djava.net.useSystemProxies=false \
     -XX:ActiveProcessorCount=1 -XX:+UseSerialGC -Xmx240m \
     -cp "jvm/framework:jvm/extra:jvm/produto:jvm/fmp4:$basecp" \
     space.nuvio.nativelegacy.FragmentosKt midia resultados
cp midia/init.json resultados/
python3 -B conferir.py resultados --extrator
