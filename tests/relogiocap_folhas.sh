#!/bin/bash
# As folhas que crescem da capsula do relogio nascem nas medidas dela (REL_*, de
# relogiocap.h). Com numeros soltos, mudar a capsula deixaria um fantasma do
# tamanho antigo no primeiro quadro.
set -eu
cd "$(dirname "$0")/.."
python3 -I - <<'PY'
import re
from pathlib import Path
for arq, fn in (('src/cinemablista.inc', 'static void cbFoDesenhar('), ('src/filmocb.inc', 'static void fcFolha(')):
    s = Path(arq).read_text()
    corpo = s[s.index(fn):]
    corpo = corpo[:corpo.index('\n}\n')]
    r = next(l for l in corpo.splitlines() if 'GfxRect' in l and 'anim_mistura(' in l)
    ini = [re.sub(r'ANC\((REL_\w+)\)', r'\1', a.strip()) for a in re.findall(r'anim_mistura\(([^,]+),', r)]
    assert ini == ['NV_TELA_W - REL_MARGEM_D - REL_W', 'REL_TOPO', 'REL_W', 'REL_H'], (arq, ini)
    assert re.search(r'plrui_material\(r, anim_mistura\(REL_H \* 0\.5f,', corpo), arq
print('relogiocap_folhas: ok')
PY
