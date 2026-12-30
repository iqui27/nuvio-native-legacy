#!/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@17}"
export ANDROID_HOME="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
export PATH="$JAVA_HOME/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
export NO_PROXY=localhost,127.0.0.1 no_proxy=localhost,127.0.0.1
if [ ! -f source.mkv ]; then bash generate.sh; fi
python3 -B verify.py >results/fixture.json
bash core.sh
bash stubs.sh
bash jbuild.sh
python3 -B run.py Reader 4
python3 -B run.py Matroska 5
python3 -B run.py Invalid 2
python3 -B summary.py
