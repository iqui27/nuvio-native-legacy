#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cat > "$tmp/check.c" <<'C'
#include "player_pacing.h"
#include <assert.h>
int main(void) {
  assert(!player_ui_frame(0, 30, 10));
  assert(!player_ui_frame(1, 1, 0));
  assert(!player_ui_frame(1, 1, 1)); /* hole plus its scissored clear */
  assert(player_ui_frame(1, 2, 0)); /* controls, clock, toast or subtitle */
  assert(player_ui_frame(1, 1, 2)); /* non-rectangular UI beyond hole clear */
  assert(player_ui_frame(1, 0, 1));
  assert(player_frame_wait(0, 0) == 0);
  assert(player_frame_wait(1, 0) == 16);
  assert(player_frame_wait(1, 10) == 6);
  assert(player_frame_wait(1, 16) == 0);
  assert(player_frame_wait(1, 200) == 0);
  /* Same bare hole twice: the second is not presented; anything else is. */
  assert(player_skip_present(1, 0, 1, 7u, 7u));
  assert(!player_skip_present(1, 0, 0, 7u, 7u)); /* first bare frame after UI */
  assert(!player_skip_present(1, 1, 1, 7u, 7u)); /* subtitle, OSD, toast */
  assert(!player_skip_present(1, 0, 1, 7u, 8u)); /* hole moved (zoom, aspect) */
  assert(!player_skip_present(0, 0, 1, 7u, 7u)); /* player closed */
  assert(!player_skip_present(1, 0, 1, 0u, 0u)); /* rounded or no hole */
  /* The UI asks for the panel rate over a preview or controls, never over a bare film. */
  assert(player_ui_wants_rate(1, 0, 0));  /* guide preview, trailer behind Home */
  assert(player_ui_wants_rate(1, 1, 1));  /* controls, mini guide */
  assert(!player_ui_wants_rate(1, 1, 0)); /* bare film: panel follows the film */
  assert(!player_ui_wants_rate(0, 0, 0));
  assert(!player_ui_wants_rate(0, 1, 1)); /* no video, nothing to outvote */
  return 0;
}
C
for platform in NV_WEBOS NV_TPK NV_ANDROID __EMSCRIPTEN__; do
  cc -std=c99 -Wall -Wextra -Werror -D"$platform" -Isrc "$tmp/check.c" -o "$tmp/check"
  "$tmp/check"
done
python3 - <<'PY'
from pathlib import Path
s = Path('src/main.c').read_text()
assert 'player_ui_frame(player_aberto(), gfx_n_rect, gfx_n_outros)' in s
assert 'nv_ceder_quadro(playerUi)' in s
assert 'SDL_GL_SetSwapInterval(playerClockUi ? 0 : 1)' in s
assert 'player_frame_wait(playerClockUi,' in s
assert 'if (quadros > 20 || dtms > 1000.0)' not in s
assert 'if (player_skip_present(player_aberto(), playerUi, ultimoNu, gfx_furo_assin, ultimoFuro))' in s
assert 'swapInt.ult = 0.0;' in s
assert 'SDL_Delay(16);' in s
assert 'ultimoNu = player_aberto() && !playerUi;' in s
assert 'ultimoFuro = gfx_furo_assin;' in s
assert 'A recreated Android surface has no presented buffer yet' in s
assert 'e.window.event == SDL_WINDOWEVENT_SHOWN ||' in s
assert 'e.window.event == SDL_WINDOWEVENT_RESTORED) {' in s
window_reset = s.index('A recreated Android surface has no presented buffer yet')
assert s.index('ultimoNu = 0;', window_reset) < s.index('if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST', window_reset)
foreground = s.index('if (e.type == SDL_APP_DIDENTERFOREGROUND) {')
assert 'ultimoNu = 0;' in s[foreground:foreground + 500]
assert 'android_taxa_interface(player_ui_wants_rate(video_ativo(), player_aberto(), playerUi));' in s
skip = s.index('if (player_skip_present(')
swap = s.index('SDL_GL_SwapWindow(win);', skip)
mark = s.index('swapint_marca(&swapInt', skip)
last_bare = s.index('ultimoNu =', skip)
assert skip < swap < mark < last_bare
gfx = Path('src/gfx.c').read_text()
assert 'gfx_furo_assin = 0;' in gfx
assert 'extern unsigned gfx_furo_assin;' in Path('src/gfx.h').read_text()
start = gfx.index('void gfx_furo(GfxRect r)')
end = gfx.index('\nvoid gfx_furo_raio', start)
furo = gfx[start:end]
assert furo.index('if (x1 <= x0 || y1 <= y0) return;') < furo.index('gfx_furo_assin = gfx_furo_assin * 31u')
h = Path('src/tpk.h').read_text()
assert '#define SDL_GL_SetSwapInterval(i)          tpk_gl_intervalo(i)' in h
c = Path('src/tpk.c').read_text()
assert 'swapZero ? 0 : intervalo' in c
print('PASS: host frame-pacing checks for webOS, TPK, Android and Emscripten defines')
PY
