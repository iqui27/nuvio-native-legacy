#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-partida.XXXXXX")
trap 'rm -rf "$dir"' EXIT
if [[ $(uname) = Darwin ]]; then
  jdk=${JAVA_HOME:-/opt/homebrew/opt/openjdk@17}
  if [[ ! -f "$jdk/include/jni.h" ]]; then jdk=$(/usr/libexec/java_home); fi
  flags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -I"$jdk/include/darwin" -Wl,-dead_strip)
else
  jdk=${JAVA_HOME:-$(dirname "$(dirname "$(readlink -f "$(command -v javac)")")")}
  flags=(-I/usr/include/SDL2 -I"$jdk/include/linux" -Wl,--gc-sections)
fi
cc -std=gnu11 -O1 -ffunction-sections -fdata-sections -Isrc -I"$jdk/include" "${flags[@]}" \
  tests/video_android_partida.c src/streamfit.c src/vazao.c -lpthread -lm -o "$dir/test"
"$dir/test"
