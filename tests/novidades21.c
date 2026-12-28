// Mesmo controlador do produto, com o relógio e as permissões do perfil
// simulados. Nenhum contexto GL ou conexão é necessário.
#define NV_N21_SO_CONTROLE
#include "../src/novidades21.c"
#include <assert.h>

static int infantil, tv = 1, mostrarGuia = 1, reduzido;
int perfil_infantil_ativo(void) { return infantil; }
int perfis_ativo(void) { return 1; }
int ajustes_menu_guia(void) { return mostrarGuia; }
int ajustes_perfil_livetv(int perfil) { assert(perfil == 1); return tv; }
int ajustes_animacoes_reduzidas(void) { return reduzido; }
static Uint32 movimento;
Uint32 ponteiro_last_motion(void) { return movimento; }
int ponteiro_mouse(void) { return 1; }

static void evento(int tipo, SDL_Keycode k, int repete) {
  SDL_Event e = {0};
  e.type = tipo;
  e.key.keysym.sym = k;
  e.key.repeat = repete;
  novidades21_evento(&e);
}
static void tecla(SDL_Keycode k) { evento(SDL_KEYDOWN, k, 0); evento(SDL_KEYUP, k, 0); }
static void passo(float s) { novidades21_atualizar(s, guia.agora + (Uint32)(s * 1000)); }
static void ok(void) { tecla(SDLK_RETURN); }
static void sair(void) { tecla(SDLK_ESCAPE); }
static void dir(void) { tecla(SDLK_RIGHT); }
static void descer(void) { tecla(SDLK_DOWN); }
static void esta(int tela, int foco) { assert(guia.local.tela == tela && guia.local.foco == foco); }

static void recursos(void) {
  int trailer = 0, protetor = 0;
#if defined(NV_TPK) && !defined(NV_TPK40)
  trailer = 1;
#endif
#ifdef NV_WEBOS
  protetor = 1;
#endif
  novidades21_abrir(0);
  assert(disponivel(TRAILER)==trailer && disponivel(PROTETOR)==protetor);
  assert(guia.nItens == 12+trailer+protetor);
  for (int i=0; i<guia.nItens; ++i) {
    int tema = guia.itens[i];
    assert(disponivel(tema) && nPassos(tema)>=2);
    assert(posTema(tema)==i);
  }
  novidades21_fechar();
}

static void roteiro(void) {
  novidades21_abrir(0);
  esta(CAPA, VER);
  assert(guia.nCaps == 6 && inicioCena(cenaFinal()) == 54);
  evento(SDL_KEYDOWN, SDLK_RETURN, 0);
  evento(SDL_KEYDOWN, SDLK_RETURN, 0);
  evento(SDL_KEYDOWN, SDLK_RETURN, 1);
  esta(FILME, PAUSA);
  assert(!guia.pausado);
  evento(SDL_KEYUP, SDLK_RETURN, 0);
  passo(6.5f);
  assert(cenaCap() == 0 && guia.segundos == .5);
  ok();
  assert(guia.pausado);
  passo(12);
  assert(guia.segundos == .5);
  dir(); dir(); dir();
  esta(FILME, TESTAR);
  ok();
  esta(EXEMPLO, PASSO);
  ok(); ok(); ok();
  assert(guia.local.passo == 3);
  passo(10);
  sair();
  esta(FILME, PAUSA);
  assert(guia.segundos == .5 && guia.pausado);
  ok(); passo(53.5f);
  esta(FIM, FIM_VOLTAR);
  descer(); dir(); ok();
  esta(FILME, PAUSA);
  assert(guia.cena == 0 && !guia.pausado);
  sair();
  esta(FIM, REVER);
  sair();
  assert(!novidades21_aberto());
  assert(!guia.vistos && !guia.nivel && guia.segundos==0);
  novidades21_abrir(0);
  dir(); dir(); ok(); // Ver depois
  assert(!novidades21_aberto());
  novidades21_abrir(0);
  dir(); ok();
  for (int i=0;i<6;i++) descer();
  esta(CAPITULOS,CAP_VOLTAR);
  dir(); ok(); // Sair
  assert(!novidades21_aberto());
}
static void controleRemoto(void) {
  novidades21_abrir(0);
  ok();
  evento(SDL_KEYDOWN,SDLK_RIGHT,0);
  passo(.65f);
  evento(SDL_KEYDOWN,SDLK_RIGHT,0);
  evento(SDL_KEYDOWN,SDLK_RIGHT,1);
  assert(guia.cena==1 && guia.segundos>.6);
  evento(SDL_KEYUP,SDLK_RIGHT,0);
  dir();
  assert(guia.cena==2 && !guia.painel);
  movimento = 741;
  passo(.1f);
  assert(guia.painel);
  passo(3.8f);
  assert(!guia.painel);
  novidades21_fechar();
}
static void modoManual(void) {
  infantil = reduzido = 1;
  novidades21_abrir_nova(0);
  assert(guia.nova && !guia.vivo && guia.nCaps == 5 && inicioCena(cenaFinal()) == 46);
  for (int i = 0; i < guia.nItens; ++i)
    assert(guia.itens[i] != MULTIVIEW && guia.itens[i] != AIO);
  ok(); passo(120);
  assert(guia.cena == 0 && guia.manual);
  ok(); ok();
  assert(cenaCap() == 2);
  tecla(SDLK_UP);
  assert(cenaCap() == 0);
  for (int i = 1; i < 7; i++) ok();
  esta(FIM, FIM_VOLTAR);
  ok();
  assert(!novidades21_aberto());
  infantil = reduzido = 0;
  tv = 0;
  novidades21_abrir(0);
  descer(); descer(); ok();
  assert(cenaCap() == 4);
  passo(8);
  esta(CAPA, CARTAO_TV);
  dir(); ok();
  assert(cenaCap() == 2);
  passo(8);
  assert(cenaCap() == 3);
  passo(8);
  esta(CAPA, CARTAO_DIARIO);
  tv = 1;
  mostrarGuia = 0;
  novidades21_abrir(0);
  assert(!guia.vivo);
  mostrarGuia = 1;
}

static void foco(void) {
  novidades21_abrir(0);
  dir(); ok(); descer(); descer(); descer(); dir();
  esta(CAPITULOS, CAP_VER);
  ok();
  assert(cenaCap() == 3);
  passo(8);
  esta(CAPITULOS, CAP_VER);
  assert(guia.local.indice == 3 && (guia.vistos & (1u << CONQUISTAS)));
  dir(); ok();
  esta(EXEMPLO, PASSO);
  sair();
  esta(CAPITULOS, CAP_TESTAR);
  dir(); ok();
  esta(INDICE, ITEM + 3);
  tecla(SDLK_LEFT); dir(); ok();
  esta(INDICE, ITEM);
  assert(guia.itens[guia.local.indice] == BIBLIOTECA);
  ok(); ok();
  assert(guia.local.passo == 1);
  sair(); sair();
  esta(CAPITULOS, CAP_TUDO);
  sair(); esta(CAPA, ESCOLHER);
  evento(SDL_KEYDOWN, SDLK_RETURN, 0);
  SDL_Event e = {.type = SDL_APP_WILLENTERBACKGROUND};
  novidades21_evento(&e);
  ok();
  esta(FILME, PAUSA);
  novidades21_evento(&e);
  passo(2);
  assert(guia.segundos == 0 && guia.pausado);
  ok();
  passo(1);
  assert(guia.segundos == 1);
  reduzido = 1; passo(120);
  assert(guia.manual && guia.segundos == 1);
  ok(); esta(CAPITULOS, 0);
  reduzido = 0; passo(1);
  evento(SDL_KEYDOWN, SDLK_AC_BACK, 0);
  evento(SDL_KEYDOWN, SDLK_AC_BACK, 0);
  esta(CAPA, ESCOLHER);
  evento(SDL_KEYUP, SDLK_AC_BACK, 0);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = 0;
  e.key.keysym.scancode = (SDL_Scancode)NV_SCANCODE_BACK;
  novidades21_evento(&e);
  assert(!novidades21_aberto());
}
static void verificar(void) {
  assert(guia.nivel >= 0 && guia.nivel <= 5);
  int i = guia.local.indice;
  switch (guia.local.tela) {
    case FILME:
      assert(guia.cena >= guia.inicio && guia.cena <= guia.fim);
      assert(guia.fim <= cenaFinal() && controle(guia.local.foco));
      break;
    case CAPITULOS: assert(i >= 0 && i < guia.nCaps); break;
    case INDICE: case EXEMPLO:
      assert(i >= 0 && i < guia.nItens && disponivel(guia.itens[i]));
      assert(guia.local.passo >= 0 && guia.local.passo < nPassos(guia.itens[i]));
      break;
  }
}
static void percurso(void) {
  static const SDL_Keycode teclas[] = {SDLK_UP, SDLK_DOWN, SDLK_RIGHT, SDLK_LEFT,
    SDLK_RETURN, SDLK_RETURN, SDLK_DOWN, SDLK_RIGHT, SDLK_RETURN, SDLK_ESCAPE,
    SDLK_AUDIONEXT, SDLK_AUDIOPREV, SDLK_AUDIOPLAY};
  unsigned r = 41;
  for (int perfil = 0; perfil < 4; ++perfil) {
    infantil = perfil & 1;
    tv = (perfil & 2) != 0;
    novidades21_abrir(0);
    for (int j = 0; j < 25000; ++j) {
      r = r * 1664525u + 1013904223u;
      if (!novidades21_aberto()) novidades21_abrir(j);
      if (!(r & 63u)) reduzido ^= 1;
      tecla(teclas[(r >> 12) % (sizeof teclas / sizeof teclas[0])]);
      passo((r & 31u) == 0 ? 9.8f : .15f);
      verificar();
    }
  }
}
int main(void) {
  novidades21_teste_compacto(1); // Roteiro compacto e infantil. Ritmo tem cobertura própria.
  recursos(); roteiro(); controleRemoto(); modoManual(); foco(); percurso();
  puts("novidades21: roteiro de 60/52 s, controle, pausa, foco e 100.000 comandos OK");
  return 0;
}
