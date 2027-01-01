#!/bin/bash
# Qualidade adaptavel: o lado do player, com a JNI falsa (sem JVM, sem TV).
#   bash tests/video_android_adaptavel.sh      (SANITIZE=1 for ASan/UBSan)
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-video-android-qa.XXXXXX")
trap 'rm -rf "$dir"' EXIT
if [ "$(uname)" = Darwin ]; then
  jdk=$(/usr/libexec/java_home); so=darwin; corte=-Wl,-dead_strip
else
  jdk=${JAVA_HOME:-$(dirname "$(dirname "$(readlink -f "$(command -v javac)")")")}; so=linux; corte=-Wl,--gc-sections
fi
flags=(-O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -I/usr/include/SDL2
  -I"$jdk/include" -I"$jdk/include/$so" -Wno-deprecated-declarations -Wno-macro-redefined)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" -ffunction-sections -fdata-sections tests/video_android_adaptavel.c src/video_modo.c \
  src/farolerro.c src/farolanel.c src/fontesonda.c \
  "$corte" -lpthread -o "$dir/test"
"$dir/test"
