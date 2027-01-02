#!/bin/bash
# Verify Tizen 6.0/6.5 runtime gate vs 7.0+/unknown (shared NV_TPK) and
# unconditional gate in dedicated NV_TPK40 against real src/video_tpk.c.
set -eu
cd "$(dirname "$0")/.."
flags=()
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
  thread) flags+=(-fsanitize=thread) ;;
esac
SDL_CFLAGS="-I/opt/homebrew/include $(sdl2-config --cflags)"
SDL_LIBS="$(sdl2-config --libs)"
DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tpk-60-65-gate.XXXXXX")
trap 'rm -rf "$DIR"' EXIT

for mode in '' '-DNV_TPK40'; do
  tag="${mode:-shared}"
  ${CC:-cc} -O1 -g -Wall -Wextra -Werror -DNV_TPK $mode -Isrc $SDL_CFLAGS ${flags[@]+"${flags[@]}"} \
    -c tests/tpk_60_65_gate.c -o "$DIR/gate-$tag.o"
  ${CC:-cc} -O1 -g -Wall -DNV_TPK $mode -DNV_MKVFIX_SEM_REDE -Isrc $SDL_CFLAGS \
    ${flags[@]+"${flags[@]}"} \
    "$DIR/gate-$tag.o" src/video_tpk.c src/tpk45.c -DNV_DOADOR_TEST src/dts/doador_tpk.c tests/doador_tpk_stub.c src/audioext.c src/mkvfix.c src/vazao.c src/velocidade.c \
    src/faixasmkv.c src/audioinfo.c src/audioescolha.c src/mkv.c src/capmkv.c \
    tests/capmkv_stub.c tests/dts_tpk_stub.c src/farolerro.c src/farolanel.c \
    src/fontesonda.c -lpthread $SDL_LIBS -o "$DIR/test-$tag"
  "$DIR/test-$tag"
done
