#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-creditotoca.XXXXXX"); trap 'rm -rf "$D"' EXIT
${CC:-cc} -O1 -Wall -Wextra -Isrc tests/creditotoca.c -o "$D/t" && "$D/t"
python3 - "$D/troca.inc" "$D/ep.inc" <<'PY'
from pathlib import Path
import sys
app = Path('src/app.c').read_text()
assert 'if (cwEspera == 3) creditoEsperar();' in app   # o passo de cada quadro
i = app.index('static unsigned cwEsperaCiclo;')
# Inclui só o caminho dos créditos. Os roteadores do diário e do Sense
# usam outros serviços e podem estar entre as duas funções testadas.
fim = app.index('static void tocarPorId(', i)
troca = app.index('static void trocaDeTituloSeSolicitada(void) {', fim)
# O roteador também consulta o pedido assíncrono quando a descoberta termina.
assinc = app.index('// ASSISTIR assíncrono')
assinc_fim = app.index('// LINK EXTERNO', assinc)
Path(sys.argv[1]).write_text(app[assinc:assinc_fim] + app[i:fim] +
                             app[troca:app.index('// EXTRAS DE LEGENDA', troca)])
det = Path('src/detail.c').read_text()
def fn(ini):
    a = det.index(ini)
    return det[a:det.index('\n}\n', a) + 3]
Path(sys.argv[2]).write_text(fn('static int episodioPadrao(int *temp, int *epis, int *origem) {') +
                             fn('int detail_credito_episodio(int *temp, int *epis) {'))
PY
${CC:-cc} -O1 -Wall -Isrc -I"$D" -I/opt/homebrew/include tests/creditotoca_app.c -o "$D/a" && "$D/a"
NUVIO_DADOS="$D" HOME="$D"; export NUVIO_DADOS HOME
${CC:-cc} -O1 -Wall -Isrc -I"$D" -I/opt/homebrew/include tests/creditotoca_ep.c src/rewatch.c src/proximo.c -lpthread -o "$D/e" && "$D/e"
