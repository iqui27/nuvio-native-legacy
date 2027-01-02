#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
python3 - <<'PY'
from pathlib import Path
import re, subprocess, tempfile
s = Path('src/vertudo.c').read_text()
def function(name):
    m = re.search(r'static [^\n]+\b' + name + r'\([^\n]*\)\s*\{', s)
    assert m, 'missing function: ' + name
    end = m.end(); depth = 1
    while depth:
        depth += (s[end] == '{') - (s[end] == '}'); end += 1
    return s[m.start():end]
code = '''
#include <assert.h>
static int setting, tabs=2, ocultar, servidorAtivo;
static int collection=1;
static int grupo(const char *s) { (void)s; return 1; }
static int legendaOculta(void) { return ocultar; }
static int vtTelefone(void) { return 0; }
static int genTem(void) { return 0; }
int ajustes_abas_estilo(void) { return setting; }
int nAbas(void) { return tabs; }
''' + '\n'.join(function(f) for f in ('estiloAbas', 'vtAbasY', 'vtGeneroY', 'vtTopo')) + '''
int main(void) {
  for (setting=0; setting<=4; setting++) assert(estiloAbas()==setting);
  setting=5; assert(estiloAbas()==0);
  setting=-1; assert(estiloAbas()==0);
  assert(vtAbasY() + VT_AB_H < vtTopo());
  ocultar=1; assert(vtAbasY() + VT_AB_H < vtTopo());
  tabs=0; setting=4; assert(estiloAbas()==0);
}
'''
enum = re.search(r'enum \{ VT_AB_CHIPS[^}]+\};', s).group()
with tempfile.TemporaryDirectory() as d:
    altura = re.search(r'^#define VT_AB_H .+$', s, re.M).group()
    p = Path(d)/'test.c'; p.write_text(enum+'\n'+altura+'\n'+code)
    subprocess.run(['cc', str(p), '-o', d+'/test'], check=True)
    subprocess.run([d+'/test'], check=True)
assert 'VT_AB_TOPO' in s
# Style toggle is a segment of the single layout switcher (no loose button).
assert 'botaoEstiloAbas' not in s
assert 'ponteiro_alvo(' in function('botaoExibicao')
assert 'aj_layout-list' in function('botaoExibicao')
assert 'gfx_vidro_pilula_cheia(' in function('botaoExibicao')  # focus = white glass pill (direction A)
assert 'alternarEstiloAbas();' in s
assert 'tabCursor<na+(nAbas()>0)' in s
assert 'if(est==VT_AB_TOPO)' in s
assert 'VT_AB_PAGINAS, VT_AB_TOPO' in s
assert '"Menu no topo"' in Path('src/ajustes.c').read_text()
print('vertudo_abastopo: PASS (values, icon target, D-pad, menu above content)')
PY
