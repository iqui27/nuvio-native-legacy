#!/bin/bash
# Real src/video_android.c and src/audioext.c with a fake JNI: another version's audio.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-video-android-doador.XXXXXX")
trap 'rm -rf "$dir"' EXIT
jdk=$(/usr/libexec/java_home)
flags=(-O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2
  -I"$jdk/include" -I"$jdk/include/darwin" -Wno-deprecated-declarations -Wno-macro-redefined)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" -ffunction-sections -fdata-sections tests/video_android_doador.c src/audioext.c src/video_modo.c \
  src/farolerro.c src/farolanel.c src/fontesonda.c \
  -Wl,-dead_strip -lpthread -lm -o "$dir/test"
"$dir/test"
