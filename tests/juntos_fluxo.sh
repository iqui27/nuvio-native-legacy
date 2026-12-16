#!/bin/bash
# Lobby entry contract and host + two guests through the production sync engine.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 tests/juntos_fluxo_review.py
python3 - <<'PY'
from pathlib import Path
ui = Path('src/juntosui.c').read_text()
entry = ui[ui.index('void juntosui_abrir_folha('):ui.index('// Linhas da folha')]
assert 'abrirSala();' in entry, 'Watch Together must open/preload the lobby immediately'
opening = ui[ui.index('static void abrirSala(void) {'):ui.index('int juntosui_pediu_reproduzir')]
assert 'CAMADA_SALA' in opening, 'preload must retain the lobby'
player = Path('src/player.c').read_text()
assert 'juntos_precarregando()' in player, 'player must prepare paused behind the lobby'
assert 'desenharRostos' not in ui, 'P12 proibe 2a pilula solta de avatares (desenharRostos)'
bolhas = ui.split('static void desenharBolhas(', 1)[1].split('\n}\n', 1)[0]
assert 'gfx_vidro_painel' not in bolhas, 'P12 D-bolhas devem ser sem superficie (sem gfx_vidro_painel)'
assert 'GFX_SOMBRA' in bolhas and '1872.0f' in bolhas and '115.0f' in bolhas, 'P12 D-bolhas devem usar sombra radial em x1872/y115'
assert 'int juntosui_ilha_resumo(' in ui, 'P12 deve expor juntosui_ilha_resumo para a Ilha unica'
print('entry: Detail and episode actions share immediate lobby/preload; player holds pause; P12 D-bolhas sem superficie ok')
PY
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-juntos-flow.XXXXXX")
trap 'rm -rf "$work"' EXIT
san=()
if [ "${SANITIZE:-0}" = 1 ]; then san+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "$(uname -s)" = Darwin ]; then
  inc=(-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -Wl,-dead_strip)
else
  inc=(-Isrc $(pkg-config --cflags sdl2))
  libs=($(pkg-config --libs sdl2) -Wl,--gc-sections -lm -pthread)
  san+=(-DNV_LINUX_DESKTOP)
fi
cc -std=gnu11 -O1 -g "${san[@]}" "${inc[@]}" \
  -ffunction-sections -fdata-sections tests/juntos_fluxo.c src/juntosfonte.c \
  src/juntosmotor.c src/juntosproto.c src/juntossync.c src/js.c tests/nvbackend_stub.c -DNV_REC_URL='"http://fixture.invalid"' \
  "${libs[@]}" -o "$work/flow"
"$work/flow"
node tests/juntos_fluxo.mjs
node --test servidor/juntos/teste-logica.mjs
bash tests/juntos_sim.sh
node tests/tizen-avplay-contract.cjs
cc -fsyntax-only "${san[@]}" src/app.c "${inc[@]}" -Wno-deprecated-declarations
