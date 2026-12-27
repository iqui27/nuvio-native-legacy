#include "usofil.h"
#include "dados.h"
#include "perfis.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static UsoHome U; static int lido = -1, sujo; static Uint32 gravadoEm;
static char ultChave[USO_CHAVE], ultImdb[64]; static Uint32 ultEm;

static int hojeDia(int *semana) {
  time_t t = time(NULL); struct tm tm; localtime_r(&t, &tm); if (semana) *semana = (tm.tm_wday + 6) % 7;
  // O dia vira as 5h: a noite que passa da meia-noite e uma so. timegm sobre a hora local da o
  // instante ja com o fuso (o struct tm do Windows nao tem tm_gmtoff).
  return (int)((timegm(&tm) - 5 * 3600) / 86400);
}
void usofil_envelhecer(UsoHome *u, int hoje) {
  if (!u->meiaVida) u->meiaVida = hoje;
  while (hoje - u->meiaVida >= 30) {
    u->meiaVida += 30; u->destaqueVisto *= .5f; u->destaqueAberto *= .5f; u->segCena *= .5f; u->segPoster *= .5f; u->nCena /= 2; u->nPoster /= 2;
    for (int i = 0; i < u->n; i++) { u->f[i].abertas *= .5f; u->f[i].tocadas *= .5f; for (int d = 0; d < 7; d++) u->f[i].dia[d] *= .5f; }
  }
}
int usofil_texto(const UsoHome *u, char *d, int cap) {
  int k = snprintf(d, (size_t)cap, "1 %d %d %d %d %.2f %.2f %.1f %.1f %d %d\n", u->noites, u->primeiroDia, u->ultimoDia, u->meiaVida, u->destaqueVisto, u->destaqueAberto, u->segCena, u->segPoster, u->nCena, u->nPoster);
  for (int i = 0; i < u->n && k < cap - 300; i++) {
    const UsoFil *f = &u->f[i];
    k += snprintf(d + k, (size_t)(cap - k), "%.2f %.2f %d %.1f %.1f %.1f %.1f %.1f %.1f %.1f %s\n", f->abertas, f->tocadas, f->ultimoDia, f->dia[0], f->dia[1], f->dia[2], f->dia[3], f->dia[4], f->dia[5], f->dia[6], f->chave);
  }
  return k;
}
int usofil_de_texto(UsoHome *u, const char *s) {
  int v = 0; const char *l;
  memset(u, 0, sizeof *u);
  if (!s || sscanf(s, "%d %d %d %d %d %f %f %f %f %d %d", &v, &u->noites, &u->primeiroDia, &u->ultimoDia, &u->meiaVida, &u->destaqueVisto, &u->destaqueAberto, &u->segCena, &u->segPoster, &u->nCena, &u->nPoster) != 11 || v != 1) { memset(u, 0, sizeof *u); return 0; }
  for (l = strchr(s, '\n'); l && u->n < USO_FIL_MAX; l = strchr(l + 1, '\n')) {
    UsoFil *f = &u->f[u->n];
    if (sscanf(l + 1, "%f %f %d %f %f %f %f %f %f %f %191[^\n]", &f->abertas, &f->tocadas, &f->ultimoDia, &f->dia[0], &f->dia[1], &f->dia[2], &f->dia[3], &f->dia[4], &f->dia[5], &f->dia[6], f->chave) != 11) break;
    u->n++;
  }
  return 1;
}
static void nome(char *d, size_t n, int perfil) { snprintf(d, n, "uso-home-p%d.txt", perfil); }
static void gravar(void) {
  static char b[USO_FIL_MAX * 280 + 400]; char arq[48];
  if (lido < 1 || !sujo) return;
  usofil_texto(&U, b, sizeof b); nome(arq, sizeof arq, lido); dados_gravar_leve(arq, b); sujo = 0; gravadoEm = SDL_GetTicks();
}
static void garantir(void) {
  char arq[48], *s; const int p = perfis_ativo() > 0 ? perfis_ativo() : 1;
  if (lido == p) return;
  gravar(); lido = p; sujo = 0; nome(arq, sizeof arq, p); s = dados_ler(arq); usofil_de_texto(&U, s); free(s); U.perfil = p; usofil_envelhecer(&U, hojeDia(NULL));
}
static UsoFil *achar(const char *c) {
  int v = 0;
  for (int i = 0; i < U.n; i++) if (!strcmp(U.f[i].chave, c)) return &U.f[i];
  if (U.n < USO_FIL_MAX) v = U.n++; else for (int i = 1; i < U.n; i++) if (U.f[i].abertas < U.f[v].abertas) v = i;
  memset(&U.f[v], 0, sizeof U.f[v]); snprintf(U.f[v].chave, sizeof U.f[v].chave, "%s", c);
  return &U.f[v];
}
void usofil_na_home(void) {
  const int d = hojeDia(NULL); garantir();
  if (U.ultimoDia == d) return;
  U.ultimoDia = d; U.noites++; if (!U.primeiroDia) U.primeiroDia = d; U.destaqueVisto += 1; usofil_envelhecer(&U, d); sujo = 1;
}
void usofil_abriu(const char *chave, const char *imdb) {
  int s; const int d = hojeDia(&s); garantir();
  if (!chave || !chave[0]) { U.destaqueAberto += 1; ultChave[0] = 0; }
  else { UsoFil *f = achar(chave); f->abertas += 1; f->dia[s] += 1; f->ultimoDia = d; snprintf(ultChave, sizeof ultChave, "%s", chave); snprintf(ultImdb, sizeof ultImdb, "%s", imdb ? imdb : ""); ultEm = SDL_GetTicks(); }
  sujo = 1;
}
void usofil_tocou(const char *imdb) {
  if (!ultChave[0] || !imdb || !imdb[0] || strcmp(ultImdb, imdb) || SDL_GetTicks() - ultEm > 30u * 60000u) return;
  garantir(); achar(ultChave)->tocadas += 1; ultChave[0] = 0; sujo = 1;
}
void usofil_parou(int cena, float seg) {
  if (seg < 0.8f) return;             // de passagem
  if (seg > 12.0f) seg = 12.0f;       // e quem largou o controle nao conta como olhar
  garantir(); if (cena) { U.segCena += seg; U.nCena++; } else { U.segPoster += seg; U.nPoster++; } sujo = 1;
}
void usofil_passo(void) { if (sujo && SDL_GetTicks() - gravadoEm > 40000u) gravar(); }
void usofil_ler(UsoHome *o) { garantir(); *o = U; }
void usofil_zerar(void) { char arq[48]; garantir(); nome(arq, sizeof arq, lido); dados_apagar(arq); memset(&U, 0, sizeof U); U.perfil = lido; sujo = 0; ultChave[0] = 0; }
void usofil_esquecer(void) { memset(&U, 0, sizeof U); lido = -1; sujo = 0; ultChave[0] = 0; }
