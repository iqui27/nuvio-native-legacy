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
//
//   bash tests/fluxo01_ilha_regras.sh
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "app.h"
#include "catalogo.h"
#include "dados.h"
#include "ilha.h"
#include "ilhasalvar.h"
#include "layout.h"
#include "perfis.h"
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

static void primeiroSalvar(void) {
  const CatItem *ci = &catalogo[0];
  cena(1);
  dados_apagar("salvar-perguntado.txt");
  dados_apagar("salvos-intro.txt");
  salvos_definir(ci, 0);
  assert(salvos_n() == 0 && !salvos_tem(ci->imdb));

  // O "+" do detalhe (app.c) na primeira vez: a pergunta vai para a ilha.
  assert(ilhasalvar_perguntar(ci, 1));
  assert(ilhasalvar_pergunta_aberta());
  assentar();
  // TV: a pilula espera o OK; o modal nao cresce sozinho (Lote 5).
  assert(!ilha_modal_aberto() && ilha_tem("salvar:onde"));
  // ...e o titulo ja esta na lista local, no disco.
  assert(salvos_tem(ci->imdb));
  assert(salvoNoDisco(ci->imdb));

  // Sai do app antes de responder e antes do prazo de 60 s do aviso.
  reabrirApp();
  assert(!ilhasalvar_pergunta_aberta());
  assert(salvos_tem(ci->imdb) && salvos_n() == 1);
  puts("regra 1a: primeiro + sobrevive a saida sem resposta");

  // Respondida (Lista do Nuvio), a gravacao adiada nao duplica o titulo.
  cena(1);
  dados_apagar("salvar-perguntado.txt");
  salvos_definir(ci, 0);
  assert(ilhasalvar_perguntar(ci, 1));
  assentar();
  assert(salvos_tem(ci->imdb) && salvos_n() == 1);
  ilhasalvar_acao("salvar:onde", 1);
  assert(!ilhasalvar_pergunta_aberta());
  { char *s = dados_ler("salvar-perguntado.txt"); assert(s); free(s); }
  assert(salvos_tem(ci->imdb) && salvos_n() == 1);
  puts("regra 1b: resposta grava a marca sem duplicar");
  salvos_definir(ci, 0);
  cena(1);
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

int main(int argc, char **argv) {
  assert(argc == 2);
  (void)argv;
  setvbuf(stdout, NULL, _IOLBF, 0);
  const char *dados = getenv("NUVIO_DADOS"); assert(dados);
  dados_iniciar(dados);
  assert(dados_gravar("aparencia-20.txt", "1\n"));
  assert(dados_gravar("ajustes.txt", "idioma 1\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\n"));
  assert(dados_gravar("perfis.txt", "1\t0\t1\t0\t#4831A1\tMaya\t\t\t0\n"));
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
  relogioDesligado();
  fluxo00_shot_fechar(shot);
  puts("fluxo01_ilha_regras: ok");
  return 0;
}
