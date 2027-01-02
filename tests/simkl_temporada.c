// "Mark the season as watched" with episodes that only Simkl has: they already
// show as watched here, but Trakt and the Nuvio account still need them. The
// real menu, map and journal rules; only the sending is captured.
#define visto_episodios_item capturarEnvio
#define visto_episodios_item_simkl capturarEnvioSimkl
#define visto_destinos destinosTeste
#define vistoep_so_simkl soSimklTeste
#include "../src/episodios.c"
#undef visto_episodios_item
#undef visto_episodios_item_simkl
#undef visto_destinos
#undef vistoep_so_simkl
int vistoep_so_simkl(const char *imdb, int temporada, int episodio);
#include "vistonao.h"
#include <assert.h>

#define SILO "tt14688458"
static int falhas, chamadas, totalEnviados;
static VistoPar paresEnviados[VE_LOTE_MAX];
static unsigned char temEnviados[VE_LOTE_MAX];
static int paraOutros;   // how many of them are on Simkl already
#define CHECK(c) do { if (!(c)) { printf("FAILED %d: %s\n", __LINE__, #c); falhas++; } } while (0)
int destinosTeste(void) { return VISTO_TRAKT | VISTO_SIMKL | VISTO_CONTA; }
int capturarEnvio(int indice, const char *id, const char *tipo, const VistoPar *p, int n, int v, int d) {
  (void)indice;
  CHECK(!strcmp(id, SILO) && !strcmp(tipo, "series") && n <= SMK_LOTE_MAX);
  CHECK(d == destinosTeste());
  assert(totalEnviados + n <= VE_LOTE_MAX);
  memcpy(paresEnviados + totalEnviados, p, (size_t)n * sizeof *p);
  totalEnviados += n; chamadas++;
  return 1;
}
int capturarEnvioSimkl(int indice, const char *id, const char *tipo, const VistoPar *p,
                       const unsigned char *tem, int n, int v, int d) {
  CHECK(v == 1);
  for (int i = 0; i < n; i++) paraOutros += temEnviados[totalEnviados + i] = tem[i];
  return capturarEnvio(indice, id, tipo, p, n, v, d);
}
static int saiu;   // an episode whose Simkl mark leaves right after it was looked at
int soSimklTeste(const char *imdb, int t, int e) { return e == saiu || vistoep_so_simkl(imdb, t, e); }
static void teclaTeste(SDL_Keycode k) {
  SDL_Event ev = {0};
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = k;
  episodios_menu_evento(&ev);
}

// Episodes watched on Simkl alone show as watched; "mark the season" still has
// to reach the other services, and does not send them to Simkl again.
static void soNoSimkl(void) {
  static VistoPar p[VISTONAO_MAX + 100];
  static CatEp eps[VISTONAO_MAX + 100];
  const int muitos = VISTONAO_MAX + 100;
  for (int i = 0; i < muitos; i++) {
    p[i] = (VistoPar){ 1, (short)(i + 1) };
    eps[i].temporada = 1; eps[i].episodio = i + 1;
  }
  cat_definir_episodios(0, eps, 6);
  extras_teste_progresso(SILO, 3, 6, 0, 0);
  vistoep_esquecer(); vistonao_gesto(SILO, NULL, 0, 1);
  vistoep_simkl(SILO, p, NULL, NULL, 3, NULL, nv_perfil_sessao_ler());
  vistoep_fonte(SILO, 1, 3, 1, 0, NULL);   // Trakt has this one too
  for (int e = 1; e <= 6; e++) CHECK(vistoep_estado(SILO, 1, e) == 1 || e > 3);
  for (int vez = 0; vez < 2; vez++) {
    chamadas = totalEnviados = paraOutros = 0;
    menuAbrirTemporada(0, SILO, 1, 1);
    vmFoco = 0; teclaTeste(SDLK_RETURN);
    CHECK(vmFeito && vmFeitoVisto == 1 && vmFeitoN == (vez ? 0 : 5));
    CHECK(totalEnviados == (vez ? 0 : 5) && paraOutros == (vez ? 0 : 2) && chamadas == (vez ? 0 : 1));   // one gesture
    for (int i = 0; i < totalEnviados; i++)
      CHECK(paresEnviados[i].episodio == (i < 2 ? i + 1 : i + 2) && temEnviados[i] == (i < 2));
    CHECK(vistoep_contar(SILO) == 6 && vistoep_contar_sem_simkl(SILO) == 6);
  }
  // Mixed the other way round, as after skipping some.
  vistoep_esquecer(); vistonao_gesto(SILO, NULL, 0, 1);
  vistoep_simkl(SILO, p + 3, NULL, NULL, 2, NULL, nv_perfil_sessao_ler());
  chamadas = totalEnviados = paraOutros = 0;
  menuAbrirTemporada(0, SILO, 1, 1);
  vmFoco = 0; teclaTeste(SDLK_RETURN);
  CHECK(chamadas == 1 && totalEnviados == 6 && paraOutros == 2);
  { int vistos = 0;   // the batch has its own order: what the map knows first
    for (int i = 0; i < totalEnviados; i++) {
      int e = paresEnviados[i].episodio;
      vistos |= 1 << e;
      CHECK(temEnviados[i] == (e == 4 || e == 5));
    }
    CHECK(vistos == 0x7e); }
  // Simkl's news in the middle of the gesture take a mark away: that episode is
  // sent to everyone, and the ones after it are not lost.
  vistoep_esquecer(); vistonao_gesto(SILO, NULL, 0, 1);
  vistoep_simkl(SILO, p + 4, NULL, NULL, 1, NULL, nv_perfil_sessao_ler());
  chamadas = totalEnviados = paraOutros = 0; saiu = 1;
  menuAbrirTemporada(0, SILO, 1, 1);
  vmFoco = 0; teclaTeste(SDLK_RETURN);
  saiu = 0;
  CHECK(chamadas == 1 && totalEnviados == 6 && paraOutros == 1);
  for (int i = 0; i < totalEnviados; i++) CHECK(temEnviados[i] == (paresEnviados[i].episodio == 5));
  // "Not watched" goes to all of them, Simkl too.
  vistoep_esquecer(); vistonao_gesto(SILO, NULL, 0, 1);
  vistoep_simkl(SILO, p, NULL, NULL, 3, NULL, nv_perfil_sessao_ler());
  chamadas = totalEnviados = paraOutros = 0;
  CHECK(episodios_marcar_episodio(0, 1, 2, 0) == 1 && totalEnviados == 1 && !paraOutros);
  // More than one gesture takes: the ones only Simkl has are not left behind.
  cat_definir_episodios(0, eps, muitos);
  extras_teste_progresso(SILO, muitos, muitos, 0, 0);
  vistoep_esquecer(); vistonao_gesto(SILO, NULL, 0, 1);
  vistoep_simkl(SILO, p, NULL, NULL, muitos, NULL, nv_perfil_sessao_ler());
  chamadas = totalEnviados = paraOutros = 0;
  for (int vez = 0; vez < 2; vez++) { menuAbrirTemporada(0, SILO, 1, 1); vmFoco = 0; teclaTeste(SDLK_RETURN); }
  CHECK(totalEnviados == muitos && paraOutros == muitos);
  printf("only on Simkl: sent to the others\n");
}
int main(void) {
  CatItem c = {0};
  snprintf(c.imdb, sizeof c.imdb, "%s", SILO);
  snprintf(c.tipo, sizeof c.tipo, "series");
  c.nTemporadas = 1; c.temporadas[0] = 1;
  cat_definir(&c, 1);
  vistoep_lapides(vistonao_barra, vistonao_gesto);
  soNoSimkl();
  printf("simkl_temporada: %s\n", falhas ? "FAILED" : "ok");
  return falhas != 0;
}
