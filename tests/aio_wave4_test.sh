#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-aio-w4.XXXXXX")
pid=""
cleanup() {
  if [ -n "$pid" ]; then kill "$pid" 2>/dev/null || true; wait "$pid" 2>/dev/null || true; fi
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
  tests/aio_wave4_test.c src/aiostreams.c src/aiojson.c src/js.c src/jsw.c src/qr.c src/focus.c \
  -Isrc -o "$work/w4_ui" "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm
"$work/w4_ui"

# Build real libcurl (dlopen via rede.c) + OpenSSL TLS E2E test against live aio_mock_server.py
cc -Wall -Wextra -Werror -Wno-unused-parameter -fsanitize=address,undefined -O1 -g -Isrc -c tests/aio_wave4_net.c -o "$work/w4_net.o"
cc -Wall -Wextra -Werror -Wno-unused-parameter -fsanitize=address,undefined -O1 -g -Isrc -c src/aiostreams.c -o "$work/aiostreams.o"
cc -Wall -Wextra -Werror -Wno-unused-parameter -fsanitize=address,undefined -O1 -g -Isrc -c src/aiojson.c -o "$work/aiojson.o"
cc -fsanitize=address,undefined -O1 -g -Isrc \
  "$work/w4_net.o" "$work/aiostreams.o" "$work/aiojson.o" \
  src/rede.c src/redeurl.c src/js.c src/jsw.c \
  -o "$work/w4_net" "${GC[@]}" "${DL[@]}" -lm -lpthread

ready="$work/ready.env"
python3 tests/aio_mock_server.py --host 127.0.0.1 --port 0 --tls --ready-file "$ready" > "$work/srv.log" 2>&1 &
pid=$!
for _ in $(seq 1 50); do
  [ -s "$ready" ] && break
  sleep 0.1
done
[ -s "$ready" ] || { echo "mock server failed to start" >&2; cat "$work/srv.log" >&2; exit 1; }
source "$ready"
[ -n "${MOCK_URL:-}" ]
"$work/w4_net" "$MOCK_URL" "${MOCK_CERT:-}"
