#include "farolfio.h"
#include "diario.h"
#include "farolsinal.h"
#include "idioma.h"
#include "mapa.h"
#include <stdio.h>
#include <string.h>

#define VISTOS_MAX 60
extern const char *farol_genero_nome(long id);

static int tem(const int32_t *v, int n, int32_t id) { for (int i = 0; i < n; i++) if (v[i] == id) return 1; return 0; }
int farolfio_ligar(const FarolFicha *alvo, const FarolFioVisto *v, int n, int ev[2], int *nEv, int32_t *id) {
  int melhor = 0, tipo = FFIO_NADA;
  if (!alvo || !v || !ev || !nEv || !id) return FFIO_NADA;
  *nEv = 0; *id = 0;
  for (int d = FFIO_PESSOA; d <= FFIO_GENERO; d++) {
    const int32_t *ids = d == FFIO_PESSOA ? alvo->pessoa : d == FFIO_TEMA ? alvo->tema : alvo->genero;
    const int nIds = d == FFIO_PESSOA ? alvo->nPessoa : d == FFIO_TEMA ? alvo->nTema : alvo->nGenero, peso = d == FFIO_PESSOA ? 300 : d == FFIO_TEMA ? 200 : 100;
    for (int k = 0; k < nIds; k++) {
      int a = -1, b = -1, pa = -1, pb = -1;
      if (!ids[k]) continue;
      for (int i = 0; i < n; i++) {
        const FarolFicha *f = &v[i].ficha; const int m = v[i].nota10;
        if (m ? m < 7 : !v[i].terminou) continue;
        if (!(d == FFIO_PESSOA ? tem(f->pessoa, f->nPessoa, ids[k]) : d == FFIO_TEMA ? tem(f->tema, f->nTema, ids[k]) : tem(f->genero, f->nGenero, ids[k]))) continue;
        const int p = (m ? m : 6) * 100 - i;   // `v` vem do mais novo ao mais velho
        if (p > pa) { b = a; pb = pa; a = i; pa = p; } else if (p > pb) { b = i; pb = p; }
      }
      if (a < 0 || (d == FFIO_GENERO && b < 0)) continue;
      // A ordem dos ids na ficha e a de importancia: o primeiro vence no empate.
      const int val = peso * (b >= 0 ? 2 : 1) + (v[a].nota10 + (b >= 0 ? v[b].nota10 : 0)) - k * 3;
      if (val > melhor) { melhor = val; tipo = d; *id = ids[k]; ev[0] = b >= 0 ? b : a; ev[1] = a; if (b < 0) ev[0] = a; *nEv = b >= 0 ? 2 : 1; }
    }
  }
  return tipo;
}

static struct { int perfil, n; unsigned gd, gc; FarolFioVisto v[VISTOS_MAX]; char id[VISTOS_MAX][DIARIO_ID_MAX], nome[VISTOS_MAX][96]; } G = { .perfil = -1 };
static void juntar(int perfil) {
  const unsigned gd = diario_geracao(perfil), gc = cat_revisao();
  if (G.perfil == perfil && G.gd == gd && G.gc == gc) return;
  G.perfil = perfil; G.gd = gd; G.gc = gc; G.n = 0;
  for (int i = diario_n(perfil) - 1; i >= 0 && G.n < VISTOS_MAX; i--) {
    DiarioEntrada e; DiarioTitulo t; int j; FarolFicha f, det;
    if (!diario_entrada(perfil, i, &e) || !e.id[0] || strncmp(e.id, "tt", 2)) continue;
    for (j = 0; j < G.n && strcmp(G.id[j], e.id); j++) {}
    if (j < G.n || !diario_titulo(perfil, e.id, &t)) continue;
    memset(&f, 0, sizeof f);
    { const int k = cat_indice_por_imdb(e.id); const CatItem *ci = k >= 0 ? cat_item(k) : NULL; static CatItem so;
      if (!ci || strcmp(ci->imdb, e.id)) { memset(&so, 0, sizeof so); snprintf(so.imdb, sizeof so.imdb, "%s", e.id); snprintf(so.tipo, sizeof so.tipo, "%s", t.tipo == DIARIO_SERIE ? "series" : "movie"); so.tmdb = t.tmdb; ci = &so; }
      else farolficha_ler_item(ci, &f);
      if (farolsinal_ficha_do_item(ci, &det) && det.nTema + det.nPessoa + det.nGenero > f.nTema + f.nPessoa + f.nGenero) f = det; }
    if (!f.nGenero && !f.nPessoa && !f.nTema) continue;
    snprintf(G.id[G.n], sizeof G.id[0], "%s", e.id);
    { const int k = cat_indice_por_imdb(e.id); const CatItem *c = k >= 0 ? cat_item(k) : NULL; G.nome[G.n][0] = 0; if (c && !strcmp(c->imdb, e.id)) snprintf(G.nome[G.n], sizeof G.nome[0], "%.95s", c->titulo); }
    G.v[G.n].ficha = f; G.v[G.n].nota10 = t.nota10; G.v[G.n].quando = t.ultimo;
    G.v[G.n].terminou = t.tipo == DIARIO_SERIE ? t.episodios >= 3 : !(t.flags & DIARIO_F_PARCIAL);
    G.n++;
  }
}
static void nomePessoa(const CatItem *ci, int32_t id, FarolFio *o) {
  for (int i = 0; i < CAT_ELENCO_MAX && ci->elenco[i].nome[0]; i++)
    if ((int32_t)ci->elenco[i].tmdb == id || (int32_t)mapa_hash_nome(ci->elenco[i].nome) == id) { snprintf(o->quem, sizeof o->quem, "%s", ci->elenco[i].nome); snprintf(o->foto, sizeof o->foto, "%s", ci->elenco[i].foto); return; }
  if (ci->direcao[0] && (int32_t)mapa_hash_nome(ci->direcao) == id) { snprintf(o->quem, sizeof o->quem, "%.*s", (int)sizeof o->quem - 1, ci->direcao); return; }
  farolsinal_pessoa_nome(id, o->quem, sizeof o->quem);
}
int farolfio_de(int perfil, const CatItem *ci, FarolFio *o) {
  FarolFicha f, det; int ev[2]; int32_t id; static FarolFioVisto v[VISTOS_MAX]; static int de[VISTOS_MAX]; int nv = 0;
  if (!ci || !o || !ci->imdb[0]) return 0;
  memset(o, 0, sizeof *o); memset(&f, 0, sizeof f);
  farolficha_ler_item(ci, &f);
  juntar(perfil);
  // O proprio titulo (visto, ou de outra fonte com outro id) nao prova nada.
  for (int i = 0; i < G.n; i++) if (strcmp(G.id[i], ci->imdb) && strncmp(G.nome[i], ci->titulo, 95)) { v[nv] = G.v[i]; de[nv++] = i; }
  // Os generos do catalogo e os do TMDB tem ids diferentes: tenta as duas fichas.
  o->liga = farolsinal_ficha_do_item(ci, &det) ? farolfio_ligar(&det, v, nv, ev, &o->nEv, &id) : FFIO_NADA;
  if (!o->liga) o->liga = farolfio_ligar(&f, v, nv, ev, &o->nEv, &id);
  if (!o->liga) return 0;
  ev[0] = de[ev[0]]; ev[1] = de[ev[1]];
  if (o->liga == FFIO_PESSOA) nomePessoa(ci, id, o);
  else if (o->liga == FFIO_GENERO) { const char *g = farol_genero_nome(id); if (g) snprintf(o->quem, sizeof o->quem, "%s", g); }
  else if (farolsinal_tema_nome(id, o->quem, sizeof o->quem)) { const char *pt = mapa_tema_nome(o->quem); if (pt && pt[0]) { char b[80]; snprintf(b, sizeof b, "%s", i18n(pt)); snprintf(o->quem, sizeof o->quem, "%s", b); } }
  if (!o->quem[0]) return 0;
  for (int i = 0; i < o->nEv; i++) {
    FarolFioProva *p = &o->ev[i]; const FarolFioVisto *v = &G.v[ev[i]]; const char *tt = G.id[ev[i]]; const int k = cat_indice_por_imdb(tt); const CatItem *c = k >= 0 ? cat_item(k) : NULL;
    if (!strcmp(tt, ci->imdb)) return 0;
    snprintf(p->imdb, sizeof p->imdb, "%s", tt); p->nota10 = v->nota10; p->terminou = v->terminou;
    if (c && !strcmp(c->imdb, tt)) { snprintf(p->titulo, sizeof p->titulo, "%s", c->titulo); snprintf(p->poster, sizeof p->poster, "%.*s", (int)sizeof p->poster - 1, c->poster); }
    if (!p->titulo[0] || !p->poster[0]) { char t[160] = "", q[512] = ""; if (diario_nome(tt, t, sizeof t, NULL, q, sizeof q)) { if (!p->titulo[0]) snprintf(p->titulo, sizeof p->titulo, "%s", t); if (!p->poster[0]) snprintf(p->poster, sizeof p->poster, "%s", q); } }
    if (!p->poster[0]) snprintf(p->poster, sizeof p->poster, "https://images.metahub.space/poster/medium/%s/img", tt);
    if (!p->titulo[0]) return 0;
  }
  return 1;
}
