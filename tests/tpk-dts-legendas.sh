#!/bin/bash
# No TV: the subtitle menu while DTS/TrueHD is converted on the .tpk (see the
# top of tests/tpk-dts-legendas.c). Fake host, fake converter, hand-built MKV
# header; no network, no GL, no device.
set -eu
cd "$(dirname "$0")/.."
san=()
if [[ ${SANITIZE:-0} == 1 ]]; then san=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
SDL="-I/opt/homebrew/include $(sdl2-config --cflags) $(sdl2-config --libs)"
cc "${san[@]}" -O1 -g -Wall -DNV_TPK -Isrc tests/tpk-dts-legendas.c src/video_tpk.c src/tpk45.c -DNV_DOADOR_TEST src/dts/doador_tpk.c src/farolerro.c src/farolanel.c src/fontesonda.c tests/doador_tpk_stub.c src/audioext.c src/video_modo.c src/mkvfix.c -DNV_MKVFIX_SEM_REDE src/vazao.c src/velocidade.c src/faixasmkv.c src/audioinfo.c src/audioescolha.c src/mkv.c src/capmkv.c -lpthread $SDL -o "${TMPDIR:-/tmp}/nuvio-tpk-dts-legendas"
"${TMPDIR:-/tmp}/nuvio-tpk-dts-legendas"
