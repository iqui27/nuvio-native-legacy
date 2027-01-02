#include "sensefatos.h"
#include "dados.h"
#include "diario.h"
#include "faroldica.h"
#include "progresso.h"
#include "vistoep.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SF_JANELA_DIAS 60    // temporada nova e noticia por dois meses (proximo.h usa a mesma janela)
#define SF_PARADA_DIAS 3     // antes disso ela esta vendo agora: quem oferece e Continuar assistindo
#define SF_FALTAM_MAX  3
#define SF_EPS_MAX     600
#define SF_PRAZO_S     20

typedef struct { char imdb[24]; int t, e; long long quando; } SfCand;
typedef struct { int perfil, dia, n; unsigned ger; SfCand c[SF_MAX]; } SfPedido;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static SenseFato fatos[SF_MAX];
static int nFatos, fPerfil = -1, fDia = -1, voando;
static unsigned geracao;

int sensefatos_julgar(const AgEp *v, int n, const char *hoje, int ultT, int ultE, int dias, SenseFato *out) {
  int total = 0, faltam = 0, futuro = 0, proxE = 0, novaT = 0, novaE = 0, i;
  const char *novaData = NULL;
  if (!v || n < 1 || ultT < 1 || ultE < 1 || !hoje || !out) return SF_NADA;
  memset(out, 0, sizeof *out);
  for (i = 0; i < n; i++) {
    const int noAr = v[i].data[0] && strcmp(v[i].data, hoje) <= 0;
    if (v[i].temporada == ultT) {
      total++;
      if (!noAr) futuro = 1;
      else if (v[i].episodio > ultE && v[i].visto != 1) {
        faltam++;
        if (!proxE || v[i].episodio < proxE) proxE = v[i].episodio;
      }
    } else if (v[i].temporada > ultT && v[i].visto == 1) return SF_NADA;   // ja comecou a seguinte
  }
  if (!total) return SF_NADA;
  // TEMPORADA NOVA: acabou a que via, e a seguinte estreou ha pouco.
  if (!faltam && !futuro) {
    for (i = 0; i < n; i++)
      if (v[i].temporada > ultT && (!novaT || v[i].temporada < novaT || (v[i].temporada == novaT && v[i].episodio < novaE))) {
        novaT = v[i].temporada; novaE = v[i].episodio; novaData = v[i].data;
      }
    if (!novaT || !novaData[0] || strcmp(novaData, hoje) > 0) return SF_NADA;
    { const int d = -agenda_dias(novaData);
      if (d < 0 || d > SF_JANELA_DIAS) return SF_NADA; }
    out->tipo = SF_TEMPORADA; out->temporada = novaT; out->episodio = novaE;
    return SF_TEMPORADA;
  }
  // QUASE NO FIM: temporada inteira no ar, e faltam poucos.
  if (futuro || faltam < 1 || faltam > SF_FALTAM_MAX || total < 4 || (total - faltam) * 10 < total * 6 || dias < SF_PARADA_DIAS) return SF_NADA;
  out->tipo = SF_FALTA; out->temporada = ultT; out->episodio = proxE; out->faltam = faltam; out->total = total;
  return SF_FALTA;
}

static void nomeArq(char *d, size_t n, int perfil) { snprintf(d, n, "sense-fatos-p%d.txt", perfil); }
static void gravar(int perfil, int dia, const SenseFato *f, int n) {
  char arq[48], b[SF_MAX * 64 + 16]; int k = snprintf(b, sizeof b, "%d\n", dia);
  for (int i = 0; i < n; i++) k += snprintf(b + k, sizeof b - (size_t)k, "%d %s %d %d %d %d\n", f[i].tipo, f[i].imdb, f[i].temporada, f[i].episodio, f[i].faltam, f[i].total);
  nomeArq(arq, sizeof arq, perfil); dados_gravar(arq, b);
}
static int lerDisco(int perfil, int dia, SenseFato *f) {
  char arq[48], *s, *l; int d = -1, n = 0;
  nomeArq(arq, sizeof arq, perfil);
  if (!(s = dados_ler(arq))) return -1;
  if (sscanf(s, "%d", &d) != 1 || d != dia) { free(s); return -1; }
  for (l = strchr(s, '\n'); l && n < SF_MAX; l = strchr(l + 1, '\n')) {
    memset(&f[n], 0, sizeof f[n]);
    if (sscanf(l + 1, "%d %23s %d %d %d %d", &f[n].tipo, f[n].imdb, &f[n].temporada, &f[n].episodio, &f[n].faltam, &f[n].total) != 6) break;
    if (f[n].tipo == SF_TEMPORADA || f[n].tipo == SF_FALTA) n++;
  }
  free(s);
  return n;
}

static void *fio(void *arg) {
  SfPedido *p = arg;
  SenseFato f[SF_MAX]; int n = 0, falhas = 0, i, j;
  AgEp *v = malloc(sizeof *v * SF_EPS_MAX);
  const time_t ini = time(NULL);
  char hoje[12]; { time_t t = ini; struct tm tm; localtime_r(&t, &tm); strftime(hoje, sizeof hoje, "%Y-%m-%d", &tm); }
  for (i = 0; v && i < p->n && time(NULL) - ini < SF_PRAZO_S; i++) {
    const SfCand *c = &p->c[i];
    const int q = agenda_episodios_baixar(c->imdb, v, SF_EPS_MAX);
    if (q <= 0) { falhas++; continue; }
    for (j = 0; j < q; j++) v[j].visto = vistoep_estado(c->imdb, v[j].temporada, v[j].episodio);
    if (sensefatos_julgar(v, q, hoje, c->t, c->e, (int)((long long)ini - c->quando) / 86400, &f[n])) snprintf(f[n++].imdb, sizeof f[0].imdb, "%s", c->imdb);
  }
  free(v);
  pthread_mutex_lock(&trava);
  const int vale = p->ger == geracao;
  if (vale) { memcpy(fatos, f, sizeof *f * (size_t)n); nFatos = n; fPerfil = p->perfil; fDia = p->dia; }
  voando = 0;
  pthread_mutex_unlock(&trava);
  // Sem rede nada vai para o disco: a proxima abertura tenta de novo.
  if (vale && falhas < p->n) gravar(p->perfil, p->dia, f, n);
  printf("[sense] fatos: %d serie(s) olhada(s), %d fato(s), %d sem resposta\n", p->n, n, falhas); fflush(stdout);
  free(p);
  if (vale) faroldica_regras_atualizadas();
  return NULL;
}

static void juntar(SfPedido *p, const char *id, int t, int e, long long quando) {
  int i, k = -1;
  if (strncmp(id, "tt", 2) || strlen(id) >= sizeof p->c[0].imdb || t < 1 || e < 0 || quando <= 0) return;
  for (i = 0; i < p->n; i++) if (!strcmp(p->c[i].imdb, id)) k = i;
  if (k >= 0) {
    if (quando < p->c[k].quando) return;
  } else if (p->n < SF_MAX) k = p->n++;
  else {
    for (k = 0, i = 1; i < p->n; i++) if (p->c[i].quando < p->c[k].quando) k = i;
    if (p->c[k].quando >= quando) return;
  }
  snprintf(p->c[k].imdb, sizeof p->c[k].imdb, "%s", id); p->c[k].t = t; p->c[k].e = e; p->c[k].quando = quando;
}

int sensefatos_pronto(int perfil, int dia) {
  SenseFato d[SF_MAX]; int n; SfPedido *p; pthread_t f;
  pthread_mutex_lock(&trava);
  const int ok = fPerfil == perfil && fDia == dia, voo = voando;
  pthread_mutex_unlock(&trava);
  if (ok) return 1;
  if (voo) return 0;
  if ((n = lerDisco(perfil, dia, d)) >= 0) {
    pthread_mutex_lock(&trava);
    memcpy(fatos, d, sizeof *d * (size_t)n); nFatos = n; fPerfil = perfil; fDia = dia;
    pthread_mutex_unlock(&trava);
    return 1;
  }
  if (!(p = calloc(1, sizeof *p))) return 1;
  p->perfil = perfil; p->dia = dia;
  { static ProgRegistro pr[64]; const int np = prog_ler(pr, 64);
    for (int i = 0; i < np; i++) if (!strcmp(pr[i].tipo, "series")) {
      // Parado no meio, o episodio ainda falta: o ultimo visto e o anterior (0 = nenhum da temporada).
      const int meio = pr[i].durSeg > 0 && pr[i].posSeg / pr[i].durSeg < 0.9;
      juntar(p, pr[i].contentId, pr[i].temporada, pr[i].episodio - meio, pr[i].lastWatchedMs / 1000); } }
  { DiarioTitulo t; const int nt = diario_n_titulos(perfil);
    for (int i = 0; i < nt; i++) {
      int T, E; long long q;
      if (diario_titulo_i(perfil, i, &t) && t.tipo == DIARIO_SERIE && diario_ultimo_episodio(perfil, t.id, &T, &E, &q)) juntar(p, t.id, T, E, q);
    } }
  if (!p->n) { free(p); pthread_mutex_lock(&trava); nFatos = 0; fPerfil = perfil; fDia = dia; pthread_mutex_unlock(&trava); return 1; }
  pthread_mutex_lock(&trava); voando = 1; p->ger = geracao; pthread_mutex_unlock(&trava);
  if (pthread_create(&f, NULL, fio, p)) { pthread_mutex_lock(&trava); voando = 0; pthread_mutex_unlock(&trava); free(p); return 1; }
  pthread_detach(f);
  return 0;
}

int sensefatos_ler(int perfil, SenseFato *out, int max) {
  int n = 0;
  pthread_mutex_lock(&trava);
  if (fPerfil == perfil) for (; n < nFatos && n < max; n++) out[n] = fatos[n];
  pthread_mutex_unlock(&trava);
  return n;
}
int sensefatos_de(int perfil, const char *imdb, SenseFato *out) {
  SenseFato f[SF_MAX]; const int n = sensefatos_ler(perfil, f, SF_MAX);
  for (int i = 0; i < n; i++) if (imdb && !strcmp(f[i].imdb, imdb)) {
      if (vistoep_estado(imdb, f[i].temporada, f[i].episodio) == 1) return 0;   // visto depois da resposta de hoje
      *out = f[i]; return 1; }
  return 0;
}
void sensefatos_esquecer(void) {
  pthread_mutex_lock(&trava); geracao++; nFatos = 0; fPerfil = fDia = -1; pthread_mutex_unlock(&trava);
}
