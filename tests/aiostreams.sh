#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-aio.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ ! -f src/aiostreams.h ]; then echo 'FAIL: AIOStreams contract missing'; exit 1; fi
if [ "$(uname -s)" = "Darwin" ]; then
  GC=(-ffunction-sections -fdata-sections -Wl,-dead_strip)
  SDL_C=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  SDL_L=(-L/opt/homebrew/lib -lSDL2)
  LIVE_L=(-pthread)
else
  GC=(-ffunction-sections -fdata-sections -Wl,--gc-sections)
  SDL_C=($(pkg-config --cflags sdl2))
  SDL_L=($(pkg-config --libs sdl2))
  LIVE_L=(-pthread -ldl -lm)
fi
if [ "${SANITIZE:-0}" = 1 ]; then GC+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc tests/aiostreams.c src/aiostreams.c src/js.c src/stream_parse.c src/cachemarca.c src/dobra.c src/fontefiltro.c src/linguas.c src/badges.c -Isrc -o "$work/test" -O1 -g \
  "${GC[@]}" "${SDL_C[@]}" -lm
"$work/test"
cc tests/aiostreams_ui.c src/aiostreams.c src/aiojson.c src/js.c src/jsw.c src/qr.c src/focus.c -Isrc -o "$work/ui" -O1 -g \
  "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm
"$work/ui"
cc tests/aiopair_tv.c src/aiostreams.c src/js.c src/jsw.c -Isrc -o "$work/pair" -O1 -g \
  "${GC[@]}"
"$work/pair" > "$work/pair.log"
if grep -qE 'synthetic-password|sample-uuid|Authorization:|instance\.invalid' "$work/pair.log"; then
  echo 'FAIL: pairing logged sensitive data'; exit 1
fi
cat "$work/pair.log"
node tests/aiopair.mjs
cc tests/aiopair_qr.c src/qr.c -Isrc -o "$work/qr" -O1 -g \
  "${GC[@]}" -Wno-deprecated-declarations "${SDL_C[@]}" "${SDL_L[@]}" -lm
"$work/qr"
openssl req -x509 -newkey rsa:2048 -nodes -days 1 -subj /CN=localhost \
  -addext subjectAltName=DNS:localhost -keyout "$work/key.pem" -out "$work/cert.pem" > "$work/cert.log" 2>&1
cc tests/aiopair_live.c src/rede.c src/redeurl.c src/aiostreams.c src/js.c src/jsw.c -Isrc -o "$work/live" -O1 -g \
  "${GC[@]}" "${LIVE_L[@]}"
node tests/aiopair_live.mjs "$work/live" "$work"
bash tests/aiojson.sh
bash tests/aio_session.sh
bash tests/aio_wave4_test.sh
bash tests/hub_aiostreams_lote1.sh
bash tests/aio_wave5_test.sh
python3 - <<'PY'
from pathlib import Path
source = Path('src/aiostreamsui.c').read_text()
workspace = source.split('static void workspace(void) {', 1)[1].split('if (pagina == TITULO)', 1)[0]
assert 'dashboard();' in workspace and 'sidebar();' in workspace
assert 'T21_VEIL' not in workspace
assert '#define HUB_RAIL_X' in source and 'HUB_RAIL_W           88.0f' in source
assert 'HUB_LIST_W           (704.0f + HUB_SOBRA)' in source and 'HUB_INSP_W           856.0f' in source
assert 'HUB_W1WJJ_ACT_SLOT_H 72.0f' in source and 'HUB_W1WJJ_BTN_H      60.0f' in source
assert '"aj_lock"' in source and '150.0f}, 1' in source
assert 'Connect with UUID and password' not in source
print('aiostreams HUB-1 dashboard: trilho de 88, ilhas de 704+856, W1WJJ 12+60=72')
PY
