#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-atraso.XXXXXX")
trap 'rm -rf "$dir"' EXIT
if [[ $(uname) == Darwin ]]; then
  jdk=${JAVA_HOME:-$(/usr/libexec/java_home)}
  flags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -I"$jdk/include/darwin" -Wl,-dead_strip)
else
  jdk=${JAVA_HOME:-$(dirname "$(dirname "$(readlink -f "$(command -v javac)")")")}
  flags=(-I/usr/include/SDL2 -I"$jdk/include/linux" -Wl,--gc-sections)
fi
cc -O1 -Isrc -I"$jdk/include" -ffunction-sections -fdata-sections "${flags[@]}" \
  tests/android_atraso_memoria.c src/video_modo.c src/farolerro.c src/farolanel.c src/fontesonda.c src/atrasosaida.c \
  -lpthread -lm -o "$dir/test"
cd "$dir"
./test gravar
./test restaurar
