#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
extra=()
if [ "$(uname -s)" = Darwin ]; then
  # O ld do Xcode atual nao vincula weak_import indefinido em executavel;
  # -U devolve o simbolo fraco como NULL em runtime, como o weak do ELF no Linux.
  extra+=(-Wl,-U,_ajustes_bitstream_codec)
fi
cc -std=c11 -Wall -Wextra -Werror -Isrc tests/audio_regional.c \
  src/audioescolha.c src/audioinfo.c src/linguas.c ${extra[@]+"${extra[@]}"} -o "${TMPDIR:-/tmp}/nuvio-audio-regional"
"${TMPDIR:-/tmp}/nuvio-audio-regional"
echo "audio_regional.sh: ok"
