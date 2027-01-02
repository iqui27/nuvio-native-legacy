#!/bin/bash
# Regressao TASK-195: leak de JNI globalref no init da ponte com casca velha.
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-gref195.XXXXXX")
trap 'rm -rf "$dir"' EXIT
jdk=${JAVA_HOME:-$(/usr/libexec/java_home 2>/dev/null || echo /opt/homebrew/opt/openjdk)}
flags=(-O1 -g -w -ffunction-sections -fdata-sections -Isrc
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2
  -I"$jdk/include" -I"$jdk/include/darwin")
linker=-Wl,--gc-sections
if [ "$(uname -s)" = Darwin ]; then linker=-Wl,-dead_strip; fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/video_android_gref195.c \
  src/video_modo.c src/farolerro.c src/farolanel.c src/fontesonda.c \
  $linker -lpthread -o "$dir/teste" 2>"$dir/cc.log" || { cat "$dir/cc.log"; exit 1; }
"$dir/teste"
echo "video_android_gref195.sh: ok"
