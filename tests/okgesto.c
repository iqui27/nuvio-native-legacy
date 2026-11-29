// OK SEGURADO E UM GESTO SO (src/okgesto.h), no despacho comum de app_evento.
//
// Os eventos saem da MESMA traducao da ponte nativa do .tpk
// (tpkteclas_evento, chamada por nv_tpk_tecla com o nome que o NUI da:
// "Return", "Select", "KP_Enter"; apertou 1/0) e do SDL (repeat 1). Um
// despacho com telas falsas faz o que as reais fazem com o OK e registra cada
// acao num diario; o teste compara o diario inteiro, nao um contador:
//   Login: o 1o OK abre o OSK (teclado do campo); com o OSK aberto o OK
//          confirma e o login conclui (a tela vira Perfis);
//   Perfis: o OK entra no perfil focado.
// Confere: o OK segurado (KEYDOWNs com repeat 0, por MUITO mais de 1,5 s) nao
// confirma o OSK nem entra num perfil; so o KEYUP real ou a perda real de
// foco (janela, segundo plano) soltam; o KEYUP do gesto nao chega aos perfis;
// telas fora do escopo recebem o OK segurado inteiro (os holds delas).
#include "../src/okgesto.h"
#include "../src/tpkteclas.h"
#include <stdio.h>
#include <string.h>

enum { LOGIN = 0, PERFIS = 1, HOME = 2 };
static OkGesto g;
static int tela, osk, falhas;
static char diario[512];

#define CONF(c, o) do { if (c) printf("  ok: %s\n", o); else { printf("  FALHA: %s\n", o); falhas++; } } while (0)

static void anota(const char *s) { strncat(diario, s, sizeof diario - strlen(diario) - 1); strncat(diario, ";", 2); }
// O despacho comum (app_evento): o filtro do gesto vem antes de qualquer tela.
static void despachar(const SDL_Event *e) {
  if (okgesto_filtrar(&g, e, tela == LOGIN ? LOGIN : -1, tela)) return;
  if (e->type == SDL_KEYUP) { anota(tela == LOGIN ? "login:up" : tela == PERFIS ? "perfis:up" : "home:up"); return; }
  if (e->type != SDL_KEYDOWN || !okgesto_tecla_ok(e->key.keysym.sym)) return;
  if (tela == LOGIN) {
    if (!osk) { osk = 1; anota("login:abre-osk"); }
    else { osk = 0; anota("osk:confirma"); tela = PERFIS; }
  } else anota(tela == PERFIS ? "perfis:entra" : "home:ok");
}
// A ponte nativa do .tpk: o nome do NUI vira o evento SDL que main.c empurra.
static void tpk(const char *nome, int apertou) {
  SDL_Event e;
  if (!tpkteclas_evento(nome, apertou, &e)) { printf("  FALHA: sem mapa %s\n", nome); falhas++; return; }
  despachar(&e);
}
static void sdl(Uint32 tipo, SDL_Keycode k, int repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo; e.key.keysym.sym = k; e.key.repeat = (Uint8)repeat;
  despachar(&e);
}
static void evento(Uint32 tipo, Uint8 jan) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo; e.window.event = jan;
  despachar(&e);
}
static void zerar(int t) { memset(&g, 0, sizeof g); tela = t; osk = 0; diario[0] = 0; }
// Segurar: `n` KEYDOWNs de TV (repeat 0). O relogio nao entra no gesto: n=60
// a ~100 ms cobre 6 s, muito alem dos 1,5 s da janela antiga.
static void segurarTpk(const char *nome, int n) { while (n-- > 0) tpk(nome, 1); }

int main(void) {
  puts("-- TPK: Login -> OSK -> Perfis com o OK segurado (repeat 0, ~6 s)");
  zerar(LOGIN);
  tpk("Return", 1);
  segurarTpk("Return", 60);
  CONF(!strcmp(diario, "login:abre-osk;"), "segurar o OK que abriu o OSK nao o confirma");
  tpk("Return", 0);
  CONF(!strcmp(diario, "login:abre-osk;login:up;"), "o KEYUP real chega ao Login e solta o gesto");
  tpk("Select", 1);
  CONF(tela == PERFIS, "o OK seguinte (Select do controle) confirma o OSK e conclui o login");
  segurarTpk("Select", 60);
  tpk("Select", 0);
  CONF(!strcmp(diario, "login:abre-osk;login:up;osk:confirma;"),
       "esse OK segurado nao entra em perfil, e o KEYUP dele nao chega aos perfis");
  tpk("Return", 1); tpk("Return", 0);
  CONF(!strcmp(diario, "login:abre-osk;login:up;osk:confirma;perfis:entra;perfis:up;"),
       "o proximo aperto nos perfis chega inteiro");

  puts("-- SDL (repeat 1) e KP_Enter do .tpk (o mesmo RETURN)");
  zerar(LOGIN);
  sdl(SDL_KEYDOWN, SDLK_RETURN, 0);
  sdl(SDL_KEYDOWN, SDLK_RETURN, 1); sdl(SDL_KEYDOWN, SDLK_RETURN, 1);
  tpk("KP_Enter", 1);
  CONF(!strcmp(diario, "login:abre-osk;"), "repeat 1 e KEYDOWN separado da TV engolidos");
  tpk("KP_Enter", 0);
  sdl(SDL_KEYDOWN, SDLK_RETURN, 0);
  CONF(tela == PERFIS && !strcmp(diario, "login:abre-osk;login:up;osk:confirma;"), "depois do KEYUP o OK volta a valer");

  puts("-- KEYUP perdido: so a perda REAL de foco solta");
  zerar(LOGIN);
  tpk("Return", 1);
  segurarTpk("Return", 200);
  CONF(!strcmp(diario, "login:abre-osk;"), "sem KEYUP o gesto segue preso (sem janela de tempo)");
  evento(SDL_WINDOWEVENT, SDL_WINDOWEVENT_FOCUS_LOST);
  tpk("Return", 1);
  CONF(tela == PERFIS, "janela sem foco solta: o OK seguinte confirma");
  zerar(LOGIN);
  tpk("Return", 1);
  evento(SDL_APP_WILLENTERBACKGROUND, 0);
  tpk("Return", 1);
  CONF(tela == PERFIS, "segundo plano (ciclo do .tpk) solta");
  zerar(LOGIN);
  tpk("Return", 1);
  sdl(SDL_KEYDOWN, SDLK_DOWN, 0); sdl(SDL_KEYDOWN, SDLK_DOWN, 1);
  tpk("Return", 1);
  CONF(!osk || tela == LOGIN, "setas nao soltam o gesto");
  CONF(!strcmp(diario, "login:abre-osk;"), "OK ainda retido depois das setas");

  puts("-- telas fora do escopo preservam o hold");
  zerar(HOME);
  tpk("Return", 1);
  segurarTpk("Return", 5);
  sdl(SDL_KEYDOWN, SDLK_RETURN, 1);
  tpk("Return", 0);
  CONF(!strcmp(diario, "home:ok;home:ok;home:ok;home:ok;home:ok;home:ok;home:ok;home:up;"),
       "OK segurado na Home chega inteiro (hold da tela), com o KEYUP");
  zerar(PERFIS);
  tpk("Return", 1); tpk("Return", 1); tpk("Return", 0);
  CONF(!strcmp(diario, "perfis:entra;perfis:entra;perfis:up;"), "gesto comecado nos perfis nao e seguido");

  printf("%s\n", falhas ? "okgesto: FALHOU" : "okgesto: ok");
  return falhas ? 1 : 0;
}
