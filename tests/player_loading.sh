#!/bin/bash
# S5: execute the production opening renderer with recorded text/draw calls.
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR=${TMPDIR:-/Volumes/ExternalSSD/tmp/jobtmp}
mkdir -p "$TMPDIR"
work=$(mktemp -d "$TMPDIR/nuvio-player-loading.XXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work/render.c" <<'PY'
from pathlib import Path
import sys
s = Path('src/player.c').read_text()
# Isole apenas a abertura. Outros desenhos entre Cinema e player_desenhar
# dependem do decoder, da busca e da recuperação de fontes.
def renderer(name):
    start = s.index('static ' + name + '(')
    return s[start:s.index('\n}\n', start) + 3]
Path(sys.argv[1]).write_text(''.join(map(renderer, ('float telaMenorK', 'int linhaAnel', 'void veuBaseAbertura', 'void fundoAbertura', 'void desenharCinema'))))
PY
cc tests/player_loading.c src/abrecine.c -I"$work" -Isrc \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lm -o "$work/test"
"$work/test"
