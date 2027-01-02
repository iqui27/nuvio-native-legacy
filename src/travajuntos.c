#include "travajuntos.h"
#include "trava.h"
#include "diario.h"
#include "perfis.h"
#include "contapend.h"
#include "idioma.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "layout.h"
#include <stdio.h>
#include <string.h>

// O que o Desfazer precisa para tirar a marca dos alvos (usado apenas no modo
// autonomo sem travarede registrado, como em testes puros).
typedef struct {
  char serie[DIARIO_ID_MAX];
  char titulo[64];
  short t, e;
  long long quando;
  int perfil[TRAVA_MEMBROS];
  int n;
} Marca;

static TravaJuntosExecutor executor;

void travajuntos_executar_com(TravaJuntosExecutor fn) { executor = fn; }

static void nomeDe(int perfil, char *saida, size_t n) {
  int i;
  snprintf(saida, n, "%d", perfil);
  for (i = 0; i < perfis_n(); i++) {
    const ContaPerfil *p = perfis_item(i);
    if (p && p->indice == perfil && p->nome[0]) { snprintf(saida, n, "%s", p->nome); return; }
  }
}

// "A", "A e B", "A e mais N".
static void frase(const Marca *m, char *saida, size_t n) {
  char a[64], b[64], f[160];
  if (m->n < 1) { saida[0] = 0; return; }
  nomeDe(m->perfil[0], a, sizeof a);
  if (m->n == 1) { snprintf(f, sizeof f, i18n("Marcado para %s"), a); }
  else if (m->n == 2) {
    char ab[140];
    nomeDe(m->perfil[1], b, sizeof b);
    snprintf(ab, sizeof ab, i18n("%s e %s"), a, b);
    snprintf(f, sizeof f, i18n("Marcado para %s"), ab);
  } else {
    char ab[140];
    snprintf(ab, sizeof ab, i18n("%s e mais %d"), a, m->n - 1);
    snprintf(f, sizeof f, i18n("Marcado para %s"), ab);
  }
  snprintf(saida, n, "%s", f);
}

static void desfazer(const void *p) {
  const Marca *m = p;
  VistoPar par = { m->t, m->e };
  int i;
  for (i = 0; i < m->n; i++) {
    diario_apagar(m->perfil[i], m->serie, m->t, m->e, m->quando);
    contapend_episodios_perfil(m->perfil[i], m->serie, "series", &par, 1, 0);
  }
  contapend_chutar();
}

static void ouvinte(int perfil, int evento, const DiarioEntrada *e, void *ctx) {
  int alvos[TRAVA_MEMBROS], na, i;
  Marca m;
  VistoPar par;
  unsigned char bits;
  int ids[TRAVA_MAX], ni, k;
  IlhaAcao a;
  char fr[200];
  (void)ctx;
  if (!e) return;
  if (e->tipo == DIARIO_SERIE && e->temporada > 0 && e->episodio > 0 &&
      !(e->flags & DIARIO_F_PARCIAL)) {
    int t = 0, ep = 0;
    long long quando;
    if (diario_ultimo_episodio(perfil, e->id, &t, &ep, &quando))
      trava_passo(e->id, perfil, t, ep, 0);
  }
  if (evento != DIARIO_EV_NOVA) return;
  if (e->origem != DIARIO_ORIG_PLAYER || e->tipo != DIARIO_SERIE) return;
  if (e->temporada < 1 || e->episodio < 1) return;
  if (e->flags & (DIARIO_F_PARCIAL | DIARIO_F_JUNTOS)) return;
  // Quando travarede esta ativo, ele e o dono autoritativo de Juntos
  // (contapend, Diario dos alvos, Trakt dos alvos, toast e desfazer atomico).
  // Delegamos de forma idempotente para cobrir casos em que o Diario dispara
  // antes de visto_episodios() na saida do player.
  if (executor) {
    if (perfil == trava_perfil_ativo()) {
      par.temporada = e->temporada;
      par.episodio = e->episodio;
      executor(e->id, &par, 1, 1);
    }
    return;
  }
  na = 0;
  ni = trava_da_serie(e->id, perfil, ids, TRAVA_MAX);
  for (i = 0; i < ni; i++) {
    const Trava *tv = trava_i(ids[i]);
    if (!tv || tv->modo != TRAVA_JUNTOS || tv->pausada) continue;
    for (k = 0; k < tv->n; k++) {
      int p = tv->m[k].perfil, j;
      if (p < 1 || p == perfil || tv->m[k].estado != TRAVA_DENTRO) continue;
      for (j = 0; j < na && alvos[j] != p; j++) {}
      if (j == na && na < TRAVA_MEMBROS) alvos[na++] = p;
    }
  }
  if (na < 1) return;

  memset(&m, 0, sizeof m);
  snprintf(m.serie, sizeof m.serie, "%s", e->id);
  m.t = e->temporada; m.e = e->episodio; m.quando = e->quando;
  par.temporada = e->temporada; par.episodio = e->episodio;
  bits = (unsigned char)(perfil >= 1 && perfil <= 8 ? (1u << (perfil - 1)) : 0);
  for (i = 0; i < na; i++)
    if (alvos[i] >= 1 && alvos[i] <= 8) bits |= (unsigned char)(1u << (alvos[i] - 1));

  for (i = 0; i < na; i++) {
    DiarioEntrada d = *e;
    long long q;
    if (diario_episodio(alvos[i], e->id, e->temporada, e->episodio, &q)) continue;   // ja viu
    d.origem = DIARIO_ORIG_MANUAL;
    d.flags = (unsigned short)((e->flags & ~(DIARIO_F_REVER | DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)) | DIARIO_F_JUNTOS);
    d.comPerfis = bits;
    d.nota10 = 0; d.tags = 0; d.seg = 0; d.dormiuSeg = 0;
    if (diario_adicionar(alvos[i], &d) < 0) continue;
    contapend_episodios_perfil(alvos[i], e->id, "series", &par, 1, 1);
    m.perfil[m.n++] = alvos[i];
  }
  if (m.n < 1) return;
  diario_definir_flags(perfil, e->id, e->temporada, e->episodio, e->quando, DIARIO_F_JUNTOS, 0);
  contapend_chutar();

  if (ni > 0) snprintf(m.titulo, sizeof m.titulo, "%s", trava_i(ids[0])->titulo);
  frase(&m, fr, sizeof fr);
  memset(&a, 0, sizeof a);
  a.icone = "aj_users";
  a.frase = fr;
  a.titulo = m.titulo;
  a.onde = "";
  a.tipo = ILHA_OK;
  char ep[32];
  trava_ep_texto(m.t, m.e, ep, sizeof ep);
  if (layout_tv_ativo()) {
    a.onde = i18n("Trava de série · Assistir Juntos");
    if (ni > 0) a.thumb = trava_i(ids[0])->poster;
  }
  a.linha = ep; a.abre = ILHAACAO_ABRE_TITULO; a.alvo = m.serie;
  a.desfazer = desfazer; a.ctx = &m; a.ctxN = sizeof m;
  ilhaacao_feita(&a);
}

void travajuntos_iniciar(void) { diario_ouvir(ouvinte, NULL); }
