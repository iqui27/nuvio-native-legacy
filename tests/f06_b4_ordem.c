// Testes unitarios e ASan/UBSan para B4-06 Reordenacao Transacional (Ordem06).
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gfx.h"
#include "listas.h"
#include "listasescrita.h"

#define BIB_SEM_WEAK_F06
#define lstesc_ordenar       spy_lstesc_ordenar
#define lstesc_estado        spy_lstesc_estado
#define lstesc_qual          spy_lstesc_qual
#define lstesc_lista_id      spy_lstesc_lista_id
#define lstesc_consumir      spy_lstesc_consumir
#define perfis_ativo         spy_perfis_ativo
#define trakt_ativo          spy_trakt_ativo
#define trakt_recusada       spy_trakt_recusada
#define ajustes_animacoes_reduzidas spy_reduzido
#define lst_itens_carregando spy_lst_itens_carregando
#define lst_ordem_aplicar    spy_lst_ordem_aplicar
#define lst_descricao_completa spy_lst_descricao_completa
#define teclado_abrir_f06    spy_teclado_abrir_f06
#define ctx_abrir_cartaz_bib spy_ctx_abrir_cartaz_bib
#define ctx_abrir_item_lista spy_ctx_abrir_item_lista
#define ctx_pediu_item_lista_acao spy_ctx_pediu_item_lista_acao

static int spyPerfil = 1;
static int spyTrakt = 1;
static int spyRecusada = 0;
static int spyReduzido = 0;
static int spyCarregando = 0;

static int spyOrdCalls = 0;
static int spyOrdAccept = 1;
static long spyOrdListaId = 0;
static int spyOrdN = 0;
static long spyOrdIds[LST_ITENS_MAX];

static int spyEscEstado = LSTESC_OCIOSO;
static int spyEscQual = 0;
static long spyEscListaId = 0;
static int spyEscConsumirCalls = 0;

static int spyAplicarCalls = 0;
static int spyAplicarN = 0;
static long spyAplicarIds[LST_ITENS_MAX];

int spy_perfis_ativo(void) { return spyPerfil; }
int spy_trakt_ativo(void) { return spyTrakt; }
int spy_trakt_recusada(void) { return spyRecusada; }
int spy_reduzido(void) { return spyReduzido; }
int spy_lst_itens_carregando(void) { return spyCarregando; }

int spy_lstesc_ordenar(long listaId, const long *itemIds, int n) {
  spyOrdCalls++;
  spyOrdListaId = listaId;
  spyOrdN = n;
  if (n > 0 && n <= LST_ITENS_MAX)
    memcpy(spyOrdIds, itemIds, (size_t)n * sizeof(long));
  if (!spyOrdAccept) return 0;
  spyEscEstado = LSTESC_PENDENTE;
  spyEscQual = LSTESC_ORDENAR;
  spyEscListaId = listaId;
  return 1;
}
int spy_lstesc_estado(void) { return spyEscEstado; }
int spy_lstesc_qual(void) { return spyEscQual; }
long spy_lstesc_lista_id(void) { return spyEscListaId; }
int spy_lstesc_consumir(void) {
  int est = spyEscEstado;
  spyEscConsumirCalls++;
  spyEscEstado = LSTESC_OCIOSO;
  spyEscQual = 0;
  spyEscListaId = 0;
  return est;
}

// Spy implementations for Onda 0.5 / Trilha 1C symbols in this TU.
void spy_lst_ordem_aplicar(const long *ids, int n) {
  spyAplicarCalls++;
  spyAplicarN = n;
  if (n > 0 && n <= LST_ITENS_MAX)
    memcpy(spyAplicarIds, ids, (size_t)n * sizeof(long));
}
int spy_lst_descricao_completa(long traktId, char *dst, size_t n) {
  (void)traktId;
  if (dst && n) dst[0] = 0;
  return 0;
}
void spy_teclado_abrir_f06(const char *titulo, const char *dica, int maxChars,
                           const char *alfabeto, const char *inicial) {
  (void)titulo; (void)dica; (void)maxChars; (void)alfabeto; (void)inicial;
}
void spy_ctx_abrir_cartaz_bib(int indice, GfxRect r, const char *arte) {
  (void)indice; (void)r; (void)arte;
}
void spy_ctx_abrir_item_lista(const CatItem *item, const char *listaNome,
                              GfxRect cartaz, const char *arte, int podeEditar) {
  (void)item; (void)listaNome; (void)cartaz; (void)arte; (void)podeEditar;
}
int spy_ctx_pediu_item_lista_acao(void) { return 0; }

#include "../src/biblioteca.c"

static Uint32 nowMs = 1000u;

static void step(Uint32 dtMs) {
  nowMs += dtMs;
  biblioteca_atualizar((float)dtMs / 1000.0f, nowMs);
}

static void keyPress(SDL_Keycode sym) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  biblioteca_evento(&e);
  e.type = SDL_KEYUP;
  biblioteca_evento(&e);
}

static void seedItems(int n, int comItemIds) {
  CatItem items[32] = {0};
  DescItemLista extras[32] = {0};
  assert(n <= 32);
  for (int i = 0; i < n; i++) {
    snprintf(items[i].imdb, sizeof items[i].imdb, "tt%07d", 1000 + i);
    snprintf(items[i].titulo, sizeof items[i].titulo, "Title %d", i + 1);
    snprintf(items[i].tipo, sizeof items[i].tipo, "movie");
    extras[i].rank = i + 1;
    extras[i].itemId = comItemIds ? (101L + i) : 0L;
  }
  lst_teste_itens(items, n);
  lst_teste_extras(extras, n);
}

static void setupOpenTraktList(int totalDeclarado, int carregados, int comIds) {
  biblioteca_abrir_sessao();
  biblioteca_iniciar();
  spyPerfil = 1;
  spyTrakt = 1;
  spyRecusada = 0;
  spyReduzido = 0;
  spyCarregando = 0;
  spyOrdCalls = 0;
  spyOrdAccept = 1;
  spyEscEstado = LSTESC_OCIOSO;
  spyEscQual = 0;
  spyEscListaId = 0;
  spyEscConsumirCalls = 0;
  spyAplicarCalls = 0;
  spyAplicarN = 0;
  nowMs = 1000u;
  bibRelogioMs = nowMs;

  layout_modo_definir(0);
  modo = MODO_LISTAS;
  fonte = FONTE_TRAKT;
  listaTab = 0;
  temAberta = 1;
  abertaPropria = 1;
  memset(&aberta, 0, sizeof aberta);
  aberta.fonte = LST_TRAKT;
  aberta.propria = 1;
  aberta.traktId = 777;
  aberta.itens = totalDeclarado;
  snprintf(aberta.titulo, sizeof aberta.titulo, "Weekend");
  seedItems(carregados, comIds);
  remapear(0);
  foco.fileira = 1;
  foco.coluna = 0;
  step(16);
}

static void testPartialAndInvalidBlocked(void) {
  // 1. Lista parcial (aberta.itens=20, apenas 14 carregados): BLOQUEADA!
  setupOpenTraktList(20, 14, 1);
  assert(!entrarEdicaoOrdem(0));
  assert(edModo == ED_NADA && spyOrdCalls == 0);

  // 2. Lista ainda carregando: BLOQUEADA!
  setupOpenTraktList(14, 14, 1);
  spyCarregando = 1;
  assert(!entrarEdicaoOrdem(0));
  assert(edModo == ED_NADA && spyOrdCalls == 0);
  spyCarregando = 0;

  // 3. Lista com menos de 2 itens: BLOQUEADA!
  setupOpenTraktList(1, 1, 1);
  assert(!entrarEdicaoOrdem(0));
  assert(edModo == ED_NADA && spyOrdCalls == 0);

  // 4. Lista sem itemIds completos (lst_ordem_ids() < lst_itens_n()): BLOQUEADA!
  setupOpenTraktList(14, 14, 0);
  assert(!entrarEdicaoOrdem(0));
  assert(edModo == ED_NADA && spyOrdCalls == 0);

  // 5. Lista nao propria / Nuvio: BLOQUEADA!
  setupOpenTraktList(14, 14, 1);
  abertaPropria = 0;
  assert(!entrarEdicaoOrdem(0));
  assert(edModo == ED_NADA && spyOrdCalls == 0);

  puts("  [ok] partial/loading/<2/missing-id/non-own lists blocked");
}

static void testTransactionalMoveCancelAndCommit(void) {
  setupOpenTraktList(14, 14, 1);
  assert(entrarEdicaoOrdem(0) == 1);
  assert(edModo == ED_ORDEM);
  assert(nAcoes() == 1);
  assert(ordem06.n == 14 && ordem06.alto == 0 && ordem06.pendente == 0);
  assert(foco.fileira == 1 && foco.coluna == 0);

  // Pick item 0
  keyPress(SDLK_RETURN);
  assert(ordem06.alto == 1 && ordemPega == 0 && ordem06.origem == 0 && ordem06.pos == 0);
  assert(spyOrdCalls == 0);

  // Clamp at left edge
  keyPress(SDLK_LEFT);
  assert(ordem06.pos == 0 && foco.fileira == 1 && foco.coluna == 0);

  // Move right twice (+1, +1) -> pos 2
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RIGHT);
  assert(ordem06.pos == 2 && ordemPega == 2);
  assert(foco.fileira == 1 && foco.coluna == 2);
  assert(ordem06.previa[0] == 102 && ordem06.previa[1] == 103 && ordem06.previa[2] == 101);
  assert(spyAplicarIds[2] == 101);
  assert(spyOrdCalls == 0);

  // Move down (+7) -> pos 9 (row 1, col 2)
  keyPress(SDLK_DOWN);
  assert(ordem06.pos == 9 && foco.fileira == 2 && foco.coluna == 2);
  assert(ordem06.previa[9] == 101);
  assert(spyAplicarIds[9] == 101);

  // Move down again -> clamped to n-1 = 13 (row 1, col 6)
  keyPress(SDLK_DOWN);
  assert(ordem06.pos == 13 && foco.fileira == 2 && foco.coluna == 6);
  assert(ordem06.previa[13] == 101);

  // Move up (-7) -> pos 6 (row 0, col 6)
  keyPress(SDLK_UP);
  assert(ordem06.pos == 6 && foco.fileira == 1 && foco.coluna == 6);

  // Move up again -> clamped to 0
  keyPress(SDLK_UP);
  assert(ordem06.pos == 0 && foco.fileira == 1 && foco.coluna == 0);
  assert(spyOrdCalls == 0);

  // Move right 3 -> pos 3, then press Back -> cancels with 0 HTTP & restores origin!
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RIGHT);
  assert(ordem06.pos == 3 && ordem06.previa[3] == 101);
  keyPress(SDLK_ESCAPE);
  assert(ordem06.alto == 0 && ordemPega == -1 && edModo == ED_ORDEM);
  assert(spyOrdCalls == 0);
  assert(ordem06.pos == 0 && foco.fileira == 1 && foco.coluna == 0);
  assert(spyAplicarIds[0] == 101 && spyAplicarIds[1] == 102);

  // Pick item 1, move right, move back left, drop OK -> net unchanged -> 0 HTTP!
  keyPress(SDLK_RIGHT);
  assert(foco.fileira == 1 && foco.coluna == 1);
  keyPress(SDLK_RETURN);
  assert(ordem06.alto == 1 && ordem06.origem == 1);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_LEFT);
  keyPress(SDLK_RETURN);
  assert(ordem06.alto == 0 && ordem06.pendente == 0 && spyOrdCalls == 0);

  // Synchronous refusal -> resposta06(&ordem06, 0) + restore base!
  spyOrdAccept = 0;
  keyPress(SDLK_RETURN);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(spyOrdCalls == 1 && ordem06.pendente == 0 && ordem06.alto == 0);
  assert(ordem06.base[0] == 101 && ordem06.base[1] == 102 && spyAplicarIds[1] == 102);
  assert(foco.fileira == 1 && foco.coluna == 1);

  // Async failure -> restores base + focus back to origin!
  spyOrdAccept = 1;
  keyPress(SDLK_RETURN);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(spyOrdCalls == 2 && ordem06.pendente == 1 && escrevendo == 1);
  assert(spyOrdListaId == 777 && spyOrdN == 14 && spyOrdIds[1] == 103 && spyOrdIds[2] == 102);

  // While pending, attempting to pick another item does nothing!
  keyPress(SDLK_RETURN);
  assert(ordem06.alto == 0 && spyOrdCalls == 2);

  spyEscEstado = LSTESC_FALHA;
  step(16);
  assert(spyEscConsumirCalls == 1);
  assert(ordem06.pendente == 0 && escrevendo == 0);
  assert(ordem06.base[1] == 102 && ordem06.base[2] == 103);
  assert(spyAplicarIds[1] == 102 && spyAplicarIds[2] == 103);
  assert(foco.fileira == 1 && foco.coluna == 1);

  // Async success -> commits base, applies order, and Done does NOT resend!
  keyPress(SDLK_RETURN);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(spyOrdCalls == 3 && ordem06.pendente == 1);
  spyEscEstado = LSTESC_OK;
  step(16);
  assert(spyEscConsumirCalls == 2);
  assert(ordem06.pendente == 0 && escrevendo == 0);
  assert(ordem06.base[1] == 103 && ordem06.base[2] == 102);
  assert(spyAplicarIds[1] == 103 && spyAplicarIds[2] == 102);

  // Navigate Up to Done action (row 0, col 0) and press OK -> exits without sending!
  keyPress(SDLK_UP);
  assert(foco.fileira == 0 && foco.coluna == 0);
  keyPress(SDLK_RETURN);
  assert(edModo == ED_NADA);
  assert(spyOrdCalls == 3); // ZERO resend on Done!

  puts("  [ok] H/V moves, Back cancel (0 HTTP), no-op OK (0 HTTP), sync refusal, fail rollback, ok commit, Done (0 resend)");
}

static void testStaleResponseDiscarded(void) {
  // Wrong list ID response discarded
  setupOpenTraktList(14, 14, 1);
  assert(entrarEdicaoOrdem(0) == 1);
  keyPress(SDLK_RETURN);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(spyOrdCalls == 1 && ordem06.pendente == 1);

  spyEscListaId = 9999; // stale list!
  spyEscEstado = LSTESC_OK;
  step(16);
  assert(spyEscConsumirCalls == 1);
  assert(ordem06.pendente == 0 && escrevendo == 0);
  assert(ordem06.base[0] == 101 && ordem06.base[1] == 102); // NOT mutated by stale list!

  // Profile switch while write in flight -> response discarded!
  assert(ordem06.alto == 0);
  keyPress(SDLK_RETURN);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(spyOrdCalls == 2 && ordem06.pendente == 1);

  spyPerfil = 2;
  spyEscListaId = 777;
  spyEscEstado = LSTESC_OK;
  step(16);
  assert(spyEscConsumirCalls == 2);
  assert(ordem06.pendente == 0 && escrevendo == 0);
  assert(ordem06.base[0] == 101 && ordem06.base[1] == 102); // NOT mutated across profiles!

  puts("  [ok] stale responses from another list or profile discarded");
}

static void testLiftedGeometryNeverMultiplies(void) {
  GfxRect base = { 120.0f, 272.0f, 214.0f, 321.0f };
  // Normal focus (1.08x)
  GfxRect rFoco = bibCartazRectVisual(base, 1.0f, 0.0f, 0);
  assert(fabsf(rFoco.w - 231.12f) < 0.05f);
  assert(fabsf(rFoco.h - 346.68f) < 0.05f);
  assert(fabsf(rFoco.x - 111.44f) < 0.05f);
  assert(fabsf(rFoco.y - 259.16f) < 0.05f);

  // Lifted B4-06 (OGQw7): exact (107, 243) 240x360 (NEVER 1.08 * 1.12 = 259x389!)
  GfxRect rLift = bibCartazRectVisual(base, 1.0f, 1.0f, 0);
  assert(fabsf(rLift.x - 107.0f) < 0.05f);
  assert(fabsf(rLift.y - 243.0f) < 0.05f);
  assert(fabsf(rLift.w - 240.0f) < 0.05f);
  assert(fabsf(rLift.h - 360.0f) < 0.05f);

  // Reduced motion: scale stays 1.0x (no geometric growth!)
  GfxRect rRedFoco = bibCartazRectVisual(base, 1.0f, 0.0f, 1);
  GfxRect rRedLift = bibCartazRectVisual(base, 1.0f, 1.0f, 1);
  assert(fabsf(rRedFoco.w - 214.0f) < 0.01f && fabsf(rRedFoco.h - 321.0f) < 0.01f);
  assert(fabsf(rRedLift.w - 214.0f) < 0.01f && fabsf(rRedLift.h - 321.0f) < 0.01f);
  assert(fabsf(rRedLift.x - 120.0f) < 0.01f && fabsf(rRedLift.y - 272.0f) < 0.01f);

  puts("  [ok] B4-06 lifted geometry (107,243) 240x360 (never 1.08*1.12) & reduced motion 1.0x");
}

int main(void) {
  puts("[f06_b4_ordem]");
  testPartialAndInvalidBlocked();
  testTransactionalMoveCancelAndCommit();
  testStaleResponseDiscarded();
  testLiftedGeometryNeverMultiplies();
  puts("PASS f06_b4_ordem");
  return 0;
}
