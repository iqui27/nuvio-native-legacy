#!/bin/bash
# Regressões host dos achados do Fluxo 01/Home. São contratos de implementação
# sem SDL/GL; as provas visuais continuam nos harnesses de captura.
set -euo pipefail
cd "$(dirname "$0")/.."

# Split Hero: o slot seguro sai da largura livre depois do painel fixo.
python3 - <<'PY'
from pathlib import Path
s = Path('src/home.c').read_text()
a = s.index('static float alvoScrollFil(')
b = s.index('\n}\n', a)
corpo = s[a:b]
assert 'FILEIRA_HEROI_DIVIDIDO' in corpo
assert 'M6_DIV_PAINEL_W * esc + M6_DIV_VAO' in corpo
assert corpo.index('M6_DIV_PAINEL_W * esc + M6_DIV_VAO') < corpo.index('deslocamentoSlot(r, col - k)')
print('split-hero-scroll: PASS')
PY

# Split Hero: a fila rolante é recortada na borda real do painel fixo e o
# recorte é restaurado antes de pintar o painel por cima.
python3 - <<'PY'
from pathlib import Path
s = Path('src/home.c').read_text()
a = s.index('static void m6Fileira(')
b = s.index('\n}\n\nstatic void home_desenhar_', a)
corpo = s[a:b]
assert 'gfx_recorte_dentro(limiteDividido, 0.0f, NV_TELA_W - limiteDividido, NV_TELA_H)' in corpo
assert 'M6_DIV_PAINEL_W * m6EscalaFil(r)' in corpo
assert corpo.index('gfx_recorte_dentro(limiteDividido') < corpo.index('m6_cartao(&kf);') < corpo.index('gfx_recorte_voltar(recorteFila)') < corpo.index('m6_dividido_painel(')
assert corpo.count('m6AlvoCardDividido(') == 2
print('split-hero-recorte-painel: PASS')
PY

# Split Hero: o alvo do Magic Remote acompanha a fatia visível do pôster.
python3 - <<'PY'
from pathlib import Path
import subprocess
import tempfile

s = Path('src/home.c').read_text()
a = s.index('static void m6AlvoCardDividido(')
b = s.index('\n}\n', a) + 3
func = s[a:b]
with tempfile.TemporaryDirectory() as directory:
    test = Path(directory) / 'split-target.c'
    test.write_text('''
#include <assert.h>
typedef struct { float x, y, w, h; } GfxRect;
static int chamadas;
static GfxRect ultimo;
static void alvoCard(float x, float y, float w, float h, int r, int c) {
  (void)r; (void)c;
  chamadas++;
  ultimo = (GfxRect){ x, y, w, h };
}
''' + func + '''
int main(void) {
  GfxRect q = { 900.0f, 100.0f, 212.0f, 322.0f };
  m6AlvoCardDividido(q, 876.0f, 1, 0, 0);
  assert(chamadas == 1 && ultimo.x == 900.0f && ultimo.w == 212.0f);

  chamadas = 0;
  q = (GfxRect){ 700.0f, 100.0f, 200.0f, 322.0f };
  m6AlvoCardDividido(q, 876.0f, 1, 0, 0);
  assert(chamadas == 1 && ultimo.x == 876.0f && ultimo.w == 24.0f);

  chamadas = 0;
  q = (GfxRect){ 600.0f, 100.0f, 200.0f, 322.0f };
  m6AlvoCardDividido(q, 876.0f, 1, 0, 0);
  assert(chamadas == 0);

  q = (GfxRect){ 600.0f, 100.0f, 200.0f, 322.0f };
  m6AlvoCardDividido(q, 876.0f, 0, 0, 0);
  assert(chamadas == 1 && ultimo.x == 600.0f && ultimo.w == 200.0f);
  return 0;
}
''')
    exe = Path(directory) / 'split-target'
    subprocess.run(['cc', str(test), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print('split-hero-alvo-recortado: PASS')
PY

# Cartões redondos de título abrem; só recipientes reais (catálogos/pastas) ficam sem item.
rg -q 'recipiente = \(e == M6_PASTA \|\| e == M6_REDONDO\) && F->tipo == FILEIRA_CATALOGOS' src/home.c
rg -q 'kf.verTudo \|\| e == M6_EMPILHADO \|\| recipiente' src/home.c

# Ver tudo: a janela cheia não remove o card; só a forma numerada final o faz.
python3 - <<'PY2'
from pathlib import Path
s = Path('src/home.c').read_text()
a = s.index('fileiras[destino].verTudo =')
b = s.index('snprintf(fileiras[destino].base', a)
inicial = s[a:b]
assert 'verTudo = 0' not in inicial
assert 'sinalRanking' not in inicial
c = s.index('if (ajustes_home_layout() == HOME_LAYOUT_DINAMICA) dinAtribuirTipos(destino);')
d = s.index('if(s->tipo==FILEIRA_TOP10', c)
final = s[c:d]
assert 'if (s->tipo == FILEIRA_TOP10_NUM) s->verTudo = 0;' in final
print('ver-tudo-ranking: PASS')
PY2

# A fileira social entra na rolagem vertical quando o foco passa abaixo dela.
python3 - <<'PY'
from pathlib import Path
s = Path('src/home.c').read_text()
a = s.index('float alvoY = m6SobeFim();')
b = s.index('scrollY = homeScrollYPasso', a)
trecho = s[a:b]
assert 'fileiras[i].tipo != FILEIRA_SOCIAL' not in trecho
assert 'alvoY += HOME_CAB_H + alturaTotalFil(i) + fileiraGap();' in trecho
print('social-scroll-vertical: PASS')
PY

# Menu: a origem fora da Home bloqueia ações/renderização específicas da Home.
python3 - <<'PY'
from pathlib import Path
import re
import subprocess
import tempfile

s = Path('src/ctxmenu.c').read_text()
assert re.search(r'\borigemForaHome\s*=\s*deOutraTela\s*;', s)
menu = re.search(r'static\s+int\s+menuTv\s*\(\s*void\s*\)\s*\{[^{}]*\}', s)
assert menu, 'definição de menuTv ausente'
with tempfile.TemporaryDirectory() as directory:
    test = Path(directory) / 'menu-origem.c'
    test.write_text('''
#include <assert.h>
static int tv, origemForaHome, doPainel, doLista, cartazFixo, doBibCartaz, doItemLista;
static int layout_tv_ativo(void) { return tv; }
''' + menu.group() + '''
int main(void) {
  tv = 1;
  assert(menuTv());
  origemForaHome = 1;
  assert(!menuTv());
  origemForaHome = 0;
  tv = 0;
  assert(!menuTv());
  return 0;
}
''')
    exe = Path(directory) / 'menu-origem'
    subprocess.run(['cc', str(test), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print('ctxmenu-origem: PASS')
PY

# O teto da TV reserva ações + cromado das duas seções.
python3 - <<'PY'
from pathlib import Path
import re
s = Path('src/ctxmenu.c').read_text()
defs = re.findall(r'^#define CTX_MAX\s+(\d+)', s, re.M)
assert len(defs) >= 2 and all(int(x) >= 20 for x in defs[:2]), defs
print('ctxmenu-capacidade: PASS')
PY

# OK em Mais estilos grava pelo mesmo caminho da grade.
python3 - <<'PY'
from pathlib import Path
s = Path('src/ctxmenu.c').read_text()
a = s.index('if (gradeMais) {')
b = s.index('\n  if (teclaOk(k)) {', a)
trecho = s[a:b]
assert 'if (teclaOk(k)) gradeSalvar();' in trecho
grade = s[b:s.index('int prox = gradeFoco;', b)]
assert 'gradeSalvar();' in grade
c = s.index('static void gradeSalvar(')
salvar = s[c:s.index('\n}\n', c)]
assert 'fil_previa_estilo(filChave, gradeTipo, gradeEscala(), 1);' in salvar
assert 'aberto = 0;' in salvar
print('mais-estilos-salva: PASS')
PY

# Trending social: contagem de identidades separada dos oito rostos exibidos.
python3 - <<'PY'
from pathlib import Path
s = Path('src/amigosfil_estilos.inc').read_text()
assert 'char identidades[SV_AMIGOS_MAX][96];' in s
assert 'char gostaram[SV_AMIGOS_MAX];' in s
assert 'int nRostos;' in s
a = s.index('static void afAcumularB')
b = s.index('\n}\n\nstatic void afMontar', a)
trecho = s[a:b]
assert '!strcmp(b->identidades[k], pid)' in trecho
assert 'b->nRostos < AF_B_AMIGOS_MAX' in trecho
assert 'strcmp(b->nomes[k], pnome)' not in trecho
print('social-identidades: PASS')
PY

echo 'fluxo01 review regressions: PASS'
