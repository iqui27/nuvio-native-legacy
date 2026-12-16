#!/bin/bash
# #805/review: fonte YouTube nao pode tirar uma sala Assistir Juntos do player.
set -eu
cd "$(dirname "$0")/.."
python3 - <<'PY'
from pathlib import Path

p = Path('src/player.c').read_text()
pos = p.index('stream_youtube_canon(url')
bloco = p[p.rfind('\n', 0, pos - 500):pos + 260]
assert '!juntos_ativo()' in bloco, 'handoff do YouTube sem guarda de Assistir Juntos'
assert 'quebraria a sessao sincronizada' in bloco
print('PASS: YouTube externo bloqueado com Assistir Juntos ativo')
PY
