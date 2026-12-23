// O FOCO NAS FOLHAS DOS AJUSTES: cada item acende e apaga no lugar.
//
// A folha (folhatv.h) desenha uma placa so, que corre de um item ao outro. Aqui a
// placa dela sai (tipo sem desenho; a rolagem continua a segui-lo) e entram duas
// marcas na cena montada, uma por fora e outra por dentro da rolagem, que desenham
// a placa de agora e as que ainda apagam. Chamar logo depois de montar a cena.
#ifndef NV_AJUSTES_FOLHA_FOCO_H
#define NV_AJUSTES_FOLHA_FOCO_H
#include "focovivo.h"
#include "folhatv.h"

enum { AFF_N = 8, AFF_SEM_PLACA = 64 };
typedef struct { GfxRect r; float raio, a; int ft, rola; } AffPlaca;
static struct { AffPlaca p[AFF_N]; int n, alvo, etapa, ger; float rolY; unsigned q; } aff;

static void affDesenhar(GfxRect o, int p, float a) {
  int i;
  if (p >> 1 != aff.ger) return;      // a cena que sai nao tem foco
  if (aff.q != anim_quadro_id) {
    float k = tfReduz() || anim_dt_quadro <= 0 ? 1 : 1 - expf(-(float)NV_MOTION_FOCUS_K * fminf(anim_dt_quadro, 0.1f));
    int m = 0, alvo = -1;
    aff.q = anim_quadro_id;
    for (i = 0; i < aff.n; i++) {
      AffPlaca b = aff.p[i];
      b.a += ((i == aff.alvo ? 1.0f : 0.0f) - b.a) * k;
      if (i != aff.alvo && b.a < 0.01f) continue;
      if (i == aff.alvo) { alvo = m; if (b.a > 0.996f) b.a = 1; }
      aff.p[m++] = b;
    }
    aff.n = m; aff.alvo = alvo;
  }
  for (i = 0; i < aff.n; i++) {
    AffPlaca b = aff.p[i];
    if (b.rola != (p & 1)) continue;
    b.r.x += o.x; b.r.y += o.y - (b.rola ? aff.rolY : 0);   // a placa ja vem na medida da cena
    tfFocoDesenhar(b.ft, b.r, b.raio, a * b.a);
  }
}
static void affPor(TfCena *c, int i, int dentro) {
  TfCmd m;
  if (c->n >= TF_CMD) return;
  memset(&m, 0, sizeof m);
  m.t = TFC_LIVRE; m.a = 1; m.s = -1; m.livre = affDesenhar; m.p = aff.ger * 2 + dentro;
  m.r = (GfxRect){ 0, dentro ? c->c[c->rola].r.y : 0, c->w, dentro ? fmaxf(c->rolH, 1) : 1 };
  memmove(&c->c[i + 1], &c->c[i], sizeof c->c[0] * (size_t)(c->n - i));
  c->c[i] = m; c->n++;
  if (c->rola >= i) c->rola++;
}
static void affMontada(Folha *f) {
  TfCena *c = tfCena(f);
  int i, etapa = f->id * 4096 + f->etapa * 2 + f->at;
  if (c->ft >= AFF_SEM_PLACA) return;
  if (etapa != aff.etapa || !f->fOn) { aff.etapa = etapa; aff.n = 0; aff.ger++; }
  aff.alvo = -1;
  if (c->ft) {
    int novo = !aff.n;
    for (i = 0; i < aff.n; i++) {
      const AffPlaca *b = &aff.p[i];
      if (b->ft == c->ft && b->rola == c->fRola && fabsf(b->r.x - c->f.x) + fabsf(b->r.y - c->f.y) + fabsf(b->r.w - c->f.w) + fabsf(b->r.h - c->f.h) < 1.5f) aff.alvo = i;
    }
    if (aff.alvo < 0) {
      if (aff.n == AFF_N) { memmove(&aff.p[0], &aff.p[1], sizeof aff.p[0] * (AFF_N - 1)); aff.n--; }   // tecla presa: a mais antiga ja quase apagou
      aff.p[aff.n] = (AffPlaca){ c->f, c->fr, novo ? 1.0f : 0.0f, c->ft, c->fRola };
      aff.alvo = aff.n++;
    }
    c->ft += AFF_SEM_PLACA;
  }
  if (c->rola >= 0) { aff.rolY = c->c[c->rola].r.y; affPor(c, c->rola + 1, 1); }
  affPor(c, 0, 0);
}
#endif
