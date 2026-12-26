#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
TR_DIR=$(mktemp -d "${TMPDIR:-/tmp}"/nuvio-native-trailer.XXXXXX)
trap 'rm -rf "$TR_DIR"' EXIT
if [[ "$OSTYPE" == darwin* ]]; then
  SDL_INC="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  LDFLAGS="-Wl,-dead_strip,-undefined,dynamic_lookup"
else
  SDL_INC="-I/usr/include/SDL2"
  LDFLAGS="-Wl,--gc-sections"
fi
# shellcheck disable=SC2086
cc -DNV_TPK -O1 -g -Isrc $SDL_INC \
  -ffunction-sections -fdata-sections tests/trailer-native-state.c src/trailerfonte.c \
  $LDFLAGS -o "$TR_DIR/test" -lm
"$TR_DIR/test"
