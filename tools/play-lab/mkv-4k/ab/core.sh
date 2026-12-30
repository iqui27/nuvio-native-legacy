set -euo pipefail
umask 077
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@17}"
export ANDROID_HOME="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
export PATH="$JAVA_HOME/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
python3 -B - <<'PY'
from pathlib import Path
import os
from zipfile import ZipFile
cache=Path(os.environ.get('GRADLE_USER_HOME',Path.home()/'.gradle'))/'caches/modules-2/files-2.1'
target=Path("jars")
def find(name):
    paths=list(cache.glob('*/*/*/*/'+name))
    assert len(paths)==1, (name,paths)
    return paths[0]
for n in ["media3-"+s+"-1.8.0" for s in ["common","container","datasource","exoplayer","extractor","decoder","database"]]:
    file=target/(n+".jar")
    if not file.exists():
        with ZipFile(find(n+".aar")) as z:
            file.write_bytes(z.read("classes.jar"))
for n in ["kotlin-stdlib-2.0.21","kotlin-compiler-embeddable-2.0.21","kotlin-script-runtime-2.0.21","kotlin-reflect-1.6.10","annotations-13.0","kotlinx-coroutines-core-jvm-1.6.4","trove4j-1.0.20200330","okhttp-4.12.0","okio-jvm-3.6.0","guava-33.3.1-android","annotation-jvm-1.8.1","failureaccess-1.0.2"]:
    file=target/(n+".jar")
    if not file.exists(): file.symlink_to(find(n+".jar"))
PY
android=$ANDROID_HOME/platforms/android-35/android.jar
basecp=$(printf "%s:" jars/{media3-*,kotlin-stdlib-*,okhttp-*,okio-*,guava-*,annotation-*,failureaccess-*}.jar)$android
K2=(java -Xmx400m -XX:ActiveProcessorCount=2 -XX:+UseSerialGC -XX:TieredStopAtLevel=1 -cp "jars/*" org.jetbrains.kotlin.cli.jvm.K2JVMCompiler -no-reflect -no-stdlib -nowarn -jvm-target 17)
cat >common/AudioFeedDiagnostics.kt <<'KOTLIN'
package space.nuvio.nativelegacy
internal object AudioFeedDiagnostics { @Volatile var enabled = false }
KOTLIN
for mode in before after fixed;do
  "${K2[@]}" -classpath "$basecp" -d "$mode/product" common/*.kt "$mode/ParaleloDataSource.kt"
done
printf '%s' "$basecp" >jvm/basecp
