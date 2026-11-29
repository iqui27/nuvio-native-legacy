// OK SEGURADO E UM GESTO SO (src/okgesto.h), no despacho comum de app_evento.
// Simula o que cada plataforma manda com o OK segurado: SDL de teclado
// (repeat 1) e TV/TPK (KEYDOWNs separados com repeat 0), atravessando a troca
// Login -> perfis, com e sem KEYUP, e confere que telas fora do escopo seguem
// recebendo o gesto inteiro (os handlers de hold delas).
#include "../src/okgesto.h"
#include <stdio.h>
#include <string.h>
#undef SDL_zero
#define SDL_zero(x) memset(&(x), 0, sizeof(x))

enum { LOGIN = 0, PERFIS = 1, HOME = 2 };
static OkGesto g;
static int tela, falhas;
static Uint32 agora;

#define CONF(c, o) do { if (c) printf("  ok: %s\n", o); else { printf("  FALHA: %s\n", o); falhas++; } } while (0)

static int ev(Uint32 tipo, SDL_Keycode k, int repeat) {
  SDL_Event e;
  SDL_zero(e);
  e.type = tipo;
  e.key.keysym.sym = k;
  e.key.repeat = (Uint8)repeat;
  return !okgesto_filtrar(&g, &e, tela == LOGIN ? LOGIN : -1, tela, agora);
}
static int down(SDL_Keycode k, int repeat) { agora += 100; return ev(SDL_KEYDOWN, k, repeat); }
static int up(SDL_Keycode k) { agora += 20; return ev(SDL_KEYUP, k, 0); }
static void zerar(int t) { SDL_zero(g); tela = t; agora = 10000; }

int main(void) {
  int i, entrou;
  puts("-- TPK (repeat 0) atravessando Login -> perfis");
  zerar(LOGIN);
  CONF(down(SDLK_RETURN, 0), "OK no Login chega (aperto)");
  tela = PERFIS;   // o OK concluiu o login
  for (entrou = 0, i = 0; i < 10; i++) entrou += down(SDLK_RETURN, 0);
  CONF(entrou == 0, "KEYDOWNs repetidos (repeat 0) nao chegam aos perfis");
  CONF(!up(SDLK_RETURN), "o KEYUP desse gesto tambem nao chega aos perfis");
  CONF(down(SDLK_RETURN, 0), "o proximo aperto nos perfis chega");

  puts("-- SDL (repeat 1) e KEYUP na mesma tela");
  zerar(LOGIN);
  CONF(down(SDLK_KP_ENTER, 0), "OK chega");
  CONF(!down(SDLK_KP_ENTER, 1), "repeat 1 engolido");
  CONF(!down(SDLK_KP_ENTER, 0), "KEYDOWN separado (TPK) no Login engolido");
  CONF(up(SDLK_KP_ENTER), "KEYUP no proprio Login chega");
  CONF(down(SDLK_KP_ENTER, 0), "depois do KEYUP o OK volta a valer");

  puts("-- outras teclas e foco");
  zerar(LOGIN);
  down(SDLK_RETURN, 0);
  CONF(down(SDLK_DOWN, 0) && down(SDLK_DOWN, 1), "setas nao entram no gesto");
  CONF(!down(SDLK_RETURN, 0), "OK ainda retido depois das setas");
  { SDL_Event f; SDL_zero(f); f.type = SDL_WINDOWEVENT; f.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    okgesto_filtrar(&g, &f, LOGIN, LOGIN, agora); }
  CONF(down(SDLK_RETURN, 0), "foco perdido zera: o proximo OK chega");
  zerar(LOGIN);
  down(SDLK_SPACE, 0);
  tela = PERFIS;
  agora += OKGESTO_SILENCIO_MS + 1;
  CONF(down(SDLK_SPACE, 0), "KEYUP perdido: depois do silencio e um gesto novo");

  puts("-- telas fora do escopo preservam o hold");
  zerar(HOME);
  CONF(down(SDLK_RETURN, 0), "OK na Home chega");
  for (entrou = 0, i = 0; i < 5; i++) entrou += down(SDLK_RETURN, 0) + down(SDLK_RETURN, 1);
  CONF(entrou == 10, "OK segurado na Home chega inteiro (hold da tela)");
  CONF(up(SDLK_RETURN), "KEYUP na Home chega");
  zerar(PERFIS);
  down(SDLK_RETURN, 0);
  CONF(down(SDLK_RETURN, 0) && up(SDLK_RETURN), "gesto comecado nos perfis nao e seguido");

  printf("%s\n", falhas ? "okgesto: FALHOU" : "okgesto: ok");
  return falhas ? 1 : 0;
}
