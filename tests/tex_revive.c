/* Falha de rede vencida volta a ser "ainda nao"; 404 continua falho. */
#include "../src/sdlcompat.h"
#include "../src/gl_compat.h"
#include <assert.h>
#include <stdio.h>
#define NV_TEX_MEMORY_TEST 1
#include "../src/tex_cache.c"
#define CONFERE(x) do { if (!(x)) { printf("FALHA linha %d: %s\n", __LINE__, #x); return 1; } } while (0)
static const char *URL = "https://images.metahub.space/logo/medium/tt0000001/img";
static void falho(int falhas, int passo, int emMs) {
  memset(&itens[0], 0, sizeof itens[0]);
  snprintf(itens[0].caminho, sizeof itens[0].caminho, "%s", URL);
  itens[0].hash = hashCaminho(URL); itens[0].estado = FALHOU;
  itens[0].falhas = falhas; itens[0].cadeiaPasso = passo; itens[0].limite = 640;
  itens[0].tentarEm = SDL_GetTicks() + emMs;
}
int main(void) {
  CONFERE(SDL_Init(SDL_INIT_TIMER) == 0);
  mtx = SDL_CreateMutex(); nMax = 1;
  falho(1, 1, 5000);  CONFERE(tex_falhou(URL));      /* ainda no recuo */
  falho(1, 1, -10);   CONFERE(!tex_falhou(URL));     /* venceu: quem desenha pede de novo */
  falho(4, 4, -10);   CONFERE(tex_falhou(URL));      /* desistiu: espera mais 2 min */
  falho(4, 4, -(int)NV_TEX_REVIVE_MS - 10);
  CONFERE(!tex_falhou(URL)); CONFERE(itens[0].falhas == 3);
  falho(1, 0, -10);   CONFERE(tex_falhou(URL));      /* arquivo que nao decodifica */
  negPor(URL, 3600, 1);
  falho(1, 1, -10);   CONFERE(tex_falhou(URL));      /* 404: nao ha arte */
  puts("PASS: falha de rede vencida volta a ser pedida; 404 nao");
  return 0;
}
