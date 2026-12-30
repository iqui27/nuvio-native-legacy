#!/bin/bash
# Cartao de dica do Farol (P2 — lote sense, issue 48).
# Parte 1: nucleo puro (3 dias com relogio injetado, cota 1/dia/perfil,
#          avisodisp persistido, todos os 6 acao.tipo + guarda de rota #49/#50,
#          serie fora do catalogo no Diario, concorrencia sob TSan).
# Parte 2: integracao real com src/home.c + src/homeassistiu.c (#840):
#          arranque sem queimar cota, virada diaria na mesma cena, serie fora
#          do catalogo, coluna 0, foco, acao: nada, OK, Voltar longo, reduzido.
# Parte 3: despacho real de src/app.c (abrirTitulo + home_pediu_abrir +
#          home_pediu_tocar), Continuar imediato e espera de metadados.
# Parte 4: troca de catalogo entre leituras durante a abertura da ficha.
#
#   TMPDIR=... bash tests/farol_dica.sh                          (normal)
#   TMPDIR=... SANITIZE=1 bash tests/farol_dica.sh               (ASan+UBSan)
#   TMPDIR=... CC=clang SANITIZE=thread bash tests/farol_dica.sh (TSan)
set -eu
if [ -z "${TMPDIR:-}" ]; then
  echo "farol_dica: defina TMPDIR fora de /tmp" >&2
  exit 1
fi
TMPDIR="${TMPDIR%/}"
cd "$(dirname "$0")/.."

CC_BIN="${CC:-cc}"
SAN="${SANITIZE:-0}"
flags=()
politica_srcs=(src/sensepolitica.c src/senseregras.c tests/farol_dica_ambiente.c)
if [ "$(uname -s)" = Darwin ]; then
  gc_flags=(-Wl,-dead_strip)
  # ld64 exige permissao para deixar ausentes os simbolos fracos da Home.
  # Sem o cartao opcional do Sense, o OK usa o despacho direto do Farol.
  opcionais=(
      desc_localizar_destaque farol_motivos farol_registrar_aberta farol_trocar_titulos
      farolfio_de farolsinal_uso_limpar_alvo sensecard_abrir sensecard_largura
      sensecard_pediu sensefio_aceso sensefio_apagar sensefio_mostrar sensefio_passo
      sensepag_abrir sensepag_pediu usofil_abriu usofil_na_home usofil_parou usofil_passo
  )
  for simbolo in "${opcionais[@]}"; do
    gc_flags+=("-Wl,-U,_$simbolo")
  done
  sdl_inc=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
else
  gc_flags=(-Wl,--gc-sections)
  sdl_inc=(-I/usr/include/SDL2)
fi
if [ "$SAN" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
elif [ "$SAN" = thread ]; then
  flags+=(-fsanitize=thread -fno-omit-frame-pointer)
fi

work="$TMPDIR/nuvio-farol-dica-work-$$"
mkdir -p "$work"
bin1="$work/core"
bin2="$work/home"
bin3="$work/app"
trap 'rm -rf "$work"' EXIT

# Parte 1: nucleo + concorrencia (roda em normal, ASan+UBSan e TSan)
"$CC_BIN" ${flags[@]+"${flags[@]}"} -DNV_FAROLDICA_PURO -DNV_MAPA_PURO \
  tests/farol_dica.c \
  src/faroldica.c src/farolcena.c src/farolpeca.c src/faroltexto.c \
  "${politica_srcs[@]}" \
  src/farolrec.c src/farolgosto.c src/farolficha.c src/farolinfo.c \
  src/farolacha.c src/avisodisp.c src/catalogo.c src/progresso.c \
  src/salvos.c src/diario.c src/diarionomes.c src/jsw.c src/dados.c src/js.c src/mapa.c \
  -Isrc "${sdl_inc[@]}" -O1 -g -pthread -lm \
  -Wall -Wno-deprecated-declarations -Wno-unused-function \
  -o "$bin1"
NUVIO_DADOS="$work/d1" "$bin1"

# Partes 2 a 4: integracao real com src/home.c + src/homeassistiu.c + despacho
# real de src/app.c (normal e ASan+UBSan; TSan pula porque home.c usa SDL/estado
# de fio unico — a concorrencia foi coberta na Parte 1).
if [ "$SAN" != thread ]; then
  home_srcs=(
    "${politica_srcs[@]}"
    tests/amigosfil_stub.c
    src/faroldica.c src/farolcena.c src/farolpeca.c src/faroltexto.c
    src/farolrec.c src/farolgosto.c src/farolficha.c src/farolinfo.c
    src/farolacha.c src/avisodisp.c src/catalogo.c src/progresso.c
    src/salvos.c src/diario.c src/diarionomes.c src/jsw.c src/dados.c src/js.c src/mapa.c
    src/homeassistiu.c src/proximo.c
    src/focus.c src/posterprov.c src/redeurl.c
    src/colecoes.c src/catordem.c src/fileiras.c src/homefil.c
    src/artehero.c src/cwordem.c src/cwretido.c src/curadoria.c
    src/buscanorm.c src/homem6.c tests/home_tex_duble.c
  )

  "$CC_BIN" ${flags[@]+"${flags[@]}"} -DNV_MAPA_PURO -DCURADORIA_TESTE \
    -ffunction-sections -fdata-sections "${gc_flags[@]}" \
    tests/farol_dica_home.c "${home_srcs[@]}" \
    -Isrc "${sdl_inc[@]}" -O1 -g -pthread -lm \
    -Wall -Wno-deprecated-declarations -Wno-unused-function \
    -o "$bin2"
  NUVIO_DADOS="$work/d2" "$bin2"

  # Extrai abrirTitulo e os ramos home_pediu_abrir / home_pediu_tocar reais de src/app.c
  python3 - "$work/farol_dica_app_gen.c" "$work/home_real.inc" <<'PY'
from pathlib import Path
import sys

app = Path('src/app.c').read_text()
def trecho(inicio, fim):
    i = app.index(inicio)
    return app[i:app.index(fim, i)]

# A Home, os links e a ficha compartilham o mesmo pedido de Continuar.
# Extraia inclusive o ciclo, a sessao e o prazo usados pelo app.
rotas = trecho('static int cwTocarT, cwTocarE;', '// O mesmo tipo: o mesmo texto')
rotas += trecho('static int homeAcaoDet = -1;', 'static int senseFontes;')
rotas += trecho('static int cwRetomar;', '// Episode the source sheet')
p_ini = app.index('static int cwEspera;')
p_fim = app.index('\nstatic pthread_t fioFonte;', p_ini)
farol_pend_blk = rotas + app[p_ini:p_fim]

a_ini = app.index('static int podeAbrirPorIndice(const CatItem *c) {')
a_fim = app.index('\nstatic int abrirPorIndice(int i) {', a_ini)
abrir_fn = app[a_ini:a_fim]

ai_ini = app.index('static int abrirPorIndice(int i) {')
ai_fim = app.index('\nstatic int abrirFarolPedido(', ai_ini)
abrir_idx_fn = app[ai_ini:ai_fim]

tr_ini = app.index('static void trocaDeTituloSeSolicitada(void) {')
tr_fim = app.index('\n// EXTRAS DE LEGENDA', tr_ini)
troca_fn = trecho('// ASSISTIR assíncrono', '// LINK EXTERNO')
troca_fn += trecho('static unsigned cwEsperaCiclo;', 'static void tocarPorId(')
troca_fn += app[tr_ini:tr_fim]

il_ini = app.index('    if (o && qual == ILHA_VIVO && !ilhacart_vivo_vale(&ic))')
il_fim = app.index('\n  }\n  { DeepLink dl;', il_ini)
ilha_blk = app[il_ini:il_fim] + '\n'

dl_ini = app.index('static void deeplinkAbrir(const DeepLink *d) {')
dl_fim = app.index('\nstatic void spotAbrir(', dl_ini)
deeplink_fn = app[dl_ini:dl_fim]

ap_ini = app.index('static void alvoPlayer(char *alvo, size_t tam) {')
ap_fim = app.index('\n// --- StreamFit', ap_ini)
alvo_player_fn = app[ap_ini:ap_fim]

rl_ini = app.index('static void renovarListaDoPlayer(void) {')
rl_fim = app.index('\n// RETOMAR PELA FONTE', rl_ini)
renovar_fn = app[rl_ini:rl_fim]

d_ini = app.index('    int idx = -1, eT = 0, eE = 0;',
                  app.index('// Pedidos de abrir um titulo, vindos de qualquer tela.'))
d_fim = app.index('    } else if (tela == TELA_BUSCA && busca_pediu_pessoa(&pedPessoa)) {', d_ini)
dispatch_blk = app[d_ini:d_fim].replace('    SpotPedido pedPessoa;\n', '') + '    }\n'

dd_ini = app.index('  { DeepLink dl;')
dd_fim = app.index('\n  // Da pagina do titulo', dd_ini)
deeplink_dispatch_blk = app[dd_ini:dd_fim] + '\n'

e_ini = app.index('  if (cwEspera == 3) creditoEsperar();')
e_fim = app.index('\n  legendasDaFonte();', e_ini)
espera_blk = app[e_ini:e_fim] + '\n'

pf_ini = app.index('    { static char ultimoAlvo[64] = "";')
pf_fim = app.index('\n    aquecerQuandoChegarem();', pf_ini)
prefetch_blk = app[pf_ini:pf_fim] + '\n'

c_ini = app.index('    int doInicio = detail_pediu_do_inicio();')
c_fim = app.index('    if (detail_pediu_marcar()) {', c_ini)
consumo_blk = app[c_ini:c_fim]

post_ini = app.index('  if (!detail_aberto() && !cwEspera && farolPendExec) {')
post_fim = app.index('\n  // Escolher uma fonte', post_ini)
post_blk = app[post_ini:post_fim] + '\n'

Path(sys.argv[2]).write_text(f'#include "{Path("src/home.c").resolve()}"\n')
src = Path('tests/farol_dica_app.c').read_text()
src = src.replace('/* APP_FAROL_PEND */', farol_pend_blk)
src = src.replace('/* APP_ABRIR_TITULO */', abrir_fn)
src = src.replace('/* APP_ABRIR_POR_INDICE */', abrir_idx_fn)
src = src.replace('/* APP_TROCA_TITULO */', troca_fn)
src = src.replace('/* APP_ILHA_DISPATCH */', ilha_blk)
src = src.replace('/* APP_DEEPLINK_ABRIR */', deeplink_fn)
src = src.replace('/* APP_ALVO_PLAYER */', alvo_player_fn)
src = src.replace('/* APP_RENOVAR_LISTA */', renovar_fn)
src = src.replace('/* APP_HOME_DISPATCH */', dispatch_blk)
src = src.replace('/* APP_DEEPLINK_DISPATCH */', deeplink_dispatch_blk)
src = src.replace('/* APP_CW_ESPERA */', espera_blk)
src = src.replace('/* APP_DETAIL_PREFETCH */', prefetch_blk)
src = src.replace('/* APP_DETAIL_CONSUMO */', consumo_blk)
src = src.replace('/* APP_DETAIL_POST */', post_blk)
Path(sys.argv[1]).write_text(src)
PY

  "$CC_BIN" ${flags[@]+"${flags[@]}"} -DNV_MAPA_PURO -DCURADORIA_TESTE \
    -ffunction-sections -fdata-sections "${gc_flags[@]}" \
    "$work/farol_dica_app_gen.c" src/deeplink.c "${home_srcs[@]}" \
    -I"$work" -Isrc "${sdl_inc[@]}" -O1 -g -pthread -lm \
    -Wall -Wno-deprecated-declarations -Wno-unused-function \
    -o "$bin3"
  NUVIO_DADOS="$work/d3" "$bin3"

  if [ "$(uname -s)" != Darwin ]; then
    gc_flags+=(-Wl,--wrap=cat_item)
  fi
  bin4="$work/toctou"
  "$CC_BIN" ${flags[@]+"${flags[@]}"} -DNV_MAPA_PURO -DCURADORIA_TESTE \
    -ffunction-sections -fdata-sections "${gc_flags[@]}" \
    tests/farol_dica_toctou.c src/deeplink.c "${home_srcs[@]}" \
    -I"$work" -Isrc "${sdl_inc[@]}" -O1 -g -pthread -lm \
    -Wall -Wno-deprecated-declarations -Wno-unused-function \
    -o "$bin4"
  NUVIO_DADOS="$work/d4" "$bin4"
fi

echo "farol_dica: tudo ok"
