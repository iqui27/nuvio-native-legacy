#!/bin/bash
# Banner do zapping com pedido na fila. Ver tests/livetv_banner_espera.c.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-banner-espera.XXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work" <<'PY'
from pathlib import Path
import sys
def trecho(s, a, b):
    i = s.index(a)
    return s[i:s.index(b, i)]
def bloco(s, a):
    i = s.index(a)
    f = s.index('{', i)
    n = 0
    for j in range(f, len(s)):
        n += (s[j] == '{') - (s[j] == '}')
        if not n:
            return s[i:j + 1]
out = Path(sys.argv[1])
p = Path('src/player.c').read_text()
a = Path('src/aovivo.c').read_text()
(out / 'zap.h').write_text(trecho(a, '// --- zapping', '// --- agora / a seguir'))
(out / 'pedidos.h').write_text(
    trecho(p, 'static int pedMarcarCena;', 'int  player_pediu_recarregar') +
    trecho(p, 'int  player_pediu_ultimo', 'int  player_pediu_numero') +
    trecho(p, 'static int avZapUmaConexao', 'static void avAtivar'))
passo = trecho(p, '    bannerAV = anim_mola(bannerAV', '    avGestoPasso(agora);')
i = p.index('      AoVivoBanner bn;')
banner = bloco(p, p[p.rindex('    if (', 0, i):i])
(out / 'quadro.h').write_text(
    'static void passo(float dt, Uint32 agora) { int off = 0;\n' + passo + '}\n'
    'static void desenhar(void) { float entrada = 1.0f;\n' + banner + '}\n')
PY
cc -std=gnu11 -Wall -Wno-deprecated-declarations -Isrc -I"$work" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  tests/livetv_banner_espera.c -o "$work/teste" -L/opt/homebrew/lib -lSDL2
NUVIO_DADOS="$work" HOME="$work" "$work/teste"
