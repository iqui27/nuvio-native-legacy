#!/bin/bash
# Parser de links externos (tests/deeplink.c).
#
#   bash tests/deeplink.sh
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nv-deeplink-tests"
cc ${SANITIZE:+-fsanitize=address,undefined} src/deeplink.c tests/deeplink.c -Isrc -o "$out" -O1 -g -Wall
"$out"
python3 - <<'PY'
import os
import subprocess
import tempfile
from pathlib import Path

source = Path('src/app.c').read_text()
start = source.index('// ASSISTIR assíncrono')
end = source.index('\nstatic void spotAbrir(', start)
with tempfile.TemporaryDirectory(prefix='deeplink-app-') as tmp:
    # A troca por link também cancela a intenção do cartão Continuar.
    # Exercite o cancelamento real para incluir perfil, episódio e sessão.
    pedido = source.index('} CwPedido;')
    pedido_inicio = source.rindex('typedef struct {', 0, pedido)
    pedido_fim = source.index('\nstatic CwPedido cwCapturar(', pedido)
    cancelar = source.index('static void cwCancelar(void) {', pedido_fim)
    cancelar_fim = source.index('\n}', cancelar) + 2
    Path(tmp, 'deeplink_cw.inc').write_text(
        source[pedido_inicio:pedido_fim] + '\n' + source[cancelar:cancelar_fim] + '\n')
    Path(tmp, 'deeplink_abrir.inc').write_text(source[start:end])
    troca = source.index('static void trocaDeTituloSeSolicitada(void)')
    troca_end = source.index('\n// EXTRAS DE LEGENDA', troca)
    Path(tmp, 'deeplink_troca.inc').write_text(source[troca:troca_end])
    dispatch = source.index('  { DeepLink dl;')
    dispatch_end = source.index('\n  //', dispatch)
    Path(tmp, 'deeplink_dispatch.inc').write_text(source[dispatch:dispatch_end])
    binary = str(Path(tmp, 'test'))
    flags = ['-fsanitize=address,undefined'] if os.environ.get('SANITIZE') else []
    subprocess.run(['cc', *flags, 'src/deeplink.c', 'tests/deeplink_app.c',
                    '-Isrc', '-I' + tmp, '-O1', '-g', '-Wall', '-o', binary], check=True)
    subprocess.run([binary], check=True)
    subprocess.run([binary, 'pending'], check=True)
    print('deeplink app: ok')
PY
