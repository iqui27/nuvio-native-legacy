#!/usr/bin/env bash
# Apenas JVM, dependências locais. Não invoca Gradle nem cria APK.
set -euo pipefail
umask 077
cd "$(dirname "$0")"
test -s origem.json && test ! -e resultados
export PYTHONDONTWRITEBYTECODE=1
python3 -B - <<'PY'
from pathlib import Path
import hashlib, json
dados = json.loads(Path("origem.json").read_text())
assert dados["revisao"] == "4dfdf63fb9905c58faaaee0507b4934dda975091"
for nome, h in dados["bancada"].items():
    p = Path(nome)
    assert p.is_file() and not p.is_symlink() and p.resolve().is_relative_to(Path.cwd())
    assert hashlib.sha256(p.read_bytes()).hexdigest() == h, nome
print("Cópia K conferida", len(dados["bancada"]))
PY
mkdir -m 700 jars stubs jvm
source dependencias.sh
# LivePlaylistDataSource usa a anotação local que também entra no APK Android.
python3 -B - <<'PY'
from pathlib import Path
import io, os
from zipfile import ZipFile
cache = Path(os.environ.get("GRADLE_USER_HOME", Path.home()/".gradle"))/"caches/modules-2/files-2.1"
alvo = Path("jars/annotation-experimental.jar")
for aar in sorted(cache.glob("androidx.annotation/annotation-experimental/*/*/*.aar"), reverse=True):
    with ZipFile(aar) as z:
        jar = z.read("classes.jar")
    with ZipFile(io.BytesIO(jar)) as z:
        if "androidx/annotation/OptIn.class" not in z.namelist():
            continue
    alvo.write_bytes(jar)
    print("Anotação de compilação", aar.name)
    break
if not alvo.is_file():
    raise ValueError("Falta annotation-experimental no cache local do SDK")
PY
basecp="$basecp:jars/annotation-experimental.jar"
bash stubs.sh
"${K2[@]}" -classpath "$basecp" -d jvm/produto common/*.kt InitAdaptativo.kt
java -Djava.net.preferIPv4Stack=true -Djava.net.useSystemProxies=false \
     -XX:ActiveProcessorCount=1 -XX:+UseSerialGC -Xmx240m \
     -cp "jvm/framework:jvm/produto:$basecp" space.nuvio.nativelegacy.InitAdaptativoKt resultados
cp origem.json resultados/
python3 -B - <<'PY'
from pathlib import Path
import hashlib,json
hashes = {p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(Path("jars").glob("*.jar"))}
Path("resultados/dependencias.json").write_text(json.dumps(hashes,sort_keys=True,indent=2) + "\n")
PY
python3 -B conferir.py resultados
