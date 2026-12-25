// FLUXO 02 · LOTE 1 (hero [spec] + More + overlays): comportamento, sem janela.
//
// Linkado com o app inteiro (src/*.c menos main.c, o mesmo build de
// tests/farol_shot.sh), chama as FUNCOES DE PRODUCAO de teclado:
//   - det_mover: a linha do hero e os paineis nao circulam (sem wrap);
//   - det_ok_soltar: OK longo (NV_HOLD_MS = 700) so vale no primario, e abre
//     Fontes; nas outras acoes o OK longo nao faz nada;
//   - det_trailer_busca: ESQ/DIR andam 10 s e param em 0 e na duracao;
//   - detmais: ordem das linhas da prancha, molas k22/k26, foco na 1a linha,
//     Cima/Baixo sem wrap, OK so no KEYUP de um OK descido ali, Voltar fecha;
//   - a reacao de hoje (BExHu): foco em Loved, ESQ/DIR sem wrap, KEYUP sem
//     armar nao grava, OK grava a nota e fecha, Voltar fecha sem gravar;
//   - a confirmacao de Start over (vcR3S): foco em Start over, sem wrap, OK
//     escolhe uma vez, Voltar cancela;
//   - o trailer em tela cheia (ZnzeM): OK pausa e mostra a moldura, OK de
//     novo continua, ESQ/DIR sao consumidas, Voltar fecha.
// O que so existe com uma pagina aberta (Cima -> ilha do relogio, OK longo no
// primario -> Fontes, linhas do More no hero [spec]) e conferido na fonte de
// detail.c: o desenho dessas decisoes ja esta nos PNGs do harness.
//
//   bash tests/fluxo02_lote1.sh
#include "detrotulo.h"
#include "detmais.h"
#include "dethero.h"
#include "movfoco.h"
#include "gfx.h"
#include "rewatchui.h"
#include "trailer.h"
#include "reacao.h"
#include "tpkteclas.h"
#include "okgesto.h"
#include "layout.h"
#include "ajustes.h"
#include "dados.h"
#include "idioma.h"
#include <SDL2/SDL.h>
#include "rewatch.h"
#include "catalogo.h"
#include "detail.h"
#include "episodios.h"
#include "vistoep.h"
#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
#define CONF(c, o) do { if (c) printf("  ok: %s\n", o); else { printf("  FALHA: %s\n", o); falhas++; } } while (0)

static SDL_Event tecla(int tipo, SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo;
  e.key.keysym.sym = k;
  return e;
}
static int mais(int tipo, SDL_Keycode k) { SDL_Event e = tecla(tipo, k); return detmais_evento(&e); }
static int nota(int tipo, SDL_Keycode k) { SDL_Event e = tecla(tipo, k); return dethero_nota_evento(&e); }
static void conf(int tipo, SDL_Keycode k) { SDL_Event e = tecla(tipo, k); rewatchui_confirmar_evento(&e); }
static int trailer(SDL_Keycode k) { SDL_Event e = tecla(SDL_KEYDOWN, k); return trailer_evento(&e); }

static void puras(void) {
  printf("detrotulo.h\n");
  CONF(det_mover(0, 6, -1) == 0, "ESQ no primeiro fica no primeiro (sem wrap)");
  CONF(det_mover(5, 6, 1) == 5, "DIR no ultimo fica no ultimo (sem wrap)");
  CONF(det_mover(2, 6, 1) == 3 && det_mover(2, 6, -1) == 1, "DIR/ESQ andam um");
  CONF(det_mover(0, 0, 1) == 0, "linha vazia nao anda");
  CONF(NV_HOLD_MS == 700, "NV_HOLD_MS = 700 ms");
  CONF(det_ok_soltar(1, NV_HOLD_MS - 1, NV_HOLD_MS) == DET_OK_AGIR, "primario: OK curto age");
  CONF(det_ok_soltar(1, NV_HOLD_MS, NV_HOLD_MS) == DET_OK_FONTES, "primario: OK de 700 ms abre Fontes");
  CONF(det_ok_soltar(0, NV_HOLD_MS, NV_HOLD_MS) == DET_OK_NADA, "outra acao: OK longo nao faz nada");
  CONF(det_ok_soltar(0, 120, NV_HOLD_MS) == DET_OK_AGIR, "outra acao: OK curto age");
  CONF(det_trailer_busca(48.0, 144.0, 1, 10.0) == 58.0, "DIR busca +10 s");
  CONF(det_trailer_busca(48.0, 144.0, -1, 10.0) == 38.0, "ESQ busca -10 s");
  CONF(det_trailer_busca(4.0, 144.0, -1, 10.0) == 0.0, "ESQ para em 0:00");
  CONF(det_trailer_busca(140.0, 144.0, 1, 10.0) == 144.0, "DIR para no fim");
  CONF(det_trailer_busca(30.0, 0.0, 1, 10.0) == 30.0, "sem duracao nao busca");
}

static void ilhaMais(void) {
  int disp[DMAIS_N], i;
  printf("detmais (YZKiZ, F77sU)\n");
  CONF(DMAIS_FONTES == 0 && DMAIS_LISTA == 1 && DMAIS_INICIO == 2 && DMAIS_REWATCH == 3 &&
       DMAIS_VISTO == 5 && DMAIS_SINOPSE == 7 && DMAIS_EXPLORAR == 8 && DMAIS_RECOMENDAR == 9 &&
       DMAIS_ARTE == 10 && DMAIS_ESTILO == 11, "ordem das linhas = prancha");
  CONF(DMAIS_MOLA_SUPERFICIE == 22.0f && DMAIS_MOLA_CONTEUDO == 26.0f, "molas k22 (superficie) e k26 (conteudo)");
  memset(disp, 0, sizeof disp);
  detmais_abrir(disp);
  CONF(!detmais_aberto(), "sem linha disponivel nao abre");
  for (i = 0; i <= DMAIS_ESTILO; i++) disp[i] = 1;
  disp[DMAIS_REWATCH_FIM] = disp[DMAIS_VISTO_SAI] = 0;
  detmais_abrir(disp);
  CONF(detmais_aberto() && detmais_n() == 10, "10 linhas (Rewatch e Mark as watched, sem os pares)");
  // F77sU: nascendo, nenhuma linha visivel aceita Baixo nem OK.
  for (i = 0; i < 3; i++) detmais_avancar(1.0f / 60.0f);
  CONF(!detmais_pronto(), "nascendo: a ilha ainda nao esta pronta");
  mais(SDL_KEYDOWN, SDLK_DOWN);
  CONF(detmais_foco() == 0, "nascendo: Baixo nao anda");
  CONF(mais(SDL_KEYDOWN, SDLK_RETURN) == -1 && mais(SDL_KEYUP, SDLK_RETURN) == -1 && detmais_aberto(),
       "nascendo: OK nao escolhe linha invisivel");
  // O QUADRO EM QUE A SUPERFICIE PASSA DE 0,96: as linhas ainda estao em 0.
  for (i = 0; i < 400 && detmais_visivel() <= .96f; i++) detmais_avancar(1.0f / 60.0f);
  CONF(detmais_visivel() > .96f && !detmais_pronto(), "superficie assentou, linhas ainda invisiveis: nao pronta");
  CONF(mais(SDL_KEYDOWN, SDLK_RETURN) == -1 && mais(SDL_KEYUP, SDLK_RETURN) == -1 && detmais_aberto(),
       "nesse quadro o OK ainda nao escolhe");
  for (i = 0; i < 90; i++) detmais_avancar(1.0f / 60.0f);
  CONF(detmais_pronto(), "assentada: pronta");
  CONF(detmais_acao(detmais_foco()) == DMAIS_FONTES, "foco na 1a linha: Sources");
  mais(SDL_KEYDOWN, SDLK_UP);
  CONF(detmais_foco() == 0, "Cima na 1a linha fica (sem wrap)");
  for (i = 0; i < 15; i++) mais(SDL_KEYDOWN, SDLK_DOWN);
  CONF(detmais_foco() == 9 && detmais_acao(9) == DMAIS_ESTILO, "Baixo para na ultima (sem wrap)");
  CONF(mais(SDL_KEYUP, SDLK_RETURN) == -1 && detmais_aberto(), "KEYUP sem OK descido ali nao escolhe");
  mais(SDL_KEYDOWN, SDLK_UP); mais(SDL_KEYDOWN, SDLK_UP); mais(SDL_KEYDOWN, SDLK_UP); mais(SDL_KEYDOWN, SDLK_UP);
  CONF(detmais_acao(detmais_foco()) == DMAIS_SINOPSE, "4x Cima chega em Read synopsis");
  CONF(mais(SDL_KEYDOWN, SDLK_RETURN) == -1, "OK descido ainda nao age");
  CONF(mais(SDL_KEYUP, SDLK_RETURN) == DMAIS_SINOPSE && !detmais_aberto(), "OK solto escolhe e fecha");
  disp[DMAIS_REWATCH] = 0; disp[DMAIS_REWATCH_FIM] = 1;
  disp[DMAIS_VISTO] = 0; disp[DMAIS_VISTO_SAI] = 1;
  detmais_abrir(disp);
  for (i = 0; i < 90; i++) detmais_avancar(1.0f / 60.0f);
  CONF(detmais_acao(3) == DMAIS_REWATCH_FIM && detmais_acao(4) == DMAIS_VISTO_SAI,
       "End rewatch e Unmark no lugar dos pares");
  // MENU NATIVO DO macOS (NV_DESKTOP_UI): nao ha ilha animada; a escolha vale
  // na hora, sem esperar o fade (detmais_escolha_nativa + o par de OK).
  detmais_zerar();
  detmais_abrir(disp);
  CONF(!detmais_pronto(), "nativo: recem-aberta, a ilha animada nao estaria pronta");
  { int esperada = detmais_acao(5);
    detmais_escolha_nativa(5);
    CONF(!detmais_aberto() && detmais_pediu_nativa() == esperada,
         "nativo: a escolha do macOS sai direto como acao (sem fade, sem Return sintetico)");
    CONF(detmais_pediu_nativa() == -1, "nativo: a acao sai uma vez so"); }
  detmais_abrir(disp);
  for (i = 0; i < 90; i++) detmais_avancar(1.0f / 60.0f);
  mais(SDL_KEYDOWN, SDLK_ESCAPE);
  CONF(!detmais_aberto(), "Voltar fecha");
  detmais_zerar();
}

static void reacaoHoje(void) {
  const char *chave = "tt9900001:2:2";
  GfxRect anc = { 627, 797, 64, 64 };
  int i;
  printf("reacao de hoje (BExHu)\n");
  reacao_nota_definir(chave, 0);
  dethero_nota_abrir(chave, "tt9900001", anc);
  CONF(dethero_nota_aberta() && dethero_nota_foco() == DETHERO_NOTA_AMEI, "abre com foco em Loved");
  nota(SDL_KEYDOWN, SDLK_LEFT);
  CONF(dethero_nota_foco() == DETHERO_NOTA_AMEI, "ESQ em Loved fica (sem wrap)");
  for (i = 0; i < 6; i++) nota(SDL_KEYDOWN, SDLK_RIGHT);
  CONF(dethero_nota_foco() == DETHERO_NOTA_SINO, "DIR para no sino (sem wrap)");
  nota(SDL_KEYDOWN, SDLK_LEFT); nota(SDL_KEYDOWN, SDLK_LEFT);
  CONF(dethero_nota_foco() == DETHERO_NOTA_CURTI, "ESQ volta a Liked");
  CONF(nota(SDL_KEYUP, SDLK_RETURN) == 0 && dethero_nota_aberta() && reacao_nota(chave) == 0,
       "KEYUP do OK que abriu nao grava");
  nota(SDL_KEYDOWN, SDLK_ESCAPE);
  CONF(!dethero_nota_aberta() && reacao_nota(chave) == 0, "Voltar fecha sem gravar");
  dethero_nota_abrir(chave, "tt9900001", anc);
  nota(SDL_KEYDOWN, SDLK_RETURN);
  CONF(nota(SDL_KEYUP, SDLK_RETURN) == 1 && !dethero_nota_aberta(), "OK em Loved grava e fecha");
  CONF(reacao_nota(chave) == dethero_nota_valor(DETHERO_NOTA_AMEI), "nota gravada = a de Loved");
  reacao_nota_definir(chave, 0);
}

static void recomecar(void) {
  printf("confirmacao Start over (vcR3S)\n");
  rewatchui_confirmar_abrir("tt9900001", "S2:E2 \xc2\xb7 The Afterhours", 22, 2, 2);
  CONF(rewatchui_confirmar_aberta() && rewatchui_confirmar_foco() == RWC_BOTAO_RECOMECAR, "foco em Start over");
  conf(SDL_KEYDOWN, SDLK_LEFT);
  CONF(rewatchui_confirmar_foco() == RWC_BOTAO_RECOMECAR, "ESQ em Start over fica (sem wrap)");
  conf(SDL_KEYDOWN, SDLK_RIGHT); conf(SDL_KEYDOWN, SDLK_RIGHT);
  CONF(rewatchui_confirmar_foco() == RWC_BOTAO_RETOMAR, "DIR para em Resume (sem wrap)");
  conf(SDL_KEYUP, SDLK_RETURN);
  CONF(rewatchui_confirmar_aberta() && rewatchui_confirmar_pedido() == RWC_NADA, "KEYUP sem OK descido nao escolhe");
  conf(SDL_KEYDOWN, SDLK_RETURN); conf(SDL_KEYUP, SDLK_RETURN);
  CONF(!rewatchui_confirmar_aberta() && rewatchui_confirmar_pedido() == RWC_RETOMAR, "OK em Resume retoma");
  CONF(rewatchui_confirmar_pedido() == RWC_NADA, "a escolha sai uma vez so");
  rewatchui_confirmar_abrir("tt9900001", "S2:E2", 22, 2, 2);
  conf(SDL_KEYDOWN, SDLK_RETURN); conf(SDL_KEYUP, SDLK_RETURN);
  CONF(rewatchui_confirmar_pedido() == RWC_RECOMECAR, "OK em Start over recomeca");
  rewatchui_confirmar_abrir("tt9900001", "S2:E2", 22, 2, 2);
  conf(SDL_KEYDOWN, SDLK_ESCAPE);
  { char tx[384], rt[96];
    // T0 (especiais) e serie: a frase do EPISODIO, nunca a do filme.
    rewatchui_confirmar_abrir("tt9900001", "S0:E2", 22, 0, 2);
    CONF(rewatchui_confirmar_texto(tx, sizeof tx, rt, sizeof rt) && strstr(tx, "S0:E2") && !strstr(tx, "movie"),
         "T0 (especiais): a confirmacao fala do episodio S0:E2, nao de filme");
    rewatchui_confirmar_fechar();
    rewatchui_confirmar_abrir("tt9900001", "Filme", 22, 0, 0);
    CONF(rewatchui_confirmar_texto(tx, sizeof tx, rt, sizeof rt) && strstr(tx, "this movie"),
         "filme (sem episodio): a frase do filme");
    rewatchui_confirmar_fechar(); }
  CONF(!rewatchui_confirmar_aberta() && rewatchui_confirmar_pedido() == RWC_NADA, "Voltar cancela");
}

static void trailerCheio(void) {
  printf("trailer em tela cheia (ZnzeM)\n");
  trailer_teste_falso(1);
  trailer_abrir("tests/fluxo02-trailer-falso.mp4", (GfxRect){ 0, 0, 1920, 1080 }, 1, 1);
  CONF(trailer_aberto(), "abre em tela cheia");
  CONF(!trailer_pausado() && !trailer_osd_visivel(), "tocando, sem moldura (sem foco visivel)");
  CONF(trailer(SDLK_RETURN) && trailer_pausado() && trailer_osd_visivel(), "OK pausa e mostra a moldura");
  CONF(trailer(SDLK_RETURN) && !trailer_pausado(), "OK de novo continua");
  CONF(trailer(SDLK_LEFT) && trailer(SDLK_RIGHT) && trailer_aberto(), "ESQ/DIR sao da busca (nao saem)");
  CONF(trailer(SDLK_ESCAPE) && !trailer_aberto() && !trailer_osd_visivel(), "Voltar fecha");
  trailer_teste_falso(-1);
}

// A ESCALA DE TEXTO (Ajustes > Aparencia, 85% a 130%): o detalhe desenha o
// hero na camada dela. A coluna se ancora na base da tela ativa: em px reais a
// linha de acoes, a sinopse e os alvos de toque ficam dentro de 1032 e de 1920.
static void escalas(void) {
  static const float S[] = { 0.85f, 0.90f, 1.00f, 1.10f, 1.20f, 1.30f };
  DetHeroDados d;
  DetHeroSaida o;
  char msg[160];
  int i, b, ok;
  printf("escala de texto (hero [spec] e reacao de hoje)\n");
  memset(&d, 0, sizeof d);
  d.primario = "";
  for (b = 0; b < DET_HERO_N; b++) d.tem[b] = 1;
  for (i = 0; i < (int)(sizeof S / sizeof *S); i++) {
    float s = S[i], ant, base = 0, dir = 0;
    gfx_escala_txt_definir(s);
    ant = gfx_escala_txt_entrar();
    dethero_medir(&d, &o);
    for (b = 0; b < DET_HERO_N; b++) {
      if (o.botao[b].y + o.botao[b].h > base) base = o.botao[b].y + o.botao[b].h;
      if (o.botao[b].x + o.botao[b].w > dir) dir = o.botao[b].x + o.botao[b].w;
    }
    ok = base * s <= 1032.0f && dir * s <= 1920.0f && dethero_piso() * s <= 1032.0f &&
         o.botao[DET_HERO_CONTINUAR].y * s >= 540.0f;
    snprintf(msg, sizeof msg, "%.0f%%: acoes ate y %.0f, sinopse ate y %.0f (px reais, <= 1032)",
             s * 100.0f, base * s, dethero_piso() * s);
    CONF(ok, msg);
    if (s == 1.0f) CONF(o.botao[DET_HERO_CONTINUAR].y == 797.0f, "100%: acoes em y 797 (srj7l)");
    gfx_escala_sair(ant);
  }
  gfx_escala_txt_definir(1.0f);
}

// O GESTO DE OK POR TECLA FISICA (TPK/TPK40): o .tpk entrega Return, KP_Enter
// e Select como SDLK_RETURN, com o scancode da tecla (tpkteclas.c). Nos tres
// modais do lote so o KEYUP da MESMA tecla conclui, e vale o item armado no
// KEYDOWN. Os eventos saem do mapeador de producao do .tpk.
static SDL_Event tpk(const char *nome, int apertou) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  if (!tpkteclas_evento(nome, apertou, &e)) printf("  FALHA: tpkteclas nao mapeou %s\n", nome);
  return e;
}
static void gestoTpk(void) {
  const char *chave = "tt9900002:2:2";
  GfxRect anc = { 627, 797, 64, 64 };
  SDL_Event e;
  int disp[DMAIS_N], i;
  printf("gesto de OK por tecla fisica (TPK/TPK40)\n");
  e = tpk("Return", 1); SDL_Event kp = tpk("KP_Enter", 0), sel = tpk("Select", 1);
  CONF(e.key.keysym.sym == SDLK_RETURN && kp.key.keysym.sym == SDLK_RETURN && sel.key.keysym.sym == SDLK_RETURN,
       "tpk: Return, KP_Enter e Select sao a acao SDLK_RETURN");
  CONF(okgesto_id(&e) && okgesto_id(&e) != okgesto_id(&kp) && okgesto_id(&e) != okgesto_id(&sel) &&
       okgesto_id(&kp) != okgesto_id(&sel), "tpk: tres teclas fisicas, tres identidades");
  // Reacao de hoje.
  reacao_nota_definir(chave, 0);
  dethero_nota_abrir(chave, "tt9900002", anc);
  e = tpk("Return", 1); dethero_nota_evento(&e);
  e = tpk("Right", 1); dethero_nota_evento(&e);
  CONF(dethero_nota_foco() == DETHERO_NOTA_AMEI, "nota: com o OK descido, DIR nao move o item armado");
  e = tpk("KP_Enter", 0);
  CONF(dethero_nota_evento(&e) == 0 && dethero_nota_aberta() && reacao_nota(chave) == 0,
       "nota: soltar KP_Enter nao conclui o OK do Return");
  e = tpk("Return", 0);
  CONF(dethero_nota_evento(&e) == 1 && reacao_nota(chave) == dethero_nota_valor(DETHERO_NOTA_AMEI),
       "nota: soltar o Return grava o item armado (Loved)");
  // (reacao_nota_definir ignora nota < 1: o caso seguinte usa outro alvo.)
  dethero_nota_abrir("tt9900002:2:3", "tt9900002", anc);
  e = tpk("Return", 1); dethero_nota_evento(&e);
  dethero_nota_abrir("tt9900002:2:3", "tt9900002", anc);   // trocou de camada com o OK descido
  e = tpk("Return", 0);
  CONF(dethero_nota_evento(&e) == 0 && dethero_nota_aberta() && reacao_nota("tt9900002:2:3") == 0,
       "nota: o OK descido antes de (re)abrir nao conclui nada");
  dethero_nota_fechar();
  // Confirmacao de Start over.
  rewatchui_confirmar_abrir("tt9900002", "S2:E2", 22, 2, 2);
  e = tpk("Select", 1); rewatchui_confirmar_evento(&e);
  e = tpk("Right", 1); rewatchui_confirmar_evento(&e);
  e = tpk("Return", 0); rewatchui_confirmar_evento(&e);
  CONF(rewatchui_confirmar_aberta() && rewatchui_confirmar_pedido() == RWC_NADA,
       "confirmacao: soltar o Return nao conclui o OK do Select");
  e = tpk("Select", 0); rewatchui_confirmar_evento(&e);
  CONF(!rewatchui_confirmar_aberta() && rewatchui_confirmar_pedido() == RWC_RECOMECAR,
       "confirmacao: soltar o Select escolhe o botao armado (Start over), nao o de DIR");
  // More.
  memset(disp, 0, sizeof disp);
  for (i = 0; i <= DMAIS_ESTILO; i++) disp[i] = 1;
  disp[DMAIS_REWATCH_FIM] = disp[DMAIS_VISTO_SAI] = 0;
  detmais_abrir(disp);
  for (i = 0; i < 90; i++) detmais_avancar(1.0f / 60.0f);
  e = tpk("KP_Enter", 1); detmais_evento(&e);
  e = tpk("Down", 1); detmais_evento(&e);
  CONF(detmais_foco() == 0, "More: com o OK descido, Baixo nao move a linha armada");
  e = tpk("Return", 0);
  CONF(detmais_evento(&e) == -1 && detmais_aberto(), "More: soltar o Return nao conclui o OK do KP_Enter");
  e = tpk("KP_Enter", 0);
  CONF(detmais_evento(&e) == DMAIS_FONTES, "More: soltar o KP_Enter escolhe a linha armada (Sources)");
  detmais_zerar();
}

// Decisoes que so rodam com a pagina aberta: conferidas na fonte de producao.
static char *ler(const char *caminho) {
  FILE *f = fopen(caminho, "rb");
  long n;
  char *s;
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  s = malloc((size_t)n + 1);
  if (s && fread(s, 1, (size_t)n, f) != (size_t)n) { free(s); s = NULL; }
  if (s) s[n] = 0;
  fclose(f);
  return s;
}
static void fonte(void) {
  char *d = ler("src/detail.c"), *t = ler("src/trailer.c");
  printf("fonte (detail.c, trailer.c)\n");
  CONF(d && t, "fontes lidas");
  if (!d || !t) { free(d); free(t); return; }
  CONF(strstr(d, "if (k == SDLK_UP) { if (!e->key.repeat && detail_relogio_navegavel()) pediuRelogio = 1; return; }\n"
                 "    if (k == SDLK_RIGHT) { botao = det_mover(botao, nBotoes(), 1); return; }") != NULL,
       "hero [spec]: Cima foca a ilha do relogio; DIR sem wrap");
  CONF(strstr(d, "det_ok_soltar(1, dur, NV_HOLD_MS) == DET_OK_FONTES : dur >= NV_HOLD_MS)\n          pedFontes = 1;") != NULL,
       "hero [spec]: OK longo no primario abre Fontes");
  CONF(strstr(d, "if (det_ok_soltar(0, dur, NV_HOLD_MS) == DET_OK_AGIR) heroSpecAgir(acao, &okAlvo);") != NULL,
       "hero [spec]: OK longo nas outras acoes nao age");
  // Add to a list: a disponibilidade sai da MESMA copia que a acao usa
  // (paginaObra, rodada F), nao do slot relido.
  CONF(strstr(d, "d[DMAIS_FONTES] = cm != NULL;\n") != NULL &&
       strstr(d, "d[DMAIS_LISTA] = paginaObra(&ob) && ctx_listas_disponivel_item(&ob); }\n    d[DMAIS_TRAILER] = 0;\n"
                 "    d[DMAIS_NOTA] = 0;") != NULL &&
       strstr(d, "d[DMAIS_ESTILO] = 1;") != NULL &&
       strstr(d, "d[DMAIS_COMPARAR] = 0;") != NULL,
       "More no hero [spec]: Sources e Add to a list entram; Trailer e Rate saem; Page style (Lote 5) entra, Compare sai");
  CONF(strstr(d, "d[DMAIS_REWATCH] = rw && !rewatch_ativa(ci->imdb);") != NULL &&
       strstr(d, "d[DMAIS_REWATCH_FIM] = rw && rewatch_ativa(ci->imdb);") != NULL,
       "Rewatch / End rewatch: serie com IMDb, paridade com o C");
  CONF(strstr(t, "#define TRAILER_SALTO_SEG 10.0") != NULL &&
       strstr(t, "det_trailer_busca(pos, dur, k == SDLK_RIGHT ? 1 : -1, TRAILER_SALTO_SEG)") != NULL,
       "trailer: ESQ/DIR buscam 10 s pela det_trailer_busca");
  free(d); free(t);
}

// REVISAO C5 ------------------------------------------------------------------
// O ramo AppKit do More (NV_DESKTOP_UI/__APPLE__) entrega a resposta de
// desktop_native_menu a detmais_resposta_nativa. Com Rate a ilha FECHA (o ramo
// so chama o menu nativo com a ilha aberta: fechada, ele nao reabre) e a acao
// sai uma vez, antes da reacao, para quem abriu.
static void nativoRate(void) {
  int disp[DMAIS_N], i;
  printf("More nativo do macOS (Rate)\n");
  memset(disp, 0, sizeof disp);
  for (i = 0; i <= DMAIS_ESTILO; i++) disp[i] = 1;
  disp[DMAIS_REWATCH_FIM] = disp[DMAIS_VISTO_SAI] = 0;
  disp[DMAIS_NOTA] = 1;
  detmais_abrir(disp);
  detmais_resposta_nativa(DMAIS_NOTA);
  CONF(!detmais_aberto(), "nativo Rate: a ilha fecha (o ramo AppKit nao reabre o menu no quadro seguinte)");
  CONF(detmais_pediu_nativa() == DMAIS_NOTA, "nativo Rate: a acao Rate sai para quem abriu");
  CONF(detmais_pediu_nativa() == -1, "nativo Rate: uma vez so");
  detmais_abrir(disp);
  detmais_resposta_nativa(-1);
  CONF(!detmais_aberto() && detmais_pediu_nativa() == -1, "nativo: cancelar no AppKit fecha sem acao");
  detmais_zerar();
}
// O PARCIAL DA REASSISTIDA NA SAIDA (player_rewatch_parcial_saida, a regra que o
// player usa ao fechar): Start over guarda o parcial anterior ate passar dele.
static void rewatchSaida(void) {
  const char *id = "tt9900004";
  int t = 0, e = 0, p = 0;
  printf("parcial da reassistida na saida\n");
  rewatch_iniciar(id, RW_ORIGEM_TITULO);
  rewatch_parcial(id, 2, 2, 40);
  player_rewatch_parcial_saida(id, 2, 2, 15, 1);
  CONF(rewatch_parcial_de(id, &t, &e, &p) && t == 2 && e == 2 && p == 40,
       "Start over e saiu ANTES (15%): o parcial de 40% fica");
  player_rewatch_parcial_saida(id, 2, 2, 55, 1);
  CONF(rewatch_parcial_de(id, &t, &e, &p) && t == 2 && e == 2 && p == 55,
       "Start over e saiu DEPOIS (55%): o parcial passa a 55%");
  player_rewatch_parcial_saida(id, 2, 2, 30, 0);
  CONF(rewatch_parcial_de(id, &t, &e, &p) && p == 30, "sessao retomada (sem Start over): grava a posicao real (30%)");
  player_rewatch_parcial_saida(id, 2, 3, 10, 1);
  CONF(rewatch_parcial_de(id, &t, &e, &p) && t == 2 && e == 3 && p == 10,
       "Start over em OUTRO episodio: nao ha parcial dele para guardar");
  rewatch_encerrar(id);
}
// ESTRUTURA DA ESCRITA DO MARK: o lote e gravado so pela identidade copiada
// (gravarLote) — nenhum slot do catalogo e lido entre a resolucao e a escrita.
static void markEstrutura(void) {
  char *s = NULL;
  FILE *f = fopen("src/episodios.c", "rb");
  long n;
  printf("estrutura da escrita do Mark\n");
  if (f) { fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET); s = malloc((size_t)n + 1);
           if (s && fread(s, 1, (size_t)n, f) == (size_t)n) s[n] = 0; else { free(s); s = NULL; } fclose(f); }
  CONF(s != NULL, "episodios.c lido");
  if (!s) return;
  { char *a = strstr(s, "static int gravarLote("), *b = a ? strstr(a, "static int aplicarVisto(") : NULL;
    char *c = strstr(s, "int episodios_marcar_episodio_id("), *d = c ? strstr(c, "\n}\n") : NULL;
    int limpo = a && b;
    if (limpo) { char k = *b; *b = 0; limpo = !strstr(a, "cat_item(") && !strstr(a, "vmIdx") && !strstr(a, "cat_copiar_item("); *b = k; }
    CONF(limpo, "gravarLote nao le slot (sem cat_item/vmIdx): so o id/tipo/T/E recebidos");
    limpo = c && d;
    if (limpo) { char k = *d; *d = 0; limpo = !strstr(c, "cat_item(") && strstr(c, "gravarLote(id, tp,"); *d = k; }
    CONF(limpo, "episodios_marcar_episodio_id: copia o id/tipo do gesto e grava por eles");
    { char *f = strstr(s, "static int aplicarVisto("), *g = f ? strstr(f, "\n}\n") : NULL;
      limpo = f && g;
      if (limpo) { char k = *g; *g = 0; limpo = strstr(f, "montarLoteDe(vmIdx, vmId,") && !strstr(f, "cat_item(") &&
                                                !strstr(f, "cat_copiar_item("); *g = k; }
      CONF(limpo, "aplicarVisto: titulo e faixa do MESMO instantaneo (montarLoteDe), sem validar slot a parte"); } }
  free(s);
  // Dinamico: um titulo que NAO esta no catalogo (nenhum slot) e marcado pelo id.
  CONF(episodios_marcar_episodio_id("tt9900005", "series", 1, 3, 1) == 1 && vistoep_estado("tt9900005", 1, 3) == 1,
       "Mark pelo id sem slot nenhum no catalogo: grava no titulo pedido");
}

// O INSTANTANEO DO LOTE (menu de episodios): titulo e faixa copiados juntos,
// conferidos pelo id. O slot com outro titulo nao devolve nada.
static void loteInstantaneo(void) {
  CatItem v[2], copia;
  CatEp eps[3];
  short te[8][2];
  int n = -1, i;
  printf("instantaneo do lote de episodios\n");
  memset(v, 0, sizeof v);
  snprintf(v[0].imdb, sizeof v[0].imdb, "tt9900010"); snprintf(v[0].tipo, sizeof v[0].tipo, "series");
  snprintf(v[1].imdb, sizeof v[1].imdb, "tt9900011"); snprintf(v[1].tipo, sizeof v[1].tipo, "series");
  cat_definir_tudo(v, 2, NULL, 0);
  memset(eps, 0, sizeof eps);
  for (i = 0; i < 3; i++) { eps[i].temporada = 1; eps[i].episodio = i + 1; }
  cat_definir_episodios(0, eps, 3);
  CONF(cat_titulo_episodios_copiar(0, "tt9900010", "series", &copia, te, 8, &n) && !strcmp(copia.imdb, "tt9900010") &&
       n == 3 && te[2][0] == 1 && te[2][1] == 3, "o titulo e os 3 T/E dele saem juntos");
  n = -1;
  CONF(!cat_titulo_episodios_copiar(0, "tt9900010", "movie", &copia, te, 8, &n) && n == 0,
       "o mesmo id pedido como FILME nao copia a serie do slot (id + tipo)");
  // Republicado: o slot 0 agora e OUTRO titulo (sem faixa).
  { CatItem t = v[0]; v[0] = v[1]; v[1] = t; }
  cat_definir_tudo(v, 2, NULL, 0);
  n = -1;
  CONF(!cat_titulo_episodios_copiar(0, "tt9900010", "series", &copia, te, 8, &n) && n == 0,
       "o slot com outro titulo nao devolve nada (nem os episodios dele)");
  // MESMO ID, TIPO TROCADO: o slot da serie republicado com o FILME homonimo.
  memset(v, 0, sizeof v);
  snprintf(v[0].imdb, sizeof v[0].imdb, "tt9900010"); snprintf(v[0].tipo, sizeof v[0].tipo, "movie");
  cat_definir_tudo(v, 1, NULL, 0);
  n = -1;
  CONF(!cat_titulo_episodios_copiar(0, "tt9900010", "series", &copia, te, 8, &n) && n == 0,
       "mesmo id com tipo trocado (filme no slot da serie): nada copiado");
  cat_definir_tudo(NULL, 0, NULL, 0);
}
// A OPERACAO do menu de episodios (abre na serie, o OK grava): entre a abertura
// e o OK o slot passa a ser o FILME de mesmo id. Nada e gravado, nem no id.
// Controle: sem a troca, o mesmo OK grava S1:E2.
static void menuTipoTrocado(void) {
  CatItem v[1];
  CatEp eps[3];
  int i, vez;
  printf("menu de episodios: mesmo id, tipo trocado na operacao\n");
  for (vez = 0; vez < 2; vez++) {
    const char *id = vez ? "tt9900031" : "tt9900030";
    SDL_Event ev;
    memset(v, 0, sizeof v);
    snprintf(v[0].imdb, sizeof v[0].imdb, "%s", id); snprintf(v[0].tipo, sizeof v[0].tipo, "series");
    snprintf(v[0].titulo, sizeof v[0].titulo, "Serie");
    cat_definir_tudo(v, 1, NULL, 0);
    memset(eps, 0, sizeof eps);
    for (i = 0; i < 3; i++) { eps[i].temporada = 1; eps[i].episodio = i + 1; }
    cat_definir_episodios(0, eps, 3);
    episodios_menu_visto(0, 1, 2, "S1:E2");
    CONF(episodios_menu_aberto_qualquer(), vez ? "tipo trocado: o menu abriu na serie" : "controle: o menu abriu na serie");
    if (vez) {   // republicado ANTES do OK: o mesmo id, agora filme
      memset(v, 0, sizeof v);
      snprintf(v[0].imdb, sizeof v[0].imdb, "%s", id); snprintf(v[0].tipo, sizeof v[0].tipo, "movie");
      snprintf(v[0].titulo, sizeof v[0].titulo, "Filme");
      cat_definir_tudo(v, 1, NULL, 0);
    }
    // E-08: na TV o foco inicial do menu e o Play; "Marcar este episodio"
    // (VM_ESTE) e a terceira linha de acao — desce ate ela antes do OK.
    for (int d = 0; d < 2; d++) {
      memset(&ev, 0, sizeof ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_DOWN;
      episodios_menu_evento(&ev);
    }
    memset(&ev, 0, sizeof ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_RETURN;
    episodios_menu_evento(&ev);   // foco em "Marcar este episodio" (VM_ESTE)
    if (vez) CONF(vistoep_estado(id, 1, 2) != 1, "tipo trocado: o OK nao grava S1:E2 (nem no filme de mesmo id)");
    else CONF(vistoep_estado(id, 1, 2) == 1, "controle: o mesmo OK sem troca grava S1:E2");
    memset(&ev, 0, sizeof ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_ESCAPE;
    episodios_menu_evento(&ev);
    episodios_menu_evento(&ev);
  }
  cat_definir_tudo(NULL, 0, NULL, 0);
}
// O CONSUMIDOR DO MARK DE FILME (app.c, a cada quadro) com a ficha FECHADA:
// sem pedido, nada; nem com pedido velho a ficha fechada revalida/reinsere.
static void markFichaFechada(void) {
  CatItem v[1];
  char id[64], tp[8];
  printf("Mark de filme com a ficha fechada\n");
  memset(v, 0, sizeof v);
  snprintf(v[0].imdb, sizeof v[0].imdb, "tt9900020"); snprintf(v[0].tipo, sizeof v[0].tipo, "movie");
  cat_definir_tudo(v, 1, NULL, 0);
  CONF(!detail_aberto() && !detail_pediu_assistido_alvo(id, sizeof id, tp, sizeof tp),
       "ficha fechada, sem pedido: nada (e nada reinserido)");
  CONF(cat_n() == 1 && !strcmp(cat_item(0)->imdb, "tt9900020"), "o catalogo continua o mesmo");
  cat_definir_tudo(NULL, 0, NULL, 0);
}

int main(void) {
  movfoco_ligado = 0;   // o hero srj7l; o CB-01 e o movimento novo saem em tests/plateia_shot.c
  const char *dir = getenv("NUVIO_DADOS");
  if (!dir || !dir[0]) return 2;
  dados_iniciar(dir);
  ajustes_dir(dir);
  puras();
  ilhaMais();
  reacaoHoje();
  recomecar();
  trailerCheio();
  escalas();
  gestoTpk();
  nativoRate();
  rewatchSaida();
  markEstrutura();
  loteInstantaneo();
  menuTipoTrocado();
  markFichaFechada();
  fonte();
  printf("fluxo02_lote1: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
