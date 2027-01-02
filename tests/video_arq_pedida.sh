#!/usr/bin/env bash
# The file's own audio picked while another version played (video.c
# video_escolher_audio_arquivo / arqPropriasBombear): kept by value across a
# reordered reload, dropped on video_parar and on another source.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-video-arq-pedida.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
if [ "$(uname)" = Darwin ]; then
  sdl_flags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2)
  gc=-Wl,-dead_strip
else
  read -r -a sdl_flags <<< "$(pkg-config --cflags --libs sdl2)"
  gc=-Wl,--gc-sections
fi
san=()
if [ "${SANITIZE:-0}" = 1 ]; then san=(-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer); fi
cc -std=c11 -D_GNU_SOURCE -O1 -g -ffunction-sections -fdata-sections "${san[@]}" -Isrc -Itests \
  tests/video_arq_pedida.c src/js.c src/linguas.c src/lsregistro.c src/audioinfo.c src/audioescolha.c src/webosver.c src/cacheboost.c src/farolanel.c src/farolerro.c src/fontesonda.c "$gc" -o "$tmp/test" "${sdl_flags[@]}" -ldl -pthread -lm
"$tmp/test"
