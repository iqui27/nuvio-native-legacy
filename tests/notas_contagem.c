// How many episodes a season has on the show page's ratings (notasCatNEps): the
// list's, and those only the ratings know. The count it replaced is kept here to
// compare with. It runs several times a frame, so its steps are counted too, and
// so are those of the section that finds its season first (secaoN).
#include "nvtmp.h"
#include "dados.h"
#include "rede.h"
#include "extras.h"
#include "catalogo.h"
#include <assert.h>
#include <stdlib.h>

int rede_pedir(const RedePedido *p, RedeResposta *r) {
  (void)p; memset(r, 0, sizeof *r); r->erro = REDE_INDISPONIVEL; return 0;
}
// The ratings: per season, the numbers of its episodes.
static struct { int numero, n, ep[400]; } R[8];
static int nR;
static int fTemps(void) { return nR; }
static long numeros;
static int fNumero(int t) { numeros++; return t >= 0 && t < nR ? R[t].numero : 0; }
static int fEps(int t) { return t >= 0 && t < nR ? R[t].n : 0; }
static int fEp(int t, int i) { return t >= 0 && t < nR && i >= 0 && i < R[t].n ? R[t].ep[i] : 0; }
static long passos;
static const CatEp *fEpisodio(int i, int k) { passos++; return (cat_episodio)(i, k); }
#define extras_n_temporadas fTemps
#define extras_temporada_numero fNumero
#define extras_n_eps fEps
#define extras_ep_numero fEp
#define cat_episodio(i, k) fEpisodio(i, k)
#include "../src/detail.c"

static int antiga(int t) {
  int num = notasCatTemp(t), et = notasExtraTemp(num), n = 0;
  for (int k = 0; k < cat_n_episodios(idx); k++) {
    const CatEp *ep = cat_episodio(idx, k);
    if (ep && ep->temporada == num) n++;
  }
  if (et >= 0) for (int k = 0; k < extras_n_eps(et); k++)
    if (!notasCatPorNumero(num, extras_ep_numero(et, k))) n++;
  return n;
}

// The size of the season numbers section, as it was: everything read again at each season.
static int secaoAntiga(void) {
  int t = audTemp(), n, pos = 0, num;
  if (t < 0) n = notasDados()->nTemp ? notasCatNEps(temporada) : 0;
  else {
    num = extras_temporada_numero(t);
    while (pos < notasDados()->nTemp && notasDados()->tempNum(pos) != num) pos++;
    n = pos < notasDados()->nTemp ? notasDados()->nEps(pos) : 0;
  }
  return n < SA_EP_MAX ? n : SA_EP_MAX;
}

static CatItem c;
static CatEp eps[1300];
static int n;
static void por(int t, int e) { memset(&eps[n], 0, sizeof eps[n]); eps[n].temporada = t; eps[n++].episodio = e; }
static void serie(int temporadas) {
  memset(&c, 0, sizeof c);
  strcpy(c.tipo, "series"); strcpy(c.titulo, "Ratings"); strcpy(c.imdb, "tt0000675");
  for (int t = 0; t < temporadas; t++) c.temporadas[t] = t + 1;
  c.nTemporadas = temporadas;
  cat_definir_tudo(&c, 1, NULL, 0);
  cat_definir_episodios(0, eps, n);
}

int main(void) {
  char dir[NVT_MAX];
  int provas = 0, soNotas = 0, soLista = 0, secoes = 0, comNotas = 0;
  nvt_set(dir, sizeof dir, "/nuvio-notas-XXXXXX");
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar(dir);
  srand(7);
  for (int volta = 0; volta < 400; volta++) {
    static const int fora[] = { 0, -1, 4095, 4096, 5000 };   // the edges of the marks
    int temporadas = 1 + rand() % 4;
    n = nR = 0;
    for (int t = 1; t <= temporadas; t++) {
      int de = rand() % 3 ? 1 : 1089, ate = de + rand() % 60;   // One Piece counts on across seasons
      for (int e = de; e <= ate; e++) if (rand() % 5) { por(t, e); if (rand() % 20 == 0) por(t, e); }
      if (rand() % 4 == 0) por(t, fora[rand() % 5]);
      if (rand() % 6 == 0) continue;                            // a season without ratings
      R[nR].numero = t; R[nR].n = 0;
      if (rand() % 3 == 0) {                                    // ratings of the list's episodes alone
        for (int k = 0; k < n; k++) if (eps[k].temporada == t && rand() % 3) R[nR].ep[R[nR].n++] = eps[k].episodio;
        nR++;
        continue;
      }
      for (int e = de; e <= ate + 5; e++) if (rand() % 4) R[nR].ep[R[nR].n++] = e;
      if (rand() % 3 == 0) R[nR].ep[R[nR].n++] = fora[rand() % 5];
      nR++;
    }
    if (rand() % 3 == 0) { R[nR].numero = temporadas + 1; R[nR].n = 2; R[nR].ep[0] = 1; R[nR].ep[1] = 2; nR++; }   // only the ratings have it
    serie(temporadas);
    for (temporada = 0; temporada < nTemps(); temporada++) {
      assert(secaoN(SEC_AUD_ARCO) == secaoAntiga());
      secoes++; comNotas += audTemp() >= 0;
    }
    temporada = 0;
    for (int t = -1; t < notasCatNTemp() + 1; t++) {
      int a = antiga(t), b = notasCatNEps(t), lista = 0, num = notasCatTemp(t), et = notasExtraTemp(num);
      if (a != b) fprintf(stderr, "round %d, season %d: %d, was %d\n", volta, num, b, a);
      assert(a == b);
      for (int k = 0; k < n; k++) lista += eps[k].temporada == num;
      soNotas += b > lista; soLista += et >= 0 && lista > 0 && b == lista;
      provas++;
    }
  }
  assert(soNotas > 100 && soLista > 100 && comNotas > 100 && secoes - comNotas > 100);   // both kinds were there

  // One Piece's size: one pass over the list, not one per rating.
  n = 0; nR = 1; R[0].numero = 4; R[0].n = 0;
  for (int e = 1; e <= 1155; e++) por(1 + (e > 400) + (e > 800) + (e > 1088), e);
  for (int e = 1089; e <= 1155; e++) R[0].ep[R[0].n++] = e;
  serie(4);
  passos = 0;
  assert(notasCatNEps(3) == 67);
  if (passos > n) fprintf(stderr, "%ld steps for %d episodes\n", passos, n);
  assert(passos <= n);
  printf("ratings count: %d seasons as before, %ld steps for %d episodes\n", provas, passos, n);

  // The last of 23 seasons: the seasons are gone through once, not once per season.
  n = nR = 0;
  for (int t = 1; t <= 23; t++) for (int e = 1; e <= 10; e++) por(t, e);
  serie(23);
  for (int t = 0; t < 8; t++) { R[t].numero = t + 16; R[t].n = 10; for (int e = 0; e < 10; e++) R[t].ep[e] = e + 1; }
  nR = 8; temporada = 22; numeros = 0;
  assert(secaoN(SEC_AUD_ARCO) == 10);
  if (numeros > 600) fprintf(stderr, "%ld season lookups\n", numeros);
  assert(numeros <= 600);
  printf("PASS ratings: section size of %d seasons as before, %ld season lookups for 23 seasons\n", secoes, numeros);
  return 0;
}
