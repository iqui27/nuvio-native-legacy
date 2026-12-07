#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-farol-autoheal.XXXXXX")
trap 'rm -rf "$dir"' EXIT

sdl=()
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
fi

python3 - "$dir/autoheal_app.inc" <<'PY_APP'
from pathlib import Path
import sys

app = Path('src/app.c').read_text()
job_start = app.index('  } else if (tipo == FJOB_FALHA) {')
job_end = app.index('  } else if (tipo == FJOB_STALKER) {', job_start)
if 'senseTentarAutoHealEsgotamento(job->falhaEstado, motivo)' not in app[job_start:job_end]:
    raise SystemExit('FJOB_FALHA exhaustion must reach Sense auto-heal')
start = app.index('static FarolConserto senseConserto;')
end = app.index('// WATCH TOGETHER:', start)
startTroca = app.index('  if (aguardandoFonte != 2 && stream_farol_troca_escolheu(&fonte))')
endTroca = app.index('\n  }', startTroca) + len('\n  }')
Path(sys.argv[1]).write_text(app[start:end] +
    '\nstatic void despacharTrocaFonte(void) {\n  int fonte;\n' +
    app[startTroca:endTroca] + '\n}\n')
PY_APP

cc -O1 -g -Wall -Wextra -Isrc -I"$dir" "${sdl[@]}" \
  tests/farol_autoheal.c src/farolconserto.c src/farolacao_fonte.c \
  src/farolanel.c src/faroltexto.c \
  -lpthread -o "$dir/teste"
"$dir/teste"
