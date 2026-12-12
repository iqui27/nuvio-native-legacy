#!/bin/bash
# No TV: the deferred track selection of the .tpk, step by step.
#
# Pins the split the fix relies on: choices made before playback stay in the
# app, audio leaves on the first tick, the subtitle waits out the player's
# settle window, and a change during playback goes out immediately. Runs
# video_tpk.c against a fake host (same path as tpk-roi.sh).
#
# Costs ~3 s of real clock (the settle window is awaited with SDL_Delay), and
# needs no network, no GL and no device.
set -eu
cd "$(dirname "$0")/.."
san=()
if [[ ${SANITIZE:-0} == 1 ]]; then san=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
SDL="-I/opt/homebrew/include $(sdl2-config --cflags) $(sdl2-config --libs)"
cc "${san[@]}" -O1 -g -Wall -DNV_TPK -DLEG_SEM_CUE_MS=1000u -Isrc tests/tpk-escolha.c src/video_tpk.c src/tpk45.c -DNV_DOADOR_TEST src/dts/doador_tpk.c src/farolerro.c src/farolanel.c src/fontesonda.c tests/doador_tpk_stub.c src/audioext.c src/video_modo.c src/mkvfix.c -DNV_MKVFIX_SEM_REDE src/vazao.c src/velocidade.c src/faixasmkv.c src/audioinfo.c src/audioescolha.c src/mkv.c src/capmkv.c tests/capmkv_stub.c tests/dts_tpk_stub.c -lpthread $SDL -o "${TMPDIR:-/tmp}/nuvio-tpk-escolha"
"${TMPDIR:-/tmp}/nuvio-tpk-escolha"
