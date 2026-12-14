#include "../src/ajustes.c"
#include "atualizacao.h"
#include "ctxmenu.h"
#include "diarioui.h"
#include "home.h"
#include "idiomacod.h"
#include "ilha.h"
#include "modal21.h"
#include "nvtmp.h"
#include "perfilsel.h"
#include "teclado.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SDL_Event mkKey(Uint32 tipo, SDL_Keycode sym) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo;
  e.key.state = (tipo == SDL_KEYDOWN) ? SDL_PRESSED : SDL_RELEASED;
  e.key.keysym.sym = sym;
  return e;
}

static void testarB3eG01(void) {
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  const char *pt = home_texto_aviso_saida();
  assert(pt && pt[0]);

  valor[AJ_IDIOMA] = IDIOMA_EN + 1;
  const char *en = home_texto_aviso_saida();
  assert(en && en[0]);
  assert(strcmp(pt, en) != 0);

  valor[AJ_ANIM] = 1;
  home_sair_modal_abrir();
  assert(home_sair_modal_aberto() == 1);
  assert(home_sair_modal_foco() == 0); /* Ficar (F09 G01 foco inicial seguro) */
  assert(home_cobre_ilha() == 1);

  for (int i = 0; i < 10; i++) home_atualizar(0.02f, (Uint32)(100 + i * 20));
  SDL_Event okDown = mkKey(SDL_KEYDOWN, SDLK_RETURN);
  SDL_Event okUp = mkKey(SDL_KEYUP, SDLK_RETURN);
  home_evento(&okDown);
  home_evento(&okUp);
  assert(home_sair_modal_aberto() == 0);

  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  printf("B3 + G01 core OK\n");
}

static void testarB7(void) {
  teclado_esquecer();
  teclado_abrir_com("Título", "Dica", 64, NULL, NULL);
  teclado_ocultar_contador(0);
  teclado_segredo(0);
  teclado_tipo(TECLADO_TIPO_TEXTO);
  teclado_mascarar(0);
  assert(teclado_contador_visivel() == 1);

  teclado_ocultar_contador(1);
  assert(teclado_contador_visivel() == 0);
  teclado_ocultar_contador(0);
  assert(teclado_contador_visivel() == 1);

  teclado_segredo(1);
  assert(teclado_contador_visivel() == 0);
  teclado_segredo(0);

  teclado_tipo(TECLADO_TIPO_SENHA);
  assert(teclado_contador_visivel() == 0);
  teclado_tipo(TECLADO_TIPO_TEXTO);
  teclado_mascarar(0);
  teclado_esquecer();
  printf("B7 core OK\n");
}

static void testarB14(void) {
  diarioui_fechar();
  diarioui_abrir();
  assert(diarioui_aberto() == 1);
  assert(diarioui_teste_sync_disponivel() == 0);

  SDL_Event up = mkKey(SDL_KEYDOWN, SDLK_UP);
  SDL_Event down = mkKey(SDL_KEYDOWN, SDLK_DOWN);
  SDL_Event right = mkKey(SDL_KEYDOWN, SDLK_RIGHT);
  SDL_Event left = mkKey(SDL_KEYDOWN, SDLK_LEFT);
  SDL_Event ok = mkKey(SDL_KEYDOWN, SDLK_RETURN);

  /* Z_MURAL -> Z_FILTROS -> Z_CAB (CAB_MES_ANT) -> 1x RIGHT pula para CAB_COFRE -> OK abre FOLHA_SYNC */
  diarioui_evento(&up);
  diarioui_evento(&up);
  diarioui_evento(&right);
  diarioui_evento(&ok);
  assert(diarioui_cobre_ilha() == 1);

  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));
  assert(diarioui_teste_sync_foco() == 0); /* Entrar focado; Sincronizar agora bloqueado */
  diarioui_evento(&left);
  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));
  diarioui_evento(&right);
  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));
  diarioui_evento(&up);
  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));
  diarioui_evento(&down);
  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));
  diarioui_evento(&ok);
  assert(diarioui_pediu_sync() == 0);
  assert(diarioui_pediu_login() == 1);
  assert(diarioui_cobre_ilha() == 0);
  diarioui_fechar();
  printf("B14 core OK\n");
}

static void testarF03TabelaE(void) {
  static const char *notas =
    "• A reprodução não trava mais em TVs LG\n"
    "• A Home abre mais rápido\n"
    "• Legendas mantêm o tamanho após avançar\n";

  /* P1-3: extrairChangelogItens filtra cabecalhos de secao \x01 */
  {
    static const char *notasSecao =
      "\x01Novidades\n"
      "• A reprodução não trava mais em TVs LG\n"
      "\x01Correções\n"
      "• A Home abre mais rápido\n"
      "• Legendas mantêm o tamanho após avançar\n";
    atualizacao_teste_f03(0, -1.0f, "", "2.1.4", notasSecao, 0, 1);
    char itens[3][140];
    int nIt = atualizacao_teste_changelog(itens, 3);
    assert(nIt == 3);
    for (int i = 0; i < nIt; i++) assert((unsigned char)itens[i][0] != 0x01u);
    assert(strcmp(itens[0], "A reprodução não trava mais em TVs LG") == 0);
  }

  /* U1: AT_PARADO com podeInst = 1 -> foco = 0 (Depois) */
  atualizacao_teste_f03(0, -1.0f, "", "2.1.4", notas, 0, 1);
  assert(atualizacao_aberta() == 1);
  assert(atualizacao_cobre_ilha() == 1);
  assert(atualizacao_teste_foco() == 0);

  /* U4: AT_PRONTO com encenada = 1 -> foco = 0 (Depois), RIGHT -> 1, LEFT -> 0 */
  atualizacao_teste_f03(3, 100.0f, "", "2.1.4", notas, 1, 1);
  assert(atualizacao_teste_foco() == 0);
  SDL_Event left = mkKey(SDL_KEYDOWN, SDLK_LEFT);
  SDL_Event right = mkKey(SDL_KEYDOWN, SDLK_RIGHT);
  atualizacao_evento(&right);
  assert(atualizacao_teste_foco() == 1);
  atualizacao_evento(&left);
  assert(atualizacao_teste_foco() == 0);

  /* U5: AT_FALHOU -> foco = 0 (Tentar de novo) */
  atualizacao_teste_f03(4, 0.0f, "Verificando", "2.1.4", notas, 0, 1);
  assert(atualizacao_teste_foco() == 0);

  SDL_Event esc = mkKey(SDL_KEYDOWN, SDLK_ESCAPE);
  atualizacao_evento(&esc);
  assert(atualizacao_aberta() == 0);

  /* P1-1: OK bloqueado no morph P5, repeat bloqueado em OK e Voltar, DELETE ignorado */
  {
    int animAnt = valor[AJ_ANIM];
    valor[AJ_ANIM] = 0;
    atualizacao_teste_f03(0, -1.0f, "", "2.1.4", notas, 0, 0);
    atualizacao_evento(&esc);
    assert(atualizacao_aberta() == 0);
    atualizacao_abrir();
    assert(atualizacao_aberta() == 1);
    SDL_Event okD = mkKey(SDL_KEYDOWN, SDLK_RETURN);
    SDL_Event okU = mkKey(SDL_KEYUP, SDLK_RETURN);
    atualizacao_evento(&okD); /* Durante morph P5 (alfaConteudo < 1): nao ativa */
    assert(atualizacao_aberta() == 1);
    for (int i = 0; i < 40; i++) atualizacao_atualizar(0.02f, (Uint32)(2000 + i * 20));
    atualizacao_evento(&okU); /* Solta para limpar bloqueio do morph */
    SDL_Event okRep = mkKey(SDL_KEYDOWN, SDLK_RETURN);
    okRep.key.repeat = 1;
    atualizacao_evento(&okRep);
    assert(atualizacao_aberta() == 1);
    SDL_Event escRep = mkKey(SDL_KEYDOWN, SDLK_ESCAPE);
    escRep.key.repeat = 1;
    atualizacao_evento(&escRep);
    assert(atualizacao_aberta() == 1);
    SDL_Event delK = mkKey(SDL_KEYDOWN, SDLK_DELETE);
    atualizacao_evento(&delK);
    assert(atualizacao_aberta() == 1);
    atualizacao_evento(&okD); /* Foco em Depois/Fechar sem repeat apos morph: fecha */
    assert(atualizacao_aberta() == 0);
    valor[AJ_ANIM] = animAnt;
  }
  printf("F03 Tabela E + P1-1 + P1-3 core OK\n");
}

static void testarI04I07G09(void) {
  static IlhaModal mEnq, mJuntos, mCrash;
  IlhaAvisoEx ex;
  ilha_relogio_visivel(1);
  ilha_coberta(0);

  /* I04 Enquete: foco inicial = 1 (Agora nao) */
  memset(&mEnq, 0, sizeof mEnq);
  snprintf(mEnq.kicker, sizeof mEnq.kicker, "%s", "Enquete");
  snprintf(mEnq.titulo, sizeof mEnq.titulo, "%s", "Como esta a fluidez da Home?");
  snprintf(mEnq.texto, sizeof mEnq.texto, "%s", "Leva poucos segundos.");
  mEnq.nBotoes = 3;
  mEnq.focoInicial = 1;
  snprintf(mEnq.botao[0], sizeof mEnq.botao[0], "%s", "Responder");
  snprintf(mEnq.botao[1], sizeof mEnq.botao[1], "%s", "Agora não");
  mEnq.cabecalho = 1;
  snprintf(mEnq.botao[2], sizeof mEnq.botao[2], "%s", "Não receber mais enquetes");
  /* Queue + priority (render suite validates opened modal focus inside ilha_desenhar) */
  memset(&ex, 0, sizeof ex);
  ex.chave = "enquete:v1"; ex.tipo = ILHA_ACENTO; ex.texto = "Enquete"; ex.ms = 10000u; ex.modal = &mEnq; ex.abrir = 1;
  ilha_avisar_ex(&ex);
  assert(strcmp(ilha_aviso_vez(), "enquete:v1") == 0);
  assert(mEnq.focoInicial == 1);

  /* I07 Juntos: foco inicial = 1 (Agora nao), enqueue behind P2 */
  memset(&mJuntos, 0, sizeof mJuntos);
  snprintf(mJuntos.kicker, sizeof mJuntos.kicker, "%s", "Juntos");
  snprintf(mJuntos.titulo, sizeof mJuntos.titulo, "%s", "The Martian");
  snprintf(mJuntos.texto, sizeof mJuntos.texto, "%s", "Quer assistir este episódio agora?");
  snprintf(mJuntos.rostoNome, sizeof mJuntos.rostoNome, "%s", "Sam");
  mJuntos.nBotoes = 2;
  mJuntos.focoInicial = 1;
  snprintf(mJuntos.botao[0], sizeof mJuntos.botao[0], "%s", "Entrar");
  snprintf(mJuntos.botao[1], sizeof mJuntos.botao[1], "%s", "Agora não");
  memset(&ex, 0, sizeof ex);
  ex.chave = "juntos:c:1"; ex.tipo = ILHA_ACENTO; ex.texto = "Convite"; ex.rostoNome = "Sam"; ex.ms = 10000u; ex.modal = &mJuntos; ex.abrir = 1;
  ilha_avisar_ex(&ex);
  assert(ilha_tem("juntos:c:1") == 1);

  /* G09 AV_CRASH (ILHA_ERRO = P1) fura a fila na frente de I04/I07 */
  memset(&mCrash, 0, sizeof mCrash);
  snprintf(mCrash.kicker, sizeof mCrash.kicker, "%s", "Aviso");
  snprintf(mCrash.titulo, sizeof mCrash.titulo, "%s", "O app fechou sozinho da última vez");
  mCrash.cabecalho = 1;
  mCrash.nBotoes = 2;
  mCrash.focoInicial = 0;
  snprintf(mCrash.botao[0], sizeof mCrash.botao[0], "%s", "Agora não");
  snprintf(mCrash.botao[1], sizeof mCrash.botao[1], "%s", "Enviar registro");
  memset(&ex, 0, sizeof ex);
  ex.chave = "av:crash:1"; ex.tipo = ILHA_ERRO; ex.texto = "O app fechou sozinho da última vez"; ex.ms = 10000u; ex.modal = &mCrash; ex.abrir = 1;
  ilha_avisar_ex(&ex);
  assert(strcmp(ilha_aviso_vez(), "av:crash:1") == 0);
  ilha_retirar("av:crash:1");
  ilha_retirar("enquete:v1");
  assert(strcmp(ilha_aviso_vez(), "juntos:c:1") == 0);
  ilha_retirar("juntos:c:1");
  assert(strcmp(ilha_aviso_vez(), "") == 0);
  printf("I04 + I07 + G09 core OK\n");
}

static void conferirPin(int foco, int digitos) {
  int slot, camada, tecla, previa, dig;
  perfilsel_lote4_teste_foco(&slot, &camada, &tecla, &previa, &dig);
  assert(camada == 2 && tecla == foco && dig == digitos);
}

static void testarF01F02Pin(void) {
  SDL_Event left = mkKey(SDL_KEYDOWN, SDLK_LEFT);
  SDL_Event right = mkKey(SDL_KEYDOWN, SDLK_RIGHT);
  SDL_Event down = mkKey(SDL_KEYDOWN, SDLK_DOWN);
  SDL_Event ok = mkKey(SDL_KEYDOWN, SDLK_RETURN);
  SDL_Event back = mkKey(SDL_KEYDOWN, SDLK_ESCAPE);

  /* A antiga ação Mostrar é inválida. O foco volta ao 5 da grade 3×4. */
  perfilsel_teste_f01_f02("Ana", 1, 0, 0, 13);
  conferirPin(4, 1);
  perfilsel_evento(&left);
  perfilsel_evento(&down);
  conferirPin(6, 1);
  perfilsel_evento(&down); /* 7 → 0, pulando a célula vazia. */
  perfilsel_evento(&left);
  conferirPin(10, 1);
  perfilsel_evento(&ok);
  conferirPin(10, 2);
  perfilsel_evento(&right);
  perfilsel_evento(&right);
  perfilsel_evento(&down);
  conferirPin(11, 2);
  perfilsel_evento(&ok); /* Apagar */
  conferirPin(11, 1);
  perfilsel_evento(&back);
  conferirPin(11, 0);
  perfilsel_evento(&back);
  int slot, camada, tecla, previa, dig;
  perfilsel_lote4_teste_foco(&slot, &camada, &tecla, &previa, &dig);
  assert(camada == 0 && dig == 0 && !perfilsel_concluido() && !perfilsel_quer_sair());

  /* O erro limpa os quatro pontos e a célula vazia também é inválida. */
  perfilsel_teste_f01_f02("Ana", 4, 1, 2, 9);
  conferirPin(4, 0);
  perfilsel_evento(&ok);
  conferirPin(4, 1);
  perfilsel_iniciar();
  printf("F01 + F02 PIN core OK\n");
}

static void testarF06F07P6(void) {
  CatItem ci;
  memset(&ci, 0, sizeof ci);
  snprintf(ci.imdb, sizeof ci.imdb, "tt3659388");
  snprintf(ci.tipo, sizeof ci.tipo, "movie");
  snprintf(ci.titulo, sizeof ci.titulo, "The Martian");
  ci.restanteMin = 86;
  ctx_abrir_sessao();

  ctx_f06_abrir_teste(&ci, "Filme · 1 h 26 min restantes", 0);
  assert(ctx_f06_ativo() == 1);
  assert(ctx_cobre_ilha() == 1);
  assert(ctx_f06_foco() == 0); /* foco seguro inicial = Reproduzir */
  assert(ctx_f06_p6_armado() == 0);

  SDL_Event down = mkKey(SDL_KEYDOWN, SDLK_DOWN);
  SDL_Event up = mkKey(SDL_KEYDOWN, SDLK_UP);
  SDL_Event esc = mkKey(SDL_KEYDOWN, SDLK_ESCAPE);
  SDL_Event okD = mkKey(SDL_KEYDOWN, SDLK_RETURN);
  SDL_Event okU = mkKey(SDL_KEYUP, SDLK_RETURN);

  ctx_evento(&down);
  assert(ctx_f06_foco() == 1);

  /* 1o OK arma P6 */
  ctx_evento(&okD);
  ctx_evento(&okU);
  assert(ctx_f06_ativo() == 1);
  assert(ctx_f06_p6_armado() == 1);

  /* Back quando armado desarma P6 sem fechar */
  ctx_evento(&esc);
  assert(ctx_f06_ativo() == 1);
  assert(ctx_f06_p6_armado() == 0);

  /* UP volta para Reproduzir */
  ctx_evento(&up);
  assert(ctx_f06_foco() == 0);

  /* Volta para Remover, arma P6 e confirma no 2o OK */
  ctx_evento(&down);
  ctx_evento(&okD);
  ctx_evento(&okU);
  assert(ctx_f06_p6_armado() == 1);
  ctx_evento(&okD);
  ctx_evento(&okU);
  assert(ctx_f06_ativo() == 0);
  ctx_abrir_sessao();

  /* R2-P0-1: ctx_atualizar() mantem F06 aberto e abrirComum() limpa f06Ativo/f06P5 */
  {
    ctx_f06_abrir_teste(&ci, "Filme · 1 h 26 min restantes", 0);
    for (int i = 0; i < 10; i++) {
      ctx_atualizar(0.02f, (Uint32)(5000 + i * 20));
      assert(ctx_aberto() == 1);
      assert(ctx_f06_ativo() == 1);
      assert(ctx_cobre_ilha() == 1);
    }
    ctx_abrir_salvo(&ci);
    assert(ctx_aberto() == 1);
    assert(ctx_f06_ativo() == 0);
    assert(ctx_cobre_ilha() == 0);
    for (int i = 0; i < 2; i++) {
      ctx_atualizar(0.02f, (Uint32)(5300 + i * 20));
      assert(ctx_aberto() == 1);
      assert(ctx_f06_ativo() == 0);
      assert(ctx_cobre_ilha() == 0);
    }
    ctx_abrir_sessao();
  }

  /* R2-P1-1: setas bloqueadas e Voltar fecha limpo durante M21_ABRINDO de F06 */
  {
    int animAnt = valor[AJ_ANIM];
    valor[AJ_ANIM] = 0;

    /* Ciclo A: Voltar no quadro 0 (p == 0, fecha imediato para M21_FECHADO) */
    ctx_f06_abrir_teste(&ci, "Filme · 1 h 26 min restantes", -1);
    assert(ctx_aberto() == 1 && ctx_f06_ativo() == 1 && ctx_cobre_ilha() == 1);
    ctx_evento(&down);
    assert(ctx_f06_foco() == 0);
    ctx_evento(&esc);
    assert(ctx_aberto() == 0 && ctx_f06_ativo() == 0 && ctx_cobre_ilha() == 0);
    ctx_atualizar(0.02f, 5900);
    assert(ctx_aberto() == 0 && ctx_f06_ativo() == 0 && ctx_cobre_ilha() == 0);

    /* Ciclo B: Voltar no meio do morph M21_ABRINDO (transita M21_FECHANDO -> M21_FECHADO) */
    ctx_abrir_sessao();
    ctx_f06_abrir_teste(&ci, "Filme · 1 h 26 min restantes", -1);
    ctx_atualizar(0.02f, 6000);
    ctx_atualizar(0.02f, 6020);
    assert(ctx_aberto() == 1 && ctx_f06_ativo() == 1 && ctx_cobre_ilha() == 1);
    assert(ctx_f06_foco() == 0);

    SDL_Event right = mkKey(SDL_KEYDOWN, SDLK_RIGHT);
    ctx_evento(&down);
    ctx_evento(&right);
    assert(ctx_f06_foco() == 0);

    SDL_Event escRep = mkKey(SDL_KEYDOWN, SDLK_ESCAPE);
    escRep.key.repeat = 1;
    ctx_evento(&escRep);
    assert(ctx_aberto() == 1 && ctx_f06_ativo() == 1);

    ctx_evento(&esc);
    assert(ctx_aberto() == 0 && ctx_f06_ativo() == 0);
    for (int i = 0; i < 30; i++) ctx_atualizar(0.02f, (Uint32)(6040 + i * 20));
    assert(ctx_aberto() == 0 && ctx_f06_ativo() == 0 && ctx_cobre_ilha() == 0);

    /* Ciclo C: abre M21_ABRINDO ate M21_ABERTO, foco passa a navegar depois */
    ctx_abrir_sessao();
    ctx_f06_abrir_teste(&ci, "Filme · 1 h 26 min restantes", -1);
    for (int i = 0; i < 25; i++) {
      ctx_atualizar(0.02f, (Uint32)(7000 + i * 20));
      assert(ctx_aberto() == 1 && ctx_f06_ativo() == 1 && ctx_cobre_ilha() == 1);
    }
    ctx_evento(&down);
    assert(ctx_f06_foco() == 1);

    valor[AJ_ANIM] = animAnt;
    ctx_abrir_sessao();
  }

  printf("F06 + F07 P6 + R2 core OK\n");
}

int main(void) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/f09-c2-core-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  snprintf(dirAjustes, sizeof dirAjustes, "%s", dir);
  ajustes_iniciar();

  testarB3eG01();
  testarB7();
  testarB14();
  testarF03TabelaE();
  testarI04I07G09();
  testarF01F02Pin();
  testarF06F07P6();

  printf("f09_c2_core: tudo ok\n");
  return 0;
}
