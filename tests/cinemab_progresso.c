// CINEMA B: the Progress section of a show without Trakt. The watched marks come
// from Simkl (or the Nuvio account, or this device) and the section used to ask
// only Trakt's answer: a show on "up next" in Continue watching, with no saved
// position, never had it. Both page styles. No window, no network.
#include "nvtmp.h"
#include "dados.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define extras_agenda_temporada agendaT
#define extras_agenda_episodio agendaE
#include "../src/detail.c"

static int agT, agE;   // the next episode to air by TMDB (0 = not known)
int agendaT(void) { return agT; }
int agendaE(void) { return agE; }

static char dir[NVT_MAX];
static void estilo(int fluxo) {
  char arq[NVT_MAX + 32];
  FILE *f;
  snprintf(arq, sizeof arq, "%s/ajustes.txt", dir);
  f = fopen(arq, "w"); assert(f);
  fprintf(f, "idioma 1\npaginaEstilo2Local %d\n", fluxo); fclose(f);
  ajustes_dir(dir);
  assert(cbAtivo() && ajustes_pagina_corrida() == fluxo);
}
static void simkl(const char *id, const VistoPar *p, int n) {
  long long ms[8] = {0};
  assert(vistoep_simkl(id, p, NULL, ms, n, NULL, nv_perfil_sessao_ler()) == n);
}
static int naPagina(void) { cbConferirTitulo(); cbMontar(); return cbPosSecao(CB_PROG) > 0; }
static void espera(const char *caso, int sim) {
  int v = naPagina();
  printf("  %s: %d, expected %d\n", caso, v, sim);
  assert(v == sim);
}

// The episodes the section counts, the ones left, and where the person is.
static void conta(const char *caso, int n, int falta, int atual) {
  CbProg p;
  cbProgDados(&p);
  printf("  %s: %d episodes, %d left, at %d; expected %d, %d, %d\n", caso,
         p.n, p.faltaEp, p.atual, n, falta, atual);
  assert(p.n == n && p.faltaEp == falta && p.atual == atual);
}

static CatEp eps[8];
// Episode `k` of the first show airs `dias` days from today (SEM = no date).
#define SEM 9999
static void data(int k, int dias) {
  time_t d = time(NULL) + (time_t)dias * 86400;
  struct tm tm;
  gmtime_r(&d, &tm);
  eps[k].dataIso[0] = 0;
  if (dias != SEM) strftime(eps[k].dataIso, sizeof eps[k].dataIso, "%Y-%m-%dT00:00:00.000Z", &tm);
  cat_definir_episodios(0, eps, 8);
}
// The percentage, the same in both page styles.
static void porcento(const char *caso, int quer) {
  CbProg p;
  CrLinha l[CAT_TEMP_MAX], s;
  int at;
  cbProgDados(&p); s = cbCorSoma(l, cbCorLinhas(l, CAT_TEMP_MAX, &at));
  printf("  %s: Showcase %d%%, Flow %d%%; expected %d%%\n", caso, cbProgPctSerie(&p), cbCorPct(&s), quer);
  assert(cbProgPctSerie(&p) == quer && cbCorPct(&s) == quer && s.n == p.n && s.n - s.vistos == p.faltaEp);
}
// The section sends to the same episode as Play.
static void igualAoPlay(void) {
  CbProg p;
  int pt = 0, pe = 0;
  const CatEp *e;
  cbProgDados(&p);
  e = p.atual >= 0 ? cat_episodio(idx, p.abs[p.atual]) : NULL;
  assert(proximoDosVistos(cat_item(idx), &pt, &pe) && e && e->temporada == pt && e->episodio == pe);
}

// A show of `n` episodes in seasons of `porTemp`, the first `vistos` watched: all
// of them count, and the bar stays inside its line with every episode in it.
static void longa(int n, int porTemp, int vistos, int junto) {
  static CatEp e[1200];
  static VistoPar v[1200];
  static long long ms[1200];
  static float x[CB_PR_MAX], w[CB_PR_MAX];
  static CbProg p;
  float mx;
  memset(e, 0, sizeof e);
  for (int i = 0; i < n; i++) {
    v[i].temporada = e[i].temporada = 1 + i / porTemp;
    v[i].episodio = e[i].episodio = 1 + i % porTemp;
  }
  vistoep_esquecer();
  cat_definir_episodios(0, e, n);
  assert(vistoep_simkl("tt0000777", v, NULL, ms, vistos, NULL, nv_perfil_sessao_ler()) == vistos);
  cbProgDados(&p); mx = cbProgX(&p, x, w);
  printf("  %d episodes, %d watched: %d counted, %d left, at %d, together %d\n", n, vistos, p.n, p.faltaEp, p.atual, p.junto);
  assert(p.n == n && p.faltaEp == n - vistos && p.atual == (vistos < n ? vistos : -1) && p.junto == junto);
  for (int i = 0; i < n; i++) assert(w[i] > 0.5f && (!i || x[i] >= x[i - 1] + w[i - 1] - 0.05f));
  // The names of the seasons leave room for "one a night" only when it is there.
  assert(cbPrNomesAte(&p) == (n - vistos > 1 && n - vistos <= 31 ? CB_XD(1240.0f) : CB_XD(1800.0f)));
  assert(x[0] == CB_XE(120.0f) && fabsf(x[n - 1] + w[n - 1] - CB_XD(1800.0f)) < 1.0f);
  assert(vistos < n ? mx == x[vistos] : mx == CB_XD(1800.0f));
  // Never 100% with something left, nor 0% with something watched.
  { int pct = cbProgPctSerie(&p);
    assert((pct == 100) == (vistos == n) && (pct == 0) == (vistos == 0)); }
  espera("long show", vistos > 0);
}
// Left and right on the bar, from where the person is.
static void anda(const char *caso, int esq, int dir) {
  int e, d;
  cbProgDados(&cbPrD);
  cbPrFoco = -1; e = cbPrTecla(SDLK_LEFT, 0) ? cbPrFoco : -9;
  if (e != -9) { assert(cbPrTecla(SDLK_RIGHT, 0) && cbPrFoco == -1); }   // and back
  cbPrFoco = -1; d = cbPrTecla(SDLK_RIGHT, 0) ? cbPrFoco : -9;
  cbPrFoco = -1;
  printf("  keys, %s: left to %d, right to %d; expected %d, %d\n", caso, e, d, esq, dir);
  assert(e == esq && d == dir);
}
// Flow: the episode Play goes to is the current one, in a season of any size.
static void fita(int vistos) {
  int n = cbCorProgLer();
  printf("  Flow, %d watched: %d in the list, at episode %d\n", vistos, n, n ? crCena[crAtual].e : 0);
  assert(n > 0 && n <= CR_CENAS_MAX && crCena[crAtual].e == vistos + 1);
}

int main(void) {
  static CatItem t[2];
  const VistoPar especial[] = {{0, 1}}, fora[] = {{9, 9}}, dois[] = {{1, 1}, {1, 2}};
  int v = 0, n = 0;
  nvt_set(dir, sizeof dir, "/nuvio-cinemab-prog-XXXXXX");
  assert(mkdtemp(dir) && setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir);
  for (int i = 0; i < 2; i++) {
    snprintf(t[i].tipo, sizeof t[i].tipo, "series");
    snprintf(t[i].titulo, sizeof t[i].titulo, "Show %d", i);
    for (int k = 0; k < 3; k++) t[i].temporadas[t[i].nTemporadas++] = k;
  }
  // The card of Continue watching: the next episode in the id, nothing saved.
  strcpy(t[0].imdb, "tt0000777:1:3"); t[0].temporada = 1; t[0].episodio = 3;
  strcpy(t[1].imdb, "tt0000778");
  for (int i = 0; i < 8; i++) {
    eps[i].temporada = i ? 1 + (i - 1) / 4 : 0;
    eps[i].episodio = i ? 1 + (i - 1) % 4 : 1;
  }
  for (int fluxo = 0; fluxo < 2; fluxo++) {
    puts(fluxo ? "Flow" : "Showcase");
    vistoep_esquecer();
    estilo(fluxo);
    ciclo++;                                          // the page is opened again
    cat_definir_tudo(t, 2, NULL, 0); idx = 0;
    snprintf(idxImdb, sizeof idxImdb, "%s", t[0].imdb);
    espera("nothing watched", 0);
    simkl("tt0000777", dois, 2);
    espera("marks before the episode list", 0);
    cat_definir_episodios(0, eps, 8);
    espera("two episodes watched on Simkl", 1);
    assert(!extras_progresso_serie(&v, &n));          // Trakt never answered
    { CbProg p; cbProgDados(&p); assert(p.n == 7 && p.faltaEp == 5 && p.atual == 2 && p.atualPct == 0); }
    if (fluxo) assert(cbCorProgLer() == 4 && crAtual == 2);
    simkl("tt0000777", NULL, 0);
    espera("Simkl has none anymore", 0);
    simkl("tt0000777", especial, 1);
    espera("only a special", 0);
    simkl("tt0000777", fora, 1);
    espera("an episode outside the list", 0);
    vistoep_definir("tt0000777", 1, 1, 1);
    espera("watched on this device", 1);
    vistoep_definir("tt0000777", 1, 1, 0);
    espera("marked as not watched", 0);
    vistoep_definir("tt0000777", 1, 1, 1);
    espera("watched again", 1);
    // Continue watching rebuilt with the page open: no episodes for some frames,
    // and the person stays on the section.
    cbAt = cbPosSecao(CB_PROG);
    cat_definir_tudo(t, 2, NULL, 0);
    assert(!cat_n_episodios(0));
    espera("list gone for a moment", 1);
    assert(cbSecao() == CB_PROG);
    idx = 1;                                          // in the middle of a swap
    assert(cbTem(CB_PROG)); idx = 0;
    espera("another show in its place for a moment", 1);
    assert(cbSecao() == CB_PROG);
    cat_definir_episodios(0, eps, 8);
    espera("list back", 1);
    assert(cbSecao() == CB_PROG);
    cbAt = 0;
    // Season 2 goes on airing: what is still to come is not left to watch. The
    // dates decide, the same as for Play.
    simkl("tt0000777", dois, 2);
    conta("no dates", 7, 5, 2);
    anda("two watched of seven", 1, 3);
    for (int k = 1; k < 8; k++) data(k, k < 6 ? -30 : 7 * (k - 5));
    conta("S2E2 is the next to air", 5, 3, 2); igualAoPlay();
    data(5, 0); data(6, 1);
    conta("S2E1 airs today, S2E2 tomorrow", 5, 3, 2); igualAoPlay();
    data(7, SEM);
    conta("no date after one still to air", 5, 3, 2); igualAoPlay();
    data(4, SEM);
    conta("no date before one still to air", 5, 3, 2); igualAoPlay();
    for (int k = 3; k < 8; k++) data(k, 7 * k);
    conta("up to date", 2, 0, -1);
    espera("up to date", 1);
    anda("up to date", 1, -9);                        // the last one, and nothing after
    { CrLinha l[CAT_TEMP_MAX]; int at, q = cbCorLinhas(l, CAT_TEMP_MAX, &at);   // Flow's totals
      assert(q == 2 && l[0].n == 4 && l[0].fora == 2 && l[1].n == 3 && l[1].fora == 3 && l[0].vistos == 2); }
    { int pt, pe; assert(!proximoDosVistos(cat_item(0), &pt, &pe)); }   // nor has Play one
    if (fluxo) assert(cbCorProgLer() == 0);           // the Showcase screen, at 100%
    vistoep_definir("tt0000777", 2, 1, 1);
    conta("watched one dated as not aired", 3, 0, -1);
    vistoep_definir("tt0000777", 2, 1, 0);
    { CatItem meio[2] = { t[0], t[1] };
      meio[0].progresso = 40; cat_definir_tudo(meio, 2, NULL, 0); cat_definir_episodios(0, eps, 8);
      conta("started one dated as not aired", 3, 1, 2);
      cat_definir_tudo(t, 2, NULL, 0); cat_definir_episodios(0, eps, 8); }
    // A wrong date on one already watched hides nothing after it, as in Play.
    for (int k = 1; k < 8; k++) data(k, SEM);
    data(2, 7);
    conta("watched one dated next week, then no dates", 7, 5, 2); igualAoPlay();
    data(5, 14);
    conta("and one really still to air", 4, 2, 2); igualAoPlay();
    data(5, SEM);
    { const VistoPar pulou[] = {{1, 1}, {1, 3}};
      simkl("tt0000777", pulou, 2);
      conta("one before the last watched is still to air", 6, 4, 2); igualAoPlay(); }
    data(2, SEM);
    // Stopped in the first minute of the first episode: started, not 0%.
    vistoep_esquecer();
    for (int k = 0; k < 8; k++) strcpy(eps[k].duracao, "24m");
    { CatItem meio[2] = { t[0], t[1] };
      meio[0].episodio = 1; meio[0].progresso = 3; cat_definir_tudo(meio, 2, NULL, 0); cat_definir_episodios(0, eps, 8);
      porcento("3% of the first episode", 1);
      meio[0].progresso = 0; cat_definir_tudo(meio, 2, NULL, 0); cat_definir_episodios(0, eps, 8);
      porcento("nothing watched", 0);
      cat_definir_tudo(t, 2, NULL, 0); cat_definir_episodios(0, eps, 8); }
    simkl("tt0000777", dois, 2); porcento("two of seven", 29);
    for (int k = 0; k < 8; k++) eps[k].duracao[0] = 0;
    cat_definir_episodios(0, eps, 8);
    // TMDB keeps some anime as one long season: its next episode (S1E8 there)
    // says nothing about a list with two seasons, all of it aired.
    { const VistoPar s1[] = {{1, 1}, {1, 2}, {1, 3}, {1, 4}};
      for (int k = 1; k < 8; k++) data(k, -30);
      simkl("tt0000777", s1, 4); agT = 1; agE = 8;
      conta("TMDB has one long season", 7, 3, 4); igualAoPlay();
      agT = agE = 0; }
    for (int k = 1; k < 8; k++) data(k, SEM);
    longa(60, 20, 30, 0);
    longa(200, 50, 180, 0);
    longa(300, 25, 268, 1);     // 32 left
    longa(300, 25, 269, 1);     // 31
    longa(300, 25, 299, 1);     // 1
    longa(1100, 50, 990, 1);    // was 400 of 400: 100%, and nothing to play
    longa(1100, 50, 1100, 1);
    longa(1179, 50, 1175, 1);   // 99.7%
    longa(1179, 50, 1, 1);      // 0.1%
    longa(1100, 1100, 990, 1);  // one season only
    if (fluxo) {
      fita(990);
      longa(1100, 1100, 1099, 1); fita(1099);
      longa(1100, 1100, 3, 1); fita(3);
      longa(300, 300, 250, 1); fita(250);
      longa(200, 200, 150, 0); fita(150);
    }
    vistoep_esquecer();
    // Another show on the same page asks for itself.
    cat_definir_episodios(1, eps, 8);
    idx = 1; snprintf(idxImdb, sizeof idxImdb, "%s", t[1].imdb);
    espera("the other show", 0);
  }
  puts("cinemab_progresso ok");
  fflush(stdout);
  _exit(0);   // the page's own threads may still be waiting for the network
}
