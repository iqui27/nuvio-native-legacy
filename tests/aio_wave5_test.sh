#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-aio-w5.XXXXXX")
pid1=""
pid2=""
cleanup() {
  for p in "$pid1" "$pid2"; do
    if [ -n "$p" ]; then kill "$p" 2>/dev/null || true; wait "$p" 2>/dev/null || true; fi
  done
  rm -rf "$work"
}
trap cleanup EXIT

if [ "$(uname -s)" = "Darwin" ]; then
  GC=(-ffunction-sections -fdata-sections -Wl,-dead_strip)
  SDL_C=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  SDL_L=(-L/opt/homebrew/lib -lSDL2)
  DL=()
else
  GC=(-ffunction-sections -fdata-sections -Wl,--gc-sections)
  SDL_C=($(pkg-config --cflags sdl2))
  SDL_L=($(pkg-config --libs sdl2))
  DL=(-ldl)
fi

cc -Wall -Wextra -Werror -Wno-unused-parameter -Wno-unused-function -fsanitize=address,undefined -O1 -g \
  tests/aio_wave5_test.c src/aiostreams.c src/aiojson.c src/js.c src/jsw.c src/qr.c src/focus.c \
  -Isrc -o "$work/w5_ui" "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm
"$work/w5_ui"

# Build real .wgt (__EMSCRIPTEN__) degradation suite for all Waves 4-5 UI/edit actions
cc -Wall -Wextra -Werror -Wno-unused-parameter -Wno-unused-function -fsanitize=address,undefined -O1 -g \
  -D__EMSCRIPTEN__ -DWAVE5_WGT \
  tests/aio_wave5_test.c src/aiostreams.c src/aiojson.c src/js.c src/jsw.c src/qr.c src/focus.c \
  -Isrc -o "$work/w5_wgt" "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm
"$work/w5_wgt"

# Build real libcurl + OpenSSL TLS E2E test against live aio_mock_server.py (normal + --force-proxy)
cc -Wall -Wextra -Werror -Wno-unused-parameter -fsanitize=address,undefined -O1 -g -Isrc -c tests/aio_wave5_net.c -o "$work/w5_net.o"
cc -Wall -Wextra -Werror -Wno-unused-parameter -fsanitize=address,undefined -O1 -g -Isrc -c src/aiostreams.c -o "$work/aiostreams.o"
cc -Wall -Wextra -Werror -Wno-unused-parameter -fsanitize=address,undefined -O1 -g -Isrc -c src/aiojson.c -o "$work/aiojson.o"
cc -fsanitize=address,undefined -O1 -g -Isrc \
  "$work/w5_net.o" "$work/aiostreams.o" "$work/aiojson.o" \
  src/rede.c src/redeurl.c src/js.c src/jsw.c \
  -o "$work/w5_net" "${GC[@]}" "${DL[@]}" -lm -lpthread

ready1="$work/ready1.env"
python3 tests/aio_mock_server.py --host 127.0.0.1 --port 0 --tls --ready-file "$ready1" > "$work/srv1.log" 2>&1 &
pid1=$!

ready2="$work/ready2.env"
python3 tests/aio_mock_server.py --host 127.0.0.1 --port 0 --tls --force-proxy --ready-file "$ready2" > "$work/srv2.log" 2>&1 &
pid2=$!

for _ in $(seq 1 50); do
  [ -s "$ready1" ] && [ -s "$ready2" ] && break
  sleep 0.1
done
[ -s "$ready1" ] && [ -s "$ready2" ] || { echo "mock servers failed to start" >&2; cat "$work/srv1.log" "$work/srv2.log" >&2; exit 1; }

source "$ready1"
URL1="$MOCK_URL"
CERT1="${MOCK_CERT:-}"
unset MOCK_URL MOCK_CERT MOCK_PORT
source "$ready2"
URL2="$MOCK_URL"
CERT2="${MOCK_CERT:-}"
"$work/w5_net" "$URL1" "$CERT1" "$URL2" "$CERT2"
