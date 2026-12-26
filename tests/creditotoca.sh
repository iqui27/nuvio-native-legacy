#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-creditotoca.XXXXXX"); trap 'rm -rf "$D"' EXIT
${CC:-cc} -O1 -Wall -Wextra -Isrc tests/creditotoca.c -o "$D/t" && "$D/t"
python3 - "$D/troca.inc" <<'PY'
from pathlib import Path
import sys
app = Path('src/app.c').read_text()
i = app.index('static void trocaDeTituloSeSolicitada(void) {')
Path(sys.argv[1]).write_text(app[i:app.index('// EXTRAS DE LEGENDA', i)])
PY
${CC:-cc} -O1 -Wall -Isrc -I"$D" -I/opt/homebrew/include tests/creditotoca_app.c -o "$D/a" && "$D/a"
