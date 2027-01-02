#!/bin/bash
# F11 Jellyfin against a local fake server (tests/jellyfin_server.py).
#   bash tests/jellyfin.sh
#   SANITIZE=1 bash tests/jellyfin.sh         # ASan + UBSan
#   SANITIZE=thread bash tests/jellyfin.sh    # ThreadSanitizer
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-jellyfin.XXXXXX")
srv=""
trap '[ -z "$srv" ] || kill "$srv" 2>/dev/null || true; rm -rf "$tmp"' EXIT
python3 -B tests/jellyfin_server.py "$tmp/port" &
srv=$!
for _ in $(seq 50); do [ -s "$tmp/port" ] && break; sleep 0.1; done
test -s "$tmp/port"
base=$(sed -n '1p' "$tmp/port")
mkdir -p "$tmp/dados"
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Werror -Isrc -pthread)
# streams.h includes <SDL2/SDL.h> (types only; SDL is not linked).
flags+=(-I/opt/homebrew/include)
if command -v sdl2-config >/dev/null; then
  # shellcheck disable=SC2207
  flags+=($(sdl2-config --cflags) -I"$(sdl2-config --prefix)/include")
fi
# rede.c calls diagnostico.c through a weak symbol; ld on macOS has to be told.
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-U,_diagnostico_vazao_viva); else flags+=(-ldl); fi
if [ "${SANITIZE:-${NV_SANITIZERS:-0}}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "${SANITIZE:-0}" = thread -o "${NV_TSAN:-0}" = 1 ]; then flags+=(-fsanitize=thread -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" tests/jellyfin.c tests/jellyfin_aio_protocol.c src/jellyfin.c src/srvidx.c src/rede.c src/redeurl.c src/js.c src/jsw.c src/srvcache.c src/srvsetup_net.c \
  -lz -o "$tmp/teste"
mkdir -p "$tmp/dados-aio"
"$tmp/teste" "$base" "$tmp/dados-aio" aio >> "$tmp/log" 2>&1 || { cat "$tmp/log"; exit 1; }
"$tmp/teste" "$base" "$tmp/dados" >> "$tmp/log" 2>&1 || { cat "$tmp/log"; exit 1; }
# Restart: Quick Connect saves the long token, a fresh process signs in with it.
mkdir -p "$tmp/dados-qc"
for modo in qc-save qc-reload; do
  "$tmp/teste" "$base" "$tmp/dados-qc" "$modo" >> "$tmp/log" 2>&1 || { cat "$tmp/log"; exit 1; }
done
# tests/servidores_log.sh collects every server test's log and scans it.
if [ -n "${NV_SRV_LOG:-}" ]; then cat "$tmp/log" >> "$NV_SRV_LOG"; fi
# Logs carry operation/status/latency only: no token, password or media path.
if grep -E 'pwtoken|qctoken|api_key|ApiKey|Token=|quoted|/srv/private|/mnt/private|QcSecret|aio-fixture-' "$tmp/log"; then
  echo 'secret leaked into the log' >&2; exit 1
fi
grep -c '^\[jellyfin\]' "$tmp/log" | sed 's/^/jellyfin log lines: /'
tail -n 5 "$tmp/log" | grep -v '^\[jellyfin\]' || true
