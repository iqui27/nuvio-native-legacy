#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
dir=$(mktemp -d "$TMPDIR/player-desfazer-retomada.XXXXXX")
trap 'rm -rf "$dir"' EXIT
python3 - "$dir/test.c" <<'PY'
from pathlib import Path
import sys
fixture = Path('tests/player_visto_trailer.c').resolve()
test = Path('tests/player_desfazer_retomada.c').read_text()
Path(sys.argv[1]).write_text(test.replace('"player_visto_trailer.c"', f'"{fixture}"'))
PY
bash tests/player_visto_trailer.sh "$dir/test.c"
