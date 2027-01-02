// Fluxo 11. Usa o player, o catálogo local e a rotina de captura da suíte de TV.
//   VIDRO=1 bash tests/player_osd_novo_shot.sh <dir> --menus
// Só os dados das marcas e do resumo são fixos aqui. O desenho e os eventos
// passam pelas folhas reais. nav21_offline() desliga a rede antes da abertura.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "central.h"
#include "playinfo.h"
#include "perdifio.h"
#include "cenas.h"
#include "reacao.h"

static int marcasMenu(const char *imdb, int temporada, int episodio, MarcaCena *out, int max) {
  const int tempos[] = { 771, 408, 135 };
  int n = (int)(sizeof tempos / sizeof tempos[0]);
  if (!out) return n;
  if (max < n) n = max;
  for (int i = 0; i < n; i++) {
    out[i] = (MarcaCena){ .tipo = 's', .temporada = temporada, .episodio = episodio,
                          .seg = tempos[i], .durSeg = 3430 };
    snprintf(out[i].id, sizeof out[i].id, "%s", imdb);
  }
  return n;
}

static unsigned pedirResumoMenu(const char *chave, char *corpo) {
  (void)chave;
  free(corpo);
  return 1;
}
static PerdiFioEstado resumoMenu(unsigned id, PerdiResultado *res, char *dst, size_t n) {
  (void)id;
  if (res) *res = PERDI_OK;
  if (dst && n) snprintf(dst, n, "%s",
    "[02:15] O livro de Ricken | Mark encontra um exemplar do livro.\n"
    "[06:48] O pedido de Helly | Helly procura uma forma de ir embora.\n"
    "[12:51] No corredor | Irving reencontra Burt no corredor.");
  return PERDIFIO_PRONTO;
}

static int capturarFolha(const char *nome);
#define NV_SHOT_MENUS
#define cenas_listar_titulo marcasMenu
#define perdifio_estado resumoMenu
#define perdifio_pedir pedirResumoMenu
#include "player_osd_novo_shot.c"
#undef perdifio_pedir
#undef perdifio_estado
#undef cenas_listar_titulo

static void estiloMenu(void) {
  // Como em menusTV(), as faixas simuladas não substituem o relógio da cena.
  player_shot_video(0);
  simularFaixas();
  player_shot_estado(relogio, instante, 3430, 1, PLR_CC, 1, 0);
  quadrosFoto(52, 1);
  tecla(SDLK_DOWN);
  quadrosFoto(32, 1);
  assert(!barraFoco && botao == PLR_CC);
  tecla(SDLK_RETURN);
  assert(player_pediu_faixas() == 2);
  faixas_abrir_em(1);
  quadrosFoto(42, 1);
  // Dependendo do aparelho a busca pode faltar. Estilo fica acima de Áudio.
  for (int j = 0; j < 9; j++) teclaFolha(faixas_evento, SDLK_DOWN);
  teclaFolha(faixas_evento, SDLK_UP);
  quadrosFoto(25, 1);
  teclaFolha(faixas_evento, SDLK_RETURN);
  foto("estilo");
  assert(faixas_aberta() && faixas_estilo_topo() && faixas_previa_estilo());
  teclaFolha(faixas_evento, SDLK_RETURN);
  foto("tamanho");
  assert(faixas_estilo_controle() >= 0);
  teclaFolha(faixas_evento, SDLK_ESCAPE);
  assert(faixas_estilo_topo() && faixas_estilo_controle() < 0);
  quadrosFoto(36, 1);
  teclaFolha(faixas_evento, SDLK_ESCAPE);
  quadrosFoto(36, 1);
  assert(faixas_aberta() && !faixas_estilo_topo());
  teclaFolha(faixas_evento, SDLK_ESCAPE);
  quadrosFoto(36, 1);
  assert(!faixas_aberta() && botao == PLR_CC && !barraFoco);
}

static void avaliacaoMenu(VideoSimulacao v) {
  assert(ajustes_shot_valor("proximoAutoLocal", 0));
  v.pos = 3390;
  v.tocando = 0;
  player_shot_estado(relogio, (float)v.pos, (float)v.duracao, 1, PLR_CC, 1, 0);
  player_shot_esconder();
  video_simular(&v);
  quadros(36);
  posplay_shot(0, 1, 1, 5, relogio + 8720);
  quadros(40);
  assert(posplay_visivel());
  assert(reacao_p5c_abrir(item(), 1, 1, 4));
  quadros(48);
  assert(reacao_p5c_ativa() && posplay_pausado_por_avaliacao());
  salvar("avaliar");
}

static void abrirPelaOpcao(const char *nome) {
  // A partir de Proporção, navegue somente com o controle. Uma mudança de
  // fileira deve falhar aqui se a ação deixar de ser alcançável.
  static const struct { const char *nome; int id, abaixo, direita; } folhas[] = {
    { "mais", OP_MAIS, 6, 0 }, { "info", OP_PLAYINFO, 5, 0 },
    { "elenco", OP_NESTE, 2, 0 }, { "resumo", OP_PERDI, 1, 1 },
    { "marcas", OP_CENAS, 3, 3 }
  };
  int id = -1;
  for (size_t i = 0; i < sizeof folhas / sizeof folhas[0]; i++) {
    if (strcmp(nome, folhas[i].nome)) continue;
    id = folhas[i].id;
    for (int j = 0; j < folhas[i].abaixo; j++) tecla(SDLK_DOWN);
    for (int j = 0; j < folhas[i].direita; j++) tecla(SDLK_RIGHT);
    break;
  }
  assert(id >= 0 && opn.id == id && opnHabilitado(id));
  tecla(SDLK_RETURN);
  if (id == OP_PERDI) {
    assert(perdiAberto);
    // O arquivo de teste não tem diálogo. Disponibilize a resposta local.
    perdiModo = PERDI_MODO_PEDIR_DOC;
    perdiId = 1;
  }
  foto(nome);
  switch (id) {
    case OP_MAIS:     assert(central_aberta()); break;
    case OP_PLAYINFO: assert(playinfo_aberto()); break;
    case OP_NESTE:    assert(nesteAberto); break;
    case OP_PERDI:    assert(perdiAberto && mtv.nM == 3); break;
    case OP_CENAS:    assert(cenasAberto && cenasDoTituloAtual(NULL, 0) == 3); break;
  }
  if (id == OP_MAIS) teclaFolha(central_evento, SDLK_ESCAPE);
  else if (id == OP_PLAYINFO) {
    SDL_Event voltar = { .key = { .type = SDL_KEYDOWN, .keysym.sym = SDLK_ESCAPE } };
    playinfo_event(&voltar);
    voltar.type = SDL_KEYUP;
    playinfo_event(&voltar);
  } else tecla(SDLK_ESCAPE);
  quadrosFoto(60, 1);
  assert(player_opcoes_aberta() && opn.id == id);
  tecla(SDLK_ESCAPE);
  quadrosFoto(48, 1);
  assert(!player_opcoes_aberta() && !barraFoco && botao == PLR_OPTIONS);
  verificarFundo(1);
}

static int capturarFolha(const char *nome) {
  VideoSimulacao v = { .largura = 3840, .altura = 1606, .aceita = 1, .pronto = 1,
    .tocando = 1, .pos = instante, .duracao = 3430, .buscaMove = 1,
    .dv = 1, .atmos = 1, .nLeg = 1, .nAudio = 1 };
  assert(nome);
  faixa(&v.audio[0], "English", "en", "A_TRUEHD");
  faixa(&v.leg[0], "Português (Brasil)", "pt-BR", "S_TEXT/UTF8");
  video_simular(&v);
  player_shot_tocou("fixture://episodio.mp4", instante, 3430);
  player_shot_video(1);
  if (!strcmp(nome, "estilo")) estiloMenu();
  else if (!strcmp(nome, "avaliar")) avaliacaoMenu(v);
  else {
    player_shot_foco(PLR_OPTIONS, 0);
    tecla(SDLK_RETURN);
    quadrosFoto(48, 1);
    assert(player_opcoes_aberta() && opn.id == OP_PROPORCAO);
    if (!strcmp(nome, "principais")) {
      salvar("40-opcoes");
      tecla(SDLK_ESCAPE);
      quadrosFoto(42, 1);
      assert(!player_opcoes_aberta() && !barraFoco && botao == PLR_OPTIONS);
      player_shot_video(0);
      menusTV();
    } else abrirPelaOpcao(nome);
  }
  conferirMaterialPlayer();
  return 0;
}
