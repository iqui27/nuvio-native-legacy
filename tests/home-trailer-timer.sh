#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ "$OSTYPE" == darwin* ]]; then
  EMSDK="/Users/hrocha/emsdk/upstream/emscripten"
  PATH="$EMSDK:$PATH" emcc -O0 -std=gnu99 -D__EMSCRIPTEN__ \
    -I/opt/homebrew/include -Isrc \
    -ffunction-sections -fdata-sections \
    src/cwordem.c src/cwretido.c src/buscanorm.c src/homem6.c tests/home_tex_duble.c tests/home-trailer-timer.c tests/amigosfil_stub.c src/trailerfonte.c -Wl,--gc-sections \
    -o ${TMPDIR:-/tmp}/nuvio-home-trailer-timer.js
  node ${TMPDIR:-/tmp}/nuvio-home-trailer-timer.js
else
  echo "home-trailer-timer: host Linux; contrato Emscripten/WGT nao se aplica"
fi
# Native TPK scheduling is a different production branch: no WGT iframe,
# and the real Home source order can be IMDb -> Apple. Only these four units
# are linked; unused UI edges stay uncalled rather than compiling the core.
if [[ "$OSTYPE" == darwin* ]]; then
  SDL_INC="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  LD_DEAD="-Wl,-dead_strip,-undefined,dynamic_lookup"
else
  SDL_INC="-I/usr/include/SDL2"
  LD_DEAD="-Wl,--gc-sections -Wl,--unresolved-symbols=ignore-all"
fi
# shellcheck disable=SC2086
cc -DNV_TPK -O1 -g -Isrc $SDL_INC \
  -Wno-return-stack-address -ffunction-sections -fdata-sections \
  src/cwordem.c src/cwretido.c src/buscanorm.c src/homem6.c tests/home_tex_duble.c tests/home-trailer-timer.c tests/amigosfil_stub.c src/trailerfonte.c \
  $LD_DEAD -o ${TMPDIR:-/tmp}/nuvio-home-trailer-tpk -lm
${TMPDIR:-/tmp}/nuvio-home-trailer-tpk
# shellcheck disable=SC2086
cc -DNV_ANDROID -O1 -Isrc $SDL_INC \
  -ffunction-sections -fdata-sections tests/trailer-android-geometry.c \
  $LD_DEAD -o ${TMPDIR:-/tmp}/nuvio-trailer-android-geometry -lm
${TMPDIR:-/tmp}/nuvio-trailer-android-geometry
if [[ "$OSTYPE" == darwin* ]]; then
  bash tests/video_android_janela.sh
  python3 tests/android_window_ready.py
else
  echo "home-trailer-timer: host Linux; provas Kotlin/Android locais fora deste harness"
fi
