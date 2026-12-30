#!/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@17}"
export ANDROID_HOME="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
export PATH="$JAVA_HOME/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
for file in avc.mkv avc.mp4 hevc.mkv avc_nob.mkv; do
    test -s "app/src/main/assets/$file"
done
gradles=("${GRADLE_USER_HOME:-$HOME/.gradle}"/wrapper/dists/gradle-8.9-bin/*/gradle-8.9/bin/gradle)
test -x "${gradles[0]}"
exec nice -n 12 "${gradles[0]}" --offline --no-daemon --max-workers 2 --console=plain :app:assembleRelease
