// Testes unitarios e ASan/UBSan para B4-08, B4-09, B4-10, B4-11 (Modal06 + seguranca QR + trava 200 ms + vizinho06).
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gfx.h"
#include "listas.h"
#include "listasescrita.h"

#define BIB_SEM_WEAK_F06
#define lstesc_privacidade spy_lstesc_privacidade
#define lstesc_apagar      spy_lstesc_apagar
#define lstesc_estado      spy_lstesc_estado
#define lstesc_qual        spy_lstesc_qual
#define lstesc_lista_id    spy_lstesc_lista_id
#define lstesc_consumir    spy_lstesc_consumir
#define celb_qr_soltar     spy_celb_qr_soltar
#define lst_url_publica    spy_lst_url_publica
#define perfis_ativo       spy_perfis_ativo
#define trakt_ativo        spy_trakt_ativo
#define trakt_recusada     spy_trakt_recusada
#define ajustes_animacoes_reduzidas spy_reduzido
#define lst_pedir          spy_lst_pedir
#define lst_minhas_pedir   spy_lst_minhas_pedir
#define lst_carregando     spy_lst_carregando
#define lst_ordem_aplicar  spy_lst_ordem_aplicar
#define lst_descricao_completa spy_lst_descricao_completa
#define teclado_abrir_f06  spy_teclado_abrir_f06
#define ctx_abrir_cartaz_bib spy_ctx_abrir_cartaz_bib
#define ctx_abrir_item_lista spy_ctx_abrir_item_lista
#define ctx_pediu_item_lista_acao spy_ctx_pediu_item_lista_acao

static int spyPerfil = 1;
static int spyTrakt = 1;
static int spyRecusada = 0;
static int spyReduzido = 0;
static int spyLstCarregando = 0;
static int spyLstPedirCalls = 0;

static int spyPrivCalls = 0;
static int spyPrivNova = -1;
static long spyPrivListaId = 0;
static int spyPrivAccept = 1;

static int spyApagarCalls = 0;
static long spyApagarListaId = 0;
static int spyApagarAccept = 1;

static int spyEscEstado = LSTESC_OCIOSO;
static int spyEscQual = 0;
static long spyEscListaId = 0;
static int spyEscConsumirCalls = 0;

static int spyQrSoltarCalls = 0;
static int spyUrlCalls = 0;

int spy_perfis_ativo(void) { return spyPerfil; }
int spy_trakt_ativo(void) { return spyTrakt; }
int spy_trakt_recusada(void) { return spyRecusada; }
int spy_reduzido(void) { return spyReduzido; }
void spy_lst_pedir(LstFonte f) { (void)f; spyLstPedirCalls++; }
void spy_lst_minhas_pedir(void) {}
int spy_lst_carregando(void) { return spyLstCarregando; }

void spy_celb_qr_soltar(void) { spyQrSoltarCalls++; }

int spy_lst_url_publica(const LstLista *l, char *dst, size_t n) {
  spyUrlCalls++;
  if (!l || !dst || !n) return 0;
  if (l->fonte != LST_TRAKT || l->privada || l->traktId <= 0) {
    dst[0] = 0;
    return 0;
  }
  snprintf(dst, n, "https://trakt.tv/lists/%ld", l->traktId);
  return 1;
}

int spy_lstesc_privacidade(long listaId, int privada) {
  spyPrivCalls++;
  spyPrivListaId = listaId;
  spyPrivNova = privada;
  if (!spyPrivAccept) return 0;
  spyEscEstado = LSTESC_PENDENTE;
  spyEscQual = LSTESC_PRIVACIDADE;
  spyEscListaId = listaId;
  return 1;
}

int spy_lstesc_apagar(long listaId) {
  spyApagarCalls++;
  spyApagarListaId = listaId;
  if (!spyApagarAccept) return 0;
  spyEscEstado = LSTESC_PENDENTE;
  spyEscQual = LSTESC_APAGAR;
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

void spy_lst_ordem_aplicar(const long *ids, int n) { (void)ids; (void)n; }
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

static Uint32 nowMs = 5000u;

static void step(Uint32 dtMs) {
  nowMs += dtMs;
  biblioteca_atualizar((float)dtMs / 1000.0f, nowMs);
}

static void keyDownRep(SDL_Keycode sym, Uint8 rep) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  e.key.repeat = rep;
  biblioteca_evento(&e);
}

static void keyUp(SDL_Keycode sym) {
  SDL_Event e = {0};
  e.type = SDL_KEYUP;
  e.key.keysym.sym = sym;
  biblioteca_evento(&e);
}

static void keyPress(SDL_Keycode sym) {
  keyDownRep(sym, 0);
  keyUp(sym);
}

static void resetModaisTest(void) {
  biblioteca_abrir_sessao();
  biblioteca_iniciar();
  spyPerfil = 1;
  spyTrakt = 1;
  spyRecusada = 0;
  spyReduzido = 0;
  spyLstCarregando = 0;
  spyLstPedirCalls = 0;
  spyPrivCalls = 0;
  spyPrivNova = -1;
  spyPrivListaId = 0;
  spyPrivAccept = 1;
  spyApagarCalls = 0;
  spyApagarListaId = 0;
  spyApagarAccept = 1;
  spyEscEstado = LSTESC_OCIOSO;
  spyEscQual = 0;
  spyEscListaId = 0;
  spyEscConsumirCalls = 0;
  spyQrSoltarCalls = 0;
  spyUrlCalls = 0;
  nowMs = 5000u;
  bibRelogioMs = nowMs;
  layout_modo_definir(0);
  const char *json =
      "["
      "  {\"name\":\"For the weekend\",\"description\":\"Priv\",\"privacy\":\"private\","
      "   \"item_count\":4,\"user\":{\"username\":\"ana\",\"ids\":{\"slug\":\"ana\"}},"
      "   \"ids\":{\"trakt\":101,\"slug\":\"weekend\"}},"
      "  {\"name\":\"80s Horror\",\"description\":\"Pub\",\"privacy\":\"public\","
      "   \"item_count\":12,\"user\":{\"username\":\"ana\",\"ids\":{\"slug\":\"ana\"}},"
      "   \"ids\":{\"trakt\":102,\"slug\":\"horror\"}},"
      "  {\"name\":\"Sci-Fi\",\"description\":\"Priv\",\"privacy\":\"private\","
      "   \"item_count\":7,\"user\":{\"username\":\"ana\",\"ids\":{\"slug\":\"ana\"}},"
      "   \"ids\":{\"trakt\":103,\"slug\":\"scifi\"}}"
      "]";
  assert(lst_ler_trakt(json, 0) == 3);
  modo = MODO_LISTAS;
  fonte = FONTE_TRAKT;
  listaTab = 0;
  temAberta = 0;
  remapear(0);
  foco.fileira = BIB_FIL_GRADE;
  foco.coluna = 0;
  step(16);
}

static void testB409AndB411PrivacyAndQrSafety(void) {
  resetModaisTest();
  const LstLista *privL = lst_lista(0);
  assert(privL && privL->privada == 1 && privL->traktId == 101);

  // Open B4-09 while physical OK is STILL held down (simulating keydown that opened modal).
  modal06OkFisico = 1;
  abrirCompartilharLista(privL, 0);
  assert(modal06Ativo == 1 && modal06.tela == PRIVADA06 && modal06.secundario == 0);
  // SECURITY: URL/QR MUST NEVER be generated while list is private!
  assert(spyUrlCalls == 0);
  assert(urlLista[0] == 0);
  assert(!bibModal06UrlValida());
  assert(modal06.travado == 1);

  // Normal mode (< 200ms): BOTH Right and OK are blocked during 200ms entry!
  step(150);
  keyPress(SDLK_RIGHT);
  assert(modal06.secundario == 0);
  keyDownRep(SDLK_RETURN, 0);
  assert(spyPrivCalls == 0 && spyUrlCalls == 0);

  // Even after 250ms, repeat OK and held OK (before SOLTO06) are STILL blocked!
  step(100);
  keyPress(SDLK_RIGHT);
  assert(modal06.secundario == 1);
  keyDownRep(SDLK_RETURN, 1);
  assert(spyPrivCalls == 0 && spyUrlCalls == 0);
  keyDownRep(SDLK_RETURN, 0);
  assert(spyPrivCalls == 0 && spyUrlCalls == 0); // travado == 1 until keyup!

  // Release held OK (SOLTO06) -> unlocks held-key guard; now fresh OK dispatches 1x!
  keyUp(SDLK_RETURN);
  assert(modal06.travado == 0);
  keyPress(SDLK_RETURN);
  assert(spyPrivCalls == 1 && spyPrivListaId == 101 && spyPrivNova == 0);
  assert(modal06.pendente == PUBLICAR06);
  // STILL ZERO URL/QR generation while HTTP is pending!
  assert(spyUrlCalls == 0 && !bibModal06UrlValida());

  // Failure on Make public -> stays on PRIVADA06, safe focus Cancel (0), 0 URL!
  spyEscEstado = LSTESC_FALHA;
  step(16);
  assert(spyEscConsumirCalls == 1);
  assert(modal06Ativo == 1 && modal06.tela == PRIVADA06 && modal06.secundario == 0);
  assert(modal06.erro == 1 && modal06ErroMsg[0] != 0);
  assert(spyUrlCalls == 0 && !bibModal06UrlValida());

  // Retry Make public -> Succeeds -> URL generated ONLY NOW -> transitions to PUBLICA06!
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(spyPrivCalls == 2 && modal06.pendente == PUBLICAR06);
  spyEscEstado = LSTESC_OK;
  step(16);
  assert(spyEscConsumirCalls == 2);
  assert(modal06Ativo == 1 && modal06.tela == PUBLICA06 && modal06.secundario == 0);
  assert(spyUrlCalls == 1);
  assert(bibModal06UrlValida() == 1);
  assert(strcmp(urlLista, "https://trakt.tv/lists/101") == 0);
  {
    Pose06 pPub = pose06(&modal06, nowMs, bibModal06UrlValida());
    assert(pPub.x == 510 && pPub.y == 291 && pPub.w == 900 && pPub.h == 498);
    assert(pPub.qr == 1 && pPub.veu > 0.40f);
    assert(modal06.conteudo.ms == 120u); // 120ms crossfade keeping veil
  }

  // On PUBLICA06, wait >= 200ms, select "Make private" and confirm -> QR released IMMEDIATELY!
  step(220);
  int qrAntes = spyQrSoltarCalls;
  keyPress(SDLK_RIGHT);
  assert(modal06.secundario == 1);
  keyPress(SDLK_RETURN);
  assert(spyQrSoltarCalls > qrAntes); // celb_qr_soltar called immediately!
  assert(urlLista[0] == 0 && !bibModal06UrlValida());
  assert(spyPrivCalls == 3 && spyPrivNova == 1);
  assert(modal06.pendente == RESTRINGIR06);

  // Failure on Make private -> remote state uncertain: NEVER re-show old QR!
  spyEscEstado = LSTESC_FALHA;
  step(16);
  assert(modal06Ativo == 1 && modal06.tela == PUBLICA06 && modal06.secundario == 0);
  assert(modal06.erro == 1 && modal06UrlDuvida == 1 && !bibModal06UrlValida());

  // Retry Make private -> Succeeds -> returns to PRIVADA06 with 0 URL!
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  spyEscEstado = LSTESC_OK;
  step(16);
  assert(modal06Ativo == 1 && modal06.tela == PRIVADA06 && modal06.secundario == 0);
  assert(urlLista[0] == 0 && !bibModal06UrlValida());

  // Close with Back -> celb_qr_soltar + consumes input until terminou06 (140ms)
  int qrFecha = spyQrSoltarCalls;
  keyPress(SDLK_ESCAPE);
  assert(modal06.saindo == 1 && spyQrSoltarCalls > qrFecha);
  step(80);
  assert(modal06Ativo == 1); // still exiting
  step(80);
  assert(modal06Ativo == 0); // finished!

  // Open public list #1 (102) -> switch profile -> QR released & modal invalidated!
  resetModaisTest();
  const LstLista *pubL = lst_lista(1);
  assert(pubL && !pubL->privada && pubL->traktId == 102);
  abrirCompartilharLista(pubL, 0);
  assert(modal06Ativo == 1 && modal06.tela == PUBLICA06 && bibModal06UrlValida());
  int qrPerf = spyQrSoltarCalls;
  spyPerfil = 2;
  step(16);
  assert(modal06Ativo == 0 && urlLista[0] == 0 && spyQrSoltarCalls > qrPerf);

  puts("  [ok] B4-09/B4-11: zero QR before confirm+OK, immediate celb_qr_soltar, lock, error, profile switch");
}

static void testB410DeleteLockAndVizinho(void) {
  // 1. 200ms lock holds in BOTH normal AND reduced motion; Cancel/Back = 0 writes!
  for (int red = 0; red <= 1; red++) {
    resetModaisTest();
    spyReduzido = red;
    const LstLista *l1 = lst_lista(1);
    abrirConfirmApagar(l1, 0);
    assert(modal06Ativo == 1 && modal06.tela == EXCLUIR06 && modal06.secundario == 0);

    // At 150ms: reduced mode allows selecting Right (since >= 120ms) while OK
    // is STILL blocked until 200ms; normal mode blocks both until 200ms!
    step(150);
    keyPress(SDLK_RIGHT);
    assert(modal06.secundario == (red ? 1 : 0));
    keyPress(SDLK_RETURN);
    assert(spyApagarCalls == 0);

    // Back cancels with 0 writes!
    keyPress(SDLK_ESCAPE);
    assert(spyApagarCalls == 0 && modal06.saindo == 1);
    step(160);
    assert(modal06Ativo == 0);

    // Cancel button at >= 200ms -> 0 writes!
    abrirConfirmApagar(l1, 0);
    step(220);
    keyPress(SDLK_RETURN); // focus is Cancel (0)
    assert(spyApagarCalls == 0 && modal06.saindo == 1);
    step(160);
    assert(modal06Ativo == 0);
  }

  // 2. Delete failure keeps list & returns focus to Cancel (safe)
  resetModaisTest();
  foco.fileira = BIB_FIL_GRADE; foco.coluna = 1; // list 102 (middle of 3)
  abrirConfirmApagar(lst_lista(1), 0);
  step(220);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(spyApagarCalls == 1 && spyApagarListaId == 102 && modal06.pendente == APAGAR06);
  spyEscEstado = LSTESC_FALHA;
  step(16);
  assert(modal06Ativo == 1 && modal06.tela == EXCLUIR06 && modal06.secundario == 0);
  assert(modal06.erro == 1 && lst_n() == 3);

  // 3. Delete middle (pos 1 of 3) -> success -> lst_remover_local clears Trakt tab
  //    and triggers reload; when remaining 2 lists arrive, focus lands on vizinho06(1, 2) == 1!
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(spyApagarCalls == 2);
  spyEscEstado = LSTESC_OK;
  step(16);
  assert(modal06.saindo == 1);
  // Simulate refreshed Trakt list (2 remaining: 101, 103) arriving before exit completes
  assert(lst_ler_trakt(
      "[{\"name\":\"For the weekend\",\"privacy\":\"private\",\"item_count\":4,\"ids\":{\"trakt\":101}},"
      " {\"name\":\"Sci-Fi\",\"privacy\":\"private\",\"item_count\":7,\"ids\":{\"trakt\":103}}]", 0) == 2);
  step(160);
  assert(modal06Ativo == 0);
  assert(celulaEmFoco() == 1); // vizinho06(1, 2) == 1 (103)

  // 4. Delete last (pos 1 of 2) -> success -> deferred Trakt refresh arrives -> vizinho06(1, 1) == 0!
  abrirConfirmApagar(lst_lista(1), 0);
  step(220);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  spyEscEstado = LSTESC_OK;
  spyLstCarregando = 1;
  step(16);
  step(160);
  assert(modal06Ativo == 0 && vizinhoListaPendente == 1 && focoListaPendente == 1 && spyLstPedirCalls >= 1);
  assert(lst_ler_trakt(
      "[{\"name\":\"For the weekend\",\"privacy\":\"private\",\"item_count\":4,\"ids\":{\"trakt\":101}}]", 0) == 1);
  spyLstCarregando = 0;
  step(16);
  assert(celulaEmFoco() == 0 && vizinhoListaPendente == -1); // vizinho06(1, 1) == 0 (101)

  // 5. Delete sole remaining list (pos 0 of 1) -> 0 left -> focuses empty state!
  abrirConfirmApagar(lst_lista(0), 0);
  step(220);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  spyEscEstado = LSTESC_OK;
  step(16);
  step(160);
  assert(modal06Ativo == 0 && lst_n() == 0);
  assert(estadoFoco == 1);

  puts("  [ok] B4-10: 200ms lock (normal+reduced), Cancel/Back 0 writes, fail safe, vizinho06 (mid/last/empty)");
}

static void testB408OptionsToDeleteAndStaleProfile(void) {
  resetModaisTest();
  abrirOpcoesLista(lst_lista(0), 0);
  assert(opcoesLista == 1 && opcoesListaSel == 0); // Rename
  for (int i = 0; i < 4; i++) keyPress(SDLK_DOWN);
  assert(opcoesListaSel == 4); // Delete list
  keyPress(SDLK_RETURN);
  assert(opcoesLista == 0 && modal06Ativo == 1 && modal06.tela == EXCLUIR06);

  // Trigger delete, then switch profile while HTTP is in flight -> stale response discarded!
  step(220);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(spyApagarCalls == 1 && escrevendo == 1);
  spyPerfil = 2;
  spyEscEstado = LSTESC_OK;
  step(16);
  assert(modal06Ativo == 0 && escrevendo == 0 && spyEscConsumirCalls == 1);
  assert(lst_n() == 3); // stale response from profile 1 did NOT delete profile 2's list!

  puts("  [ok] B4-08 Options -> B4-10 transition & stale cross-profile response discarded");
}

static void sendWindowEvent(Uint8 winEv) {
  SDL_Event e = {0};
  e.type = SDL_WINDOWEVENT;
  e.window.event = winEv;
  biblioteca_evento(&e);
}

static void testFocusLostUnlocksModal06(void) {
  const Uint8 evs[3] = {
    SDL_WINDOWEVENT_FOCUS_LOST,
    SDL_WINDOWEVENT_HIDDEN,
    SDL_WINDOWEVENT_MINIMIZED
  };
  for (int i = 0; i < 3; i++) {
    resetModaisTest();
    const LstLista *privL = lst_lista(0);
    assert(privL && privL->privada == 1 && privL->traktId == 101);

    // Abrir Compartilhar com OK fisico pressionado -> modal06.travado == 1.
    modal06OkFisico = 1;
    abrirCompartilharLista(privL, 0);
    assert(modal06Ativo == 1 && modal06.tela == PRIVADA06 && modal06.travado == 1);

    // Avancar 250 ms (janela de entrada 200 ms encerrada, mas tecla fisica ainda presa).
    step(250);
    // Janela perde foco / esconde / minimiza (KEYUP ocorre fora da janela e nunca chega).
    sendWindowEvent(evs[i]);
    assert(spyPrivCalls == 0 && modal06.pendente == SEM06);
    assert(modal06OkFisico == 0 && okBloqueadoCamada == 0 && modal06.travado == 0);

    // Volta o foco, move para "Tornar publica" e pressiona OK UMA unica vez -> 1 escrita!
    sendWindowEvent(SDL_WINDOWEVENT_FOCUS_GAINED);
    keyPress(SDLK_RIGHT);
    assert(modal06.secundario == 1);
    keyPress(SDLK_RETURN);
    assert(spyPrivCalls == 1 && spyPrivListaId == 101 && spyPrivNova == 0);
    assert(modal06.pendente == PUBLICAR06);
  }
  puts("  [ok] FOCUS_LOST/HIDDEN/MINIMIZED unlocks modal06.travado (0 writes on loss, 1 write on 1st OK)");
}

int main(void) {
  puts("[f06_b4_modais]");
  testB409AndB411PrivacyAndQrSafety();
  testB410DeleteLockAndVizinho();
  testB408OptionsToDeleteAndStaleProfile();
  testFocusLostUnlocksModal06();
  puts("PASS f06_b4_modais");
  return 0;
}
