#!/bin/bash
# Exercita as fronteiras reais de app.c sem janela, rede, perfil salvo ou player.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f07-rotas.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
python3 - "$tmp" <<'PY'
from pathlib import Path
import sys
app = Path("src/app.c").read_text()
out = Path(sys.argv[1])


def trecho(inicio, fim, fonte=app):
    a = fonte.index(inicio)
    return fonte[a:fonte.index(fim, a)]


eventos = trecho('void app_evento(', '  // A CENTRAL DE CONTROLE (central.h, CH+ segurado)')
rotas = trecho('static int socialDoPerfil;', 'static int loginRetornoTela')
rotas += 'static void evento(const SDL_Event *e) {\n'
rotas += eventos[eventos.index('  if (companionui_aberta()) {'):]
rotas += '  passou++;\n}\n'
rotas += trecho('static void companionPasso(float dt, Uint32 agora) {', '  companionSincronizarContexto();')
rotas += '}\n'
# O mesmo proprietário recebe o evento, o passo e o desenho.
desenho = trecho('    if (tela != TELA_PERFIL || !perfil_celulares_abertos()) {', '  // Uma única passagem da Ilha')
rotas += 'static void desenhar(Uint32 agora) {\n' + desenho
# O aviso "Celular de visita" (folha ou ilha) ate o Spotlight ou a Busca.
rotas += 'static void rotaDigitar(void) {\n'
rotas += trecho('  { int b = ilhasinais_pediu_digitar();', '  compPassoSala(agora);')
rotas += '}\n'
rotas += trecho('static int abrirAmigoDePessoas(void) {', 'static int episodioNaSala(')
# Manter as funções de roteamento, sem o processamento de teclas e a fila de sync.
inicio = app.index('static int conquistasEmPrimeiroPlano(void) {')
cobertura = app.index('static int celebracaoCoberta(void) {', inicio)
rotas += app[inicio:app.index('\n}\n', cobertura)+3]
rotas += trecho('static atomic_int celTarefa;', '// Somente nomes literais de blocos')
(out / 'rotas.inc').write_text(rotas)
despacho = trecho('void app_evento(', '    conquistas_evento(e); return;')
assert despacho.index('if (eventoTrava(e)) return;') < despacho.index('if (ilha_evento(e)) return;')
assert despacho.index('if (companionui_gesto(e)) return;') < despacho.index('static OkGesto okLogin;')
assert despacho.index('if (amigoperfil_gesto(e) || pessoas_gesto(e)) return;') < despacho.index('static OkGesto okLogin;')
for filtro in ('spainel_gesto', 'conquistas_aviso_ok_retido'):
    assert despacho.index('if (' + filtro + '(e)) return;') < despacho.index('static OkGesto okLogin;')
assert despacho.index('if (conquistas_aviso_evento(e)) return;') < despacho.index('if (eventoTrava(e)) return;')
atualizar = trecho('void app_atualizar(', 'static void desenharCtxDoPainel(')
assert atualizar.count('  perfil_atualizar(dt, agora);') == 1
# O Fluxo 07 removeu a fila T-01 após celebracaoNoPlayer. Os pedidos do
# Perfil precisam ser consumidos antes desse ponto no mesmo quadro.
for pedido in ('perfil_pediu_conquistas()', 'perfil_pediu_diario()'):
    assert atualizar.index('  perfil_atualizar(dt, agora);') < atualizar.index(pedido) < atualizar.index('  celebracaoNoPlayer();')
assert 'CAMADA_SE(travaui_aberta() || travaui_transicao_ativa());' in app
assert 'encerrarSocialDoPerfil();' in trecho('static void invalidarPerfil(void) {', 'static void pedirPerfil(void) {')
troca = trecho('static void abrirProximoEpisodio(int t, int e, int apontar) {', '  (void)player_proximo_do_concluido(NULL);')
assert troca.index('player_encerrar();') < troca.index('celebracaoSaiuDoPlayer();')
assert 'if (grupoui_aberta() && !grupoNaSessaoAtual()) fecharGrupo();' in trecho(
    'static void juntosAbrirEFonte(', '    if (grupoui_pediu_assistir_juntos(')
PY
flags=(-std=c11 -O1 -g -Wall -Wextra -Werror -I"$tmp" -pthread)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
  export ASAN_OPTIONS="detect_leaks=0:halt_on_error=1"
fi
"${CC:-cc}" "${flags[@]}" tests/f07_rotas_sociais.c -o "$tmp/teste"
"$tmp/teste"
