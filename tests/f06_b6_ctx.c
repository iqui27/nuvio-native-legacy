// Unit & ASan/UBSan tests for Fluxo 06 B6-01, B4-03/04, B4-07, and ctxhold (ctxlista.c):
// - B6-01: ctx_abrir_cartaz_bib fixed 6-option order, initial neutral focus on "More like this",
//          "Remove from Saved" last, solid tokens + 42% veil, 160/120 ms fade, Back does not leak
// - B4-07: ctx_abrir_item_lista (podeEditar=1 vs 0) + ctx_pediu_item_lista_acao one-shot
// - B4-03/04: empty list hides Pin/Home while non-empty list shows them
// - ctxlista.c: ctxhold_evento cancels on focus loss and suppresses CTXH_TOQUE after h->longo
#include "../src/ctxmenu.c"
#include "ctxlista.h"
#include "dados.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void sendKey(Uint32 type, SDL_Keycode sym) {
  SDL_Event e = {0};
  e.type = type;
  e.key.keysym.sym = sym;
  ctx_evento(&e);
}

static void testB6CartazBib(void) {
  CatItem it = {0};
  snprintf(it.imdb, sizeof it.imdb, "tt9990001");
  snprintf(it.titulo, sizeof it.titulo, "Godzilla Minus Zero");
  snprintf(it.tipo, sizeof it.tipo, "movie");
  snprintf(it.meta, sizeof it.meta, "2026");
  it.naLista = 1;
  it.listaFontes = (1u << AJ_SALVOS_LOCAL);
  int catIdx = cat_acrescentar(&it);
  assert(catIdx >= 0);
  salvos_definir(&it, 1);

  // Verify English translations of exact B6-01 labels
  assert(dados_gravar("ajustes.txt", "idioma 1\nidiomaAutoLocal 0\n"));
  ajustes_dir(dados_dir());
  assert(strcmp(i18n("Mais assim"), "More like this") == 0);
  assert(strcmp(i18n("Marcar como assistido"), "Mark as watched") == 0);
  assert(strcmp(i18n("Comparar"), "Compare") == 0);
  assert(strcmp(i18n("Recomendar a um amigo"), "Recommend to a friend") == 0);
  assert(strcmp(i18n("Não é para mim"), "Not for me") == 0);
  assert(strcmp(i18n("Remover dos Salvos"), "Remove from Saved") == 0);

  // Verify solid surface & 42% veil tokens
  assert(NV_C_GLASS_SOLID == 0x15161AFFu);
  assert(NV_C_BIBLIO_ROW_SOLID == 0x40434EFFu);
  assert(NV_C_VEU_TELA_SOLIDO == 0x0000006Bu);
  assert(fabsf(ctxXCartaz((GfxRect){112.0f, 259.0f, 231.0f, 347.0f}, 470.0f, 15.0f) - 358.0f) < 0.5f);

  // Open B6-01 menu beside poster
  ctx_abrir_cartaz_bib(catIdx, (GfxRect){112.0f, 259.0f, 231.0f, 347.0f}, NULL);
  assert(ctx_aberto() == 1);
  assert(doBibCartaz == 1 && doItemLista == 0 && doLista == 0);
  assert(!infoPossivel(itemAtual()));
  assert(!menuTv());
  assert(temCartaz == 1 && cartazFixo == 1);
  assert(nOps == 6);
  assert(foco == 0);

  // Exact 6-option order: initial neutral focus on "More like this", "Remove from Saved" last
  assert(ops[0].acao == OP_MAIS_ASSIM && strcmp(ops[0].rot, "Mais assim") == 0);
  assert(ops[1].acao == OP_ASSISTIDO && strcmp(ops[1].rot, "Marcar como assistido") == 0);
  assert(ops[2].acao == OP_COMPARAR_COM && strcmp(ops[2].rot, "Comparar") == 0);
  assert(ops[3].acao == OP_RECOMENDAR && strcmp(ops[3].rot, "Recomendar a um amigo") == 0);
  assert(ops[4].acao == OP_NAO_E_PARA_MIM && strcmp(ops[4].rot, "Não é para mim") == 0);
  assert(ops[5].acao == OP_LISTA && strcmp(ops[5].rot, "Remover dos Salvos") == 0);

  // 160 ms linear fade in normal mode
  anim = 0.0f;
  anim_politica_reduzida = 0;
  ctx_atualizar(0.08f, 2000u);
  assert(anim > 0.45f && anim < 0.55f);
  ctx_atualizar(0.08f, 2080u);
  assert(anim >= 0.99f);

  // Back closes ONLY the menu without removing from Saved
  sendKey(SDL_KEYUP, SDLK_RETURN);
  sendKey(SDL_KEYDOWN, SDLK_ESCAPE);
  assert(ctx_aberto() == 0);
  assert(salvos_tem("tt9990001") == 1);

  // Action [1] Mark as watched executes and closes
  ctx_abrir_cartaz_bib(catIdx, (GfxRect){112.0f, 259.0f, 231.0f, 347.0f}, NULL);
  sendKey(SDL_KEYUP, SDLK_RETURN);
  sendKey(SDL_KEYDOWN, SDLK_DOWN);
  assert(foco == 1);
  sendKey(SDL_KEYDOWN, SDLK_RETURN);
  assert(ctx_aberto() == 0);

  // Reopen: [1] flipped to "Desmarcar como assistido"
  ctx_abrir_cartaz_bib(catIdx, (GfxRect){112.0f, 259.0f, 231.0f, 347.0f}, NULL);
  assert(ops[1].acao == OP_ASSISTIDO && strcmp(ops[1].rot, "Desmarcar como assistido") == 0);

  // Action [5] Remove from Saved executes and closes
  sendKey(SDL_KEYUP, SDLK_RETURN);
  for (int i = 0; i < 5; i++) sendKey(SDL_KEYDOWN, SDLK_DOWN);
  assert(foco == 5 && ops[foco].acao == OP_LISTA);
  sendKey(SDL_KEYDOWN, SDLK_RETURN);
  assert(ctx_aberto() == 0);
  assert(salvos_tem("tt9990001") == 0);

  // Reopen: [5] now offers "Salvar"
  ctx_abrir_cartaz_bib(catIdx, (GfxRect){112.0f, 259.0f, 231.0f, 347.0f}, NULL);
  assert(ops[5].acao == OP_LISTA && strcmp(ops[5].rot, "Salvar") == 0);
  // Action [4] Not for me closes cleanly
  sendKey(SDL_KEYUP, SDLK_RETURN);
  for (int i = 0; i < 4; i++) sendKey(SDL_KEYDOWN, SDLK_DOWN);
  assert(foco == 4 && ops[foco].acao == OP_NAO_E_PARA_MIM);
  sendKey(SDL_KEYDOWN, SDLK_RETURN);
  assert(ctx_aberto() == 0);

  // Reset language to PT-BR
  assert(dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\n"));
  ajustes_dir(dados_dir());
  puts("  [ok] B6-01 ctx_abrir_cartaz_bib order, neutral initial focus, solid+42% veil, and Back");
}

static void testB407ItemLista(void) {
  CatItem it = {0};
  snprintf(it.imdb, sizeof it.imdb, "tt13238346");
  snprintf(it.titulo, sizeof it.titulo, "Past Lives");
  snprintf(it.tipo, sizeof it.tipo, "movie");
  snprintf(it.meta, sizeof it.meta, "2023");

  // 1. podeEditar = 1 -> 4 actions: Abrir, Mover, Editar nota, Remover da lista
  const int expected[4] = {
    CTX_ITEM_LISTA_ABRIR,
    CTX_ITEM_LISTA_MOVER,
    CTX_ITEM_LISTA_NOTA,
    CTX_ITEM_LISTA_REMOVER
  };
  const char *expectedRot[4] = { "Abrir", "Mover", "Editar nota", "Remover da lista" };

  for (int idxOp = 0; idxOp < 4; idxOp++) {
    ctx_abrir_item_lista(&it, "For the weekend", (GfxRect){112.0f, 259.0f, 231.0f, 347.0f}, NULL, 1);
    assert(ctx_aberto() == 1);
    assert(doItemLista == 1 && doBibCartaz == 0 && !infoPossivel(itemAtual()));
    assert(ctx_titulo() != NULL && strcmp(ctx_titulo()->titulo, "Past Lives") == 0);
    assert(nOps == 4 && foco == 0);
    for (int j = 0; j < 4; j++) assert(strcmp(ops[j].rot, expectedRot[j]) == 0);
    sendKey(SDL_KEYUP, SDLK_RETURN);
    for (int d = 0; d < idxOp; d++) sendKey(SDL_KEYDOWN, SDLK_DOWN);
    assert(foco == idxOp);
    sendKey(SDL_KEYDOWN, SDLK_RETURN);
    assert(ctx_aberto() == 0);
    assert(ctx_pediu_item_lista_acao() == expected[idxOp]);
    assert(ctx_pediu_item_lista_acao() == CTX_ITEM_LISTA_NADA);
  }

  // Back returns NADA and closes cleanly
  ctx_abrir_item_lista(&it, "For the weekend", (GfxRect){112.0f, 259.0f, 231.0f, 347.0f}, NULL, 1);
  sendKey(SDL_KEYUP, SDLK_RETURN);
  sendKey(SDL_KEYDOWN, SDLK_DOWN);
  sendKey(SDL_KEYDOWN, SDLK_AC_BACK);
  assert(ctx_aberto() == 0);
  assert(ctx_pediu_item_lista_acao() == CTX_ITEM_LISTA_NADA);

  // 2. podeEditar = 0 (read-only / third-party list) -> ONLY "Abrir"
  ctx_abrir_item_lista(&it, "Popular Horror", (GfxRect){112.0f, 259.0f, 231.0f, 347.0f}, NULL, 0);
  assert(ctx_aberto() == 1 && doItemLista == 1);
  assert(nOps == 1 && foco == 0);
  assert(ops[0].acao == OP_L_ITEM_ABRIR && strcmp(ops[0].rot, "Abrir") == 0);
  sendKey(SDL_KEYUP, SDLK_RETURN);
  sendKey(SDL_KEYDOWN, SDLK_DOWN);
  assert(foco == 0);
  sendKey(SDL_KEYDOWN, SDLK_RETURN);
  assert(ctx_aberto() == 0);
  assert(ctx_pediu_item_lista_acao() == CTX_ITEM_LISTA_ABRIR);
  assert(ctx_pediu_item_lista_acao() == CTX_ITEM_LISTA_NADA);
  puts("  [ok] B4-07 ctx_abrir_item_lista (podeEditar=1 vs 0) and ctx_pediu_item_lista_acao");
}

static void testB403ListaVaziaEHold(void) {
  // Ensure no seeded items are active
  lst_teste_itens(NULL, 0);

  // Empty own Trakt list (itens = 0) hides Pin & Home
  LstLista vazia = {0};
  vazia.fonte = LST_TRAKT;
  vazia.propria = 1;
  vazia.traktId = 500;
  vazia.privada = 1;
  vazia.itens = 0;
  snprintf(vazia.titulo, sizeof vazia.titulo, "Empty List");
  ctx_abrir_lista(&vazia, (GfxRect){100.0f, 250.0f, 400.0f, 220.0f}, NULL);
  assert(ctx_aberto() == 1 && doLista == 1);
  assert(nOps == 3);
  assert(ops[0].acao == OP_L_ABRIR);
  assert(ops[1].acao == OP_L_COMPARTILHAR);
  assert(ops[2].acao == OP_L_OPCOES);
  sendKey(SDL_KEYDOWN, SDLK_ESCAPE);
  assert(!ctx_aberto());

  // Non-empty own Trakt list (itens = 12) exposes all 5 actions
  LstLista cheia = vazia;
  cheia.traktId = 501;
  cheia.itens = 12;
  snprintf(cheia.titulo, sizeof cheia.titulo, "Full List");
  ctx_abrir_lista(&cheia, (GfxRect){100.0f, 250.0f, 400.0f, 220.0f}, NULL);
  assert(ctx_aberto() == 1 && doLista == 1);
  assert(nOps == 5);
  assert(ops[0].acao == OP_L_ABRIR);
  assert(ops[1].acao == OP_L_FIXAR);
  assert(ops[2].acao == OP_L_HOME);
  assert(ops[3].acao == OP_L_COMPARTILHAR);
  assert(ops[4].acao == OP_L_OPCOES);
  sendKey(SDL_KEYDOWN, SDLK_ESCAPE);
  assert(!ctx_aberto());

  // ctxlista.c: ctxhold_evento cancels on focus loss and suppresses CTXH_TOQUE after h.longo
  CtxHold h = {0};
  SDL_Event ev = {0};
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_RETURN;
  assert(ctxhold_evento(&h, &ev, 1) == CTXH_CONSUMIDO);
  assert(h.armado == 1 && h.longo == 0);

  // Clock jitter where agora < h.desde returns 0.0f safely
  h.desde = 5000u;
  assert(ctxhold_progresso(&h, 4900u) == 0.0f);

  // Window focus loss cancels armed hold
  SDL_Event wev = {0};
  wev.type = SDL_WINDOWEVENT;
  wev.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
  assert(ctxhold_evento(&h, &wev, 1) == CTXH_NADA);
  assert(h.armado == 0);
  ev.type = SDL_KEYUP;
  assert(ctxhold_evento(&h, &ev, 1) == CTXH_NADA);

  // Rearm, simulate long hold fired -> KEYUP returns CTXH_CONSUMIDO (never CTXH_TOQUE)
  ev.type = SDL_KEYDOWN;
  assert(ctxhold_evento(&h, &ev, 1) == CTXH_CONSUMIDO);
  h.longo = 1;
  ev.type = SDL_KEYUP;
  assert(ctxhold_evento(&h, &ev, 1) == CTXH_CONSUMIDO);
  assert(h.armado == 0 && h.longo == 0);
  puts("  [ok] B4-03/04 empty-list Pin/Home hiding and ctxhold focus-loss/long-release guards");
}

int main(void) {
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  dados_iniciar(dados);
  layout_modo_definir(0);
  layout_tela_definir(1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  ctx_abrir_sessao();

  testB6CartazBib();
  testB407ItemLista();
  testB403ListaVaziaEHold();

  ctx_abrir_sessao();
  puts("f06_b6_ctx: PASS");
  return 0;
}
