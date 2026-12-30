/* Recuo do cache de arte ao redor do wrap de SDL_GetTicks (Uint32, 49,7 dias).
 * O relogio e dublado por macro; SDL/GL/rede viram stubs para o harness rodar
 * no CI minimo, sem validar UI nem hardware. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>

static Uint32 tickTeste;
static Uint32 tickAgora(void) { return tickTeste; }
static SDL_Surface *nv_superficie(Uint32 bandeiras, int w, int h, int bits, Uint32 formato) {
  (void)bandeiras; (void)w; (void)h; (void)bits; (void)formato;
  return NULL;
}
#define SDL_GetTicks tickAgora
#include "../src/tex_cache.c"

void gfx_tex_esquecer(GLuint tex) { (void)tex; }
float gfx_escala(void) { return 1.0f; }
int ptv_gpu_utgard_atual(void) { return 0; }
PtvPlataforma ptv_plataforma(void) { return PTV_LG; }
PtvCache ptv_cache(PtvPlataforma p, long memMB) { (void)p; (void)memMB; return (PtvCache){0}; }
void marco(const char *nome) { (void)nome; }
int arte_tamanho_url(const char *url, int limite, char *saida, size_t tam) {
  (void)url; (void)limite; (void)saida; (void)tam; return 0;
}
int cachearte_nativo_indice_tem(const char *path) { (void)path; return 0; }
int perftv_enabled, perftv_uploads, perftv_blur, perftv_glass;

static void prepararFalha(const char *url, Uint32 tentarEm) {
  memset(itens, 0, sizeof itens);
  nMax = 8;
  filaIni = filaFim = 0;
  snprintf(itens[0].caminho, sizeof itens[0].caminho, "%s", url);
  itens[0].hash = hashCaminho(itens[0].caminho);
  itens[0].estado = FALHOU;
  itens[0].falhas = 1;
  itens[0].tentarEm = tentarEm;
}

static int localizado;
static const char *idiomaTeste(void) { return localizado ? "pt-BR" : NULL; }
uint64_t perfis_sessao_geracao(void) { return 1; }

static void trafegoPoster(void) {
  const char *pt = "https://image.tmdb.org/t/p/w342/pt.jpg";
  const char *orig = "https://addon.test/en.jpg";
  const char *id = "tt0000201";
  memset(itens, 0, sizeof itens);
  filaIni = filaFim = 0;
  orcamento = 64L * 1024 * 1024;
  posterprov_hook_estado(estadoPoster);
  posterprov_hook_tmdb(idiomaTeste, tex_poster_tmdb_pedir);
  posterprov_tmdb_guardar("movie", id, "pt-BR", 1, pt);
  for (int modo = 0; modo <= 1; modo++) {
    localizado = modo;
    for (int i = 0; i < 60; i++) {
      quadroAtual++;
      assert(posterprov_card_addon("addon", id, 0, "movie", orig) == orig);
    }
    assert(filaFim - filaIni == localizado);
  }
  int slot = tirarFila(fila, &filaIni, filaFim);
  assert(slot >= 0 && !strcmp(itens[slot].caminho, pt));
  itens[slot].estado = FALHOU;
  itens[slot].cadeiaPasso = itens[slot].falhas = 1;
  itens[slot].tentarEm = tickTeste + 2000;
  tickTeste += 1999;
  quadroAtual++;
  assert(posterprov_card_addon("addon", id, 0, "movie", orig) == orig);
  assert(filaIni == filaFim);
  tickTeste++;
  quadroAtual++;
  assert(posterprov_card_addon("addon", id, 0, "movie", orig) == orig);
  assert(filaFim - filaIni == 1 && fila[filaIni] == slot);
  assert(tirarFila(fila, &filaIni, filaFim) == slot);
  itens[slot].estado = PRONTO;
  itens[slot].tex = 1;
  itens[slot].w = 342;
  itens[slot].h = 513;
  assert(!strcmp(posterprov_card_addon("addon", id, 0, "movie", orig), pt));
  localizado = 0;
  assert(posterprov_card_addon("addon", id, 0, "movie", orig) == orig);
  assert(filaIni == filaFim);
  puts("poster TMDB: 60 quadros, fila off=0 on=1, recuo=0, nova tentativa=1");
}

int main(void) {
  const char *url = "https://arte.test/poster.jpg";
  assert(!nv_tick32_venceu(UINT32_MAX - 500u, 999u));
  assert(!nv_tick32_venceu(998u, 999u));
  assert(nv_tick32_venceu(999u, 999u));
  assert(nv_tick32_venceu(1000u, 999u));

  mtx = SDL_CreateMutex();
  assert(mtx != NULL);

  /* Falha 1 s antes do wrap + recuo de 2 s: aos 1,5 s ainda faltam 500 ms.
   * A comparacao ingenua `agora >= tentarEm` ja reenfileirava aqui. */
  prepararFalha(url, 999u);
  tickTeste = UINT32_MAX - 500u;
  tex_obter(url);
  assert(itens[0].estado == FALHOU);
  assert(filaFim == filaIni);

  /* No instante exato do vencimento, depois do wrap, a tentativa volta. */
  prepararFalha(url, 999u);
  tickTeste = 999u;
  tex_obter(url);
  assert(itens[0].estado == PENDENTE);
  assert(filaFim != filaIni);

  trafegoPoster();
  SDL_DestroyMutex(mtx);
  mtx = NULL;
  puts("tex_ticks_wrap: ok");
  return 0;
}
