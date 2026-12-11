// Unit & regression tests for F06 Lote 2: List Context Menu (jP8mI / inFMr),
// connected Share/Options/Delete modals (bQDPy / E5XM14 / j8erx / Xg8i9),
// lst_url_publica fallback, and Devin Review Fixes 1 & 3.
#include "../src/biblioteca.c"
#include "listasescrita.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int envCalls;
static char envMetodo[16], envUrl[256], envCorpo[1024];
static int envStatus = 200;

static int mockEnvio(const char *metodo, const char *url, const char *corpo, char **resp) {
  envCalls++;
  snprintf(envMetodo, sizeof envMetodo, "%s", metodo ? metodo : "");
  snprintf(envUrl, sizeof envUrl, "%s", url ? url : "");
  snprintf(envCorpo, sizeof envCorpo, "%s", corpo ? corpo : "");
  if (resp) *resp = strdup("{}");
  return envStatus;
}

static void keyEvRep(Uint32 type, SDL_Keycode sym, Uint8 repeat) {
  SDL_Event e = {0};
  e.type = type;
  e.key.keysym.sym = sym;
  e.key.repeat = repeat;
  biblioteca_evento(&e);
}

static void keyEv(Uint32 type, SDL_Keycode sym) {
  keyEvRep(type, sym, 0);
}

static void ctxKey(Uint32 type, SDL_Keycode sym) {
  SDL_Event e = {0};
  e.type = type;
  e.key.keysym.sym = sym;
  ctx_evento(&e);
}

static void tickBib(int steps) {
  for (int i = 0; i < steps; i++) biblioteca_atualizar(1.0f / 60.0f, 1000u + (Uint32)i * 16u);
}

static void seedMockItems(void) {
  CatItem items[2] = {0};
  DescItemLista extras[2] = {0};
  snprintf(items[0].imdb, sizeof items[0].imdb, "tt0111161");
  snprintf(items[0].titulo, sizeof items[0].titulo, "The Shawshank Redemption");
  snprintf(items[0].tipo, sizeof items[0].tipo, "movie");
  snprintf(items[1].imdb, sizeof items[1].imdb, "tt0468569");
  snprintf(items[1].titulo, sizeof items[1].titulo, "The Dark Knight");
  snprintf(items[1].tipo, sizeof items[1].tipo, "movie");
  extras[0].itemId = 1001; extras[0].rank = 1;
  extras[1].itemId = 1002; extras[1].rank = 2;
  lst_teste_itens(items, 2);
  lst_teste_extras(extras, 2);
}

static void testUrlPublicaAndCtxMenu(void) {
  char url[256];
  LstLista privOwn = {0};
  privOwn.fonte = LST_TRAKT;
  privOwn.propria = 1;
  privOwn.traktId = 42;
  privOwn.privada = 1;
  snprintf(privOwn.titulo, sizeof privOwn.titulo, "Weekend");

  LstLista pubOther = {0};
  pubOther.fonte = LST_TRAKT;
  pubOther.propria = 0;
  pubOther.traktId = 99;
  pubOther.privada = 0;
  snprintf(pubOther.titulo, sizeof pubOther.titulo, "Public Pick");

  LstLista pubWithSlug = pubOther;
  snprintf(pubWithSlug.autorSlug, sizeof pubWithSlug.autorSlug, "iqui27");
  snprintf(pubWithSlug.slug, sizeof pubWithSlug.slug, "horror-80s");

  LstLista nuvioList = {0};
  nuvioList.fonte = LST_NUVIO;
  snprintf(nuvioList.colId, sizeof nuvioList.colId, "col_1");
  snprintf(nuvioList.titulo, sizeof nuvioList.titulo, "Marvel");

  LstLista simklList = {0};
  simklList.fonte = LST_SIMKL;
  snprintf(simklList.estado, sizeof simklList.estado, "plantowatch");
  snprintf(simklList.titulo, sizeof simklList.titulo, "Plan to watch");

  // 1. lst_url_publica checks
  assert(!lst_url_publica(&privOwn, url, sizeof url));
  assert(!lst_url_publica(&nuvioList, url, sizeof url));
  assert(!lst_url_publica(&simklList, url, sizeof url));
  assert(!lst_url_publica(&pubOther, url, 0));
  assert(lst_url_publica(&pubOther, url, sizeof url) == 1);
  assert(strcmp(url, "https://trakt.tv/lists/99") == 0);
  assert(lst_url_publica(&pubWithSlug, url, sizeof url) == 1);
  assert(strcmp(url, "https://trakt.tv/users/iqui27/lists/horror-80s") == 0);

  // 2. jP8mI / inFMr context menu for own private Trakt list:
  // Order: [0] Abrir, [1] Fixar, [2] Home, [3] Compartilhar, [4] Opcoes
  ctx_abrir_lista(&privOwn, (GfxRect){0, 0, 100, 100}, NULL);
  ctxKey(SDL_KEYUP, SDLK_RETURN);
  for (int i = 0; i < 3; i++) ctxKey(SDL_KEYDOWN, SDLK_DOWN);
  ctxKey(SDL_KEYDOWN, SDLK_RETURN);
  assert(ctx_pediu_lista_compartilhar() == 1);
  assert(ctx_pediu_lista_compartilhar() == 0);
  assert(!ctx_pediu_lista_opcoes());

  ctx_abrir_lista(&privOwn, (GfxRect){0, 0, 100, 100}, NULL);
  ctxKey(SDL_KEYUP, SDLK_RETURN);
  for (int i = 0; i < 4; i++) ctxKey(SDL_KEYDOWN, SDLK_DOWN);
  ctxKey(SDL_KEYDOWN, SDLK_RETURN);
  assert(ctx_pediu_lista_opcoes() == 1);
  assert(ctx_pediu_lista_opcoes() == 0);
  assert(!ctx_pediu_lista_compartilhar());

  // 3. Non-own public Trakt list has Share, but does NOT have Options
  ctx_abrir_lista(&pubOther, (GfxRect){0, 0, 100, 100}, NULL);
  ctxKey(SDL_KEYUP, SDLK_RETURN);
  for (int i = 0; i < 5; i++) ctxKey(SDL_KEYDOWN, SDLK_DOWN);
  ctxKey(SDL_KEYDOWN, SDLK_RETURN);
  assert(ctx_pediu_lista_compartilhar() == 1);
  assert(!ctx_pediu_lista_opcoes());

  // 4. NUVIO & SIMKL do not expose fake Share/Options actions (LOTES.md:111)
  ctx_abrir_lista(&nuvioList, (GfxRect){0, 0, 100, 100}, NULL);
  ctxKey(SDL_KEYUP, SDLK_RETURN);
  for (int i = 0; i < 6; i++) ctxKey(SDL_KEYDOWN, SDLK_DOWN);
  ctxKey(SDL_KEYDOWN, SDLK_RETURN);
  assert(!ctx_pediu_lista_compartilhar() && !ctx_pediu_lista_opcoes());

  ctx_abrir_lista(&simklList, (GfxRect){0, 0, 100, 100}, NULL);
  ctxKey(SDL_KEYUP, SDLK_RETURN);
  for (int i = 0; i < 6; i++) ctxKey(SDL_KEYDOWN, SDLK_DOWN);
  ctxKey(SDL_KEYDOWN, SDLK_RETURN);
  assert(!ctx_pediu_lista_compartilhar() && !ctx_pediu_lista_opcoes());
  puts("  [ok] lst_url_publica & jP8mI/inFMr ctxmenu actions");
}

static void testShareAndOptionsModals(void) {
  const char *json =
      "["
      "  {\"name\":\"For the weekend\",\"description\":\"Friday picks\",\"privacy\":\"private\","
      "   \"item_count\":2,\"user\":{\"username\":\"ana\",\"ids\":{\"slug\":\"\"}},"
      "   \"ids\":{\"trakt\":101,\"slug\":\"\"}},"
      "  {\"name\":\"80s Horror\",\"description\":\"Cult\",\"privacy\":\"public\","
      "   \"item_count\":34,\"user\":{\"username\":\"ana\",\"ids\":{\"slug\":\"ana\"}},"
      "   \"ids\":{\"trakt\":202,\"slug\":\"80s-horror\"}}"
      "]";
  assert(lst_ler_trakt(json, 0) == 2);
  modo = MODO_LISTAS;
  fonte = FONTE_TRAKT;
  listaTab = 0;
  temAberta = 0;
  remapear(0);

  // Open Share via ctxmenu on private list #0 (bQDPy)
  ctxListaIdx = 0;
  ctx_abrir_lista(lst_lista(0), (GfxRect){0, 0, 100, 100}, NULL);
  ctxKey(SDL_KEYUP, SDLK_RETURN);
  for (int i = 0; i < 3; i++) ctxKey(SDL_KEYDOWN, SDLK_DOWN);
  ctxKey(SDL_KEYDOWN, SDLK_RETURN);
  tickBib(2);
  assert(compartilha == 1 && compartilhaPrivada == 1 && compartilhaSel == 0);

  // Pressing Esc/Cancel leaves list private with 0 requests
  envCalls = 0;
  keyEv(SDL_KEYDOWN, SDLK_RETURN);
  assert(compartilha == 0 && envCalls == 0);

  // Reopen Share -> Right (Make public) -> OK -> transitions automatically to QR modal (E5XM14)
  ctxListaIdx = 0;
  ctx_abrir_lista(lst_lista(0), (GfxRect){0, 0, 100, 100}, NULL);
  ctxKey(SDL_KEYUP, SDLK_RETURN);
  for (int i = 0; i < 3; i++) ctxKey(SDL_KEYDOWN, SDLK_DOWN);
  ctxKey(SDL_KEYDOWN, SDLK_RETURN);
  tickBib(2);
  assert(compartilha == 1 && compartilhaPrivada == 1 && compartilhaSel == 0);
  keyEv(SDL_KEYDOWN, SDLK_RIGHT);
  assert(compartilhaSel == 1);
  keyEv(SDL_KEYDOWN, SDLK_RETURN);
  assert(compartilha == 0 && compartilhaAposPub == 1 && escrevendo == 1);
  lstesc_teste_esperar();
  assert(envCalls == 1 && strcmp(envMetodo, "PUT") == 0);
  assert(strcmp(envUrl, "https://api.trakt.tv/users/me/lists/101") == 0);
  assert(strcmp(envCorpo, "{\"privacy\":\"public\"}") == 0);
  tickBib(2);
  assert(compartilha == 1 && compartilhaPrivada == 0);
  assert(strcmp(urlLista, "https://trakt.tv/lists/101") == 0);
  assert(lst_lista(0) && lst_lista(0)->privada == 0);
  // F06L2-05: QR modal E5XM14 must ignore D-pad arrows and repeat Enter, closing only on OK/Back.
  keyEv(SDL_KEYDOWN, SDLK_UP);
  assert(compartilha == 1);
  keyEv(SDL_KEYDOWN, SDLK_DOWN);
  assert(compartilha == 1);
  keyEv(SDL_KEYDOWN, SDLK_LEFT);
  assert(compartilha == 1);
  keyEv(SDL_KEYDOWN, SDLK_RIGHT);
  assert(compartilha == 1);
  keyEvRep(SDL_KEYDOWN, SDLK_RETURN, 1);
  assert(compartilha == 1);
  keyEv(SDL_KEYDOWN, SDLK_RETURN);
  assert(compartilha == 0);
  abrirCompartilharLista(lst_lista(0), 0);
  assert(compartilha == 1 && compartilhaPrivada == 0);
  keyEv(SDL_KEYDOWN, SDLK_LEFT);
  keyEv(SDL_KEYDOWN, SDLK_RIGHT);
  assert(compartilha == 1);
  keyEv(SDL_KEYDOWN, SDLK_ESCAPE);
  assert(compartilha == 0);
  abrirCompartilharLista(lst_lista(0), 0);
  assert(compartilha == 1 && compartilhaPrivada == 0);
  keyEv(SDL_KEYDOWN, SDLK_AC_BACK);
  assert(compartilha == 0);

  // Open List Options (j8erx) directly from grid (!temAberta)
  envCalls = 0;
  ctxListaIdx = 0;
  ctx_abrir_lista(lst_lista(0), (GfxRect){0, 0, 100, 100}, NULL);
  ctxKey(SDL_KEYUP, SDLK_RETURN);
  for (int i = 0; i < 4; i++) ctxKey(SDL_KEYDOWN, SDLK_DOWN);
  ctxKey(SDL_KEYDOWN, SDLK_RETURN);
  tickBib(2);
  assert(!temAberta && opcoesLista == 1 && opcoesListaSel == 0 && modalLista.traktId == 101);

  // Option 0: Rename
  keyEv(SDL_KEYDOWN, SDLK_RETURN);
  assert(opcoesLista == 0 && teclado_aberto() && tecPara == TEC_RENOMEAR);
  keyEv(SDL_KEYDOWN, SDLK_ESCAPE);
  assert(!teclado_aberto());
  tickBib(1);
  tecladoPronto(TEC_RENOMEAR, "Weekend Updated");
  lstesc_teste_esperar();
  tickBib(2);
  assert(strcmp(envCorpo, "{\"name\":\"Weekend Updated\"}") == 0);
  assert(lst_lista(0) && strcmp(lst_lista(0)->titulo, "Weekend Updated") == 0);

  // Option 1: Description
  abrirOpcoesLista(lst_lista(0), 0);
  assert(opcoesLista == 1 && opcoesListaSel == 0);
  keyEv(SDL_KEYDOWN, SDLK_DOWN);
  assert(opcoesListaSel == 1);
  keyEv(SDL_KEYDOWN, SDLK_RETURN);
  assert(opcoesLista == 0 && teclado_aberto() && tecPara == TEC_DESC);
  keyEv(SDL_KEYDOWN, SDLK_ESCAPE);
  tickBib(1);
  tecladoPronto(TEC_DESC, "New desc");
  lstesc_teste_esperar();
  tickBib(2);
  assert(strcmp(envCorpo, "{\"description\":\"New desc\"}") == 0);

  // Option 2: Toggle Privacy back to private while keeping Options modal open
  abrirOpcoesLista(lst_lista(0), 0);
  keyEv(SDL_KEYDOWN, SDLK_DOWN);
  keyEv(SDL_KEYDOWN, SDLK_DOWN);
  assert(opcoesListaSel == 2 && modalLista.privada == 0);
  keyEv(SDL_KEYDOWN, SDLK_RETURN);
  lstesc_teste_esperar();
  tickBib(2);
  assert(opcoesLista == 1 && modalLista.privada == 1);
  assert(strcmp(envCorpo, "{\"privacy\":\"private\"}") == 0);

  // Option 3: Edit order opens list cleanly and starts ED_ORDEM
  keyEv(SDL_KEYDOWN, SDLK_DOWN);
  assert(opcoesListaSel == 3);
  keyEv(SDL_KEYDOWN, SDLK_RETURN);
  assert(opcoesLista == 0 && temAberta == 1 && ordemAoCarregar == 1);
  tickBib(2);
  assert(ordemAoCarregar == 0 && edModo == ED_ORDEM);
  fecharAberta();
  assert(!temAberta);

  // Option 4: Delete opens Xg8i9 with Cancel focused by default (sel == 0)
  LstLista alvo = *lst_lista(0);
  lst_alternar_fixada(&alvo);
  assert(lst_fixada(&alvo));
  abrirOpcoesLista(lst_lista(0), 0);
  for (int i = 0; i < 4; i++) keyEv(SDL_KEYDOWN, SDLK_DOWN);
  assert(opcoesListaSel == 4);
  keyEv(SDL_KEYDOWN, SDLK_RETURN);
  assert(opcoesLista == 0 && apagarConfirm == 1 && apagarConfirmSel == 0);
  int callsBeforeCancel = envCalls;
  keyEv(SDL_KEYDOWN, SDLK_RETURN);
  assert(apagarConfirm == 0 && envCalls == callsBeforeCancel);

  // Confirm delete (RIGHT -> OK)
  abrirConfirmApagar(lst_lista(0), 0);
  assert(apagarConfirm == 1 && apagarConfirmSel == 0);
  keyEv(SDL_KEYDOWN, SDLK_RIGHT);
  assert(apagarConfirmSel == 1);
  keyEv(SDL_KEYDOWN, SDLK_RETURN);
  assert(apagarConfirm == 0 && escrevendo == 1);
  lstesc_teste_esperar();
  assert(strcmp(envMetodo, "DELETE") == 0);
  assert(strcmp(envUrl, "https://api.trakt.tv/users/me/lists/101") == 0);
  trakt_esquecer();
  tickBib(2);
  assert(lst_n() == 0 && !lst_fixada(&alvo));
  puts("  [ok] bQDPy -> E5XM14, j8erx, and Xg8i9 modals");
}

static void testDevinRegressions(void) {
  // Devin Bug 1: Watchlist sync failure with saved items must allow Down to grid and Up back to Retry
  trakt_definir("tok-teste", "cid-teste");
  layout_modo_definir(0);
  layout_tela_definir(1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  biblioteca_abrir_sessao();
  modo = MODO_PARAVER;
  temAberta = 0;
  origem = ORIG_TODAS;
  serverFilter = -1;
  bibWatchlist = DESC_WATCHLIST_FALHOU;
  remapear(0);
  totalModo = 4;
  nFiltro = 4;
  nCelulas = 4;
  focoPilula = focoOrigem = 0;
  estadoFoco = 1;
  foco.fileira = BIB_FIL_MODO;
  foco.coluna = MODO_PARAVER;

  assert(bibWatchlistFalhou() && estadoAcionavel());
  keyEv(SDL_KEYDOWN, SDLK_DOWN);
  assert(estadoFoco == 0 && foco.fileira == BIB_FIL_GRADE);
  keyEv(SDL_KEYDOWN, SDLK_UP);
  assert(estadoFoco == 1 && foco.fileira == BIB_FIL_MODO);

  // Devin Bug 3: ponteiroPicker("Buscar") while estadoFoco == 1 clears estadoFoco
  bibWatchlist = DESC_WATCHLIST_INATIVA;
  modo = MODO_LISTAS;
  fonte = FONTE_MDBLIST;
  nCelulas = 0;
  totalModo = 0;
  remapear(0);
  estadoFoco = 1;
  foco.fileira = BIB_FIL_PICK;
  pickSel = 0;
  ponteiroPicker(BIB_N_LISTA_TAB, 0);
  assert(estadoFoco == 0 && pickSel == BIB_N_LISTA_TAB);
  keyEv(SDL_KEYDOWN, SDLK_RETURN);
  assert(teclado_aberto() && tecPara == TEC_BUSCA);
  keyEv(SDL_KEYDOWN, SDLK_ESCAPE);
  assert(!teclado_aberto());
  puts("  [ok] Devin Review Bug 1 & Bug 3 regressions");
}

static void testPolishRegressions(void) {
  char buf[96];
  // F06L2-03: Watchlist failure status avoids "0 min ago" when < 1 min and uses "Trakt · offline" when !totalModo.
  assert(dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\n"));
  ajustes_dir(dados_dir());
  totalModo = 4;
  bibWatchlistOk = 10000u;
  bibWatchlistStatusTexto(15000u, buf, sizeof buf);
  assert(strstr(buf, "0 min") == NULL);
  assert(strcmp(buf, i18n("Trakt · cópia salva")) == 0);
  bibWatchlistStatusTexto(10000u + 5u * 60000u, buf, sizeof buf);
  assert(strstr(buf, "5 min") != NULL);
  bibWatchlistStatusTexto(10000u + 125u * 60000u, buf, sizeof buf);
  assert(strstr(buf, "2 h") != NULL);
  totalModo = 0;
  bibWatchlistStatusTexto(15000u, buf, sizeof buf);
  assert(strcmp(buf, i18n("Trakt · offline")) == 0);

  assert(dados_gravar("ajustes.txt", "idioma 1\nidiomaAutoLocal 0\n"));
  ajustes_dir(dados_dir());
  totalModo = 4;
  bibWatchlistOk = 10000u;
  bibWatchlistStatusTexto(15000u, buf, sizeof buf);
  assert(strstr(buf, "0 min") == NULL);
  assert(strcmp(buf, "Trakt · saved copy") == 0);
  totalModo = 0;
  bibWatchlistStatusTexto(15000u, buf, sizeof buf);
  assert(strcmp(buf, "Trakt · offline") == 0);
  assert(dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\n"));
  ajustes_dir(dados_dir());

  // F06L2-04: ponteiroAcao and ponteiroCont clear estadoFoco.
  modo = MODO_LISTAS;
  temAberta = 1;
  aberta.fonte = LST_TRAKT;
  estadoFoco = 1;
  ponteiroAcao(0, 0);
  assert(estadoFoco == 0 && foco.fileira == 0 && foco.coluna == 0 && focoCont == 0);
  estadoFoco = 1;
  ponteiroCont(0, 0);
  assert(estadoFoco == 0 && foco.fileira == 0 && focoCont == 1);
  temAberta = 0;
  estadoFoco = 0;
  puts("  [ok] F06L2-03 & F06L2-04 polish regressions");
}

int main(void) {
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  dados_iniciar(dados);
  trakt_definir("tok-teste", "cid-teste");
  layout_modo_definir(0);
  layout_tela_definir(1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  lstesc_teste_envio(mockEnvio);
  biblioteca_abrir_sessao();
  assert(biblioteca_iniciar());
  seedMockItems();

  testUrlPublicaAndCtxMenu();
  testShareAndOptionsModals();
  testDevinRegressions();
  testPolishRegressions();

  trakt_esquecer();
  lst_teste_itens(NULL, 0);
  lstesc_teste_envio(NULL);
  puts("f06_lote2_listas_menu: PASS");
  return 0;
}
