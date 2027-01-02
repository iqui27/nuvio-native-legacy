// REGRAS DA ILHA NA TV (Fluxo 01, Lotes 5/6), pelo app inteiro e o despacho
// real de app_evento. Sem capturas: so asserções.
//
//   1. PRIMEIRO "+" (ilhasalvar.c): na TV a pergunta "Onde o + salva?" fica na
//      pilula esperando o OK (os modais so abrem com OK) — e o titulo ja esta
//      na lista local, gravada em disco. Sair do app antes de responder nao o
//      perde; responder depois nao o duplica.
//   2. RELOGIO DESLIGADO EM AJUSTES: o aviso interativo na pilula (Trakt
//      desconectado, acao) continua abrindo pelo toque curto de AZUL/CH+
//      (KEYDOWN arma, KEYUP solta), com quadros no meio. O relogio parado e os
//      cartoes seguem fora do alcance.
//   3. DESFAZER DE SALVOS: Voltar so recolhe o modal; a pilula reabre enquanto
//      o aviso vale. Um botao responde de vez e o Undo continua uma vez so.
//   4. RELOGIO SOB O VEU DE UM MENU: ele se desenha, mas o clique em cima dele
//      chega ao fundo do menu, que o fecha; sem menu, abre Salvos.
//
//   bash tests/fluxo01_ilha_regras.sh
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "app.h"
#include "avisodisp.h"
#include "biblioteca.h"
#include "catalogo.h"
#include "dados.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "ilhasalvar.h"
#include "ilhasinais.h"
#include "layout.h"
#include "perfis.h"
#include "ponteiro.h"
#include "salvos.h"
#include <time.h>

static Uint32 agora = 1000;
#ifdef __APPLE__
// No macOS o ld64 usa two-level namespace; definir estes simbolos aqui
// intercepta as chamadas dos objetos do app sem depender de -Wl,--wrap=.
Uint32 SDL_GetTicks(void) { return agora; }
time_t time(time_t *out) {
  const time_t fixo = 1796765580;
  if (out) *out = fixo;
  return fixo;
}
#else
Uint32 __wrap_SDL_GetTicks(void) { return agora; }
time_t __wrap_time(time_t *out) {
  const time_t fixo = 1796765580;
  if (out) *out = fixo;
  return fixo;
}
#endif

static Fluxo00Shot shot;
static int coberta;
static CatItem catalogo[2];

// O mesmo que app_desenhar faz com a ilha a cada quadro, fora do player.
static void passo(Uint32 ms) {
  agora += ms;
  fluxo00_shot_quadro(shot, agora);
  ilha_relogio_visivel(ajustes_relogio_ligado());
  ilha_posicionar(1);
  ilha_coberta(coberta);
  ilha_desenhar(agora);
}

static void assentar(void) {
  for (int i = 0; i < 22; i++) passo(84);
}

static void cena(int relogio) {
  ilha_abrir_sessao();
  while (ilha_aviso_vez()[0]) {
    char chave[80];
    snprintf(chave, sizeof chave, "%s", ilha_aviso_vez());
    ilha_retirar(chave);
  }
  coberta = 0;
  // valor 0 = ligado (ajustes.c, lig()).
  assert(ajustes_shot_valor("relogioTelaLocal", relogio ? 0 : 1));
  assert(!!ajustes_relogio_ligado() == !!relogio);
  assentar();
}

static SDL_Event teclaSym(Uint32 tipo, SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = tipo;
  e.key.keysym.sym = k;
  return e;
}

static SDL_Event teclaScan(Uint32 tipo, int sc) {
  SDL_Event e = {0};
  e.type = tipo;
  e.key.keysym.scancode = (SDL_Scancode)sc;
  return e;
}

// Toque curto: KEYDOWN, quadros com a tecla descida, KEYUP.
static void toque(SDL_Event ev) {
  ev.type = SDL_KEYDOWN;
  app_evento(&ev);
  assert(!ilha_modal_aberto());
  passo(16); passo(16); passo(16);
  ev.type = SDL_KEYUP;
  app_evento(&ev);
}

static void pulsoTecla(SDL_Keycode k) {
  SDL_Event ev = teclaSym(SDL_KEYDOWN, k);
  app_evento(&ev);
  passo(16);
  ev.type = SDL_KEYUP;
  app_evento(&ev);
}

static IlhaModal modalTrakt(void) {
  IlhaModal m = {.tipo = ILHA_ERRO, .nBotoes = 2};
  snprintf(m.titulo, sizeof m.titulo, "Trakt disconnected");
  snprintf(m.texto, sizeof m.texto, "The Trakt session expired. Reconnect to keep your watch history in sync.");
  snprintf(m.icone, sizeof m.icone, "aj_link-2-off");
  snprintf(m.botao[0], sizeof m.botao[0], "Reconnect");
  snprintf(m.botao[1], sizeof m.botao[1], "Later");
  return m;
}

static void avisoTrakt(const char *chave) {
  static IlhaModal m;
  m = modalTrakt();
  ilha_avisar_ex(&(IlhaAvisoEx){.chave = chave, .tipo = ILHA_ERRO, .texto = "Trakt disconnected",
                                .ms = 9000u, .icone = "aj_link-2-off", .modal = &m});
  assentar();
  assert(!ilha_modal_aberto());
}

static void fecharModal(void) {
  ilha_modal_fechar(1);
  assentar();
  assert(!ilha_modal_aberto() && !ilha_relogio_focado());
}

static int salvoNoDisco(const char *imdb) {
  char nome[32];
  snprintf(nome, sizeof nome, "salvos-p%d.txt", salvos_perfil_atual());
  char *s = dados_ler(nome);
  int tem = s && strstr(s, imdb) != NULL;
  free(s);
  return tem;
}

// Reinicio do app: a memoria vai embora, o disco fica.
static void reabrirApp(void) {
  int perfil = salvos_perfil_atual();
  ilhasalvar_abrir_sessao();
  ilha_abrir_sessao();
  salvos_perfil(perfil + 1);
  salvos_perfil(perfil);
  salvos_iniciar();
}

static void limparEstadoSalvar(void) {
  dados_apagar("salvar-perguntado.txt");
  dados_apagar("salvos-intro.txt");
  dados_apagar("salvar-pendente.txt");
  dados_apagar("salvar-fila-remota.txt");
  for (int i = 0; i < 2; i++) {
    salvos_definir(&catalogo[i], 0);
    cat_definir_na_lista(i, 0);
  }
  assert(salvos_n() == 0);
}

static void primeiroSalvar(void) {
  const CatItem *ci = &catalogo[0];
  const CatItem *ci2 = &catalogo[1];
  cena(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_LOCAL);
  limparEstadoSalvar();

  // O "+" do detalhe (app.c) na primeira vez: a pergunta vai para a ilha.
  assert(ilhasalvar_perguntar(ci, 1));
  assert(ilhasalvar_pergunta_aberta());
  assentar();
  // TV: a pilula espera o OK; o modal nao cresce sozinho (Lote 5).
  assert(!ilha_modal_aberto() && ilha_tem("salvar:onde"));
  // ...e o titulo ja esta na lista local, no disco, antes da resposta.
  assert(salvos_tem(ci->imdb));
  assert(salvoNoDisco(ci->imdb));
  { char *s = dados_ler("salvar-perguntado.txt"); assert(!s); }
  { char *p = dados_ler("salvar-pendente.txt");
    assert(p && strstr(p, ci->imdb));
    free(p); }

  // Sai do app antes de responder e antes do prazo de 60 s do aviso.
  reabrirApp();
  assert(!ilhasalvar_pergunta_aberta());
  assert(salvos_tem(ci->imdb) && salvos_n() == 1);
  puts("regra 1a: primeiro + sobrevive a saida sem resposta");

  // Ao reabrir e salvar outro titulo, a escolha de destino nao pode sumir.
  assert(ilhasalvar_perguntar(ci2, 1));
  assert(ilhasalvar_pergunta_aberta());
  assentar();
  assert(ilha_tem("salvar:onde"));
  assert(salvos_tem(ci2->imdb) && salvos_n() == 2);
  { char *p = dados_ler("salvar-pendente.txt");
    assert(p && strstr(p, ci->imdb) && strstr(p, ci2->imdb));
    free(p); }
  puts("regra 1a-ext: pergunta reaparece apos reiniciar sem resposta");

  // Respondida (Lista do Nuvio), grava a marca e limpa o estado pendente.
  ilhasalvar_acao("salvar:onde", 1);
  assert(!ilhasalvar_pergunta_aberta());
  { char *s = dados_ler("salvar-perguntado.txt"); assert(s); free(s); }
  { char *s = dados_ler("salvar-pendente.txt"); assert(!s); }
  assert(salvos_tem(ci->imdb) && salvos_tem(ci2->imdb) && salvos_n() == 2);
  assert(!ilhasalvar_perguntar(ci, 1));
  puts("regra 1b: resposta grava a marca sem duplicar e fecha pendencia");

  // Usuario legado com lista preenchida e sem arquivo pendente segue sem reabrir pergunta.
  cena(1);
  dados_apagar("salvar-perguntado.txt");
  dados_apagar("salvos-intro.txt");
  dados_apagar("salvar-pendente.txt");
  reabrirApp();
  assert(salvos_n() == 2);
  assert(!ilhasalvar_perguntar(ci2, 1));
  puts("regra 1b-legado: usuario legado com lista nao e reperguntado");

  // Fechar/vencer aviso sem escolher botao (Voltar/timeout -> concluir(-1)).
  cena(1);
  limparEstadoSalvar();
  assert(ilhasalvar_perguntar(ci, 1));
  { char *s = dados_ler("salvar-pendente.txt"); assert(s); free(s); }
  assentar();
  ilha_retirar("salvar:onde");
  assentar();
  passo(700);
  ilhasalvar_passo(agora);
  assert(!ilhasalvar_pergunta_aberta());
  { char *s = dados_ler("salvar-perguntado.txt"); assert(s); free(s); }
  { char *s = dados_ler("salvar-pendente.txt"); assert(!s); }
  assert(salvos_tem(ci->imdb) && salvos_n() == 1);
  puts("regra 1b-timeout: concluir(-1) limpa pendencia e preserva titulo");

  limparEstadoSalvar();
  cena(1);
}

static void removerDurantePergunta(void) {
  const CatItem *ci = &catalogo[0];
  const CatItem *ci2 = &catalogo[1];
  cena(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_LOCAL);
  limparEstadoSalvar();

  // 1. Lista Nuvio ativa: salva primeiro titulo -> reconciliacao marca no catalogo.
  assert(ilhasalvar_perguntar(ci, 1));
  assert(salvos_tem(ci->imdb));
  salvos_reconciliar();
  assert(biblioteca_na_lista(0) == 1);
  assentar();
  assert(ilha_tem("salvar:onde"));

  // Toca novamente para REMOVER (entrar == 0, igual app.c:rotearDetalhe).
  int entrar = !biblioteca_na_lista(0);
  assert(entrar == 0);
  assert(!ilhasalvar_perguntar(ci, entrar));
  assert(!ilhasalvar_pergunta_aberta());
  assert(!ilha_tem("salvar:onde"));
  salvos_definir(ci, 0);
  cat_definir_na_lista(0, 0);
  assert(!salvos_tem(ci->imdb) && salvos_n() == 0 && !biblioteca_na_lista(0));

  // Mesmo vencendo 60 s ou chegando acao atrasada, o titulo removido nao volta.
  passo(61000);
  ilhasalvar_passo(agora);
  ilhasalvar_acao("salvar:onde", 1);
  assert(!salvos_tem(ci->imdb) && salvos_n() == 0);
  { char *s = dados_ler("salvar-perguntado.txt"); assert(!s); }

  // Proximo salvar continua oferecendo a escolha; sufixo :T:E na remocao tambem cancela.
  assert(ilhasalvar_perguntar(ci2, 1));
  assentar();
  assert(ilhasalvar_pergunta_aberta() && ilha_tem("salvar:onde"));
  { CatItem ep = *ci2;
    snprintf(ep.imdb, sizeof ep.imdb, "%.50s:1:1", ci2->imdb);
    assert(!ilhasalvar_perguntar(&ep, 0)); }
  assert(!ilhasalvar_pergunta_aberta() && !ilha_tem("salvar:onde"));
  salvos_definir(ci2, 0);
  cat_definir_na_lista(1, 0);
  puts("regra 1c: remover com pergunta pendente nao bloqueia nem ressuscita item");

  // 2. Remover com o modal "Onde o + salva?" ja aberto na tela tambem fecha tudo.
  cena(1);
  limparEstadoSalvar();
  assert(ilhasalvar_perguntar(ci, 1));
  assentar();
  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assert(ilha_modal_aberto());
  assert(!ilhasalvar_perguntar(ci, 0));
  assert(!ilha_modal_aberto() && !ilha_modal_visivel() && !ilhasalvar_pergunta_aberta() && !ilha_tem("salvar:onde"));
  salvos_definir(ci, 0);
  cat_definir_na_lista(0, 0);
  puts("regra 1d: remover fecha modal da pergunta aberto");

  // 3. Remover OUTRO titulo salvo enquanto ci2 espera resposta nao perde a pergunta de ci2.
  cena(1);
  limparEstadoSalvar();
  assert(ilhasalvar_perguntar(ci, 1));
  assentar();
  reabrirApp();
  assert(salvos_tem(ci->imdb) && salvos_n() == 1);
  assert(ilhasalvar_perguntar(ci2, 1));
  assentar();
  assert(ilhasalvar_pergunta_aberta() && ilha_tem("salvar:onde"));
  assert(!ilhasalvar_perguntar(ci, 0));
  assert(ilhasalvar_pergunta_aberta() && ilha_tem("salvar:onde"));
  salvos_definir(ci, 0);
  cat_definir_na_lista(0, 0);
  ilhasalvar_acao("salvar:onde", 1);
  assert(!ilhasalvar_pergunta_aberta());
  assert(!salvos_tem(ci->imdb) && salvos_tem(ci2->imdb) && salvos_n() == 1);
  puts("regra 1e: remover outro titulo preserva a pergunta pendente");

  limparEstadoSalvar();
  cena(1);
}

static int desfezVoltar;
static void desfazerVoltar(const void *ctx) {
  (void)ctx;
  desfezVoltar++;
}

static void postarAcaoVoltar(int manter) {
  int ctx = 0;
  ilhaacao_feita(&(IlhaAcao){.icone = "aj_bookmark", .frase = "Saved to Nuvio list",
                             .titulo = "Severance", .tipo = ILHA_ACENTO, .voltarMantem = manter,
                             .desfazer = desfazerVoltar, .ctx = &ctx, .ctxN = sizeof ctx});
  assentar();
}

static void outroAvisoVoltarConsome(void) {
  cena(1);
  avisoTrakt("trakt-voltar-consome");
  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assert(ilha_modal_aberto());
  pulsoTecla(SDLK_ESCAPE);
  assentar();
  assert(!ilha_modal_aberto());
  assert(strcmp(ilha_aviso_vez(), "trakt-voltar-consome"));
  assert(!ilha_ok_tem_acao());
  ilha_retirar("trakt-voltar-consome");

  cena(1);
  ilhaacao_abrir_sessao();
  desfezVoltar = 0;
  postarAcaoVoltar(0);
  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assert(ilha_modal_aberto());
  pulsoTecla(SDLK_ESCAPE);
  assentar();
  assert(strcmp(ilha_aviso_vez(), ILHA_ACAO_CHAVE));
  assert(desfezVoltar == 0);
  ilhaacao_abrir_sessao();
  puts("regra 4a: Voltar preserva o comportamento dos outros avisos");
}

static void acaoVoltarReabreDesfazer(void) {
  char chave[80];
  cena(1);
  ilhaacao_abrir_sessao();
  desfezVoltar = 0;
  postarAcaoVoltar(1);
  assert(!strcmp(ilha_aviso_vez(), ILHA_ACAO_CHAVE));
  assert(ilha_ok_tem_acao());

  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assert(ilha_modal_aberto());
  pulsoTecla(SDLK_ESCAPE);
  assentar();
  assert(!ilha_modal_aberto());
  assert(desfezVoltar == 0);
  assert(ilha_aviso_pediu(chave, sizeof chave) == 0);
  assert(!strcmp(ilha_aviso_vez(), ILHA_ACAO_CHAVE));
  assert(ilha_ok_tem_acao());

  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assert(ilha_modal_aberto());
  pulsoTecla(SDLK_RETURN);
  assert(!ilha_modal_aberto());
  assert(ilha_aviso_pediu(chave, sizeof chave) == 1 && !strcmp(chave, ILHA_ACAO_CHAVE));
  ilhaacao_botao(1);
  ilhaacao_botao(1);
  assert(desfezVoltar == 1);
  assert(!ilhaacao_tem_desfazer());
  assentar();
  assert(!ilha_ok_tem_acao());
  ilhaacao_abrir_sessao();
  puts("regra 4b: Voltar nao executa; reabre Desfazer uma vez e confirmar consome");
}

static void acaoVoltarOkConsome(void) {
  char chave[80];
  cena(1);
  ilhaacao_abrir_sessao();
  desfezVoltar = 0;
  postarAcaoVoltar(1);
  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assert(ilha_modal_aberto());
  pulsoTecla(SDLK_ESCAPE);
  assentar();
  assert(ilha_ok_tem_acao());
  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assert(ilha_modal_aberto());
  pulsoTecla(SDLK_RIGHT);
  pulsoTecla(SDLK_RETURN);
  assert(!ilha_modal_aberto());
  assert(ilha_aviso_pediu(chave, sizeof chave) == 2 && !strcmp(chave, ILHA_ACAO_CHAVE));
  ilhaacao_botao(2);
  assert(desfezVoltar == 0);
  assert(!ilhaacao_tem_desfazer());
  assentar();
  assert(!ilha_ok_tem_acao());
  ilhaacao_abrir_sessao();
  puts("regra 4c: Ok apos Voltar responde de vez sem executar Desfazer");
}

static void acaoVoltarExpira(void) {
  cena(1);
  ilhaacao_abrir_sessao();
  desfezVoltar = 0;
  postarAcaoVoltar(1);
  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assert(ilha_modal_aberto());
  pulsoTecla(SDLK_ESCAPE);
  assentar();
  assert(!strcmp(ilha_aviso_vez(), ILHA_ACAO_CHAVE));
  for (int i = 0; i < 60; i++) passo(100);
  assert(strcmp(ilha_aviso_vez(), ILHA_ACAO_CHAVE));
  assert(!ilha_ok_tem_acao());
  assert(desfezVoltar == 0);
  ilhaacao_abrir_sessao();
  puts("regra 4d: aviso vencido nao reabre nem executa Desfazer");
}

static void relogioDesligado(void) {
  // Relogio LIGADO (referencia): o toque abre o modal do aviso.
  cena(1);
  avisoTrakt("trakt");
  assert(ilha_ok_tem_acao());
  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assert(ilha_modal_aberto());
  fecharModal();

  // Relogio DESLIGADO: o mesmo aviso, as tres teclas (S, CH+, AZUL).
  cena(0);
  avisoTrakt("trakt");
  assert(ilha_ok_tem_acao());
  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assert(ilha_modal_aberto());
  assert(!ilha_relogio_focado());
  fecharModal();

  avisoTrakt("trakt-ch");
  toque(teclaScan(SDL_KEYDOWN, NV_SCANCODE_CH_UP));
  assert(ilha_modal_aberto());
  fecharModal();

  avisoTrakt("trakt-azul");
  toque(teclaScan(SDL_KEYDOWN, NV_SCANCODE_BLUE));
  assert(ilha_modal_aberto());
  fecharModal();

  avisoTrakt("trakt-pgup");
  toque(teclaSym(SDL_KEYDOWN, SDLK_PAGEUP));
  assert(ilha_modal_aberto());
  fecharModal();
  puts("regra 2a: relogio desligado, AZUL/CH+ abre o aviso com modal");

  // Aviso com acao (quem pos decide pelo pedido).
  ilha_avisar_ex(&(IlhaAvisoEx){.chave = "atalho-acao", .tipo = ILHA_ACENTO,
                                .texto = "Interactive notice", .ms = 9000u, .acao = 1});
  assentar();
  assert(ilha_ok_tem_acao());
  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  { char chave[80];
    assert(ilha_aviso_pediu(chave, sizeof chave) == 1 && !strcmp(chave, "atalho-acao")); }
  assentar();
  assert(!ilha_relogio_focado());
  puts("regra 2b: relogio desligado, AZUL/CH+ aciona o aviso com acao");

  // Outra tecla no meio cancela: soltar depois nao abre nada.
  avisoTrakt("trakt-cancela");
  { SDL_Event ev = teclaSym(SDL_KEYDOWN, SDLK_s);
    app_evento(&ev);
    passo(16);
    SDL_Event up = teclaSym(SDL_KEYDOWN, SDLK_UP);
    app_evento(&up);
    up.type = SDL_KEYUP;
    app_evento(&up);
    passo(16);
    ev.type = SDL_KEYUP;
    app_evento(&ev);
    assert(!ilha_modal_aberto()); }
  ilha_retirar("trakt-cancela");
  assentar();

  // Pilula coberta por uma camada: o aviso esta la, mas nao recebe a tecla.
  avisoTrakt("trakt-coberto");
  coberta = 1; assentar();
  assert(!ilha_ok_tem_acao());
  { SDL_Event ev = teclaSym(SDL_KEYDOWN, SDLK_s);
    app_evento(&ev); passo(16);
    ev.type = SDL_KEYUP; app_evento(&ev); }
  assert(!ilha_modal_aberto());
  coberta = 0;
  ilha_retirar("trakt-coberto");
  assentar();

  // Sem aviso, o relogio desligado continua fora: nada de foco nem acao.
  assert(!ilha_ok_tem_acao());
  { SDL_Event ev = teclaSym(SDL_KEYDOWN, SDLK_s);
    app_evento(&ev);
    assert(!ilha_relogio_focado());
    ev.type = SDL_KEYUP;
    app_evento(&ev); }
  assert(!ilha_modal_aberto() && !ilha_relogio_focado());
  puts("regra 2c: relogio desligado em repouso segue sem foco");
  cena(1);
}

static void pendenciaComLegadoETrocaDePerfil(void) {
  const CatItem *ci = &catalogo[0];
  const CatItem *ci2 = &catalogo[1];
  cena(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_LOCAL);
  limparEstadoSalvar();

  // Legado (salvos-intro.txt) sem pendencia nao pergunta.
  assert(dados_gravar("salvos-intro.txt", "1\n"));
  assert(!ilhasalvar_perguntar(ci, 1));
  assert(!ilhasalvar_pergunta_aberta() && !salvos_tem(ci->imdb));

  // Coexistencia: salvar-pendente.txt vence salvos-intro.txt ate concluir().
  assert(dados_gravar("salvar-pendente.txt", "1\n"));
  assert(ilhasalvar_perguntar(ci, 1));
  assert(ilhasalvar_pergunta_aberta() && ilha_tem("salvar:onde"));
  ilhasalvar_acao("salvar:onde", 1);
  assert(!ilhasalvar_pergunta_aberta());
  { char *s = dados_ler("salvar-perguntado.txt"); assert(s); free(s); }
  { char *s = dados_ler("salvar-pendente.txt"); assert(!s); }
  assert(!ilhasalvar_perguntar(ci2, 1));

  // Ja perguntado (salvar-perguntado.txt) vence mesmo se houver pendencia residual.
  assert(dados_gravar("salvar-pendente.txt", "1\n"));
  assert(!ilhasalvar_perguntar(ci2, 1));
  assert(!ilhasalvar_pergunta_aberta());
  puts("regra 1f: pendencia vence marcador legado e respeita salvar-perguntado");

  // Troca de perfil com pendencia aberta no perfil 1: nao vaza para o perfil 2.
  limparEstadoSalvar();
  cena(1);
  assert(ilhasalvar_perguntar(ci, 1));
  assentar();
  assert(ilhasalvar_pergunta_aberta() && ilha_tem("salvar:onde"));
  assert(salvos_tem(ci->imdb) && salvoNoDisco(ci->imdb));

  // Mesmo fluxo de app.c:5451-5456 ao trocar para o perfil 2.
  ilha_modal_fechar(1);
  ilhasalvar_abrir_sessao();
  ilha_abrir_sessao();
  perfis_definir_ativo(2);
  salvos_perfil(2);
  salvos_iniciar();
  assert(salvos_perfil_atual() == 2);
  assert(!ilhasalvar_pergunta_aberta() && !ilha_tem("salvar:onde"));
  assert(!salvos_tem(ci->imdb) && salvos_n() == 0 && !salvoNoDisco(ci->imdb));

  // Frame/timeout e acao tardia apos trocar nao vazam titulo nem gravam perguntado.
  passo(700);
  ilhasalvar_passo(agora);
  ilhasalvar_acao("salvar:onde", 1);
  assert(!salvos_tem(ci->imdb) && salvos_n() == 0 && !salvoNoDisco(ci->imdb));
  { char *s = dados_ler("salvar-perguntado.txt"); assert(!s); }
  { char *s = dados_ler("salvar-pendente.txt"); assert(s); free(s); }

  // Perfil 2 abre sua pergunta sem herdar ci do perfil 1 e conclui com ci2.
  assert(ilhasalvar_perguntar(ci2, 1));
  assentar();
  assert(ilhasalvar_pergunta_aberta() && ilha_tem("salvar:onde"));
  assert(salvos_tem(ci2->imdb) && !salvos_tem(ci->imdb) && salvos_n() == 1);
  ilhasalvar_acao("salvar:onde", 1);
  assert(!ilhasalvar_pergunta_aberta());
  assert(salvos_tem(ci2->imdb) && !salvos_tem(ci->imdb) && salvos_n() == 1);
  assert(salvoNoDisco(ci2->imdb) && !salvoNoDisco(ci->imdb));
  { char *s = dados_ler("salvar-perguntado.txt"); assert(s); free(s); }
  { char *s = dados_ler("salvar-pendente.txt");
    assert(s && strstr(s, ci->imdb) && !strstr(s, ci2->imdb));
    free(s); }

  // Perfil 1 preservou ci intacto e sem ci2.
  perfis_definir_ativo(1);
  salvos_perfil(1);
  salvos_iniciar();
  assert(salvos_tem(ci->imdb) && !salvos_tem(ci2->imdb) && salvos_n() == 1);

  // Limpeza completa de ambos os perfis.
  perfis_definir_ativo(2);
  salvos_perfil(2);
  salvos_iniciar();
  salvos_definir(ci2, 0);
  cat_definir_na_lista(1, 0);
  assert(salvos_n() == 0);
  perfis_definir_ativo(1);
  salvos_perfil(1);
  salvos_iniciar();
  limparEstadoSalvar();
  cena(1);
  puts("regra 1g: troca de perfil isola pendencia aberta sem vazar titulo");
}

static void fecharOutroAvisoPorBotao(int relogio, const char *chaveIlha, const char *dispId) {
  static IlhaModal m;
  cena(relogio);
  memset(&m, 0, sizeof m);
  m.tipo = ILHA_INFO;
  m.nBotoes = 2;
  snprintf(m.kicker, sizeof m.kicker, "System");
  snprintf(m.titulo, sizeof m.titulo, "Notice");
  snprintf(m.texto, sizeof m.texto, "Body text.");
  snprintf(m.icone, sizeof m.icone, "sino");
  snprintf(m.botao[0], sizeof m.botao[0], "Close");
  snprintf(m.botao[1], sizeof m.botao[1], "Dismiss");
  ilha_avisar_ex(&(IlhaAvisoEx){.chave = chaveIlha, .tipo = ILHA_INFO, .icone = "sino",
                                .texto = "Notice", .ms = 9000u, .modal = &m});
  assentar();
  assert(!ilha_modal_aberto());
  assert(!avisodisp_tem(dispId));

  // 1. Abrir modal pelo gesto real AZUL/S e focar o botao 2 ("Dismiss").
  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assentar();
  assert(ilha_modal_aberto() && ilha_modal_visivel());
  pulsoTecla(SDLK_RIGHT);

  // 2. Acionar botao 2 via OK real (KEYDOWN -> KEYUP): fecha modal suavemente e arma avPedido.
  pulsoTecla(SDLK_RETURN);
  assert(!ilha_modal_aberto() && ilha_modal_visivel());
  assert(!avisodisp_tem(dispId));

  // 3. Quadro seguinte: ilhasinais_passo consome avPedido -> avisos_dispensar -> ilha_retirar(chaveIlha).
  passo(16);
  ilhasinais_passo(agora);
  assert(avisodisp_tem(dispId));
  assert(!ilha_modal_aberto());
  // Critico: o recolhimento suave (mola ~0,7s) NAO pode ser cortado a seco por ilha_retirar().
  assert(ilha_modal_visivel());
  passo(16);
  assert(!ilha_modal_aberto() && ilha_modal_visivel());

  // 4. Ao terminar a mola naturalmente, o modal deixa de estar visivel.
  assentar();
  assert(!ilha_modal_aberto() && !ilha_modal_visivel());
}

static void fechamentoSuaveOutroAviso(void) {
  static IlhaModal m;
  fecharOutroAvisoPorBotao(1, "av:teste-fechar-1", "teste-fechar-1");
  fecharOutroAvisoPorBotao(0, "av:teste-fechar-0", "teste-fechar-0");

  // Contraste: se o modal ainda estiver ABERTO (modalAberto == 1), ilha_retirar() fecha seco.
  cena(1);
  memset(&m, 0, sizeof m);
  m.tipo = ILHA_INFO;
  m.nBotoes = 1;
  snprintf(m.titulo, sizeof m.titulo, "Open notice");
  snprintf(m.texto, sizeof m.texto, "Will be removed while open.");
  snprintf(m.icone, sizeof m.icone, "sino");
  snprintf(m.botao[0], sizeof m.botao[0], "Close");
  ilha_avisar_ex(&(IlhaAvisoEx){.chave = "av:teste-aberto", .tipo = ILHA_INFO, .icone = "sino",
                                .texto = "Open notice", .ms = 9000u, .modal = &m});
  assentar();
  toque(teclaSym(SDL_KEYDOWN, SDLK_s));
  assentar();
  assert(ilha_modal_aberto() && ilha_modal_visivel());
  ilha_retirar("av:teste-aberto");
  assert(!ilha_modal_aberto() && !ilha_modal_visivel());
  cena(1);
  puts("regra 3: fechamento suave de outros avisos ate o quadro seguinte e contraste aberto");
}

static int menuFechou;
static void fundoDoMenu(int a, int b) { (void)a; (void)b; menuFechou++; }
static void cliqueNoRelogio(int sobVeu) {
  float x, y, w, h;
  const PonteiroAlvo *v;
  int n, i;
  // O quadro de app_desenhar: o menu registra o fundo dele e a ilha vem depois.
  agora += 16;
  fluxo00_shot_quadro(shot, agora);
  ponteiro_camada();
  ponteiro_alvo(0, 0, 1920, 1080, NULL, fundoDoMenu, 0, 0);
  ilha_relogio_visivel(ajustes_relogio_ligado());
  ilha_posicionar(1);
  ilha_relogio_clicavel(!sobVeu);
  ilha_desenhar(agora);
  ilha_relogio_clicavel(1);
  ponteiro_desenhar();
  assert(ilha_rect(&x, &y, &w, &h));
  n = ponteiro_teste_lista(&v);
  i = ponteiro_achar(v, n, x + w * 0.5f, y + h * 0.5f);
  assert(i >= 0 && v[i].ativar);
  v[i].ativar(v[i].a, v[i].b);
}
static void relogioSobMenu(void) {
  cena(1);
  ponteiro_iniciar();
  ponteiro_teste_toque(1);
  (void)ilha_pediu(NULL, NULL);
  cliqueNoRelogio(1);
  assert(menuFechou == 1 && ilha_pediu(NULL, NULL) == 0);
  cliqueNoRelogio(0);
  assert(menuFechou == 1 && ilha_pediu(NULL, NULL) == ILHA_PEDIU_SALVOS);
  puts("regra 4: sob o veu de um menu o clique no relogio e do menu");
}

int main(int argc, char **argv) {
  assert(argc == 2);
  (void)argv;
  setvbuf(stdout, NULL, _IOLBF, 0);
  const char *dados = getenv("NUVIO_DADOS"); assert(dados);
  dados_iniciar(dados);
  assert(dados_gravar("aparencia-20.txt", "1\n"));
  assert(dados_gravar("ajustes.txt", "idioma 1\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\n"));
  assert(dados_gravar("perfis.txt",
                      "1\t0\t1\t0\t#4831A1\tMaya\t\t\t0\n"
                      "2\t0\t1\t0\t#2B6CB0\tAlex\t\t\t0\n"));
  assert(dados_gravar("perfil.txt", "1\n"));
  perfis_carregar_ativo();
  ajustes_dir(dados);
  layout_modo_definir(0);
  assert(layout_tv_ativo());
  app_shot_sessao_pronta();
  layout_tela_definir(SHOT_W, SHOT_H);
  shot = fluxo00_shot_iniciar("Ilha TV regras");
  gfx_escala_ui_definir(1.f); gfx_escala_txt_definir(1.f);
  gfx_icones_dir("deploy/app/art");
  for (int i = 0; i < 2; i++) {
    snprintf(catalogo[i].titulo, sizeof catalogo[i].titulo, i ? "Andor" : "Severance");
    snprintf(catalogo[i].imdb, sizeof catalogo[i].imdb, "tt1128074%d", i);
    snprintf(catalogo[i].tipo, sizeof catalogo[i].tipo, "movie");
  }
  cat_definir(catalogo, 2);
  salvos_perfil(1);
  salvos_iniciar();
  primeiroSalvar();
  removerDurantePergunta();
  pendenciaComLegadoETrocaDePerfil();
  fechamentoSuaveOutroAviso();
  relogioDesligado();
  outroAvisoVoltarConsome();
  acaoVoltarReabreDesfazer();
  acaoVoltarOkConsome();
  acaoVoltarExpira();
  relogioSobMenu();
  fluxo00_shot_fechar(shot);
  puts("fluxo01_ilha_regras: ok");
  return 0;
}
