#!/bin/bash
# No TV: the .tpk player gets the TorBox CDN link (see the top of
# tests/tpk-cdn.c). Fake host, fake resolver; no network, no GL, no device.
set -eu
cd "$(dirname "$0")/.."
san=()
if [[ ${SANITIZE:-0} == 1 ]]; then san=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
SDL="-I/opt/homebrew/include $(sdl2-config --cflags) $(sdl2-config --libs)"
for flag in '' '-DNV_TPK40'; do
  extra=()
  if [[ $flag == '-DNV_TPK40' ]]; then extra=(-DTPK_RELAY_SILENCA_MS=350); fi
  cc ${san[@]+"${san[@]}"} -O1 -g -Wall -DNV_TPK $flag ${extra[@]+"${extra[@]}"} -DNV_TEST_DIRECT_CDN -Isrc tests/tpk-cdn.c src/video_tpk.c src/tpk45.c -DNV_DOADOR_TEST src/dts/doador_tpk.c src/farolerro.c src/farolanel.c src/fontesonda.c tests/doador_tpk_stub.c src/audioext.c src/mkvfix.c src/queda.c src/vazao.c src/velocidade.c src/faixasmkv.c src/audioinfo.c src/audioescolha.c src/mkv.c src/capmkv.c -lpthread $SDL -o "${TMPDIR:-/tmp}/nuvio-tpk-cdn"
  "${TMPDIR:-/tmp}/nuvio-tpk-cdn"
done
