#!/bin/bash
# #805/review: fonte YouTube nao pode tirar uma sala Assistir Juntos do player.
set -eu
cd "$(dirname "$0")/.."
python3 - <<'PY'
from pathlib import Path

p = Path('src/player.c').read_text()
pos = p.index('stream_youtube_canon(url')
bloco = p[p.rfind('\n', 0, pos - 500):pos + 260]
assert '!juntos_no_player()' in bloco, 'handoff do YouTube sem guarda de Assistir Juntos no player'
assert 'quebraria a sessao sincronizada' in bloco
assert 'reproducao individual segue' in bloco
print('PASS: YouTube externo bloqueado so com Assistir Juntos no player')
PY
