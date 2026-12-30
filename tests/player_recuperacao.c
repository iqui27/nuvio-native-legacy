// Usa as transicoes e o pedido real da ilha do player. Sem rede, janela ou
// tempo real: so o decoder, as outras folhas e a saida grafica sao simulados.
#include "../src/player.c"
#include <assert.h>

static Uint32 tick, bufferMs;
static int mobile, pronto, toca, falhou, terminou, dv, menu, reduzido;
static int pedidos;
static float halo;

Uint32 SDL_GetTicks(void) { return tick; }
int layout_modo_mobile(void) { return mobile; }
int video_pronto(void) { return pronto; }
int video_tocando(void) { return toca; }
int video_falhou(void) { return falhou; }
int video_terminou(void) { return terminou; }
int video_iniciando(void) { return 0; }
unsigned video_bufferando_ms(void) { return bufferMs; }
const char *video_url_atual(void) { return "fixture://filme"; }
int trailer_aberto(void) { return 0; }
unsigned trailer_geracao(void) { return 0; }
int dvtela_visivel(void) { return dv; }
int addonguia_aberto(void) { return menu == 1; }
int stream_folha_aberta(void) { return menu == 2; }
int central_aberta(void) { return menu == 3; }
int pausao_visivel(void) { return menu == 4; }
int posplay_visivel(void) { return menu == 5; }
int faixas_aberta(void) { return menu == 6; }
int episodios_aberto(void) { return menu == 7; }
int reacao_visivel(void) { return menu == 8; }
int partescartao_visivel(void) { return menu == 9; }
float stream_folha_anim(void) { return menu == 10 ? 0.75f : 0.0f; }
float faixas_anim(void) { return menu == 11 ? 0.75f : 0.0f; }
float episodios_anim(void) { return menu == 12 ? 0.75f : 0.0f; }
const char *i18n(const char *texto) { return texto; }
void plrilha_pedir(const PlrIlhaPedido *p) {
  assert(p->texto && !strcmp(p->texto, "Retomando…"));
  assert(!p->centro && !p->modal && !p->corpo && !p->ponteiroOk);
  assert(p->aberta && p->semFim && p->baixa && p->respira);
  pedidos++;
}
int ajustes_animacoes_reduzidas(void) { return reduzido; }
void ajustes_acento(float *r, float *g, float *b) { *r = *g = *b = 1; }
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco, float px, float py, float raio,
              float cr, float cg, float cb, float a) {
  (void)r; (void)tex; (void)foco; (void)px; (void)py; (void)raio; (void)cr; (void)cg; (void)cb;
  assert(modo == GFX_DISCO);
  halo = a;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb;
  assert(a == 1.0f);
}

static void tocar(void) {
  aberto = comVideo = pronto = toca = retomadaAplicada = 1;
  esperandoFonte = erroFonte = terminou = falhou = bufferMs = 0;
  strcpy(fonteSessao, video_url_atual());
  recuperacaoAtualizar(tick, 0, 0);
  assert(recuperacao.tocou && !recuperacao.ativa);
}

static void testarEspera(Uint32 inicio) {
  tick = inicio;
  tocar();
  toca = 0;
  tick += 630u; bufferMs = 630u;
  recuperacaoAtualizar(tick, 0, 0);
  assert(recuperacao.ativa && recuperacao.desde == inicio);
  assert(!plr_recuperacao_mostrar(recuperacao, inicio - 1u));
  tick += 200u; bufferMs = pronto = 0;
  recuperacaoAtualizar(tick, 1, 0); // o backend tenta reabrir
  assert(player_recuperacao_automatica().desde == inicio);
  comVideo = retomadaAplicada = 0; esperandoFonte = 1;
  recuperacaoAtualizar(tick, 0, 0);
  assert(recuperacaoSemVideo() && recuperacaoIgnoraTecla(SDLK_RETURN));
  assert(recuperacaoIgnoraTecla(SDLK_PAUSE) && recuperacaoIgnoraTecla(SDLK_LEFT));
  assert(!recuperacaoIgnoraTecla(SDLK_DOWN) && !recuperacaoIgnoraTecla(SDLK_ESCAPE));
  assert(!pedirIlhaRetomada(inicio + 899u, recuperandoNaIlha()));
  assert(pedirIlhaRetomada(inicio + 900u, recuperandoNaIlha()));
  int antes = pedidos;
  for (menu = 1; menu <= 12; menu++) assert(!pedirIlhaRetomada(inicio + 930u, recuperandoNaIlha()));
  menu = 0;
  opcoes.p5.estado = M21_ABERTO;
  assert(!pedirIlhaRetomada(inicio + 931u, recuperacao.ativa));
  opcoes.p5.estado = M21_FECHADO;
  dv = 1;
  assert(!pedirIlhaRetomada(inicio + 932u, recuperandoNaIlha()));
  dv = 0;
  assert(pedidos == antes);
  // O Sense reabre a mesma identidade. Nao comeca outro prazo.
  PlrRecuperacao salva = player_recuperacao_automatica();
  recuperacao = (PlrRecuperacao){0};
  entrada = 0;
  aberturaPagina = visivel = cine.calado = 1;
  player_recuperacao_restaurar(salva);
  assert(entrada == 1 && !aberturaPagina && !visivel);
  tick = inicio + 1000u;
  comVideo = pronto = toca = 1; esperandoFonte = 0;
  recuperacaoAtualizar(tick, 0, 0);
  assert(recuperacaoSemVideo());
  assert(pedirIlhaRetomada(tick, recuperacao.ativa)); // seek nao confirmado
  retomadaAplicada = 1; toca = 0;
  recuperacaoAtualizar(++tick, 0, 0);
  assert(pedirIlhaRetomada(tick, recuperacao.ativa));
  tocar();
  assert(!recuperacaoSemVideo() && !recuperacaoIgnoraTecla(SDLK_RETURN));
  assert(!pedirIlhaRetomada(++tick, recuperacao.ativa));
}

int main(void) {
  aberto = comVideo = pronto = 1; bufferMs = 4000;
  recuperacaoAtualizar(4000u, 0, 0);
  assert(!player_recuperacao_automatica().ativa); // abertura, inclusive com ponto salvo
  testarEspera(0);
  testarEspera(UINT32_MAX - 700u);
  testarEspera(100000u);

  // Dois cortes breves, separados por video saudavel, nao se somam.
  for (int i = 0; i < 2; i++) {
    tick += 850u; bufferMs = 850u;
    recuperacaoAtualizar(tick, 0, 0);
    assert(!pedirIlhaRetomada(tick, recuperacao.ativa));
    tocar();
  }
  int *interrupcoes[] = { &mobile, &canalSessao, &pausaPessoa, &scrubbing, &retomandoSalto,
    &creditosAuto.buscaPendente, &retomarDialogo, &trocaEpisodio, &saindo, &erroFonte, &terminou };
  for (size_t i = 0; i < sizeof interrupcoes / sizeof *interrupcoes; i++) {
    tocar();
    recuperacaoAtualizar(++tick, 1, 0);
    assert(recuperacao.ativa);
    *interrupcoes[i] = 1;
    recuperacaoAtualizar(tick += 1200u, 1, 0);
    assert(!recuperacao.ativa && !player_recuperacao_automatica().ativa);
    *interrupcoes[i] = 0;
  }
  // mini é atômico e não pode ser escrito através de um int *.
  tocar();
  recuperacaoAtualizar(++tick, 1, 0);
  assert(recuperacao.ativa);
  mini = 1;
  recuperacaoAtualizar(tick += 1200u, 1, 0);
  assert(!recuperacao.ativa && !player_recuperacao_automatica().ativa);
  mini = 0;
  tocar();
  recuperacaoAtualizar(++tick, 1, 1); // preparo de seek no Tizen
  assert(!recuperacao.ativa);
  tocar();
  dv = 1;
  recuperacaoAtualizar(++tick, 1, 0);
  assert(!recuperacao.ativa);
  dv = 0;

  // O mesmo ponto usado por plrilha varia o halo, mas fica fixo sob as
  // duas politicas de movimento reduzido. O centro segue legivel.
  for (int modo = 0; modo < 3; modo++) {
    reduzido = modo == 1;
    anim_politica_reduzida = modo == 2;
    plrui_respira(10, 10, 10, 300u, 1);
    float primeiro = halo;
    plrui_respira(10, 10, 10, 900u, 1);
    assert(modo ? primeiro == halo : primeiro > halo);
  }
  puts("player_recuperacao: espera unica, ilha, menus, retomada e movimento reduzido OK");
  return 0;
}
