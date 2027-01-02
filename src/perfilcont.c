#include "arteurl.h"
// Ver perfilcont.h.
#include "perfilcont.h"
#include "progresso.h"
#include "catalogo.h"
#include "ajustes.h"
#include "dados.h"
#include "idioma.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef NV_TRAVA_STUBS_TESTE
int trava_esperando_perfil(int perfil, char *serie, size_t ns,
                           char *titulo, size_t nt, char *quem, size_t nq,
                           int *t, int *e);
#elif defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) int trava_esperando_perfil(int perfil, char *serie, size_t ns,
                                                  char *titulo, size_t nt, char *quem, size_t nq,
                                                  int *t, int *e) {
  (void)perfil; (void)serie; (void)ns; (void)titulo; (void)nt; (void)quem; (void)nq;
  (void)t; (void)e;
  return 0;
}
#endif

#define ARQ "perfilcont.txt"
#define SNAP_MAX CONTA_PERFIL_MAX

typedef struct {
  int    perfil, t, e;
  char   contentId[48];
  char   titulo[160], poster[NV_ARTE_URL_MAX], epNome[96];
  char   backdrop[512], logo[512];
  double durSeg, posSeg;
} Snap;

static Snap snaps[SNAP_MAX];
static int nSnaps, snapsCarregado;
static CatItem rascunho;   // static: CatItem e grande demais para a pilha

static void limpar(char *s) {
  for (; *s; s++) if (*s == '\t' || *s == '\n' || *s == '\r') *s = ' ';
}

static const char *backdropCatalogo(const CatItem *it) {
  if (it->backdrop[0]) return it->backdrop;
  if (it->backdropTmdb[0]) return it->backdropTmdb;
  if (it->backdropCatalogo[0]) return it->backdropCatalogo;
  if (it->backdropTrakt[0]) return it->backdropTrakt;
  return "";
}

static void carregarSnaps(void) {
  char *buf, *ctx = NULL, *linha;
  if (snapsCarregado) return;
  snapsCarregado = 1;
  nSnaps = 0;
  buf = dados_ler(ARQ);
  if (!buf) return;
  for (linha = strtok_r(buf, "\n", &ctx); linha && nSnaps < SNAP_MAX;
       linha = strtok_r(NULL, "\n", &ctx)) {
    Snap s;
    char *c[11], *q = linha;
    int nCols = 0;
    size_t len = strlen(linha);
    if (len > 0 && linha[len - 1] == '\r') linha[len - 1] = 0;
    memset(&s, 0, sizeof s);
    // Campos vazios contam: nao da para usar strtok aqui.
    // Retrocompativel: linhas antigas de 7 colunas continuam validas.
    while (nCols < 11) {
      char *tab;
      c[nCols++] = q;
      tab = strchr(q, '\t');
      if (!tab) break;
      *tab = 0;
      q = tab + 1;
    }
    if (nCols < 7) continue;
    s.perfil = atoi(c[0]); s.t = atoi(c[2]); s.e = atoi(c[3]);
    snprintf(s.contentId, sizeof s.contentId, "%s", c[1]);
    snprintf(s.titulo, sizeof s.titulo, "%s", c[4]);
    snprintf(s.poster, sizeof s.poster, "%s", c[5]);
    snprintf(s.epNome, sizeof s.epNome, "%s", c[6]);
    if (nCols > 7) snprintf(s.backdrop, sizeof s.backdrop, "%s", c[7]);
    if (nCols > 8) snprintf(s.logo, sizeof s.logo, "%s", c[8]);
    if (nCols > 9 && c[9][0]) {
      double d = strtod(c[9], NULL);
      if (isfinite(d) && d > 0.0) s.durSeg = d;
    }
    if (nCols > 10 && c[10][0]) {
      double p = strtod(c[10], NULL);
      if (isfinite(p) && p >= 0.0) s.posSeg = p;
    }
    if (s.perfil > 0 && s.contentId[0] && s.titulo[0]) snaps[nSnaps++] = s;
  }
  free(buf);
}

static void gravarSnaps(void) {
  size_t cap = (size_t)nSnaps * (sizeof(Snap) + 128u) + 32u;
  char *b = malloc(cap);
  int i;
  size_t n = 0;
  if (!b) return;
  b[0] = 0;
  for (i = 0; i < nSnaps && n < cap; i++) {
    int w = snprintf(b + n, cap - n, "%d\t%s\t%d\t%d\t%s\t%s\t%s\t%s\t%s\t%.3f\t%.3f\n",
                     snaps[i].perfil, snaps[i].contentId, snaps[i].t, snaps[i].e,
                     snaps[i].titulo, snaps[i].poster, snaps[i].epNome,
                     snaps[i].backdrop, snaps[i].logo, snaps[i].durSeg, snaps[i].posSeg);
    if (w > 0) n += (size_t)w < cap - n ? (size_t)w : cap - n - 1u;
  }
  dados_gravar(ARQ, b);
  free(b);
}

static int achaSnap(int perfil) {
  int i;
  for (i = 0; i < nSnaps; i++) if (snaps[i].perfil == perfil) return i;
  return -1;
}

// Um registro de progresso -> o titulo conhecido pelo catalogo, ou 0.
static int doCatalogo(const ProgRegistro *r) {
  memset(&rascunho, 0, sizeof rascunho);
  return cat_copiar_por_id(r->contentId, r->episodio > 0 ? "series" : "movie", &rascunho) &&
         rascunho.titulo[0];
}

// Preenche lembrete discreto de trava esperando o perfil (!p->temPin).
static void preencherTravaAviso(const ContaPerfil *p, char *dst, size_t tam) {
  char serie[64] = "", tit[160] = "", quem[96] = "", ep[24] = "";
  int t = 0, e = 0;
  if (!dst || !tam) return;
  dst[0] = 0;
  if (!p || p->temPin) return;
  if (!trava_esperando_perfil(p->indice, serie, sizeof serie, tit, sizeof tit,
                              quem, sizeof quem, &t, &e))
    return;
  if (!tit[0] || !strcmp(tit, serie)) {
    memset(&rascunho, 0, sizeof rascunho);
    if (cat_copiar_por_id(serie, "series", &rascunho) && rascunho.titulo[0])
      snprintf(tit, sizeof tit, "%s", rascunho.titulo);
  }
  if (!tit[0]) snprintf(tit, sizeof tit, "%s", serie);
  if (!tit[0] || !quem[0] || t <= 0 || e <= 0) return;
  snprintf(ep, sizeof ep, i18n("T%dE%d"), t, e);
  snprintf(dst, tam, i18n("%s · %s esperando no %s"), tit, quem, ep);
}

int perfilcont_de(const ContaPerfil *p, PerfilCont *saida) {
  ProgRegistro r;
  int i, snapIdx = -1;
  double dur, pos;
  if (saida) memset(saida, 0, sizeof *saida);
  if (!p || !saida || perfis_acesso_protegido(p)) return 0;
  preencherTravaAviso(p, saida->travaAviso, sizeof saida->travaAviso);
  if (!prog_continuar_de_perfil_min(p->indice, ajustes_cw_minimo(), ajustes_cw_concluido(), &r)) return 0;
  if (doCatalogo(&r)) {
    snprintf(saida->titulo, sizeof saida->titulo, "%s", rascunho.titulo);
    snprintf(saida->poster, sizeof saida->poster, "%s", rascunho.poster);
    snprintf(saida->backdrop, sizeof saida->backdrop, "%s", backdropCatalogo(&rascunho));
    snprintf(saida->logo, sizeof saida->logo, "%s", rascunho.logo);
    if (rascunho.temporada == r.temporada && rascunho.episodio == r.episodio)
      snprintf(saida->epNome, sizeof saida->epNome, "%s", rascunho.nomeEpisodio);
    if (!saida->backdrop[0] || !saida->logo[0]) {
      carregarSnaps();
      i = achaSnap(p->indice);
      if (i >= 0 && !strcmp(snaps[i].contentId, r.contentId)) {
        snapIdx = i;
        if (!saida->backdrop[0])
          snprintf(saida->backdrop, sizeof saida->backdrop, "%s", snaps[i].backdrop);
        if (!saida->logo[0])
          snprintf(saida->logo, sizeof saida->logo, "%s", snaps[i].logo);
      }
    }
  } else {
    carregarSnaps();
    i = achaSnap(p->indice);
    if (i < 0 || strcmp(snaps[i].contentId, r.contentId)) return 0;
    snapIdx = i;
    snprintf(saida->titulo, sizeof saida->titulo, "%s", snaps[i].titulo);
    snprintf(saida->poster, sizeof saida->poster, "%s", snaps[i].poster);
    snprintf(saida->backdrop, sizeof saida->backdrop, "%s", snaps[i].backdrop);
    snprintf(saida->logo, sizeof saida->logo, "%s", snaps[i].logo);
    if (snaps[i].t == r.temporada && snaps[i].e == r.episodio)
      snprintf(saida->epNome, sizeof saida->epNome, "%s", snaps[i].epNome);
  }
  snprintf(saida->contentId, sizeof saida->contentId, "%s", r.contentId);
  saida->serie = r.episodio > 0;
  saida->t = r.temporada ? r.temporada : (saida->serie ? 1 : 0);
  saida->e = r.episodio;
  dur = (isfinite(r.durSeg) && r.durSeg > 0.0) ? r.durSeg : 0.0;
  pos = (isfinite(r.posSeg) && r.posSeg >= 0.0) ? r.posSeg : 0.0;
  if (dur <= 0.0 && snapIdx >= 0 && snaps[snapIdx].durSeg > 0.0) {
    dur = snaps[snapIdx].durSeg;
    if (pos <= 0.0 && snaps[snapIdx].posSeg > 0.0) pos = snaps[snapIdx].posSeg;
  }
  saida->durSeg = dur;
  saida->posSeg = pos;
  if (dur > 0.0) {
    double pct = pos / dur;
    if (pct < 0.0) pct = 0.0;
    if (pct > 1.0) pct = 1.0;
    saida->progresso = (float)pct;
    saida->restanteMin = (int)((dur - pos) / 60.0 + 0.5);
  } else {
    saida->progresso = 0.0f;
    saida->restanteMin = 0;
  }
  if (saida->restanteMin < 1) saida->restanteMin = 1;
  return 1;
}

void perfilcont_registrar(void) {
  int i, m = perfis_n(), mudou = 0;
  carregarSnaps();
  for (i = 0; i < m; i++) {
    const ContaPerfil *p = perfis_item(i);
    ProgRegistro r;
    Snap s;
    int k;
    if (!p || perfis_acesso_protegido(p) || !prog_continuar_de_perfil_min(p->indice, ajustes_cw_minimo(), ajustes_cw_concluido(), &r) ||
        !doCatalogo(&r) || strlen(rascunho.poster) >= sizeof s.poster) continue;
    memset(&s, 0, sizeof s);
    s.perfil = p->indice; s.t = r.temporada; s.e = r.episodio;
    snprintf(s.contentId, sizeof s.contentId, "%s", r.contentId);
    snprintf(s.titulo, sizeof s.titulo, "%s", rascunho.titulo);
    snprintf(s.poster, sizeof s.poster, "%s", rascunho.poster);
    if (rascunho.temporada == r.temporada && rascunho.episodio == r.episodio)
      snprintf(s.epNome, sizeof s.epNome, "%s", rascunho.nomeEpisodio);
    snprintf(s.backdrop, sizeof s.backdrop, "%s", backdropCatalogo(&rascunho));
    snprintf(s.logo, sizeof s.logo, "%s", rascunho.logo);
    s.durSeg = (isfinite(r.durSeg) && r.durSeg > 0.0) ? r.durSeg : 0.0;
    s.posSeg = (isfinite(r.posSeg) && r.posSeg >= 0.0) ? r.posSeg : 0.0;
    limpar(s.contentId); limpar(s.titulo); limpar(s.poster); limpar(s.epNome);
    limpar(s.backdrop); limpar(s.logo);
    k = achaSnap(s.perfil);
    if (k >= 0 && !memcmp(&snaps[k], &s, sizeof s)) continue;
    if (k < 0 && nSnaps < SNAP_MAX) k = nSnaps++;
    if (k < 0) continue;
    snaps[k] = s;
    mudou = 1;
  }
  if (mudou) gravarSnaps();
}

void perfilcont_esquecer(void) {
  nSnaps = 0;
  snapsCarregado = 0;
  dados_apagar(ARQ);
}
