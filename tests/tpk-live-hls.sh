#!/bin/bash
# Offline regression against the real TPK backend, no provider requests.
set -euo pipefail
cd "$(dirname "$0")/.."
san=()
if [[ ${SANITIZE:-0} == 1 ]]; then san=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tpk-live.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
cc "${san[@]}" -O1 -g -Wall -DNV_TPK -I/opt/homebrew/include -Isrc tests/tpk-live-hls.c tests/dts_tpk_stub.c src/tpk45.c -DNV_DOADOR_TEST src/dts/doador_tpk.c src/farolerro.c src/farolanel.c src/fontesonda.c tests/doador_tpk_stub.c src/audioext.c src/mkvfix.c -DNV_MKVFIX_SEM_REDE src/velocidade.c src/video_modo.c src/faixasmkv.c src/audioinfo.c src/audioescolha.c src/linguas.c \
  $(sdl2-config --cflags --libs) -lpthread "${flags[@]}" -o "$work/test"
"$work/test"
