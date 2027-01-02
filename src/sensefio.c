#include "sensefio.h"
#include "ajustes.h"
#include "anim.h"
#include "farolacha.h"
#include "idioma.h"
#include "layout.h"
#include "nv_tokens.h"
#include "tex_cache.h"
#include "text.h"
#define NV_ESCALA_TELA_ATIVA   // desenhado dentro da camada de quem chama (escala.h)
#include "escala.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define FY 196.0f           // o eixo dos filmes e da pessoa
#define FR 64.0f            // o arco sobre a pessoa
#define T_LINHA 1.15f
#define T_LUZ 0.80f
#define T_TROCA 0.38f

typedef struct { char k[200], arte[512], nome[160], sub[80]; const char *icone; } Peca;
static struct {
  int on, limpo, tem1;
  float t, luz, op, cx, vcx, d, vd, ent[3], chegou, tex, troca[3];
  Peca p[3], ant[3];
  char quem[96], frase[220], fato[3][96], quemA[96], fraseA[220]; const char *fic[3]; int nf;
} S;

static float lim(float v) { return anim_clamp(v, 0, 1); }
static float suave(float t) { t = lim(t); return t * t * (3.0f - 2.0f * t); }
int   sensefio_aceso(void) { return S.on; }
float sensefio_op(void) { return S.op; }
float sensefio_chegou(void) { return S.chegou; }
void  sensefio_apagar(void) { S.on = 0; }

static void por(int i, const Peca *n) {
  if (!strcmp(S.p[i].k, n->k)) return;
  S.ant[i] = S.p[i]; S.p[i] = *n; S.troca[i] = S.limpo ? 1.0f : 0.0f;
}
void sensefio_mostrar(const FarolFio *f, const char *frase, const CatItem *ci) {
  Peca n; const int novo = !S.on && S.op < 0.05f;
  if (!f || f->nEv < 1 || !ci) { S.on = 0; return; }
  if (novo) { S.t = 0; S.limpo = 1; } else S.luz = 0;
  if (ajustes_animacoes_reduzidas()) { S.t = 9; S.luz = 9; }
  S.on = 1; S.chegou = 0; S.tem1 = f->nEv > 1;
  for (int i = 0; i < 2; i++) {
    const FarolFioProva *e = &f->ev[f->nEv > 1 ? i : 0];
    memset(&n, 0, sizeof n); snprintf(n.k, sizeof n.k, "%s%d", i || S.tem1 ? e->imdb : "", i);
    snprintf(n.arte, sizeof n.arte, "%s", e->poster); snprintf(n.nome, sizeof n.nome, "%s", e->titulo);
    if (e->nota10 > 0) snprintf(n.sub, sizeof n.sub, i18n("Você deu nota %d"), e->nota10); else snprintf(n.sub, sizeof n.sub, "%s", i18n("Você assistiu"));
    por(i, &n);
  }
  memset(&n, 0, sizeof n); snprintf(n.k, sizeof n.k, "%s", f->quem); snprintf(n.arte, sizeof n.arte, "%s", f->foto);
  n.icone = f->liga == FFIO_PESSOA ? "aj_user-round" : f->liga == FFIO_TEMA ? "aj_tag" : "aj_heart"; por(2, &n);
  snprintf(S.quem, sizeof S.quem, "%s", f->quem); snprintf(S.frase, sizeof S.frase, "%s", frase && frase[0] ? frase : ci->titulo);
  { const size_t L = strlen(S.frase); if (L && S.frase[L - 1] == '.') S.frase[L - 1] = 0; }
  S.nf = 0; S.tex = 0;
  { const int min = strcmp(ci->tipo, "series") ? farolacha_minutos_meta(ci->meta) : 0;
    if (min > 0) { time_t t = time(NULL) + (time_t)min * 60; struct tm tm; char h[8]; localtime_r(&t, &tm); snprintf(h, sizeof h, "%02d:%02d", tm.tm_hour, tm.tm_min); snprintf(S.fato[S.nf], sizeof S.fato[0], i18n("Termina às %s"), h); S.fic[S.nf++] = "aj_clock"; } }
  if (ci->naLista) { snprintf(S.fato[S.nf], sizeof S.fato[0], "%s", i18n("Na sua lista")); S.fic[S.nf++] = "aj_bookmark"; }
}
void sensefio_passo(float dt) {
  const int red = ajustes_animacoes_reduzidas();
  S.op = red ? (float)S.on : anim_mola(S.op, (float)S.on, dt, S.on ? 9.0f : 14.0f);
  if (!S.on && S.op < 0.01f) { S.op = 0; S.limpo = 1; S.chegou = 0; return; }
  S.t += dt; S.luz += dt; S.tex = lim(S.tex + dt / 0.26f * (S.t > 0.60f));
  for (int i = 0; i < 3; i++) S.troca[i] = red ? 1.0f : lim(S.troca[i] + dt / T_TROCA);
  if (S.t >= T_LINHA && (S.t < T_LINHA + dt * 1.5f || (S.luz >= T_LUZ && S.luz < T_LUZ + dt * 1.5f)) && !red) S.chegou = 1.0f;
  else S.chegou = lim(S.chegou - dt / 0.9f);
}

static void cub(float *o, int *n, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, int q) {
  for (int i = 1; i <= q && *n < GFX_FIO_MAX; i++) {
    const float t = (float)i / (float)q, u = 1 - t, a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, d = t * t * t;
    o[*n * 2] = a * x0 + b * x1 + c * x2 + d * x3; o[*n * 2 + 1] = a * y0 + b * y1 + c * y2 + d * y3; ++*n;
  }
}
static int caminho(float *o, float cx, float d, int dois, float bx, float by) {
  int n = 1; const float a = cx - 2 * d, b = cx - d, cai = fminf(170.0f, (by - FY) * 0.55f);
  o[0] = dois ? a : b; o[1] = FY;
  if (dois) cub(o, &n, a, FY, a + d * 0.5f, FY + 74, b - d * 0.5f, FY - 74, b, FY, 30);
  cub(o, &n, b, FY, b + d * 0.32f, FY + 47, cx - FR, FY + 120, cx - FR, FY, 34);
  for (int i = 1; i <= 24; i++) { const float t = 3.14159265f * (1.0f + (float)i / 24.0f); o[n * 2] = cx + FR * cosf(t); o[n * 2 + 1] = FY + FR * sinf(t); n++; }
  cub(o, &n, cx + FR, FY, cx + FR, FY + cai, bx, by - cai, bx, by, 40);
  return n;
}
static void peca(int i, const Peca *p, float x, float k, float a) {
  if (a <= 0.004f || !p->k[0]) return;
  const float w = (i < 2 ? 112.0f : 108.0f) * k, h = (i < 2 ? 168.0f : 108.0f) * k; const GfxRect r = { x - w * 0.5f, FY - h * 0.5f, w, h }; const float raio = i < 2 ? 14.0f : w * 0.5f;
  GLuint t = p->arte[0] ? tex_obter_larg(p->arte, 224) : 0; const float asp = t ? tex_aspecto(p->arte) : 0;
  if (t && asp > 0) gfx_arte_cover(r, t, asp, raio, 0, a);
  else { gfx_cor(r, raio / r.h, GFX_TOK_RGB(NV_C_SENSE_SEM_FOTO), a); if (p->icone) { const float z = 48.0f * k; gfx_icone((GfxRect){ x - z * 0.5f, FY - z * 0.5f, z, z }, p->icone, 0.86f, 0.92f, 1.0f, a); } }
  if (i > 1) return;
  { TxtLinha l = txt_linha_corta_bruta(TXT_G20B, p->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 230), s = txt_linha_corta_bruta(TXT_G18M, p->sub, 215, 214, 211, 255, 230);
    txt_desenhar_alpha(l, x - (float)l.w * 0.5f, FY + 98.0f, a); txt_desenhar_alpha(s, x - (float)s.w * 0.5f, FY + 126.0f, a * 0.86f); }
}
void sensefio_desenhar(GfxRect alvo, float queda) {
  static float o[GFX_FIO_MAX * 2]; static const float EM[3] = { 0.0f, 0.24f, 0.50f };
  const float bx = alvo.x + alvo.w * 0.5f, by = alvo.y - 4.0f, dt = anim_dt_quadro > 0 ? anim_dt_quadro : 1.0f / 60.0f; const int red = ajustes_animacoes_reduzidas(), dir = bx > 1010.0f;
  if (S.op <= 0.004f || by < FY + 190.0f) return;
  const float acx = anim_clamp(bx, 546.0f, NV_TELA_W - 170.0f), ad = dir ? fminf(300.0f, (acx - 690.0f) * 0.5f) : fminf(300.0f, (acx - 186.0f) * 0.5f);
  if (S.limpo || red) { S.cx = acx; S.d = ad; S.vcx = S.vd = 0; for (int i = 0; i < 3; i++) S.ent[i] = 0; S.limpo = 0; }
  S.cx = anim_mola2(&S.vcx, S.cx, acx, dt, 11.5f); S.d = anim_mola2(&S.vd, S.d, ad, dt, 11.5f);
  // A cena de cima da lugar: um veu do topo ate a fileira.
  // Quase tudo e uma cor lisa (barata); so a barra de baixo e rampa. Na TCL o veu inteiro em
  // rampa, com a sombra dos cartazes, custava 20 quadros por segundo.
  { const float y0 = by - 40.0f, pos[2] = { 0, 1 }; const unsigned c[2] = { 0x07080BE6u, NV_C_SENSE_NOITE_00 }; const float og = gfx_opacidade_grupo;
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, y0 }, 0, GFX_TOK_RGB(NV_C_SENSE_NOITE), 0.902f * S.op);
    gfx_opacidade_grupo = og * S.op; gfx_degrade((GfxRect){ 0, y0, NV_TELA_W, queda }, 0, 0, 2, pos, c); gfx_opacidade_grupo = og; }
  const int n = caminho(o, S.cx, S.d, S.tem1, bx, by); const float p = suave(S.t / T_LINHA), q = suave(S.luz / T_LUZ); const int indo = p < 1.0f;
  gfx_sense_fio(o, n, 1.6f, 4.2f, p, indo ? p : q, indo ? 0.95f : q < 1.0f ? 0.95f * sinf(3.14159f * lim(q * 1.05f)) : 0.0f, S.op);
  for (int i = 0; i < 3; i++) {
    if (!i && !S.tem1) continue;
    S.ent[i] = red ? 1.0f : anim_mola(S.ent[i], p >= EM[i] ? 1.0f : 0.0f, dt, 13.0f);
    const float x = S.cx - (float)(2 - i) * S.d, a = S.op * S.ent[i], z = 0.8f + 0.2f * S.ent[i], tr = suave(S.troca[i]);
    if (tr < 1.0f) peca(i, &S.ant[i], x, z, a * (1.0f - lim(S.troca[i] * 1.9f)));
    peca(i, &S.p[i], x, z * (0.92f + 0.08f * tr), a * tr);
  }
  // Ao lado: quem liga, a conclusao e o que decide.
  { const float a = S.op * suave(S.tex), larg = dir ? 480.0f : 760.0f, x = (dir ? 120.0f : S.cx + FR + 62.0f) - (1.0f - suave(S.tex)) * 14.0f; float y = 112.0f;
    if (a > 0.004f) {
      TxtLinha l = txt_linha_corta_bruta(TXT_G21B, S.quem, 185, 198, 255, 255, larg); txt_desenhar_alpha(l, x, y, a); y += 32.0f;
      y += txt_bloco_corta_bruto(TXT_VOD_40B, S.frase, 243, 242, 239, x, y, larg, 48.0f, a, 2) + 14.0f;
      for (int i = 0; i < S.nf; i++) { gfx_icone((GfxRect){ x, y + 3, 22, 22 }, S.fic[i], 0.73f, 0.78f, 1.0f, a); l = txt_linha_corta_bruta(TXT_G21S, S.fato[i], 226, 225, 222, 255, larg - 40.0f); txt_desenhar_alpha(l, x + 35.0f, y, a); y += 37.0f; }
    } }
}
