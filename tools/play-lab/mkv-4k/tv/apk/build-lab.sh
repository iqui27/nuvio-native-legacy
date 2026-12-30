#!/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
case ${1:-} in after|fixed) variant=$1 ;; *) echo "Use after ou fixed."; exit 2 ;; esac
mkdir -p generated/{control,candidate}
for file in ../before/ParaleloDataSource.kt ../common/ExtratoresSemRange.kt;do
  awk 'NR == 1 && /^package space.nuvio.nativelegacy$/ {print "package space.nuvio.playlab.control";print "import space.nuvio.nativelegacy.*";next} {print}' "$file" >"generated/control/${file##*/}"
done
cp "../$variant/ParaleloDataSource.kt" generated/candidate/
export JAVA_HOME=/opt/homebrew/opt/openjdk@17
export ANDROID_HOME="$HOME/Library/Android/sdk"
export PATH="$JAVA_HOME/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
gradles=("$HOME"/.gradle/wrapper/dists/gradle-8.9-bin/*/gradle-8.9/bin/gradle)
[ -x "${gradles[0]}" ]
exec "${gradles[0]}" --offline --no-daemon --max-workers 2 --console=plain :app:assembleRelease
