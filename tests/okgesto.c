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
//
// ENTRADA NORMAL (revisao C, rodada 4): todo evento passa pela FILA REAL do
// SDL (SDL_PushEvent, como nv_tpk_tecla em tpk.c) e sai por SDL_PollEvent num
// laco com a ordem do main.c: aviso de janela so chega ao despacho quando
// okgesto_perdeu_foco() (o mesmo predicado do main.c) e depois e descartado;
// ciclo do app e teclas chegam ao despacho. Tambem confere: POSSE POR TECLA
// (Space no meio do Return retido nao abre buraco para o Return), MINIMIZED
// pelo caminho do main, e avisos que nao sao perda de foco nao soltam nada.
// Rodada 5: os aliases do .tpk (Return, KP_Enter, Select) chegam com a mesma
// ACAO (SDLK_RETURN) e scancodes distintos; o KEYUP de um nao solta o outro.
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
// O despacho comum (app_evento): o filtro do gesto e a PRIMEIRA coisa, e o
// MINIMIZED so chega para solta-lo.
static void despachar(const SDL_Event *e) {
  if (okgesto_filtrar(&g, e, tela == LOGIN ? LOGIN : -1, tela)) return;
  if (e->type == SDL_WINDOWEVENT && e->window.event == SDL_WINDOWEVENT_MINIMIZED) return;
  if (e->type == SDL_KEYUP) { anota(tela == LOGIN ? "login:up" : tela == PERFIS ? "perfis:up" : "home:up"); return; }
  if (e->type != SDL_KEYDOWN || !okgesto_tecla_ok(e->key.keysym.sym)) return;
  if (tela == LOGIN) {
    if (!osk) { osk = 1; anota("login:abre-osk"); }
    else { osk = 0; anota("osk:confirma"); tela = PERFIS; }
  } else anota(tela == PERFIS ? "perfis:entra" : "home:ok");
}
// O laco do main.c: drena a fila real do SDL na mesma ordem.
static void laco(void) {
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_WINDOWEVENT) {
      if (okgesto_perdeu_foco(&e)) despachar(&e);   // main.c: o mesmo predicado
      continue;                                     // descarte dos avisos de janela
    }
    despachar(&e);
  }
}
static void empurrar(SDL_Event *e) {
  if (SDL_PushEvent(e) != 1) { printf("  FALHA: SDL_PushEvent\n"); falhas++; }
  laco();
}
// A ponte nativa do .tpk: nv_tpk_tecla -> tpkteclas_evento -> SDL_PushEvent.
static void tpk(const char *nome, int apertou) {
  SDL_Event e;
  if (!tpkteclas_evento(nome, apertou, &e)) { printf("  FALHA: sem mapa %s\n", nome); falhas++; return; }
  empurrar(&e);
}
static void sdl(Uint32 tipo, SDL_Keycode k, int repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo; e.key.keysym.sym = k; e.key.repeat = (Uint8)repeat;
  e.key.state = tipo == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
  // Como o SDL real entrega: a tecla fisica no scancode.
  e.key.keysym.scancode = k == SDLK_RETURN ? SDL_SCANCODE_RETURN : k == SDLK_KP_ENTER ? SDL_SCANCODE_KP_ENTER :
                          k == SDLK_SPACE ? SDL_SCANCODE_SPACE : SDL_SCANCODE_UNKNOWN;
  empurrar(&e);
}
static void evento(Uint32 tipo, Uint8 jan) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo; e.window.event = jan;
  empurrar(&e);
}
static void zerar(int t) { memset(&g, 0, sizeof g); tela = t; osk = 0; diario[0] = 0; }
// Segurar: `n` KEYDOWNs de TV (repeat 0). O relogio nao entra no gesto: n=60
// a ~100 ms cobre 6 s, muito alem dos 1,5 s da janela antiga.
static void segurarTpk(const char *nome, int n) { while (n-- > 0) tpk(nome, 1); }

static void duracaoPrimarioTpk(void) {
  const char *nomes[] = { "Return", "KP_Enter", "Select" };
  SDL_Event d, u;
  for (int i = 0; i < 3; i++) {
    tpkteclas_evento(nomes[i], 1, &d);
    tpkteclas_evento(nomes[i], 0, &u);
    d.key.timestamp = 1000;
    TpkInicioOk inicio = tpkteclas_inicio_ok(&d, 1005, 0);
    u.key.timestamp = 1013;
    CONF(tpkteclas_duracao_ok(inicio, &u, 2038, 0, 1033) == 13, "fila de 1025 ms nao alonga OK de 13 ms");
    u.key.timestamp = 1699;
    CONF(tpkteclas_duracao_ok(inicio, &u, 1900, 0, 895) == 699, "699 ms continuam curtos");
    u.key.timestamp = 1700;
    inicio = tpkteclas_inicio_ok(&d, 1750, 0);
    CONF(tpkteclas_duracao_ok(inicio, &u, 1751, 0, 1) == 700, "700 ms retidos antes de consumir continuam longos");
    tpkteclas_evento(nomes[(i+1)%3], 0, &u);
    u.key.timestamp = 1700;
    CONF(tpkteclas_duracao_ok(inicio, &u, 1751, 0, 1) == 1, "outra tecla nao usa esta marca");
  }

  tpkteclas_evento("Return", 1, &d);
  tpkteclas_evento("Return", 0, &u);
  d.key.timestamp = 1000;
  TpkInicioOk inicio = tpkteclas_inicio_ok(&d, 1001, 0);
  u.key.timestamp = 1000;
  CONF(tpkteclas_duracao_ok(inicio, &u, 1002, 0, 1) == 0, "marcas iguais sao um intervalo valido");
  u.key.timestamp = 6000;
  CONF(tpkteclas_duracao_ok(inicio, &u, 6000, 0, 4999) == 5000, "janela inclusiva");
  u.key.timestamp = 5900;
  CONF(tpkteclas_duracao_ok(inicio, &u, 6001, 0, 5000) == 5000, "idade total vencida");
  u.key.timestamp = 999;
  CONF(tpkteclas_duracao_ok(inicio, &u, 1100, 0, 99) == 99, "soltura anterior ao inicio");
  u.key.timestamp = 1101;
  CONF(tpkteclas_duracao_ok(inicio, &u, 1100, 0, 99) == 99, "marca futura");
  u.key.timestamp = 0;
  CONF(tpkteclas_duracao_ok(inicio, &u, 1100, 0, 99) == 99, "sem marca de soltura");
  u.key.timestamp = 1050;
  CONF(tpkteclas_duracao_ok(inicio, &u, 1100, 1, 700) == 700, "segurar por toque preservado");
  u.key.repeat = 1;
  CONF(tpkteclas_duracao_ok(inicio, &u, 1100, 0, 99) == 99, "repeat na soltura");
  u.key.repeat = 0;
  u.key.keysym.sym = SDLK_KP_ENTER;
  CONF(tpkteclas_duracao_ok(inicio, &u, 1100, 0, 99) == 99, "sym diferente");
  u.key.keysym.sym = SDLK_RETURN;
  CONF(!tpkteclas_inicio_ok(&d, 6001, 0).marca && !tpkteclas_inicio_ok(&d, 999, 0).marca,
       "pressionar vencido ou futuro");
  CONF(!tpkteclas_inicio_ok(&d, 1000, 1).marca, "ponteiro nao arma o relogio");
  d.key.repeat = 1;
  CONF(!tpkteclas_inicio_ok(&d, 1000, 0).marca, "repeat nao arma o relogio");
  d.key.repeat = 0;
  d.key.timestamp = 0;
  inicio = tpkteclas_inicio_ok(&d, 1000, 0);
  CONF(tpkteclas_duracao_ok(inicio, &u, 1100, 0, 100) == 100, "sem marca inicial");
  d.key.timestamp = 0xfffffff0u;
  u.key.timestamp = 16;
  inicio = tpkteclas_inicio_ok(&d, 2, 0);
  CONF(tpkteclas_duracao_ok(inicio, &u, 17, 0, 15) == 32, "virada do relogio de 32 bits");
  d.key.keysym.scancode = SDL_SCANCODE_UNKNOWN;
  CONF(!tpkteclas_inicio_ok(&d, 2, 0).marca, "sem codigo fisico");
}

int main(void) {
  if (SDL_Init(SDL_INIT_EVENTS) != 0) { printf("okgesto: SDL_Init: %s\n", SDL_GetError()); return 1; }
  duracaoPrimarioTpk();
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

  puts("-- SDL (repeat 1) e Return do .tpk (a mesma tecla fisica)");
  zerar(LOGIN);
  sdl(SDL_KEYDOWN, SDLK_RETURN, 0);
  sdl(SDL_KEYDOWN, SDLK_RETURN, 1); sdl(SDL_KEYDOWN, SDLK_RETURN, 1);
  tpk("Return", 1);
  CONF(!strcmp(diario, "login:abre-osk;"), "repeat 1 e KEYDOWN separado da TV engolidos");
  tpk("Return", 0);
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

  zerar(LOGIN);
  tpk("Return", 1);
  evento(SDL_WINDOWEVENT, SDL_WINDOWEVENT_MINIMIZED);
  tpk("Return", 1);
  CONF(tela == PERFIS, "janela minimizada (pelo laco do main) solta");
  zerar(LOGIN);
  tpk("Return", 1);
  evento(SDL_WINDOWEVENT, SDL_WINDOWEVENT_MOVED);
  evento(SDL_WINDOWEVENT, SDL_WINDOWEVENT_SHOWN);
  evento(SDL_WINDOWEVENT, SDL_WINDOWEVENT_FOCUS_GAINED);
  evento(SDL_APP_WILLENTERFOREGROUND, 0);
  tpk("Return", 1);
  CONF(!strcmp(diario, "login:abre-osk;"), "avisos que nao sao perda de foco nao soltam o OK");

  puts("-- varios OK: posse por tecla");
  zerar(LOGIN);
  sdl(SDL_KEYDOWN, SDLK_RETURN, 0);
  sdl(SDL_KEYDOWN, SDLK_SPACE, 0);
  CONF(tela == PERFIS && !strcmp(diario, "login:abre-osk;osk:confirma;"),
       "Space e um aperto novo: confirma o OSK (Return segue retido)");
  sdl(SDL_KEYUP, SDLK_SPACE, 0);
  sdl(SDL_KEYDOWN, SDLK_RETURN, 0); sdl(SDL_KEYDOWN, SDLK_RETURN, 0); sdl(SDL_KEYDOWN, SDLK_RETURN, 1);
  CONF(!strcmp(diario, "login:abre-osk;osk:confirma;"),
       "o Space solto nao libera o Return: KEYDOWN repeat 0 do Return engolido nos perfis");
  sdl(SDL_KEYUP, SDLK_RETURN, 0);
  CONF(!strcmp(diario, "login:abre-osk;osk:confirma;"), "o KEYUP do Return retido nao chega aos perfis");
  sdl(SDL_KEYDOWN, SDLK_RETURN, 0); sdl(SDL_KEYUP, SDLK_RETURN, 0);
  CONF(!strcmp(diario, "login:abre-osk;osk:confirma;perfis:entra;perfis:up;"), "depois do KEYUP o Return volta a valer");
  zerar(LOGIN);
  sdl(SDL_KEYDOWN, SDLK_SPACE, 0);
  sdl(SDL_KEYDOWN, SDLK_KP_ENTER, 0);
  sdl(SDL_KEYUP, SDLK_KP_ENTER, 0);
  sdl(SDL_KEYDOWN, SDLK_SPACE, 0); sdl(SDL_KEYDOWN, SDLK_SPACE, 0);
  CONF(tela == PERFIS && !strcmp(diario, "login:abre-osk;osk:confirma;"),
       "Space retido + KP_Enter: o Space continua preso depois do KEYUP do KP_Enter");

  puts("-- aliases do .tpk: Return, KP_Enter e Select sao teclas fisicas distintas");
  {
    SDL_Event a, b, c;
    CONF(tpkteclas_evento("Return", 1, &a) && tpkteclas_evento("KP_Enter", 1, &b) &&
         tpkteclas_evento("Select", 1, &c) &&
         a.key.keysym.sym == SDLK_RETURN && b.key.keysym.sym == SDLK_RETURN && c.key.keysym.sym == SDLK_RETURN,
         "a acao continua SDLK_RETURN nos tres (telas existentes)");
    CONF(a.key.keysym.scancode == SDL_SCANCODE_RETURN && b.key.keysym.scancode == SDL_SCANCODE_KP_ENTER &&
         c.key.keysym.scancode == SDL_SCANCODE_SELECT, "a tecla fisica segue no scancode");
    CONF(tpkteclas_evento("Select", 0, &c) && c.type == SDL_KEYUP && c.key.keysym.scancode == SDL_SCANCODE_SELECT,
         "o KEYUP do Select leva a mesma identidade");
  }
  {
    static const char *alias[] = { "KP_Enter", "Select" };
    int j;
    for (j = 0; j < 2; j++) {
      char o[160];
      zerar(LOGIN);
      tpk("Return", 1);                     // abre o OSK, Return segue apertado
      tpk(alias[j], 1);                     // aperto novo: confirma o OSK -> Perfis
      CONF(tela == PERFIS && !strcmp(diario, "login:abre-osk;osk:confirma;"),
           j ? "Select apertado com Return retido e um aperto novo" : "KP_Enter apertado com Return retido e um aperto novo");
      tpk(alias[j], 0);                     // o KEYUP do alias...
      segurarTpk("Return", 30);             // ...nao solta o Return: a repeticao e engolida
      snprintf(o, sizeof o, "KEYUP do %s nao libera o Return: repeticao do Return nao entra no perfil", alias[j]);
      CONF(!strcmp(diario, "login:abre-osk;osk:confirma;"), o);
      tpk("Return", 0);
      CONF(!strcmp(diario, "login:abre-osk;osk:confirma;"), "o KEYUP do Return original e engolido nos perfis");
      tpk("Return", 1); tpk("Return", 0);
      CONF(!strcmp(diario, "login:abre-osk;osk:confirma;perfis:entra;perfis:up;"),
           "depois de soltar a tecla original, o primeiro Return entra");
    }
    zerar(LOGIN);
    tpk("Select", 1);
    tpk("Return", 1); tpk("Return", 0);     // Return completo no meio do Select retido
    segurarTpk("Select", 30);
    CONF(tela == PERFIS && !strcmp(diario, "login:abre-osk;osk:confirma;"),
         "Select retido: Return no meio nao o solta, repeticao do Select engolida");
    tpk("Select", 0); tpk("Select", 1);
    CONF(!strcmp(diario, "login:abre-osk;osk:confirma;perfis:entra;"), "solto o Select, o seguinte entra");
  }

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

  SDL_Quit();
  printf("%s\n", falhas ? "okgesto: FALHOU" : "okgesto: ok");
  return falhas ? 1 : 0;
}
