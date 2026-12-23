// Testes unitarios e ASan/UBSan para Biblioteca F06 (B1/B2/B3/B9, B4-01/02/05/07, B0-M1/M2.1, B5-03, gesto06).
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL2/SDL.h>
#include "gfx.h"
#include "listas.h"
#include "listasescrita.h"
#include "descoberta.h"
#include "progresso.h"

#define BIB_SEM_WEAK_F06
#define perfis_ativo                spy_perfis_ativo
#define trakt_ativo                 spy_trakt_ativo
#define trakt_recusada              spy_trakt_recusada
#define extras_mdblist_tem_chave    spy_mdblist_chave
#define ajustes_animacoes_reduzidas spy_reduzido
#define lst_carregando              spy_lst_carregando
#define lst_itens_carregando        spy_lst_itens_carregando
#define lst_abrir                   spy_lst_abrir
#define lst_pedir                   spy_lst_pedir
#define lst_buscar                  spy_lst_buscar
#define desc_watchlist_estado       spy_desc_watchlist_estado
#define segurar_venceu              spy_segurar_venceu
#define prog_por_chave              spy_prog_por_chave
#define lst_ordem_aplicar           spy_lst_ordem_aplicar
#define lst_descricao_completa      spy_lst_descricao_completa
#define teclado_abrir_f06           spy_teclado_abrir_f06
#define ctx_abrir_cartaz_bib        spy_ctx_abrir_cartaz_bib
#define ctx_abrir_item_lista        spy_ctx_abrir_item_lista
#define ctx_pediu_item_lista_acao   spy_ctx_pediu_item_lista_acao

static int spyPerfil = 1;
static int spyTrakt = 1;
static int spyRecusada = 0;
static int spyMdbChave = 0;
static int spyReduzido = 0;
static int spyLstCarr = 0;
static int spyLstItensCarr = 0;
static DescWatchlistEstado spyWatchlistEst = DESC_WATCHLIST_OK;
static int spyHoldVenceu = 0;
static int spyProgTem = 0;
static ProgRegistro spyProgReg;

static int spyCtxBibCalls = 0;
static int spyCtxBibIdx = -1;
static int spyCtxItemCalls = 0;
static int spyCtxItemPodeEditar = -1;
static int spyCtxItemAcao = 0;

static int spyTecF06Calls = 0;
static int spyTecF06Max = 0;
static char spyTecF06Ini[LST_DESC_BYTES_MAX];

static int spyDescCompletaCalls = 0;
static char spyDescCompletaTexto[LST_DESC_BYTES_MAX];

int spy_perfis_ativo(void) { return spyPerfil; }
int spy_trakt_ativo(void) { return spyTrakt; }
int spy_trakt_recusada(void) { return spyRecusada; }
int spy_mdblist_chave(void) { return spyMdbChave; }
int spy_reduzido(void) { return spyReduzido; }
int spy_lst_carregando(void) { return spyLstCarr; }
int spy_lst_itens_carregando(void) { return spyLstItensCarr; }
void spy_lst_abrir(const LstLista *l, const char *midia) { (void)l; (void)midia; }
void spy_lst_pedir(LstFonte f) { (void)f; }
void spy_lst_buscar(const char *q) { (void)q; }
DescWatchlistEstado spy_desc_watchlist_estado(unsigned *okEm, unsigned long long *pedidoId, int *falhaHttp) {
  if (okEm) *okEm = 1000u;
  if (pedidoId) *pedidoId = 1ull;
  if (falhaHttp) *falhaHttp = 0;
  return spyWatchlistEst;
}
int spy_segurar_venceu(Uint32 agora, Uint32 desde, const char *tela) {
  (void)agora; (void)tela;
  return desde && spyHoldVenceu;
}
int spy_prog_por_chave(const char *chave, ProgRegistro *saida) {
  if (!spyProgTem || !chave || strcmp(chave, spyProgReg.chave)) return 0;
  if (saida) *saida = spyProgReg;
  return 1;
}

void spy_lst_ordem_aplicar(const long *ids, int n) { (void)ids; (void)n; }
int spy_lst_descricao_completa(long traktId, char *dst, size_t n) {
  (void)traktId;
  spyDescCompletaCalls++;
  if (!dst || !n || !spyDescCompletaTexto[0]) return 0;
  snprintf(dst, n, "%s", spyDescCompletaTexto);
  return 1;
}
void spy_teclado_abrir_f06(const char *titulo, const char *dica, int maxChars,
                           const char *alfabeto, const char *inicial) {
  (void)titulo; (void)dica; (void)alfabeto;
  spyTecF06Calls++;
  spyTecF06Max = maxChars;
  snprintf(spyTecF06Ini, sizeof spyTecF06Ini, "%s", inicial ? inicial : "");
}
void spy_ctx_abrir_cartaz_bib(int indice, GfxRect r, const char *arte) {
  (void)r; (void)arte;
  spyCtxBibCalls++;
  spyCtxBibIdx = indice;
}
void spy_ctx_abrir_item_lista(const CatItem *item, const char *listaNome,
                              GfxRect cartaz, const char *arte, int podeEditar) {
  (void)item; (void)listaNome; (void)cartaz; (void)arte;
  spyCtxItemCalls++;
  spyCtxItemPodeEditar = podeEditar;
}
int spy_ctx_pediu_item_lista_acao(void) {
  int a = spyCtxItemAcao;
  spyCtxItemAcao = 0;
  return a;
}

#include "../src/biblioteca.c"

static Uint32 nowMs = 2000u;

static void step(Uint32 dtMs) {
  nowMs += dtMs;
  biblioteca_atualizar((float)dtMs / 1000.0f, nowMs);
}

static void keyDown(SDL_Keycode sym) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  biblioteca_evento(&e);
}

static void keyUp(SDL_Keycode sym) {
  SDL_Event e = {0};
  e.type = SDL_KEYUP;
  e.key.keysym.sym = sym;
  biblioteca_evento(&e);
}

static void keyPress(SDL_Keycode sym) {
  keyDown(sym);
  keyUp(sym);
}

static void resetBib(void) {
  biblioteca_abrir_sessao();
  biblioteca_iniciar();
  spyPerfil = 1;
  spyTrakt = 1;
  spyRecusada = 0;
  spyMdbChave = 0;
  spyReduzido = 0;
  spyLstCarr = 0;
  spyLstItensCarr = 0;
  spyWatchlistEst = DESC_WATCHLIST_OK;
  spyHoldVenceu = 0;
  spyProgTem = 0;
  memset(&spyProgReg, 0, sizeof spyProgReg);
  spyCtxBibCalls = 0; spyCtxBibIdx = -1;
  spyCtxItemCalls = 0; spyCtxItemPodeEditar = -1; spyCtxItemAcao = 0;
  spyTecF06Calls = 0; spyTecF06Max = 0; spyTecF06Ini[0] = 0;
  spyDescCompletaCalls = 0; spyDescCompletaTexto[0] = 0;
  nowMs = 2000u;
  bibRelogioMs = nowMs;
  layout_modo_definir(0);
  layout_tela_definir(1920, 1080);
  exibicao = VIS_CARTAZ;
  step(16);
}

static void testB1GeometryProgressAndWatched(void) {
  resetBib();
  // B1-01 TV 7-column poster grid geometry
  assert(bibTv() == 1);
  assert(colunas() == 7);
  assert(fabsf(bibX() - 120.0f) < 0.5f);
  assert(fabsf(bibW() - 1680.0f) < 0.5f);
  assert(fabsf(BIB_CARD_W - 214.0f) < 0.5f);
  assert(fabsf(BIB_POSTER_H - 321.0f) < 0.5f);
  assert(fabsf(passoColuna() - 244.0f) < 0.5f);
  assert(fabsf(passoLinha() - 456.0f) < 0.5f);
  assert(fabsf(gradeY() - 272.0f) < 0.5f);
  assert(fabsf(BIB_GRADE_BASE - 1032.0f) < 0.5f);
  assert(fabsf(BIB_BARRA_H - 6.0f) < 0.01f);

  // B1-02 TV list view geometry
  exibicao = VIS_LISTA;
  assert(fabsf(bibX() - 104.0f) < 0.5f);
  assert(fabsf(bibW() - 1712.0f) < 0.5f);
  assert(fabsf(gradeY() - 302.0f) < 0.5f);
  assert(fabsf(passoLinha() - 112.0f) < 0.5f);
  assert(fabsf(BIB_TL_H - 104.0f) < 0.5f);
  assert(fabsf(BIB_TL_MINI_W - 56.0f) < 0.5f);
  assert(fabsf(BIB_TL_MINI_H - 84.0f) < 0.5f);
  exibicao = VIS_CARTAZ;

  // B1-03 progress bar rules: 6px, [0,1], omitted if unknown remaining / zero dur / no progress; the bar asks 16 px more per row
  modo = MODO_ANDAMENTO;
  assert(fabsf(passoLinha() - 472.0f) < 0.5f); // B1-03 (ui9vE, 22/12): 272 -> 744

  CatItem ci = {0};
  snprintf(ci.imdb, sizeof ci.imdb, "tt9900001");
  snprintf(ci.tipo, sizeof ci.tipo, "movie");
  snprintf(ci.titulo, sizeof ci.titulo, "Frieren");
  float fr = -1.0f;

  // Case 1: valid progresso + restanteMin -> shows bar
  ci.progresso = 45; ci.restanteMin = 20;
  assert(bibProgressoFracao(&ci, &fr) == 1 && fabsf(fr - 0.45f) < 0.01f);

  // Case 2: remaining unknown (restanteMin == 0, no ProgRegistro) -> OMITTED!
  ci.progresso = 45; ci.restanteMin = 0;
  assert(bibProgressoFracao(&ci, &fr) == 0);

  // Case 3: no progress -> OMITTED!
  ci.progresso = 0; ci.restanteMin = 20;
  assert(bibProgressoFracao(&ci, &fr) == 0);

  // Case 4: ProgRegistro with duration 0 -> OMITTED!
  spyProgTem = 1;
  memset(&spyProgReg, 0, sizeof spyProgReg);
  snprintf(spyProgReg.chave, sizeof spyProgReg.chave, "%s", ci.imdb);
  spyProgReg.posSeg = 120.0;
  spyProgReg.durSeg = 0.0;
  ci.progresso = 50; ci.restanteMin = 30;
  assert(bibProgressoFracao(&ci, &fr) == 0);

  // Case 5: ProgRegistro with valid pos/dur -> exact ratio in [0, 1]
  spyProgReg.posSeg = 900.0;
  spyProgReg.durSeg = 3600.0;
  assert(bibProgressoFracao(&ci, &fr) == 1 && fabsf(fr - 0.25f) < 0.01f);
  spyProgTem = 0;

  // B1-04 Watched: NEVER show remaining time on watched title!
  cat_historico_definir_id(ci.imdb, ci.tipo, 1);
  assert(cat_visto(&ci) == 1);
  assert(bibProgressoFracao(&ci, &fr) == 0);
  char meta[220];
  ci.progresso = 60; ci.restanteMin = 25;
  linhaMeta(&ci, meta, sizeof meta);
  assert(strstr(meta, "min") == NULL && strstr(meta, "%") == NULL);

  puts("  [ok] B1-01/02/03/04 geometry, 6px progress bar omission rules, and watched without remaining time");
}

static void testB105B3AndB9StatesAndTriggers(void) {
  resetBib();
  cat_definir(NULL, 0);
  reconstruir();

  // B9-01 loading: NEVER show "0" while loading!
  spyWatchlistEst = DESC_WATCHLIST_CARREGANDO;
  step(16);
  assert(bibWatchlistCarregando() == 1);
  char num[16];
  textoModo(MODO_PARAVER, num, sizeof num);
  assert(num[0] == 0);
  spyLstCarr = 1;
  textoModo(MODO_LISTAS, num, sizeof num);
  assert(num[0] == 0);
  spyLstCarr = 0;

  // B9-02 error with focus on Try again: Back exits cleanly without getting stuck!
  spyWatchlistEst = DESC_WATCHLIST_FALHOU;
  step(16);
  assert(bibWatchlistFalhou() == 1 && estadoFoco == 1);
  keyPress(SDLK_ESCAPE);
  assert(sair == 1);
  sair = 0;
  spyWatchlistEst = DESC_WATCHLIST_OK;
  step(16);

  // B1-05 empty To watch -> Explore titles -> biblioteca_pediu_explorar()!
  estadoFoco = 0;
  modo = MODO_PARAVER;
  reconstruir();
  assert(estadoExplorarVazio() == 1);
  foco.fileira = BIB_FIL_MODO; foco.coluna = MODO_PARAVER;
  keyPress(SDLK_DOWN);
  assert(foco.fileira == BIB_FIL_PICK);
  keyPress(SDLK_DOWN);
  assert(estadoFoco == 1);
  keyPress(SDLK_RETURN);
  assert(biblioteca_pediu_explorar() == 1);
  assert(biblioteca_pediu_explorar() == 0);

  // B1-05 Collections without Trakt -> Connect Trakt -> biblioteca_pediu_trakt()!
  spyTrakt = 0;
  modo = MODO_COLECOES;
  reconstruir();
  assert(estadoConectar() == 1);
  estadoFoco = 1;
  keyPress(SDLK_RETURN);
  assert(biblioteca_pediu_trakt() == 1);
  assert(biblioteca_pediu_trakt() == 0);
  spyTrakt = 1;

  // B3-03 MDBList disconnected -> 0 chips + biblioteca_pediu_mdblist()!
  modo = MODO_LISTAS; fonte = FONTE_MDBLIST; temAberta = 0; spyMdbChave = 0;
  lst_esquecer();
  remapear(0);
  assert(listaVazia() == LISTA_VAZIA_MDB);
  assert(bibNPicks() == 0); // NO chips in empty state!
  estadoFoco = 1;
  keyPress(SDLK_RETURN);
  assert(biblioteca_pediu_mdblist() == 1);
  assert(biblioteca_pediu_mdblist() == 0);

  // B3-01/05/09 chips: Trakt has [My lists, Search, New list]; Nuvio has [Search, New list]; Pinned has 0!
  const char *json = "[{\"name\":\"Weekend\",\"privacy\":\"private\",\"item_count\":3,\"ids\":{\"trakt\":101}}]";
  assert(lst_ler_trakt(json, 0) == 1);
  fonte = FONTE_TRAKT; remapear(0);
  int chips[4];
  assert(bibListaTvChips(chips) == 3 && chips[0] == LCHIP_MINHAS && chips[1] == LCHIP_BUSCAR && chips[2] == LCHIP_NOVA);
  fonte = FONTE_FIXADAS; remapear(0);
  assert(bibListaTvChips(chips) == 0);

  puts("  [ok] B9 loading (never 0) & error Back exit, B1-05/B3-03 triggers & chips");
}

static void testB2FocusRestoreAndModeClocks(void) {
  resetBib();
  CatItem items[5] = {0};
  for (int i = 0; i < 5; i++) {
    snprintf(items[i].imdb, sizeof items[i].imdb, "tt100000%d", i + 1);
    snprintf(items[i].titulo, sizeof items[i].titulo, "Movie %d", i + 1);
    snprintf(items[i].tipo, sizeof items[i].tipo, "movie");
    items[i].naLista = 1;
    items[i].listaFontes = ~0u;
    items[i].fontes = CAT_FONTE_NUVIO;
  }
  cat_definir(items, 5);
  reconstruir();
  // First entry lands on the first title (B1-01); a key press ends that wait.
  step(16);
  assert(foco.fileira == gradeIni() && celulaEmFoco() == 0);
  focoInicialPendente = 0;
  // Focus cell 2 ("tt1000003") via D-pad / update cycle
  foco.fileira = BIB_FIL_GRADE;
  foco.coluna = 2;
  step(16);
  assert(celulaEmFoco() == 2);

  // Move "tt1000003" to index 4 and resume -> focus follows ID to index 4!
  CatItem reordered[5] = { items[0], items[1], items[3], items[4], items[2] };
  cat_definir(reordered, 5);
  biblioteca_retomar();
  assert(celulaEmFoco() == 4);

  // Remove "tt1000003" (last index 4 of 5 -> 4 items remain) -> vizinho06(4, 4) == 3!
  cat_definir(reordered, 4);
  biblioteca_retomar();
  assert(celulaEmFoco() == 3);

  // Mode transition separate clocks (B0-M1.1): OK on rail keeps focus on rail, both grids start together (fusion)
  foco.fileira = BIB_FIL_MODO;
  foco.coluna = MODO_ANDAMENTO;
  // Seed vistaAtual so remapear captures transition
  nVistaAtual = 1; vistaModo = MODO_PARAVER; vistaExibicao = VIS_CARTAZ;
  keyPress(SDLK_RETURN);
  assert(modo == MODO_ANDAMENTO && foco.fileira == BIB_FIL_MODO && foco.coluna == MODO_ANDAMENTO);
  assert(vistaTipo == 1);
  // A grade nova entra por cima da que sai: em nenhum instante a area esvazia.
  for (int q = 0; q < 20; q++) {
    step(16);
    float cobre = 1.0f - (1.0f - vistaVelhaA()) * (1.0f - vistaNovaA());
    assert(cobre > 0.7f);
  }
  assert(vistaNovaA() > 0.999f && vistaVelhaA() < 0.001f);

  puts("  [ok] B2 focus restore by ID + vizinho06 fallback + B0-M1.1 separate clocks");
}

static void testB4OpenListMorphEmptyGestoAndB503Desc(void) {
  resetBib();
  const char *json =
      "[{\"name\":\"Weekend\",\"description\":\"Short\",\"privacy\":\"private\","
      "  \"item_count\":4,\"ids\":{\"trakt\":501}}]";
  assert(lst_ler_trakt(json, 0) == 1);
  CatItem items[4] = {0};
  DescItemLista extras[4] = {0};
  for (int i = 0; i < 4; i++) {
    snprintf(items[i].imdb, sizeof items[i].imdb, "tt200000%d", i + 1);
    snprintf(items[i].titulo, sizeof items[i].titulo, "Film %d", i + 1);
    snprintf(items[i].tipo, sizeof items[i].tipo, "movie");
    extras[i].rank = i + 1;
    extras[i].itemId = 5001 + i;
  }
  lst_teste_itens(items, 4);
  lst_teste_extras(extras, 4);

  modo = MODO_LISTAS; fonte = FONTE_TRAKT; temAberta = 0;
  remapear(0);
  foco.fileira = BIB_FIL_GRADE; foco.coluna = 0;

  // B4-01/B4-05: open Trakt list on TV -> 7-col grid, initial focus on 1st title (NOT Pin!), morph active (500ms)
  abrirLista(0);
  assert(temAberta == 1 && listaAbertaTv() == 1 && modoLinha() == 0);
  assert(foco.fileira == 1 && foco.coluna == 0); // 1st title, NEVER Pin!
  assert(listaMorphAtivo == 1 && listaMorphAbrindo == 1);

  // Input blocked during morph (< 500ms)
  keyPress(SDLK_RIGHT);
  assert(foco.coluna == 0);

  // Back mid-morph reverses cleanly and closes back to mosaic!
  step(200);
  assert(listaMorphAtivo == 1 && listaMorphFase == 200u);
  keyPress(SDLK_ESCAPE);
  assert(listaMorphAtivo == 1 && listaMorphAbrindo == 0);
  step(200);
  assert(temAberta == 0 && listaMorphAtivo == 0);
  assert(foco.fileira == BIB_FIL_GRADE && foco.coluna == 0);

  // Reopen in reduced motion -> unlocks at 120ms!
  spyReduzido = 1;
  abrirLista(0);
  assert(listaMorphAtivo == 1);
  step(120);
  assert(listaMorphAtivo == 0 && temAberta == 1);
  spyReduzido = 0;

  // B4-07 Menu key on item inside open list calls ctx_abrir_item_lista!
  keyPress(SDLK_MENU);
  assert(spyCtxItemCalls == 1 && spyCtxItemPodeEditar == 1);

  // B5-03: 500-char UTF-8 description loaded via lst_descricao_completa into teclado_abrir_f06!
  // Build 500 UTF-8 characters (250 x "é" (2B) + 250 x "a" (1B) = 750 bytes, 500 chars)
  size_t off = 0;
  for (int i = 0; i < 250; i++) { spyDescCompletaTexto[off++] = (char)0xC3; spyDescCompletaTexto[off++] = (char)0xA9; }
  for (int i = 0; i < 250; i++) { spyDescCompletaTexto[off++] = 'a'; }
  spyDescCompletaTexto[off] = 0;
  abrirTecladoDescricao(&aberta);
  assert(spyDescCompletaCalls == 1);
  assert(spyTecF06Calls == 1 && spyTecF06Max == LST_DESC_CHARS_MAX);
  assert(strlen(spyTecF06Ini) == 750);

  // B4-02: empty open list hides Pin & Home and exposes biblioteca_pediu_explorar()!
  fecharAberta();
  lst_teste_itens(NULL, 0);
  lst_teste_extras(NULL, 0);
  spyReduzido = 1;
  abrirLista(0);
  step(120);
  assert(estadoListaVazia() == 1);
  {
    int ids[ACAO_MAX], na = acoesLista(ids);
    for (int i = 0; i < na; i++) assert(ids[i] != ACAO_FIXAR && ids[i] != ACAO_HOME);
  }
  assert(estadoFoco == 1);
  keyPress(SDLK_RETURN);
  assert(biblioteca_pediu_explorar() == 1);

  // gesto06: long hold OK opens ctx_abrir_cartaz_bib, and subsequent KEYUP does NOT leak into ABRIR06!
  fecharAberta();
  modo = MODO_PARAVER;
  cat_definir(items, 4);
  for (int i = 0; i < 4; i++) {
    CatItem c = *cat_item(i); c.naLista = 1; c.listaFontes = ~0u; c.fontes = CAT_FONTE_NUVIO;
    cat_atualizar_item(i, &c);
  }
  reconstruir();
  foco.fileira = BIB_FIL_GRADE; foco.coluna = 0;
  pedido = -1;
  keyDown(SDLK_RETURN);
  assert(gestoArmado == 1);
  spyHoldVenceu = 1;
  step(16);
  assert(spyCtxBibCalls == 1 && spyCtxBibIdx >= 0);
  assert(gestoArmado == 0 && okBloqueadoCamada == 1);
  // Release OK -> MUST NOT open detail (pedido stays -1)!
  keyUp(SDLK_RETURN);
  assert(pedido == -1 && okBloqueadoCamada == 0);

  puts("  [ok] B4-01/02/05/07 open list, B0-M2.1 morph+Back reverse, B5-03 500-char UTF-8, gesto06 zero leak");
}

int main(void) {
  puts("[f06_biblioteca]");
  testB1GeometryProgressAndWatched();
  testB105B3AndB9StatesAndTriggers();
  testB2FocusRestoreAndModeClocks();
  testB4OpenListMorphEmptyGestoAndB503Desc();
  puts("PASS f06_biblioteca");
  return 0;
}
