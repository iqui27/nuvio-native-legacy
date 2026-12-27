#include "sensememo.h"
#include "dados.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#define ARQ_PED "sense-pedidos.txt"
#define ARQ_REC "sense-recusas.txt"
#define PED_MAX 48   // 16 perfis
typedef struct { int perfil; SenseMemoPedido p; } Ped;
typedef struct { int perfil, motivo; long long quando; char imdb[24], genero[48]; } Rec;
static Ped ped[PED_MAX];
static Rec rec[SENSEMEMO_RECUSAS];
static int nPed, nRec, lido;

// Uma linha por item, campos por TAB. Quebra e TAB no texto viram espaco.
static void limpar(char *d, size_t tam, const char *s) {
  size_t k = 0;
  while (s && *s == ' ') s++;
  for (; s && *s && k + 1 < tam; s++) d[k++] = *s == '\t' || *s == '\n' || *s == '\r' ? ' ' : *s;
  if (s && ((unsigned char)*s & 0xC0) == 0x80) {   // cortou no meio de um caractere: ele sai inteiro
    while (k > 0 && ((unsigned char)d[k - 1] & 0xC0) == 0x80) k--;
    if (k > 0) k--;
  }
  while (k > 0 && d[k - 1] == ' ') k--;
  d[k] = 0;
}
static void ler(void) {
  char *t, *l, *f;
  if (lido) return;
  lido = 1; nPed = nRec = 0;
  if ((t = dados_ler(ARQ_PED))) {
    for (l = t; *l && nPed < PED_MAX; l = f ? f + 1 : l + strlen(l)) {
      Ped p; int n = 0;
      if ((f = strchr(l, '\n'))) *f = 0;
      memset(&p, 0, sizeof p);
      if (sscanf(l, "%d\t%lld\t%n", &p.perfil, &p.p.quando, &n) == 2 && n > 0 && l[n]) { limpar(p.p.frase, sizeof p.p.frase, l + n); ped[nPed++] = p; }
      if (!f) break;
    }
    free(t);
  }
  if ((t = dados_ler(ARQ_REC))) {
    for (l = t; *l && nRec < SENSEMEMO_RECUSAS; l = f ? f + 1 : l + strlen(l)) {
      Rec r; int n = 0; char *g;
      if ((f = strchr(l, '\n'))) *f = 0;
      memset(&r, 0, sizeof r);
      if (sscanf(l, "%d\t%lld\t%d\t%n", &r.perfil, &r.quando, &r.motivo, &n) == 3 && n > 0 && (g = strchr(l + n, '\t'))) {
        *g = 0;
        limpar(r.imdb, sizeof r.imdb, l + n); limpar(r.genero, sizeof r.genero, g + 1);
        if (r.imdb[0]) rec[nRec++] = r;
      }
      if (!f) break;
    }
    free(t);
  }
}
static void gravarPed(void) {
  char *b = malloc((size_t)PED_MAX * 200u); size_t k = 0;
  if (!b) return;
  b[0] = 0;
  for (int i = 0; i < nPed; i++) k += (size_t)snprintf(b + k, 200, "%d\t%lld\t%s\n", ped[i].perfil, ped[i].p.quando, ped[i].p.frase);
  dados_gravar_leve(ARQ_PED, b);
  free(b);
}
static void gravarRec(void) {
  char *b = malloc((size_t)SENSEMEMO_RECUSAS * 120u); size_t k = 0;
  if (!b) return;
  b[0] = 0;
  for (int i = 0; i < nRec; i++) k += (size_t)snprintf(b + k, 120, "%d\t%lld\t%d\t%s\t%s\n", rec[i].perfil, rec[i].quando, rec[i].motivo, rec[i].imdb, rec[i].genero);
  dados_gravar_leve(ARQ_REC, b);
  free(b);
}
// Os dois vetores vao do mais velho para o mais novo.
void sensememo_pedido(int perfil, const char *frase, long long agora) {
  Ped p;
  int i, k = 0, meus = 0;
  ler();
  memset(&p, 0, sizeof p);
  p.perfil = perfil; p.p.quando = agora;
  limpar(p.p.frase, sizeof p.p.frase, frase);
  if (!p.p.frase[0]) return;
  for (i = 0; i < nPed; i++) if (ped[i].perfil != perfil || strcasecmp(ped[i].p.frase, p.p.frase)) ped[k++] = ped[i];
  nPed = k;
  for (i = 0; i < nPed; i++) meus += ped[i].perfil == perfil;
  for (i = k = 0; i < nPed; i++) {
    if (ped[i].perfil == perfil && meus >= SENSEMEMO_PEDIDOS) { meus--; continue; }
    ped[k++] = ped[i];
  }
  nPed = k;
  if (nPed == PED_MAX) { memmove(ped, ped + 1, sizeof *ped * (PED_MAX - 1)); nPed--; }
  ped[nPed++] = p;
  gravarPed();
}
int sensememo_pedidos(int perfil, SenseMemoPedido *o, int max) {
  int i, n = 0;
  ler();
  for (i = nPed - 1; i >= 0 && n < max; i--) if (ped[i].perfil == perfil) o[n++] = ped[i].p;
  return n;
}
void sensememo_recusar(int perfil, const char *imdb, const char *genero, int motivo, long long agora) {
  Rec r;
  if (!imdb || !imdb[0]) return;
  sensememo_desfazer(perfil, imdb);
  memset(&r, 0, sizeof r);
  r.perfil = perfil; r.motivo = motivo; r.quando = agora;
  limpar(r.imdb, sizeof r.imdb, imdb); limpar(r.genero, sizeof r.genero, genero);
  if (nRec == SENSEMEMO_RECUSAS) { memmove(rec, rec + 1, sizeof *rec * (SENSEMEMO_RECUSAS - 1)); nRec--; }
  rec[nRec++] = r;
  gravarRec();
}
static int mesmoDia(long long a, long long b) {
  struct tm x, y;
  time_t ta = (time_t)a, tb = (time_t)b;
  if (!localtime_r(&ta, &x) || !localtime_r(&tb, &y)) return 0;
  return x.tm_year == y.tm_year && x.tm_yday == y.tm_yday;
}
int sensememo_recusado(int perfil, const char *imdb, const char *genero, long long agora) {
  int i;
  ler();
  for (i = 0; i < nRec; i++) {
    const Rec *r = &rec[i];
    if (r->perfil != perfil) continue;
    if (r->motivo == SENSEMEMO_HOJE_NAO) {
      if (!mesmoDia(r->quando, agora)) continue;
      if (genero && genero[0] && r->genero[0] && !strcasecmp(genero, r->genero)) return 1;
    }
    if (imdb && !strcmp(r->imdb, imdb)) return 1;
  }
  return 0;
}
void sensememo_desfazer(int perfil, const char *imdb) {
  int i, k = 0;
  ler();
  for (i = 0; i < nRec; i++) if (rec[i].perfil != perfil || strcmp(rec[i].imdb, imdb)) rec[k++] = rec[i];
  if (k == nRec) return;
  nRec = k;
  gravarRec();
}
void sensememo_esquecer(void) { lido = nPed = nRec = 0; }
