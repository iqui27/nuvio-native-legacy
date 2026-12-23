#include "../src/ajustes.c"
#include "app.h"
#include "dicascontrole.h"
#include "modal21.h"
#include "text.h"
#include "novidades20.h"
#include "novidadesfila.h"
#include "dados.h"
#include "nvtmp.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Uint32 agoraN20 = 10000u;

static void enviarTeclaTipo(Uint32 tipo, SDL_Keycode sym, int scancode, void (*handler)(const SDL_Event *)) {
  SDL_Event e = {0};
  e.type = tipo;
  e.key.state = (tipo == SDL_KEYUP) ? SDL_RELEASED : SDL_PRESSED;
  e.key.keysym.sym = sym;
  e.key.keysym.scancode = (SDL_Scancode)scancode;
  handler(&e);
}

static void enviarTecla(SDL_Keycode sym, int scancode, void (*handler)(const SDL_Event *)) {
  enviarTeclaTipo(SDL_KEYDOWN, sym, scancode, handler);
  enviarTeclaTipo(SDL_KEYUP, sym, scancode, handler);
}

static void assentarN20(void) {
  for (int i = 0; i < 45; i++) {
    agoraN20 += 16u;
    novidades20_atualizar(1.0f / 60.0f, agoraN20);
  }
}

static void enviarRepeat(SDL_Keycode sym, void (*handler)(const SDL_Event *)) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.state = SDL_PRESSED;
  e.key.repeat = 1;
  e.key.keysym.sym = sym;
  handler(&e);
}

static void testarB4Plataforma(void) {
  novidades20_aparelho(-1);
#ifdef __APPLE__
  assert(novidades20_dev() == N20_DEV_MACOS);
  assert(strcmp(novidades20_dev_nome(), "macOS") == 0);
#else
  assert(novidades20_dev() == N20_DEV_LINUX);
  assert(strcmp(novidades20_dev_nome(), "Linux") == 0);
#endif
  assert(strcmp(novidades20_dev_nome(), "LG webOS") != 0);

  novidades20_aparelho(N20_DEV_ANDROID);
  assert(novidades20_dev() == N20_DEV_ANDROID);
  assert(strcmp(novidades20_dev_nome(), "Android TV") == 0);
  assert(novidades20_disponivel(4) == 1);
  assert(novidades20_disponivel(3) == 0);

  novidades20_aparelho(N20_DEV_LG);
  assert(novidades20_dev() == N20_DEV_LG);
  assert(strcmp(novidades20_dev_nome(), "LG webOS") == 0);

  novidades20_aparelho(N20_DEV_TPK);
  assert(novidades20_dev() == N20_DEV_TPK);
  assert(strcmp(novidades20_dev_nome(), "Samsung Tizen 6+") == 0);
  assert(novidades20_disponivel(3) == 1);

  novidades20_aparelho(N20_DEV_WGT);
  assert(novidades20_dev() == N20_DEV_WGT);
  assert(strcmp(novidades20_dev_nome(), "Samsung .wgt") == 0);
  assert(novidades20_disponivel(0) == 0);

  novidades20_aparelho(N20_DEV_MACOS);
  assert(novidades20_dev() == N20_DEV_MACOS);
  assert(strcmp(novidades20_dev_nome(), "macOS") == 0);
  assert(novidades20_disponivel(0) == 1);
  assert(novidades20_disponivel(3) == 0);

  novidades20_aparelho(N20_DEV_LINUX);
  assert(novidades20_dev() == N20_DEV_LINUX);
  assert(strcmp(novidades20_dev_nome(), "Linux") == 0);
  assert(novidades20_disponivel(0) == 1);

  novidades20_aparelho(-1);
  printf("PASS: B4 desktop platform label and availability matrix\n");
}

static void testarB5ContadoresENav(void) {
  dados_apagar(N20_ARQ);
  dados_apagar(NF_ARQ_180);
  novidades20_primeira_vez();
  assentarN20();
  assert(novidades20_aberto() == 1);
  assert(novidades20_telas() == 14);
  assert(novidades20_caps_total() == 11);
  assert(novidades20_cap_atual() == 0);

  /* V01 horizontal & vertical navigation (3 actions) */
  assert(novidades20_foco() == 0);
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  assert(novidades20_foco() == 1);
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  assert(novidades20_foco() == 2);
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  assert(novidades20_foco() == 2);
  enviarTecla(SDLK_LEFT, 0, novidades20_evento);
  assert(novidades20_foco() == 1);
  enviarTecla(SDLK_UP, 0, novidades20_evento);
  assert(novidades20_foco() == 0);
  enviarTecla(SDLK_DOWN, 0, novidades20_evento);
  assert(novidades20_foco() == 1);
  enviarTecla(SDLK_UP, 0, novidades20_evento);
  assert(novidades20_foco() == 0);

  /* Full guide walk: Hero -> Cap 1..11 -> Resumo -> Fim */
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  for (int cap = 1; cap <= 11; cap++) {
    assert(novidades20_tela() == cap);
    assert(novidades20_cap_atual() == cap);
    assert(novidades20_caps_total() == 11);
    assert(novidades20_foco() == 0); /* Proximo focused by default */
    enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  }
  assert(novidades20_tela_tipo(novidades20_tela()) == N20_RESUMO);
  assert(novidades20_cap_atual() == 0);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assert(novidades20_tela_tipo(novidades20_tela()) == N20_FIM);
  assert(novidades20_cap_atual() == 0);

  /* Essential guide: 9 chapters, exact B5 counters 1..9 */
  novidades20_abrir(0);
  assentarN20();
  enviarTecla(SDLK_DOWN, 0, novidades20_evento);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assert(novidades20_essencial() == 1);
  assert(novidades20_telas() == 12);
  assert(novidades20_caps_total() == 9);
  for (int cap = 1; cap <= 9; cap++) {
    assert(novidades20_tela() == cap);
    assert(novidades20_cap_atual() == cap);
    enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  }
  assert(novidades20_tela_tipo(novidades20_tela()) == N20_RESUMO);

  /* V02 button focus + repeat guard; Up/Down do nothing in a chapter */
  novidades20_ir(1);
  assert(novidades20_foco() == 0);
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  assert(novidades20_foco() == 1);
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  assert(novidades20_foco() == 2);
  enviarRepeat(SDLK_RIGHT, novidades20_evento);
  assert(novidades20_foco() == 2);
  enviarTecla(SDLK_UP, 0, novidades20_evento);
  enviarTecla(SDLK_DOWN, 0, novidades20_evento);
  assert(novidades20_tela() == 1 && novidades20_foco() == 2);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento); /* focus 2 = Ir ao resumo */
  assert(novidades20_tela_tipo(novidades20_tela()) == N20_RESUMO);

  /* V03 Fim: 3 actions (Pronto / Abrir guia de uso / Recomecar) */
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  assert(novidades20_tela_tipo(novidades20_tela()) == N20_FIM);
  assert(novidades20_foco() == 0); /* Pronto */
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  assert(novidades20_foco() == 1); /* Abrir guia de uso */
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  assert(novidades20_foco() == 2); /* Recomecar */
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assert(novidades20_tela_tipo(novidades20_tela()) == N20_HERO);

  novidades20_abrir(0);
  assentarN20();
  novidades20_ir(13);
  assert(novidades20_foco() == 0);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assentarN20();
  assert(!novidades20_aberto() && novidades20_pedido() == N20_PEDIU_NADA);

  novidades20_abrir(0);
  assentarN20();
  novidades20_ir(13);
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assentarN20();
  assert(!novidades20_aberto() && novidades20_pedido() == N20_PEDIU_GUIA);

  /* F4: novo == 1 prioritizes Abrir guia de uso at focus 0 */
  novidades20_abrir(1);
  assentarN20();
  novidades20_ir(13);
  assert(novidades20_foco() == 0);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assentarN20();
  assert(!novidades20_aberto() && novidades20_pedido() == N20_PEDIU_GUIA);

  printf("PASS: B5 chapter counters and V01-V03 navigation\n");
}

static void testarV04C1ESaida(void) {
  assert(novidades20_sair_acoes() == 2);
  valor[AJ_ANIM] = 0;
  novidades20_abrir(0);
  novidades20_ir(2);
  for (int i = 0; i < 40; i++) novidades20_atualizar(1.0f / 60.0f, 1000u + (Uint32)(i * 16));

  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assentarN20();
  assert(novidades20_saindo() == 1);
  assert(novidades20_foco() == 0); /* Ficar */
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  assert(novidades20_foco() == 1); /* Sair assim mesmo */
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  assert(novidades20_foco() == 1); /* strictly 2 actions, no 3rd "Ver depois" */
  enviarTecla(SDLK_LEFT, 0, novidades20_evento);
  assert(novidades20_foco() == 0);
  enviarTecla(SDLK_LEFT, 0, novidades20_evento);
  assert(novidades20_foco() == 0);

  /* OK on Ficar resumes guide */
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assentarN20();
  assert(novidades20_saindo() == 0 && novidades20_aberto() == 1);

  /* Back inside dialog resumes guide */
  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assentarN20();
  assert(novidades20_saindo() == 1);
  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assentarN20();
  assert(novidades20_saindo() == 0 && novidades20_aberto() == 1);

  /* OK on Sair assim mesmo closes guide */
  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assentarN20();
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  assert(novidades20_foco() == 1);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assert(novidades20_aberto() == 0 && novidades20_saindo() == 0);
  assert(novidades20_pedido() == N20_PEDIU_NADA);
  assentarN20();

  printf("PASS: V04-C1 exit dialog strictly 2 actions\n");
}

static void testarT7aCrossfade(void) {
  valor[AJ_ANIM] = 0;
  novidades20_abrir(0);
  for (int i = 0; i < 40; i++) novidades20_atualizar(1.0f / 60.0f, 2000u + (Uint32)(i * 16));
  novidades20_ir(11);
  assert(fabsf(novidades20_troca_alfa() - 1.0f) < 0.001f);

  /* Trigger T7a V02 -> Resumo single-surface entry (55% -> 100% in 160 ms) */
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assert(novidades20_tela() == 12);
  assert(fabsf(novidades20_troca_alfa() - 0.55f) < 0.01f);

  novidades20_atualizar(0.080f, 3000u);
  float mid = novidades20_troca_alfa();
  assert(fabsf(mid - 0.775f) < 0.01f);

  /* Interrupt mid-entry to V03: preserves progress without resetting */
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assert(novidades20_tela() == 13);
  assert(fabsf(novidades20_troca_alfa() - mid) < 0.01f);

  novidades20_atualizar(0.100f, 3100u);
  assert(fabsf(novidades20_troca_alfa() - 1.0f) < 0.001f);

  /* Reduced motion cuts immediately and disabling RM must not replay */
  valor[AJ_ANIM] = 1;
  enviarTecla(SDLK_LEFT, 0, novidades20_evento);
  assert(novidades20_tela() == 12);
  assert(fabsf(novidades20_troca_alfa() - 1.0f) < 0.001f);
  valor[AJ_ANIM] = 0;
  novidades20_atualizar(0.016f, 3116u);
  assert(fabsf(novidades20_troca_alfa() - 1.0f) < 0.001f);

  /* Close non-RM guide cleanly */
  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assentarN20();
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assentarN20();
  assert(novidades20_tela_estado() == M21_FECHADO);

  /* RM contract: MT (telaP5) 120 ms fade on open/close (was a dry cut), P5 Pergunta (sairP5) 120 ms fade */
  valor[AJ_ANIM] = 1;
  novidades20_abrir(0);
  assert(novidades20_tela_estado() == M21_ABRINDO);
  novidades20_atualizar(0.125f, 3115u);
  assert(novidades20_tela_estado() == M21_ABERTO);
  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assert(novidades20_saindo() == 1 && novidades20_sair_estado() == M21_ABRINDO);
  novidades20_atualizar(0.060f, 3176u);
  assert(novidades20_sair_estado() == M21_ABRINDO);
  novidades20_atualizar(0.065f, 3241u);
  assert(novidades20_sair_estado() == M21_ABERTO);
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  novidades20_atualizar(0.125f, 3366u);
  assert(novidades20_tela_estado() == M21_FECHADO);
  valor[AJ_ANIM] = 0;
  assentarN20();

  printf("PASS: T7a 160 ms crossfade, mid-flight continuity, and reduced motion\n");
}

static void testarDicasControleD01D04(void) {
  dicascontrole_teste_seco(1);
  for (int m = 0; m < 4; m++) {
    dicascontrole_teste_modo(m);
    assert(dicascontrole_modo() == m);
    assert(dicascontrole_tecla(0)[0] != 0);
    assert(dicascontrole_tecla(1)[0] != 0);
    assert(dicascontrole_tecla(2)[0] != 0);
    assert(dicascontrole_tecla(3)[0] != 0);
  }

  /* TV: Up/Down step through the tips and clamp; Left/Right move the actions */
  dicascontrole_teste_modo(DICAS_TV_GTV);
  valor[AJ_ANIM] = 0;
  dicascontrole_abrir();
  assert(dicascontrole_aberto() == 1 && dicascontrole_pagina() == 0);
  enviarTecla(SDLK_UP, 0, dicascontrole_evento);
  enviarTecla(SDLK_LEFT, 0, dicascontrole_evento);
  assert(dicascontrole_pagina() == 0);
  for (int i = 0; i < 40; i++) dicascontrole_atualizar(1.0f / 60.0f, 3000u + (Uint32)(i * 16));
  for (int p = 1; p <= 2; p++) {
    enviarTecla(SDLK_DOWN, 0, dicascontrole_evento);
    assert(dicascontrole_pagina() == p);
  }
  enviarTecla(SDLK_RETURN, 0, dicascontrole_evento); /* Proxima dica focused */
  assert(dicascontrole_pagina() == 3);
  enviarTecla(SDLK_DOWN, 0, dicascontrole_evento);
  assert(dicascontrole_pagina() == 3);
  enviarTecla(SDLK_LEFT, 0, dicascontrole_evento);   /* last tip has only Pronto */
  assert(dicascontrole_pagina() == 2);
  /* A key press stops the auto-advance */
  for (int i = 0; i < 200; i++) dicascontrole_atualizar(0.05f, 3500u + (Uint32)(i * 50));
  assert(dicascontrole_aberto() == 1 && dicascontrole_pagina() == 2);
  enviarTecla(SDLK_RIGHT, 0, dicascontrole_evento);
  enviarTecla(SDLK_RETURN, 0, dicascontrole_evento); /* Pronto */
  assert(dicascontrole_aberto() == 0);
  for (int i = 0; i < 45; i++) dicascontrole_atualizar(1.0f / 60.0f, 3900u + (Uint32)(i * 16));
  assert(!dicascontrole_visivel());
  dicascontrole_abrir();
  enviarTecla(SDLK_ESCAPE, 0, dicascontrole_evento);
  assert(dicascontrole_aberto() == 0);
  for (int i = 0; i < 30; i++) dicascontrole_atualizar(1.0f / 60.0f, 4000u + (Uint32)(i * 16));
  assert(!dicascontrole_visivel());

  /* Full auto-advance timeline (T_PRENSA..T_FECHA across 4 tips) */
  dados_apagar(DICASCONTROLE_ARQUIVO);
  dicascontrole_abrir();
  for (int i = 0; i < 600 && dicascontrole_aberto(); i++)
    dicascontrole_atualizar(0.05f, 5000u + (Uint32)(i * 50));
  assert(!dicascontrole_aberto());
  char *mk = dados_ler(DICASCONTROLE_ARQUIVO);
  assert(mk != NULL);
  free(mk);

  /* Reduced motion settles immediately */
  valor[AJ_ANIM] = 1;
  dicascontrole_abrir();
  dicascontrole_atualizar(0.016f, 9000u);
  assert(dicascontrole_aberto() && dicascontrole_visivel());
  enviarTecla(SDLK_DOWN, 0, dicascontrole_evento);
  assert(dicascontrole_pagina() == 1);
  enviarTecla(SDLK_ESCAPE, 0, dicascontrole_evento);
  dicascontrole_atualizar(0.016f, 9016u);
  assert(!dicascontrole_aberto() && !dicascontrole_visivel());
  valor[AJ_ANIM] = 0;
  dicascontrole_teste_modo(-1);

  printf("PASS: D01-D04 remote tips timeline, navigation, and reduced motion\n");
}


static void testarF1AppCaminho(void) {
  valor[AJ_ANIM] = 0;
  assert(!novidades20_aberto() && !novidades20_visivel());
  assert(novidades20_tela_estado() == M21_FECHADO);

  novidades20_abrir(0);
  assert(novidades20_aberto() == 1);
  assert(novidades20_visivel() == 1);
  assert(novidades20_tela_estado() == M21_ABRINDO);
  assert(app_home_recebe_teclas() == 0);

  assentarN20();
  assert(novidades20_tela_estado() == M21_ABERTO && novidades20_visivel() == 1);

  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assentarN20();
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assert(novidades20_aberto() == 0);
  assert(novidades20_tela_estado() == M21_FECHANDO);
  assert(novidades20_visivel() == 1);

  assentarN20();
  assert(novidades20_tela_estado() == M21_FECHADO);
  assert(novidades20_visivel() == 0);
  printf("PASS: F1 visibility and M21_ABRINDO/FECHANDO handoff\n");
}

static void testarF2P5MaquinaEstados(void) {
  valor[AJ_ANIM] = 0;
  novidades20_abrir(0);
  assert(novidades20_aberto() == 1 && novidades20_tela_estado() == M21_ABRINDO);

  /* Pressing OK while alfaConteudo < 1.0f must block and require KEYUP */
  enviarTeclaTipo(SDL_KEYDOWN, SDLK_RETURN, 0, novidades20_evento);
  assert(novidades20_tela() == 0);
  assentarN20();
  assert(novidades20_tela_estado() == M21_ABERTO && novidades20_tela() == 0);

  enviarTeclaTipo(SDL_KEYDOWN, SDLK_RETURN, 0, novidades20_evento);
  assert(novidades20_tela() == 0);
  enviarTeclaTipo(SDL_KEYUP, SDLK_RETURN, 0, novidades20_evento);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assert(novidades20_tela() == 1);

  /* sairP5 M21_FECHANDO rejects immediate abrirSair() */
  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assentarN20();
  assert(novidades20_saindo() == 1 && novidades20_sair_estado() == M21_ABERTO);
  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assert(novidades20_saindo() == 0 && novidades20_sair_estado() == M21_FECHANDO);
  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assert(novidades20_saindo() == 0 && novidades20_sair_estado() == M21_FECHANDO);
  assentarN20();
  assert(novidades20_sair_estado() == M21_FECHADO);

  /* telaP5 M21_FECHANDO rejects immediate novidades20_abrir() */
  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assentarN20();
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assert(novidades20_aberto() == 0 && novidades20_tela_estado() == M21_FECHANDO);
  novidades20_abrir(0);
  assert(novidades20_aberto() == 0 && novidades20_tela_estado() == M21_FECHANDO);
  assentarN20();
  assert(novidades20_tela_estado() == M21_FECHADO);

  novidades20_abrir(0);
  assert(novidades20_aberto() == 1);
  assentarN20();
  enviarTecla(SDLK_ESCAPE, 0, novidades20_evento);
  assentarN20();
  enviarTecla(SDLK_RIGHT, 0, novidades20_evento);
  enviarTecla(SDLK_RETURN, 0, novidades20_evento);
  assentarN20();
  printf("PASS: F2 Modal21P5 state machine, KEYUP guard, and M21_FECHANDO rejections\n");
}

static void testarF6TipografiaNegrito(void) {
  int cReg = 0, pReg = 0, cNeg = 0, pNeg = 0;
  txt_estilo_medidas(TXT_PAPEL_BODY, &cReg, &pReg);
  txt_estilo_medidas(TXT_G21B, &cNeg, &pNeg);
  assert(cReg == cNeg && pNeg > pReg);
  printf("PASS: F6 bold inline run size matches TXT_PAPEL_BODY (%d px, weight %d > %d)\n",
         cReg, pNeg, pReg);
}

static void testarT7bDicasCrossfade(void) {
  dicascontrole_teste_seco(1);
  dicascontrole_teste_modo(DICAS_TV_GTV);
  valor[AJ_ANIM] = 0;
  dados_apagar(DICASCONTROLE_ARQUIVO);
  dicascontrole_abrir();
  for (int i = 0; i < 20; i++) dicascontrole_atualizar(1.0f / 60.0f, 11000u + (Uint32)(i * 16));
  assert(dicascontrole_troca_alfa() > 0.99f);

  enviarTecla(SDLK_DOWN, 0, dicascontrole_evento);
  assert(dicascontrole_pagina() == 1 && fabsf(dicascontrole_troca_alfa() - 0.55f) < 0.01f);
  dicascontrole_atualizar(0.080f, 12000u);
  float mid = dicascontrole_troca_alfa();
  assert(fabsf(mid - 0.775f) < 0.01f);
  dicascontrole_atualizar(0.100f, 12100u);
  assert(dicascontrole_troca_alfa() > 0.99f);

  valor[AJ_ANIM] = 1;
  enviarTecla(SDLK_DOWN, 0, dicascontrole_evento);
  assert(dicascontrole_pagina() == 2 && dicascontrole_troca_alfa() > 0.99f);
  valor[AJ_ANIM] = 0;
  dicascontrole_atualizar(0.016f, 12116u);
  assert(dicascontrole_troca_alfa() > 0.99f);

  enviarTecla(SDLK_ESCAPE, 0, dicascontrole_evento);
  valor[AJ_ANIM] = 0;
  for (int i = 0; i < 30; i++) dicascontrole_atualizar(1.0f / 60.0f, 13000u + (Uint32)(i * 16));
  dicascontrole_teste_modo(-1);
  printf("PASS: T7b 160 ms crossfade and reduced motion\n");
}

int main(void) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/f09-c6-core-XXXXXX", nvt_dir());
  assert(mkdtemp(dir) != NULL);
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  snprintf(dirAjustes, sizeof dirAjustes, "%s", dir);
  ajustes_iniciar();

  testarB4Plataforma();
  testarB5ContadoresENav();
  testarV04C1ESaida();
  testarT7aCrossfade();
  testarDicasControleD01D04();
  testarF1AppCaminho();
  testarF2P5MaquinaEstados();
  testarF6TipografiaNegrito();
  testarT7bDicasCrossfade();

  printf("f09_c6_core: tudo ok\n");
  return 0;
}
