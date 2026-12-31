#!/bin/bash
# Posição realmente enviada ao host da reabertura. Sem TV, rede ou espera.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/tpk-mkvfix-busca.XXXXXX")
trap 'rm -rf "$work"' EXIT
san=()
if [[ ${SANITIZE:-0} == 1 ]]; then
  san+=(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
fi
rc=0
for mode in '' '-DNV_TPK40'; do
  ${CC:-cc} -O1 -g -Wall -DNV_TPK $mode -DNV_DOADOR_TEST -DSDL_GetTicks=relogioMkvfix \
    -Isrc -I/opt/homebrew/include $(sdl2-config --cflags) ${san[@]+"${san[@]}"} \
    tests/tpk_mkvfix_busca.c tests/mkvfix_mp4_stub.c src/video_tpk.c src/tpk45.c \
    src/dts/doador_tpk.c tests/doador_tpk_stub.c src/audioext.c src/vazao.c src/velocidade.c \
    src/faixasmkv.c src/audioinfo.c src/audioescolha.c src/mkv.c src/capmkv.c \
    tests/capmkv_stub.c tests/dts_tpk_stub.c src/farolerro.c src/farolanel.c src/fontesonda.c \
    -lpthread $(sdl2-config --libs) -lm -o "$work/test"
  "$work/test" || rc=1
done
exit "$rc"
