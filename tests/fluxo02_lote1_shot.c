// CAPTURAS DO FLUXO 02 · LOTE 1 (hero [spec] + More + overlays) PELA PAGINA DE
// PRODUCAO. O app inteiro (src/*.c menos main.c, build de tests/farol_shot.sh
// com -DNV_SHOT_HOOKS) desenha cada estado: a pagina do titulo abre por
// detail_abrir, anda por detail_evento (teclas KEYDOWN/KEYUP de verdade) e
// desenha por detail_atualizar/detail_desenhar, em ingles e 1920x1080, num FBO.
// Este arquivo faz so o papel do roteador de app.c (a ilha do relogio por
// cima da pagina, o pedido de foco do relogio) e o da fixture.
//
// FIXTURE DETERMINISTICA (sem rede: o shell roda o Docker com --network none):
//   - catalogo: MobLand S2:E2 em andamento (50%, 22 min, "The Afterhours"),
//     arte e wordmark do pacote do lote como arquivos locais; um segundo item
//     igual sem logo (H-08). Id fora do IMDb ("nvteste-..."), para nenhum fio
//     de extras sair;
//   - extras: 2 temporadas, 17 episodios exibidos e 7 trailers publicados por
//     extras_shot_titulo (o que o fio publicaria);
//   - perfil sintetico: Trakt vinculado com credencial falsa (a linha "Add to a
//     list" pede Trakt) e servidor social configurado ("Recommend to a friend");
//   - escala de texto 100% (a da prancha; a de fabrica e 85%);
//   - relogio parado em 21:33 UTC (time() interposto); o destaque e o de
//     fabrica, o $accent da prancha (ajustes_acento_entrada): a pessoa nao
//     escolheu outro.
// PRE-CONDICOES EXPLICITAS (o que ainda nao sai so de entrada de producao):
//   - F77sU (50%): a mola da superficie do More parada em 0,5
//     (detmais_shot_mola) depois de o OK de producao abrir a ilha;
//   - ZnzeM: a fonte do trailer e uma resposta do IMDb sem rede
//     (trailerimdb_shot_definir) e o player e o trailer falso do teste, com o
//     video simulado em 0:48 de 2:24; o OK no Trailer do hero abre, DIR/ESQ
//     buscam +-10 s (a posicao e conferida) e OK/OK mostram a moldura. O plano de video fica ATRAS do GL: a captura compoe a
//     arte por baixo do furo (alfa), como a TV;
//   - a ficha (NjJ50) mostra a sinopse longa do provedor; o hero mostra a
//     curta: o item do catalogo troca a sinopse entre os dois grupos.
// O FOCO MEDIDO: detail_shot_foco le o estado de producao depois de cada
// passo; o shell compara com o expectedFocus do CAPTURE-MAP. Os retornos
// (Voltar de cada overlay devolve o foco a acao de origem) entram como
// conferencias aqui.
//
//   bash tests/fluxo02_lote1_shot.sh [pasta]
#include "detail.h"
#include "detmais.h"
#include "dethero.h"
#include "rewatchui.h"
#include "sinopse.h"
#include "trailer.h"
#include "video.h"
#include "catalogo.h"
#include "extras.h"
#include "home.h"
#include "ilha.h"
#include "trakt.h"
#include "logoapp.h"
#include "ajustes.h"
#include "idioma.h"
#include "dados.h"
#include "gfx.h"
#include "gl_compat.h"
#include "text.h"
#include "tex_cache.h"
#include "ponteiro.h"
#include "ctxmenu.h"
#include "app.h"
#include "player.h"
#include "streams.h"
#include "trava.h"
#include "listas.h"
#include "progresso.h"
#include "partes.h"
// A escolha manual de fonte pelo caminho real (app.c, ja usado por tests/fonte_troca.c).
void app_shot_escolher_fonte(int fonte);
// "Arquivos desta fonte" pelo caminho real (abrirParte) e os links pedidos ao TorBox.
void app_shot_escolher_parte(int fonte, const PartesLista *l, int k);
int  app_shot_parte_pedidos(void);
// O roteador do Mark as watched (marcarAssistidoSeSolicitado), sem o resto do quadro.
void app_shot_marcar_assistido(void);
// Rodada F: a folha de fontes pelo caminho real (nomeParaFolha: a identidade e
// a geracao dela), o consumidor real da escolha em "Arquivos desta fonte", a
// vigia das partes (a entrega do link) e quantos links chegaram ao player.
void app_shot_abrir_folha(void);
void app_shot_consumir_parte(void);
void app_shot_vigiar_partes(void);
int  app_shot_parte_entregas(void);
// O gancho de catalogo existente (CAT_TESTE_ANTES_TRAVA, -DNV_CAT_TEST_ANTES_TRAVA
// no build das capturas): roda entre a gravacao do arquivo e a trava do espelho.
void nv_cat_teste_antes_trava(void);
// Rodada G: a ligacao de producao dos filtros do jornal no pull da conta e a
// fase/ponto do pedido de arquivo (o Retomar da parte guardada).
void app_shot_ligar_filtros_conta(void);
int  app_shot_parte_fase(double *pos);
#include "menu.h"
#include "salvospainel.h"
#include "rewatch.h"
#include "vistoep.h"
#include "reacao.h"
#include "listasescrita.h"
#include "travaui.h"
#include "trailerimdb.h"
#include "episodios.h"
#include "contapend.h"
#include "contalib.h"
#include "visto.h"
#include "debrid.h"
#include "sessao.h"
#include "perfis.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// 2026-11-30 21:33:00 UTC: o relogio da prancha (com TZ=UTC).
#define RELOGIO_FIXO ((time_t)1796074380)
time_t time(time_t *t) {
  if (t) *t = RELOGIO_FIXO;
  return RELOGIO_FIXO;
}

#define ID_COM_LOGO "nvteste-mobland"
#define ID_SEM_LOGO "nvteste-mobland-semlogo"
// Um titulo com id do IMDb (o corpo do Trakt so aceita "tt..."), so para a
// prova do envio de Add to a list.
#define ID_LISTA "tt9900003"
#define SINOPSE_CURTA "Harry Da Souza, the fixer London\xe2\x80\x99s crime families can\xe2\x80\x99t do without, " \
  "is pulled between the Harrigans and the Stevensons."
#define SINOPSE_LONGA SINOPSE_CURTA " When a botched job leaves a Stevenson heir missing, Harry has days " \
  "to bury the fallout before the two families go to war. Season 2 follows the truce Conrad Harrigan " \
  "forced at the end of season 1, and the people who want it broken."
static const char *const ELENCO[] = { "Tom Hardy", "Pierce Brosnan", "Paddy Considine", "Lara Pulver", "Anson Boon" };
static const char *const TRAILERS[] = { "Official Series Trailer", "Teaser", "Season 2 Trailer", "Clip",
                                        "Featurette", "Behind the Scenes", "Recap" };
static const int TEMPS[] = { 1, 2 };

static GLuint fbo, fboTex;
static int falhas;
static const char *pasta;
static char dirAssets[1024], arteArq[1200], logoArq[1200];
static SDL_Surface *arteVideo;   // o "plano de video" do trailer (ZnzeM)
static CatItem itens[3];

#define CONF(c, o) do { if (c) printf("  ok: %s\n", o); else { printf("  FALHA: %s\n", o); falhas++; } } while (0)

static void item(CatItem *c, const char *id, int comLogo, const char *sinopse) {
  int i;
  memset(c, 0, sizeof *c);
  snprintf(c->imdb, sizeof c->imdb, "%s", id);
  snprintf(c->tipo, sizeof c->tipo, "series");
  snprintf(c->titulo, sizeof c->titulo, "MobLand");
  snprintf(c->genero, sizeof c->genero, "S\xc3\xa9rie \xc2\xb7 Crime \xc2\xb7 Drama");
  snprintf(c->meta, sizeof c->meta, "2025\xe2\x80\x93" "2026");
  snprintf(c->sinopse, sizeof c->sinopse, "%s", sinopse);
  snprintf(c->direcao, sizeof c->direcao, "Ronan Bennett");
  for (i = 0; i < 5; i++) snprintf(c->elenco[i].nome, sizeof c->elenco[i].nome, "%s", ELENCO[i]);
  c->nElenco = 5;
  c->nota = 83;
  c->progresso = 50; c->temporada = 2; c->episodio = 2; c->restanteMin = 22;
  snprintf(c->nomeEpisodio, sizeof c->nomeEpisodio, "The Afterhours");
  c->temporadas[0] = 1; c->temporadas[1] = 2; c->nTemporadas = 2;
  snprintf(c->backdrop, sizeof c->backdrop, "%s", arteArq);
  snprintf(c->backdropCatalogo, sizeof c->backdropCatalogo, "%s", arteArq);
  snprintf(c->poster, sizeof c->poster, "%s", arteArq);
  if (comLogo) snprintf(c->logo, sizeof c->logo, "%s", logoArq);
}
static void catalogoOrdem(const char *sinopse, int trocado) {
  item(&itens[trocado ? 1 : 0], ID_COM_LOGO, 1, sinopse);
  item(&itens[trocado ? 0 : 1], ID_SEM_LOGO, 0, sinopse);
  item(&itens[2], ID_LISTA, 0, sinopse);
  snprintf(itens[2].titulo, sizeof itens[2].titulo, "Lista Teste");
  cat_definir_tudo(itens, 3, NULL, 0);
}
static void catalogo(const char *sinopse) {
  catalogoOrdem(sinopse, 0);
}
static void extras(void) {
  const CatItem *c = cat_item(detail_indice());
  extras_shot_titulo(c ? c->imdb : "", TEMPS, 2, TRAILERS, 7, 6, 17);
}

// ---- o laco de quadro (a ordem de main.c/app.c) -----------------------------
static Uint32 agora(void) { return SDL_GetTicks(); }
static void quadro(void) {
  Uint32 t = agora();
  SDL_PumpEvents();
  tex_bombear(12);
  detail_atualizar(1.0f / 60.0f, t);
  txt_novo_quadro();
  tex_novo_quadro();
  gfx_novo_quadro();
  ponteiro_quadro(t);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, 1920, 1080);
  glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  detail_desenhar(t);
  // app.c: a ilha por cima da pagina (relogioCabe + ilha_coberta).
  ilha_relogio_visivel(!detail_relogio_oculto() && !trailer_cheia());
  ilha_posicionar(detail_tem_servidores() ? 2 : 1);
  ilha_coberta(detail_cobre_ilha());
  ilha_desenhar(t);
  if (ctx_aberto()) ctx_atualizar(1.0f / 60.0f, t);   // app.c: o menu do cartaz por cima
  ponteiro_desenhar();   // fecha a lista de alvos do quadro (o hit-test le esta)
}
static void quadros(int n) { while (n-- > 0) { quadro(); SDL_Delay(8); } }

static int irPara(const char *rot);
// O DESPACHO DE main.c: o ponteiro ve o evento primeiro (setas escondem o
// cursor, OK duplicado de um clique e engolido) e entrega a app_evento, o
// despacho comum REAL (o filtro do OK, a ilha do relogio, a barra lateral, a
// folha de espera, os menus e por fim a pagina do titulo).
static void despachar(SDL_Event *e) { if (!ponteiro_evento(e, app_evento)) app_evento(e); }
// Perda de foco da janela: main.c a entrega direto a app_evento.
static void janelaPerdeuFoco(void) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_WINDOWEVENT; e.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
  app_evento(&e);
}
// A ilha More que fechou ainda volta para o «…» (a pagina segura as teclas ate
// ela pousar, detail.c): espera a producao terminar antes da proxima tecla.
static void maisPousou(void) {
  int i;
  for (i = 0; i < 400 && detmais_visivel() >= .003f; i++) quadros(1);
}
// Com a ilha aberta, espera a superficie assentar (detmais_pronto).
static void maisPronto(void) {
  int i;
  for (i = 0; i < 400 && detmais_aberto() && !detmais_pronto(); i++) quadros(1);
}
static void tecla(SDL_Keycode k);
static void abrir(int indice);
static int maisAte(int acao);
static void confFoco(const char *esperado, const char *o);
// O trailer chega DEPOIS da abertura (P2): com o foco em Rate, o trailer entra
// na linha antes dele e o foco medido tem de continuar em Rate.
static void trailerAtrasado(void) {
  static const char *const nenhum[1] = { "" };
  CONF(irPara("Rate"), "foco no Rate antes do trailer chegar");
  extras_shot_titulo(cat_item(detail_indice())->imdb, TEMPS, 2, nenhum, 0, 6, 17);
  quadros(6);
  confFoco("Rate", "sem trailer na linha, o foco segue em Rate");
  extras();
  quadros(6);
  confFoco("Rate", "o trailer chegou e entrou antes de Rate: o foco segue em Rate");
}
// Um evento solto pela pagina (sem quadro entre eles).
static void evento(int tipo, SDL_Keycode k, SDL_Scancode sc) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo; e.key.keysym.sym = k; e.key.keysym.scancode = sc; e.key.timestamp = agora();
  despachar(&e);
}
// P1 (gesto): o OK e armado em Rate; o trailer entra antes de Rate ENTRE o
// KEYDOWN e o KEYUP, sem quadro no meio; o KEYUP de outra tecla fisica nao
// conclui; o do Return abre a reacao (a acao armada), nunca o Trailer.
static void gestoArmado(void) {
  static const char *const nenhum[1] = { "" };
  CONF(irPara("Rate"), "gesto: foco no Rate");
  extras_shot_titulo(cat_item(detail_indice())->imdb, TEMPS, 2, nenhum, 0, 6, 17);
  quadros(4);
  confFoco("Rate", "gesto: sem trailer, Rate");
  evento(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  extras();                                  // o trailer chegou com o OK descido
  evento(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_KP_ENTER);
  CONF(!dethero_nota_aberta() && !trailer_cheia(), "gesto: soltar outra tecla fisica nao conclui");
  evento(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  CONF(dethero_nota_aberta() && !trailer_cheia(), "gesto: o KEYUP do Return abre a reacao (acao armada), nao o Trailer");
  tecla(SDLK_ESCAPE);
  confFoco("Rate", "gesto: Voltar devolve o foco ao Rate");
  // OK descido em Rate, Baixo (vai as fileiras) e a soltura do MESMO OK: o
  // gesto foi cancelado pela seta; nada age no foco novo.
  evento(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  evento(SDL_KEYDOWN, SDLK_DOWN, SDL_SCANCODE_DOWN);
  evento(SDL_KEYUP, SDLK_DOWN, SDL_SCANCODE_DOWN);
  quadros(4);
  evento(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(2);
  CONF(!dethero_nota_aberta() && !detail_pedido_usuario_pendente() && !detmais_aberto(),
       "gesto: OK + Baixo + soltar o OK nao age (nem reacao, nem reproducao)");
  tecla(SDLK_UP);
  quadros(20);
  CONF(irPara("Rate"), "gesto: Cima volta ao hero");
  // A MESMA tecla OK repetida depois do cancelamento (o .tpk manda o OK
  // segurado como KEYDOWNs novos, repeat 0): engolida ate o KEYUP dela.
  evento(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  evento(SDL_KEYDOWN, SDLK_DOWN, SDL_SCANCODE_DOWN);
  evento(SDL_KEYUP, SDLK_DOWN, SDL_SCANCODE_DOWN);
  quadros(4);
  evento(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);   // repetido
  evento(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(4);
  evento(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(2);
  CONF(!dethero_nota_aberta() && !detail_pedido_usuario_pendente() && !detmais_aberto() &&
       !rewatchui_confirmar_aberta(), "gesto: OK + Baixo + OK repetido + soltar o OK nao rearma nem age");
  tecla(SDLK_UP);
  quadros(20);
  CONF(irPara("Rate"), "gesto: de volta ao Rate");
  tecla(SDLK_RETURN);
  CONF(dethero_nota_aberta(), "gesto: o OK seguinte (novo) volta a agir");
  tecla(SDLK_ESCAPE);
  quadros(10);
}
// O alvo que o pointer registrou para o botao `a` da confirmacao (ultimo
// quadro fechado): os alvos com focar e ativar, menores que a tela.
static int alvoBotao(int a, float *cx, float *cy) {
  const PonteiroAlvo *v;
  int i, n = ponteiro_teste_lista(&v);
  for (i = n - 1; i >= 0; i--)
    if (v[i].focar && v[i].ativar && v[i].a == a && v[i].w < 900.0f) {
      *cx = v[i].x + v[i].w * 0.5f; *cy = v[i].y + v[i].h * 0.5f; return 1;
    }
  return 0;
}
// Start over pela confirmacao: o pedido sai com o alvo travado (id, S2:E2 e o
// ciclo da pagina), por OK, por clique (Magic Remote) e por toque.
static void inicioTravado(int via) {
  char id[64], m[200];
  int t = -1, e = -1;
  unsigned ciclo = 0;
  float x = 0, y = 0;
  SDL_Event ev;
  static const char *const nome[] = { "OK", "clique", "toque", "Resume" };
  CONF(irPara("More options"), "inicio: foco no More");
  tecla(SDLK_RETURN); quadros(40);
  CONF(maisAte(DMAIS_INICIO), "inicio: More > Play from the beginning");
  tecla(SDLK_RETURN); quadros(6);
  CONF(rewatchui_confirmar_aberta(), "inicio: confirmacao aberta");
  (void)detail_pediu_do_inicio();
  if (via == 0) tecla(SDLK_RETURN);
  else if (via == 3) { tecla(SDLK_RIGHT); tecla(SDLK_RETURN); }   // Resume
  else {
    CONF(alvoBotao(0, &x, &y), "inicio: o botao Start over registrou alvo de ponteiro");
    memset(&ev, 0, sizeof ev);
    if (via == 1) {
      ev.type = SDL_MOUSEMOTION; ev.motion.x = (int)x; ev.motion.y = (int)y;
      ponteiro_evento(&ev, app_evento); quadros(2);
      ev.type = SDL_MOUSEBUTTONDOWN; ev.button.button = SDL_BUTTON_LEFT; ev.button.x = (int)x; ev.button.y = (int)y;
      ponteiro_evento(&ev, app_evento);
      ev.type = SDL_MOUSEBUTTONUP; ponteiro_evento(&ev, app_evento);
    } else {
      ev.type = SDL_FINGERDOWN; ev.tfinger.touchId = 1; ev.tfinger.fingerId = 1;
      ev.tfinger.x = x / 1920.0f; ev.tfinger.y = y / 1080.0f; ev.tfinger.timestamp = agora();
      ponteiro_evento(&ev, app_evento);
      quadros(1);
      ev.type = SDL_FINGERUP; ev.tfinger.timestamp = agora();
      ponteiro_evento(&ev, app_evento);
    }
    quadros(2);
  }
  CONF(!rewatchui_confirmar_aberta(), "inicio: a escolha fecha a confirmacao");
  quadros(1);   // detail_atualizar consome a escolha (teclado, clique e toque iguais)
  (void)id; (void)ciclo;
  app_shot_rotear_detalhe();   // o roteador REAL abre o player
  player_episodio_atual(&t, &e);
  snprintf(m, sizeof m, "inicio por %s: o player abre S2:E2 %s (T%dE%d, sem retomada %d)", nome[via],
           via == 3 ? "retomando" : "do inicio", t, e,
           player_sem_retomada());
  CONF(player_aberto() && t == 2 && e == 2 && player_sem_retomada() == (via != 3), m);
  snprintf(m, sizeof m, "inicio por %s: ponto de retomada aplicado %d%% (esperado %d%%)", nome[via],
           player_shot_retomada_pct(), via == 3 ? 50 : 0);
  CONF(player_shot_retomada_pct() == (via == 3 ? 50 : 0), m);
  player_encerrar();
  quadros(10);
  CONF(!player_aberto(), "inicio: o player fechou; a pagina segue");
}
// A TRAVA DE SERIE (dois perfis, Separados; o outro no S1E1). Rotas pelo
// roteador real: a espera guarda alvo, intencao e ciclo; Voltar descarta;
// outra pagina (ciclo) nao toca nada; "Assistir mesmo assim" libera Start over
// e Resume com o alvo e a intencao certos.
static int travaIt = -1;
static TravaPerfil travaPf[2];
static void travaArmar(void) {
  int perfis[2] = { 1, 2 };
  memset(travaPf, 0, sizeof travaPf);
  travaPf[0].indice = 1; travaPf[0].primario = 1; snprintf(travaPf[0].nome, sizeof travaPf[0].nome, "Teste");
  travaPf[1].indice = 2; snprintf(travaPf[1].nome, sizeof travaPf[1].nome, "Jerry");
  trava_definir_perfis(travaPf, 2, 1);
  travaIt = trava_criar(ID_COM_LOGO, "MobLand", "", TRAVA_SEPARADOS, 0, perfis, 2);   // Juntos nao segura ninguem
}
static void travaDesfazer(void) {
  const Trava *tv = travaIt >= 0 ? trava_i(travaIt) : NULL;
  if (tv) { char tid[64]; snprintf(tid, sizeof tid, "%s", tv->id); trava_apagar(tid); }
  travaIt = -1;
  // De volta a conta do perfil sintetico (um perfil): com dois, a linha "Lock
  // series" do More existe (travaui_disponivel) e as capturas a teriam.
  trava_definir_perfis(travaPf, 1, 1);
}
static void travaTecla(SDL_Keycode k) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = k;
  despachar(&ev);   // app.c: com a folha de espera aberta, a tecla e dela
  ev.type = SDL_KEYUP; despachar(&ev);
  quadros(1);
}
// More > Play from the beginning > Start over (via 0) ou Resume (via 1), e o
// roteador; a trava segura. Devolve 1 com a espera aberta e o pedido pendente.
static int travaSegura(int via, int t, int e, const char *o) {
  char id[64], m[200];
  int pt = 0, pe = 0, ini = -1;
  CONF(irPara("More options"), "trava: foco no More");
  tecla(SDLK_RETURN); quadros(40);
  CONF(maisAte(DMAIS_INICIO), "trava: More > Play from the beginning");
  tecla(SDLK_RETURN); quadros(6);
  if (via == 1) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  quadros(1);
  app_shot_rotear_detalhe();
  snprintf(m, sizeof m, "trava %s: o roteador abre a espera, nao o player", o);
  CONF(travaui_aberta() && !player_aberto(), m);
  snprintf(m, sizeof m, "trava %s: alvo T%dE%d e intencao pendentes", o, t, e);
  CONF(app_shot_conf_pendente(id, sizeof id, &pt, &pe, &ini) && !strcmp(id, ID_COM_LOGO) && pt == t && pe == e &&
       ini == (via == 0), m);
  return travaui_aberta();
}
static void inicioPelaTrava(void) {
  char m[200];
  int t = 0, e = 0;
  travaArmar();
  CONF(travaIt >= 0 && travaui_segura(ID_COM_LOGO, detail_indice(), 2, 2, NULL, NULL),
       "trava: a serie esta travada em S2:E2 para o perfil ativo");
  // 1. Voltar na espera: a intencao morre; um pedido comum depois nao a herda.
  travaSegura(0, 2, 2, "(Voltar)");
  travaTecla(SDLK_ESCAPE);
  CONF(!travaui_aberta(), "trava (Voltar): a espera fecha");
  app_shot_rotear_detalhe();
  CONF(!app_shot_conf_pendente(NULL, 0, NULL, NULL, NULL), "trava (Voltar): o pedido pendente e descartado");
  detail_pedir_reproduzir();   // um pedido externo qualquer na mesma pagina
  app_shot_rotear_detalhe();
  CONF(!app_shot_conf_pendente(NULL, 0, NULL, NULL, NULL) && !player_aberto(),
       "trava (Voltar): o pedido seguinte nao herda Start over (a trava o segura de novo, sem intencao)");
  if (travaui_aberta()) travaTecla(SDLK_ESCAPE);
  app_shot_rotear_detalhe();
  // 2. Outra pagina (ciclo novo) com a espera aberta: Assistir mesmo assim
  //    nao toca nada na pagina de agora.
  travaSegura(0, 2, 2, "(ciclo)");
  abrir(1);
  CONF(travaui_aberta(), "trava (ciclo): outra ficha abriu com a espera por cima");
  travaTecla(SDLK_RETURN);
  CONF(!travaui_aberta(), "trava (ciclo): Assistir mesmo assim fecha a espera");
  app_shot_rotear_detalhe();
  CONF(!player_aberto() && !detail_pedido_usuario_pendente() && !app_shot_conf_pendente(NULL, 0, NULL, NULL, NULL),
       "trava (ciclo): a pagina mudou, nada toca");
  abrir(0);
  // 3. Start over liberado: S2:E2 do inicio.
  travaSegura(0, 2, 2, "(Start over)");
  travaTecla(SDLK_RETURN);
  app_shot_rotear_detalhe();
  player_episodio_atual(&t, &e);
  snprintf(m, sizeof m, "trava (Start over): liberada, o player abre S2:E2 do inicio (T%dE%d, retomada %d%%)", t, e,
           player_shot_retomada_pct());
  CONF(player_aberto() && t == 2 && e == 2 && player_sem_retomada() && player_shot_retomada_pct() == 0, m);
  player_encerrar();
  quadros(10);
  // 4. Resume liberado (S2:E3, ainda nao liberado): retoma do ponto salvo.
  itens[0].episodio = 3;
  snprintf(itens[0].nomeEpisodio, sizeof itens[0].nomeEpisodio, "The Long Table");
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(6);
  travaSegura(1, 2, 3, "(Resume)");
  travaTecla(SDLK_RETURN);
  app_shot_rotear_detalhe();
  player_episodio_atual(&t, &e);
  snprintf(m, sizeof m, "trava (Resume): liberada, o player abre S2:E3 retomando (T%dE%d, retomada %d%%)", t, e,
           player_shot_retomada_pct());
  CONF(player_aberto() && t == 2 && e == 3 && !player_sem_retomada() && player_shot_retomada_pct() == 50, m);
  player_encerrar();
  quadros(10);
  catalogo(SINOPSE_CURTA);
  quadros(6);
  travaDesfazer();
  CONF(!travaui_segura(ID_COM_LOGO, detail_indice(), 2, 2, NULL, NULL) && !travaui_disponivel(),
       "trava: desfeita; a conta volta a um perfil (sem Lock series no More)");
}
// Sources for S2:E2: o roteador recebe a folha de fontes com o episodio travado.
static void fontesTravadas(void) {
  int t = -1, e = -1;
  CONF(irPara("More options"), "fontes: foco no More");
  tecla(SDLK_RETURN); quadros(40);
  CONF(detmais_acao(detmais_foco()) == DMAIS_FONTES, "fontes: 1a linha Sources");
  tecla(SDLK_RETURN);
  app_shot_rotear_detalhe();   // o roteador REAL (app.c: rotearDetalhe)
  CONF(stream_folha_aberta() && app_shot_folha_ep(&t, &e) && t == 2 && e == 2,
       "fontes: o roteador abre a folha de fontes com S2:E2 travado");
  { SDL_Event ev;
    memset(&ev, 0, sizeof ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_ESCAPE;
    despachar(&ev);   // app.c: com a folha aberta, a tecla e dela
    ev.type = SDL_KEYUP; despachar(&ev); }
  quadros(20);
  CONF(!stream_folha_aberta(), "fontes: Voltar fecha a folha");
  confFoco("More options", "fontes: o foco volta ao More");
}
// Add to a list, ATE O ENVIO: a escrita do Trakt sai pelo transporte de teste
// (lstesc_teste_envio) e o corpo e conferido. O seletor abre para "Lista Teste"
// (tt9900003); o catalogo e republicado sem ele (outra obra no indice) antes da
// escolha da lista; o envio leva o IMDb e o tipo de quando o seletor abriu.
static char envMetodo[8], envUrl[200], envCorpo[900];
static int envN;
static int envioTeste(const char *metodo, const char *url, const char *corpo, char **resp) {
  snprintf(envMetodo, sizeof envMetodo, "%s", metodo ? metodo : "");
  snprintf(envUrl, sizeof envUrl, "%s", url ? url : "");
  snprintf(envCorpo, sizeof envCorpo, "%s", corpo ? corpo : "");
  envN++;
  *resp = malloc(3);
  if (*resp) memcpy(*resp, "{}", 3);
  return 201;
}
static void listaIdentidade(void) {
  const CatItem *c;
  SDL_Event e;
  int i;
  char m[300];
  lstesc_teste_envio(envioTeste);
  abrir(2);
  CONF(irPara("More options"), "lista: foco no More (Lista Teste)");
  tecla(SDLK_RETURN); quadros(40);
  CONF(maisAte(DMAIS_LISTA), "lista: More > Add to a list");
  tecla(SDLK_RETURN); quadros(10);
  c = ctx_titulo();
  CONF(ctx_aberto() && c && !strcmp(c->imdb, ID_LISTA), "lista: o seletor abre para Lista Teste");
  for (i = 0; i < 300 && lst_minhas_carregando(); i++) quadros(1);   // o pedido real (sem rede) termina
  lst_minhas_teste("[{\"name\":\"Noites\",\"ids\":{\"trakt\":901,\"slug\":\"noites\"},\"item_count\":3}]");
  quadros(4);
  // Republica SEM a obra do seletor, com outra no indice dela.
  item(&itens[0], ID_SEM_LOGO, 0, SINOPSE_CURTA);
  snprintf(itens[0].titulo, sizeof itens[0].titulo, "Outra Obra");
  item(&itens[1], ID_COM_LOGO, 1, SINOPSE_CURTA);
  cat_definir_tudo(itens, 2, NULL, 0);
  quadros(2);
  c = ctx_titulo();
  CONF(ctx_aberto() && c && !strcmp(c->imdb, ID_LISTA) && !strcmp(c->tipo, "series"),
       "lista: Lista Teste fora do catalogo, o seletor segue a copia");
  envN = 0;
  memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
  despachar(&e);   // app.c: com o menu aberto, a tecla e dele (1a lista: Noites)
  e.type = SDL_KEYUP; despachar(&e);
  lstesc_teste_esperar();
  snprintf(m, sizeof m, "lista: o envio leva IMDb e tipo da copia (%s %s %s)", envMetodo, envUrl, envCorpo);
  CONF(envN == 1 && !strcmp(envMetodo, "POST") && strstr(envUrl, "/users/me/lists/901/items") &&
       !strcmp(envCorpo, "{\"shows\":[{\"ids\":{\"imdb\":\"tt9900003\"}}]}"), m);
  quadros(10);
  CONF(!ctx_aberto(), "lista: escolher a lista fecha o seletor");
  lstesc_teste_envio(NULL);
  catalogoOrdem(SINOPSE_CURTA, 0);
  quadros(4);
  abrir(0);
}
// RODADA D: More aberto na SERIE com o foco em Add to a list; o slot e
// republicado com o FILME de mesmo id antes do OK. O seletor fica com a obra do
// instantaneo do More (id + tipo), e o envio vai como serie.
static void listaFilmeHomonimo(void) {
  const CatItem *c;
  SDL_Event e;
  char id[64], tp[16], m[300];
  int i, t = -1, ep = -1;
  lstesc_teste_envio(envioTeste);
  abrir(2);
  CONF(irPara("More options"), "lista homonimo: foco no More (Lista Teste, serie)");
  tecla(SDLK_RETURN); quadros(40);
  CONF(maisAte(DMAIS_LISTA), "lista homonimo: More > Add to a list");
  snprintf(m, sizeof m, "lista homonimo: o More guardou id + tipo juntos na abertura");
  CONF(detail_shot_mais_snap(id, sizeof id, tp, sizeof tp, &t, &ep) && !strcmp(id, ID_LISTA) &&
       !strcmp(tp, "series"), m);
  // O MESMO slot passa a ser o FILME de mesmo id (a serie sai do catalogo).
  item(&itens[2], ID_LISTA, 0, SINOPSE_CURTA);
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "movie");
  snprintf(itens[2].titulo, sizeof itens[2].titulo, "Lista Teste (filme)");
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(2);
  tecla(SDLK_RETURN); quadros(10);
  c = ctx_titulo();
  snprintf(m, sizeof m, "lista homonimo: o seletor abre para a SERIE do More, nao o filme do slot (%s/%s)",
           c ? c->imdb : "-", c ? c->tipo : "-");
  CONF(ctx_aberto() && c && !strcmp(c->imdb, ID_LISTA) && !strcmp(c->tipo, "series"), m);
  for (i = 0; i < 300 && lst_minhas_carregando(); i++) quadros(1);
  lst_minhas_teste("[{\"name\":\"Noites\",\"ids\":{\"trakt\":901,\"slug\":\"noites\"},\"item_count\":3}]");
  quadros(4);
  envN = 0;
  memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
  despachar(&e);
  e.type = SDL_KEYUP; despachar(&e);
  lstesc_teste_esperar();
  snprintf(m, sizeof m, "lista homonimo: o envio leva a serie (%s %s %s)", envMetodo, envUrl, envCorpo);
  CONF(envN == 1 && !strcmp(envCorpo, "{\"shows\":[{\"ids\":{\"imdb\":\"tt9900003\"}}]}"), m);
  quadros(10);
  for (i = 0; i < 4 && ctx_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(10); }
  lstesc_teste_envio(NULL);
  catalogoOrdem(SINOPSE_CURTA, 0);
  quadros(4);
  abrir(0);
}
// Uma tecla de verdade, KEYDOWN e KEYUP, pelo despacho comum (o foco da ilha
// do relogio e o Baixo nela sao os do roteador real de app.c).
static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; e.key.timestamp = agora();
  despachar(&e);
  quadros(1);
  e.type = SDL_KEYUP; e.key.timestamp = agora();
  despachar(&e);
  quadros(6);
}
static void foco(char *dst, size_t n) { detail_shot_foco(dst, n); }
static void confFoco(const char *esperado, const char *o) {
  char f[160], m[320];
  foco(f, sizeof f);
  snprintf(m, sizeof m, "%s (foco medido \"%s\")", o, f);
  CONF(!strcmp(f, esperado), m);
}
// Leva o foco da linha do hero ate a acao cujo rotulo medido e `rot`.
static int irPara(const char *rot) {
  char f[160];
  int i;
  maisPousou();
  for (i = 0; i < 8; i++) { foco(f, sizeof f); if (!strcmp(f, rot)) return 1; tecla(SDLK_LEFT); }
  for (i = 0; i < 8; i++) { foco(f, sizeof f); if (!strcmp(f, rot)) return 1; tecla(SDLK_RIGHT); }
  return 0;
}
// No More aberto, desce ate a linha DMAIS_* `acao`.
static int maisAte(int acao) {
  int i;
  maisPronto();
  for (i = 0; i < DMAIS_N && detmais_aberto(); i++) {
    if (detmais_acao(detmais_foco()) == acao) return 1;
    tecla(SDLK_DOWN);
  }
  if (!(detmais_aberto() && detmais_acao(detmais_foco()) == acao)) {
    char f[160];
    foco(f, sizeof f);
    printf("  diag: vis=%.4f maisAte(%d) aberto=%d pronto=%d linha=%d foco=\"%s\" nota=%d conf=%d ctx=%d trailer=%d\n", detmais_visivel(), acao,
           detmais_aberto(), detmais_pronto(), detmais_acao(detmais_foco()), f, dethero_nota_aberta(),
           rewatchui_confirmar_aberta(), ctx_aberto(), trailer_cheia());
  }
  return detmais_aberto() && detmais_acao(detmais_foco()) == acao;
}

// ---- captura ------------------------------------------------------------------
// Rodada I: a PNG de EVIDENCIA (fora do CAPTURE-MAP) sai como evid-<nome>.png
// e sem a linha "estado=" que o shell confere contra o mapa.
static int salvarEvidencia;
static void salvar(const char *estado, int videoAtras) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  char nome[1200], f[160];
  SDL_Surface *s;
  int x, y;
  assert(pix);
  // 7 publicados, a producao guarda ate EX_TRAILER_MAX (6): o kicker diz "1 of 6".
  if (extras_n_trailers() != EX_TRAILER_MAX) { printf("  aviso: extras republicados; fixture de novo\n"); extras(); quadros(4); }
  quadros(50);
  foco(f, sizeof f);
  if (!salvarEvidencia) printf("estado=%s locale=%s foco=\"%s\"\n", estado, ajustes_idioma() == 1 ? "en" : "?", f);
  else printf("evidencia=%s locale=%s foco=\"%s\"\n", estado, ajustes_idioma() == 1 ? "en" : "?", f);
  CONF(ajustes_idioma() == 1 && !strcmp(i18n("Sair"), "Exit"), "locale en");
  // O cursor so e desenhado com ele visivel: com o toque fora da conta,
  // ponteiro_ativo() e exatamente "cursor na tela".
  ponteiro_teste_toque(0);
  CONF(!ponteiro_ativo(), "sem cursor do ponteiro na captura (a navegacao e de teclado)");
  ponteiro_teste_toque(1);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  for (y = 0; y < 1080; y++) {
    unsigned char *d = (unsigned char *)s->pixels + y * s->pitch, *o = pix + (1079 - y) * 1920 * 4;
    const unsigned char *v = videoAtras ? (const unsigned char *)arteVideo->pixels + y * arteVideo->pitch : NULL;
    for (x = 0; x < 1920; x++, d += 4, o += 4) {
      // O GL sai pre-multiplicado sobre o claro (0,0,0,0): o video atras entra
      // pelo que falta de alfa. Sem video, o fundo e preto.
      int k;
      for (k = 0; k < 3; k++) {
        int c = o[k] + (v ? (v[x * 4 + k] * (255 - o[3]) + 127) / 255 : 0);
        d[k] = (unsigned char)(c > 255 ? 255 : c);
      }
      d[3] = 255;
    }
  }
  snprintf(nome, sizeof nome, salvarEvidencia ? "%s/evid-%s.png" : "%s/after-%s.png", pasta, estado);
  assert(IMG_SavePNG(s, nome) == 0);
  SDL_FreeSurface(s);
  free(pix);
  printf("captura: %s\n", nome);
}

static void abrir(int indice) {
  HomeItem hi;
  int i;
  memset(&hi, 0, sizeof hi);
  hi.indice = indice;
  detail_abrir(&hi);
  extras();
  for (i = 0; i < 400 && !detail_assentado(); i++) quadros(1);
  quadros(30);
  CONF(detail_assentado(), "pagina aberta e assentada");
}

static void heroEstados(void) {
  char f[160];
  abrir(0);
  confFoco("Continue S2:E2", "abre no primario");
  salvar("hero-repouso", 0);
  tecla(SDLK_RIGHT); salvar("hero-foco-save", 0);
  tecla(SDLK_RIGHT); salvar("hero-foco-mark-watched", 0);
  tecla(SDLK_RIGHT); salvar("hero-foco-trailer", 0);
  tecla(SDLK_RIGHT); salvar("hero-foco-rate", 0);
  tecla(SDLK_RIGHT); salvar("hero-foco-more", 0);
  tecla(SDLK_RIGHT);
  confFoco("More options", "DIR no More fica (sem wrap)");
  CONF(irPara("Continue S2:E2"), "ESQ volta ao primario");
  tecla(SDLK_LEFT);
  quadros(10);
  CONF(menu_aberto(), "ESQ no primario nao anda na linha: abre a barra lateral (roteador real)");
  { int i; for (i = 0; i < 4 && menu_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(20); } }
  CONF(!menu_aberto(), "Voltar fecha a barra lateral");
  quadros(10);
  foco(f, sizeof f);
  CONF(!strcmp(f, "Continue S2:E2"), "de volta da barra, o foco e o primario");
  // YIcTw: Cima no hero foca a ilha do relogio.
  tecla(SDLK_UP);
  confFoco("#ilha-relogio", "Cima foca a ilha do relogio");
  salvar("hero-cima-ilha-ready", 0);
  tecla(SDLK_DOWN);
  confFoco("Continue S2:E2", "Baixo na ilha volta ao primario");
  trailerAtrasado();
  gestoArmado();
  fontesTravadas();
  listaIdentidade();
  listaFilmeHomonimo();
  inicioTravado(0);
  inicioTravado(1);
  inicioTravado(2);
  inicioTravado(3);
  inicioPelaTrava();
}

static void overlayEstados(void) {
  int i, n;
  // O-02 / O-01: o More nasce do «…» pelo OK de producao.
  CONF(irPara("More options"), "foco no More");
  tecla(SDLK_RETURN);
  CONF(detmais_aberto(), "OK no More abre a ilha");
  n = detmais_n();
  printf("  More: %d linhas:", n);
  for (i = 0; i < n; i++) printf(" [%s]", i18n(detmais_rotulo(detmais_acao(i))));
  printf("\n");
  CONF(detmais_acao(0) == DMAIS_FONTES, "1a linha: Sources");
  detmais_shot_mola(0.5f);
  salvar("more-50pct", 0);
  detmais_shot_mola(-1.0f);
  quadros(40);
  salvar("more-assentado", 0);
  tecla(SDLK_ESCAPE);
  quadros(40);
  CONF(!detmais_aberto(), "Voltar fecha o More");
  confFoco("More options", "Voltar devolve o foco ao More");

  // O-04: Rate abre a reacao de hoje.
  CONF(irPara("Rate"), "foco no Rate");
  tecla(SDLK_RETURN);
  CONF(dethero_nota_aberta(), "OK no Rate abre a reacao de hoje");
  salvar("rate-loved", 0);
  tecla(SDLK_ESCAPE);
  CONF(!dethero_nota_aberta(), "Voltar fecha sem gravar");
  confFoco("Rate", "Voltar devolve o foco ao Rate");

  // O-05: More > Play from the beginning, com ponto salvo, confirma.
  CONF(irPara("More options"), "foco no More (2)");
  tecla(SDLK_RETURN); quadros(40);
  CONF(maisAte(DMAIS_INICIO), "More: Play from the beginning");
  tecla(SDLK_RETURN);
  quadros(20);
  CONF(rewatchui_confirmar_aberta(), "a linha abre a confirmacao");
  salvar("start-over-confirmacao", 0);
  tecla(SDLK_ESCAPE);
  quadros(20);
  CONF(!rewatchui_confirmar_aberta(), "Voltar cancela a confirmacao");
  confFoco("More options", "Voltar da confirmacao devolve o foco ao More");

  // O-03: More > Read synopsis abre a ficha (sinopse longa do provedor).
  catalogo(SINOPSE_LONGA);
  quadros(4);
  tecla(SDLK_RETURN); quadros(40);
  CONF(maisAte(DMAIS_SINOPSE), "More: Read synopsis");
  tecla(SDLK_RETURN);
  quadros(20);
  CONF(sinopse_ficha_aberta(), "a linha abre a ficha");
  salvar("sinopse-completa", 0);
  tecla(SDLK_ESCAPE);
  quadros(20);
  CONF(!sinopse_aberta(), "Voltar fecha a ficha");
  confFoco("More options", "Voltar da ficha devolve o foco ao More");
  catalogo(SINOPSE_CURTA);
  quadros(4);
}

static void semLogo(void) {
  abrir(1);
  confFoco("Continue S2:E2", "sem logo: abre no primario");
  salvar("hero-fallback-sem-logo", 0);
}

// ---- REVISAO C4 (24bdee7d), depois das 14 capturas --------------------------
static int teclaSol(int tipo, SDL_Keycode k, SDL_Scancode sc) { evento(tipo, k, sc); return 0; }
// P1: o OK cancelado e engolido no DESPACHO COMUM, antes de toda camada.
static void okCanceladoCamadas(void) {
  int i;
  abrir(0);
  // a) Esquerda no primario abre a barra lateral com o OK descido: o OK retido
  //    (repetido, repeat 0) e o KEYUP dele nao escolhem nada nela.
  CONF(irPara("Continue S2:E2"), "c4 barra: foco no primario");
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  teclaSol(SDL_KEYDOWN, SDLK_LEFT, SDL_SCANCODE_LEFT);
  teclaSol(SDL_KEYUP, SDLK_LEFT, SDL_SCANCODE_LEFT);
  quadros(10);
  CONF(menu_aberto(), "c4 barra: Esquerda no primario abriu a barra lateral (roteador real)");
  (void)menu_escolheu(); (void)menu_pediu_trocar();
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(4);
  teclaSol(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(4);
  CONF(menu_aberto() && !menu_escolheu() && !menu_pediu_trocar() && !player_aberto(),
       "c4 barra: o OK retido nao escolhe nada na barra (KEYDOWNs e KEYUP engolidos)");
  for (i = 0; i < 4 && menu_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(20); }
  CONF(!menu_aberto(), "c4 barra: Voltar fecha a barra");
  quadros(20);
  CONF(irPara("Rate"), "c4 barra: de volta a pagina, foco no Rate");
  tecla(SDLK_RETURN);
  CONF(dethero_nota_aberta(), "c4 barra: o primeiro OK novo depois da barra age (nao foi descartado)");
  tecla(SDLK_ESCAPE); quadros(10);
  // b) Cima com o OK descido foca a ilha do relogio (roteador real): o OK retido
  //    nao aciona a ilha; Baixo volta a pagina.
  CONF(irPara("Continue S2:E2"), "c4 relogio: foco no primario");
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  teclaSol(SDL_KEYDOWN, SDLK_UP, SDL_SCANCODE_UP);
  teclaSol(SDL_KEYUP, SDLK_UP, SDL_SCANCODE_UP);
  quadros(4);
  CONF(ilha_relogio_focado(), "c4 relogio: Cima foca a ilha (relogioFocoPedir real)");
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(2);
  teclaSol(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(4);
  CONF(ilha_relogio_focado() && !spainel_aberto() && !spainel_visivel(),
       "c4 relogio: o OK retido nao aciona a ilha (nem Salvos)");
  tecla(SDLK_DOWN);
  quadros(6);
  confFoco("Continue S2:E2", "c4 relogio: Baixo devolve o foco ao primario");
  // c) Perda de foco da janela com uma tecla cancelada: solta tudo; o OK
  //    seguinte (a mesma tecla fisica) arma e age normalmente.
  CONF(irPara("Rate"), "c4 foco: foco no Rate");
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  teclaSol(SDL_KEYDOWN, SDLK_DOWN, SDL_SCANCODE_DOWN);
  teclaSol(SDL_KEYUP, SDLK_DOWN, SDL_SCANCODE_DOWN);
  quadros(4);
  janelaPerdeuFoco();
  quadros(2);
  tecla(SDLK_UP); quadros(20);
  CONF(irPara("Rate"), "c4 foco: de volta ao Rate");
  tecla(SDLK_RETURN);
  CONF(dethero_nota_aberta(), "c4 foco: depois da perda de foco o OK (mesma tecla) volta a agir");
  tecla(SDLK_ESCAPE); quadros(10);
  // d) OK descido em Rate e perda de foco: o KEYUP que chega depois e orfao.
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  janelaPerdeuFoco();
  teclaSol(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(4);
  CONF(!dethero_nota_aberta(), "c4 foco: o KEYUP depois da perda de foco nao age");
}
// P1: Mark e Rate escrevem no titulo do GESTO, com o catalogo republicado
// entre o KEYDOWN e o KEYUP (o indice da pagina passa a ser de outra obra).
static void alvoDoGesto(void) {
  char m[200];
  abrir(2);   // Lista Teste (tt9900003), S2:E2 em andamento
  CONF(irPara("Rate"), "c4 rate: foco no Rate (tt9900003)");
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  item(&itens[0], ID_LISTA, 0, SINOPSE_CURTA); snprintf(itens[0].titulo, sizeof itens[0].titulo, "Lista Teste");
  item(&itens[1], ID_COM_LOGO, 1, SINOPSE_CURTA);
  item(&itens[2], ID_SEM_LOGO, 0, SINOPSE_CURTA);
  cat_definir_tudo(itens, 3, NULL, 0);
  teclaSol(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(4);
  CONF(dethero_nota_aberta(), "c4 rate: a reacao abre para o titulo do gesto");
  tecla(SDLK_RETURN);   // Loved
  quadros(4);
  snprintf(m, sizeof m, "c4 rate: a nota vai para tt9900003:2:2 (%d), nenhuma para as outras",
           reacao_nota(ID_LISTA ":2:2"));
  CONF(reacao_nota(ID_LISTA ":2:2") == dethero_nota_valor(DETHERO_NOTA_AMEI) &&
       reacao_nota(ID_LISTA) == 0, m);
  // C5: o MESMO id com outro TIPO no lugar (um filme tt9900003): a reacao do
  // episodio da serie nao abre para ele.
  catalogo(SINOPSE_CURTA); quadros(4); abrir(2);
  CONF(irPara("Rate"), "c5 rate tipo: foco no Rate (serie tt9900003)");
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  item(&itens[0], ID_SEM_LOGO, 0, SINOPSE_CURTA);
  item(&itens[1], ID_COM_LOGO, 1, SINOPSE_CURTA);
  item(&itens[2], ID_LISTA, 0, SINOPSE_CURTA); snprintf(itens[2].tipo, sizeof itens[2].tipo, "movie");
  cat_definir_tudo(itens, 3, NULL, 0);
  teclaSol(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(4);
  CONF(!dethero_nota_aberta(), "c5 rate tipo: o mesmo id como FILME no lugar nao abre a reacao da serie");
  if (dethero_nota_aberta()) tecla(SDLK_ESCAPE);
  catalogo(SINOPSE_CURTA); quadros(4); abrir(2);
  // Mark por ultimo: S2:E2 visto tira Mark e Rate da linha (sem episodio valido).
  CONF(irPara("Mark as watched"), "c4 mark: foco no Mark (tt9900003)");
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  // C5: o catalogo republicado SEM o titulo do gesto (o indice 0 e outra obra).
  item(&itens[0], ID_SEM_LOGO, 0, SINOPSE_CURTA);
  item(&itens[1], ID_COM_LOGO, 1, SINOPSE_CURTA);
  cat_definir_tudo(itens, 2, NULL, 0);
  teclaSol(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(4);
  snprintf(m, sizeof m, "c4 mark: S2:E2 marcado no titulo do gesto (tt9900003=%d, outra obra=%d)",
           vistoep_estado(ID_LISTA, 2, 2), vistoep_estado(ID_SEM_LOGO, 2, 2));
  CONF(vistoep_estado(ID_LISTA, 2, 2) == 1 && vistoep_estado(ID_SEM_LOGO, 2, 2) != 1 &&
       vistoep_estado(ID_COM_LOGO, 2, 2) != 1, m);
  catalogo(SINOPSE_CURTA);
  quadros(4);
}
// P2: o menu nativo do macOS entrega a ACAO direto (sem fade e sem Return
// sintetico): escolhido durante a abertura, Sources chega ao roteador real.
static void escolhaNativa(void) {
  int t = 0, e = 0;
  abrir(0);
  CONF(irPara("More options"), "c4 nativo: foco no More");
  tecla(SDLK_RETURN);
  quadros(1);
  CONF(detmais_aberto() && !detmais_pronto(), "c4 nativo: o More ainda nasce (fade do vidro)");
  detmais_escolha_nativa(0);   // o que o ramo nativo faz com a resposta do AppKit
  quadros(1);
  app_shot_rotear_detalhe();
  CONF(stream_folha_aberta() && app_shot_folha_ep(&t, &e) && t == 2 && e == 2,
       "c4 nativo: Sources escolhido no menu nativo abre a folha (S2:E2) sem esperar o fade");
  tecla(SDLK_ESCAPE);
  quadros(20);
  CONF(!stream_folha_aberta(), "c4 nativo: Voltar fecha a folha");
}
// P2: um clique DENTRO do More enquanto ele nasce nao fecha a ilha (anteparo).
static void cliqueNaAbertura(void) {
  const PonteiroAlvo *v;
  int i, n;
  float x = 0, y = 0;
  SDL_Event ev;
  char f[160];
  abrir(0);
  CONF(irPara("More options"), "c4 clique: foco no More");
  tecla(SDLK_RETURN);
  detmais_shot_mola(0.5f);
  quadros(4);
  n = ponteiro_teste_lista(&v);
  for (i = n - 1; i >= 0; i--)
    if (!v[i].focar && !v[i].ativar && v[i].w < 1900.0f) { x = v[i].x + v[i].w * 0.5f; y = v[i].y + v[i].h * 0.5f; break; }
  CONF(i >= 0, "c4 clique: a superficie do More registrou anteparo");
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_MOUSEMOTION; ev.motion.x = (int)x; ev.motion.y = (int)y;
  despachar(&ev); quadros(2);
  ev.type = SDL_MOUSEBUTTONDOWN; ev.button.button = SDL_BUTTON_LEFT; ev.button.x = (int)x; ev.button.y = (int)y;
  despachar(&ev);
  ev.type = SDL_MOUSEBUTTONUP; despachar(&ev);
  quadros(2);
  foco(f, sizeof f);
  CONF(detmais_aberto() && !f[0], "c4 clique: clique dentro do More nascendo nao fecha e nao foca linha (O-02)");
  detmais_shot_mola(-1.0f);
  maisPronto();
  quadros(4);
  CONF(detmais_aberto() && detmais_acao(detmais_foco()) == DMAIS_FONTES,
       "c4 clique: assentado, o foco e a 1a linha, Sources (O-01)");
  tecla(SDLK_ESCAPE);
  maisPousou();
  tecla(SDLK_LEFT);   // a seta devolve o cursor ao sono (como a TV)
}
// P2: Start over por especiais (T0) e pela reassistida, pelo roteador real.
static void inicioEspeciaisERewatch(void) {
  char tx[384], rt[96], m[300];
  int t = -1, e = -1;
  CatEp eps[3];
  // T0 (especiais): S0:E2 em andamento.
  catalogo(SINOPSE_CURTA);
  itens[2].temporada = 0; itens[2].episodio = 2;
  snprintf(itens[2].nomeEpisodio, sizeof itens[2].nomeEpisodio, "Christmas Special");
  cat_definir_tudo(itens, 3, NULL, 0);
  abrir(2);
  CONF(irPara("More options"), "c4 T0: foco no More");
  tecla(SDLK_RETURN); quadros(40);
  CONF(maisAte(DMAIS_INICIO), "c4 T0: More > Play from the beginning");
  tecla(SDLK_RETURN); quadros(6);
  CONF(rewatchui_confirmar_aberta() && rewatchui_confirmar_texto(tx, sizeof tx, rt, sizeof rt) &&
       strstr(tx, "S0:E2") && !strstr(tx, "movie"), "c4 T0: a confirmacao fala do episodio S0:E2 (nao de filme)");
  tecla(SDLK_RETURN);   // Start over
  quadros(1);
  app_shot_rotear_detalhe();
  player_episodio_atual(&t, &e);
  snprintf(m, sizeof m, "c4 T0: o player abre S0:E2 do inicio (T%dE%d, retomada %d%%)", t, e, player_shot_retomada_pct());
  CONF(player_aberto() && t == 0 && e == 2 && player_sem_retomada() && player_shot_retomada_pct() == 0, m);
  player_encerrar(); quadros(10);
  // Reassistida: o catalogo sem ponto (progresso 0), o parcial da reassistida
  // em S2:E2 a 40%: a linha e a confirmacao usam o MESMO ponto do player.
  catalogo(SINOPSE_CURTA);
  itens[2].progresso = 0; itens[2].restanteMin = 0;
  cat_definir_tudo(itens, 3, NULL, 0);
  memset(eps, 0, sizeof eps);
  for (int i = 0; i < 3; i++) { eps[i].temporada = 2; eps[i].episodio = i + 1; snprintf(eps[i].nome, sizeof eps[i].nome, "E%d", i + 1); }
  abrir(2);
  cat_definir_episodios(detail_indice(), eps, 3);
  rewatch_iniciar(ID_LISTA, RW_ORIGEM_TITULO);
  rewatch_parcial(ID_LISTA, 2, 2, 40);
  quadros(6);
  CONF(irPara("More options"), "c4 rewatch: foco no More");
  tecla(SDLK_RETURN); quadros(40);
  CONF(maisAte(DMAIS_INICIO), "c4 rewatch: More > Play from the beginning (ponto da reassistida)");
  tecla(SDLK_RETURN); quadros(6);
  CONF(rewatchui_confirmar_aberta() && rewatchui_confirmar_alvo(NULL, 0, &t, &e) && t == 2 && e == 2,
       "c4 rewatch: a confirmacao abre (nao reinicia direto) para S2:E2");
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN);   // Resume
  quadros(1);
  app_shot_rotear_detalhe();
  player_episodio_atual(&t, &e);
  snprintf(m, sizeof m, "c4 rewatch: Resume abre S2:E2 no ponto da reassistida (T%dE%d, retomada %d%%)", t, e,
           player_shot_retomada_pct());
  CONF(player_aberto() && t == 2 && e == 2 && player_shot_retomada_pct() == 40, m);
  player_encerrar(); quadros(10);
  // C5: Start over na reassistida, saindo ANTES e DEPOIS do parcial (40%). A
  // saida usa a regra do player com o estado REAL da sessao (player_sem_retomada).
  { int vez, pp = 0, rt = 0, re = 0;
    static const int sai[2] = { 15, 55 };
    rewatch_parcial(ID_LISTA, 2, 2, 40);
    for (vez = 0; vez < 2; vez++) {
      quadros(6);
      CONF(irPara("More options"), "c5 rewatch: foco no More");
      tecla(SDLK_RETURN); quadros(40);
      CONF(maisAte(DMAIS_INICIO), "c5 rewatch: More > Play from the beginning");
      tecla(SDLK_RETURN); quadros(6);
      tecla(SDLK_RETURN);   // Start over
      quadros(1);
      app_shot_rotear_detalhe();
      CONF(player_aberto() && player_sem_retomada(), "c5 rewatch: Start over abre a sessao do inicio");
      player_rewatch_parcial_saida(ID_LISTA, 2, 2, sai[vez], player_sem_retomada());   // a saida do player
      player_encerrar(); quadros(10);
      rewatch_parcial_de(ID_LISTA, &rt, &re, &pp);
      snprintf(m, sizeof m, "c5 rewatch: saiu aos %d%%: o parcial fica %d%% (T%dE%d)", sai[vez], pp, rt, re);
      CONF(rt == 2 && re == 2 && pp == (vez == 0 ? 40 : 55), m);
    } }
  rewatch_encerrar(ID_LISTA);
  catalogo(SINOPSE_CURTA);
  quadros(4);
}
// C5: o OK descido DENTRO dos modais (reacao, confirmacao, More) e a perda de
// foco da janela: o KEYUP que chega depois e orfao em todos (despacho comum).
static void modaisPerdaDeFoco(void) {
  abrir(0);
  CONF(irPara("Rate"), "c5 foco: foco no Rate");
  tecla(SDLK_RETURN);
  CONF(dethero_nota_aberta(), "c5 foco: a reacao abriu");
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);   // OK armado em Loved
  janelaPerdeuFoco();
  teclaSol(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(4);
  CONF(dethero_nota_aberta(), "c5 foco: reacao: o KEYUP depois da perda de foco nao grava nem fecha");
  tecla(SDLK_ESCAPE); quadros(10);
  CONF(irPara("More options"), "c5 foco: foco no More");
  tecla(SDLK_RETURN); quadros(40);
  CONF(maisAte(DMAIS_INICIO), "c5 foco: More > Play from the beginning");
  tecla(SDLK_RETURN); quadros(6);
  CONF(rewatchui_confirmar_aberta(), "c5 foco: a confirmacao abriu");
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);   // OK armado em Start over
  janelaPerdeuFoco();
  teclaSol(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(4);
  CONF(rewatchui_confirmar_aberta() && !detail_pedido_usuario_pendente() && !detail_pediu_do_inicio(),
       "c5 foco: confirmacao: o KEYUP depois da perda de foco nao confirma");
  tecla(SDLK_ESCAPE); quadros(20);
  CONF(irPara("More options"), "c5 foco: foco no More (2)");
  tecla(SDLK_RETURN); quadros(40);
  maisPronto();
  teclaSol(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);   // OK armado em Sources
  janelaPerdeuFoco();
  teclaSol(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(4);
  CONF(detmais_aberto() && !detail_pediu_fontes(), "c5 foco: More: o KEYUP depois da perda de foco nao escolhe");
  tecla(SDLK_ESCAPE);
  maisPousou();
}
// C6: Start over + ESCOLHA MANUAL DE FONTE (o caminho real da folha) mantem a
// intencao; o ponto antigo da sessao normal fica guardado ate ser ultrapassado
// (o mesmo guarda que todos os pontos de persistencia do player usam).
// O ponto do arquivo de progresso de S2:E2 de MobLand (a chave do player).
static double pontoS2E2(void) {
  ProgRegistro r;
  char chave[48];
  prog_chave(chave, sizeof chave, ID_COM_LOGO, 2, 2);
  return prog_por_chave(chave, &r) ? r.posSeg : -1.0;
}
// Uma sessao pela pagina de MobLand: More > Play from the beginning >
// Start over (via 0) ou Resume (via 1), pelo roteador real. A pagina e o
// catalogo sao refeitos antes (o Continuar assistindo republica o catalogo).
// `reassistida`: a fixture da reassistida de c4 (catalogo sem ponto, a faixa
// de S2 publicada na pagina): o ponto e o parcial da reassistida.
static int sessaoPela(int via, int reassistida, const char *o) {
  char m[200];
  catalogo(SINOPSE_CURTA);
  if (reassistida) { itens[0].progresso = 0; itens[0].restanteMin = 0; cat_definir_tudo(itens, 3, NULL, 0); }
  quadros(4);
  abrir(0);
  if (reassistida) {
    CatEp eps[3];
    memset(eps, 0, sizeof eps);
    for (int i = 0; i < 3; i++) { eps[i].temporada = 2; eps[i].episodio = i + 1; snprintf(eps[i].nome, sizeof eps[i].nome, "E%d", i + 1); }
    cat_definir_episodios(detail_indice(), eps, 3);
    quadros(6);
  }
  snprintf(m, sizeof m, "%s: foco no More", o);
  CONF(irPara("More options"), m);
  tecla(SDLK_RETURN); quadros(40);
  snprintf(m, sizeof m, "%s: More > Play from the beginning", o);
  CONF(maisAte(DMAIS_INICIO), m);
  tecla(SDLK_RETURN); quadros(6);
  if (via == 1) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  quadros(1);
  app_shot_rotear_detalhe();
  return player_aberto();
}
static int sessaoPelaConfirmacao(int via, const char *o) { return sessaoPela(via, 0, o); }
// A saida REAL do player depois de tocar ate `pos` de 2640 s.
static void sairEm(double pos) {
  VideoSimulacao v;
  memset(&v, 0, sizeof v); v.pronto = 1; v.aceita = 1; v.tocando = 1; v.pos = pos; v.duracao = 2640.0;
  video_simular(&v);
  player_shot_tocou("https://nvteste.invalid/s2e2-2.mkv", pos, 2640.0);
  player_encerrar(); quadros(10);
  video_simular(NULL);
}
// C6: Start over + ESCOLHA MANUAL DE FONTE (o caminho real da folha) mantem a
// intencao; o ponto antigo da sessao normal fica guardado ate ser ultrapassado
// (o mesmo guarda de todos os pontos de persistencia do player) e a saida real
// confere o arquivo. Uma sessao normal (Resume) nao tem guarda.
static void inicioFonteManual(void) {
  Stream fontes[2];
  char id[64], m[220];
  int t = -1, e = -1;
  double pos = 0, dur = 0;
  memset(fontes, 0, sizeof fontes);
  for (int i = 0; i < 2; i++) {
    snprintf(fontes[i].rotulo, sizeof fontes[i].rotulo, "Fonte %d", i + 1);
    snprintf(fontes[i].url, sizeof fontes[i].url, "https://nvteste.invalid/s2e2-%d.mkv", i + 1);
  }
  // 1. Start over + escolha manual + saida ANTES do ponto antigo (23%).
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);   // 50%, como o player gravaria
  stream_definir_lista(fontes, 2);
  CONF(sessaoPelaConfirmacao(0, "c6 fonte") && player_sem_retomada() &&
       app_shot_inicio_sessao(id, sizeof id, &t, &e) && !strcmp(id, ID_COM_LOGO) && t == 2 && e == 2,
       "c6 fonte: Start over abre do inicio e guarda a intencao (titulo, S2:E2)");
  CONF(player_shot_recomeco(&pos, &dur) && pos == 1320.0 && dur == 2640.0,
       "c6 fonte: o ponto antigo (50%) fica guardado pela sessao do inicio");
  app_shot_escolher_fonte(1);   // a pessoa escolhe outra fonte na folha (manual)
  quadros(2);
  player_episodio_atual(&t, &e);
  snprintf(m, sizeof m, "c6 fonte: depois da escolha manual o player segue do inicio (T%dE%d, sem retomada %d, %d%%)",
           t, e, player_sem_retomada(), player_shot_retomada_pct());
  CONF(player_aberto() && t == 2 && e == 2 && player_sem_retomada() && player_shot_retomada_pct() == 0, m);
  CONF(player_shot_recomeco(&pos, &dur) && pos == 1320.0, "c6 fonte: o ponto antigo segue guardado na sessao nova");
  sairEm(600.0);
  snprintf(m, sizeof m, "c6 saida: saiu aos 23%% depois do Start over: o arquivo guarda %.0f s (o ponto antigo, 1320 s)",
           pontoS2E2());
  CONF(pontoS2E2() == 1320.0, m);
  // 2. Start over + saida DEPOIS do ponto antigo (61%): vale a posicao real.
  CONF(sessaoPelaConfirmacao(0, "c6 saida") && player_sem_retomada(), "c6 saida: Start over de novo");
  sairEm(1600.0);
  snprintf(m, sizeof m, "c6 saida: saiu aos 61%%: o arquivo passa a %.0f s (a posicao real)", pontoS2E2());
  CONF(pontoS2E2() >= 1599.0 && pontoS2E2() <= 1601.0, m);
  // 3. Sessao NORMAL (Resume): sem guarda; a escolha manual segue retomando e a
  //    saida antes do ponto salvo grava a posicao real.
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  CONF(sessaoPelaConfirmacao(1, "c6 normal") && !player_sem_retomada() && !player_shot_recomeco(NULL, NULL) &&
       !player_shot_recomeco_segura(600.0, 2640.0) && !app_shot_inicio_sessao(NULL, 0, NULL, NULL),
       "c6 normal: Resume nao arma guarda nem intencao (sessao normal intacta)");
  app_shot_escolher_fonte(1);
  quadros(2);
  CONF(player_aberto() && !player_sem_retomada() && player_shot_retomada_pct() > 0,
       "c6 normal: a escolha manual numa sessao normal continua retomando (ponto salvo)");
  sairEm(300.0);
  snprintf(m, sizeof m, "c6 normal: saida real aos 11%% numa sessao normal grava %.0f s (inalterada)", pontoS2E2());
  CONF(pontoS2E2() >= 299.0 && pontoS2E2() <= 301.0, m);
  stream_definir_lista(NULL, 0);
  catalogo(SINOPSE_CURTA); quadros(4);
}
// RODADA C (revisao de fabfcf12): a intencao do Start over pela identidade do
// titulo EFETIVAMENTE reaberto, limitada a tentativa inicial (e retries antes
// de tocar); depois de tocar, a troca segue da posicao real; fechar/abandonar
// e as Sources comuns a descartam. E a Minha Noite (API legada
// player_do_inicio) sem o guarda do Start over.
static void republicarTrocado(void) { catalogoOrdem(SINOPSE_CURTA, 1); }
// A sessao aberta TOCOU a fonte ate `pos` de 2640 s (video simulado ligado).
static void tocouAte(double pos) {
  static VideoSimulacao v;
  memset(&v, 0, sizeof v); v.pronto = 1; v.aceita = 1; v.tocando = 1; v.pos = pos; v.duracao = 2640.0;
  video_simular(&v);
  player_shot_tocou("https://nvteste.invalid/s2e2-2.mkv", pos, 2640.0);
}
static void inicioRodadaC(void) {
  Stream fontes[2];
  char id[64], m[260];
  int t = -1, e = -1;
  double pos = 0, dur = 0, p = 0;
  memset(fontes, 0, sizeof fontes);
  for (int i = 0; i < 2; i++) {
    snprintf(fontes[i].rotulo, sizeof fontes[i].rotulo, "Fonte %d", i + 1);
    snprintf(fontes[i].url, sizeof fontes[i].url, "https://nvteste.invalid/s2e2-%d.mkv", i + 1);
  }
  stream_definir_lista(fontes, 2);
  // 1. REPUBLICACAO REAL entre o fechamento e a reabertura da escolha manual:
  //    o titulo vai do slot 0 ao 1 (outro titulo no 0). A intencao segue o
  //    titulo reaberto (id/tipo/T/E/ciclo), nao o indice de antes.
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  CONF(sessaoPelaConfirmacao(0, "rc republica") && player_indice() == 0 && player_sem_retomada(),
       "rc republica: Start over de MobLand no slot 0");
  app_shot_ao_fechar_fonte(republicarTrocado);
  app_shot_escolher_fonte(1);
  app_shot_ao_fechar_fonte(NULL);
  quadros(2);
  { const CatItem *c = cat_item(player_indice()), *c0 = cat_item(0);
    player_episodio_atual(&t, &e);
    snprintf(m, sizeof m, "rc republica: republicado no slot %d (o 0 e %s) e a escolha manual segue do inicio "
             "(T%dE%d, sem retomada %d, %d%%)", player_indice(), c0 ? c0->imdb : "?", t, e,
             player_sem_retomada(), player_shot_retomada_pct());
    CONF(player_aberto() && player_indice() == 1 && c && !strcmp(c->imdb, ID_COM_LOGO) && c0 &&
         !strcmp(c0->imdb, ID_SEM_LOGO) && t == 2 && e == 2 && player_sem_retomada() &&
         player_shot_retomada_pct() == 0, m); }
  CONF(app_shot_inicio_sessao(id, sizeof id, &t, &e) && !strcmp(id, ID_COM_LOGO) &&
       player_shot_recomeco(&pos, &dur) && pos == 1320.0,
       "rc republica: a intencao e o ponto antigo (1320 s) seguem com o titulo reaberto");
  // 2. RETRY ANTES DE TOCAR: outra escolha sem a primeira ter tocado = do inicio.
  app_shot_escolher_fonte(0);
  quadros(2);
  snprintf(m, sizeof m, "rc retry: outra tentativa antes de tocar segue do inicio (sem retomada %d, %d%%, fonte %.0f s)",
           player_sem_retomada(), player_shot_retomada_pct(), player_shot_retomada_fonte());
  CONF(player_aberto() && player_sem_retomada() && player_shot_retomada_pct() == 0 &&
       player_shot_retomada_fonte() < 0.0 && app_shot_inicio_sessao(NULL, 0, NULL, NULL) &&
       !app_shot_inicio_tocou(NULL), m);
  // 3. TOCOU DE FATO ate 300 s e trocou: segue de 300 s (nao do inicio, nem do
  //    ponto antigo); o ponto antigo segue guardado e a troca nao o reduz.
  tocouAte(300.0);
  app_shot_escolher_fonte(1);
  video_simular(NULL);
  quadros(2);
  snprintf(m, sizeof m, "rc tocou: a troca depois de tocar segue da posicao real (fonte %.0f s, %d%%)",
           player_shot_retomada_fonte(), player_shot_retomada_pct());
  CONF(player_aberto() && player_sem_retomada() && player_shot_retomada_pct() == 0 &&
       player_shot_retomada_fonte() == 300.0 && app_shot_inicio_tocou(&p) && p == 300.0, m);
  { int g = player_shot_recomeco(&pos, &dur);
    snprintf(m, sizeof m, "rc tocou: o ponto antigo (%.0f s, guarda %d) segue guardado e o arquivo nao caiu (%.0f s)",
             pos, g, pontoS2E2());
    CONF(g && pos == 1320.0 && pontoS2E2() == 1320.0, m); }
  app_shot_escolher_fonte(0);   // de novo, antes de a fonte nova tocar
  quadros(2);
  CONF(player_sem_retomada() && player_shot_retomada_fonte() == 300.0,
       "rc tocou: outra troca antes de a fonte nova tocar segue de 300 s");
  sairEm(600.0);
  snprintf(m, sizeof m, "rc tocou: saiu aos 23%% depois das trocas: o arquivo guarda %.0f s (1320 s)", pontoS2E2());
  CONF(pontoS2E2() == 1320.0, m);
  // 4. TOCOU ALEM do ponto antigo (61%) e trocou: sessao comum dali em diante.
  CONF(sessaoPelaConfirmacao(0, "rc passou") && player_sem_retomada(), "rc passou: Start over de novo");
  tocouAte(1600.0);
  app_shot_escolher_fonte(1);
  video_simular(NULL);
  quadros(2);
  snprintf(m, sizeof m, "rc passou: tocou ate 61%% e trocou: sessao comum, retoma (%d%%), arquivo %.0f s",
           player_shot_retomada_pct(), pontoS2E2());
  CONF(player_aberto() && !app_shot_inicio_sessao(NULL, 0, NULL, NULL) && !player_sem_retomada() &&
       !player_shot_recomeco(NULL, NULL) && player_shot_retomada_pct() > 0 &&
       pontoS2E2() >= 1599.0 && pontoS2E2() <= 1601.0, m);
  player_encerrar(); quadros(10);
  // 5. ABANDONO: Start over e fechar antes de tocar descarta a intencao.
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  CONF(sessaoPelaConfirmacao(0, "rc abandono") && app_shot_inicio_sessao(NULL, 0, NULL, NULL),
       "rc abandono: Start over arma a intencao");
  player_encerrar(); quadros(4);
  app_shot_rotear_detalhe();
  CONF(!app_shot_inicio_sessao(NULL, 0, NULL, NULL) && pontoS2E2() == 1320.0,
       "rc abandono: fechar a sessao descarta a intencao (o ponto fica 1320 s)");
  // 6. SOURCES COMUNS da pagina: outra entrada, a intencao cai; a escolha retoma.
  CONF(sessaoPelaConfirmacao(0, "rc sources") && app_shot_inicio_sessao(NULL, 0, NULL, NULL),
       "rc sources: Start over arma a intencao");
  detail_acao_barra(DETAIL_BARRA_FONTES);
  app_shot_rotear_detalhe();
  CONF(!app_shot_inicio_sessao(NULL, 0, NULL, NULL), "rc sources: entrar pelas Sources da pagina descarta a intencao");
  app_shot_escolher_fonte(1);
  quadros(2);
  snprintf(m, sizeof m, "rc sources: a escolha pelas Sources comuns retoma o ponto salvo, sem guarda (%d%%)",
           player_shot_retomada_pct());
  CONF(player_aberto() && !player_sem_retomada() && player_shot_retomada_pct() > 0 && !player_shot_recomeco(NULL, NULL), m);
  player_encerrar(); quadros(10);
  // A folha das Sources abriu pela pagina: o Voltar a fecha (despacho comum).
  for (int i = 0; i < 4 && stream_folha_aberta(); i++) { tecla(SDLK_ESCAPE); quadros(20); }
  CONF(!stream_folha_aberta(), "rc sources: a folha fecha com Voltar");
  // 7. MINHA NOITE (player_do_inicio legado): a sessao passiva assumida com
  //    doInicio=0 grava o ponto novo, mesmo ABAIXO do antigo.
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  CONF(sessaoPelaConfirmacao(1, "rc minha noite"), "rc minha noite: sessao aberta");
  player_passivo_abrir(0.10);
  CONF(player_passivo() && player_sem_retomada() && !player_shot_recomeco(NULL, NULL),
       "rc minha noite: a sessao passiva (player_do_inicio) nao arma o guarda do Start over");
  player_passivo_assumir(0);
  CONF(!player_passivo() && !player_shot_recomeco_segura(600.0, 2640.0),
       "rc minha noite: assumida com doInicio=0, nenhum guarda");
  sairEm(600.0);
  snprintf(m, sizeof m, "rc minha noite: saida aos 23%% grava %.0f s, abaixo do ponto antigo (1320 s)", pontoS2E2());
  CONF(pontoS2E2() >= 599.0 && pontoS2E2() <= 601.0, m);
  stream_definir_lista(NULL, 0);
  catalogo(SINOPSE_CURTA); quadros(4);
}
// RODADA D (revisao de 53c7df26): a cadeia de identidade da troca de fonte
// (id base + tipo), o menu de episodios de UMA copia, e a reassistida com o
// guarda do parcial separado do progresso normal e da API legada.
// O catalogo republicado com o FILME de mesmo id no slot da serie, e a serie
// ainda presente em outro slot.
static void republicarFilmeNoSlot0(void) {
  item(&itens[0], ID_COM_LOGO, 1, SINOPSE_CURTA);
  snprintf(itens[0].tipo, sizeof itens[0].tipo, "movie");
  snprintf(itens[0].titulo, sizeof itens[0].titulo, "MobLand (filme)");
  item(&itens[1], ID_COM_LOGO, 1, SINOPSE_CURTA);
  item(&itens[2], ID_LISTA, 0, SINOPSE_CURTA);
  cat_definir_tudo(itens, 3, NULL, 0);
}
// Entre o indice resolvido e o player_abrir, o slot vira o filme homonimo e a
// serie sai do catalogo: o player abre o filme, e a troca tem de cair.
static void slotViraFilme(int i) {
  int k;
  item(&itens[0], ID_SEM_LOGO, 0, SINOPSE_CURTA);
  item(&itens[1], ID_SEM_LOGO, 0, SINOPSE_CURTA);
  item(&itens[2], ID_LISTA, 0, SINOPSE_CURTA);
  k = i >= 0 && i < 3 ? i : 0;
  item(&itens[k], ID_COM_LOGO, 1, SINOPSE_CURTA);
  snprintf(itens[k].tipo, sizeof itens[k].tipo, "movie");
  cat_definir_tudo(itens, 3, NULL, 0);
}
// O menu de episodios: logo depois da copia da abertura, o slot passa a ser
// OUTRA serie (com faixa propria).
#define ID_SERIE_A "tt9900040"
#define ID_SERIE_B "tt9900041"
static void serieNoSlot(const char *id) {
  CatItem v[1];
  CatEp eps[3];
  memset(v, 0, sizeof v);
  snprintf(v[0].imdb, sizeof v[0].imdb, "%s", id); snprintf(v[0].tipo, sizeof v[0].tipo, "series");
  snprintf(v[0].titulo, sizeof v[0].titulo, "Serie %s", id);
  cat_definir_tudo(v, 1, NULL, 0);
  memset(eps, 0, sizeof eps);
  for (int i = 0; i < 3; i++) { eps[i].temporada = 1; eps[i].episodio = i + 1; }
  cat_definir_episodios(0, eps, 3);
}
static void publicarSerieB(void) { serieNoSlot(ID_SERIE_B); }
static void menuSerieTrocadaNaAbertura(void) {
  SDL_Event ev;
  char id[64], tp[16], m[260];
  serieNoSlot(ID_SERIE_A);
  episodios_shot_ao_abrir_menu(publicarSerieB);
  episodios_menu_visto(0, 1, 2, "S1:E2");   // o gesto foi sobre a serie A
  episodios_shot_ao_abrir_menu(NULL);
  episodios_shot_menu_id(id, sizeof id, tp, sizeof tp);
  snprintf(m, sizeof m, "rd menu: id e tipo do MESMO instantaneo da abertura (%s/%s), nao o id relido (B)", id, tp);
  CONF(episodios_menu_aberto_qualquer() && !strcmp(id, ID_SERIE_A) && !strcmp(tp, "series"), m);
  memset(&ev, 0, sizeof ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_RETURN;
  episodios_menu_evento(&ev);   // "Marcar este episodio"
  CONF(vistoep_estado(ID_SERIE_B, 1, 2) != 1 && vistoep_estado(ID_SERIE_A, 1, 2) != 1,
       "rd menu: o OK nao grava S1:E2 na serie B (nem na A, que saiu do catalogo)");
  memset(&ev, 0, sizeof ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_ESCAPE;
  for (int i = 0; i < 3 && episodios_menu_aberto_qualquer(); i++) episodios_menu_evento(&ev);
  CONF(!episodios_menu_aberto_qualquer(), "rd menu: o menu fecha");
  catalogo(SINOPSE_CURTA); quadros(4);
}
static int parcialRewatch(void) {
  int rt = 0, re = 0, rp = 0;
  return rewatch_parcial_de(ID_COM_LOGO, &rt, &re, &rp) && rt == 2 && re == 2 ? rp : -1;
}
static void inicioRodadaD(void) {
  Stream fontes[2];
  char id[64], m[300];
  int t = -1, e = -1;
  double p = 0;
  memset(fontes, 0, sizeof fontes);
  for (int i = 0; i < 2; i++) {
    snprintf(fontes[i].rotulo, sizeof fontes[i].rotulo, "Fonte %d", i + 1);
    snprintf(fontes[i].url, sizeof fontes[i].url, "https://nvteste.invalid/s2e2-%d.mkv", i + 1);
  }
  stream_definir_lista(fontes, 2);
  // 1. FILME DE MESMO ID publicado no slot antigo antes da reabertura (a serie
  //    segue em outro slot): reabre a SERIE, pela correspondencia estrita.
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  CONF(sessaoPelaConfirmacao(0, "rd filme homonimo") && player_indice() == 0 && player_sem_retomada(),
       "rd filme homonimo: Start over de MobLand (serie) no slot 0");
  stream_definir_atual(0);
  app_shot_ao_fechar_fonte(republicarFilmeNoSlot0);
  app_shot_escolher_fonte(1);
  app_shot_ao_fechar_fonte(NULL);
  quadros(2);
  { CatItem ab; int tem = player_ultimo_titulo(&ab, &t, &e);
    snprintf(m, sizeof m, "rd filme homonimo: reabriu %s/%s no slot %d (T%dE%d), fonte %d, Start over %d",
             tem ? ab.imdb : "-", tem ? ab.tipo : "-", player_indice(), t, e, stream_atual(), player_sem_retomada());
    CONF(player_aberto() && tem && !strcmp(ab.imdb, ID_COM_LOGO) && !strcmp(ab.tipo, "series") &&
         player_indice() == 1 && t == 2 && e == 2 && stream_atual() == 1 && player_sem_retomada() &&
         app_shot_inicio_sessao(id, sizeof id, NULL, NULL) && !strcmp(id, ID_COM_LOGO), m); }
  player_encerrar(); quadros(10);
  // 2. O SLOT ESCOLHIDO VIRA O FILME entre a resolucao e o player_abrir (e a
  //    serie sai): o player abre o filme; a troca e invalidada ANTES da fonte.
  CONF(sessaoPelaConfirmacao(0, "rd invalida") && player_sem_retomada(), "rd invalida: Start over de MobLand");
  stream_definir_atual(0);
  app_shot_ao_reabrir_indice(slotViraFilme);
  app_shot_escolher_fonte(1);
  app_shot_ao_reabrir_indice(NULL);
  quadros(2);
  snprintf(m, sizeof m, "rd invalida: filme aberto no lugar da serie: troca invalidada (aberto %d, fonte %d, intencao %d)",
           player_aberto(), stream_atual(), app_shot_inicio_sessao(NULL, 0, NULL, NULL));
  CONF(!player_aberto() && stream_atual() == 0 && !app_shot_inicio_sessao(NULL, 0, NULL, NULL), m);
  catalogo(SINOPSE_CURTA); quadros(4);
  // 3. REASSISTIDA: Start over em S2:E2 com o parcial a 40% e o progresso
  //    normal VAZIO; tocou 300 s e trocou: segue de 300 s, parcial 40% guardado.
  { char chave[48];
    prog_chave(chave, sizeof chave, ID_COM_LOGO, 2, 2);
    prog_remover(chave); }
  rewatch_iniciar(ID_COM_LOGO, RW_ORIGEM_TITULO);
  rewatch_parcial(ID_COM_LOGO, 2, 2, 40);
  CONF(sessaoPela(0, 1, "rd rewatch") && player_reassistindo() && player_sem_retomada() &&
       !player_shot_recomeco(NULL, NULL) && player_recomeco_ativo(),
       "rd rewatch: Start over na reassistida guarda o parcial (40%), nao o progresso normal");
  tocouAte(300.0);
  app_shot_escolher_fonte(1);
  video_simular(NULL);
  quadros(2);
  snprintf(m, sizeof m, "rd rewatch: trocou aos 300 s: segue de %.0f s (%d%%, sem retomada %d), parcial %d%%",
           player_shot_retomada_fonte(), player_shot_retomada_pct(), player_sem_retomada(), parcialRewatch());
  CONF(player_aberto() && player_reassistindo() && player_sem_retomada() && player_shot_retomada_pct() == 0 &&
       player_shot_retomada_fonte() == 300.0 && app_shot_inicio_tocou(&p) && p == 300.0 &&
       parcialRewatch() == 40 && player_recomeco_ativo(), m);
  sairEm(600.0);
  snprintf(m, sizeof m, "rd rewatch: saiu aos 22%% depois da troca: o parcial fica %d%% (40%%)", parcialRewatch());
  CONF(parcialRewatch() == 40, m);
  // 3b. Passou do parcial (55%) e trocou: sessao comum, o parcial passa a 55%.
  CONF(sessaoPela(0, 1, "rd rewatch passou") && player_sem_retomada(), "rd rewatch passou: Start over de novo");
  tocouAte(1452.0);
  app_shot_escolher_fonte(1);
  video_simular(NULL);
  quadros(2);
  snprintf(m, sizeof m, "rd rewatch passou: tocou ate 55%% e trocou: retoma %d%% (parcial %d%%)",
           player_shot_retomada_pct(), parcialRewatch());
  CONF(player_aberto() && !app_shot_inicio_sessao(NULL, 0, NULL, NULL) && !player_sem_retomada() &&
       parcialRewatch() == 55 && player_shot_retomada_pct() == 55, m);
  player_encerrar(); quadros(10);
  // 4. SAIDA LEGADA DA REASSISTIDA: Resume + Minha Noite (player_do_inicio) e
  //    saida aos 22%, abaixo do parcial de 40%: grava o ponto novo.
  rewatch_parcial(ID_COM_LOGO, 2, 2, 40);
  CONF(sessaoPela(1, 1, "rd rewatch legado") && player_reassistindo(), "rd rewatch legado: Resume");
  player_passivo_abrir(0.10);
  player_passivo_assumir(0);
  CONF(player_sem_retomada() && !player_recomeco_ativo(),
       "rd rewatch legado: player_do_inicio nao arma o guarda do parcial");
  sairEm(600.0);
  snprintf(m, sizeof m, "rd rewatch legado: saida aos 22%% grava o parcial %d%% (abaixo dos 40%%)", parcialRewatch());
  CONF(parcialRewatch() == 22, m);
  rewatch_encerrar(ID_COM_LOGO);
  stream_definir_lista(NULL, 0);
  catalogo(SINOPSE_CURTA); quadros(4);
  // 5. MENU DE EPISODIOS: outra serie publicada na abertura.
  menuSerieTrocadaNaAbertura();
}
// RODADA E (revisao C de 394232ee): a identidade do gesto nos caminhos que
// ainda reliam o slot — Arquivos da fonte, a nota do menu de episodios, o Mark
// as watched do More, o Add to a list com o /meta confirmando serie — e o
// Start over com o ponto so no catalogo.
// Tres arquivos de S2 num item do TorBox (o pacote da temporada).
static void parteLista(PartesLista *l) {
  memset(l, 0, sizeof *l);
  l->estado = PARTES_PRONTO; l->item = 4242; l->n = 3; l->atual = 1;
  l->arq = calloc(3, sizeof *l->arq);
  assert(l->arq);
  for (int i = 0; i < 3; i++) {
    l->arq[i].id = 100 + i; l->arq[i].tipo = PARTE_EP; l->arq[i].temporada = 2; l->arq[i].episodio = i + 1;
    snprintf(l->arq[i].nome, sizeof l->arq[i].nome, "MobLand.S02E0%d.mkv", i + 1);
  }
}
static void partesFonte(void) {
  Stream fontes[2];
  PartesLista l;
  char m[300];
  int t = -1, e = -1, antes;
  memset(fontes, 0, sizeof fontes);
  for (int i = 0; i < 2; i++) {
    snprintf(fontes[i].rotulo, sizeof fontes[i].rotulo, "Fonte %d", i + 1);
    snprintf(fontes[i].url, sizeof fontes[i].url, "https://nvteste.invalid/s2e2-%d.mkv", i + 1);
  }
  stream_definir_lista(fontes, 2);
  parteLista(&l);
  // 1. A serie toca (Resume em S2:E2) e o catalogo republica o FILME de mesmo
  //    id no slot dela (a serie vai a outro slot). A escolha de S2:E3 na folha
  //    reabre a SERIE (a identidade da sessao), com o T/E do arquivo.
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  CONF(sessaoPelaConfirmacao(1, "re partes") && player_indice() == 0, "re partes: MobLand (serie) toca no slot 0");
  stream_definir_atual(0);
  republicarFilmeNoSlot0();
  antes = app_shot_parte_pedidos();
  app_shot_escolher_parte(0, &l, 2);
  quadros(2);
  { CatItem ab; int tem = player_ultimo_titulo(&ab, &t, &e);
    snprintf(m, sizeof m, "re partes: filme no slot antigo: reabriu %s/%s no slot %d (T%dE%d), links pedidos %d",
             tem ? ab.imdb : "-", tem ? ab.tipo : "-", player_indice(), t, e, app_shot_parte_pedidos() - antes);
    CONF(player_aberto() && tem && !strcmp(ab.imdb, ID_COM_LOGO) && !strcmp(ab.tipo, "series") &&
         player_indice() == 1 && t == 2 && e == 3 && app_shot_parte_pedidos() == antes + 1, m); }
  player_encerrar(); quadros(10);
  catalogo(SINOPSE_CURTA); quadros(4);
  // 2. O slot da reabertura vira o FILME entre a resolucao e o player_abrir (a
  //    serie sai): a escolha cai ANTES de pedir o link — nada vai ao TorBox.
  CONF(sessaoPelaConfirmacao(1, "re partes invalida"), "re partes invalida: MobLand (serie) toca");
  stream_definir_atual(0);
  antes = app_shot_parte_pedidos();
  app_shot_ao_reabrir_indice(slotViraFilme);
  app_shot_escolher_parte(0, &l, 1);
  app_shot_ao_reabrir_indice(NULL);
  quadros(2);
  snprintf(m, sizeof m, "re partes invalida: filme aberto no lugar da serie: escolha cai (aberto %d, links %d, fonte %d)",
           player_aberto(), app_shot_parte_pedidos() - antes, stream_atual());
  CONF(!player_aberto() && app_shot_parte_pedidos() == antes && stream_atual() == 0, m);
  partes_lista_limpar(&l);
  stream_definir_lista(NULL, 0);
  catalogo(SINOPSE_CURTA); quadros(4);
}
// O MENU DE EPISODIOS ABERTO PARA A; B ocupa o slot depois da abertura. "Sua
// nota" grava a nota em A (a copia da abertura com T/E), nunca em B.
static void menuNotaSerieTrocada(void) {
  SDL_Event ev;
  char m[260];
  int i, na, nb;
  serieNoSlot(ID_SERIE_A);
  episodios_menu_visto(0, 1, 2, "S1:E2");
  CONF(episodios_menu_aberto_qualquer(), "re nota: o menu abre para a serie A");
  publicarSerieB();
  memset(&ev, 0, sizeof ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_DOWN;
  for (i = 0; i < 3; i++) episodios_menu_evento(&ev);   // Este, Ate aqui, Temporada, Sua nota
  memset(&ev, 0, sizeof ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_RETURN;
  episodios_menu_evento(&ev);
  CONF(!episodios_menu_aberto_qualquer() && reacao_aberta(), "re nota: Sua nota abre o cartao da nota");
  reacao_evento(&ev, 0);   // OK salva a nota proposta (8)
  na = reacao_nota(ID_SERIE_A ":1:2"); nb = reacao_nota(ID_SERIE_B ":1:2");
  snprintf(m, sizeof m, "re nota: a nota vai para A S1:E2 (%d), nao para B (%d)", na, nb);
  CONF(na == 8 && nb == 0, m);
  reacao_fechar();
  catalogo(SINOPSE_CURTA); quadros(4);
}
// O progresso do catalogo da obra `id` do tipo `tipo` (-1 sem ela).
static int progressoDe(const char *id, const char *tipo) {
  for (int i = 0; i < cat_n(); i++) {
    const CatItem *c = cat_item(i);
    if (c && !strcmp(c->imdb, id) && !strcmp(c->tipo, tipo)) return c->progresso;
  }
  return -1;
}
// O registro de progresso SEM T/E de `id` (a chave do filme) no arquivo.
static int registroTitulo(const char *id, ProgRegistro *r) {
  char chave[48];
  prog_chave(chave, sizeof chave, id, 0, 0);
  return prog_por_chave(chave, r);
}
// MORE > MARK AS WATCHED com o filme homonimo publicado antes do OK.
static void maisMarcarHomonimo(void) {
  char id[64], tp[16], m[300];
  int ok;
  // 1. A serie sai: o pedido e da SERIE do instantaneo (nunca o filme).
  abrir(2);
  CONF(irPara("More options"), "re mark: foco no More (Lista Teste, serie)");
  tecla(SDLK_RETURN); quadros(40);
  CONF(maisAte(DMAIS_VISTO), "re mark: More > Mark as watched");
  item(&itens[2], ID_LISTA, 0, SINOPSE_CURTA);
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "movie");
  snprintf(itens[2].titulo, sizeof itens[2].titulo, "Lista Teste (filme)");
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(2);
  tecla(SDLK_RETURN); quadros(2);
  ok = detail_pediu_assistido_alvo(id, sizeof id, tp, sizeof tp);
  snprintf(m, sizeof m, "re mark: o pedido leva a serie do instantaneo (%d %s/%s)", ok, ok ? id : "-", ok ? tp : "-");
  CONF(ok && !strcmp(id, ID_LISTA) && !strcmp(tp, "series"), m);
  for (int i = 0; i < 4 && detmais_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(10); }
  maisPousou();
  // 2. A MODALIDADE: o More mostrou "Mark" (serie nao vista); antes do OK ela
  //    passa a vista: o OK nao alterna para "nao visto".
  catalogoOrdem(SINOPSE_CURTA, 0); quadros(4);
  abrir(2);
  CONF(irPara("More options") && (tecla(SDLK_RETURN), quadros(40), maisAte(DMAIS_VISTO)),
       "re mark modalidade: More > Mark as watched (serie nao vista)");
  cat_historico_definir_id(ID_LISTA, "series", 1);
  tecla(SDLK_RETURN); quadros(2);
  CONF(!detail_pediu_assistido_alvo(id, sizeof id, tp, sizeof tp) && cat_historico_estado_id(ID_LISTA, "series") == 1,
       "re mark modalidade: Mark com a serie ja vista nao vira Desmarcar");
  for (int i = 0; i < 4 && detmais_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(10); }
  maisPousou();
  cat_historico_definir_id(ID_LISTA, "series", 0);
  // 3. A serie segue em outro slot: o roteador grava a SERIE (historico pelo
  //    id + tipo, sem registro de progresso de titulo); o filme fica como
  //    estava NA MEMORIA E NO ARQUIVO (rodada F: o registro sem T/E e o do filme).
  catalogoOrdem(SINOPSE_CURTA, 0); quadros(4);
  ProgRegistro r0, r1;
  prog_gravar_local(ID_LISTA, 0, 0, 1800.0, 3600.0, 1);   // o filme a 50% no arquivo
  CONF(registroTitulo(ID_LISTA, &r0) && !strcmp(r0.tipo, "movie") && r0.posSeg == 1800.0,
       "re mark roteador: o filme homonimo tem 50% no arquivo (1800 de 3600 s)");
  abrir(2);
  CONF(irPara("More options") && (tecla(SDLK_RETURN), quadros(40), maisAte(DMAIS_VISTO)),
       "re mark roteador: More > Mark as watched");
  item(&itens[1], ID_LISTA, 0, SINOPSE_CURTA);
  item(&itens[2], ID_LISTA, 0, SINOPSE_CURTA);
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "movie");
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(2);
  tecla(SDLK_RETURN); quadros(2);
  app_shot_marcar_assistido();
  { int tem = registroTitulo(ID_LISTA, &r1);
    snprintf(m, sizeof m, "re mark roteador: serie historico %d (progresso %d%%, sem registro de titulo), filme %d%% "
             "na memoria e %s %.0f s no arquivo (era movie 1800 s, mesma hora %d)",
             cat_historico_estado_id(ID_LISTA, "series"), progressoDe(ID_LISTA, "series"), progressoDe(ID_LISTA, "movie"),
             tem ? r1.tipo : "-", tem ? r1.posSeg : -1.0, tem && r1.lastWatchedMs == r0.lastWatchedMs);
    CONF(cat_historico_estado_id(ID_LISTA, "series") == 1 && progressoDe(ID_LISTA, "series") == 50 &&
         progressoDe(ID_LISTA, "movie") == 50 && tem && !strcmp(r1.tipo, "movie") && r1.posSeg == 1800.0 &&
         r1.lastWatchedMs == r0.lastWatchedMs, m); }
  cat_historico_definir_id(ID_LISTA, "series", 0);
  for (int i = 0; i < 4 && detmais_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(10); }
  maisPousou();
  catalogoOrdem(SINOPSE_CURTA, 0); quadros(4);
  abrir(0);
}
// ADD TO A LIST com a pagina aberta como "anime" e o /meta publicando "series".
static void listaAnimeConfirmada(void) {
  const CatItem *c;
  SDL_Event e;
  char id[64], tp[16], m[300];
  int i;
  lstesc_teste_envio(envioTeste);
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "anime");
  cat_definir_tudo(itens, 3, NULL, 0);
  abrir(2);
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "series");   // o /meta confirma
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(2);
  CONF(irPara("More options"), "re anime: foco no More (pagina aberta como anime)");
  tecla(SDLK_RETURN); quadros(40);
  CONF(maisAte(DMAIS_LISTA), "re anime: More > Add to a list (o slot ja e series)");
  CONF(detail_shot_mais_snap(id, sizeof id, tp, sizeof tp, NULL, NULL) && !strcmp(id, ID_LISTA) &&
       !strcmp(tp, "series"), "re anime: o instantaneo adota a confirmacao series da mesma obra");
  tecla(SDLK_RETURN); quadros(10);
  c = ctx_titulo();
  snprintf(m, sizeof m, "re anime: o seletor abre para %s/%s", c ? c->imdb : "-", c ? c->tipo : "-");
  CONF(ctx_aberto() && c && !strcmp(c->imdb, ID_LISTA) && !strcmp(c->tipo, "series"), m);
  for (i = 0; i < 300 && lst_minhas_carregando(); i++) quadros(1);
  lst_minhas_teste("[{\"name\":\"Noites\",\"ids\":{\"trakt\":901,\"slug\":\"noites\"},\"item_count\":3}]");
  quadros(4);
  envN = 0;
  memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
  despachar(&e);
  e.type = SDL_KEYUP; despachar(&e);
  lstesc_teste_esperar();
  snprintf(m, sizeof m, "re anime: o envio leva a serie (%s)", envCorpo);
  CONF(envN == 1 && !strcmp(envCorpo, "{\"shows\":[{\"ids\":{\"imdb\":\"tt9900003\"}}]}"), m);
  quadros(10);
  for (i = 0; i < 4 && ctx_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(10); }
  // A pagina anime com o FILME de mesmo id no slot: o More nao adota o filme.
  catalogoOrdem(SINOPSE_CURTA, 0);
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "anime");
  cat_definir_tudo(itens, 3, NULL, 0);
  abrir(2);
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "movie");
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(2);
  CONF(irPara("More options"), "re anime filme: foco no More");
  tecla(SDLK_RETURN); quadros(40);
  if (maisAte(DMAIS_LISTA)) { tecla(SDLK_RETURN); quadros(10); }
  c = ctx_titulo();
  snprintf(m, sizeof m, "re anime filme: o filme do slot nao entra (instantaneo %s, seletor %d %s)",
           detail_shot_mais_snap(id, sizeof id, tp, sizeof tp, NULL, NULL) ? tp : "-", ctx_aberto(),
           c ? c->tipo : "-");
  CONF(detail_shot_mais_snap(id, sizeof id, tp, sizeof tp, NULL, NULL) && strcmp(tp, "movie") &&
       !(ctx_aberto() && c && !strcmp(c->tipo, "movie")), m);
  for (i = 0; i < 4 && ctx_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(10); }
  for (i = 0; i < 4 && detmais_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(10); }
  maisPousou();
  lstesc_teste_envio(NULL);
  catalogoOrdem(SINOPSE_CURTA, 0);
  quadros(4);
  abrir(0);
}
// START OVER com o ponto SO no catalogo (S2:E2 a 50%, sem registro local): o
// guarda e o mesmo ponto que o Resume ofereceria. Saida abaixo nao grava;
// acima, grava a real; a sessao normal grava como sempre.
static void inicioPontoCatalogo(void) {
  char chave[48], m[300];
  const CatItem *c;
  prog_chave(chave, sizeof chave, ID_COM_LOGO, 2, 2);
  // 0. O que o Resume oferece com o ponto so no catalogo.
  prog_remover(chave);
  CONF(sessaoPelaConfirmacao(1, "re catalogo resume"), "re catalogo: Resume abre");
  snprintf(m, sizeof m, "re catalogo: sem registro local, o Resume oferece %d%% (o catalogo)", player_shot_retomada_pct());
  CONF(player_shot_retomada_pct() == 50 && pontoS2E2() < 0.0, m);
  player_encerrar(); quadros(10);
  prog_remover(chave);
  // 1. Start over e saida aos 300 s (11%): nada grava; o ponto do catalogo fica.
  CONF(sessaoPelaConfirmacao(0, "re catalogo") && player_sem_retomada(), "re catalogo: Start over abre do inicio");
  { double pos = -1, dur = -1;
    int g = player_shot_recomeco(&pos, &dur);
    snprintf(m, sizeof m, "re catalogo: o guarda e o ponto do catalogo (%.2f), sem segundos estimados (%.0f/%.0f s)",
             player_shot_recomeco_frac(), pos, dur);
    CONF(g && player_shot_recomeco_frac() == 0.5 && pos == 0.0 && dur == 0.0 && player_recomeco_ativo(), m); }
  // Sem duracao REAL (o video ainda nao abriu), nem 61% solta o guarda.
  CONF(player_shot_recomeco_segura(1600.0, 2640.0) && player_shot_recomeco_frac() == 0.5,
       "re catalogo: sem duracao real o guarda nao compara (segue armado)");
  sairEm(300.0);
  c = cat_item(0);
  snprintf(m, sizeof m, "re catalogo: saida aos 300 s de 2640 s nao grava (registro %.0f s, catalogo %d%%)",
           pontoS2E2(), c ? c->progresso : -1);
  CONF(pontoS2E2() < 0.0 && c && c->progresso == 50, m);
  // 2. Start over e saida aos 1600 s (61%, acima de 50%): grava a real.
  prog_remover(chave);
  CONF(sessaoPelaConfirmacao(0, "re catalogo acima") && player_shot_recomeco_frac() == 0.5,
       "re catalogo acima: Start over com o guarda do catalogo");
  sairEm(1600.0);
  snprintf(m, sizeof m, "re catalogo acima: saida aos 61%% grava a posicao real (%.0f s)", pontoS2E2());
  CONF(pontoS2E2() >= 1599.0 && pontoS2E2() <= 1601.0, m);
  // 3. Sessao NORMAL (Resume) com o ponto so no catalogo: sem guarda; a saida
  //    aos 300 s grava 300 s (inalterada).
  prog_remover(chave);
  CONF(sessaoPelaConfirmacao(1, "re catalogo normal") && !player_sem_retomada() && player_shot_recomeco_frac() < 0.0 &&
       !player_shot_recomeco_segura(300.0, 2640.0), "re catalogo normal: Resume sem guarda");
  sairEm(300.0);
  snprintf(m, sizeof m, "re catalogo normal: saida aos 300 s grava %.0f s (inalterada)", pontoS2E2());
  CONF(pontoS2E2() >= 299.0 && pontoS2E2() <= 301.0, m);
  catalogo(SINOPSE_CURTA); quadros(4);
}
// RODADA F (revisao C de 5fd15f1a): identidade, intencao fixa e persistencia
// de ponta a ponta — Mark da serie sem registro de filme, Mark/Unmark como
// valor, Arquivos da fonte pela FICHA com a identidade e a geracao da folha ate
// a entrega, Start over no arquivo manual do mesmo episodio, o progresso do
// player pela identidade da sessao sob republicacao (CAT_TESTE_ANTES_TRAVA) e
// Add to a list com a serie confirmada em outro slot.
static void maisFechar(void) {
  for (int i = 0; i < 4 && detmais_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(10); }
  maisPousou();
}
// More > `acao` > OK na pagina aberta (a escolha real do More).
static int maisEscolher(int acao) {
  if (!irPara("More options")) return 0;
  tecla(SDLK_RETURN); quadros(40);
  if (!maisAte(acao)) return 0;
  tecla(SDLK_RETURN); quadros(2);
  return 1;
}
static int maisTem(int acao) {
  for (int i = 0; i < detmais_n(); i++) if (detmais_acao(i) == acao) return 1;
  return 0;
}
// UMA SINCRONIZACAO DO HISTORICO DA SERIE (Trakt/conta) chegando agora: o
// historico e a evidencia remota MAIS NOVA no jornal da conta (a mesma
// precedencia de cat_visto). Cada uma e mais nova que a anterior.
static long long rfRemotoMs;
static void sincronizarSerie(int visto) {
  long long agoraMs = contapend_agora_ms() + 60000;
  rfRemotoMs = rfRemotoMs > agoraMs ? rfRemotoMs + 1000 : agoraMs;
  cat_historico_definir_tempo(ID_LISTA, "series", visto, rfRemotoMs);
  contapend_estado(ID_LISTA, "series", 0, 0, rfRemotoMs, visto);
}
// Quantos registros do arquivo de progresso sao de `id` (titulo ou episodio).
static int registrosDe(const char *id) {
  ProgRegistro regs[64];
  int k = prog_pendentes(regs, 64), q = 0;
  for (int i = 0; i < k; i++) if (!strcmp(regs[i].contentId, id)) q++;
  return q;
}
// F1. MARK DA SERIE (sem T/E) com o FILME homonimo a 50% no arquivo e na
// memoria: so o historico da serie muda; o registro do filme (a chave sem T/E)
// nao e criado nem substituido, nem vai para a conta como "filme concluido".
static void rfMarkSerieDisco(void) {
  ProgRegistro r0, r1;
  char m[360];
  int hf0, pend0, tem;
  catalogoOrdem(SINOPSE_CURTA, 0);
  item(&itens[1], ID_LISTA, 0, SINOPSE_CURTA);
  snprintf(itens[1].tipo, sizeof itens[1].tipo, "movie");
  snprintf(itens[1].titulo, sizeof itens[1].titulo, "Lista Teste (filme)");
  itens[1].temporada = itens[1].episodio = 0;
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(4);
  prog_gravar_local(ID_LISTA, 0, 0, 1800.0, 3600.0, 1);
  sincronizarSerie(0);
  hf0 = cat_historico_estado_id(ID_LISTA, "movie");
  pend0 = registrosDe(ID_LISTA);
  CONF(registroTitulo(ID_LISTA, &r0) && !strcmp(r0.tipo, "movie") && r0.posSeg == 1800.0 && pend0 >= 1,
       "rf mark disco: filme homonimo a 50% no arquivo (movie, 1800 s, pendente)");
  abrir(2);
  CONF(maisEscolher(DMAIS_VISTO), "rf mark disco: More > Mark as watched na serie");
  app_shot_marcar_assistido();
  tem = registroTitulo(ID_LISTA, &r1);
  snprintf(m, sizeof m, "rf mark disco: serie historico %d; arquivo do filme %s %.0f s (mesma hora %d), memoria do filme "
           "%d%%, historico do filme %d (era %d), registros %d (eram %d)", cat_historico_estado_id(ID_LISTA, "series"),
           tem ? r1.tipo : "-", tem ? r1.posSeg : -1.0, tem && r1.lastWatchedMs == r0.lastWatchedMs,
           progressoDe(ID_LISTA, "movie"), cat_historico_estado_id(ID_LISTA, "movie"), hf0, registrosDe(ID_LISTA), pend0);
  CONF(cat_historico_estado_id(ID_LISTA, "series") == 1 && tem && !strcmp(r1.tipo, "movie") && r1.posSeg == 1800.0 &&
       r1.durSeg == 3600.0 && r1.lastWatchedMs == r0.lastWatchedMs && progressoDe(ID_LISTA, "movie") == 50 &&
       cat_historico_estado_id(ID_LISTA, "movie") == hf0 && registrosDe(ID_LISTA) == pend0, m);
  maisFechar();
  CONF(maisEscolher(DMAIS_VISTO_SAI), "rf mark disco: More > Unmark na serie vista");
  app_shot_marcar_assistido();
  tem = registroTitulo(ID_LISTA, &r1);
  snprintf(m, sizeof m, "rf mark disco: Unmark: serie historico %d; arquivo do filme %.0f s (mesma hora %d), registros %d",
           cat_historico_estado_id(ID_LISTA, "series"), tem ? r1.posSeg : -1.0, tem && r1.lastWatchedMs == r0.lastWatchedMs,
           registrosDe(ID_LISTA));
  CONF(cat_historico_estado_id(ID_LISTA, "series") == 0 && tem && r1.posSeg == 1800.0 &&
       r1.lastWatchedMs == r0.lastWatchedMs && registrosDe(ID_LISTA) == pend0, m);
  maisFechar();
  // O FILME continua com o progresso dele: Mark na pagina do filme grava a
  // chave legada do filme (100%), pelo id + tipo.
  abrir(1);
  CONF(maisEscolher(DMAIS_VISTO), "rf mark disco: More > Mark as watched no filme");
  app_shot_marcar_assistido();
  tem = registroTitulo(ID_LISTA, &r1);
  snprintf(m, sizeof m, "rf mark disco: Mark do filme grava a chave dele (%s %.0f s), historico movie %d, serie %d",
           tem ? r1.tipo : "-", tem ? r1.posSeg : -1.0, cat_historico_estado_id(ID_LISTA, "movie"),
           cat_historico_estado_id(ID_LISTA, "series"));
  CONF(tem && !strcmp(r1.tipo, "movie") && r1.posSeg == 3600.0 && cat_historico_estado_id(ID_LISTA, "movie") == 1 &&
       cat_historico_estado_id(ID_LISTA, "series") == 0 && progressoDe(ID_LISTA, "movie") == 100, m);
  maisFechar();
  catalogoOrdem(SINOPSE_CURTA, 0); quadros(4);
}
// F2. A INTENCAO E UM VALOR: o historico sincroniza entre o OK e o roteador.
static void rfMarkIntencao(void) {
  catalogoOrdem(SINOPSE_CURTA, 0); quadros(4);
  sincronizarSerie(0);
  abrir(2);
  CONF(maisEscolher(DMAIS_VISTO), "rf intencao: More > Mark (serie nao vista)");
  sincronizarSerie(1);   // a sincronizacao chega antes do roteador
  CONF(cat_historico_estado_id(ID_LISTA, "series") == 1, "rf intencao: a sincronizacao deixa a serie vista antes do roteador");
  app_shot_marcar_assistido();
  CONF(cat_historico_estado_id(ID_LISTA, "series") == 1,
       "rf intencao: Mark com o historico ja visto no roteador fica visto (nao vira Unmark)");
  maisFechar();
  sincronizarSerie(1);   // o Unmark parte da serie vista, independente do caso de cima
  CONF(maisEscolher(DMAIS_VISTO_SAI), "rf intencao: More > Unmark (serie vista)");
  sincronizarSerie(0);
  CONF(cat_historico_estado_id(ID_LISTA, "series") == 0, "rf intencao: a sincronizacao deixa a serie nao vista antes do roteador");
  app_shot_marcar_assistido();
  CONF(cat_historico_estado_id(ID_LISTA, "series") == 0,
       "rf intencao: Unmark com o historico ja nao visto no roteador fica nao visto (nao vira Mark)");
  maisFechar();
  CONF(maisEscolher(DMAIS_VISTO), "rf intencao: More > Mark de novo");
  app_shot_marcar_assistido();
  CONF(cat_historico_estado_id(ID_LISTA, "series") == 1, "rf intencao: sem sincronizacao no meio, Mark marca");
  maisFechar();
  sincronizarSerie(0);
  catalogoOrdem(SINOPSE_CURTA, 0); quadros(4);
  abrir(0);
}
// F3. ARQUIVOS DESTA FONTE PELA FICHA: a identidade (id + tipo + T/E) e a
// geracao da folha vao com a escolha ate o consumidor e a entrega do link.
static void fontesFixture(Stream *fontes) {
  memset(fontes, 0, 2 * sizeof *fontes);
  for (int i = 0; i < 2; i++) {
    snprintf(fontes[i].rotulo, sizeof fontes[i].rotulo, "Fonte %d", i + 1);
    snprintf(fontes[i].url, sizeof fontes[i].url, "https://nvteste.invalid/s2e2-%d.mkv", i + 1);
  }
  stream_definir_lista(fontes, 2);
}
static void folhaFechar(void) {
  for (int i = 0; i < 4 && stream_folha_aberta(); i++) { tecla(SDLK_ESCAPE); quadros(20); }
}
static void rfPartesFicha(void) {
  Stream fontes[2];
  PartesLista l;
  char m[320];
  int t = -1, e = -1, antes, ent;
  fontesFixture(fontes);
  parteLista(&l);
  if (player_aberto()) { player_encerrar(); quadros(10); }
  // 1. A folha abre pela ficha da SERIE; o FILME homonimo e publicado no slot
  //    dela antes da escolha. A escolha de S2:E3 reabre a SERIE.
  catalogo(SINOPSE_CURTA); quadros(4);
  abrir(0);
  app_shot_abrir_folha();
  republicarFilmeNoSlot0(); quadros(2);
  antes = app_shot_parte_pedidos();
  CONF(stream_shot_partes_escolher(0, &l, 2), "rf ficha: arquivo S2:E3 escolhido na folha aberta pela ficha");
  app_shot_consumir_parte(); quadros(2);
  { CatItem ab; int tem = player_ultimo_titulo(&ab, &t, &e);
    snprintf(m, sizeof m, "rf ficha: filme no slot da pagina: reabriu %s/%s no slot %d (T%dE%d), links pedidos %d",
             tem ? ab.imdb : "-", tem ? ab.tipo : "-", player_indice(), t, e, app_shot_parte_pedidos() - antes);
    CONF(player_aberto() && tem && !strcmp(ab.imdb, ID_COM_LOGO) && !strcmp(ab.tipo, "series") &&
         player_indice() == 1 && t == 2 && e == 3 && app_shot_parte_pedidos() == antes + 1, m); }
  ent = app_shot_parte_entregas();
  partes_shot_link("https://nvteste.invalid/s2e3-arquivo.mkv");
  app_shot_vigiar_partes();
  CONF(app_shot_parte_entregas() == ent + 1, "rf ficha: o link chega com a mesma serie/episodio aberta: entregue");
  player_encerrar(); quadros(10);
  // 2. ESCOLHA OBSOLETA: feita numa folha; outra folha abre (nova geracao)
  //    antes de o roteador consumir: nada fecha, nada reabre, nada e pedido.
  catalogo(SINOPSE_CURTA); quadros(4);
  abrir(0);
  app_shot_abrir_folha();
  CONF(stream_shot_partes_escolher(0, &l, 1), "rf obsoleta: escolha na primeira folha");
  app_shot_abrir_folha();   // a folha reaberta: outra geracao
  antes = app_shot_parte_pedidos();
  app_shot_consumir_parte(); quadros(2);
  snprintf(m, sizeof m, "rf obsoleta: escolha de outra geracao cai (player %d, links %d)", player_aberto(),
           app_shot_parte_pedidos() - antes);
  CONF(!player_aberto() && app_shot_parte_pedidos() == antes, m);
  folhaFechar();
  // 3. ENTREGA OBSOLETA: o link foi pedido para a serie S2:E3; antes de ele
  //    chegar, outro caminho abre o FILME homonimo no player. O link cai.
  catalogo(SINOPSE_CURTA); quadros(4);
  abrir(0);
  app_shot_abrir_folha();
  stream_shot_partes_escolher(0, &l, 2);
  app_shot_consumir_parte(); quadros(2);
  CONF(player_aberto() && player_indice() == 0, "rf entrega: a serie reabre e o link de S2:E3 e pedido");
  player_encerrar(); quadros(4);
  republicarFilmeNoSlot0(); quadros(2);
  player_abrir(0, NULL);   // o filme homonimo, aberto por outro caminho
  ent = app_shot_parte_entregas();
  partes_shot_link("https://nvteste.invalid/s2e3-arquivo.mkv");
  app_shot_vigiar_partes();
  { CatItem ab; int tem = player_ultimo_titulo(&ab, NULL, NULL);
    snprintf(m, sizeof m, "rf entrega: com %s/%s aberto o link de S2:E3 nao e entregue (%d)", tem ? ab.imdb : "-",
             tem ? ab.tipo : "-", app_shot_parte_entregas() - ent);
    CONF(tem && !strcmp(ab.tipo, "movie") && app_shot_parte_entregas() == ent, m); }
  player_encerrar(); quadros(10);
  partes_lista_limpar(&l);
  stream_definir_lista(NULL, 0);
  catalogo(SINOPSE_CURTA); quadros(4);
  abrir(0);
}
// F4. START OVER + ARQUIVO DO MESMO EPISODIO em "Arquivos desta fonte": a
// protecao da sessao segue (o ponto antigo nao cai na saida abaixo dele).
static void rfInicioArquivo(void) {
  Stream fontes[2];
  PartesLista l;
  char m[320], id[64];
  int t = -1, e = -1, ent;
  double pos = 0;
  fontesFixture(fontes);
  parteLista(&l);   // arq[1] = S2:E2, arq[2] = S2:E3
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  CONF(sessaoPelaConfirmacao(0, "rf arquivo") && player_sem_retomada() && player_shot_recomeco(&pos, NULL) &&
       pos == 1320.0, "rf arquivo: Start over de S2:E2 guarda o ponto antigo (1320 s)");
  stream_definir_atual(0);
  app_shot_escolher_parte(0, &l, 1);
  quadros(2);
  player_episodio_atual(&t, &e);
  { int g = player_shot_recomeco(&pos, NULL);
    snprintf(m, sizeof m, "rf arquivo: o arquivo de S2:E2 mantem o Start over (T%dE%d, guarda %d em %.0f s, sem "
             "retomada %d, intencao %d)", t, e, g, pos, player_sem_retomada(),
             app_shot_inicio_sessao(id, sizeof id, NULL, NULL));
    CONF(player_aberto() && t == 2 && e == 2 && g && pos == 1320.0 && player_sem_retomada() &&
         app_shot_inicio_sessao(id, sizeof id, NULL, NULL) && !strcmp(id, ID_COM_LOGO), m); }
  ent = app_shot_parte_entregas();
  partes_shot_link("https://nvteste.invalid/s2e2-arquivo.mkv");
  app_shot_vigiar_partes();
  CONF(app_shot_parte_entregas() == ent + 1 && player_shot_recomeco(&pos, NULL) && pos == 1320.0 &&
       player_sem_retomada(), "rf arquivo: o link entregue (player_do_inicio) nao desarma o guarda");
  sairEm(600.0);
  snprintf(m, sizeof m, "rf arquivo: saiu aos 23%% no arquivo manual: o arquivo guarda %.0f s (1320 s)", pontoS2E2());
  CONF(pontoS2E2() == 1320.0, m);
  // Passou do ponto antigo (61%): a posicao real vale.
  CONF(sessaoPelaConfirmacao(0, "rf arquivo passou") && player_sem_retomada(), "rf arquivo passou: Start over de novo");
  stream_definir_atual(0);
  app_shot_escolher_parte(0, &l, 1);
  partes_shot_link("https://nvteste.invalid/s2e2-arquivo.mkv");
  app_shot_vigiar_partes();
  sairEm(1600.0);
  snprintf(m, sizeof m, "rf arquivo passou: saiu aos 61%%: o arquivo passa a %.0f s", pontoS2E2());
  CONF(pontoS2E2() >= 1599.0 && pontoS2E2() <= 1601.0, m);
  // Outro episodio (S2:E3) no Start over de S2:E2: a intencao cai, sem guarda.
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  CONF(sessaoPelaConfirmacao(0, "rf arquivo outro") && app_shot_inicio_sessao(NULL, 0, NULL, NULL),
       "rf arquivo outro: Start over de S2:E2");
  stream_definir_atual(0);
  app_shot_escolher_parte(0, &l, 2);
  quadros(2);
  player_episodio_atual(&t, &e);
  snprintf(m, sizeof m, "rf arquivo outro: arquivo de S2:E3 (T%dE%d): intencao %d, guarda %d", t, e,
           app_shot_inicio_sessao(NULL, 0, NULL, NULL), player_shot_recomeco(NULL, NULL));
  CONF(player_aberto() && t == 2 && e == 3 && !app_shot_inicio_sessao(NULL, 0, NULL, NULL) &&
       !player_shot_recomeco(NULL, NULL), m);
  player_encerrar(); quadros(10);
  partes_lista_limpar(&l);
  stream_definir_lista(NULL, 0);
  catalogo(SINOPSE_CURTA); quadros(4);
}
// F5. O PROGRESSO DO PLAYER PELA IDENTIDADE DA SESSAO. O gancho existente do
// catalogo (CAT_TESTE_ANTES_TRAVA) republica o catalogo ENTRE a gravacao do
// arquivo e a trava do espelho: MobLand sai do slot 0 para o 1 e outra obra
// (sem progresso) ocupa o 0. O arquivo e o espelho ficam com MobLand; o
// ocupante novo do slot antigo, nao. Saida e checkpoint de 30 s.
static void (*ganchoRepublica)(void);
static double ganchoAcima = -1.0;
static int ganchoDisparos;
void nv_cat_teste_antes_trava(void) {
  void (*f)(void) = ganchoRepublica;
  // So depois de o arquivo ja ter a posicao nova (dentro da gravacao por id).
  if (!f || ganchoAcima < 0.0 || pontoS2E2() <= ganchoAcima) return;
  ganchoRepublica = NULL; ganchoAcima = -1.0;
  ganchoDisparos++;
  f();
}
static void ocupanteNoSlot0(void) {
  item(&itens[0], ID_SEM_LOGO, 0, SINOPSE_CURTA);
  itens[0].progresso = 0; itens[0].restanteMin = 0; itens[0].temporada = itens[0].episodio = 0;
  item(&itens[1], ID_COM_LOGO, 1, SINOPSE_CURTA);
  item(&itens[2], ID_LISTA, 0, SINOPSE_CURTA);
  cat_definir_tudo(itens, 3, NULL, 0);
}
static int progressoSlot(int i, const char *id) {
  const CatItem *c = cat_item(i);
  return c && !strcmp(c->imdb, id) ? c->progresso : -1;
}
static void rfPlayerIdentidade(void) {
  char m[320];
  int d0;
  // Saida real aos 1600 s (61%).
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  CONF(sessaoPelaConfirmacao(1, "rf player saida") && player_indice() == 0 && !player_sem_retomada(),
       "rf player saida: Resume de MobLand S2:E2 no slot 0");
  d0 = ganchoDisparos;
  ganchoAcima = 1500.0; ganchoRepublica = ocupanteNoSlot0;
  sairEm(1600.0);
  // A saida ainda refaz o Continuar assistindo (os slots mudam de novo): as
  // obras sao conferidas pela identidade.
  snprintf(m, sizeof m, "rf player saida: republicado no meio (gancho %d): arquivo %.0f s, MobLand %d%%, "
           "ocupante novo do slot antigo %d%%", ganchoDisparos - d0, pontoS2E2(), progressoDe(ID_COM_LOGO, "series"),
           progressoDe(ID_SEM_LOGO, "series"));
  CONF(ganchoDisparos == d0 + 1 && pontoS2E2() >= 1599.0 && pontoS2E2() <= 1601.0 &&
       progressoDe(ID_COM_LOGO, "series") == 60 && progressoDe(ID_SEM_LOGO, "series") == 0, m);
  ganchoRepublica = NULL; ganchoAcima = -1.0;
  // Checkpoint de 30 s aos 1500 s (56%).
  catalogo(SINOPSE_CURTA); quadros(4);
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  CONF(sessaoPelaConfirmacao(1, "rf player ponto") && player_indice() == 0, "rf player ponto: Resume de novo no slot 0");
  tocouAte(1500.0);
  d0 = ganchoDisparos;
  ganchoAcima = 1400.0; ganchoRepublica = ocupanteNoSlot0;
  player_shot_checkpoint();
  snprintf(m, sizeof m, "rf player ponto: republicado no meio (gancho %d): arquivo %.0f s, MobLand (slot 1) %d%%, "
           "ocupante novo do slot 0 %d%%", ganchoDisparos - d0, pontoS2E2(), progressoSlot(1, ID_COM_LOGO),
           progressoSlot(0, ID_SEM_LOGO));
  CONF(ganchoDisparos == d0 + 1 && pontoS2E2() == 1500.0 && progressoSlot(1, ID_COM_LOGO) == 56 &&
       progressoSlot(0, ID_SEM_LOGO) == 0, m);
  ganchoRepublica = NULL; ganchoAcima = -1.0;
  video_simular(NULL);
  player_encerrar(); quadros(10);
  catalogo(SINOPSE_CURTA); quadros(4);
}
// F6. ADD TO A LIST: a pagina aberta como "anime"; o /meta confirma SERIE e a
// republicacao a leva a OUTRO slot, com o FILME homonimo no slot da pagina. A
// linha e a acao usam a mesma copia: a serie confirmada, nunca o filme.
static void rfListaSerieMudouDeSlot(void) {
  const CatItem *c;
  char m[300];
  catalogoOrdem(SINOPSE_CURTA, 0);
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "anime");
  cat_definir_tudo(itens, 3, NULL, 0);
  abrir(2);
  item(&itens[1], ID_LISTA, 0, SINOPSE_CURTA);            // a serie confirmada, agora no slot 1
  item(&itens[2], ID_LISTA, 0, SINOPSE_CURTA);            // o filme homonimo no slot da pagina
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "movie");
  snprintf(itens[2].titulo, sizeof itens[2].titulo, "Lista Teste (filme)");
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(2);
  CONF(irPara("More options"), "rf lista: foco no More (pagina anime, serie confirmada no slot 1, filme no 2)");
  tecla(SDLK_RETURN); quadros(40);
  maisPronto();
  CONF(maisTem(DMAIS_LISTA), "rf lista: a linha Add to a list aparece (pela serie confirmada)");
  if (maisAte(DMAIS_LISTA)) { tecla(SDLK_RETURN); quadros(10); }
  c = ctx_titulo();
  snprintf(m, sizeof m, "rf lista: a linha age: o seletor abre para %s/%s", c ? c->imdb : "-", c ? c->tipo : "-");
  CONF(ctx_aberto() && c && !strcmp(c->imdb, ID_LISTA) && !strcmp(c->tipo, "series"), m);
  for (int i = 0; i < 4 && ctx_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(10); }
  maisFechar();
  // Sem serie confirmada em lugar nenhum (so o filme no slot da pagina): a
  // linha nao aparece — nada de linha visivel sem acao.
  catalogoOrdem(SINOPSE_CURTA, 0);
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "anime");
  cat_definir_tudo(itens, 3, NULL, 0);
  abrir(2);
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "movie");
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(2);
  CONF(irPara("More options"), "rf lista sem serie: foco no More");
  tecla(SDLK_RETURN); quadros(40);
  maisPronto();
  CONF(!maisTem(DMAIS_LISTA), "rf lista sem serie: com so o filme no slot, a linha nao aparece");
  maisFechar();
  catalogoOrdem(SINOPSE_CURTA, 0); quadros(4);
  abrir(0);
}
static void rodadaF(void) {
  rfMarkSerieDisco();
  rfMarkIntencao();
  rfPartesFicha();
  rfInicioArquivo();
  rfPlayerIdentidade();
  rfListaSerieMudouDeSlot();
}
static void rodadaE(void) {
  partesFonte();
  menuNotaSerieTrocada();
  maisMarcarHomonimo();
  listaAnimeConfirmada();
  inicioPontoCatalogo();
}
// ---- RODADA G (revisao C de 5f50367a) ---------------------------------------
// G1 o pull da conta com o TIPO da linha (contalib -> filtro do jornal ->
// historico), nas duas direcoes, linha velha e nova, e a linha legada sem
// content_type; G2 a geracao da folha ate a entrega do link (outra folha do
// MESMO S2:E3 aberta antes do link); G3 Start over + arquivo TorBox: o ponto
// do arquivo no mesmo contrato do guarda (checkpoint, saida, Retomar real);
// G4 o pedido da confirmacao com a obra (id + tipo) ate o roteador, com o
// catalogo republicado entre o OK e ele; G5 o espelho de progresso nunca leva
// o filme ao card anime/sem tipo; G6 Add to a list com o slot de origem ainda
// "anime" e a serie confirmada em outro slot.
#define ID_G1A "tt9900061"
#define ID_G1B "tt9900062"
#define ID_G2A "tt9900063"
#define ID_G2B "tt9900064"
#define ID_G3 "tt9900065"
#define ID_G4 "tt9900066"
#define ID_G5 "tt9900071"
#define ID_G6 "tt9900072"
// Um pull de vistos da conta com UMA linha de titulo (tipo NULL = sem
// content_type, o registro legado), pela leitura e aplicacao reais.
static void rgPull(const char *id, const char *tipo, long long ms) {
  char js[400];
  if (tipo)
    snprintf(js, sizeof js, "[{\"content_id\":\"%s\",\"content_type\":\"%s\",\"season\":null,\"episode\":null,"
             "\"watched_at\":%lld}]", id, tipo, ms);
  else
    snprintf(js, sizeof js, "[{\"content_id\":\"%s\",\"season\":null,\"episode\":null,\"watched_at\":%lld}]", id, ms);
  contalib_ler_vistos(js);
  contalib_aplicar_vistos();
}
static long long rgDesmarcar(const char *id, const char *tipo) {
  return contapend_gesto(id, tipo, NULL, 0, 0, VISTO_TRAKT, NULL, 0);
}
static int rgHist(const char *id, const char *tipo) { return cat_historico_estado_id(id, tipo); }
static void rgPullTipado(void) {
  CatItem v[4];
  char m[360];
  long long g;
  int p0;
  app_shot_ligar_filtros_conta();   // a ligacao de producao (app_iniciar)
  // O catalogo: a SERIE de ID_G3 (o registro legado fica ambiguo); ID_G4 nao esta.
  item(&v[0], ID_COM_LOGO, 1, SINOPSE_CURTA);
  item(&v[1], ID_SEM_LOGO, 0, SINOPSE_CURTA);
  item(&v[2], ID_LISTA, 0, SINOPSE_CURTA);
  item(&v[3], ID_G3, 0, SINOPSE_CURTA);
  cat_definir_tudo(v, 4, NULL, 0);
  // a. Unmark da SERIE; linha ANTIGA do FILME homonimo: o filme e marcado.
  g = rgDesmarcar(ID_G1A, "series");
  rgPull(ID_G1A, "movie", g - 60000);
  snprintf(m, sizeof m, "rg pull a: Unmark da serie + linha antiga do filme: filme %d (1), serie %d (0)",
           rgHist(ID_G1A, "movie"), rgHist(ID_G1A, "series"));
  CONF(g && rgHist(ID_G1A, "movie") == 1 && rgHist(ID_G1A, "series") == 0, m);
  // b. Unmark da SERIE; linha NOVA do FILME: o filme e marcado; a serie segue
  //    nao vista e a pendencia dela nao e encerrada.
  g = rgDesmarcar(ID_G1B, "series");
  p0 = contapend_pendentes();
  rgPull(ID_G1B, "movie", g + 60000);
  snprintf(m, sizeof m, "rg pull b: Unmark da serie + linha nova do filme: filme %d (1), serie %d (0), pendentes %d->%d",
           rgHist(ID_G1B, "movie"), rgHist(ID_G1B, "series"), p0, contapend_pendentes());
  CONF(g && rgHist(ID_G1B, "movie") == 1 && rgHist(ID_G1B, "series") == 0 && contapend_pendentes() == p0, m);
  // c/d. A direcao inversa: Unmark do FILME, linhas da SERIE.
  g = rgDesmarcar(ID_G2A, "movie");
  rgPull(ID_G2A, "series", g - 60000);
  snprintf(m, sizeof m, "rg pull c: Unmark do filme + linha antiga da serie: serie %d (1), filme %d (0)",
           rgHist(ID_G2A, "series"), rgHist(ID_G2A, "movie"));
  CONF(g && rgHist(ID_G2A, "series") == 1 && rgHist(ID_G2A, "movie") == 0, m);
  g = rgDesmarcar(ID_G2B, "movie");
  p0 = contapend_pendentes();
  rgPull(ID_G2B, "series", g + 60000);
  snprintf(m, sizeof m, "rg pull d: Unmark do filme + linha nova da serie: serie %d (1), filme %d (0), pendentes %d->%d",
           rgHist(ID_G2B, "series"), rgHist(ID_G2B, "movie"), p0, contapend_pendentes());
  CONF(g && rgHist(ID_G2B, "series") == 1 && rgHist(ID_G2B, "movie") == 0 && contapend_pendentes() == p0, m);
  // e. O MESMO tipo segue como antes: linha antiga da serie fica oculta pelo
  //    Unmark da serie; a nova vence (ultima mudanca vence).
  g = rgDesmarcar(ID_G1A, "series");
  rgPull(ID_G1A, "series", g - 60000);
  CONF(rgHist(ID_G1A, "series") == 0, "rg pull e: Unmark da serie esconde a linha antiga da propria serie");
  rgPull(ID_G1A, "series", g + 60000);
  CONF(rgHist(ID_G1A, "series") == 1, "rg pull e: a linha nova da propria serie vence");
  // f. REGISTRO LEGADO sem content_type com a serie no catalogo: ambiguo, nao
  //    vira filme nem reescreve a pendencia da serie.
  g = rgDesmarcar(ID_G3, "series");
  p0 = contapend_pendentes();
  rgPull(ID_G3, NULL, g + 60000);
  snprintf(m, sizeof m, "rg pull f: linha sem tipo com a serie no catalogo: filme %d (-1), serie %d (0), pendentes %d->%d",
           rgHist(ID_G3, "movie"), rgHist(ID_G3, "series"), p0, contapend_pendentes());
  CONF(g && rgHist(ID_G3, "movie") == -1 && rgHist(ID_G3, "series") == 0 && contapend_pendentes() == p0, m);
  // g. Registro legado sem ambiguidade (o id nao tem serie nem tipo incerto
  //    no catalogo): segue marcando o filme, como sempre.
  rgPull(ID_G4, NULL, contapend_agora_ms());
  CONF(rgHist(ID_G4, "movie") == 1 && rgHist(ID_G4, "series") == -1,
       "rg pull g: linha legada sem tipo e sem ambiguidade segue marcando o filme");
  contalib_esquecer();
  catalogo(SINOPSE_CURTA); quadros(4);
}
// G2. A geracao da folha ate a entrega: o link pedido pela escolha da folha A
// cai se a folha B (a MESMA obra, o MESMO S2:E3) abrir antes dele chegar.
static void rgFolhaB(void) {
  Stream fontes[2];
  PartesLista l;
  char m[300];
  int ent, ped;
  fontesFixture(fontes);
  parteLista(&l);
  if (player_aberto()) { player_encerrar(); quadros(10); }
  catalogo(SINOPSE_CURTA); quadros(4);
  abrir(0);
  app_shot_abrir_folha();                                    // folha A
  CONF(stream_shot_partes_escolher(0, &l, 2), "rg folha: S2:E3 escolhido na folha A");
  ped = app_shot_parte_pedidos();
  app_shot_consumir_parte(); quadros(2);
  { CatItem ab; int t = 0, e = 0, tem = player_ultimo_titulo(&ab, &t, &e);
    CONF(tem && !strcmp(ab.tipo, "series") && t == 2 && e == 3 && app_shot_parte_pedidos() == ped + 1,
         "rg folha: a serie abre em S2:E3 e o link A e pedido"); }
  app_shot_abrir_folha();                                    // folha B: mesma obra, mesmo S2:E3
  ent = app_shot_parte_entregas();
  partes_shot_link("https://nvteste.invalid/s2e3-A.mkv");   // o callback A chega agora
  app_shot_vigiar_partes();
  snprintf(m, sizeof m, "rg folha: folha B do mesmo S2:E3 aberta antes do callback A: link A entregue %d vez(es) (0)",
           app_shot_parte_entregas() - ent);
  CONF(app_shot_parte_entregas() == ent, m);
  // A escolha na folha B segue valendo e o link dela e entregue.
  CONF(stream_shot_partes_escolher(0, &l, 2), "rg folha: S2:E3 escolhido na folha B");
  app_shot_consumir_parte(); quadros(2);
  ent = app_shot_parte_entregas();
  partes_shot_link("https://nvteste.invalid/s2e3-B.mkv");
  app_shot_vigiar_partes();
  CONF(app_shot_parte_entregas() == ent + 1, "rg folha: o link da escolha da folha B e entregue");
  // Uma folha aberta e FECHADA sem escolha entre o pedido e o link: tambem cai.
  app_shot_abrir_folha();
  CONF(stream_shot_partes_escolher(0, &l, 2), "rg folha fechada: S2:E3 escolhido");
  app_shot_consumir_parte(); quadros(2);
  app_shot_abrir_folha();
  folhaFechar();
  CONF(player_aberto() && !stream_folha_aberta(), "rg folha fechada: a folha fecha e o player segue esperando o link");
  ent = app_shot_parte_entregas();
  partes_shot_link("https://nvteste.invalid/s2e3-C.mkv");
  app_shot_vigiar_partes();
  CONF(app_shot_parte_entregas() == ent, "rg folha fechada: folha aberta e fechada antes do link: link antigo cai");
  player_encerrar(); quadros(10);
  partes_lista_limpar(&l);
  stream_definir_lista(NULL, 0);
  catalogo(SINOPSE_CURTA); quadros(4);
  abrir(0);
}
// G3. Start over + arquivo TorBox de S2:E2 com o ponto salvo em 1320 s: o
// ponto do ARQUIVO segue o guarda (checkpoint de 60 s e saida), e o Retomar
// REAL (o roteador com a TorBox disponivel) nao abre o arquivo abaixo dele.
// O alvo do arquivo de S2:E2 (o id do stream do episodio), fixado com o
// catalogo da fixture: a saida republica o Continuar assistindo e os slots
// mudam, o alvo nao.
static char rgAlvo[64];
static double rgPontoArquivo(void) {
  PartesPonto p;
  if (!rgAlvo[0]) return -2.0;
  return partes_ponto_pegar(rgAlvo, sessao_usuario(), perfis_ativo(), &p) ? p.pos : -1.0;
}
static void rgTocarArquivo(const char *url, double pos) {
  static VideoSimulacao v;
  memset(&v, 0, sizeof v); v.pronto = 1; v.aceita = 1; v.tocando = 1; v.pos = pos; v.duracao = 2640.0;
  video_simular(&v);
  player_shot_tocou(url, pos, 2640.0);
  app_shot_vigiar_partes();   // abrindo -> tocando
  app_shot_vigiar_partes();   // o checkpoint do ponto do arquivo (o primeiro sai ja)
}
static int rgArquivoStartOver(PartesLista *l, const char *o) {
  char m[200];
  snprintf(m, sizeof m, "%s: Start over de S2:E2", o);
  CONF(sessaoPelaConfirmacao(0, o) && player_sem_retomada(), m);
  stream_definir_atual(0);
  app_shot_escolher_parte(0, l, 1);
  quadros(2);
  partes_shot_link("https://nvteste.invalid/s2e2-arquivo.mkv");
  app_shot_vigiar_partes();
  return player_aberto();
}
static void rgInicioArquivoTorbox(void) {
  Stream fontes[2];
  PartesLista l;
  char m[360];
  double pos;
  int fase;
  fontesFixture(fontes);
  parteLista(&l);
  catalogo(SINOPSE_CURTA); quadros(4);
  if (!cat_id_stream(0, 2, 2, rgAlvo, sizeof rgAlvo)) rgAlvo[0] = 0;
  CONF(rgAlvo[0] != 0, "rg arquivo: o alvo do arquivo de S2:E2");
  partes_shot_sem_rede(1);
  debrid_definir_chave_local("torbox", "nvteste-torbox");   // a TorBox disponivel (sem rede: partes_shot_sem_rede)
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  rgArquivoStartOver(&l, "rg arquivo");
  rgTocarArquivo("https://nvteste.invalid/s2e2-arquivo.mkv", 600.0);
  snprintf(m, sizeof m, "rg arquivo: checkpoint aos 600 s antes do ponto antigo: ponto do arquivo %.0f (nao 600)",
           rgPontoArquivo());
  CONF(rgPontoArquivo() < 0.0 || rgPontoArquivo() >= 1320.0, m);
  player_encerrar(); quadros(10);
  video_simular(NULL);
  snprintf(m, sizeof m, "rg arquivo: saida aos 600 s: progresso %.0f s (1320), ponto do arquivo %.0f (nao 600)",
           pontoS2E2(), rgPontoArquivo());
  CONF(pontoS2E2() == 1320.0 && (rgPontoArquivo() < 0.0 || rgPontoArquivo() >= 1320.0), m);
  // O RETOMAR REAL: com a TorBox disponivel o roteador prefere o ponto do
  // arquivo (tocarParteGuardada) — ele nunca pode estar abaixo do protegido.
  app_shot_vigiar_partes();   // o quadro seguinte: player fechado, o pedido de arquivo zera
  CONF(sessaoPelaConfirmacao(1, "rg arquivo retomar") && !player_sem_retomada(), "rg arquivo retomar: Resume abre");
  fase = app_shot_parte_fase(&pos);
  snprintf(m, sizeof m, "rg arquivo retomar: arquivo guardado fase %d em %.0f s; retomada do catalogo %d%%", fase, pos,
           player_shot_retomada_pct());
  CONF(!(fase == 2 && pos < 1319.0) && (fase == 2 || player_shot_retomada_pct() == 50), m);
  player_encerrar(); quadros(10);
  // CONTINUIDADE: passou do ponto antigo (1600 s, 61%): o guarda cai e o
  // ponto do arquivo segue a posicao real; o Retomar volta no arquivo ali.
  rgArquivoStartOver(&l, "rg arquivo passou");
  rgTocarArquivo("https://nvteste.invalid/s2e2-arquivo.mkv", 1600.0);
  snprintf(m, sizeof m, "rg arquivo passou: checkpoint aos 1600 s: ponto do arquivo %.0f", rgPontoArquivo());
  CONF(rgPontoArquivo() >= 1599.0 && rgPontoArquivo() <= 1601.0, m);
  player_encerrar(); quadros(10);
  video_simular(NULL);
  snprintf(m, sizeof m, "rg arquivo passou: saida aos 1600 s: progresso %.0f, ponto do arquivo %.0f", pontoS2E2(),
           rgPontoArquivo());
  CONF(pontoS2E2() >= 1599.0 && pontoS2E2() <= 1601.0 && rgPontoArquivo() >= 1599.0 && rgPontoArquivo() <= 1601.0, m);
  app_shot_vigiar_partes();
  CONF(sessaoPelaConfirmacao(1, "rg arquivo passou retomar"), "rg arquivo passou retomar: Resume abre");
  fase = app_shot_parte_fase(&pos);
  snprintf(m, sizeof m, "rg arquivo passou retomar: o Retomar abre o arquivo guardado (fase %d) em %.0f s", fase, pos);
  CONF(fase == 2 && pos >= 1599.0 && pos <= 1601.0, m);
  player_encerrar(); quadros(10);
  debrid_definir_chave_local("torbox", "");
  partes_shot_sem_rede(0);
  partes_lista_limpar(&l);
  stream_definir_lista(NULL, 0);
  catalogo(SINOPSE_CURTA); quadros(4);
}
// G4. O PEDIDO DA CONFIRMACAO COM A OBRA ATE O ROTEADOR: OK em Start over de
// S2:E2 da SERIE e o catalogo republicado ANTES do roteador.
static int rgConfirmar(int indice, int via, void (*republicar)(void), const char *o) {
  char m[200];
  quadros(4);
  abrir(indice);
  snprintf(m, sizeof m, "%s: More > Play from the beginning", o);
  CONF(irPara("More options") && (tecla(SDLK_RETURN), quadros(40), maisAte(DMAIS_INICIO)), m);
  tecla(SDLK_RETURN); quadros(6);
  if (via == 1) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  quadros(1);   // a pagina registra o pedido (obra, ciclo, T/E)
  if (republicar) { republicar(); quadros(2); }
  app_shot_rotear_detalhe();
  return player_aberto();
}
static void rgSoFilme(void) { slotViraFilme(0); }
static void rgSerieNoSlotDoFilme(void) {
  item(&itens[0], ID_COM_LOGO, 1, SINOPSE_CURTA);                // a serie no slot do filme
  item(&itens[1], ID_COM_LOGO, 1, SINOPSE_CURTA);                // o filme, agora no slot 1
  snprintf(itens[1].tipo, sizeof itens[1].tipo, "movie");
  itens[1].temporada = itens[1].episodio = 0;
  item(&itens[2], ID_LISTA, 0, SINOPSE_CURTA);
  cat_definir_tudo(itens, 3, NULL, 0);
}
static void rgStartOverRepublicado(void) {
  CatItem ab;
  char m[320];
  int t = -1, e = -1, tem;
  if (player_aberto()) { player_encerrar(); quadros(10); }
  // 1. Serie S2:E2; o filme homonimo entra no slot da pagina e a serie vai ao 1.
  catalogo(SINOPSE_CURTA);
  rgConfirmar(0, 0, republicarFilmeNoSlot0, "rg start over");
  tem = player_ultimo_titulo(&ab, &t, &e);
  snprintf(m, sizeof m, "rg start over: republicado entre o OK e o roteador: abriu %s/%s no slot %d T%dE%d, do inicio %d",
           tem ? ab.imdb : "-", tem ? ab.tipo : "-", player_indice(), t, e, player_sem_retomada());
  CONF(player_aberto() && tem && !strcmp(ab.imdb, ID_COM_LOGO) && !strcmp(ab.tipo, "series") &&
       player_indice() == 1 && t == 2 && e == 2 && player_sem_retomada(), m);
  if (player_aberto()) { player_encerrar(); quadros(10); }
  // 2. A serie SAI do catalogo (so o filme homonimo): nada abre.
  catalogo(SINOPSE_CURTA);
  rgConfirmar(0, 0, rgSoFilme, "rg start over sem serie");
  tem = player_ultimo_titulo(&ab, &t, &e);
  snprintf(m, sizeof m, "rg start over sem serie: so o filme homonimo: player %d (%s/%s)", player_aberto(),
           tem ? ab.imdb : "-", tem ? ab.tipo : "-");
  CONF(!player_aberto(), m);
  // 3. A direcao inversa: pagina do FILME (50%), Start over, a serie
  //    homonima entra no slot dele: o filme (slot 1) abre, T0E0.
  catalogo(SINOPSE_CURTA);
  snprintf(itens[0].tipo, sizeof itens[0].tipo, "movie");
  itens[0].temporada = itens[0].episodio = 0;
  cat_definir_tudo(itens, 3, NULL, 0);
  rgConfirmar(0, 0, rgSerieNoSlotDoFilme, "rg start over filme");
  tem = player_ultimo_titulo(&ab, &t, &e);
  snprintf(m, sizeof m, "rg start over filme: abriu %s/%s no slot %d T%dE%d", tem ? ab.imdb : "-", tem ? ab.tipo : "-",
           player_indice(), t, e);
  CONF(player_aberto() && tem && !strcmp(ab.tipo, "movie") && player_indice() == 1 && t <= 0 && e <= 0, m);
  if (player_aberto()) { player_encerrar(); quadros(10); }
  catalogo(SINOPSE_CURTA); quadros(4);
  abrir(0);
}
// G5. O espelho do progresso pela identidade: o filme grava os cards de FILME
// (os dois), nunca o anime de mesmo id; a serie grava os de serie.
// O progresso das copias de `id` com o tipo EXATO `tipo` (a saida republica
// o Continuar assistindo: os slots mudam). -9 sem copia, -8 copias divergentes;
// *n = quantas copias.
static int rgProg(const char *id, const char *tipo, int *n) {
  int v = -9, k = 0;
  for (int i = 0; i < cat_n(); i++) {
    const CatItem *c = cat_item(i);
    if (!c || strcmp(c->imdb, id) || strcmp(c->tipo, tipo)) continue;
    k++;
    v = v == -9 || v == c->progresso ? c->progresso : -8;
  }
  if (n) *n = k;
  return v;
}
static void rgEspelho(void) {
  CatItem v[4];
  char m[360];
  if (player_aberto()) { player_encerrar(); quadros(10); }
  for (int i = 0; i < 4; i++) {
    item(&v[i], i < 3 ? ID_G5 : ID_G6, 0, SINOPSE_CURTA);
    v[i].progresso = 0; v[i].restanteMin = 0; v[i].temporada = v[i].episodio = 0;
  }
  snprintf(v[0].tipo, sizeof v[0].tipo, "movie");
  snprintf(v[1].tipo, sizeof v[1].tipo, "anime");
  snprintf(v[2].tipo, sizeof v[2].tipo, "movie");   // a copia duplicada do filme (outra fileira)
  cat_definir_tudo(v, 4, NULL, 0);
  player_abrir(0, NULL);
  sairEm(1320.0);
  { int nf = 0, na = 0, pf = rgProg(ID_G5, "movie", &nf), pa = rgProg(ID_G5, "anime", &na);
    snprintf(m, sizeof m, "rg espelho saida: filme 50%%: %d cards do filme %d%%, %d card(s) anime %d%%", nf, pf, na, pa);
    CONF(nf >= 2 && pf == 50 && na >= 1 && pa == 0, m); }
  player_abrir(0, NULL);
  tocouAte(1500.0);
  player_shot_checkpoint();
  { int nf = 0, na = 0, pf = rgProg(ID_G5, "movie", &nf), pa = rgProg(ID_G5, "anime", &na);
    snprintf(m, sizeof m, "rg espelho ponto: checkpoint do filme 56%%: %d cards do filme %d%%, %d card(s) anime %d%%",
             nf, pf, na, pa);
    CONF(nf >= 2 && pf == 56 && na >= 1 && pa == 0, m); }
  video_simular(NULL);
  player_encerrar(); quadros(10);
  // O PROGRESSO EXPLICITO DO FILME (o Mark do filme, app.c: a gravacao cheia
  // pela identidade): os cards do filme vao a 100%; o anime fica.
  cat_salvar_progresso_id(ID_G5, "movie", 2640.0, 2640.0, 0, 0, -1);
  { int nf = 0, na = 0, pf = rgProg(ID_G5, "movie", &nf), pa = rgProg(ID_G5, "anime", &na);
    snprintf(m, sizeof m, "rg espelho mark: filme gravado cheio: %d cards do filme %d%%, %d card(s) anime %d%%",
             nf, pf, na, pa);
    CONF(nf >= 2 && pf == 100 && na >= 1 && pa == 0, m); }
  // A SERIE confirmada: os cards de serie ("series" e "show") recebem (o
  // caminho de serie preservado). O registro de EPISODIO reaplicado pelo
  // Continuar assistindo a outras copias do id e o comportamento fixado em
  // tests/fv524_progress_type.sh (#524): fora deste lote, nao conferido aqui.
  for (int i = 0; i < 4; i++) {
    item(&v[i], ID_G6, 0, SINOPSE_CURTA);
    v[i].progresso = 0; v[i].restanteMin = 0; v[i].temporada = 1; v[i].episodio = 1;
  }
  snprintf(v[1].tipo, sizeof v[1].tipo, "anime");
  snprintf(v[2].tipo, sizeof v[2].tipo, "show");
  snprintf(v[3].tipo, sizeof v[3].tipo, "movie");
  cat_definir_tudo(v, 4, NULL, 0);
  player_abrir(0, NULL);
  player_definir_episodio(1, 1);
  sairEm(1320.0);
  { int ns = 0, nw = 0, na = 0, nf = 0, ps = rgProg(ID_G6, "series", &ns), pw = rgProg(ID_G6, "show", &nw),
        pa = rgProg(ID_G6, "anime", &na), pf = rgProg(ID_G6, "movie", &nf);
    snprintf(m, sizeof m, "rg espelho serie: S1:E1 50%%: series %d%% (%d), show %d%% (%d) [anime %d%%, filme %d%%: #524]",
             ps, ns, pw, nw, pa, pf);
    (void)na; (void)nf;
    CONF(ns >= 1 && ps == 50 && nw >= 1 && pw == 50, m); }
  catalogo(SINOPSE_CURTA); quadros(4);
}
// G6. ADD TO A LIST com o slot de origem AINDA "anime" e a serie confirmada no
// slot 1: a linha aparece e age sobre a serie (disponibilidade = acao).
static void rgListaAnimeConservado(void) {
  const CatItem *c;
  char m[300];
  catalogoOrdem(SINOPSE_CURTA, 0);
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "anime");
  cat_definir_tudo(itens, 3, NULL, 0);
  abrir(2);
  item(&itens[1], ID_LISTA, 0, SINOPSE_CURTA);   // a serie confirmada no slot 1
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "anime");   // o slot de origem conserva o anime
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(2);
  CONF(irPara("More options"), "rg lista: foco no More (slot 2 anime, serie confirmada no slot 1)");
  tecla(SDLK_RETURN); quadros(40);
  maisPronto();
  CONF(maisTem(DMAIS_LISTA), "rg lista: a linha Add to a list aparece (a serie confirmada antes da copia incerta)");
  if (maisAte(DMAIS_LISTA)) { tecla(SDLK_RETURN); quadros(10); }
  c = ctx_titulo();
  snprintf(m, sizeof m, "rg lista: a linha age sobre %s/%s", c ? c->imdb : "-", c ? c->tipo : "-");
  CONF(ctx_aberto() && c && !strcmp(c->imdb, ID_LISTA) && !strcmp(c->tipo, "series"), m);
  for (int i = 0; i < 4 && ctx_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(10); }
  maisFechar();
  catalogoOrdem(SINOPSE_CURTA, 0); quadros(4);
  abrir(0);
}
static void rodadaG(void) {
  rgPullTipado();
  rgFolhaB();
  rgInicioArquivoTorbox();
  rgStartOverRepublicado();
  rgEspelho();
  rgListaAnimeConservado();
}
// RODADA H (revisao cruzada de e34fde9c): H1 Start over AUTOMATICO pelo hero
// com o ponto do ARQUIVO TorBox guardado em 1320 s e sem fonte aberta (o
// roteador nao apaga o ponto; sair cedo e o Retomar reabre o mesmo arquivo;
// passou do ponto em outra fonte, o ponto velho sai) e o mesmo contrato na
// reassistida (checkpoint e saida); H2 o callback OBSOLETO de Arquivos (falha
// e prazo de A depois da folha B da mesma obra/T/E) nao age, na escolha manual
// e no Retomar do arquivo; H3 a obra da confirmacao de Start over fixada na
// ABERTURA (o "show" homonimo republicado ANTES do quadro do KEYUP); H4 o
// registro do FILME em disco nunca chega ao anime pela copia sem tipo; H5 Add
// to a list pela serie de identidade canonica (a copia "tt..:2:2" do
// Continuar assistindo nao tapa a serie, e sozinha serve com o id do titulo).
#define ID_H4 "tt9900080"
#define ID_H5 "tt9900081"
void app_shot_parte_envelhecer(Uint32 ms);
int  app_shot_aguardando_fonte(void);
// O ponto guardado do ARQUIVO de S2:E2 (rgAlvo): a fixture que G3 nao tinha.
static void rhSemearArquivo(const PartesLista *l, double pos) {
  PartesPonto pt;
  pt.usenet = l->usenet; pt.item = l->item; pt.arquivo = l->arq[1].id; pt.pos = pos;
  partes_ponto_guardar(rgAlvo, sessao_usuario(), perfis_ativo(), &pt);
}
static int rhArquivoE(const PartesLista *l) {
  PartesPonto p;
  return rgAlvo[0] && partes_ponto_pegar(rgAlvo, sessao_usuario(), perfis_ativo(), &p) && p.item == l->item &&
         p.arquivo == l->arq[1].id;
}
// Uma OUTRA fonte (o link do addon, nao o arquivo) tocando ate `pos`.
static void rhOutraFonte(double pos) {
  static VideoSimulacao v;
  memset(&v, 0, sizeof v); v.pronto = 1; v.aceita = 1; v.tocando = 1; v.pos = pos; v.duracao = 2640.0;
  video_simular(&v);
  player_shot_tocou("https://nvteste.invalid/s2e2-1.mkv", pos, 2640.0);
}
static void rhFechar(void) {
  player_encerrar(); quadros(10);
  video_simular(NULL);
  app_shot_vigiar_partes();   // o quadro seguinte: player fechado, o pedido de arquivo zera
}
static void rhStartOverArquivo(void) {
  Stream fontes[2];
  PartesLista l;
  char m[360];
  double pos;
  int fase;
  if (player_aberto()) { player_encerrar(); quadros(10); }
  fontesFixture(fontes);
  parteLista(&l);
  catalogo(SINOPSE_CURTA); quadros(4);
  if (!cat_id_stream(0, 2, 2, rgAlvo, sizeof rgAlvo)) rgAlvo[0] = 0;
  CONF(rgAlvo[0] != 0, "rh arquivo: o alvo do arquivo de S2:E2");
  partes_shot_sem_rede(1);
  debrid_definir_chave_local("torbox", "nvteste-torbox");
  app_shot_vigiar_partes();
  // 1. Progresso 1320 s E o arquivo guardado em 1320 s; Start over pelo hero,
  //    sem fonte aberta: o roteador (tocarParteGuardada) mantem o ponto.
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  rhSemearArquivo(&l, 1320.0);
  CONF(sessaoPelaConfirmacao(0, "rh auto") && player_sem_retomada() && player_recomeco_ativo(),
       "rh auto: Start over automatico de S2:E2 (guarda armado)");
  fase = app_shot_parte_fase(&pos);
  snprintf(m, sizeof m, "rh auto: o roteador nao abre o arquivo (fase %d) e o ponto do arquivo fica em %.0f s (1320)",
           fase, rgPontoArquivo());
  CONF(player_aberto() && fase != 2 && rhArquivoE(&l) && rgPontoArquivo() == 1320.0, m);
  // A escolha normal toca OUTRA fonte; checkpoint e saida cedo (600 s).
  rhOutraFonte(600.0);
  player_shot_checkpoint();
  snprintf(m, sizeof m, "rh auto: checkpoint aos 600 s em outra fonte: progresso %.0f (1320), arquivo %.0f (1320)",
           pontoS2E2(), rgPontoArquivo());
  CONF(pontoS2E2() == 1320.0 && rgPontoArquivo() == 1320.0, m);
  rhFechar();
  snprintf(m, sizeof m, "rh auto: saiu cedo (600 s): progresso %.0f (1320), arquivo %.0f (1320)", pontoS2E2(),
           rgPontoArquivo());
  CONF(pontoS2E2() == 1320.0 && rhArquivoE(&l) && rgPontoArquivo() == 1320.0, m);
  // O RETOMAR reabre o MESMO arquivo no ponto de antes.
  CONF(sessaoPelaConfirmacao(1, "rh auto retomar") && !player_sem_retomada(), "rh auto retomar: Resume abre");
  fase = app_shot_parte_fase(&pos);
  snprintf(m, sizeof m, "rh auto retomar: o Retomar reabre o arquivo guardado (fase %d) em %.0f s (1320)", fase, pos);
  CONF(fase == 2 && pos == 1320.0 && rhArquivoE(&l), m);
  rhFechar();
  // 2. CONTINUIDADE pela SAIDA: Start over automatico, outra fonte ate 1600 s
  //    (passou do ponto antigo) e sai: o progresso vale 1600 e o ponto velho
  //    do arquivo sai — o Retomar nao volta para 1320 no arquivo.
  CONF(sessaoPelaConfirmacao(0, "rh auto passou") && player_sem_retomada() && rgPontoArquivo() == 1320.0,
       "rh auto passou: Start over automatico de novo (arquivo ainda em 1320)");
  rhOutraFonte(1600.0);
  rhFechar();
  snprintf(m, sizeof m, "rh auto passou: saiu aos 1600 s em outra fonte: progresso %.0f, ponto do arquivo %.0f (sai)",
           pontoS2E2(), rgPontoArquivo());
  CONF(pontoS2E2() >= 1599.0 && pontoS2E2() <= 1601.0 && rgPontoArquivo() < 0.0, m);
  CONF(sessaoPelaConfirmacao(1, "rh auto passou retomar"), "rh auto passou retomar: Resume abre");
  fase = app_shot_parte_fase(&pos);
  snprintf(m, sizeof m, "rh auto passou retomar: sem arquivo velho (fase %d em %.0f s); retomada %d%% (60)", fase, pos,
           player_shot_retomada_pct());
  CONF(fase != 2 && player_shot_retomada_pct() >= 60 && player_shot_retomada_pct() <= 61, m);
  rhFechar();
  // 3. CONTINUIDADE pelo CHECKPOINT: o mesmo, o checkpoint aos 1600 s ja solta
  //    o ponto velho (a sessao que cair depois nao deixa o arquivo em 1320).
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
  rhSemearArquivo(&l, 1320.0);
  CONF(sessaoPelaConfirmacao(0, "rh auto checkpoint") && player_sem_retomada() && rgPontoArquivo() == 1320.0,
       "rh auto checkpoint: Start over automatico (arquivo em 1320)");
  rhOutraFonte(1600.0);
  player_shot_checkpoint();
  snprintf(m, sizeof m, "rh auto checkpoint: checkpoint aos 1600 s: progresso %.0f, ponto do arquivo %.0f (sai)",
           pontoS2E2(), rgPontoArquivo());
  CONF(pontoS2E2() >= 1599.0 && pontoS2E2() <= 1601.0 && rgPontoArquivo() < 0.0, m);
  rhFechar();
  // 4. REASSISTIDA: o guarda e o parcial dela (50%). Start over, o ARQUIVO
  //    escolhido a mao: checkpoint e saida aos 600 s (22%) nao descem o ponto
  //    do arquivo; passou (1600 s, 60%), o ponto real vale.
  { char chave[48];
    prog_chave(chave, sizeof chave, ID_COM_LOGO, 2, 2);
    prog_remover(chave); }
  rewatch_iniciar(ID_COM_LOGO, RW_ORIGEM_TITULO);
  rewatch_parcial(ID_COM_LOGO, 2, 2, 50);
  rhSemearArquivo(&l, 1320.0);
  CONF(sessaoPela(0, 1, "rh rewatch") && player_reassistindo() && player_sem_retomada() && player_recomeco_ativo(),
       "rh rewatch: Start over na reassistida (guarda do parcial 50%)");
  stream_definir_atual(0);
  app_shot_escolher_parte(0, &l, 1);
  quadros(2);
  partes_shot_link("https://nvteste.invalid/s2e2-arquivo.mkv");
  app_shot_vigiar_partes();
  CONF(player_aberto() && player_reassistindo() && player_recomeco_ativo(),
       "rh rewatch: o arquivo de S2:E2 abre com o guarda do parcial");
  rgTocarArquivo("https://nvteste.invalid/s2e2-arquivo.mkv", 600.0);
  snprintf(m, sizeof m, "rh rewatch: checkpoint do arquivo aos 600 s (22%%): ponto do arquivo %.0f (1320)",
           rgPontoArquivo());
  CONF(rgPontoArquivo() == 1320.0, m);
  rhFechar();
  snprintf(m, sizeof m, "rh rewatch: saida aos 600 s (22%%): ponto do arquivo %.0f (1320), parcial %d%% (50)",
           rgPontoArquivo(), parcialRewatch());
  CONF(rgPontoArquivo() == 1320.0 && parcialRewatch() == 50, m);
  CONF(sessaoPela(0, 1, "rh rewatch passou") && player_recomeco_ativo(), "rh rewatch passou: Start over de novo");
  stream_definir_atual(0);
  app_shot_escolher_parte(0, &l, 1);
  quadros(2);
  partes_shot_link("https://nvteste.invalid/s2e2-arquivo.mkv");
  app_shot_vigiar_partes();
  rgTocarArquivo("https://nvteste.invalid/s2e2-arquivo.mkv", 1600.0);
  snprintf(m, sizeof m, "rh rewatch passou: checkpoint aos 1600 s (60%%): ponto do arquivo %.0f", rgPontoArquivo());
  CONF(rgPontoArquivo() >= 1599.0 && rgPontoArquivo() <= 1601.0, m);
  rhFechar();
  snprintf(m, sizeof m, "rh rewatch passou: saida aos 1600 s: ponto do arquivo %.0f, parcial %d%% (60)",
           rgPontoArquivo(), parcialRewatch());
  CONF(rgPontoArquivo() >= 1599.0 && rgPontoArquivo() <= 1601.0 && parcialRewatch() == 60, m);
  rewatch_encerrar(ID_COM_LOGO);
  partes_ponto_esquecer(rgAlvo, sessao_usuario(), perfis_ativo());
  debrid_definir_chave_local("torbox", "");
  partes_shot_sem_rede(0);
  partes_lista_limpar(&l);
  stream_definir_lista(NULL, 0);
  catalogo(SINOPSE_CURTA); quadros(4);
}
// H2. O CALLBACK ATRASADO DE A (falha ou prazo) depois da folha B da MESMA
// obra e do MESMO T/E: nenhum efeito (erro, foco, ponto, recuo).
// `retorno` 0 = escolha manual em "Arquivos desta fonte" (S2:E3); 1 = o
// Retomar do arquivo guardado de S2:E2. `prazo` 1 = os 30 s vencem; 0 = falha.
static void rhCallbackObsoleto(int retorno, int prazo, int comFolhaB) {
  Stream fontes[2];
  PartesLista l;
  char m[400], o[64];
  int fase, ag;
  double pos;
  snprintf(o, sizeof o, "rh obsoleto %s %s%s", retorno ? "retorno" : "manual", prazo ? "prazo" : "falha",
           comFolhaB ? "" : " (controle sem folha B)");
  if (player_aberto()) { player_encerrar(); quadros(10); }
  fontesFixture(fontes);
  parteLista(&l);
  catalogo(SINOPSE_CURTA); quadros(4);
  if (!cat_id_stream(0, 2, 2, rgAlvo, sizeof rgAlvo)) rgAlvo[0] = 0;
  partes_shot_sem_rede(1);
  debrid_definir_chave_local("torbox", "nvteste-torbox");
  app_shot_vigiar_partes();
  if (retorno) {
    prog_gravar_local(ID_COM_LOGO, 2, 2, 1320.0, 2640.0, 1);
    rhSemearArquivo(&l, 1320.0);
    sessaoPelaConfirmacao(1, o);
    fase = app_shot_parte_fase(&pos);
    snprintf(m, sizeof m, "%s: o Retomar pede o arquivo guardado (fase %d em %.0f s)", o, fase, pos);
    CONF(player_aberto() && fase == 2 && pos == 1320.0, m);
  } else {
    abrir(0);
    app_shot_abrir_folha();                                    // folha A
    CONF(stream_shot_partes_escolher(0, &l, 2), "rh obsoleto: S2:E3 escolhido na folha A");
    app_shot_consumir_parte(); quadros(2);
    fase = app_shot_parte_fase(NULL);
    snprintf(m, sizeof m, "%s: a escolha da folha A pede o link (fase %d)", o, fase);
    CONF(player_aberto() && fase == 1, m);
  }
  ag = app_shot_aguardando_fonte();
  if (comFolhaB) app_shot_abrir_folha();                     // folha B: a mesma obra, o mesmo T/E
  if (prazo) app_shot_parte_envelhecer(31000u);
  else partes_shot_link("");                                 // A falha agora
  app_shot_vigiar_partes();
  quadros(2);
  if (comFolhaB) {
    snprintf(m, sizeof m, "%s: depois da folha B: erro %d, folha B aberta %d, fase %d, esperando fonte %d->%d, "
             "ponto do arquivo %.0f", o, player_fonte_falhou(), stream_folha_aberta(), app_shot_parte_fase(NULL), ag,
             app_shot_aguardando_fonte(), rgPontoArquivo());
    CONF(player_aberto() && !player_fonte_falhou() && stream_folha_aberta() && app_shot_parte_fase(NULL) == 0 &&
         app_shot_aguardando_fonte() == ag && (!retorno || rgPontoArquivo() == 1320.0), m);
    // A folha B segue valendo: a escolha nela e o link dela entram.
    { int ent = app_shot_parte_entregas();
      CONF(stream_shot_partes_escolher(0, &l, retorno ? 1 : 2), "rh obsoleto: escolha na folha B");
      app_shot_consumir_parte(); quadros(2);
      partes_shot_link("https://nvteste.invalid/s2e3-B.mkv");
      app_shot_vigiar_partes();
      snprintf(m, sizeof m, "%s: o link da escolha da folha B e entregue (%d)", o, app_shot_parte_entregas() - ent);
      CONF(app_shot_parte_entregas() == ent + 1, m); }
  } else if (retorno) {
    snprintf(m, sizeof m, "%s: sem folha B o Retomar recua para a escolha normal (esperando %d, ponto %.0f)", o,
             app_shot_aguardando_fonte(), rgPontoArquivo());
    CONF(player_aberto() && app_shot_aguardando_fonte() == 1 && rgPontoArquivo() < 0.0, m);
  } else {
    snprintf(m, sizeof m, "%s: sem folha B a escolha que nao abriu mostra o erro (%d)", o, player_fonte_falhou());
    CONF(player_aberto() && player_fonte_falhou(), m);
  }
  folhaFechar();
  player_encerrar(); quadros(10);
  app_shot_vigiar_partes();
  partes_ponto_esquecer(rgAlvo, sessao_usuario(), perfis_ativo());
  debrid_definir_chave_local("torbox", "");
  partes_shot_sem_rede(0);
  partes_lista_limpar(&l);
  stream_definir_lista(NULL, 0);
  catalogo(SINOPSE_CURTA); quadros(4);
}
static void rhObsoletos(void) {
  rhCallbackObsoleto(0, 0, 1);
  rhCallbackObsoleto(0, 1, 1);
  rhCallbackObsoleto(1, 0, 1);
  rhCallbackObsoleto(1, 1, 1);
  rhCallbackObsoleto(0, 0, 0);
  rhCallbackObsoleto(1, 0, 0);
}
// H3. A obra da confirmacao fixada NA ABERTURA dela. Pagina do FILME (50%);
// OK em Start over; ENTRE o KEYUP e o quadro (detail_atualizar) o catalogo
// republica: o "show" de mesmo IMDb no slot do filme e o filme realocado.
static void rhShowNoSlotDoFilme(void) {
  item(&itens[0], ID_COM_LOGO, 1, SINOPSE_CURTA);                // o show homonimo no slot do filme
  snprintf(itens[0].tipo, sizeof itens[0].tipo, "show");
  itens[0].temporada = itens[0].episodio = 0;
  item(&itens[1], ID_COM_LOGO, 1, SINOPSE_CURTA);                // o filme, agora no slot 1
  snprintf(itens[1].tipo, sizeof itens[1].tipo, "movie");
  itens[1].temporada = itens[1].episodio = 0;
  item(&itens[2], ID_LISTA, 0, SINOPSE_CURTA);
  cat_definir_tudo(itens, 3, NULL, 0);
}
static void rhSoShow(void) {
  item(&itens[0], ID_COM_LOGO, 1, SINOPSE_CURTA);
  snprintf(itens[0].tipo, sizeof itens[0].tipo, "show");
  itens[0].temporada = itens[0].episodio = 0;
  item(&itens[1], ID_SEM_LOGO, 0, SINOPSE_CURTA);
  item(&itens[2], ID_LISTA, 0, SINOPSE_CURTA);
  cat_definir_tudo(itens, 3, NULL, 0);
}
static int rhConfirmarAntesDoQuadro(void (*republicar)(void), const char *o) {
  char m[200];
  if (player_aberto()) { player_encerrar(); quadros(10); }
  catalogo(SINOPSE_CURTA);
  snprintf(itens[0].tipo, sizeof itens[0].tipo, "movie");
  itens[0].temporada = itens[0].episodio = 0;
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(4);
  abrir(0);
  snprintf(m, sizeof m, "%s: More > Play from the beginning", o);
  CONF(irPara("More options") && (tecla(SDLK_RETURN), quadros(40), maisAte(DMAIS_INICIO)), m);
  tecla(SDLK_RETURN); quadros(6);
  snprintf(m, sizeof m, "%s: a confirmacao abriu (foco em Start over)", o);
  CONF(rewatchui_confirmar_aberta() && rewatchui_confirmar_foco() == RWC_BOTAO_RECOMECAR, m);
  evento(SDL_KEYDOWN, SDLK_RETURN, SDL_SCANCODE_RETURN);
  quadros(1);
  evento(SDL_KEYUP, SDLK_RETURN, SDL_SCANCODE_RETURN);   // o pedido fica para o quadro
  republicar();                                          // ANTES de detail_atualizar
  quadros(1);
  app_shot_rotear_detalhe();
  return player_aberto();
}
static void rhStartOverAntesDoQuadro(void) {
  CatItem ab;
  char m[320];
  int t = -1, e = -1, tem;
  rhConfirmarAntesDoQuadro(rhShowNoSlotDoFilme, "rh start over antes");
  tem = player_ultimo_titulo(&ab, &t, &e);
  snprintf(m, sizeof m, "rh start over antes: show no slot do filme antes do quadro: abriu %s/%s no slot %d T%dE%d, "
           "do inicio %d", tem ? ab.imdb : "-", tem ? ab.tipo : "-", player_indice(), t, e, player_sem_retomada());
  CONF(player_aberto() && tem && !strcmp(ab.imdb, ID_COM_LOGO) && !strcmp(ab.tipo, "movie") &&
       player_indice() == 1 && t <= 0 && e <= 0 && player_sem_retomada(), m);
  if (player_aberto()) { player_encerrar(); quadros(10); }
  rhConfirmarAntesDoQuadro(rhSoShow, "rh start over antes sem filme");
  tem = player_ultimo_titulo(&ab, &t, &e);
  snprintf(m, sizeof m, "rh start over antes sem filme: so o show homonimo: player %d (%s/%s)", player_aberto(),
           tem ? ab.imdb : "-", tem ? ab.tipo : "-");
  CONF(!player_aberto(), m);
  if (player_aberto()) { player_encerrar(); quadros(10); }
  catalogo(SINOPSE_CURTA); quadros(4);
  abrir(0);
}
// H4. O registro do FILME em disco (50%) com o mesmo IMDb em "movie" (dois
// cards), "" e "anime": os cards do filme e o sem tipo recebem; o anime nao,
// nem pela ponte do card sem tipo, nem na reaplicacao.
static void rhEspelhoSemTipo(void) {
  CatItem v[4];
  char m[360];
  int nf = 0, nv = 0, na = 0, pf, pv, pa;
  if (player_aberto()) { player_encerrar(); quadros(10); }
  for (int i = 0; i < 4; i++) {
    item(&v[i], ID_H4, 0, SINOPSE_CURTA);
    v[i].progresso = 0; v[i].restanteMin = 0; v[i].temporada = v[i].episodio = 0;
  }
  snprintf(v[0].tipo, sizeof v[0].tipo, "movie");
  v[1].tipo[0] = 0;                                  // o card sem tipo (a copia legada, #208)
  snprintf(v[2].tipo, sizeof v[2].tipo, "anime");
  snprintf(v[3].tipo, sizeof v[3].tipo, "movie");   // o duplicado do filme
  prog_gravar_local(ID_H4, 0, 0, 1320.0, 2640.0, 1);
  cat_definir_tudo(v, 4, NULL, 0);
  pf = rgProg(ID_H4, "movie", &nf); pv = rgProg(ID_H4, "", &nv); pa = rgProg(ID_H4, "anime", &na);
  snprintf(m, sizeof m, "rh espelho: disco do filme 50%%: filme %d%% (%d cards), sem tipo %d%% (%d), anime %d%% (%d)",
           pf, nf, pv, nv, pa, na);
  CONF(nf == 2 && pf == 50 && nv == 1 && pv == 50 && na == 1 && pa == 0, m);
  // REAPLICACAO: o catalogo republicado com o estado de agora (o card sem
  // tipo ja com 50%): o anime segue fora.
  { CatItem w[4];
    int k = 0;
    for (int i = 0; i < cat_n() && k < 4; i++) { const CatItem *c = cat_item(i); if (c && !strcmp(c->imdb, ID_H4)) w[k++] = *c; }
    cat_definir_tudo(w, k, NULL, 0); }
  pf = rgProg(ID_H4, "movie", &nf); pv = rgProg(ID_H4, "", &nv); pa = rgProg(ID_H4, "anime", &na);
  snprintf(m, sizeof m, "rh espelho reaplicado: filme %d%% (%d), sem tipo %d%% (%d), anime %d%% (%d)", pf, nf, pv, nv,
           pa, na);
  CONF(nf == 2 && pf == 50 && nv == 1 && pv == 50 && na == 1 && pa == 0, m);
  // A SAIDA REAL do filme (o Continuar assistindo republica e reaplica o disco).
  cat_definir_tudo(v, 4, NULL, 0);
  player_abrir(0, NULL);
  sairEm(1500.0);
  pf = rgProg(ID_H4, "movie", &nf); pv = rgProg(ID_H4, "", &nv); pa = rgProg(ID_H4, "anime", &na);
  snprintf(m, sizeof m, "rh espelho saida: filme 56%%: filme %d%% (%d), sem tipo %d%% (%d), anime %d%% (%d)", pf, nf,
           pv, nv, pa, na);
  CONF(nf >= 2 && pf == 56 && na >= 1 && pa == 0, m);
  catalogo(SINOPSE_CURTA); quadros(4);
}
// H5. ADD TO A LIST: pagina anime no slot 0; a copia do Continuar assistindo
// "tt..:2:2" (series, com poster) e a serie canonica (sem poster) noutro slot.
static void rhListaCanonica(int caso) {
  CatItem v[4];
  const CatItem *c;
  char m[320], o[64];
  int k = 0;
  snprintf(o, sizeof o, "rh lista %s", caso == 0 ? "canonica" : caso == 1 ? "sem canonica" : "duplicadas");
  if (player_aberto()) { player_encerrar(); quadros(10); }
  item(&v[k], ID_H5, 0, SINOPSE_CURTA); snprintf(v[k].tipo, sizeof v[k].tipo, "anime"); k++;
  item(&v[k], ID_H5 ":2:2", 0, SINOPSE_CURTA); k++;                 // o CW, com o episodio no id e poster
  if (caso != 1) { item(&v[k], ID_H5, 0, SINOPSE_CURTA); v[k].poster[0] = 0; k++; }   // a canonica, sem poster
  if (caso == 2) { item(&v[k], ID_H5, 0, SINOPSE_CURTA); k++; }    // a canonica duplicada (com poster)
  cat_definir_tudo(v, k, NULL, 0);
  quadros(4);
  abrir(0);
  snprintf(m, sizeof m, "%s: foco no More (pagina anime)", o);
  CONF(irPara("More options"), m);
  tecla(SDLK_RETURN); quadros(40);
  maisPronto();
  snprintf(m, sizeof m, "%s: a linha Add to a list aparece", o);
  CONF(maisTem(DMAIS_LISTA), m);
  if (maisAte(DMAIS_LISTA)) { tecla(SDLK_RETURN); quadros(10); }
  c = ctx_titulo();
  snprintf(m, sizeof m, "%s: a linha age sobre %s/%s (o id do titulo, serie)", o, c ? c->imdb : "-", c ? c->tipo : "-");
  CONF(ctx_aberto() && c && !strcmp(c->imdb, ID_H5) && !strcmp(c->tipo, "series"), m);
  for (int i = 0; i < 4 && ctx_aberto(); i++) { tecla(SDLK_ESCAPE); quadros(10); }
  maisFechar();
  catalogoOrdem(SINOPSE_CURTA, 0); quadros(4);
  abrir(0);
}
static void rodadaH(void) {
  rhStartOverArquivo();
  rhObsoletos();
  rhStartOverAntesDoQuadro();
  rhEspelhoSemTipo();
  rhListaCanonica(0);
  rhListaCanonica(1);
  rhListaCanonica(2);
}
// RODADA I (Devin em 24ee0da4): tres rotas do Start over e da reassistida.
// I1. O GUARDA DO START OVER E O PONTO EFETIVO DO RETOMAR: registro local de
//     20% (528 s), o remoto MAIS NOVO em 60% (o catalogo ja o preferiu). O
//     Retomar oferece 60% (os segundos locais nao batem: o criterio de Android e
//     da preparacao da TV); o Start over guarda 60% e o checkpoint/saida aos 35%
//     nao gravam nada; o Retomar do MESMO episodio segue em 60%. Passou de 60%,
//     vale a real. Local que bate com o catalogo: o guarda usa os segundos dele.
static long long riRemotoMs;
static int riSessao(int via, const char *o) {
  char m[200];
  catalogo(SINOPSE_CURTA);
  itens[0].progresso = 60; itens[0].restanteMin = 18; itens[0].retomadoMs = riRemotoMs;
  cat_definir_tudo(itens, 3, NULL, 0);
  quadros(4);
  abrir(0);
  snprintf(m, sizeof m, "%s: foco no More", o);
  CONF(irPara("More options"), m);
  tecla(SDLK_RETURN); quadros(40);
  snprintf(m, sizeof m, "%s: More > Play from the beginning", o);
  CONF(maisAte(DMAIS_INICIO), m);
  tecla(SDLK_RETURN); quadros(6);
  if (via == 1) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  quadros(1);
  app_shot_rotear_detalhe();
  return player_aberto();
}
// O progresso do TITULO (id + tipo), nao do slot: a saida republica o
// Continuar assistindo e a copia "<id>:2:2" pode tomar o slot 0.
static int riProgresso(void) { return progressoDe(ID_COM_LOGO, "series"); }
static void riRemotoMaisNovo(void) {
  char chave[48], m[320];
  double pos = -1, dur = -1;
  int t = -1, e = -1, g;
  int cw = ajustes_cw_concluido();
  if (player_aberto()) { player_encerrar(); quadros(10); }
  prog_chave(chave, sizeof chave, ID_COM_LOGO, 2, 2);
  prog_remover(chave);
  prog_gravar_local(ID_COM_LOGO, 2, 2, 528.0, 2640.0, 1);   // 20% neste aparelho, antes
  riRemotoMs = prog_agora_ms() + 3600000LL;                 // 60% em outro aparelho, depois
  // 0. O Retomar efetivo.
  CONF(riSessao(1, "ri remoto resume") && !player_sem_retomada(), "ri remoto resume: Resume abre");
  snprintf(m, sizeof m, "ri remoto resume: catalogo %d%% (60, o remoto mais novo), Retomar %d%% (60), registro local %.0f s (528)",
           riProgresso(), player_shot_retomada_pct(), pontoS2E2());
  CONF(riProgresso() == 60 && player_shot_retomada_pct() == 60 && pontoS2E2() == 528.0, m);
  snprintf(m, sizeof m, "ri remoto criterio: segundos locais 528 s contra 60%% -> %.0f (0); 1584 s -> %.0f (1584)",
           player_regra_retomada_inicial(528.0, 2640.0, 60, cw), player_regra_retomada_inicial(1584.0, 2640.0, 60, cw));
  CONF(player_regra_retomada_inicial(528.0, 2640.0, 60, cw) == 0.0 &&
       player_regra_retomada_inicial(1584.0, 2640.0, 60, cw) == 1584.0, m);
  player_encerrar(); quadros(10);
  // 1. Start over: o guarda e 60% (catalogo), nao os 20% locais.
  CONF(riSessao(0, "ri remoto start over") && player_sem_retomada(), "ri remoto start over: abre do inicio");
  g = player_shot_recomeco(&pos, &dur);
  snprintf(m, sizeof m, "ri remoto start over: guarda %.2f (0.60, o ponto do Retomar), segundos %.0f/%.0f (0/0: nao os 528 s locais)",
           player_shot_recomeco_frac(), pos, dur);
  CONF(g && player_shot_recomeco_frac() == 0.6 && pos == 0.0 && dur == 0.0 && player_recomeco_ativo(), m);
  tocouAte(924.0);   // 35%
  player_shot_checkpoint();
  snprintf(m, sizeof m, "ri remoto checkpoint: aos 924 s (35%%) nada grava: registro %.0f s (528), catalogo %d%% (60), guarda %d",
           pontoS2E2(), riProgresso(), player_recomeco_ativo());
  CONF(pontoS2E2() == 528.0 && riProgresso() == 60 && player_recomeco_ativo(), m);
  sairEm(924.0);
  snprintf(m, sizeof m, "ri remoto saida: saiu aos 924 s (35%%): registro %.0f s (528), catalogo %d%% (60)", pontoS2E2(), riProgresso());
  CONF(pontoS2E2() == 528.0 && riProgresso() == 60, m);
  // 2. O Retomar do MESMO episodio segue nos 60%.
  CONF(riSessao(1, "ri remoto retomar") && !player_sem_retomada(), "ri remoto retomar: Resume abre");
  player_episodio_atual(&t, &e);
  snprintf(m, sizeof m, "ri remoto retomar: S2:E2 (T%dE%d) retoma em %d%% (60), nunca 35%%", t, e, player_shot_retomada_pct());
  CONF(t == 2 && e == 2 && player_shot_retomada_pct() == 60, m);
  player_encerrar(); quadros(10);
  // 3. Continuidade: Start over e saida aos 1700 s (64%, acima de 60%): a real vale.
  CONF(riSessao(0, "ri remoto passou") && player_shot_recomeco_frac() == 0.6, "ri remoto passou: Start over com o guarda de 60%");
  sairEm(1700.0);
  snprintf(m, sizeof m, "ri remoto passou: saida aos 1700 s (64%%) grava a real (%.0f s)", pontoS2E2());
  CONF(pontoS2E2() >= 1699.0 && pontoS2E2() <= 1701.0, m);
  // 4. Registro local que BATE com o catalogo (1584 s = 60%): os segundos dele.
  prog_gravar_local(ID_COM_LOGO, 2, 2, 1584.0, 2640.0, 1);
  CONF(riSessao(0, "ri remoto bate") && player_shot_recomeco(&pos, &dur) && pos == 1584.0 && dur == 2640.0,
       "ri remoto bate: local 1584 s = 60% do catalogo: o guarda usa os segundos locais (como o Retomar)");
  player_encerrar(); quadros(10);
  prog_remover(chave);
  catalogo(SINOPSE_CURTA); quadros(4);
}
// I2. ARQUIVO TORBOX -> TROCAR FONTE -> SAIR CEDO -> RETOMAR NO ARQUIVO: com o
//     Start over antes do ponto antigo, a troca manual de fonte nao esquece o
//     ponto do arquivo. Passou do ponto antigo (na outra fonte ou no proprio
//     arquivo), a limpeza de sempre: o ponto velho sai.
//     PELO TITULO DE ID DO IMDb da fixture (tt9900003, slot 2): a troca fecha e
//     reabre o player e o Continuar assistindo republica a copia "<id>:2:2" no
//     meio. Com o id do IMDb ela tem a MESMA chave de progresso e o MESMO alvo
//     de arquivo do titulo (como em producao); o id "nvteste-..." da fixture,
//     sem IMDb, seria lido como namespace ("nvteste-mobland:2", idbase.h) e a
//     copia cairia em outra chave — artefato da fixture, nao do app.
#define RI_IDX 2
static double riPonto(void) {
  ProgRegistro r;
  char chave[48];
  prog_chave(chave, sizeof chave, ID_LISTA, 2, 2);
  return prog_por_chave(chave, &r) ? r.posSeg : -1.0;
}
static int riConfirmar(int via, const char *o) {
  char m[200];
  catalogo(SINOPSE_CURTA);
  quadros(4);
  abrir(RI_IDX);
  snprintf(m, sizeof m, "%s: foco no More", o);
  CONF(irPara("More options"), m);
  tecla(SDLK_RETURN); quadros(40);
  snprintf(m, sizeof m, "%s: More > Play from the beginning", o);
  CONF(maisAte(DMAIS_INICIO), m);
  tecla(SDLK_RETURN); quadros(6);
  if (via == 1) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  quadros(1);
  app_shot_rotear_detalhe();
  return player_aberto();
}
static void riArquivoAberto(PartesLista *l, const char *o) {
  char m[200];
  stream_definir_atual(0);
  app_shot_escolher_parte(0, l, 1);
  quadros(2);
  partes_shot_link("https://nvteste.invalid/s2e2-arquivo.mkv");
  app_shot_vigiar_partes();
  snprintf(m, sizeof m, "%s: o arquivo TorBox de S2:E2 abre sob o guarda (fase %d)", o, app_shot_parte_fase(NULL));
  CONF(player_aberto() && player_sem_retomada() && player_recomeco_ativo() && app_shot_parte_fase(NULL) != 0, m);
}
static void riTrocaFonteArquivo(void) {
  Stream fontes[2];
  PartesLista l;
  char m[360], chave[48];
  double pos;
  int fase;
  if (player_aberto()) { player_encerrar(); quadros(10); }
  fontesFixture(fontes);
  parteLista(&l);
  catalogo(SINOPSE_CURTA); quadros(4);
  prog_chave(chave, sizeof chave, ID_LISTA, 2, 2);
  if (!cat_id_stream(RI_IDX, 2, 2, rgAlvo, sizeof rgAlvo)) rgAlvo[0] = 0;
  snprintf(m, sizeof m, "ri troca: o alvo do arquivo de S2:E2 (%s)", rgAlvo);
  CONF(!strcmp(rgAlvo, ID_LISTA ":2:2"), m);
  { char a[48], b[48];
    prog_chave(a, sizeof a, ID_LISTA ":2:2", 2, 2); prog_chave(b, sizeof b, ID_LISTA, 2, 2);
    snprintf(m, sizeof m, "ri troca: a copia do Continuar assistindo tem a chave do titulo (%s = %s)", a, b);
    CONF(!strcmp(a, b), m); }
  // ESTADO DE RODADAS ANTERIORES: o Mark de c4 (alvoDoGesto) deixou S2:E2 de
  // tt9900003 visto, e episodio visto nao tem "Play from the beginning" no
  // More. A rodada comeca dele em andamento (so o estado local, sem envio).
  vistoep_definir(ID_LISTA, 2, 2, 0);
  CONF(vistoep_estado(ID_LISTA, 2, 2) != 1, "ri troca: S2:E2 de tt9900003 em andamento (nao visto)");
  partes_shot_sem_rede(1);
  debrid_definir_chave_local("torbox", "nvteste-torbox");
  app_shot_vigiar_partes();
  // 1. Progresso e arquivo em 1320 s; Start over; o arquivo escolhido a mao.
  prog_gravar_local(ID_LISTA, 2, 2, 1320.0, 2640.0, 1);
  rhSemearArquivo(&l, 1320.0);
  CONF(riConfirmar(0, "ri troca") && player_sem_retomada() && player_recomeco_ativo(),
       "ri troca: Start over de S2:E2 (guarda armado)");
  riArquivoAberto(&l, "ri troca");
  rgTocarArquivo("https://nvteste.invalid/s2e2-arquivo.mkv", 300.0);
  snprintf(m, sizeof m, "ri troca: arquivo tocando aos 300 s: ponto do arquivo %.0f (1320)", rgPontoArquivo());
  CONF(rhArquivoE(&l) && rgPontoArquivo() == 1320.0, m);
  // A TROCA DE FONTE pela folha (manual).
  app_shot_escolher_fonte(1);
  quadros(2);
  snprintf(m, sizeof m, "ri troca: trocou de fonte: player %d, do inicio %d, guarda %d, ponto do arquivo %.0f (1320)",
           player_aberto(), player_sem_retomada(), player_recomeco_ativo(), rgPontoArquivo());
  CONF(player_aberto() && player_sem_retomada() && player_recomeco_ativo() && rhArquivoE(&l) && rgPontoArquivo() == 1320.0, m);
  rhOutraFonte(600.0);
  rhFechar();
  snprintf(m, sizeof m, "ri troca: saiu cedo (600 s) na outra fonte: progresso %.0f (1320), arquivo %.0f (1320)", riPonto(),
           rgPontoArquivo());
  CONF(riPonto() == 1320.0 && rhArquivoE(&l) && rgPontoArquivo() == 1320.0, m);
  CONF(riConfirmar(1, "ri troca retomar") && !player_sem_retomada(), "ri troca retomar: Resume abre");
  fase = app_shot_parte_fase(&pos);
  snprintf(m, sizeof m, "ri troca retomar: o Retomar reabre o arquivo ORIGINAL (fase %d) em %.0f s (1320)", fase, pos);
  CONF(fase == 2 && pos == 1320.0 && rhArquivoE(&l), m);
  rhFechar();
  // 2. LIMPEZA pela outra fonte: arquivo, troca, a outra fonte passa do ponto
  //    antigo (1600 s, 61%) e sai: o ponto velho do arquivo sai.
  CONF(riConfirmar(0, "ri troca passou") && player_recomeco_ativo() && rgPontoArquivo() == 1320.0,
       "ri troca passou: Start over de novo (arquivo em 1320)");
  riArquivoAberto(&l, "ri troca passou");
  rgTocarArquivo("https://nvteste.invalid/s2e2-arquivo.mkv", 300.0);
  app_shot_escolher_fonte(1);
  quadros(2);
  CONF(player_aberto() && rgPontoArquivo() == 1320.0, "ri troca passou: depois da troca o ponto do arquivo ainda fica (guarda)");
  rhOutraFonte(1600.0);
  rhFechar();
  snprintf(m, sizeof m, "ri troca passou: saiu aos 1600 s na outra fonte: progresso %.0f, ponto do arquivo %.0f (sai)",
           riPonto(), rgPontoArquivo());
  CONF(riPonto() >= 1599.0 && riPonto() <= 1601.0 && rgPontoArquivo() < 0.0, m);
  CONF(riConfirmar(1, "ri troca passou retomar"), "ri troca passou retomar: Resume abre");
  fase = app_shot_parte_fase(&pos);
  snprintf(m, sizeof m, "ri troca passou retomar: sem arquivo velho (fase %d); retomada %d%% (60-61)", fase,
           player_shot_retomada_pct());
  CONF(fase != 2 && player_shot_retomada_pct() >= 60 && player_shot_retomada_pct() <= 61, m);
  rhFechar();
  // 3. LIMPEZA pelo proprio arquivo: passou do ponto antigo NO ARQUIVO (1600 s)
  //    e trocou: sem guarda, a troca esquece o ponto como sempre.
  prog_gravar_local(ID_LISTA, 2, 2, 1320.0, 2640.0, 1);
  rhSemearArquivo(&l, 1320.0);
  CONF(riConfirmar(0, "ri troca no arquivo") && player_recomeco_ativo(), "ri troca no arquivo: Start over (arquivo em 1320)");
  riArquivoAberto(&l, "ri troca no arquivo");
  rgTocarArquivo("https://nvteste.invalid/s2e2-arquivo.mkv", 1600.0);
  app_shot_escolher_fonte(1);
  quadros(2);
  snprintf(m, sizeof m, "ri troca no arquivo: passou no arquivo (1600 s) e trocou: guarda %d (0), ponto do arquivo %.0f (sai)",
           player_recomeco_ativo(), rgPontoArquivo());
  CONF(!player_recomeco_ativo() && rgPontoArquivo() < 0.0, m);
  rhFechar();
  partes_ponto_esquecer(rgAlvo, sessao_usuario(), perfis_ativo());
  debrid_definir_chave_local("torbox", "");
  partes_shot_sem_rede(0);
  partes_lista_limpar(&l);
  stream_definir_lista(NULL, 0);
  prog_remover(chave);
  catalogo(SINOPSE_CURTA); quadros(4);
}
// I3. O CIRCULAR DE ASSISTIDO NA REASSISTIDA (despacho real de teclas): S2:E2
//     ja visto, reassistida ativa nele. A etiqueta diz "Mark as rewatched" e o
//     OK registra a revista (rewatch_vezes +1) sem desmarcar o historico
//     original — o mesmo que a linha do menu de episodios faz.
static void riReassistidaCircular(void) {
  char et[128], m[320];
  int antes, depois, t = -1, e = -1;
  CatEp eps[3];
  if (player_aberto()) { player_encerrar(); quadros(10); }
  catalogo(SINOPSE_CURTA);
  itens[2].progresso = 0; itens[2].restanteMin = 0;
  cat_definir_tudo(itens, 3, NULL, 0);
  memset(eps, 0, sizeof eps);
  for (int i = 0; i < 3; i++) { eps[i].temporada = 2; eps[i].episodio = i + 1; snprintf(eps[i].nome, sizeof eps[i].nome, "E%d", i + 1); }
  abrir(2);
  cat_definir_episodios(detail_indice(), eps, 3);
  if (vistoep_estado(ID_LISTA, 2, 2) != 1) episodios_marcar_episodio_id(ID_LISTA, "series", 2, 2, 1);
  rewatch_iniciar(ID_LISTA, RW_ORIGEM_TITULO);
  rewatch_parcial(ID_LISTA, 2, 2, 40);
  quadros(6);
  antes = rewatch_vezes(ID_LISTA, 2, 2);
  CONF(vistoep_estado(ID_LISTA, 2, 2) == 1 && rewatch_ativa(ID_LISTA), "ri reassistida: S2:E2 visto e a reassistida ativa");
  CONF(irPara("Mark as watched"), "ri reassistida: foco no circular de assistido");
  detail_shot_etiqueta_assistido(et, sizeof et);
  snprintf(m, sizeof m, "ri reassistida: a etiqueta do circular e \"%s\" (\"%s\", nao \"%s\")", et, i18n("Marcar como revisto"),
           i18n("Desmarcar este epis\xc3\xb3" "dio"));
  CONF(!strcmp(et, i18n("Marcar como revisto")), m);
  salvarEvidencia = 1; salvar("ri-reassistida-circular", 0); salvarEvidencia = 0;
  confFoco("Mark as watched", "ri reassistida: a captura nao moveu o foco");
  tecla(SDLK_RETURN); quadros(6);
  depois = rewatch_vezes(ID_LISTA, 2, 2);
  // rewatch_vezes = 1 (a vez original) + revistas; 0 = nenhuma revista ainda.
  snprintf(m, sizeof m, "ri reassistida: OK registra UMA revista (vezes %d -> %d) e S2:E2 segue visto (%d)", antes, depois,
           vistoep_estado(ID_LISTA, 2, 2));
  CONF(depois == (antes > 0 ? antes + 1 : 2) && vistoep_estado(ID_LISTA, 2, 2) == 1, m);
  player_episodio_atual(&t, &e);
  CONF(!player_aberto(), "ri reassistida: o circular nao abre o player");
  rewatch_encerrar(ID_LISTA);
  quadros(6);
  detail_shot_etiqueta_assistido(et, sizeof et);
  snprintf(m, sizeof m, "ri reassistida: fora da reassistida a etiqueta volta (\"%s\")", et);
  CONF(strcmp(et, i18n("Marcar como revisto")) != 0, m);
  catalogo(SINOPSE_CURTA); quadros(4);
}
static void rodadaI(void) {
  riRemotoMaisNovo();
  riTrocaFonteArquivo();
  riReassistidaCircular();
}
static void revisaoC4(void) {
  okCanceladoCamadas();
  alvoDoGesto();
  escolhaNativa();
  cliqueNaAbertura();
  inicioEspeciaisERewatch();
  modaisPerdaDeFoco();
  inicioFonteManual();
  inicioRodadaC();
  inicioRodadaD();
  rodadaE();
  rodadaF();
  rodadaG();
  rodadaH();
  rodadaI();
}

static void trailerCheio(void) {
  VideoSimulacao v;
  char m[160];
  abrir(0);
  memset(&v, 0, sizeof v);
  v.pronto = 1; v.aceita = 1; v.tocando = 1; v.pos = 48.0; v.duracao = 144.0; v.bufferFim = 144.0;
  v.buscaMove = 1;   // video_buscar move a posicao simulada
  video_simular(&v);
  // A fonte: a resposta do IMDb (sem rede) e o trailer falso do teste no lugar
  // do player de video; quem escolhe a fonte e abre e a pagina (Trailer no hero).
  trailerimdb_shot_definir(ID_COM_LOGO, "Official Series Trailer", "https://nvteste.invalid/trailer.mp4", 1080);
  trailer_teste_falso(1);
  CONF(irPara("Trailer"), "trailer: foco no Trailer do hero");
  tecla(SDLK_RETURN);
  quadros(4);
  CONF(trailer_cheia(), "trailer: OK no Trailer do hero abre em tela cheia");
  tecla(SDLK_RIGHT);
  snprintf(m, sizeof m, "trailer: DIR busca +10 s (0:48 -> %.0f s)", trailer_posicao());
  CONF(trailer_posicao() == 58.0, m);
  tecla(SDLK_LEFT);
  snprintf(m, sizeof m, "trailer: ESQ busca -10 s (-> %.0f s)", trailer_posicao());
  CONF(trailer_posicao() == 48.0, m);
  tecla(SDLK_RETURN);
  CONF(trailer_pausado() && trailer_osd_visivel(), "trailer: OK pausa e mostra a moldura");
  tecla(SDLK_RETURN);
  CONF(!trailer_pausado() && trailer_osd_visivel(), "trailer: OK continua; a moldura fica 3 s");
  salvar("trailer-tela-cheia", 1);
  tecla(SDLK_ESCAPE);
  CONF(!trailer_cheia(), "trailer: Voltar fecha o trailer");
  quadros(10);
  confFoco("Trailer", "trailer: Voltar devolve o foco ao Trailer");
  trailer_teste_falso(-1);
  video_simular(NULL);
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  const char *assets = getenv("FLUXO02_LOTE1_ASSETS");
  SDL_Window *w;
  SDL_GLContext gl;
  pasta = argc > 1 ? argv[1] : ".";
  if (!dir || !dir[0] || !assets || !assets[0]) return 2;
  snprintf(dirAssets, sizeof dirAssets, "%s", assets);
  snprintf(arteArq, sizeof arteArq, "%s/MOBLD_US_S02_THM_16x9_1920x1080_NoLogo_NB.jpg", dirAssets);
  snprintf(logoArq, sizeof logoArq, "%s/MobLand_wordmark.png", dirAssets);
  setenv("TZ", "UTC", 1);
  tzset();
  dados_iniciar(dir);
  { char caminho[700];
    FILE *f;
    snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir);
    f = fopen(caminho, "w");
    assert(f);
    // en (o locale do CAPTURE-MAP); trailer do destaque e automatico desligados
    // (V_LIGA: 1 = Desligado), para nada tocar sozinho por cima do hero; escala
    // de texto 100% (indice 2): a prancha mede em 1080 a 100%, e o de fabrica
    // e 85% (tests/fluxo02_lote1.c cobre a coluna de 85% a 130%). A versao 1
    // marca a escolha como explicita (sem ela, ajustes.c migra 2 para 85%).
    fprintf(f, "idioma 1\ntrailerHero 1\ntrailerAuto 1\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n");
    fclose(f);
    snprintf(caminho, sizeof caminho, "%s/nuvio-backend.txt", dir);
    f = fopen(caminho, "w");
    assert(f);
    fprintf(f, "https://nvteste.invalid\n");
    fclose(f); }
  ajustes_dir(dir);
  CONF(ajustes_escala_texto() == 1.0f, "escala de texto 100% (perfil sintetico)");
  ajustes_acento_entrada(1);
  trakt_definir("nvteste-token", "nvteste-cliente");
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#if defined(__APPLE__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  w = SDL_CreateWindow("fluxo02-lote1-shot", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w);
  gl = SDL_GL_CreateContext(w);
  assert(gl);
  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(96);
  { char cache[800];
    snprintf(cache, sizeof cache, "%s/cache", dir);
    tex_cache_dir(cache); }
  { char ic[4096];
    const char *arte = realpath("deploy/app/art", ic) ? ic : "deploy/app/art";
    gfx_icones_dir(arte);
    logoapp_iniciar(arte); }
  { SDL_Surface *a = IMG_Load(arteArq);
    if (!a) { printf("  FALHA: nao abriu %s\n", arteArq); return 1; }
    arteVideo = SDL_ConvertSurfaceFormat(a, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(a);
    assert(arteVideo && arteVideo->w == 1920 && arteVideo->h == 1080); }
  app_shot_sessao_pronta();   // pre-condicao: logado, perfil escolhido, Home pronta (ilha real)
  ponteiro_teste_janela(1920, 1080);   // a janela escondida e 64x64: o ponteiro mede em 1080p
  ponteiro_teste_toque(1);
  SDL_Delay(2);   // OK com timestamp 0 conta como "nao descido"
  catalogo(SINOPSE_CURTA);

  heroEstados();
  overlayEstados();
  semLogo();
  trailerCheio();
  revisaoC4();
  printf("fluxo02_lote1_shot: %s\n", falhas ? "FALHOU" : "ok");
  detail_fechar_seco();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(w);
  return falhas ? 1 : 0;
}
