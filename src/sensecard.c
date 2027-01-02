#include "sensecard.h"
#include "ajustes.h"
#include "anim.h"
#include "farolpeca.h"
#include "faroltexto.h"
#include "focovivo.h"
#include "idioma.h"
#include "layout.h"
#include "modal21.h"
#include "nv_tokens.h"
#include "ponteiro.h"
#include "salvos.h"
#include "tex_cache.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define VW 552.0f
#define VH 892.0f
#define VRAIO 28.0f
#define ARTE_FRAC 0.49f          // a arte do verso, sobre a altura
// O tempo da abertura, em s: o texto da frente sai, o card gira, o do verso entra.
#define T_SAI 0.07f
#define T_GIRA 0.42f
#define T_ENTRA 0.16f
#define T_FIM (T_SAI + T_GIRA + T_ENTRA - 0.05f)

static void cor(GfxRect r, float raioPx, unsigned c, float a) { gfx_cor(r, raioPx > 0 ? fminf(raioPx / r.h, 0.5f) : 0.0f, GFX_TOK_RGB(c), GFX_TOK_A(c) * a); }
static float limpo(float v) { return anim_clamp(v, 0, 1); }

void sensecard_marca(GfxRect r, float alpha) { gfx_sense_marca(r, 0, 0, 0, alpha); }
void sensecard_contorno(GfxRect r, float raio, float alpha) { gfx_sense_aro(r, raio * r.h, 1.5f, alpha); }

// A arte larga em cover. Sem ela, um painel frio com a luz do Sense no alto.
static int arteDe(const char *u, float larg, GLuint *t, float *asp) {
  *t = u && u[0] ? tex_obter_larg(u, larg) : 0;
  *asp = *t ? tex_aspecto(u) : 0;
  return *t != 0 && *asp > 0;
}
// Desenha o logo com a base em `base`, na caixa pedida. 0 = ainda sem logo.
static int logoBase(const char *u, float x, float base, float lw, float lh, float a) {
  GLuint t = u[0] ? tex_obter_logo_larg(u, lw) : 0; const float la = t ? tex_aspecto(u) : 0;
  if (la <= 0) return 0;
  float w = lw, h = w / la; if (h > lh) { h = lh; w = h * la; }
  const GfxRect r = { x, base - h, w, h };
  if (tex_marca_escura(u) == 1) { gfx_tex_aspect_atual = 0; gfx_rect(r, t, GFX_MARCA, 0, 0, 0, 0, 1, 1, 1, a); } else gfx_logo(r, t, a);
  return 1;
}
static void selo(float x, float y, float k, float a) {
  TxtLinha l = txt_linha_corta_bruta(k > 0.85f ? TXT_G18M : TXT_MINI, FT_NOME, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 160);
  const float h = 36.0f * k, m = 20.0f * k;
  GfxRect p = { x, y, 10.0f * k + m + 8.0f * k + (float)l.w + 14.0f * k, h };
  cor(p, h * 0.5f, NV_C_GLASS_ISLAND, a);
  gfx_sense_aro(p, h * 0.5f, 1.0f, 0.6f * a);
  sensecard_marca((GfxRect){ x + 10.0f * k, y + (h - m) * 0.5f, m, m }, a);
  txt_desenhar_alpha(l, x + 18.0f * k + m, y + (h - (float)l.h) * 0.5f, a);
}
// O maior corpo que cabe na largura e na altura dadas.
static TxtLinha fatoLinha(const char *s, float larg, float alt) {
  static const TxtEstilo E[] = { TXT_G52B, TXT_LOG_N44, TXT_V2_INSP, TXT_LOG_T34, TXT_G28B, TXT_G23B };
  TxtLinha l = { 0 };
  for (int i = 0; i < 6; i++) {
    l = txt_linha_corta_bruta(E[i], s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 2000);
    if ((float)l.w <= larg && (float)l.h <= alt) return l;
  }
  return txt_linha_corta_bruta(TXT_G23B, s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg);
}
static void capas(const SenseCardFil *f, GfxRect r, float s, float a) {
  if (!f) return;
  const float vao = 5.0f * s, w = (r.w - 2 * vao) / 3.0f, h = fminf(w * 1.5f, r.h);
  for (int i = 0; i < 3; i++) {
    GfxRect q = { r.x + (float)i * (w + vao), r.y + (r.h - h) * 0.5f + (i == 1 ? -8.0f : 8.0f) * s, w, h };
    GLuint t; float asp;
    if (arteDe(f->capa[i], w, &t, &asp)) gfx_arte_cover(q, t, asp, 12.0f * s, 0, a); else cor(q, 12.0f * s, NV_C_GLASS_CHIP, a);
  }
}

// O icone que diz o tipo do card, a esquerda do fato.
static const char *icone(const FarolDica *d) {
  switch (d->tipo) {
    case FC_DICA_PAROU: return "aj_pause";
    case FC_DICA_FALTA: return "aj_flag";
    case FC_DICA_TEMPORADA: return "aj_clapperboard";
    case FC_DICA_SALVO: return "aj_bookmark";
    case FC_DICA_CURTO: return "aj_timer";
    case FC_DICA_PERGUNTAS: return "aj_circle-help";
    case FD_TIPO_HOME: return "aj_rows-3";
    case FD_TIPO_SEMANA: return "aj_calendar";
    case FD_TIPO_NOITE: return "aj_moon";
    default: return "aj_sparkles";
  }
}
static void barra(GfxRect r, float p, float a) {
  static const float pos[2] = { 0, 1 }; static const unsigned c[2] = { 0xDCEBFFFFu, 0x8F9FEEFFu };
  cor(r, r.h * 0.5f, NV_C_SENSE_BRANCO_24, a);
  if (p <= 0.004f) return;
  { const float og = gfx_opacidade_grupo; gfx_opacidade_grupo = og * a;
    gfx_degrade((GfxRect){ r.x, r.y, fmaxf(r.w * p, r.h), r.h }, r.h * 0.5f, 1, 2, pos, c); gfx_opacidade_grupo = og; }
  { const float k = r.h * 1.9f; cor((GfxRect){ r.x + r.w * p - k * 0.5f, r.y + (r.h - k) * 0.5f, k, k }, k * 0.5f, NV_C_GLASS_FG, a); }
}
static float textoEm(TxtEstilo e, const char *s, float x, float cy, int dir, float larg, float a) {
  TxtLinha l = txt_linha_corta_bruta(e, s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg);
  txt_desenhar_alpha(l, dir ? x - (float)l.w : x, cy - (float)l.h * 0.5f, a);
  return (float)l.w;
}
static void relogioTexto(char *b, size_t n, int seg) {
  if (seg >= 3600) snprintf(b, n, "%d:%02d:%02d", seg / 3600, seg / 60 % 60, seg % 60); else snprintf(b, n, "%d:%02d", seg / 60, seg % 60);
}
static void horaTexto(char *b, size_t n, int somaMin) {
  time_t t = time(NULL) + (time_t)somaMin * 60; struct tm tm; localtime_r(&t, &tm); snprintf(b, n, "%02d:%02d", tm.tm_hour, tm.tm_min);
}
// UM DESENHO DO FATO, na base do card aberto: onde o episodio parou, os que faltam, da
// temporada vista para a nova, ou a noite ate a meia-noite. `p` 0..1 = ele se enchendo.
static void desenhoFato(const FarolDica *d, GfxRect r, float s, float p, float a) {
  char b[64], c[32]; const float x = r.x, dir = r.x + r.w, cy = r.y + r.h - 21.0f * s, by = r.y + 4.0f * s, bh = 9.0f * s;
  const TxtEstilo e = s > 0.86f ? TXT_G20M : TXT_G18M;
  if (d->tipo == FC_DICA_PAROU && d->durSeg > 60) {
    barra((GfxRect){ x, by, r.w, bh }, limpo((float)d->posSeg / (float)d->durSeg) * p, a);
    relogioTexto(b, sizeof b, d->posSeg); textoEm(e, b, x, cy, 0, 300, 0.85f * a);
    snprintf(b, sizeof b, i18n("%d min restantes"), (d->durSeg - d->posSeg + 59) / 60); textoEm(e, b, dir, cy, 1, 400, a);
  } else if (d->total > 0) {
    const int n = d->total > 14 ? 14 : d->total, pula = d->total - n; const float vao = 8.0f * s, w = (r.w - vao * (float)(n - 1)) / (float)n, h = fminf(r.h, 54.0f * s);
    for (int i = 0; i < n; i++) {
      const int ep = i + 1 + pula, vi = ep <= d->vistos; const float k = limpo(p * (float)(n + 3) - (float)i) ; GfxRect q = { x + (float)i * (w + vao), r.y + r.h - h - 2, w, h };
      cor(q, 12.0f * s, vi ? NV_C_SENSE_BRANCO_12 : NV_C_SENSE_EPISODIO, a * k);
      if (vi) { const float z = 20.0f * s; gfx_icone((GfxRect){ q.x + (w - z) * 0.5f, q.y + (h - z) * 0.5f, z, z }, "aj_check", 0.95f, 0.95f, 0.94f, 0.62f * a * k); }
      else { gfx_sense_aro(q, 12.0f * s, 1.5f, a * k); snprintf(b, sizeof b, "%d", ep); TxtLinha l = txt_linha_corta_bruta(s > 0.86f ? TXT_G21B : TXT_G20B, b, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w); txt_desenhar_alpha(l, q.x + (w - (float)l.w) * 0.5f, q.y + (h - (float)l.h) * 0.5f, a * k); }
    }
  } else if (d->tipo == FC_DICA_TEMPORADA && d->alvoTemporada > 1) {
    const float h = fminf(r.h, 54.0f * s), y = r.y + r.h - h - 2, w1 = r.w * 0.30f, vao = 62.0f * s; GfxRect g = { x + w1 + vao, y, (r.w - w1 - vao) * (0.35f + 0.65f * p), h };
    static const float pos[2] = { 0, 1 }; static const unsigned cg[2] = { 0xDCEBFFFFu, 0x8F9FEEFFu };
    cor((GfxRect){ x, y, w1, h }, 14.0f * s, NV_C_SENSE_BRANCO_12, a);
    gfx_icone((GfxRect){ x + 18 * s, y + (h - 20 * s) * 0.5f, 20 * s, 20 * s }, "aj_check", 0.95f, 0.95f, 0.94f, 0.7f * a);
    snprintf(b, sizeof b, i18n("Temporada %d"), d->alvoTemporada - 1); textoEm(e, b, x + 48 * s, y + h * 0.5f, 0, w1 - 58 * s, 0.85f * a);
    gfx_icone((GfxRect){ x + w1 + (vao - 24 * s) * 0.5f, y + (h - 24 * s) * 0.5f, 24 * s, 24 * s }, "aj_arrow-right", 0.95f, 0.95f, 0.94f, 0.8f * a);
    { const float og = gfx_opacidade_grupo; gfx_opacidade_grupo = og * a; gfx_degrade(g, 14.0f * s, 1, 2, pos, cg); gfx_opacidade_grupo = og; }
    snprintf(b, sizeof b, i18n("T%d E%d"), d->alvoTemporada, d->alvoEpisodio);
    { TxtLinha l = txt_linha_corta_bruta(TXT_G21B, b, 17, 19, 27, 255, 300); txt_desenhar_alpha(l, g.x + 22 * s, y + (h - (float)l.h) * 0.5f, a * p); }
  } else if (d->minutos > 0) {     // agora, a hora em que acaba, e a meia-noite
    time_t t = time(NULL); struct tm tm; localtime_r(&t, &tm);
    const int agora = tm.tm_hour * 60 + tm.tm_min, meia = 1440 - agora, span = meia > d->minutos + 20 && meia < 360 ? meia : d->minutos + d->minutos / 3; const float f = (float)d->minutos / (float)span * p;
    barra((GfxRect){ x, by, r.w, bh }, f, a);
    horaTexto(b, sizeof b, 0); textoEm(e, b, x, cy, 0, 200, 0.85f * a);
    horaTexto(c, sizeof c, d->minutos); { TxtLinha l = txt_linha_corta_bruta(s > 0.86f ? TXT_G20B : TXT_G18M, c, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 200); txt_desenhar_alpha(l, anim_clamp(x + r.w * f - (float)l.w * 0.5f, x + 90 * s, dir - (float)l.w), cy - (float)l.h * 0.5f, a * p); }
    if (span == meia && meia - d->minutos > 45) textoEm(e, "00:00", dir, cy, 1, 200, 0.85f * a);
  }
}

// O CARD QUE ABRE UMA PAGINA DO SENSE e a miniatura dela, feita das cenas da propria fileira.
// Este ou aquele: duas cenas e a costura de luz, que corre ate o meio enquanto o card abre.
static void cenaEm(const char *u, GfxRect r, float raio, float a) {
  GLuint t; float p; if (a <= 0.004f || r.w < 2.0f) return;
  if (arteDe(u, fmaxf(r.w, r.h * 1.78f), &t, &p)) gfx_arte_cover(r, t, p, raio, 0, a); else cor(r, raio, NV_C_GLASS_CHIP, a);
}
static int miniatura(const FarolDica *d, const SenseCardFil *f, GfxRect r, float raioPx, float abre, float a) {
  const float k = r.h / 404.0f, e = limpo(abre), en = 1.0f - (1.0f - e) * (1.0f - e);
  if (!f || !f->cena[0][0]) return 0;
  if (d->tipo < FD_TIPO_HOME) {
    GLuint ta, tb; float pa, pb; const int j = f->cena[1][0] ? 1 : 0;
    if (!arteDe(f->cena[0], fmaxf(r.h * 2.1f, 480.0f), &ta, &pa) || !arteDe(f->cena[j], fmaxf(r.h * 2.1f, 480.0f), &tb, &pb)) return 0;
    const float x = r.w * anim_mistura(0.52f, 0.60f, en), inc = 30.0f * k;
    gfx_sense_costura_em(r, raioPx, ta, pa, tb, pb, x, inc, 0, 0, 0.45f, 1, a);
    { const float z = anim_mistura(46.0f, 68.0f, en) * k, m = z * 0.56f, cx = r.x + x, cy = r.y + r.h * anim_mistura(0.36f, 0.42f, en), sx = inc * (1.0f - 2.0f * (cy - r.y) / r.h);
      cor((GfxRect){ cx + sx - z * 0.5f, cy - z * 0.5f, z, z }, z, NV_C_SENSE_SELO, a); gfx_anel((GfxRect){ cx + sx - z * 0.5f, cy - z * 0.5f, z, z }, 0.5f, 1.5f, GFX_TOK_RGB(NV_C_SENSE_GELO), 0.8f * a);
      gfx_sense_marca((GfxRect){ cx + sx - m * 0.5f, cy - m * 0.5f, m, m }, en, 0, 0, a); }
    return 1;
  }
  { const float pos[2] = { 0, 1 }; const unsigned c[2] = { 0x23283AFFu, 0x0E1017FFu }; const float og = gfx_opacidade_grupo; gfx_opacidade_grupo = og * a; gfx_degrade(r, raioPx, 0, 2, pos, c); gfx_opacidade_grupo = og; }
  { GfxRecorteAnt rec = gfx_recorte_dentro(r.x + 2, r.y + 2, r.w - 4, r.h - 4);
    // Fechado, so a primeira parte da pagina; aberto, ela inteira a direita do texto.
    const float mg = 16.0f * k, X = r.x + anim_mistura(mg, r.w * (d->tipo == FD_TIPO_NOITE ? 0.40f : 0.30f), en), L = r.x + r.w - mg - X, H = d->tipo == FD_TIPO_SEMANA ? r.h * 0.60f - mg : r.h - mg * 2.0f, ra = 14.0f * k; int nc = 0;
    while (nc < SC_CENAS && f->cena[nc][0]) nc++;
    if (d->tipo == FD_TIPO_SEMANA) {          // sete noites, a de hoje aberta
      const float vao = 8.0f * k, larga = L * 0.36f, w = (L - larga - vao * 6.0f) / 6.0f; float x = X;
      for (int i = 0; i < 7; i++) { const int hoje = i == 6; const float ww = hoje ? larga : w, q = e < 0.02f ? 1.0f : limpo(en * 9.0f - (float)i), sobe = (1.0f - q) * 36.0f * k; cenaEm(f->cena[i % nc], (GfxRect){ x, r.y + mg + sobe, ww, H }, ra, a * (0.35f + 0.65f * q) * (hoje ? 1.0f : 0.72f)); if (hoje) gfx_sense_aro((GfxRect){ x, r.y + mg + sobe, ww, H }, ra, 1.5f, a * en); x += ww + vao; }
    } else if (d->tipo == FD_TIPO_NOITE) {    // blocos na largura do tempo
      static const float P[3] = { 0.20f, 0.30f, 0.50f }; const float vao = 9.0f * k; float x = X;
      for (int i = 0; i < 3; i++) { const float w = (L - vao * 2.0f) * P[i]; const GfxRect g = { x, r.y + mg, w, H }; cenaEm(f->cena[i % nc], g, ra, a * (i == 1 ? 1.0f : 0.72f)); if (i == 1) gfx_sense_aro(g, ra, 1.5f, a * en); x += w + vao; }
    } else {                                  // a Home em fileiras: a que sobe troca de lugar e se acende
      const float vao = 12.0f * k, h = (H - vao * 2.0f) / 3.0f, w = h * 1.78f, dir = r.x + r.w - mg, troca = (1.0f - en) * (h + vao);
      for (int l = 2; l >= 0; l--) { const float y = r.y + mg + (float)l * (h + vao) + (l == 0 ? troca : l == 1 ? -troca : 0);
        for (int i = 0; i < 5; i++) { const GfxRect g = { dir - w - (float)i * (w + vao), y, w, h }; if (g.x + g.w < r.x + 4.0f) break;
          cenaEm(f->cena[(i + l * 3) % nc], g, ra, a * (l == 0 ? 1.0f : 0.60f)); if (l == 0) gfx_sense_aro(g, ra, 1.5f, a * en); } }
    }
    gfx_recorte_voltar(rec); }
  { static const float px[3] = { 0, 0.30f, 0.60f }, py[3] = { 0.34f, 0.66f, 1.0f }; const unsigned cx[3] = { 0x0A0C12F0u, 0x0A0C12A0u, 0x0A0C1200u }, cy[3] = { 0x0A0C1200u, 0x0A0C128Cu, 0x0A0C12E6u }; const float og = gfx_opacidade_grupo;
    gfx_opacidade_grupo = og * a * en; gfx_degrade(r, raioPx, 1, 3, px, cx); gfx_opacidade_grupo = og * a; gfx_degrade(r, raioPx, 0, 3, py, cy); gfx_opacidade_grupo = og; }
  return 1;
}

// O RESUMO: selo, logo, o fato com o icone do tipo e uma linha de apoio.
static void resumo(const FarolDica *d, const SenseCardFil *f, GfxRect r, float s, float a) {
  static FarolDica du;   // as tres perguntas viraram o Este ou aquele
  if (d->tipo == FC_DICA_PERGUNTAS && f && f->cena[0][0]) { du = *d; snprintf(du.fato, sizeof du.fato, "%s", i18n("Este ou aquele?")); snprintf(du.apoio, sizeof du.apoio, "%s", i18n("Quatro escolhas, um filme")); d = &du; }
  const float pad = 21.0f * s, larg = r.w - pad * 2; const int semTitulo = !d->alvo[0]; float y = r.y + r.h - 25.0f * s;
  const TxtEstilo ea = s > 0.92f ? TXT_ILHA_SEG : TXT_MINI; const char *apoio = d->fato[0] ? d->apoio : d->l2;
  if (apoio[0]) { TxtLinha l = txt_linha_corta_bruta(ea, apoio, 226, 225, 222, 255, larg); y -= (float)l.h; txt_desenhar_alpha(l, r.x + pad, y, 0.92f * a); y -= 7.0f * s; }
  if (d->fato[0]) {
    const float z = 27.0f * s; TxtLinha l = fatoLinha(d->fato, larg - z - 11.0f * s, 56.0f * s); y -= (float)l.h;
    gfx_icone((GfxRect){ r.x + pad, y + ((float)l.h - z) * 0.5f, z, z }, icone(d), 0.77f, 0.82f, 1.0f, a); txt_desenhar_alpha(l, r.x + pad + z + 11.0f * s, y, a);
  } else if (d->l1[0]) {                // modelo sem versao curta: a frase inteira
    const TxtEstilo e1 = s > 0.92f ? TXT_G23B : TXT_G20B; const float ld = s > 0.92f ? 29.0f : 25.0f, h = txt_bloco_corta_bruto(e1, d->l1, 0, 0, 0, 0, 0, larg, ld, 0.0f, 4);
    y -= h; txt_bloco_corta_bruto(e1, d->l1, 243, 242, 239, r.x + pad, y, larg, ld, a, 4);
  }
  y -= 12.0f * s;
  if (semTitulo) { if (!f || !f->cena[0][0]) capas(f, (GfxRect){ r.x + pad, r.y + 60.0f * s, larg, fmaxf(y - r.y - 72.0f * s, 40.0f) }, s, a); }
  else if (y - 40.0f * s > r.y + 50.0f * s && !logoBase(d->alvoLogo, r.x + pad, y, fminf(150.0f * s, larg), 40.0f * s, a) && d->alvoTitulo[0]) {
    TxtLinha l = txt_linha_corta_bruta(s > 0.92f ? TXT_G20B : TXT_ILHA_SEG, d->alvoTitulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg); txt_desenhar_alpha(l, r.x + pad, y - (float)l.h, a);
  }
}
static int temDesenho(const FarolDica *d) { return (d->tipo == FC_DICA_PAROU && d->durSeg > 60) || d->total > 0 || (d->tipo == FC_DICA_TEMPORADA && d->alvoTemporada > 1) || d->minutos > 0; }
static float segura;
// ABERTO, medido no card de 404 de altura. `q` 0..1 = o texto chegando (sobe 10 px).
static void aberto(const FarolDica *d, const SenseCardFil *f, GfxRect r, float q, float a) {
  const float s = anim_clamp(r.h / 404.0f, 0.55f, 1.4f), x = r.x + 32.0f * s, larg = r.w - 64.0f * s, sobe = (1.0f - q) * 10.0f, tx = x + 106.0f * s;
  const int semTitulo = !d->alvo[0]; const TxtEstilo ef = s > 0.86f ? TXT_G26B : s > 0.68f ? TXT_G23B : TXT_G20B;
  char topo[64] = "", b[220]; float cyB = r.y + r.h - (temDesenho(d) ? 150.0f : 92.0f) * s, y;
  if (d->tipo == FC_DICA_FALTA && d->alvoTemporada > 0) snprintf(topo, sizeof topo, i18n("Temporada %d"), d->alvoTemporada);
  else if (d->tipo == FC_DICA_PAROU) snprintf(topo, sizeof topo, "%s", d->fato);
  else if (d->minutos >= 60) snprintf(topo, sizeof topo, "%d h %02d", d->minutos / 60, d->minutos % 60);
  else if (d->minutos > 0) snprintf(topo, sizeof topo, i18n("%d min"), d->minutos);
  if (topo[0]) { TxtLinha l = txt_linha_corta_bruta(s > 0.86f ? TXT_G20M : TXT_G18M, topo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 260); const float h = 38.0f * s, w = (float)l.w + 32.0f * s; GfxRect p = { r.x + r.w - 24.0f * s - w, r.y + 20.0f * s, w, h };
    cor(p, h * 0.5f, NV_C_GLASS_ISLAND, a * q); txt_desenhar_alpha(l, p.x + 16.0f * s, p.y + (h - (float)l.h) * 0.5f, a * q); }
  { const float k = 84.0f * s; GfxRect c = { x, cyB - k * 0.5f, k, k }; cor(c, k * 0.5f, NV_C_GLASS_FG, a * q); const float z = 34.0f * s;
    gfx_icone((GfxRect){ c.x + (k - z) * 0.5f + (d->tocavel ? 2.0f * s : 0), c.y + (k - z) * 0.5f, z, z }, semTitulo ? "aj_arrow-right" : d->tocavel ? "aj_play" : "aj_info", 0.05f, 0.055f, 0.07f, a * q);
    if (segura > 0.0f) { const float g = 9.0f * s; gfx_arco((GfxRect){ c.x - g, c.y - g, k + g * 2, k + g * 2 }, 5.0f * s, 0.0f, segura, GFX_TOK_RGB(NV_C_SENSE_GELO), a * q); } }
  if (d->tipo == FC_DICA_PERGUNTAS) snprintf(b, sizeof b, "%s", i18n("Quatro escolhas, um filme"));
  else if (d->tipo >= FD_TIPO_HOME) snprintf(b, sizeof b, "%s", d->l2[0] ? d->l2 : d->apoio);
  else if (d->tipo == FC_DICA_CURTO && d->minutos > 0) { char h[8]; horaTexto(h, sizeof h, d->minutos); snprintf(b, sizeof b, i18n("Comece agora e termina às %s"), h); }
  else if (d->tipo == FC_DICA_PAROU && d->apoio[0]) snprintf(b, sizeof b, "%s", d->apoio);
  else if (d->fato[0]) snprintf(b, sizeof b, "%s %s", d->fato, d->apoio);
  else snprintf(b, sizeof b, "%s", d->l1);
  { TxtLinha l = txt_linha_corta_bruta(ef, b, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg - 106.0f * s); y = cyB + 6.0f * s; txt_desenhar_alpha(l, tx, y + sobe, a * q); }
  if (semTitulo) { TxtLinha l = txt_linha_corta_bruta(s > 0.86f ? TXT_V2_INSP : TXT_G28B, d->tipo >= FD_TIPO_HOME ? d->l1 : i18n("Este ou aquele?"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg - 106.0f * s); txt_desenhar_alpha(l, tx, y - (float)l.h - 4.0f * s + sobe, a * q); }
  else if (!logoBase(d->alvoLogo, tx, y - 10.0f * s + sobe, 300.0f * s, 62.0f * s, a * q) && d->alvoTitulo[0]) { TxtLinha l = txt_linha_corta_bruta(s > 0.86f ? TXT_V2_INSP : TXT_G28B, d->alvoTitulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg - 106.0f * s); txt_desenhar_alpha(l, tx, y - (float)l.h - 6.0f * s + sobe, a * q); }
  if (semTitulo && (!f || !f->cena[0][0])) capas(f, (GfxRect){ r.x + r.w - 300.0f * s, r.y + 34.0f * s, 268.0f * s, 150.0f * s }, s, a * q);
  desenhoFato(d, (GfxRect){ x, r.y + r.h - 32.0f * s - 54.0f * s, larg, 54.0f * s }, s, q * q * (3.0f - 2.0f * q), a * limpo(q * 1.4f));
}

void sensecard_segurando(float p) { segura = p; }
float sensecard_largura(float w, float h) { return fmaxf(w, fminf(h * 1.98f, 1080.0f)); }

// `texto` 0..1: some antes do giro. O corte da arte e um so do resumo ao aberto: a janela se
// alarga sobre a mesma foto. O texto do resumo sai cedo e o do aberto chega por ultimo.
static void frente(const FarolDica *d, const SenseCardFil *f, GfxRect r, float raioPx, float foco, float abre, float a, float texto) {
  const float raioN = fminf(raioPx / r.h, 0.5f), ta = a * texto, sai = 1.0f - limpo(abre / 0.22f), ent = limpo((abre - 0.72f) / 0.27f);
  GLuint t; float asp;
  if (d->alvo[0] && (arteDe(d->alvoFundo, fmaxf(sensecard_largura(r.w, r.h), 480.0f), &t, &asp) || arteDe(d->alvoPoster, r.w, &t, &asp))) {
    const float pos[3] = { 0.30f, 0.66f, 1.0f }; const unsigned c[3] = { 0x08090D00u, 0x08090DB8u, 0x08090DEBu };
    if (gfx_home_estilo >= 2) { gfx_cristal(r, t, asp, raioN, foco, 0.44f, 0.0f, 0.30f, 0.0f, a); gfx_degrade(r, raioPx, 0, 3, pos, c); }
    else gfx_arte_cover_veu(r, t, asp, raioPx, a, 0.0f, r.h, 3, pos, c);
  } else if (d->alvo[0] || !miniatura(d, f, r, raioPx, abre, a)) {
    const float pos[2] = { 0, 1 }; const unsigned c[2] = { 0x2C3040FFu, 0x12131AFFu };
    gfx_degrade(r, raioPx, 0, 2, pos, c);
  }
  if (ta > 0.004f) {
    const float s = anim_clamp(r.w > r.h * 1.15f && abre < 0.01f ? r.h / 300.0f : r.h / 360.0f, 0.62f, 1.35f);
    if (sai > 0.004f) resumo(d, f, r, s, ta * sai);
    if (ent > 0.004f) aberto(d, f, r, ent, ta);
    selo(r.x + 15.0f * s, r.y + 15.0f * s, anim_clamp(s, 0.78f, 1.0f), ta);
  }
  gfx_sense_aro(r, raioPx, 1.5f + foco, (0.62f + 0.38f * foco) * a);
}

void sensecard_frente(const FarolDica *d, const SenseCardFil *f, GfxRect r, float raio, float foco, float abre, float alpha) {
  if (!d || !d->ativa || alpha <= 0.004f || r.w < 40.0f || r.h < 40.0f) return;
  if (foco > 0.01f) gfx_vidro_elevacao(r, foco, alpha);
  frente(d, f, r, raio * r.h, foco, abre, alpha, 1.0f);
}

// ------------------------------------------------------------------ verso --
typedef struct { SenseCardAcao acao; const char *icone; char rotulo[96]; GfxRect r; } Item;
static struct {
  int aberta, fechando, linha, col, nLin[2], armado;
  float t, raio, abre;
  GfxRect origem, destino;
  FarolDica d; SenseCardFil f;
  Item it[2][4];
  SenseCardAcao depois, pedido;
  Uint32 ult, parou;
  Uint32 giroDe, giroPior; int giroN;   // o giro medido, para o log
  int copias; unsigned gerSnap;       // a copia parada (gfx_piso)
} S;

int sensecard_aberta(void) { return S.aberta; }
static void largar(void) { S.aberta = 0; S.copias = 0; gfx_piso_liberar(); }
void sensecard_fechar(void) { if (S.aberta) largar(); S.depois = SC_NADA; }
SenseCardAcao sensecard_pediu(char *chave, size_t cap) {
  const SenseCardAcao p = S.pedido;
  S.pedido = SC_NADA;
  if (p && chave && cap) snprintf(chave, cap, "%s", S.f.chave);
  return p;
}

static void por(int l, SenseCardAcao a, const char *icone, const char *rot) {
  Item *i = &S.it[l][S.nLin[l]++];
  i->acao = a; i->icone = icone; snprintf(i->rotulo, sizeof i->rotulo, "%s", rot);
}
static int salvo(void) { return S.d.alvo[0] && salvos_tem(S.d.alvo); }

void sensecard_abrir(const FarolDica *d, const SenseCardFil *f, GfxRect origem, float raio) {
  char b[96];
  if (S.aberta || !d || !d->ativa || !f || origem.w < 40.0f || origem.h < 40.0f) return;
  memset(&S, 0, sizeof S);
  const float u = gfx_escala();   // a Home chama na camada dela; o verso desenha em px reais
  S.d = *d; S.f = *f; S.abre = origem.w >= sensecard_largura(0, origem.h) * 0.96f;
  S.raio = raio * origem.h * u;
  S.origem = (GfxRect){ origem.x * u, origem.y * u, origem.w * u, origem.h * u };
  S.destino = (GfxRect){ anim_clamp(S.origem.x, 48.0f, NV_TELA_W - VW - 48.0f), (NV_TELA_H - VH) * 0.5f + 46.0f, VW, VH };
  S.aberta = 1; S.ult = SDL_GetTicks();
  if (!d->alvo[0]) por(0, SC_PRINCIPAL, "aj_sparkles", i18n(FT_ACHAR_O_QUE_VER));
  else {
    if (d->tocavel && !strcmp(d->alvoTipo, "series")) {
      char ep[32]; snprintf(ep, sizeof ep, i18n("T%d E%d"), d->alvoTemporada, d->alvoEpisodio);
      snprintf(b, sizeof b, "%s %s", i18n(d->tipo == FC_DICA_PAROU ? "Retomar" : "Reproduzir"), ep);
    } else snprintf(b, sizeof b, "%s", d->acao == FP_ACAO_COMPARAR ? faroldica_rotulo_acao(d->acao) : i18n(d->tocavel ? "Reproduzir" : "Abrir"));
    por(0, SC_PRINCIPAL, d->tocavel ? "aj_play" : "aj_info", b);
    if (d->tocavel) por(0, SC_DETALHES, "aj_info", i18n("Detalhes"));
    por(0, SC_SALVAR, "aj_plus", i18n("Salvar"));
  }
  por(1, SC_TROCAR, "aj_refresh-cw", i18n("Trocar títulos"));
  por(1, SC_ESTILO, "aj_rows-3", i18n("Estilo da fileira"));
  por(1, SC_HOJE_NAO, "aj_calendar-x", i18n("Hoje não"));
  por(1, SC_OCULTAR, "aj_eye-off", i18n("Ocultar fileira"));
  printf("[sense] card aberto tipo=%d tocavel=%d motivos=%d\n", d->tipo, d->tocavel, f->nMot); fflush(stdout);
}

static void executar(void) {
  const SenseCardAcao a = S.it[S.linha][S.col].acao;
  if (a == SC_SALVAR) { S.pedido = a; return; }                                  // fica aberto
  if (a == SC_PRINCIPAL || a == SC_DETALHES) { S.pedido = a; largar(); return; }   // o titulo entra por cima
  S.depois = a; S.fechando = 1;                                                  // volta para o lugar, e entao age
}
static void focarP(int l, int c) { if (l >= 0 && l < 2 && c >= 0 && c < S.nLin[l]) { S.linha = l; S.col = c; } }
static void ativarP(int l, int c) { focarP(l, c); if (!S.fechando) executar(); }

void sensecard_evento(const SDL_Event *e) {
  if (!S.aberta || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return;
  const int k = e->key.keysym.sym;
  const int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
  const int volta = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || e->key.keysym.scancode == NV_SCANCODE_BACK;
  // O OK vale ao soltar, e so se desceu aqui: o que abriu o card nao aperta o botao dele.
  if (ok) {
    if (e->type == SDL_KEYDOWN) { if (!e->key.repeat) S.armado = !S.fechando && S.t > T_SAI + T_GIRA * 0.6f; }
    else if (S.armado) { S.armado = 0; if (!S.fechando) executar(); }
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  if (volta) { if (!e->key.repeat) { S.fechando = 1; S.armado = 0; } return; }
  if (S.fechando) return;
  S.armado = 0;
  if (k == SDLK_LEFT && S.col > 0) S.col--;
  else if (k == SDLK_RIGHT && S.col < S.nLin[S.linha] - 1) S.col++;
  else if (k == SDLK_DOWN && !S.linha) { S.linha = 1; S.col = S.nLin[0] < 2 ? 0 : S.col ? S.col + 1 : 0; }
  else if (k == SDLK_UP && S.linha) { S.linha = 0; S.col = S.col > 1 ? S.col - 1 : 0; if (S.col >= S.nLin[0]) S.col = S.nLin[0] - 1; }
}

static void botao(Item *i, GfxRect r, int l, int c, int largo, float a) {
  const float f = modal21_foco(&S, l * 8 + c, S.linha == l && S.col == c), tk = modal21_tinta(f), q = anim_mistura(0.95f, 0.05f, tk);
  const float k = 1.0f + 0.05f * f * (largo ? 0.4f : 1.0f);
  const char *ic = i->acao == SC_SALVAR && salvo() ? "aj_check" : i->icone;
  GfxRect p = { r.x - r.w * (k - 1) * 0.5f, r.y - r.h * (k - 1) * 0.5f, r.w * k, r.h * k };
  i->r = r;
  if (f < 0.998f) cor(p, 40, largo ? NV_C_SENSE_BRANCO_17 : NV_C_GLASS_CHIP, a * (1.0f - f));
  if (f > 0.002f) cor(p, 40, NV_C_GLASS_FG, a * f);
  if (largo) {
    TxtLinha t = txt_linha_corta_bruta(TXT_G23B, i->rotulo, 255, 255, 255, 255, r.w - 92.0f);
    const float w = 24.0f + 12.0f + (float)t.w, x = r.x + (r.w - w) * 0.5f;
    gfx_icone((GfxRect){ x, r.y + (r.h - 24.0f) * 0.5f, 24, 24 }, ic, q, q, q, a);
    txt_desenhar_tom(t, x + 36.0f, r.y + (r.h - (float)t.h) * 0.5f, q, q, q, a);
  } else gfx_icone((GfxRect){ r.x + (r.w - 26) * 0.5f, r.y + (r.h - 26) * 0.5f, 26, 26 }, ic, q, q, q, a);
  ponteiro_alvo(r.x, r.y, r.w, r.h, focarP, ativarP, l, c);
}

// `partes`: 1 = o que nao muda (vai para a copia parada), 2 = os botoes, 3 = tudo.
static void versoTexto(GfxRect v, float a, int partes) {
  const int fixo = partes & 1, vivo = partes & 2;
  const float x = v.x + 40.0f, larg = v.w - 80.0f, topo = v.y + VH * ARTE_FRAC;
  const FarolDica *d = &S.d;
  char b[220];
  if (fixo) selo(v.x + 28.0f, v.y + 28.0f, 1.0f, a);
  // Titulo e fato: a base mora em cima da linha de botoes.
  float y = topo - 6.0f;
  if (!fixo) {}
  else if (d->alvo[0]) {
    if (d->fato[0] && d->apoio[0]) snprintf(b, sizeof b, d->tipo == FC_DICA_PAROU || d->tipo == FC_DICA_CURTO ? "%s · %s" : "%s %s", d->fato, d->apoio);
    else snprintf(b, sizeof b, "%s", d->l1);
    const float h = txt_bloco_corta_bruto(TXT_G21S, b, 0, 0, 0, 0, 0, larg, 29, 0.0f, 2);
    y -= h; txt_bloco_corta_bruto(TXT_G21S, b, 243, 242, 239, x, y, larg, 29, a, 2);
    y -= 14.0f;
    if (!logoBase(d->alvoLogo, x, y, 300, 92, a)) { TxtLinha l = txt_linha_corta_bruta(TXT_V2_INSP, d->alvoTitulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg); txt_desenhar_alpha(l, x, y - (float)l.h, a); }
  } else {
    TxtLinha l = txt_linha_corta_bruta(TXT_V2_24, i18n("Atualizada hoje pelo que você vê"), 226, 225, 222, 255, larg);
    y -= (float)l.h; txt_desenhar_alpha(l, x, y, a); y -= 8.0f;
    l = txt_linha_corta_bruta(TXT_V2_INSP, S.f.titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg);
    txt_desenhar_alpha(l, x, y - (float)l.h, a);
  }
  // Botoes.
  y = topo + 14.0f;
  { const float resto = (float)(S.nLin[0] - 1) * 76.0f; float bx = x;
    for (int i = 0; vivo && i < S.nLin[0]; i++) { const float w = i ? 64.0f : larg - resto; botao(&S.it[0][i], (GfxRect){ bx, y, w, 64 }, 0, i, !i, a); bx += w + 12.0f; } }
  // Por que a fileira.
  y += 64.0f + 24.0f;
  const float opY = v.y + v.h - 120.0f;
  int n = S.f.nMot;
  while (n > 0 && 70.0f + 32.0f * (float)n > opY - y - 14.0f) n--;
  // Sem motivo contado, o painel mostra os proprios titulos.
  const int tira = !n && d->alvo[0] && S.f.capa[3][0];
  if (fixo) { GfxRect p = { x, y, larg, tira ? 204.0f : 70.0f + 32.0f * (float)n - (n ? 0.0f : 6.0f) };
    cor(p, 20, NV_C_GLASS_CHIP, a);
    snprintf(b, sizeof b, S.f.nTitulos == 1 ? i18n("%d título") : i18n("%d títulos"), S.f.nTitulos);
    TxtLinha q = txt_linha_corta_bruta(TXT_G18M, b, GFX_TOK_BYTES(NV_C_GLASS_FG_66), (int)(NV_C_GLASS_FG_66 & 255u), 200);
    TxtLinha t = txt_linha_corta_bruta(TXT_G23B, d->alvo[0] ? S.f.titulo : i18n("Por que estes"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg - 60.0f - (float)q.w);
    txt_desenhar_alpha(t, p.x + 22, p.y + 32.0f - (float)t.h * 0.5f, a);
    txt_desenhar_alpha(q, p.x + p.w - 22 - (float)q.w, p.y + 32.0f - (float)q.h * 0.5f, a);
    for (int i = 0; tira && i < 4; i++) {
      GLuint q; float qa; const float w = 98.0f; const GfxRect c = { p.x + 22 + (float)i * (w + 12), p.y + 58, w, 126 };
      if (arteDe(S.f.capa[i], w, &q, &qa)) gfx_arte_cover(c, q, qa, 10, 0, a); else cor(c, 10, NV_C_GLASS_CHIP, a);
    }
    for (int i = 0; i < n; i++) {
      const float cy = p.y + 71.0f + 32.0f * (float)i;
      snprintf(b, sizeof b, "%d", S.f.mot[i].n);
      TxtLinha c = txt_linha_corta_bruta(TXT_G20B, b, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 60);
      TxtLinha m = txt_linha_corta_bruta(TXT_G20M, S.f.mot[i].rotulo, 226, 225, 222, 255, larg - 108.0f);
      gfx_icone((GfxRect){ p.x + 22, cy - 10, 20, 20 }, S.f.mot[i].icone, 0.66f, 0.68f, 0.71f, a);
      txt_desenhar_alpha(m, p.x + 54, cy - (float)m.h * 0.5f, a);
      txt_desenhar_alpha(c, p.x + p.w - 22 - (float)c.w, cy - (float)c.h * 0.5f, a);
    } }
  // As quatro opcoes.
  for (int i = 0; vivo && i < S.nLin[1]; i++) {
    const float cw = 124.0f, cx = v.x + 28.0f + cw * ((float)i + 0.5f);
    botao(&S.it[1][i], (GfxRect){ cx - 30, opY, 60, 60 }, 1, i, 0, a);
    const float f = modal21_foco(&S, 8 + i, S.linha == 1 && S.col == i), c = anim_mistura(0.72f, 0.95f, f);
    TxtLinha t = txt_linha_corta_bruta(TXT_G18M, S.it[1][i].rotulo, 255, 255, 255, 255, cw - 4.0f);
    txt_desenhar_tom(t, cx - (float)t.w * 0.5f, opY + 72.0f, c, c, c, a);
  }
}

void sensecard_desenhar(int congelado) {
  if (!S.aberta) return;
  const Uint32 ag = SDL_GetTicks();
  const float dt = fminf((float)(ag - S.ult) / 1000.0f, 0.05f);
  const int red = ajustes_animacoes_reduzidas();
  S.ult = ag;
  S.t += S.fechando ? -dt * 1.35f : dt;
  if (S.t > T_FIM) S.t = T_FIM;
  if (S.fechando && S.t <= 0) { largar(); S.pedido = S.depois; S.depois = SC_NADA; }
  // p: o caminho. Sai devagar, assenta sem passar do ponto.
  float p = limpo((S.t - T_SAI) / T_GIRA); p = p * p * p * (p * (p * 6.0f - 15.0f) + 10.0f);
  if (red) p = S.t > 0 ? 1.0f : 0.0f;
  const float entra = red ? limpo(S.t / 0.18f) : limpo((S.t - (T_SAI + T_GIRA - 0.05f)) / T_ENTRA), sai = red ? 0.0f : 1.0f - limpo(S.t / T_SAI), veu = red ? entra : limpo(S.t / (T_SAI + T_GIRA));
  gfx_opacidade_grupo = 1.0f;
  // PARADO, tudo menos os botoes vem de uma copia da propria tela: o desfoque, a sombra e a
  // arte custavam 39 fps na C9 mesmo numa camada so. A copia se refaz enquanto a arte e o
  // logo ainda podem chegar, e quando a Home de tras e repintada.
  static const Uint32 REFAZ[] = { 0, 250, 700, 1700, 4300 };
  const int parado = congelado && !S.fechando && S.t >= T_FIM;
  if (S.t < T_FIM && !S.fechando) {
    if (!S.giroN++) S.giroDe = ag; else if (ag - S.parou > S.giroPior && S.giroN > 2) S.giroPior = ag - S.parou;
  } else if (S.giroN) {
    printf("[sense] giro: %d quadros em %u ms, pior %u ms\n", S.giroN, (unsigned)(ag - S.giroDe), (unsigned)S.giroPior); fflush(stdout);
    S.giroN = 0;
  }
  if (!parado) { S.copias = 0; S.parou = ag; }
  else if (S.copias && gfx_piso_ok() && S.gerSnap == gfx_snap_geracao() && (S.copias > 4 || ag - S.parou < REFAZ[S.copias])) {
    gfx_piso_desenhar();
    ponteiro_camada();
    versoTexto(S.destino, 1.0f, 2);
    return;
  }
  if (congelado) gfx_snap_fundo(30.0f, veu, 0.60f, 0.020f, 0.022f, 0.030f);
  else gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_SENSE_VEU), 0.60f * veu);
  ponteiro_camada();
  const GfxRect o = S.origem, v = S.destino;
  GfxRect r = { anim_mistura(o.x, v.x, p), anim_mistura(o.y, v.y, p), anim_mistura(o.w, v.w, p), anim_mistura(o.h, v.h, p) };
  const float raio = anim_mistura(S.raio, VRAIO, p);
  if (p <= 0.0f) {   // o resumo no lugar: a mesma camada da Home, com a letra do mesmo tamanho
    const float u = gfx_escala_txt(), e = gfx_escala_txt_entrar();
    frente(&S.d, &S.f, (GfxRect){ o.x / u, o.y / u, o.w / u, o.h / u }, S.raio / u, 1.0f, S.abre, 1.0f, sai);
    gfx_escala_sair(e);
    return;
  }
  GLuint t; float asp;
  if (!arteDe(S.d.alvo[0] ? S.d.alvoFundo : S.f.capa[0], 720.0f, &t, &asp) && S.d.alvo[0]) arteDe(S.d.alvoPoster, 480.0f, &t, &asp);
  const float a = red ? entra : 1.0f, pi = 3.14159265f, meia = p * pi;
  if (p < 1.0f) {
    // Um arco leve: no meio do giro o card vem para a frente.
    const float z = 1.0f + 0.05f * sinf(meia); const GfxRect g = { r.x - r.w * (z - 1) * 0.5f, r.y - r.h * (z - 1) * 0.5f, r.w * z, r.h * z };
    if (!gfx_sense_virada(g, raio, meia < pi * 0.5f ? meia : meia - pi, t, asp, meia < pi * 0.5f ? 1.25f : ARTE_FRAC, 1.0f)) cor(r, raio, NV_C_PANEL, 1);
    return;
  }
  gfx_sombra_caixa_sob(v, VRAIO, 0, 30, 70, NV_C_SENSE_CARD_SOMBRA, entra);   // no giro ela custava meia tela por quadro
  // O mesmo desenho do giro, parado: painel, arte, fusao e contorno numa passada so.
  if (S.d.alvo[0]) {
    if (!gfx_sense_virada(v, VRAIO, 0.0f, t, asp, ARTE_FRAC, a)) cor(v, VRAIO, NV_C_PANEL, a);
  } else {
    cor(v, VRAIO, NV_C_PANEL, a);
    // Sem titulo: os cartazes da propria fileira, quatro colunas que somem no painel.
    GfxRecorteAnt rec = gfx_recorte_dentro(v.x, v.y, v.w, VH * ARTE_FRAC);
    for (int i = 0; i < 4; i++) {
      GLuint q; float qa; const float w = 126.0f; GfxRect c = { v.x + 10.0f + (float)i * (w + 9.3f), v.y + (i % 2 ? 10.0f : 30.0f), w, 290 };
      if (arteDe(S.f.capa[i], w, &q, &qa)) gfx_arte_cover(c, q, qa, 14, 0, a * entra); else cor(c, 14, NV_C_GLASS_CHIP, a * entra);
    }
    gfx_recorte_voltar(rec);
    { const float pos[3] = { 0.20f, 0.56f, 0.76f }; const unsigned c[3] = { 0x14141500u, 0x141415CCu, 0x141415FFu };
      gfx_opacidade_grupo = a; gfx_degrade((GfxRect){ v.x + 3, v.y + 3, v.w - 6, VH * ARTE_FRAC }, VRAIO - 3, 0, 3, pos, c); gfx_opacidade_grupo = 1; }
  }
  if (!S.d.alvo[0]) gfx_sense_aro(v, VRAIO, 2.5f, a);
  if (parado) {
    versoTexto(v, 1.0f, 1);
    if (gfx_piso_copiar()) { if (S.copias < 5) S.copias++; S.gerSnap = gfx_snap_geracao(); }
    versoTexto(v, 1.0f, 2);
  } else versoTexto(v, entra, 3);
}
