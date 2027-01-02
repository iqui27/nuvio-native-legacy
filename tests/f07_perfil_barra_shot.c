// F07-01 e EI-15 no app inteiro: o Perfil aberto pela barra, com dados de
// mentira, desenhado por app_desenhar (barra, pilula e relogio inclusos).
//   NUVIO_DADOS=dir vazio  <bin> <pasta>
#define login_concluido barraLogin
#define perfilsel_concluido barraEscolha
#include "../src/app.c"
#undef login_concluido
#undef perfilsel_concluido
#include "fluxo00_shot_common.h"

int barraLogin(void) { return 1; }
int barraEscolha(void) { return 1; }

static Fluxo00Shot shot;
static const char *saida;
static Uint32 agoraT = 1000;

static void passos(int n) {
  while (n-- > 0) {
    agoraT += 33;
    fluxo00_shot_quadro(shot, agoraT);
    app_atualizar(0.033f, agoraT);
    app_desenhar(agoraT);
    SDL_Delay(4);
  }
}
static void foto(const char *id) {
  char c[1024];
  snprintf(c, sizeof c, "%s/%s.png", saida, id);
  fluxo00_shot_png(shot, c);
  printf("captura %s tela=%d menu=%d\n", id, (int)tela, menu_aberto());
}
static void apertar(SDL_Keycode k) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  app_evento(&e);
  e.type = SDL_KEYUP;
  app_evento(&e);
  passos(1);
}
int main(int argc, char **argv) {
  const char *dados = getenv("NUVIO_DADOS"), *solido = getenv("SOLIDO");
  char arte[4096];
  assert(argc == 2 && dados);
  saida = argv[1];
  dados_iniciar(dados);
  assert(dados_gravar("ajustes.txt", "idioma 1\nhomeLayoutLocal 2\n"));
  ajustes_dir(dados);
  ajustes_definir_vidro(!(solido && *solido == '1'));
  assert(dados_gravar("perfis.txt", "1\t0\t1\t0\t#3A88F0\tHenrique\tdeploy/app/art/elenco/00_0.jpg\t\t0\n"));
  assert(dados_gravar("perfil.txt", "1\n"));
  assert(dados_gravar("sessao.txt",
    "eyJhbGciOiJub25lIn0.eyJzdWIiOiJudXZpby1jb250YS0xIiwiZXhwIjoyNTAwMDAwMDAwfQ.sig\nref-token-1\n0\n"));
  sessao_iniciar();
  assert(sessao_logada());
  perfis_carregar_ativo();
  shot = fluxo00_shot_iniciar("f07-perfil-barra");
  assert(realpath("deploy/app/art", arte));
  gfx_icones_dir(arte);
  logoapp_iniciar(arte);
  app_shot_sessao_pronta();
  ponteiro_teste_janela(1920, 1080);
  // A Home primeiro: ela segue com a pilula, prova de que o teste a desenha.
  // (A troca de tela no arranque acorda a Home; sem ela a pagina nao entra.)
  menu_ir(MENU_AGENDA);
  trocarTela(TELA_AGENDA);
  passos(60);
  foto("F07-01-home");
  menu_ir(MENU_PERFIL);
  trocarTela(TELA_PERFIL);
  passos(90);
  foto("F07-01");
  apertar(SDLK_LEFT);
  passos(30);
  foto("F07-01-esquerda");
  // EI-15: no Explorar atual o relogio leva o avatar; esquerda abre a barra.
  menu_fechar();
  menu_ir(MENU_EXPLORAR);
  trocarTela(TELA_EXPLORAR);
  passos(60);
  foto("EI-15-app");
  puts("f07_perfil_barra_shot: ok");
  return 0;
}
