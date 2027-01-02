#!/bin/bash
# The episode name on Simkl's next episode of a regular show: Simkl's own answer
# and the show's sheet, through the real simkl.c and trakt.c. No network.
#
#   bash tests/simkl_next_up_name.sh
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-simkl-name-XXXXXX")
trap 'rm -rf "$tmp"' EXIT
# Most of trakt.c is not used here, so what only that part needs is left out.
strip=-Wl,-dead_strip
if [ "$(uname -s)" != Darwin ]; then strip=-Wl,--gc-sections; fi
inc="-Isrc"
if [ -d /opt/homebrew/include ]; then inc="$inc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"; fi
if command -v sdl2-config >/dev/null; then inc="$inc $(sdl2-config --cflags)"; fi
cc -DSMK_BIB_FRESCA=0 -O1 -g -Wall -Wextra -ffunction-sections -fdata-sections $strip $inc \
  -Wno-deprecated-declarations -Wno-macro-redefined -Wno-unused-function -Wno-unused-variable \
  src/simkl.c src/simklbib.c src/js.c src/traktscrobble.c src/metaep.c src/trakt.c \
  tests/simkl_next_up_name.c -o "$tmp/test" -lpthread -lm
"$tmp/test"
