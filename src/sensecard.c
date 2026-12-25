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
  gfx_cor(p, 0.5f, 0.043f, 0.051f, 0.086f, 0.86f * a);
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

// `texto` 0..1: some antes do giro. Tudo se mede pelo card, que vai do cartaz de 212 px
// ao Poster grande de 510 e as formas deitadas.
static void frente(const FarolDica *d, const SenseCardFil *f, GfxRect r, float raioPx, float foco, float a, float texto) {
  const int deitado = r.w > r.h * 1.15f;
  const float s = anim_clamp(deitado ? r.h / 300.0f : fminf(r.w / 310.0f, r.h / 416.0f), 0.62f, 1.35f);
  const float pad = 23.0f * s, larg = fminf(r.w - pad * 2, 460.0f * s), raioN = fminf(raioPx / r.h, 0.5f);
  GLuint t; float asp;
  const int semTitulo = !d->alvo[0];
  if (!semTitulo && (arteDe(d->alvoFundo, fmaxf(r.w, 480.0f), &t, &asp) || arteDe(d->alvoPoster, r.w, &t, &asp))) {
    const float pos[3] = { 0.30f, 0.66f, 1.0f }; const unsigned c[3] = { 0x08090D00u, 0x08090DC4u, 0x08090DEBu };
    if (gfx_home_estilo >= 2) { gfx_cristal(r, t, asp, raioN, foco, 0.44f, 0.0f, 0.30f, 0.0f, a); gfx_degrade(r, raioPx, 0, 3, pos, c); }
    else gfx_arte_cover_veu(r, t, asp, raioPx, a, 0.0f, r.h, 3, pos, c);
  } else {
    const float pos[2] = { 0, 1 }; const unsigned c[2] = { 0x2C2F3CFFu, 0x12131AFFu };
    gfx_degrade(r, raioPx, 0, 2, pos, c);
  }
  float y = r.y + r.h - pad;
  const float ta = a * texto;
  if (ta > 0.004f) {
    if (d->total > 0 && r.h > 180.0f) {   // os episodios: vistos cheios, os que faltam apagados
      const int n = d->total > 16 ? 16 : d->total, v = d->total > 16 ? d->vistos * 16 / d->total : d->vistos;
      const float h = 7.0f * s, vao = n > 12 ? 3.0f * s : 5.0f * s, w = (r.w - pad * 2 - vao * (float)(n - 1)) / (float)n;
      y -= h;
      for (int i = 0; i < n; i++) gfx_cor((GfxRect){ r.x + pad + (float)i * (w + vao), y, w, h }, 0.5f, 0.95f, 0.95f, 0.94f, (i < v ? 1.0f : 0.26f) * ta);
      y -= 12.0f * s;
    }
    const TxtEstilo ea = s > 0.92f ? TXT_G21S : s > 0.72f ? TXT_ILHA_SEG : TXT_MINI;
    const float lead = s > 0.92f ? 27.0f : s > 0.72f ? 24.0f : 21.0f;
    const char *apoio = d->fato[0] ? d->apoio : d->l2;
    if (apoio[0]) {
      const float h = txt_bloco_corta_bruto(ea, apoio, 0, 0, 0, 0, 0, larg, lead, 0.0f, 2);
      y -= h;
      txt_bloco_corta_bruto(ea, apoio, 226, 225, 222, r.x + pad, y, larg, lead, 0.94f * ta, 2);
      y -= 3.0f * s;
    }
    if (d->fato[0]) {
      TxtLinha l = fatoLinha(d->fato, r.w - pad * 2, r.h * (deitado ? 0.30f : 0.19f));
      y -= (float)l.h;
      txt_desenhar_alpha(l, r.x + pad - 1.0f, y, ta);
    } else if (d->l1[0]) {                // modelo sem versao curta: a frase inteira
      const TxtEstilo e1 = s > 0.92f ? TXT_G28B : TXT_G23B; const float ld = s > 0.92f ? 35.0f : 29.0f;
      const float h = txt_bloco_corta_bruto(e1, d->l1, 0, 0, 0, 0, 0, larg, ld, 0.0f, 4);
      y -= h;
      txt_bloco_corta_bruto(e1, d->l1, 243, 242, 239, r.x + pad, y, larg, ld, ta, 4);
    }
    y -= 8.0f * s;
    if (!semTitulo) {
      const float lw = fminf(190.0f * s, larg), lh = (deitado ? 40.0f : 50.0f) * s;
      if (y - lh > r.y + 50.0f * s) {
        if (!logoBase(d->alvoLogo, r.x + pad, y, lw, lh, ta) && d->alvoTitulo[0]) {
          TxtLinha l = txt_linha_corta_bruta(s > 0.92f ? TXT_G23B : TXT_ILHA_SEG, d->alvoTitulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg);
          txt_desenhar_alpha(l, r.x + pad, y - (float)l.h, ta);
        }
      }
    } else if (!deitado) capas(f, (GfxRect){ r.x + pad, r.y + 64.0f * s, r.w - pad * 2, fmaxf(y - r.y - 84.0f * s, 40.0f) }, s, a);
    selo(r.x + 17.0f * s, r.y + 17.0f * s, anim_clamp(s, 0.78f, 1.0f), ta);
  }
  gfx_sense_aro(r, raioPx, 1.5f + foco, (0.78f + 0.22f * foco) * a);
}

void sensecard_frente(const FarolDica *d, const SenseCardFil *f, GfxRect r, float raio, float foco, float alpha) {
  if (!d || !d->ativa || alpha <= 0.004f || r.w < 40.0f || r.h < 40.0f) return;
  if (foco > 0.01f) gfx_vidro_elevacao(r, foco, alpha);
  frente(d, f, r, raio * r.h, foco, alpha, 1.0f);
}

// ------------------------------------------------------------------ verso --
typedef struct { SenseCardAcao acao; const char *icone; char rotulo[96]; GfxRect r; } Item;
static struct {
  int aberta, fechando, linha, col, nLin[2], armado;
  float t, raio;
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
  S.d = *d; S.f = *f; S.origem = origem; S.raio = raio * origem.h;
  S.destino = (GfxRect){ anim_clamp(origem.x, 48.0f, NV_TELA_W - VW - 48.0f), (NV_TELA_H - VH) * 0.5f + 46.0f, VW, VH };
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
  if (f < 0.998f) cor(p, 40, largo ? 0xFFFFFF2Bu : NV_C_GLASS_CHIP, a * (1.0f - f));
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
  else gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0.020f, 0.022f, 0.030f, 0.60f * veu);
  ponteiro_camada();
  const GfxRect o = S.origem, v = S.destino;
  GfxRect r = { anim_mistura(o.x, v.x, p), anim_mistura(o.y, v.y, p), anim_mistura(o.w, v.w, p), anim_mistura(o.h, v.h, p) };
  const float raio = anim_mistura(S.raio, VRAIO, p);
  if (p <= 0.0f) { frente(&S.d, &S.f, o, S.raio, 1.0f, 1.0f, sai); return; }
  GLuint t; float asp;
  if (!arteDe(S.d.alvo[0] ? S.d.alvoFundo : S.f.capa[0], 720.0f, &t, &asp) && S.d.alvo[0]) arteDe(S.d.alvoPoster, 480.0f, &t, &asp);
  const float a = red ? entra : 1.0f, pi = 3.14159265f, meia = p * pi;
  if (p < 1.0f) {
    // Um arco leve: no meio do giro o card vem para a frente.
    const float z = 1.0f + 0.05f * sinf(meia); const GfxRect g = { r.x - r.w * (z - 1) * 0.5f, r.y - r.h * (z - 1) * 0.5f, r.w * z, r.h * z };
    if (!gfx_sense_virada(g, raio, meia < pi * 0.5f ? meia : meia - pi, t, asp, meia < pi * 0.5f ? 1.25f : ARTE_FRAC, 1.0f)) cor(r, raio, NV_C_PANEL, 1);
    return;
  }
  gfx_sombra_caixa_sob(v, VRAIO, 0, 30, 70, 0x000000B3u, entra);   // no giro ela custava meia tela por quadro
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
