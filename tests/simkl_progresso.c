// "N of M watched" and the next episode at the top of a show page, for someone
// with Trakt AND Simkl. Trakt's own answer (the real reader in extras.c, with a
// fake network) plus the episodes only Simkl has, in either order of arrival.
#define rede_baixar_com fxBaixarCom
#define rede_baixar fxBaixar
#define rede_baixar_st fxBaixarSt
#define trakt_cabecalhos fxCabecalhos
#define trakt_cabecalhos_publicos fxCabecalhosPublicos
#include "../src/extras.c"
#undef rede_baixar_com
#undef rede_baixar
#undef rede_baixar_st
#undef trakt_cabecalhos
#undef trakt_cabecalhos_publicos

static int falhas, pediuTrakt;
#define CHECK(c) do { if (!(c)) { printf("FAILED %d: %s\n", __LINE__, #c); falhas++; } } while (0)
static const char *resposta;
char *fxBaixarCom(const char *url, int s, const char *const *cab) {
  (void)s; (void)cab;
  if (!strstr(url, "/progress/watched")) return NULL;
  pediuTrakt++;
  return strdup(resposta);
}
char *fxBaixar(const char *url, int s) { (void)url; (void)s; return NULL; }
char *fxBaixarSt(const char *url, int s, const char *const *cab, int *st) { (void)url; (void)s; (void)cab; if (st) *st = 0; return NULL; }
int fxCabecalhos(const char **cab, char *aut, size_t nAut, char *chave, size_t nChave) {
  (void)aut; (void)nAut; (void)chave; (void)nChave; cab[0] = NULL; return 1;
}
int fxCabecalhosPublicos(const char **cab, char *chave, size_t nChave) { (void)cab; (void)chave; (void)nChave; return 0; }

// Season 1 of six episodes; Trakt has 1 and 2.
#define EP(n, v) "{\"number\":" #n ",\"completed\":" v ",\"last_watched_at\":null}"
static const char TRAKT[] = "{\"aired\":6,\"completed\":2,\"next_episode\":{\"season\":1,\"number\":3},\"seasons\":[{\"number\":1,\"episodes\":["
  EP(1,"true") "," EP(2,"true") "," EP(3,"false") "," EP(4,"false") "," EP(5,"false") "," EP(6,"false") "]}]}";
static const VistoPar S[] = { {1,2}, {1,3}, {1,4}, {1,5}, {1,6} };

static void pagina(void) {
  pthread_mutex_lock(&trava);
  snprintf(idPedido, sizeof idPedido, "tt0000777");
  snprintf(idEmCurso, sizeof idEmCurso, "tt0000777");
  serieEmCurso = 1; tmdbEmCurso = 0; sessaoPedido = nv_perfil_sessao_ler();
  progressoPronto = 0;
  pthread_mutex_unlock(&trava);
  buscar((void *)(intptr_t)0);
}
static int topo(void) { int v = -1, e = -1; return extras_progresso_serie(&v, &e) && e == 6 ? v : -1; }
static int proximo(void) { int t = 0, e = 0; return extras_proximo_episodio(&t, &e) ? t * 100 + e : 0; }
static int simkl(int n) { return vistoep_simkl("tt0000777", S, NULL, NULL, n, NULL, nv_perfil_sessao_ler()); }

int main(int argc, char **argv) {
  (void)argc; (void)argv;
  VistoPar um = {1,3}, env[4]; int ja;
  resposta = TRAKT;
  // Trakt alone: as always.
  pagina();
  CHECK(pediuTrakt == 1 && topo() == 2 && proximo() == 103);
  // Simkl has 2, 3 and 4. After Trakt...
  simkl(3);
  CHECK(topo() == 4 && proximo() == 105);
  // ...or before it, or Trakt read again.
  pagina();
  CHECK(topo() == 4 && proximo() == 105);
  vistoep_esquecer();
  simkl(3); pagina();
  CHECK(topo() == 4 && proximo() == 105);
  CHECK(vistoep_estado("tt0000777", 1, 3) == 1 && vistoep_estado("tt0000777", 1, 5) == 0);
  // Unwatched on Simkl: back to what Trakt says, and Trakt's 2 stays.
  simkl(0);
  CHECK(topo() == 2 && proximo() == 103 && vistoep_estado("tt0000777", 1, 2) == 1);
  // Everything watched between the two: no next episode.
  vistoep_esquecer();
  simkl(5); pagina();
  CHECK(topo() == 6 && proximo() == 0);
  // Unmarking by hand counts down.
  vistoep_aplicar("tt0000777", &um, 1, 0, env, &ja);
  CHECK(topo() == 5 && proximo() == 103);
  printf("simkl_progresso: %s\n", falhas ? "FAILED" : "ok");
  return falhas != 0;
}
