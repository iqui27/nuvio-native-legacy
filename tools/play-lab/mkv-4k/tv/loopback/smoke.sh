#!/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@17}"
export ANDROID_HOME="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
export PATH="$JAVA_HOME/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
classes=apk/app/build/tmp/kotlin-classes/release
test -s "$classes/space/nuvio/playlab/ab301226/LoopServer.class"
mkdir -p stubs jvm/framework jvm/test jars
bash stubs.sh
python3 -B - <<'PY'
from pathlib import Path
from zipfile import ZipFile
import os
cache=Path(os.environ.get("GRADLE_USER_HOME",Path.home()/".gradle"))/"caches/modules-2/files-2.1"
def cached(name):
    files=list(cache.glob("*/*/*/*/"+name))
    if len(files)!=1: raise ValueError("Dependência inacessível "+name)
    return files[0]
for name in ("common","datasource","exoplayer","decoder","container","extractor","database"):
    stem="media3-"+name+"-1.8.0"
    with ZipFile(cached(stem+".aar")) as z:
        Path("jars",stem+".jar").write_bytes(z.read("classes.jar"))
jars=["kotlin-stdlib-2.0.21","guava-33.3.1-android","annotation-jvm-1.8.1","failureaccess-1.0.2"]
Path("jvm/deps").write_text(os.pathsep.join(str(cached(x+".jar")) for x in jars))
PY
cp="$classes:jvm/framework:jars/*:$(cat jvm/deps):$ANDROID_HOME/platforms/android-35/android.jar"
nice -n 15 javac -J-Xmx192m -J-XX:ActiveProcessorCount=1 --release 17 -proc:none -nowarn -classpath "$cp" -d jvm/test Smoke.java
nice -n 15 java -Xmx240m -XX:ActiveProcessorCount=2 -XX:+UseSerialGC -XX:TieredStopAtLevel=1 -cp "jvm/test:$cp" space.nuvio.playlab.ab301226.Smoke
