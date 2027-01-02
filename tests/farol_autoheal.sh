#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-farol-autoheal.XXXXXX")
trap 'rm -rf "$dir"' EXIT

sdl=()
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
elif [ "$(uname -s)" = Darwin ] && [ -d /opt/homebrew/include/SDL2 ]; then
  sdl=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
fi

python3 - "$dir/autoheal_app.inc" <<'PY_APP'
from pathlib import Path
import sys

app = Path('src/app.c').read_text()
job_start = app.index('  } else if (tipo == FJOB_FALHA) {')
job_end = app.index('  } else if (tipo == FJOB_STALKER) {', job_start)
if 'senseTentarAutoHealEsgotamento(job->falhaEstado, motivo)' not in app[job_start:job_end]:
    raise SystemExit('FJOB_FALHA exhaustion must reach Sense auto-heal')
if 'concluirProximaVOD(resultado, job->conferidas, job->listaGeracao)' not in app[job_end:app.index('iniciarPendente:', job_end)]:
    raise SystemExit('FJOB_PROXIMA_VOD must handle verified exhaustion')
if 'if (!pedirProximaFonteVOD(atual, motivo))' not in app:
    raise SystemExit('The ordinary VOD retry lost its playback failure reason')
start = app.index('static FarolConserto senseConserto;')
end = app.index('// WATCH TOGETHER:', start)
startTroca = app.index('  if (aguardandoFonte != 2 && stream_farol_troca_escolheu(&fonte))')
endTroca = app.index('\n  }', startTroca) + len('\n  }')
startVigia = app.index('  if (!semInternetVOD', app.index('  vigiarTbRecuperar();\n  // O reparo'))
endVigia = app.index('\n  }', startVigia) + len('\n  }')
if not app.index('  validarEntregaVOD();\n  if (') < startVigia < startTroca:
    raise SystemExit('The source watchdog must run between the delivery and the pending swap')
Path(sys.argv[1]).write_text(app[start:end] +
    '\nstatic void vigiarQuadro(int semInternetVOD) {\n' + app[startVigia:endVigia] + '\n}\n' +
    '\nstatic void despacharTrocaFonte(void) {\n  int fonte;\n' +
    app[startTroca:endTroca] + '\n}\n')
PY_APP

cc -O1 -g -Wall -Wextra -Isrc -I"$dir" "${sdl[@]}" \
  tests/farol_autoheal.c src/farolconserto.c src/farolacao_fonte.c \
  src/farolanel.c src/faroltexto.c \
  -lpthread -o "$dir/teste"
"$dir/teste"
