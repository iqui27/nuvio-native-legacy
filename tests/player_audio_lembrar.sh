#!/bin/bash
# The donor audio choice reaches the saved source while the film plays, not only
# when the player closes. Runs lembrarAudio/lembrarAudioAgora from src/player.c.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-audiolembrar.XXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work" <<'PY'
from pathlib import Path
import sys
s = Path('src/player.c').read_text()
def function(sig):
    start = s.index(sig + ' {'); end = s.index('\n}\n', start) + 3
    return s[start:end]
Path(sys.argv[1], 'f.inc').write_text(function('static int lembrarAudio(const char *alvo, const char *url)') +
                                      function('static void lembrarAudioAgora(void)'))
ponto = function('static void gravarProgressoParcial(int conta, const char *porque)')
assert ponto.index('lembrarAudioAgora();') < ponto.index('return;'), 'must run before the early returns'
assert 'audioext_pedido_geracao(); lembrarAudioAgora();' in s
PY
"${CC:-cc}" -std=gnu11 -O1 -g -Wall -Wextra -Werror -Isrc -I"$work" -I/opt/homebrew/include tests/player_audio_lembrar.c -o "$work/t"
"$work/t"
