#!/bin/bash
# Execute somente em uma máquina de compilação com o SDK e o cache Gradle.
set -euo pipefail
umask 077
cd "$(dirname "$0")"
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@17}"
export ANDROID_HOME="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
export PATH="$JAVA_HOME/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
test ! -e PlayLab-4k-loop-v4-release.apk
shasum -a 256 -c readers.sha256
if [[ $1 == --recreate ]]; then bash generate.sh; fi
date -u '+%FT%TZ verify_start'
nice -n 12 python3 -B verify_media.py "$1" >media.json
date -u '+%FT%TZ gradle_start'
bash apk/build-lab.sh
date -u '+%FT%TZ signing_start'
nice -n 12 python3 -B sign.py
date -u '+%FT%TZ verified'
