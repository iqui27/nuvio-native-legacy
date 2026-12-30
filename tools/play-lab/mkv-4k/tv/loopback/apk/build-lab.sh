#!/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@17}"
export ANDROID_HOME="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
export PATH="$JAVA_HOME/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
test -s app/src/main/assets/avc.mkv
mkdir -p generated/{control,candidate}
for file in ../before/ParaleloDataSource.kt ../common/ExtratoresSemRange.kt; do
    awk 'NR == 1 && /^package space.nuvio.nativelegacy$/ {print "package space.nuvio.playlab.control";print "import space.nuvio.nativelegacy.*";next} {print}' "$file" >"generated/control/${file##*/}"
done
cp ../fixed/ParaleloDataSource.kt generated/candidate/
gradles=("${GRADLE_USER_HOME:-$HOME/.gradle}"/wrapper/dists/gradle-8.9-bin/*/gradle-8.9/bin/gradle)
test -x "${gradles[0]}"
exec nice -n 12 "${gradles[0]}" --offline --no-daemon --max-workers 2 --console=plain :app:assembleRelease
