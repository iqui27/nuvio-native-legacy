/* Fluxo 10 (Assistir Juntos) - Onda 1 / Trilha A:
 * Sala (L-01..L-13), Contagem (C-01..C-04), Detalhe (D-01 / T39).
 *
 * Implementa 100% das funcoes f10_sala_* declaradas em src/juntosui_priv.h.
 * Zero literais hex/RGB soltos (100% tokens NV_* de src/nv_tokens.h) e
 * 100% i18n(...) com chaves existentes em src/idioma_tab.h.
 * Todos os simbolos internos usam prefixo f10s_ para coexistir sem colisao
 * quando incluido em src/juntosui.c.
 */
#ifndef NV_JUNTOSUI_SALA_INC
#define NV_JUNTOSUI_SALA_INC

#include "juntosui_priv.h"
#include "ajustes.h"
#include "catalogo.h"
#include "companion.h"
#include "escala.h"
#include "idioma.h"
#include "layout.h"
#include "logotitulo.h"
#include "nv_ticks.h"
#include "perfis.h"
#include "player.h"
#include "qr.h"
#include "recomenda.h"
#include "relogiocap.h"
#include "socialvis.h"
#include "streams.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum {
  F10S_T39_DURACAO_MS = 4000,
  F10S_MAX_ITEMS = 24
};

/* Cache interno de textura do QR (invalida ao mudar URL, estado vencido ou qrGen). */
static GLuint f10s_tex_qr;
static char f10s_tex_qr_url[256];
static int f10s_tex_qr_vencido = -1;
static uint32_t f10s_tex_qr_gen;

/* Contexto transiente de ponteiro durante o quadro de desenho (Codex P1-3). */
static F10UiCtx *f10s_ptr_ctx;
static const JsMotor *f10s_ptr_m;
static uint64_t f10s_ptr_agora;

static int f10s_pont_pronto(const F10UiCtx *ctx, const F10Surface *surf) {
  if (!ctx) return 0;
  if (ctx->navGuard.opening || ctx->navGuard.closing) return 0;
  if (surf && surf->active && !surf->last.input) return 0;
  return 1;
}

static void f10s_pont_alvo(const F10UiCtx *ctx, GfxRect r,
                           PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (!ctx) return;
  ponteiro_alvo(r.x + ctx->origemX, r.y + ctx->origemY, r.w, r.h, focar, ativar, a, b);
}

static void f10s_ptr_sem_acao(int a, int b) { (void)a; (void)b; }

/* ---- Helpers de cor, texto e ambiente (100% tokens NV_*) ----------------- */
static void f10s_unpack_tok(uint32_t tok, float *r, float *g, float *b, float *a) {
  *r = (float)((tok >> 24) & 255u) / 255.0f;
  *g = (float)((tok >> 16) & 255u) / 255.0f;
  *b = (float)((tok >> 8) & 255u) / 255.0f;
  if (a) *a = (float)(tok & 255u) / 255.0f;
}

static unsigned f10s_pack_rgba(int r, int g, int b, int a) {
  return ((unsigned)(r & 255) << 24) | ((unsigned)(g & 255) << 16) |
         ((unsigned)(b & 255) << 8) | (unsigned)(a & 255);
}

static void f10s_cor_tok(GfxRect r, float raio, uint32_t tok, float aMult) {
  float cr, cg, cb, ca;
  if (aMult <= 0.001f) return;
  f10s_unpack_tok(tok, &cr, &cg, &cb, &ca);
  gfx_cor(r, raio, cr, cg, cb, ca * aMult);
}

static void f10s_anel_tok(GfxRect r, float raio, float esp, uint32_t tok, float aMult) {
  float cr, cg, cb, ca;
  if (aMult <= 0.001f) return;
  f10s_unpack_tok(tok, &cr, &cg, &cb, &ca);
  gfx_anel(r, raio, esp, cr, cg, cb, ca * aMult);
}

static void f10s_icone_tok(GfxRect r, const char *ic, uint32_t tok, float aMult) {
  float cr, cg, cb, ca;
  if (!ic || !ic[0] || aMult <= 0.001f) return;
  f10s_unpack_tok(tok, &cr, &cg, &cb, &ca);
  gfx_icone(r, ic, cr, cg, cb, ca * aMult);
}

static TxtLinha f10s_medir_tok(TxtEstilo es, const char *s, uint32_t tok, float maxW) {
  float cr, cg, cb, ca;
  int ir, ig, ib;
  f10s_unpack_tok(tok, &cr, &cg, &cb, &ca);
  (void)ca;
  ir = (int)(cr * 255.0f + 0.5f);
  ig = (int)(cg * 255.0f + 0.5f);
  ib = (int)(cb * 255.0f + 0.5f);
  return maxW > 0.0f ? txt_linha_corta(es, s ? s : "", ir, ig, ib, 255, maxW)
                     : txt_linha(es, s ? s : "", ir, ig, ib, 255);
}

static void f10s_texto_tok(TxtEstilo es, const char *s, float x, float y,
                           uint32_t tok, float a, float maxW) {
  float cr, cg, cb, ca;
  TxtLinha l;
  if (!s || !s[0] || a <= 0.001f) return;
  f10s_unpack_tok(tok, &cr, &cg, &cb, &ca);
  l = f10s_medir_tok(es, s, tok, maxW);
  txt_desenhar_alpha(l, x, y, a * ca);
}

/* Linha ja medida: o alfa do token (66% dos detalhes) entra aqui. */
static void f10s_linha_tok(TxtLinha l, float x, float y, uint32_t tok, float a) {
  txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(tok));
}

static float f10s_texto_centro_tok(TxtEstilo es, const char *s, float cx, float y,
                                   uint32_t tok, float a, float maxW) {
  float cr, cg, cb, ca;
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  f10s_unpack_tok(tok, &cr, &cg, &cb, &ca);
  l = f10s_medir_tok(es, s, tok, maxW);
  if (a > 0.001f) txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y, a * ca);
  return (float)l.h;
}

static float f10s_bloco_tok(TxtEstilo es, const char *s, float x, float y,
                            float w, float lh, uint32_t tok, float a, int maxLinhas) {
  float cr, cg, cb, ca;
  if (!s || !s[0]) return 0.0f;
  f10s_unpack_tok(tok, &cr, &cg, &cb, &ca);
  return txt_bloco_corta(es, s,
                         (int)(cr * 255.0f + 0.5f),
                         (int)(cg * 255.0f + 0.5f),
                         (int)(cb * 255.0f + 0.5f),
                         x, y, w, lh, a * ca, maxLinhas);
}

static GfxRect f10s_tela_real(const F10UiCtx *ctx) {
  float ox = ctx ? ctx->origemX : 0.0f;
  float oy = ctx ? ctx->origemY : 0.0f;
  return (GfxRect){ -ox, -oy, NV_VTELA_W, NV_VTELA_H };
}

static int f10s_vidro(const F10UiCtx *ctx) {
  if (ctx && ctx->host.vidro) return ctx->host.vidro(ctx->host.u) ? 1 : 0;
  return ajustes_vidro() ? 1 : 0;
}

static int f10s_reduzido(const F10UiCtx *ctx) {
  if (ctx && ctx->host.reduzido) return ctx->host.reduzido(ctx->host.u) ? 1 : 0;
  return ajustes_animacoes_reduzidas_usuario() ? 1 : 0;
}

static int f10s_eh_ok(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}

static F10Dir f10s_key_dir(SDL_Keycode k) {
  if (k == SDLK_LEFT)  return F10_DIR_LEFT;
  if (k == SDLK_RIGHT) return F10_DIR_RIGHT;
  if (k == SDLK_UP)    return F10_DIR_UP;
  if (k == SDLK_DOWN)  return F10_DIR_DOWN;
  return F10_DIR_NONE;
}

static void f10s_inicial(const char *s, char *out, size_t n) {
  f10_utf8_inicial(s, out, n);
}

static void f10s_obter_hora(char *out, size_t n) {
  time_t agoraT = time(NULL);
  struct tm *tm = localtime(&agoraT);
  if (tm) snprintf(out, n, "%02d:%02d", tm->tm_hour, tm->tm_min);
  else snprintf(out, n, "21:20");
}

static void f10s_obter_hora_ctx(const F10UiCtx *ctx, char *out, size_t n) {
  if (ctx && ctx->shotHora[0]) { snprintf(out, n, "%s", ctx->shotHora); return; }
  f10s_obter_hora(out, n);
}

static void f10s_obter_perfil(const JsMotor *m, char *ini, size_t nIni,
                              const char **urlOut, const char **nomeOut) {
  const ContaPerfil *c = perfis_item_ativo();
  const JsMembro *eu = m ? jsm_membro(m, m->eu) : NULL;
  const char *nome = (c && c->nome[0]) ? c->nome : (eu && eu->nome[0] ? eu->nome : "");
  if (urlOut) *urlOut = c ? c->avatarUrl : NULL;
  if (nomeOut) *nomeOut = nome;
  f10s_inicial(nome, ini, nIni);
}

static void f10s_obter_perfil_ctx(const F10UiCtx *ctx, const JsMotor *m, char *ini, size_t nIni,
                                  const char **urlOut, const char **nomeOut) {
  f10s_obter_perfil(m, ini, nIni, urlOut, nomeOut);
  if (ctx && ctx->shotInicial[0]) {
    snprintf(ini, nIni, "%s", ctx->shotInicial);
    if (nomeOut && (!*nomeOut || !(*nomeOut)[0])) *nomeOut = ctx->shotInicial;
  }
}

/* Uma unica hora nativa no canto direito da superficie ativa. */
static void f10s_desenhar_relogio(const F10UiCtx *ctx, const JsMotor *m,
                                  float rightEdge, float y, float a) {
  char hora[16], inic[8];
  const char *avUrl = NULL, *avNome = NULL;
  GfxRect av;
  if (a <= 0.005f) return;
  if (ctx && ctx->host.desenhar_relogio) {
    ctx->host.desenhar_relogio(ctx->host.u, rightEdge, y, a);
    return;
  }
  f10s_obter_hora_ctx(ctx, hora, sizeof hora);
  f10s_obter_perfil_ctx(ctx, m, inic, sizeof inic, &avUrl, &avNome);
  rel_so_hora(rightEdge - REL_COLA, y + 20.0f, hora, a);
  rel_fio(rightEdge - REL_AV - REL_GAP - 1.0f, y + 20.0f, a);
  av = (GfxRect){ rightEdge - REL_AV, y + 20.0f - REL_AV * 0.5f, REL_AV, REL_AV };
  if (avUrl && avUrl[0] && tex_obter_larg(avUrl, REL_AV)) {
    rec_avatar(av, avUrl, avNome, avNome, a);
  } else {
    TxtLinha ti;
    f10s_cor_tok(av, 0.5f, NV_C_SOLID_CHIP, a);
    f10s_cor_tok(av, 0.5f, f10_ui_cor_perfil(avNome, 0), 0.36f * a);
    f10s_anel_tok(av, 0.5f, 1.0f, NV_C_STROKE_SOFT, a);
    ti = f10s_medir_tok(TXT_PAPEL_CAPTION, inic, NV_C_GLASS_FG, 0.0f);
    txt_desenhar_alpha(ti, av.x + (av.w - (float)ti.w) * 0.5f, av.y + (av.h - (float)ti.h) * 0.5f, a);
  }
}

/* Linha branca com a cor do meio do caminho, e o rotulo de 22 nos dois pesos. */
static void f10s_linha_vivo(TxtLinha l, float x, float y, uint32_t tok, float a) {
  txt_desenhar_tom(l, x, y, GFX_TOK_RGB(tok), a * GFX_TOK_A(tok));
}
static void f10s_texto_vivo(const char *s, float x, float y, uint32_t tok, float f, float a, float maxW) {
  F10Rotulo r;
  if (!s || !s[0] || a <= 0.005f) return;
  r = f10_rotulo(TXT_PAPEL_BODY_L, TXT_PAPEL_LABEL, s, maxW, f);
  if (f < 1.0f) f10s_linha_vivo(r.l[0], x, y, tok, a * (1.0f - f));
  if (f > 0.0f) f10s_linha_vivo(r.l[1], x, y, tok, a * f);
}

/* Foco de linha canonico: NV_C_FOCUS_ROW_BG + contorno interno branco 2 px. */
static void f10s_desenhar_foco_linha(const F10UiCtx *ctx, GfxRect r, float raio, float a) {
  F10FocusPalette pal;
  if (a <= 0.005f) return;
  if (ctx && ctx->host.desenhar_foco_linha) {
    ctx->host.desenhar_foco_linha(ctx->host.u, r, raio, a);
    return;
  }
  pal = f10_ui_focus_palette();
  f10s_cor_tok(r, raio, pal.bg, a);
  f10s_anel_tok(r, raio, pal.inner_stroke_px, NV_C_TEXT_PRIMARY, a);
}

static float f10s_medir_botao(const char *rot, const char *ic) {
  TxtLinha l = f10s_medir_tok(TXT_PAPEL_LABEL, rot ? rot : "", NV_C_GLASS_FG, 0.0f);
  return 64.0f + (ic && ic[0] ? 20.0f + 10.0f : 0.0f) + (float)l.w;
}

/* Botao de 60 com o rotulo em 24 (L-04 e C-04): so estes dois tem o corpo
 * maior; as outras acoes da sala seguem $txt-label (22). */
static TxtEstilo f10s_estilo_botao(int grande, int focado) {
  if (grande && layout_tv_ativo()) return focado ? TXT_CB_24S : TXT_CB_24M;
  return focado ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L;
}

static void f10s_desenhar_botao_em(const F10UiCtx *ctx, GfxRect r, const char *rot,
                                   const char *ic, int focado, int desab,
                                   int transparenteRepouso, int vid, float a, int grande, float rotA) {
  F10FocusPalette pal = f10_ui_focus_palette();
  float alpha = desab ? a * 0.38f : a, f;
  uint32_t inkTok;
  F10Rotulo l;
  float cw, cx;
  static char dono;
  if (alpha <= 0.005f) return;

  f = foco_vivo(&dono, f10_foco_id(ic && ic[0] ? ic : rot), !desab && focado);
  if (!transparenteRepouso && f < 1.0f) {
    f10s_cor_tok(r, 0.5f, vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, alpha * (1.0f - f));
    f10s_anel_tok(r, 0.5f, 1.0f, vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE, alpha * (1.0f - f));
  }
  if (f > 0.0f) {
    gfx_sombra_caixa(r, r.h * 0.5f, 0.0f, 4.0f, 16.0f,
                     f10s_pack_rgba(0, 0, 0, (int)(110.0f * alpha * f)));
    f10s_desenhar_foco_linha(ctx, r, 0.5f, alpha * f);
  }
  inkTok = f10_meio(NV_C_GLASS_FG, pal.ink, f);

  l = f10_rotulo(f10s_estilo_botao(grande, 0), f10s_estilo_botao(grande, 1), rot ? rot : "", r.w - 24.0f, f);
  cw = l.w + (ic && ic[0] ? 30.0f : 0.0f);
  cx = r.x + (r.w - cw) * 0.5f;
  if (ic && ic[0]) {
    f10s_icone_tok((GfxRect){ cx, r.y + (r.h - 20.0f) * 0.5f, 20.0f, 20.0f }, ic, inkTok, alpha);
    cx += 30.0f;
  }
  f10_rotulo_desenhar(&l, cx, r.y + r.h * 0.5f, inkTok, f, alpha * rotA);
}

static void f10s_desenhar_botao(const F10UiCtx *ctx, GfxRect r, const char *rot,
                                const char *ic, int focado, int desab,
                                int transparenteRepouso, int vid, float a) {
  f10s_desenhar_botao_em(ctx, r, rot, ic, focado, desab, transparenteRepouso, vid, a, 0, 1.0f);
}

static void f10s_desenhar_superficie(GfxRect r, float raioPx, int vid,
                                     uint32_t solidTok, float a, int sombra) {
  float raioFrac;
  int rim;
  if (a <= 0.005f || r.h <= 1.0f) return;
  raioFrac = raioPx / r.h;
  if (raioFrac > 0.5f) raioFrac = 0.5f;
  if (sombra) gfx_sombra_caixa(r, raioPx, 0.0f, 6.0f, 18.0f,
                               f10s_pack_rgba(0, 0, 0, (int)((vid ? 150.0f : 190.0f) * a)));
  rim = gfx_vidro_sem_aro;
  gfx_vidro_sem_aro = 1;
  if (vid) {
    gfx_vidro_folha(r, raioFrac, a);
    gfx_luz_canto(r, raioFrac, 0.0f, 0.0f, 0.65f, 1.0f, 1.0f, 1.0f, 0.07f * a);
  } else {
    /* Solido: sem blur! */
    f10s_cor_tok(r, raioFrac, solidTok, a);
    f10s_anel_tok(r, raioFrac, 1.0f, NV_C_ISLAND_SOLID_STROKE, a);
  }
  gfx_vidro_sem_aro = rim;
}

static void f10s_desenhar_switch(float x, float y, int ligado, int vid,
                                 float f, int desab, float a) {
  static char dono;
  const float lig = foco_vivo(&dono, 0, ligado);   /* o botao corre junto com a cor */
  float op = desab ? a * 0.40f : a;
  GfxRect r = { x, y, 64.0f, 36.0f };
  GfxRect knob;
  uint32_t trackTok, borderTok, knobTok;
  if (op <= 0.005f) return;
  trackTok = f10_meio(f10_meio(vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, NV_C_FOCUS_ROW_DETAIL, f),
                      f10_meio(vid ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, NV_C_FOCUS_ROW_INK, f), lig);
  borderTok = f10_meio(f10_meio(NV_C_GLASS_DIVIDER, NV_C_FOCUS_ROW_INK, f),
                       f10_meio(desab ? NV_C_GLASS_FG : NV_C_GLASS_FG_45, NV_C_FOCUS_ROW_INK, f), lig);
  knobTok = f10_meio(f10_meio(NV_C_GLASS_FG_45, NV_C_GLASS_FG, lig), NV_C_FOCUS_ROW_BG, f);
  f10s_cor_tok(r, 0.5f, trackTok, op);
  f10s_anel_tok(r, 0.5f, 1.5f + 0.5f * lig, borderTok, op);
  knob = (GfxRect){ x + 4.0f + 28.0f * lig, y + 4.0f, 28.0f, 28.0f };
  f10s_cor_tok(knob, 0.5f, knobTok, op);
}

/* ---- Helpers de estado da sala, membros, Companion e QR ------------------ */
static int f10s_t28b(void) {
  return juntos_conexao_caiu() ? 1 : 0;
}

static int f10s_t28a(void) {
  return !f10s_t28b() && juntos_reconectando();
}

static int f10s_membro_sem_fonte(const F10UiCtx *ctx, const JsMotor *m, const JsMembro *p) {
  if (!p) return 0;
  if (ctx && m && !strcmp(p->id, m->eu) && (ctx->t38SemFonteLocal || ctx->t38NenhumaFonte)) return 1;
  return !strcmp(p->st, "semfonte") || !strcmp(p->st, "erro");
}

static int f10s_membro_pronto(const JsMembro *p) {
  return p && p->on && (!strcmp(p->st, "pronto") || !strcmp(p->st, "tocando"));
}

static int f10s_local_sem_fonte(const F10UiCtx *ctx, const JsMotor *m) {
  const JsMembro *eu;
  if (ctx && (ctx->t38SemFonteLocal || ctx->t38NenhumaFonte)) return 1;
  eu = m ? jsm_membro(m, m->eu) : NULL;
  return eu && f10s_membro_sem_fonte(ctx, m, eu);
}

static int f10s_todos_prontos(const F10UiCtx *ctx, const JsMotor *m) {
  int i;
  if (!m || m->sala.n <= 0) return 0;
  for (i = 0; i < m->sala.n; i++) {
    if (f10s_membro_sem_fonte(ctx, m, &m->sala.m[i]) || !f10s_membro_pronto(&m->sala.m[i])) return 0;
  }
  return 1;
}

static int f10s_prox_espera(const JsMotor *m) {
  if (!m || m->sala.espera == 20) return 60;
  if (m->sala.espera == 60) return 10;
  return 20;
}

static const char *f10s_fonte_texto(const char *f) {
  if (!f) return "";
  if (!strcmp(f, "mesma"))     return i18n("mesma fonte");
  if (!strcmp(f, "parecida"))  return i18n("fonte parecida");
  if (!strcmp(f, "diferente")) return i18n("versão diferente");
  if (!strcmp(f, "nenhuma"))   return i18n("sem fonte");
  return "";
}

static const char *f10s_fonte_texto_cap(const char *f, char *dst, size_t cap) {
  const char *s = f10s_fonte_texto(f);
  if (!dst || cap == 0u) return "";
  snprintf(dst, cap, "%s", s ? s : "");
  if ((unsigned char)dst[0] >= 'a' && (unsigned char)dst[0] <= 'z') {
    dst[0] = (char)(dst[0] - 32);
  }
  return dst;
}

static const char *f10s_plataforma_texto(const JsMembro *p) {
  if (!p) return "TV";
  if (!strcmp(p->plat, "lg"))      return "LG · webOS";
  if (!strcmp(p->plat, "wgt"))     return "Samsung · Tizen";
  if (!strcmp(p->plat, "android")) return "Android TV";
  if (!strcmp(p->plat, "mac"))     return "Mac";
  if (!strcmp(p->plat, "windows")) return "Windows";
  if (!strcmp(p->plat, "linux"))   return "Linux";
  if (!strcmp(p->plat, "celular")) return i18n("Pelo celular");
  return "TV";
}

static void f10s_rosto_membro(const F10UiCtx *ctx, const JsMotor *m, const JsMembro *p,
                              const char **urlOut, const char **nomeOut) {
  int i;
  *urlOut = p ? p->av : "";
  *nomeOut = p ? p->nome : "";
  if (m && p && !strcmp(p->id, m->eu)) {
    const ContaPerfil *c = perfis_item_ativo();
    if (c && !p->av[0]) *urlOut = c->avatarUrl;
    if (c && !p->nome[0]) *nomeOut = c->nome;
  } else if (ctx && p && !p->av[0]) {
    for (i = 0; i < ctx->nAmigos; i++) {
      if (!strcmp(ctx->amigos[i].id, p->id)) {
        *urlOut = ctx->amigos[i].av;
        break;
      }
    }
  }
}

static const CatItem *f10s_item_sala(const JsMotor *m) {
  int i, n;
  if (!m || !m->sala.poster[0]) return NULL;
  for (i = 0, n = cat_n(); i < n; i++) {
    const CatItem *ci = cat_item(i);
    if (ci && !strcmp(ci->poster, m->sala.poster)) return ci;
  }
  return NULL;
}

static void f10s_carregar_amigos(F10UiCtx *ctx) {
  int i, n, marcados = 0;
  char ids[F10_UI_FRIENDS_MAX][JSP_ID];
  if (!ctx) return;
  n = socialvis_n_amigos();
#ifdef NV_SHOT_HOOKS
  if (n <= 0 && ctx->nAmigos > 0) return; /* preserva fixture injetada sem socialvis */
#endif
  for (i = 0; i < ctx->nAmigos; i++)
    if (ctx->amigos[i].marcado) f10_focus_copy_str(ids[marcados++], JSP_ID, ctx->amigos[i].id);
  ctx->nAmigos = 0;
  for (i = 0; i < n && ctx->nAmigos < (ctx->plateia ? F10_UI_FRIENDS_MAX : 8); i++) {
    const SvAmigo *a = socialvis_amigo(i);
    if (!a || !a->id[0]) continue;
    snprintf(ctx->amigos[ctx->nAmigos].id, sizeof ctx->amigos[0].id, "%s", a->id);
    snprintf(ctx->amigos[ctx->nAmigos].nome, sizeof ctx->amigos[0].nome, "%s",
             a->apelido[0] ? a->apelido : a->nome);
    snprintf(ctx->amigos[ctx->nAmigos].av, sizeof ctx->amigos[0].av, "%s", a->avatar);
    ctx->amigos[ctx->nAmigos].online = a->agora;
    ctx->amigos[ctx->nAmigos].marcado = 0;
    for (int j = 0; j < marcados; j++)
      if (!strcmp(ids[j], a->id)) ctx->amigos[ctx->nAmigos].marcado = 1;
    ctx->nAmigos++;
  }
  if (ctx->plateia) {
    static RecContato contatos[REC_CONTATOS_MAX];
    int nc = recomenda_contatos(contatos, REC_CONTATOS_MAX);
    for (i = 0; i < nc && ctx->nAmigos < F10_UI_FRIENDS_MAX; i++) {
      const RecContato *c = &contatos[i];
      int j;
      for (j = 0; j < ctx->nAmigos && strcmp(ctx->amigos[j].id, c->id); j++) {}
      if (!c->id[0] || j < ctx->nAmigos) continue;
      F10AmigoItem *a = &ctx->amigos[ctx->nAmigos++];
      memset(a, 0, sizeof *a);
      f10_focus_copy_str(a->id, sizeof a->id, c->id);
      f10_focus_copy_str(a->nome, sizeof a->nome, c->apelido[0] ? c->apelido : c->nome);
      f10_focus_copy_str(a->av, sizeof a->av, c->avatar);
      for (j = 0; j < marcados; j++) if (!strcmp(ids[j], a->id)) a->marcado = 1;
    }
  }
}

static int f10s_companion_obter_alvo(const F10UiCtx *ctx, char *celIdDst, size_t idCap,
                                     char *celNomeDst, size_t nomeCap) {
  CompDispositivo ds[COMP_MAX_DISPOSITIVOS];
  const ContaPerfil *perfil = perfis_item_ativo();
  const JsMotor *motor = juntos_motor();
  int melhor = -1, prioridade = 0;
  int i, n;
  if (celIdDst && idCap > 0u) celIdDst[0] = 0;
  if (celNomeDst && nomeCap > 0u) celNomeDst[0] = 0;
  if (motor && motor->infantil) return 0;
  n = companion_dispositivos(ds, COMP_MAX_DISPOSITIVOS);
  for (i = 0; i < n; i++) {
    const CompDispositivo *d = &ds[i];
    if (!d->celId[0] || !d->nome[0] || d->pendente) continue;
    if (!d->escopoCasa && (!perfil || perfil->indice <= 0 || d->perfilDono != perfil->indice)) continue;
    int p = d->online ? 2 + d->visivel + d->emFoco : d->pushAtivo;
    if (p > prioridade) { prioridade = p; melhor = i; }
  }
  if (melhor >= 0) {
    f10_focus_copy_str(celIdDst, idCap, ds[melhor].celId);
    f10_focus_copy_str(celNomeDst, nomeCap, ds[melhor].nome);
    return ds[melhor].online ? 2 : 1;
  }
  if (ctx && ctx->shotCelNome[0]) {
    if (celIdDst && idCap > 0u) snprintf(celIdDst, idCap, "%s", "shot-cel");
    if (celNomeDst && nomeCap > 0u) snprintf(celNomeDst, nomeCap, "%s", ctx->shotCelNome);
    return 2;
  }
  return 0;
}

static int f10s_celular_ativo(const JsMotor *m) {
  const JsMembro *eu = (m && m->temSala) ? jsm_membro(m, m->eu) : NULL;
  return eu && eu->cel && eu->celOn;
}

static int f10s_qr_expirado(const F10UiCtx *ctx, uint64_t agoraMs) {
  Uint32 em;
  if (ctx && ctx->forcarQr == 2) return 1;
  if (ctx && ctx->genGuard.qr_valid && f10_qr_is_expired(&ctx->genGuard, agoraMs)) return 1;
  em = juntos_url_celular_em();
  if (em && juntos_url_celular()[0]) {
    Uint32 now32 = (ctx && ctx->agoraTick32) ? ctx->agoraTick32 : (Uint32)agoraMs;
    if ((uint32_t)(now32 - em) >= (uint32_t)F10_QR_TTL_MS) return 1;
  }
  return 0;
}

/* 0 = QR (L-06), 1 = QR vencido (L-07), 2 = Companion-first (L-08). */
static int f10s_conv_modo(const F10UiCtx *ctx, uint64_t agoraMs) {
  if (ctx && ctx->forcarQr == 2) return 1;
  if (ctx && !ctx->forcarQr &&
      (f10s_celular_ativo(juntos_motor()) || ctx->convCelNome[0] || ctx->shotCelNome[0])) return 2;
  if (f10s_qr_expirado(ctx, agoraMs)) return 1;
  return 0;
}

static void f10s_qr_solicitar_novo(F10UiCtx *ctx, uint64_t agoraMs) {
  uint32_t gen;
  unsigned srvGen;
  if (!ctx) return;
  ctx->convCelNome[0] = 0;
  f10_m10_reset(&ctx->qrSpin);
  gen = f10_qr_begin_request(&ctx->genGuard);
  juntos_pedir_celular();
  srvGen = juntos_qr_gen();
  if (srvGen > ctx->genGuard.qr_gen) {
    ctx->genGuard.qr_gen = srvGen;
    gen = srvGen;
  }
  if (juntos_url_celular()[0]) {
    f10_qr_accept_response(&ctx->genGuard, gen, agoraMs);
  }
}

static void f10s_enviar_companion(F10UiCtx *ctx, uint64_t agoraMs) {
  char celId[COMP_ID_MAX], celNome[COMP_NOME_MAX];
  if (!f10s_companion_obter_alvo(ctx, celId, sizeof celId, celNome, sizeof celNome) ||
      !companion_chamar_celular(celId, COMP_MOTIVO_SALA) ||
      !juntos_pedir_celular_para(celId, celNome)) {
    ctx->forcarQr = 1;
    f10s_qr_solicitar_novo(ctx, agoraMs);
    return;
  }
  f10_focus_copy_str(ctx->convCelNome, sizeof ctx->convCelNome, celNome);
  ctx->convCelDesde = agoraMs;
  ctx->forcarQr = 0;
  ctx->genGuard.qr_valid = 0;
}

static GLuint f10s_qr_textura(const char *u, int vencido, uint32_t gen) {
  Qr q;
  int lado, x, y;
  unsigned char *px;
  unsigned char bg[3], ink[3];
  float pr, pg, pb, pa, ir, ig, ib, ia, inkA;
  if (!u || !u[0]) return 0;
  if (f10s_tex_qr && f10s_tex_qr_vencido == vencido && f10s_tex_qr_gen == gen &&
      !strcmp(f10s_tex_qr_url, u)) {
    return f10s_tex_qr;
  }
  if (!qr_gerar(&q, u)) return 0;
  f10s_unpack_tok(NV_C_QR_PAPER, &pr, &pg, &pb, &pa);
  f10s_unpack_tok(NV_C_QR_INK, &ir, &ig, &ib, &ia);
  (void)pa;
  (void)ia;
  bg[0] = (unsigned char)(pr * 255.0f + 0.5f);
  bg[1] = (unsigned char)(pg * 255.0f + 0.5f);
  bg[2] = (unsigned char)(pb * 255.0f + 0.5f);
  inkA = vencido ? 0.24f : 1.0f;
  ink[0] = (unsigned char)((pr * (1.0f - inkA) + ir * inkA) * 255.0f + 0.5f);
  ink[1] = (unsigned char)((pg * (1.0f - inkA) + ig * inkA) * 255.0f + 0.5f);
  ink[2] = (unsigned char)((pb * (1.0f - inkA) + ib * inkA) * 255.0f + 0.5f);
  lado = q.lado;
  px = (unsigned char *)malloc((size_t)lado * (size_t)lado * 3u);
  if (!px) return 0;
  for (y = 0; y < lado; y++) {
    for (x = 0; x < lado; x++) {
      size_t k = ((size_t)y * (size_t)lado + (size_t)x) * 3u;
      int dark = qr_modulo(&q, x, y);
      px[k]     = dark ? ink[0] : bg[0];
      px[k + 1] = dark ? ink[1] : bg[1];
      px[k + 2] = dark ? ink[2] : bg[2];
    }
  }
  if (!f10s_tex_qr) glGenTextures(1, &f10s_tex_qr);
  glBindTexture(GL_TEXTURE_2D, f10s_tex_qr);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lado, lado, 0, GL_RGB, GL_UNSIGNED_BYTE, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);
  free(px);
  if (u != f10s_tex_qr_url) snprintf(f10s_tex_qr_url, sizeof f10s_tex_qr_url, "%s", u);
  f10s_tex_qr_vencido = vencido;
  f10s_tex_qr_gen = gen;
  return f10s_tex_qr;
}

/* ---- Construcao das listas de foco estavel por ID ------------------------ */
static int f10s_sala_build_items(const F10UiCtx *ctx, const JsMotor *m,
                                 F10FocusItem *items, int *nSeatsOut, int *nActsOut,
                                 int32_t *prefSafeOut) {
  int k = 0, i;
  int nm = (m && m->sala.n > 0) ? (m->sala.n < F10_UI_SEATS_MAX ? m->sala.n : F10_UI_SEATS_MAX) : 0;
  int host = juntos_sou_anfitriao();
  int t28b = f10s_t28b();
  int semLocal = f10s_local_sem_fonte(ctx, m);
  int nSeats = 0, nActs = 0;

  /* Fileira 0: lugares (3 lugares de 232 px no padrao 2 membros + 1 livre) */
  if (!t28b && !ctx->plateia) {
    for (i = 0; i < nm && k < F10S_MAX_ITEMS; i++) {
      memset(&items[k], 0, sizeof items[k]);
      items[k].kind = F10_FK_MEMBER;
      items[k].action_id = F10_ACT_NONE;
      f10_focus_copy_str(items[k].member_id, sizeof items[k].member_id, m->sala.m[i].id);
      items[k].enabled = 1;
      items[k].destructive = 0;
      k++;
      nSeats++;
    }
    if (nm < F10_UI_SEATS_MAX && k < F10S_MAX_ITEMS) {
      memset(&items[k], 0, sizeof items[k]);
      items[k].kind = F10_FK_ACTION;
      items[k].action_id = F10_ACT_CONVIDAR;
      items[k].enabled = 1;
      items[k].destructive = 0;
      k++;
      nSeats++;
    }
  }

  /* Fileira 1: acoes na base da Ilha */
  if (t28b) {
    memset(&items[k], 0, sizeof items[k]);
    items[k].kind = F10_FK_ACTION;
    items[k].action_id = F10_ACT_TENTAR_NOVO;
    items[k].enabled = 1;
    items[k].destructive = 0;
    k++; nActs++;

    memset(&items[k], 0, sizeof items[k]);
    items[k].kind = F10_FK_ACTION;
    items[k].action_id = F10_ACT_SAIR_SALA;
    items[k].enabled = 1;
    items[k].destructive = 1;
    k++; nActs++;
  } else {
    if (semLocal) {
      memset(&items[k], 0, sizeof items[k]);
      items[k].kind = F10_FK_ACTION;
      items[k].action_id = F10_ACT_ESCOLHER_FONTE;
      items[k].enabled = 1;
      items[k].destructive = 0;
      k++; nActs++;
    } else if (host) {
      memset(&items[k], 0, sizeof items[k]);
      items[k].kind = F10_FK_ACTION;
      items[k].action_id = F10_ACT_COMECAR;
      items[k].enabled = 1;
      items[k].destructive = 0;
      k++; nActs++;
    }
    if (ctx->plateia || nm >= F10_UI_SEATS_MAX) {
      memset(&items[k], 0, sizeof items[k]);
      items[k].kind = F10_FK_ACTION;
      items[k].action_id = F10_ACT_CONVIDAR;
      items[k].enabled = 1;
      items[k].destructive = 0;
      k++; nActs++;
    }
    if (host) {
      memset(&items[k], 0, sizeof items[k]);
      items[k].kind = F10_FK_ACTION;
      items[k].action_id = F10_ACT_AJUSTES;
      items[k].enabled = 1;
      items[k].destructive = 0;
      k++; nActs++;
    }
    memset(&items[k], 0, sizeof items[k]);
    items[k].kind = F10_FK_ACTION;
    items[k].action_id = host ? F10_ACT_ENCERRAR_SALA : F10_ACT_SAIR_SALA;
    items[k].enabled = 1;
    items[k].destructive = 1;
    k++; nActs++;
  }

  if (nSeatsOut) *nSeatsOut = nSeats;
  if (nActsOut) *nActsOut = nActs;
  if (prefSafeOut) {
    *prefSafeOut = t28b ? F10_ACT_TENTAR_NOVO
                        : semLocal ? F10_ACT_ESCOLHER_FONTE
                        : ctx->plateia && host ? F10_ACT_COMECAR : F10_ACT_CONVIDAR;
  }
  return k;
}

static int f10s_ajustes_build_items(const F10UiCtx *ctx, F10FocusItem *items) {
  static const int32_t IDS[6] = {
    F10_ACT_ESCOLHER_TITULO,
    F10_ACT_ESCOLHER_FONTE,
    F10_ACT_ESPERA_CHEGADA,
    F10_ACT_CONTROLE,
    F10_ACT_ENTRAR_CODIGO,
    F10_ACT_ARTE_FUNDO
  };
  const JsMotor *m = juntos_motor();
  int i, vid = f10s_vidro(ctx), host = juntos_sou_anfitriao();
  for (i = 0; i < 6; i++) {
    memset(&items[i], 0, sizeof items[i]);
    items[i].kind = F10_FK_ACTION;
    items[i].action_id = IDS[i];
    /* Arte so pode ser desligada em Solido; espera/controle sao do anfitriao. */
    items[i].enabled = (i == 0 && (!m || !m->sala.trocaManual || (!host && m->sala.controleAnf))) ||
                       (i == 5 && vid) || ((i == 2 || i == 3) && !host) ? 0 : 1;
    items[i].destructive = 0;
  }
  return 6;
}

static int f10s_convite_build_items(const F10UiCtx *ctx, const JsMotor *m,
                                    uint64_t agoraMs, F10FocusItem *items,
                                    int32_t *prefSafeOut) {
  int k = 0, i;
  int modo = f10s_conv_modo(ctx, agoraMs);
  char celId[COMP_ID_MAX], celNome[COMP_NOME_MAX];
  int temCel = f10s_companion_obter_alvo(ctx, celId, sizeof celId, celNome, sizeof celNome);
  (void)m;

  if (modo == 1) {
    memset(&items[k], 0, sizeof items[k]);
    items[k].kind = F10_FK_ACTION;
    items[k].action_id = F10_ACT_GERAR_OUTRO_QR;
    items[k].enabled = 1;
    k++;
  }
  if (modo == 2) {
    memset(&items[k], 0, sizeof items[k]);
    items[k].kind = F10_FK_ACTION;
    items[k].action_id = F10_ACT_USAR_QR;
    items[k].enabled = 1;
    k++;
  } else if (temCel) {
    memset(&items[k], 0, sizeof items[k]);
    items[k].kind = F10_FK_ACTION;
    items[k].action_id = F10_ACT_ENVIAR_CELULAR;
    items[k].enabled = 1;
    k++;
  }

  for (i = 0; ctx && i < ctx->nAmigos && k < F10S_MAX_ITEMS; i++) {
    memset(&items[k], 0, sizeof items[k]);
    items[k].kind = F10_FK_FRIEND;
    items[k].action_id = i;
    f10_focus_copy_str(items[k].member_id, sizeof items[k].member_id, ctx->amigos[i].id);
    items[k].enabled = 1;
    k++;
  }

  if (prefSafeOut) {
    if (modo == 1) *prefSafeOut = F10_ACT_GERAR_OUTRO_QR;
    else if (modo == 2) *prefSafeOut = F10_ACT_USAR_QR;
    else if (temCel) *prefSafeOut = F10_ACT_ENVIAR_CELULAR;
    else *prefSafeOut = F10_ACT_NONE;
  }
  return k;
}

static void f10s_convite_foco_inicial(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  F10FocusItem items[F10S_MAX_ITEMS];
  int32_t prefSafe = F10_ACT_NONE;
  int n = f10s_convite_build_items(ctx, m, agoraMs, items, &prefSafe);
  int modo = f10s_conv_modo(ctx, agoraMs);
  int i, j, idx = -1;
  if (n <= 0) {
    memset(&ctx->focoConvite, 0, sizeof ctx->focoConvite);
    return;
  }
  if (modo == 1) {
    for (i = 0; i < n; i++) {
      if (items[i].kind == F10_FK_ACTION && items[i].action_id == F10_ACT_GERAR_OUTRO_QR) {
        idx = i;
        break;
      }
    }
  } else {
    /* L-06 / L-08: primeiro amigo ainda fora da sala (ex.: Bia). */
    for (i = 0; i < n; i++) {
      if (items[i].kind == F10_FK_FRIEND) {
        int dentro = 0;
        for (j = 0; m && j < m->sala.n; j++) {
          if (!strcmp(m->sala.m[j].id, items[i].member_id)) dentro = 1;
        }
        if (!dentro) { idx = i; break; }
      }
    }
    if (idx < 0) {
      for (i = 0; i < n; i++) {
        if (items[i].kind == F10_FK_FRIEND) { idx = i; break; }
      }
    }
  }
  if (idx < 0) idx = f10_focus_resolve(items, n, NULL, prefSafe);
  if (idx >= 0) f10_focus_capture(&ctx->focoConvite, items, n, idx);
}

static int f10s_cinema_build_items(const JsMotor *m, F10FocusItem *items) {
  int k = 0;
  int pausado = m && m->sala.rel.estado == JSE_PAUSADO;
  memset(&items[k], 0, sizeof items[k]);
  items[k].kind = F10_FK_ACTION;
  items[k].action_id = F10_ACT_ASSISTIR;
  items[k].enabled = 1;
  k++;
  if (juntos_pode_controlar() || !pausado) {
    memset(&items[k], 0, sizeof items[k]);
    items[k].kind = F10_FK_ACTION;
    items[k].action_id = !juntos_pode_controlar() ? F10_ACT_PEDIR_PAUSA
                       : pausado ? F10_ACT_CONTINUAR : F10_ACT_PAUSAR;
    items[k].enabled = 1;
    k++;
  }
  return k;
}

static void f10s_abrir_ajustes(F10UiCtx *ctx, uint64_t agoraMs) {
  F10FocusItem items[6];
  int n = f10s_ajustes_build_items(ctx, items);
  f10_focus_capture(&ctx->focoAjustes, items, n, 0); /* Escolher titulo (L-02) */
  ctx->camada = F10_CAM_AJUSTES;
  ctx->camadaVisual = F10_CAM_AJUSTES;
  f10_surf_open(&ctx->surfAjustes, agoraMs);
  f10_open_guard_begin_open(&ctx->navGuard);
}

static void f10s_abrir_convite(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  int modo;
  f10s_carregar_amigos(ctx);
  /* A captura já recebeu o estado e o QR da fixture, sem um canal Companion. */
  if (ctx->forcarQr != 2 && !ctx->shotCelNome[0]) ctx->forcarQr = 0;
  ctx->mostrarConvite = 1;
  ctx->convCelNome[0] = 0;
  ctx->convCelAtivo = f10s_celular_ativo(m);
  if (ctx->convCelAtivo) ctx->forcarQr = 0;
  if (!ctx->shotCelNome[0] && !ctx->forcarQr && !ctx->convCelAtivo &&
      f10s_companion_obter_alvo(ctx, NULL, 0, NULL, 0) == 2)
    f10s_enviar_companion(ctx, agoraMs);
  modo = f10s_conv_modo(ctx, agoraMs);
  if (modo == 1) {
    /* L-07 (N04) / Codex P2-1: preserva estado vencido ao reabrir sem reiniciar TTL! */
    ctx->forcarQr = 2;
    ctx->genGuard.qr_valid = 0;
  } else if (modo == 0 && !juntos_url_celular()[0] && !ctx->forcarQr) {
    f10s_qr_solicitar_novo(ctx, agoraMs);
  } else if (modo == 0 && !ctx->genGuard.qr_valid && juntos_url_celular()[0]) {
    /* Codex P2-1: reconstroi a emissao original sem reiniciar os 10 minutos de TTL. */
    Uint32 em = juntos_url_celular_em();
    Uint32 now32 = ctx->agoraTick32 ? ctx->agoraTick32 : (Uint32)agoraMs;
    uint32_t elapsed = em ? (uint32_t)(now32 - em) : 0u;
    if (elapsed >= (uint32_t)F10_QR_TTL_MS) {
      ctx->forcarQr = 2;
      ctx->genGuard.qr_valid = 0;
    } else {
      uint64_t origIssued = (agoraMs > (uint64_t)elapsed) ? (agoraMs - (uint64_t)elapsed) : 0u;
      unsigned srvGen = juntos_qr_gen();
      if (srvGen > ctx->genGuard.qr_gen) ctx->genGuard.qr_gen = srvGen;
      f10_qr_accept_response(&ctx->genGuard, ctx->genGuard.qr_gen, origIssued);
    }
  }
  f10s_convite_foco_inicial(ctx, m, agoraMs);
  f10_surf_open(&ctx->surfConvite, agoraMs);
  f10_open_guard_begin_open(&ctx->navGuard);
}

static void f10s_abrir_trocar_sala(F10UiCtx *ctx, uint64_t agoraMs) {
  ctx->camada = F10_CAM_SAIR_ENTRAR;
  ctx->camadaVisual = F10_CAM_SAIR_ENTRAR;
  /* L-04: comeca SEMPRE em "Ficar nesta sala" (indice 0). */
  ctx->focoPergunta = 0;
  f10_surf_open(&ctx->surfPergunta, agoraMs);
  f10_open_guard_begin_open(&ctx->navGuard);
}

static void f10s_abrir_perguntar_sair(F10UiCtx *ctx, uint64_t agoraMs) {
  ctx->camada = F10_CAM_SAIR;
  ctx->camadaVisual = F10_CAM_SAIR;
  /* Comeca SEMPRE na acao segura "Ficar" (indice 0). */
  ctx->focoPergunta = 0;
  f10_surf_open(&ctx->surfPergunta, agoraMs);
  f10_open_guard_begin_open(&ctx->navGuard);
}

static void f10s_abrir_fontes(F10UiCtx *ctx, uint64_t agoraMs, int deEscolherFonte) {
  ctx->mostrarConvite = 0;
  ctx->pediuFontes = 1;
  ctx->retornarFocoEscolherFonte = deEscolherFonte ? 1 : 0;
  f10_surf_open(&ctx->surfFontes, agoraMs);
  if (ctx->host.abrir_fontes) ctx->host.abrir_fontes(ctx->host.u);
}

static void f10s_iniciar_m6(F10UiCtx *ctx, uint64_t agoraMs) {
  if (!ctx || ctx->cinemaStartMs > 0u) return;
  ctx->cinemaStartMs = agoraMs ? agoraMs : 1u;
  f10_m6_queue_begin(&ctx->cinemaQueue);
}

static void f10s_iniciar_contagem(F10UiCtx *ctx, uint64_t deadlineMs, uint64_t agoraMs) {
  if (!ctx) return;
  ctx->mostrarConvite = 0;
  /* A folha aberta fecha de volta na ilha enquanto a cena passa para a contagem. */
  (void)f10_surf_close(&ctx->surfAjustes, agoraMs, f10s_reduzido(ctx));
  (void)f10_surf_close(&ctx->surfConvite, agoraMs, f10s_reduzido(ctx));
  (void)f10_surf_close(&ctx->surfPergunta, agoraMs, f10s_reduzido(ctx));
  f10_open_guard_reset(&ctx->navGuard);
  f10_cd_start(&ctx->countdown, deadlineMs, agoraMs);
  ctx->cdEnterMs = agoraMs;
  ctx->cdSwapMs = 0u;
  ctx->cdOldDigit = ctx->countdown.last_digit;
  ctx->cdExitMs = 0u;
  if (ctx->countdown.reveal_cinema) {
    F10FocusItem ci[2];
    int cn = f10s_cinema_build_items(NULL, ci);
    ctx->cinemaAtivo = 1;
    ctx->cinemaStartMs = 0u;
    ctx->camada = F10_CAM_SALA;
    ctx->camadaVisual = F10_CAM_SALA;
    if (cn > 0) f10_focus_capture(&ctx->focoSala, ci, cn, 0);
  } else {
    ctx->camada = F10_CAM_CONTAGEM;
    ctx->camadaVisual = F10_CAM_CONTAGEM;
  }
}

/* Retorna a superficie ativa que participa da guarda de abertura. */
static F10Surface *f10s_surf_ativa(F10UiCtx *ctx) {
  if (!ctx) return NULL;
  if (ctx->camada == F10_CAM_SAIR_ENTRAR || ctx->camada == F10_CAM_SAIR) return &ctx->surfPergunta;
  if (ctx->camada == F10_CAM_AJUSTES) return &ctx->surfAjustes;
  if (ctx->camada == F10_CAM_SALA && ctx->mostrarConvite) return &ctx->surfConvite;
  if (ctx->camada == F10_CAM_SALA && !ctx->cinemaAtivo) return &ctx->surfSala;
  return NULL;
}

/* ---- Aplicacao de direcao (usada tanto ao vivo quanto no flush do guard) - */
static void f10s_aplicar_dir_sala(F10UiCtx *ctx, const JsMotor *m, F10Dir dir) {
  F10FocusItem items[F10S_MAX_ITEMS];
  int nSeats = 0, nActs = 0, total;
  int32_t prefSafe = F10_ACT_CONVIDAR;
  int cur, next;

  if (ctx->cinemaAtivo) {
    total = f10s_cinema_build_items(m, items);
    cur = f10_focus_resolve(items, total, &ctx->focoSala, F10_ACT_ASSISTIR);
    if (cur < 0) return;
    next = cur;
    if (dir == F10_DIR_LEFT && cur > 0) next = cur - 1;
    else if (dir == F10_DIR_RIGHT && cur + 1 < total) next = cur + 1;
    f10_focus_capture(&ctx->focoSala, items, total, next);
    return;
  }

  total = f10s_sala_build_items(ctx, m, items, &nSeats, &nActs, &prefSafe);
  if (total <= 0) return;
  cur = f10_focus_resolve(items, total, &ctx->focoSala, prefSafe);
  if (cur < 0) return;
  next = cur;

  if (cur < nSeats) {
    /* Fileira de lugares */
    if (dir == F10_DIR_LEFT) {
      int j = cur - 1;
      while (j >= 0 && !items[j].enabled) j--;
      if (j >= 0) next = j;
    } else if (dir == F10_DIR_RIGHT) {
      int j = cur + 1;
      while (j < nSeats && !items[j].enabled) j++;
      if (j < nSeats) next = j;
    } else if (dir == F10_DIR_DOWN && nActs > 0) {
      /* Vertical mantem a coluna mais proxima. */
      float sx = ((float)cur + 0.5f) / (float)nSeats;
      float bestDist = 999.0f;
      int j;
      for (j = 0; j < nActs; j++) {
        int idx = nSeats + j;
        float ax, d;
        if (!items[idx].enabled) continue;
        ax = ((float)j + 0.5f) / (float)nActs;
        d = fabsf(ax - sx);
        if (d < bestDist) { bestDist = d; next = idx; }
      }
    }
  } else {
    /* Fileira de acoes na base */
    int col = cur - nSeats;
    if (dir == F10_DIR_LEFT) {
      int j = cur - 1;
      while (j >= nSeats && !items[j].enabled) j--;
      if (j >= nSeats) next = j;
    } else if (dir == F10_DIR_RIGHT) {
      int j = cur + 1;
      while (j < total && !items[j].enabled) j++;
      if (j < total) next = j;
    } else if (dir == F10_DIR_UP && nSeats > 0) {
      float ax = ((float)col + 0.5f) / (float)(nActs > 0 ? nActs : 1);
      float bestDist = 999.0f;
      int j;
      for (j = 0; j < nSeats; j++) {
        float sx, d;
        if (!items[j].enabled) continue;
        sx = ((float)j + 0.5f) / (float)nSeats;
        d = fabsf(sx - ax);
        if (d < bestDist) { bestDist = d; next = j; }
      }
    }
  }

  f10_focus_capture(&ctx->focoSala, items, total, next);
}

static void f10s_aplicar_dir_ajustes(F10UiCtx *ctx, const JsMotor *m, F10Dir dir) {
  F10FocusItem items[6];
  int n = f10s_ajustes_build_items(ctx, items);
  int cur = f10_focus_resolve(items, n, &ctx->focoAjustes, F10_ACT_ESCOLHER_TITULO);
  int j;
  if (cur < 0) return;

  if (dir == F10_DIR_UP) {
    for (j = cur - 1; j >= 0; j--) {
      if (items[j].enabled) { cur = j; break; }
    }
    f10_focus_capture(&ctx->focoAjustes, items, n, cur);
  } else if (dir == F10_DIR_DOWN) {
    for (j = cur + 1; j < n; j++) {
      if (items[j].enabled) { cur = j; break; }
    }
    f10_focus_capture(&ctx->focoAjustes, items, n, cur);
  } else if (dir == F10_DIR_LEFT || dir == F10_DIR_RIGHT) {
    int32_t act = items[cur].action_id;
    if (act == F10_ACT_ESPERA_CHEGADA && m && !f10s_t28a() && !f10s_t28b()) {
      juntos_definir_espera(f10s_prox_espera(m));
    } else if (act == F10_ACT_CONTROLE && m && !f10s_t28a() && !f10s_t28b()) {
      juntos_controle_anfitriao(!m->sala.controleAnf);
    } else if (act == F10_ACT_ARTE_FUNDO && !f10s_vidro(ctx)) {
      ctx->arteFundoSolido = !ctx->arteFundoSolido;
      if (ctx->arteFundoSolido) ctx->pushInSec = 0.0;
    }
  }
}

static void f10s_aplicar_dir_convite(F10UiCtx *ctx, const JsMotor *m,
                                     uint64_t agoraMs, F10Dir dir) {
  F10FocusItem items[F10S_MAX_ITEMS];
  int32_t prefSafe = F10_ACT_NONE;
  int n = f10s_convite_build_items(ctx, m, agoraMs, items, &prefSafe);
  int cur = f10_focus_resolve(items, n, &ctx->focoConvite, prefSafe);
  int j;
  if (cur < 0) return;
  if (dir == F10_DIR_UP) {
    for (j = cur - 1; j >= 0; j--) {
      if (items[j].enabled) { cur = j; break; }
    }
    f10_focus_capture(&ctx->focoConvite, items, n, cur);
  } else if (dir == F10_DIR_DOWN) {
    for (j = cur + 1; j < n; j++) {
      if (items[j].enabled) { cur = j; break; }
    }
    f10_focus_capture(&ctx->focoConvite, items, n, cur);
  }
}

static void f10s_aplicar_dir(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs, F10Dir dir) {
  if (dir == F10_DIR_NONE) return;
  if (ctx->camada == F10_CAM_SAIR_ENTRAR || ctx->camada == F10_CAM_SAIR) {
    if (dir == F10_DIR_LEFT) ctx->focoPergunta = 0;
    else if (dir == F10_DIR_RIGHT) ctx->focoPergunta = 1;
  } else if (ctx->camada == F10_CAM_AJUSTES) {
    f10s_aplicar_dir_ajustes(ctx, m, dir);
  } else if (ctx->camada == F10_CAM_SALA && ctx->mostrarConvite) {
    f10s_aplicar_dir_convite(ctx, m, agoraMs, dir);
  } else if (ctx->camada == F10_CAM_SALA) {
    f10s_aplicar_dir_sala(ctx, m, dir);
  }
}

/* ---- Ciclo de vida (f10_sala_init / abrir / fechar / retorno_fontes) ----- */
static int f10s_status_id(const F10UiCtx *ctx, const JsMotor *m) {
  int i, prontos = 0, semOutro = 0;
  if (f10s_t28b()) return 10;
  if (f10s_t28a()) return 9;
  if (f10s_local_sem_fonte(ctx, m)) return 12;
  if (!m) return 0;
  for (i = 0; i < m->sala.n; i++) {
    if (f10s_membro_sem_fonte(ctx, m, &m->sala.m[i])) semOutro++;
    else if (f10s_membro_pronto(&m->sala.m[i])) prontos++;
  }
  if (semOutro > 0) return 11;
  if (prontos == m->sala.n && m->sala.n > 0) return 2;
  return 100 + prontos * 8 + m->sala.n;
}

/* Centro do lugar `i` na fileira, contado do meio da ilha. Com a sala cheia nao
 * ha lugar livre; na queda ele continua a vista, sem receber foco (L-10). */
static float f10s_lugar_x(int nm, int i, float *largura) {
  int vis = nm < F10_UI_SEATS_MAX ? nm + 1 : F10_UI_SEATS_MAX;
  float w = vis <= 3 ? 232.0f : 696.0f / (float)vis;
  if (largura) *largura = w;
  return ((float)i + 0.5f - (float)vis * 0.5f) * w;
}

/* Casa os lugares de antes com a sala de agora pelo id. */
static int f10s_lugares_mudaram(const F10UiCtx *ctx, const JsMotor *m, int nm) {
  int i, mudou = ctx->seatVis != (nm < F10_UI_SEATS_MAX ? nm + 1 : F10_UI_SEATS_MAX);
  for (i = 0; i < nm; i++) mudou |= strcmp(ctx->seatMemberId[i], m->sala.m[i].id) != 0;
  return mudou;
}

static void f10s_lugares_casar(F10UiCtx *ctx, const JsMotor *m, int nm, int red) {
  char ids[F10_UI_SEATS_MAX][JSP_ID];
  F10SeatAnim an[F10_UI_SEATS_MAX];
  F10Spinner sp[F10_UI_SEATS_MAX];
  JsMembro cop[F10_UI_SEATS_MAX];
  double fo[F10_UI_SEATS_MAX];
  float x[F10_UI_SEATS_MAX], vx[F10_UI_SEATS_MAX];
  int usado[F10_UI_SEATS_MAX] = { 0 }, i, j;
  const int vis = nm < F10_UI_SEATS_MAX ? nm + 1 : F10_UI_SEATS_MAX, visAnt = ctx->seatVis;
  if (!f10s_lugares_mudaram(ctx, m, nm)) return;
  ctx->seatVis = vis;
  memcpy(ids, ctx->seatMemberId, sizeof ids);
  memcpy(an, ctx->seatAnim, sizeof an);
  memcpy(sp, ctx->seatSpin, sizeof sp);
  memcpy(cop, ctx->seatCopia, sizeof cop);
  memcpy(fo, ctx->seatFocus, sizeof fo);
  memcpy(x, ctx->seatX, sizeof x);
  memcpy(vx, ctx->seatVx, sizeof vx);
  for (i = 0; i < F10_UI_SEATS_MAX; i++) {
    const char *id = i < nm ? m->sala.m[i].id : "";
    f10_focus_copy_str(ctx->seatMemberId[i], sizeof ctx->seatMemberId[i], id);
    for (j = 0; i < vis && j < visAnt; j++)
      if (!usado[j] && !strcmp(ids[j], id)) break;
    if (i < vis && j < visAnt) {
      usado[j] = 1;
      ctx->seatAnim[i] = an[j];
      ctx->seatSpin[i] = sp[j];
      ctx->seatFocus[i] = fo[j];
      ctx->seatX[i] = x[j];
      ctx->seatVx[i] = vx[j];
      continue;
    }
    ctx->seatAnim[i] = (F10SeatAnim){ red ? (double)F10_FADE : 0.0, i < vis };
    f10_m10_reset(&ctx->seatSpin[i]);
    ctx->seatFocus[i] = 0.0;
    ctx->seatX[i] = f10s_lugar_x(nm, i, NULL);
    ctx->seatVx[i] = 0.0f;
  }
  for (j = 0; j < visAnt && !red; j++) {
    if (usado[j]) continue;
    ctx->seatSaiu = cop[j];
    ctx->seatSaiuVazio = !ids[j][0];
    ctx->seatSaiuX = x[j];
    ctx->seatSaiuA = (float)f10_m3_eval(&an[j], red).alpha;
  }
}

void f10_sala_init(F10UiCtx *ctx) {
  F10UiHost savedHost;
  int i;
  if (!ctx) return;
  savedHost = ctx->host;
  memset(ctx, 0, sizeof *ctx);
  ctx->host = savedHost;
  ctx->vidro = savedHost.vidro ? savedHost.vidro(savedHost.u) : ajustes_vidro();
  ctx->reduzido = savedHost.reduzido ? savedHost.reduzido(savedHost.u) : ajustes_animacoes_reduzidas_usuario();
  ctx->statusFrozenS = -1;
  f10_gen_init(&ctx->genGuard);
  f10_open_guard_reset(&ctx->navGuard);
  f10_cd_reset(&ctx->countdown);
  f10_m4_init(&ctx->statusSwap, 0);
  f10_surf_reset(&ctx->surfSala);
  f10_surf_reset(&ctx->surfAjustes);
  f10_surf_reset(&ctx->surfConvite);
  f10_surf_reset(&ctx->surfPergunta);
  f10_surf_reset(&ctx->surfFontes);
  f10_surf_reset(&ctx->surfT39);
  f10_m10_reset(&ctx->reconSpin);
  for (i = 0; i < F10_UI_SEATS_MAX; i++) {
    f10_m10_reset(&ctx->seatSpin[i]);
  }
}

void f10_sala_abrir(F10UiCtx *ctx, uint64_t agoraMs) {
  F10FocusItem items[F10S_MAX_ITEMS];
  int nSeats = 0, nActs = 0, n;
  int32_t prefSafe = F10_ACT_CONVIDAR;
  int idx;
  const JsMotor *m = juntos_motor();
  if (!ctx) return;
  ctx->agoraMs = agoraMs;
  ctx->vidro = f10s_vidro(ctx);
  ctx->reduzido = f10s_reduzido(ctx);
  ctx->lobbyAberto = 1;
  ctx->escolhendoFilme = 0;
  ctx->mostrarConvite = 0;
  ctx->conviteSobrePlayer = 0;
  ctx->cinemaAtivo = 0;
  ctx->cinemaStartMs = 0u;
  ctx->statusFrozenS = -1;
  ctx->t39Ativo = 0;
  f10_surf_reset(&ctx->surfT39);
  f10_surf_reset(&ctx->surfAjustes);
  f10_surf_reset(&ctx->surfConvite);
  f10_surf_reset(&ctx->surfPergunta);
  f10_surf_reset(&ctx->surfFontes);
  f10_cd_reset(&ctx->countdown);
  ctx->camada = F10_CAM_SALA;
  ctx->camadaVisual = F10_CAM_SALA;
  f10_surf_open(&ctx->surfSala, agoraMs);
  f10_open_guard_begin_open(&ctx->navGuard);

  /* Foco inicial canonico da Sala (L-01: Convidar; L-10: Tentar de novo; L-12: Escolher fonte). */
  n = f10s_sala_build_items(ctx, m, items, &nSeats, &nActs, &prefSafe);
  idx = f10_focus_resolve(items, n, ctx->focoSala.valid ? &ctx->focoSala : NULL, prefSafe);
  if (idx >= 0) f10_focus_capture(&ctx->focoSala, items, n, idx);

  /* Membros ja presentes na abertura iniciam assentados (M3 anima chegadas futuras). */
  {
    int i, nm = (m && m->sala.n > 0) ? (m->sala.n < F10_UI_SEATS_MAX ? m->sala.n : F10_UI_SEATS_MAX) : 0;
    double lim = ctx->reduzido ? (double)F10_FADE : (double)F10_M3_TOTAL_MS;
    for (i = 0; i < F10_UI_SEATS_MAX; i++) {
      if (m && i < nm) {
        f10_focus_copy_str(ctx->seatMemberId[i], sizeof ctx->seatMemberId[i], m->sala.m[i].id);
        ctx->seatAnim[i].present = 1;
        ctx->seatAnim[i].t_ms = lim;
      } else if (i == nm && nm < F10_UI_SEATS_MAX) {
        ctx->seatMemberId[i][0] = '\0';
        ctx->seatAnim[i].present = 1;
        ctx->seatAnim[i].t_ms = lim;
      } else {
        ctx->seatMemberId[i][0] = '\0';
        ctx->seatAnim[i].present = 0;
        ctx->seatAnim[i].t_ms = 0.0;
      }
      if (m && i < nm) ctx->seatCopia[i] = m->sala.m[i];
      ctx->seatX[i] = f10s_lugar_x(nm, i, NULL);
      ctx->seatVx[i] = 0.0f;
      ctx->seatSaiuA = 0.0f;
      f10_m10_reset(&ctx->seatSpin[i]);
      if (m && i < nm && f10s_membro_pronto(&m->sala.m[i])) f10_m10_assentar(&ctx->seatSpin[i]);
    }
    ctx->seatVis = nm < F10_UI_SEATS_MAX ? nm + 1 : F10_UI_SEATS_MAX;
    ctx->seatPend = 0;
    ctx->seatFunde = 1.0f;
    ctx->rotuloJuntos = f10s_todos_prontos(ctx, m) ? 1.0f : 0.0f;
    f10_m4_init(&ctx->statusSwap, f10s_status_id(ctx, m));
  }
}

void f10_sala_fechar(F10UiCtx *ctx) {
  int i;
  if (!ctx) return;
  ctx->camada = F10_CAM_NADA;
  ctx->camadaVisual = F10_CAM_NADA;
  ctx->lobbyAberto = 0;
  ctx->escolhendoFilme = 0;
  ctx->mostrarConvite = 0;
  ctx->forcarQr = ctx->convCelAtivo = 0;
  ctx->convCelNome[0] = 0;
  ctx->conviteSobrePlayer = 0;
  ctx->arteFundoSolido = 0;
  ctx->artFade = f10_m14_at(0);
  ctx->pushInSec = 0.0;
  ctx->retornarFocoEscolherFonte = 0;
  ctx->t38SemFonteLocal = 0;
  ctx->t38NenhumaFonte = 0;
  ctx->statusFrozenS = -1;
  ctx->cinemaAtivo = 0;
  ctx->cinemaStartMs = 0u;
  ctx->nAmigos = 0;
  memset(ctx->amigos, 0, sizeof ctx->amigos);
  memset(&ctx->focoSala, 0, sizeof ctx->focoSala);
  memset(&ctx->focoAjustes, 0, sizeof ctx->focoAjustes);
  memset(&ctx->focoConvite, 0, sizeof ctx->focoConvite);
  memset(&ctx->cinemaQueue, 0, sizeof ctx->cinemaQueue);
  memset(ctx->seatMemberId, 0, sizeof ctx->seatMemberId);
  memset(ctx->seatAnim, 0, sizeof ctx->seatAnim);
  memset(ctx->seatFocus, 0, sizeof ctx->seatFocus);
  for (i = 0; i < F10_UI_SEATS_MAX; i++) f10_m10_reset(&ctx->seatSpin[i]);
  f10_m10_reset(&ctx->reconSpin);
  f10_surf_reset(&ctx->surfSala);
  f10_surf_reset(&ctx->surfAjustes);
  f10_surf_reset(&ctx->surfConvite);
  f10_surf_reset(&ctx->surfPergunta);
  f10_surf_reset(&ctx->surfFontes);
  f10_open_guard_reset(&ctx->navGuard);
  f10_cd_reset(&ctx->countdown);
  f10_gen_next_session(&ctx->genGuard);
  ctx->pediuReproduzir = 0;
  ctx->pediuFecharPlayer = 0;
  ctx->pediuEscolherFilme = 0;
  ctx->pediuFontes = 0;
  ctx->pediuGrupo = 0;
}

void f10_sala_retorno_fontes(F10UiCtx *ctx, uint64_t agoraMs) {
  const JsMotor *m;
  int fontesDaSala;
  if (!ctx) return;
  ctx->agoraMs = agoraMs;
  fontesDaSala = ctx->surfFontes.active;
  if (fontesDaSala) {
    f10_surf_close(&ctx->surfFontes, agoraMs, f10s_reduzido(ctx));
  }
  /* A folha também pode nascer do player. Nesse caminho não há superfície
   * L-13 para fechar nem lobby para reabrir: devolver SALA aqui deixava um
   * lobby invisível capturando OK/setas enquanto o player continuava desenhado. */
  if (!fontesDaSala) return;
  ctx->camada = F10_CAM_SALA;
  ctx->camadaVisual = F10_CAM_SALA;
  m = juntos_motor();
  if (ctx->retornarFocoEscolherFonte) {
    F10FocusItem items[F10S_MAX_ITEMS];
    int nSeats = 0, nActs = 0, n, i;
    int32_t prefSafe = F10_ACT_ESCOLHER_FONTE;
    ctx->retornarFocoEscolherFonte = 0;
    n = f10s_sala_build_items(ctx, m, items, &nSeats, &nActs, &prefSafe);
    for (i = 0; i < n; i++) {
      if (items[i].kind == F10_FK_ACTION && items[i].action_id == F10_ACT_ESCOLHER_FONTE) {
        f10_focus_capture(&ctx->focoSala, items, n, i);
        return;
      }
    }
    /* Mesmo se a fonte ja resolveu, mantem anchor por ID para Escolher fonte -> resolve seguro. */
    memset(&ctx->focoSala, 0, sizeof ctx->focoSala);
    ctx->focoSala.valid = 1;
    ctx->focoSala.kind = F10_FK_ACTION;
    ctx->focoSala.action_id = F10_ACT_ESCOLHER_FONTE;
  }
}

/* ---- Atualizacao por quadro (M1..M6, M10/M10b, M12..M15, QR, Contagem) --- */
/* Frase, marca e contador da linha de status, prontos para desenhar. */
static void f10s_status_montar(const F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs, F10StatusLinha *L) {
  const int t28a = f10s_t28a(), t28b = f10s_t28b(), semLocal = f10s_local_sem_fonte(ctx, m);
  const int nm = m ? (m->sala.n < F10_UI_SEATS_MAX ? m->sala.n : F10_UI_SEATS_MAX) : 0;
  memset(L, 0, sizeof *L);
  L->tok = NV_C_GLASS_FG_88;
  L->falta = -1;
  if (!m) return;
  int prontos = 0, semOutro = -1, i;

  for (i = 0; i < nm; i++) {
    if (f10s_membro_sem_fonte(ctx, m, &m->sala.m[i])) {
      if (strcmp(m->sala.m[i].id, m->eu) != 0 && semOutro < 0) semOutro = i;
    } else if (f10s_membro_pronto(&m->sala.m[i])) {
      prontos++;
    } else if (L->falta < 0) {
      L->falta = i;
    }
  }

  if (t28b) {
    snprintf(L->txt, sizeof L->txt, "%s", i18n("A conexão caiu. Tente entrar de novo."));
    L->tok = NV_C_PRESSURE_WARN;
  } else if (t28a) {
    snprintf(L->txt, sizeof L->txt, "%s", i18n("Aguardando a conexão com a sala"));
    L->spin = 1;
  } else if (semLocal) {
    snprintf(L->txt, sizeof L->txt, "%s", i18n("Escolha outra fonte para começar."));
    L->tok = NV_C_PRESSURE_WARN;
  } else if (semOutro >= 0) {
    const char *u = NULL, *qn = NULL;
    f10s_rosto_membro(ctx, m, &m->sala.m[semOutro], &u, &qn);
    snprintf(L->txt, sizeof L->txt, i18n("%d de %d prontos. %s está sem fonte."),
             prontos, nm, qn ? qn : "");
    L->aviso = 1;
  } else if (f10s_todos_prontos(ctx, m)) {
    snprintf(L->txt, sizeof L->txt, "%s", i18n("Todos prontos"));
    L->tok = NV_C_PRESSURE_OK;
  } else if (L->falta >= 0) {
    const char *u = NULL, *qn = NULL;
    char ag[96];
    f10s_rosto_membro(ctx, m, &m->sala.m[L->falta], &u, &qn);
    snprintf(ag, sizeof ag, i18n("Aguardando %s"), qn ? qn : "");
    /* «1 de 2 prontos  ·  Aguardando Rafa  ·  12 s»: tres partes com o
     * mesmo vao. Se o idioma mudar a ordem, a frase inteira fica junta. */
    snprintf(L->txt, sizeof L->txt, i18n("%d de %d prontos · %s"), prontos, nm, ag);
    {
      char *sep = strstr(L->txt, " · ");
      if (sep && !strcmp(sep + strlen(" · "), ag)) {
        *sep = '\0';
        snprintf(L->prontos, sizeof L->prontos, "%s", L->txt);
        snprintf(L->txt, sizeof L->txt, "%s", ag);
      }
    }
    L->spin = 1;
  } else {
    snprintf(L->txt, sizeof L->txt, "%s", i18n("Aguardando a conexão com a sala"));
    L->spin = 1;
  }

  /* M11: contador tabular em caixa fixa (congelado em L-10 / M10b). */
  /* A frase da queda e a da reconexao vao sem contagem (L-09, L-10). */
  if (!semLocal && !t28a && !t28b && semOutro < 0 && m->sala.rel.estado == JSE_LOBBY && m->sala.autoMs > 0.0) {
    uint64_t autoLocal = (uint64_t)fmax(0.0, jsr_local(&m->rel, m->sala.autoMs));
    int faltaS = (int)f10_seconds(autoLocal, agoraMs);
    if (faltaS > 0) snprintf(L->seg, sizeof L->seg, i18n("%d s"), faltaS);
  }
}

void f10_sala_atualizar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs, float dt) {
  int vid, red, t28b, t28a, i, nm;
  double dtMs, dtS;
  F10Surface *activeSurf;

  if (!ctx) return;
  ctx->agoraMs = agoraMs;
  ctx->dt = dt;
  vid = f10s_vidro(ctx);
  red = f10s_reduzido(ctx);
  ctx->vidro = vid;
  ctx->reduzido = red;
  dtS = dt > 0.0f ? (double)dt : 0.0;
  dtMs = dtS * 1000.0;
  t28b = f10s_t28b();
  t28a = f10s_t28a();

  /* 1. D-01 T39 (M15 no Detalhe) */
  if (ctx->t39Ativo) {
    if (!ctx->surfT39.active) {
      if (!ctx->t39DesdeMs) ctx->t39DesdeMs = agoraMs;
      f10_surf_open(&ctx->surfT39, ctx->t39DesdeMs);
    }
    if (agoraMs >= ctx->t39DesdeMs &&
        (agoraMs - ctx->t39DesdeMs) >= (uint64_t)F10S_T39_DURACAO_MS) {
      ctx->t39Ativo = 0;
      f10_surf_close(&ctx->surfT39, agoraMs, red);
    }
  }
  if (ctx->surfT39.active) {
    f10_surf_eval(&ctx->surfT39, agoraMs, red);
  }

  /* 2. M14 crossfade da arte no Solido + M13 push-in */
  {
    int querArte = vid ? 1 : ctx->arteFundoSolido;
    (void)f10_m14_step(&ctx->artFade, querArte, dtMs, red);
    if (querArte && ctx->lobbyAberto && !ctx->cinemaAtivo) {
      ctx->pushInSec += dtS;
    } else if (!querArte) {
      ctx->pushInSec = 0.0;
    }
  }

  /* 3. Sincroniza estado sem fonte local a partir do motor */
  if (m) {
    const JsMembro *eu = jsm_membro(m, m->eu);
    int eraSem = ctx->t38SemFonteLocal || ctx->t38NenhumaFonte;
    if (eu && !strcmp(eu->st, "pronto")) {
      ctx->t38SemFonteLocal = 0;
      ctx->t38NenhumaFonte = 0;
    } else if (eu && !strcmp(eu->st, "semfonte")) {
      ctx->t38SemFonteLocal = 1;
    }
    /* Ao entrar em L-12, ancora foco em "Escolher fonte". */
    if (!eraSem && (ctx->t38SemFonteLocal || ctx->t38NenhumaFonte) &&
        ctx->camada == F10_CAM_SALA && !ctx->mostrarConvite && !ctx->cinemaAtivo) {
      F10FocusItem items[F10S_MAX_ITEMS];
      int ns = 0, na = 0, tot, k;
      int32_t pref = F10_ACT_ESCOLHER_FONTE;
      tot = f10s_sala_build_items(ctx, m, items, &ns, &na, &pref);
      for (k = 0; k < tot; k++) {
        if (items[k].kind == F10_FK_ACTION && items[k].action_id == F10_ACT_ESCOLHER_FONTE) {
          f10_focus_capture(&ctx->focoSala, items, tot, k);
          break;
        }
      }
    }
  }

  /* 4. QR vencimento L-07 (N04): invalida qrGen anterior ao vencer */
  if (ctx->mostrarConvite) {
    int ativo = f10s_celular_ativo(m);
    if (ctx->convCelAtivo != ativo) {
      ctx->convCelAtivo = ativo;
      ctx->convCelNome[0] = 0;
      ctx->genGuard.qr_valid = 0;
      ctx->forcarQr = ativo ? 0 : 1;
      if (ativo) juntos_invalidar_qr(); /* código de uso único consumido */
      else f10s_qr_solicitar_novo(ctx, agoraMs);
      f10s_convite_foco_inicial(ctx, m, agoraMs);
    } else if (ctx->convCelNome[0] && agoraMs - ctx->convCelDesde >= 10000u &&
               juntos_alvo_celular_nome()[0]) {
      ctx->forcarQr = 1;
      f10s_qr_solicitar_novo(ctx, agoraMs);
      f10s_convite_foco_inicial(ctx, m, agoraMs);
    }
    if (f10_qr_expire_if_due(&ctx->genGuard, agoraMs) ||
        (ctx->forcarQr != 2 && f10s_qr_expirado(ctx, agoraMs))) {
      if (ctx->genGuard.qr_valid) {
        ctx->genGuard.qr_valid = 0;
        ctx->genGuard.qr_gen++;
        if (ctx->genGuard.qr_gen == 0u) ctx->genGuard.qr_gen = 1u;
      }
      ctx->forcarQr = 2;
      juntos_invalidar_qr();
      f10s_convite_foco_inicial(ctx, m, agoraMs);
    } else if (ctx->forcarQr != 2 && ctx->genGuard.qr_valid == 0 &&
               juntos_url_celular()[0]) {
      /* Aceita resposta somente se a geracao bater com a geracao atual, preservando emissao. */
      unsigned srvGen = juntos_qr_gen();
      Uint32 em = juntos_url_celular_em();
      Uint32 now32 = ctx->agoraTick32 ? ctx->agoraTick32 : (Uint32)agoraMs;
      uint32_t elapsed = em ? (uint32_t)(now32 - em) : 0u;
      uint64_t issued = (agoraMs > (uint64_t)elapsed) ? (agoraMs - (uint64_t)elapsed) : 0u;
      /* O pedido pode sair depois que o socket conectar ou a janela de 3 s passar. */
      if (srvGen > ctx->genGuard.qr_gen) ctx->genGuard.qr_gen = srvGen;
      (void)f10_qr_accept_response(&ctx->genGuard, srvGen ? srvGen : ctx->genGuard.qr_gen, issued);
    }
  }

  /* 4b. Congela contador tabular (M10b/M11) no instante da entrada em L-10. */
  if (t28b) {
    if (ctx->statusFrozenS < 0) {
      int faltaS = 12;
      if (m && m->sala.rel.estado == JSE_LOBBY && m->sala.autoMs > 0.0) {
        uint64_t autoLocal = (uint64_t)fmax(0.0, jsr_local(&m->rel, m->sala.autoMs));
        int s = (int)f10_seconds(autoLocal, agoraMs);
        if (s > 0) faltaS = s;
      }
      ctx->statusFrozenS = faltaS;
    }
  } else {
    ctx->statusFrozenS = -1;
  }

  /* 5. Contagem monotonica C-01..C-04 (M5) */
  if (!ctx->countdown.active && !ctx->cinemaAtivo && ctx->lobbyAberto &&
      ctx->camada != F10_CAM_PEDIDO && m && m->temSala &&
      m->sala.rel.estado == JSE_TOCANDO) {
    double servNow = jsr_servidor(&m->rel, (double)agoraMs);
    double falta = m->sala.rel.t0 - servNow;
    if (falta > 0.0 && falta <= 3200.0) {
      uint64_t dl = agoraMs + (uint64_t)ceil(falta);
      f10s_iniciar_contagem(ctx, dl, agoraMs);
    } else if (falta <= 0.0 && m->prontoAnterior && !m->playArmado) {
      F10FocusItem ci[2];
      int cn = f10s_cinema_build_items(m, ci);
      ctx->cinemaAtivo = 1;
      ctx->cinemaStartMs = 0u;
      ctx->mostrarConvite = 0;
      if (ctx->camada != F10_CAM_SAIR) {
        ctx->camada = F10_CAM_SALA;
        ctx->camadaVisual = F10_CAM_SALA;
      }
      if (cn > 0) f10_focus_capture(&ctx->focoSala, ci, cn, 0);
    }
  }

  if (ctx->countdown.active) {
    if (m && m->temSala && m->sala.rel.estado == JSE_LOBBY) {
      /* Queda ou cancelamento pelo anfitriao durante contagem (M5 cancel). */
      f10_cd_cancel_drop(&ctx->countdown);
      ctx->cdExitMs = agoraMs;
      ctx->camada = F10_CAM_SALA;
      ctx->camadaVisual = F10_CAM_SALA;
    } else {
      int prev = ctx->countdown.last_digit;
      int cur = f10_cd_tick(&ctx->countdown, agoraMs);
      if (cur > 0 && cur != prev) {
        ctx->cdOldDigit = prev;
        ctx->cdSwapMs = agoraMs;
      }
      if (ctx->countdown.reveal_cinema) {
        F10FocusItem ci[2];
        int cn = f10s_cinema_build_items(m, ci);
        ctx->cinemaAtivo = 1;
        ctx->cinemaStartMs = 0u;
        ctx->cdExitMs = agoraMs;
        ctx->camada = F10_CAM_SALA;
        ctx->camadaVisual = F10_CAM_SALA;
        if (cn > 0) f10_focus_capture(&ctx->focoSala, ci, cn, 0);
      }
    }
  }

  /* 6. M6 Cinema -> Player (fila de 1 comando entregue em q34) */
  if (ctx->plateia && ctx->cinemaAtivo && !ctx->cinemaStartMs && ctx->camada == F10_CAM_SALA)
    f10s_iniciar_m6(ctx, agoraMs);
  if (ctx->cinemaAtivo && ctx->cinemaStartMs > 0u) {
    double elapsed = (agoraMs >= ctx->cinemaStartMs) ? (double)(agoraMs - ctx->cinemaStartMs) : 0.0;
    F10M6Frame m6 = f10_m6_eval(elapsed, vid, red);
    int delivered = f10_m6_queue_deliver(&ctx->cinemaQueue, &m6);
    if (delivered && ctx->host.encaminhar_ok_curto && f10s_eh_ok((SDL_Keycode)delivered)) {
      SDL_Event ev;
      memset(&ev, 0, sizeof ev);
      ev.type = SDL_KEYDOWN;
      ev.key.keysym.sym = (SDL_Keycode)delivered;
      ctx->host.encaminhar_ok_curto(ctx->host.u, &ev);
    }
    if (m6.settled) {
      /* Codex P1-1: M6 assentado zera surfSala e sub-superficies do lobby. */
      ctx->cinemaAtivo = 0;
      ctx->cinemaStartMs = 0u;
      ctx->lobbyAberto = 0;
      ctx->escolhendoFilme = 0;
      ctx->mostrarConvite = 0;
      ctx->conviteSobrePlayer = 0;
      ctx->camada = F10_CAM_NADA;
      ctx->camadaVisual = F10_CAM_NADA;
      f10_surf_reset(&ctx->surfSala);
      f10_surf_reset(&ctx->surfAjustes);
      f10_surf_reset(&ctx->surfConvite);
      f10_surf_reset(&ctx->surfPergunta);
      f10_surf_reset(&ctx->surfFontes);
      f10_open_guard_reset(&ctx->navGuard);
    }
  }

  /* 7. Avalia superficies reversiveis (M1a/M1d/M2) e faz flush da guarda de abertura */
  if (ctx->surfSala.active)     f10_surf_eval(&ctx->surfSala, agoraMs, red);
  if (ctx->surfAjustes.active)  f10_surf_eval(&ctx->surfAjustes, agoraMs, red);
  if (ctx->surfConvite.active)  f10_surf_eval(&ctx->surfConvite, agoraMs, red);
  if (ctx->surfPergunta.active) f10_surf_eval(&ctx->surfPergunta, agoraMs, red);
  if (ctx->surfFontes.active)   f10_surf_eval(&ctx->surfFontes, agoraMs, red);

  activeSurf = f10s_surf_ativa(ctx);
  if (activeSurf && activeSurf->active) {
    F10Frame fr = activeSurf->last;
    F10Dir queued = f10_open_guard_flush(&ctx->navGuard, &fr);
    if (queued != F10_DIR_NONE) {
      f10s_aplicar_dir(ctx, m, agoraMs, queued);
    }
  }

  /* 8. M3 (lugares), M10/M10b (aneis congelaveis), M12 (foco 1.05 + lift 8px), M4 (prontidao) */
  nm = (m && m->sala.n > 0) ? (m->sala.n < F10_UI_SEATS_MAX ? m->sala.n : F10_UI_SEATS_MAX) : 0;
  {
    F10FocusItem items[F10S_MAX_ITEMS];
    int nSeats = 0, nActs = 0, total, focusedIdx = -1;
    int32_t prefSafe = F10_ACT_CONVIDAR;
    total = f10s_sala_build_items(ctx, m, items, &nSeats, &nActs, &prefSafe);
    if (ctx->camada == F10_CAM_SALA && !ctx->mostrarConvite && !ctx->cinemaAtivo && total > 0) {
      focusedIdx = f10_focus_resolve(items, total, &ctx->focoSala, prefSafe);
      if (focusedIdx >= 0) f10_focus_capture(&ctx->focoSala, items, total, focusedIdx);
    }

    /* Reduzido: a fileira velha apaga inteira e a nova acende no lugar, sem deslizar. */
    ctx->seatPend = red && ctx->seatVis > 0 && f10s_lugares_mudaram(ctx, m, nm);
    ctx->seatFunde = !red ? 1.0f : fmaxf(0.2f, fminf(1.0f, ctx->seatFunde + (float)((ctx->seatPend ? -dtMs : dtMs) / (F10_FADE * 0.6))));
    if (ctx->seatFunde <= 0.2f) ctx->seatPend = 0;   /* troca antes de zerar: a fileira nunca fica vazia */
    if (!ctx->seatPend) f10s_lugares_casar(ctx, m, nm, red);
    { const float alvo = f10s_todos_prontos(ctx, m) ? 1.0f : 0.0f, passo = (float)(dtMs / (red ? 120.0 : 180.0));
      ctx->rotuloJuntos = alvo > ctx->rotuloJuntos ? fminf(alvo, ctx->rotuloJuntos + passo) : fmaxf(alvo, ctx->rotuloJuntos - passo); }
    if (ctx->seatSaiuA > 0.0f) ctx->seatSaiuA = fmaxf(0.0f, ctx->seatSaiuA - (float)(dtMs / (red ? 120.0 : 160.0)));
    for (i = 0; i < F10_UI_SEATS_MAX && !ctx->seatPend; i++) {
      const JsMembro *p = (m && i < nm) ? &m->sala.m[i] : NULL;
      const float alvoX = f10s_lugar_x(nm, i, NULL);
      int present = (i < nm) || (i == nm && nm < F10_UI_SEATS_MAX && !t28b);
      int seatFocused = (focusedIdx >= 0 && focusedIdx < nSeats && focusedIdx == i);
      int pronto = p && !f10s_membro_sem_fonte(ctx, m, p) && f10s_membro_pronto(p);

      if (p) ctx->seatCopia[i] = *p;
      ctx->seatX[i] = red || dtS <= 0.0 ? alvoX
                    : anim_mola2(&ctx->seatVx[i], ctx->seatX[i], alvoX, (float)dtS, (float)NV_MOTION_FOCUS_K);
      f10_m3_step(&ctx->seatAnim[i], dtMs, present, red);
      ctx->seatFocus[i] = f10_m12_step(ctx->seatFocus[i], seatFocused, dtS, red);
      /* M10b: em L-10 (t28b) congela na fase exata; ao retomar continua da mesma fase! */
      (void)f10_m10_step(&ctx->seatSpin[i], dtMs, t28b, pronto, red);
    }
  }
  (void)f10_m10_step(&ctx->reconSpin, dtMs, t28b, !t28a && !t28b, red);
  /* O QR pode estar em geração com a conexão da sala já resolvida. */
  if (ctx->mostrarConvite && !juntos_url_celular()[0] && f10s_conv_modo(ctx, agoraMs) == 0)
    (void)f10_m10_step(&ctx->qrSpin, dtMs, t28b, 0, red);

  {
    int sid = f10s_status_id(ctx, m);
    if (sid == ctx->statusSwap.cur_id && ctx->statusSwap.phase != 1) f10s_status_montar(ctx, m, agoraMs, &ctx->statusLinha);
    f10_m4_trigger(&ctx->statusSwap, sid, red);
    (void)f10_m4_step(&ctx->statusSwap, dtMs, red);
  }
}

/* ---- Acoes de OK por camada ---------------------------------------------- */
static void f10s_executar_sala_ok(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  F10FocusItem items[F10S_MAX_ITEMS];
  int nSeats = 0, nActs = 0, total, idx;
  int32_t prefSafe = F10_ACT_CONVIDAR;
  int t28a = f10s_t28a();
  int t28b = f10s_t28b();

  if (ctx->cinemaAtivo) {
    total = f10s_cinema_build_items(m, items);
    idx = f10_focus_resolve(items, total, &ctx->focoSala, F10_ACT_ASSISTIR);
    if (idx < 0) return;
    if (items[idx].action_id == F10_ACT_ASSISTIR) {
      f10s_iniciar_m6(ctx, agoraMs);
    } else if (items[idx].action_id == F10_ACT_PEDIR_PAUSA) {
      juntos_pedir_pausa();
    } else {
      juntos_ao_alternar(m && m->sala.rel.estado == JSE_TOCANDO);
    }
    return;
  }

  total = f10s_sala_build_items(ctx, m, items, &nSeats, &nActs, &prefSafe);
  idx = f10_focus_resolve(items, total, &ctx->focoSala, prefSafe);
  if (idx < 0 || !items[idx].enabled) return;

  if (items[idx].kind == F10_FK_MEMBER) {
    /* Lugar ocupado nao dispara acao destrutiva; mantem foco. */
    return;
  }

  switch (items[idx].action_id) {
    case F10_ACT_CONVIDAR:
      /* L-09 reconectando bloqueia acoes de servidor. */
      if (t28a || t28b) return;
      f10s_abrir_convite(ctx, m, agoraMs);
      break;
    case F10_ACT_COMECAR:
      if (t28a || t28b || f10s_local_sem_fonte(ctx, m)) return;
      (void)juntos_comecar();
      break;
    case F10_ACT_AJUSTES:
      if (t28a || t28b) return;
      f10s_abrir_ajustes(ctx, agoraMs);
      break;
    case F10_ACT_ESCOLHER_FONTE:
      f10s_abrir_fontes(ctx, agoraMs, 1);
      break;
    case F10_ACT_TENTAR_NOVO:
      /* L-10 anti-repeticao: bloqueia disparo duplicado enquanto ja reconecta. */
      if (!juntos_reconectar_em_voo()) {
        juntos_tentar_reconectar();
      }
      break;
    case F10_ACT_ENCERRAR_SALA:
    case F10_ACT_SAIR_SALA:
      if (t28b || (m && m->sala.n <= 1)) {
        int eraLobby = (!t28b) && m && m->sala.rel.estado == JSE_LOBBY && juntos_sou_anfitriao();
        if (ctx->host.congelar_cena) ctx->host.congelar_cena(ctx->host.u);
        if (juntos_sou_anfitriao() && (!m || m->sala.n <= 1)) juntos_encerrar();
        juntos_sair();
        f10_sala_fechar(ctx);
        ctx->pediuFecharPlayer = 1;
        if (eraLobby) {
          ctx->t39Ativo = 1;
          ctx->t39DesdeMs = agoraMs;
          f10_surf_open(&ctx->surfT39, agoraMs);
        }
      } else {
        f10s_abrir_perguntar_sair(ctx, agoraMs);
      }
      break;
    default:
      break;
  }
}

static void f10s_executar_ajustes_ok(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  F10FocusItem items[6];
  int n = f10s_ajustes_build_items(ctx, items);
  int idx = f10_focus_resolve(items, n, &ctx->focoAjustes, F10_ACT_ESCOLHER_TITULO);
  if (idx < 0 || !items[idx].enabled) return;
  if (ctx->focoAjustes.valid && ctx->focoAjustes.kind == F10_FK_ACTION &&
      items[idx].action_id != ctx->focoAjustes.action_id) {
    /* Se o item focado acabou de ficar desabilitado (ex.: Arte no Vidro), apenas
     * realinha o foco sem disparar outra acao inesperada! */
    f10_focus_capture(&ctx->focoAjustes, items, n, idx);
    return;
  }

  switch (items[idx].action_id) {
    case F10_ACT_ESCOLHER_TITULO:
      if (f10s_t28a() || f10s_t28b()) return;
      if (m && m->temSala) {
        /* Codex P1-2: suspende desenho e captura do lobby enquanto escolhe titulo. */
        ctx->pediuEscolherFilme = 1;
        ctx->escolhendoFilme = 1;
        ctx->mostrarConvite = 0;
        ctx->camada = F10_CAM_NADA;
        ctx->camadaVisual = F10_CAM_NADA;
        f10_surf_reset(&ctx->surfSala);
        f10_surf_reset(&ctx->surfAjustes);
        f10_surf_reset(&ctx->surfConvite);
        f10_surf_reset(&ctx->surfPergunta);
        f10_surf_reset(&ctx->surfFontes);
        f10_open_guard_reset(&ctx->navGuard);
      }
      break;
    case F10_ACT_ESCOLHER_FONTE:
      ctx->camada = F10_CAM_SALA;
      f10s_abrir_fontes(ctx, agoraMs, 0);
      break;
    case F10_ACT_ESPERA_CHEGADA:
      if (m && !f10s_t28a() && !f10s_t28b()) juntos_definir_espera(f10s_prox_espera(m));
      break;
    case F10_ACT_CONTROLE:
      if (m && !f10s_t28a() && !f10s_t28b()) juntos_controle_anfitriao(!m->sala.controleAnf);
      break;
    case F10_ACT_ENTRAR_CODIGO:
      /* L-04: exige confirmacao explicita antes de sair da sessao atual! */
      f10s_abrir_trocar_sala(ctx, agoraMs);
      break;
    case F10_ACT_ARTE_FUNDO:
      /* Arte so pode ser desligada em Solido! */
      if (!f10s_vidro(ctx)) {
        ctx->arteFundoSolido = !ctx->arteFundoSolido;
        if (ctx->arteFundoSolido) ctx->pushInSec = 0.0;
      }
      break;
    default:
      break;
  }
}

static void f10s_executar_convite_ok(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  F10FocusItem items[F10S_MAX_ITEMS];
  int32_t prefSafe = F10_ACT_NONE;
  int n = f10s_convite_build_items(ctx, m, agoraMs, items, &prefSafe);
  int idx = f10_focus_resolve(items, n, &ctx->focoConvite, prefSafe);
  if (idx < 0 || !items[idx].enabled) return;

  if (items[idx].kind == F10_FK_ACTION) {
    if (items[idx].action_id == F10_ACT_GERAR_OUTRO_QR) {
      ctx->forcarQr = 1;
      f10s_qr_solicitar_novo(ctx, agoraMs);
      f10s_convite_foco_inicial(ctx, m, agoraMs);
    } else if (items[idx].action_id == F10_ACT_USAR_QR) {
      ctx->forcarQr = 1;
      f10s_qr_solicitar_novo(ctx, agoraMs);
      f10s_convite_foco_inicial(ctx, m, agoraMs);
    } else if (items[idx].action_id == F10_ACT_ENVIAR_CELULAR) {
      f10s_enviar_companion(ctx, agoraMs);
      f10s_convite_foco_inicial(ctx, m, agoraMs);
    }
  } else if (items[idx].kind == F10_FK_FRIEND) {
    int fi = (int)items[idx].action_id;
    int j;
    if (fi < 0 || fi >= ctx->nAmigos) return;
    if (ctx->amigos[fi].marcado) return;
    for (j = 0; m && j < m->sala.n; j++) {
      if (!strcmp(m->sala.m[j].id, ctx->amigos[fi].id)) return;
    }
    {
      const char *lista[1] = { ctx->amigos[fi].id };
      /* Sem otimismo: o servidor pode recusar (por exemplo, controle ja foi
       * transferido). A resposta OP_CONVIDAR marca somente os aceitos. */
      (void)juntos_convidar(lista, 1);
    }
  }
}

static void f10s_fechar_pergunta_ficar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  int red = f10s_reduzido(ctx);
  f10_surf_close(&ctx->surfPergunta, agoraMs, red);
  f10_open_guard_begin_close(&ctx->navGuard);
  if (ctx->camada == F10_CAM_SAIR_ENTRAR) {
    ctx->camada = F10_CAM_AJUSTES;
    ctx->camadaVisual = F10_CAM_AJUSTES;
  } else if (ctx->camada == F10_CAM_SAIR) {
    if (ctx->countdown.active || ctx->countdown.zero_under_dialog) {
      if (f10_cd_close_dialog_stay(&ctx->countdown, agoraMs)) {
        /* Zero chegou sob a pergunta -> revela C-04 imediatamente! */
        F10FocusItem ci[2];
        int cn = f10s_cinema_build_items(m, ci);
        ctx->cinemaAtivo = 1;
        ctx->cinemaStartMs = 0u;
        ctx->cdExitMs = agoraMs;
        ctx->camada = F10_CAM_SALA;
        ctx->camadaVisual = F10_CAM_SALA;
        if (cn > 0) f10_focus_capture(&ctx->focoSala, ci, cn, 0);
      } else {
        ctx->camada = F10_CAM_CONTAGEM;
        ctx->camadaVisual = F10_CAM_CONTAGEM;
      }
    } else {
      ctx->camada = ctx->lobbyAberto ? F10_CAM_SALA : F10_CAM_NADA;
      ctx->camadaVisual = ctx->camada;
    }
  }
}

static void f10s_executar_pergunta_ok(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  if (ctx->focoPergunta == 0) {
    f10s_fechar_pergunta_ficar(ctx, m, agoraMs);
    return;
  }
  if (ctx->camada == F10_CAM_SAIR_ENTRAR) {
    /* Confirmacao explicita em "Sair e entrar" (L-04). */
    if (ctx->host.congelar_cena) ctx->host.congelar_cena(ctx->host.u);
    if (juntos_sou_anfitriao() && (!m || m->sala.n <= 1)) juntos_encerrar();
    juntos_sair();
    ctx->pediuFecharPlayer = 1;
    ctx->lobbyAberto = 0;
    f10_gen_next_session(&ctx->genGuard);
    f10_surf_reset(&ctx->surfPergunta);
    f10_surf_reset(&ctx->surfAjustes);
    f10_open_guard_reset(&ctx->navGuard);
    ctx->camada = F10_CAM_CODIGO;
    ctx->camadaVisual = F10_CAM_CODIGO;
  } else if (ctx->camada == F10_CAM_SAIR) {
    int eraLobby = ctx->lobbyAberto && m && m->sala.rel.estado == JSE_LOBBY && juntos_sou_anfitriao();
    if (ctx->host.congelar_cena) ctx->host.congelar_cena(ctx->host.u);
    if (juntos_sou_anfitriao() && (!m || m->sala.n <= 1)) juntos_encerrar();
    juntos_sair();
    ctx->pediuFecharPlayer = 1;
    f10_sala_fechar(ctx);
    if (eraLobby) {
      ctx->t39Ativo = 1;
      ctx->t39DesdeMs = agoraMs;
      f10_surf_open(&ctx->surfT39, agoraMs);
    }
  }
}

/* ---- Entrada SDL (1 camada ativa, guarda de abertura, D-01 passivo) ------ */
int f10_sala_evento(F10UiCtx *ctx, const JsMotor *m, const SDL_Event *e, uint64_t agoraMs) {
  SDL_Keycode k;
  F10Dir dir;
  F10InputKind inKind;
  int ehBack, ehOk, red;
  F10Surface *surf;

  if (!ctx || !e || ctx->escolhendoFilme) return 0;
  ctx->agoraMs = agoraMs;
  red = f10s_reduzido(ctx);

  /* D-01 (T39) nunca consome setas nem OK quando nenhuma camada da sala esta aberta. */
  if (ctx->camada != F10_CAM_SALA && ctx->camada != F10_CAM_AJUSTES &&
      ctx->camada != F10_CAM_SAIR_ENTRAR && ctx->camada != F10_CAM_SAIR &&
      ctx->camada != F10_CAM_CONTAGEM) {
    return 0;
  }
  if (stream_folha_aberta()) return 0;
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  if (e->type == SDL_KEYUP) return 1;

  k = e->key.keysym.sym;
  ehBack = nv_tecla_voltar(e);
  ehOk = f10s_eh_ok(k);
  dir = f10s_key_dir(k);

  if (e->key.repeat && dir == F10_DIR_NONE) return 1;

  /* M6 em andamento: enfileira no maximo 1 comando desde q0 ate q34. */
  if (ctx->camada == F10_CAM_SALA && ctx->cinemaAtivo && ctx->cinemaStartMs > 0u) {
    int cmd = k != SDLK_UNKNOWN ? (int)k : (ehBack ? (int)NV_SCANCODE_BACK : 0);
    (void)f10_m6_queue_push(&ctx->cinemaQueue, cmd);
    return 1;
  }

  /* Contagem C-01..C-03: aceita SOMENTE Back (abre "Sair da sala?" sem pausar prazo). */
  if (ctx->camada == F10_CAM_CONTAGEM) {
    if (ehBack) {
      f10_cd_press_back(&ctx->countdown);
      f10s_abrir_perguntar_sair(ctx, agoraMs);
    }
    return 1;
  }

  /* Guarda de abertura: <=1 direcao, descarta OK pendente, Back reverte em q4. */
  inKind = ehBack ? F10_IN_BACK : ehOk ? F10_IN_OK : (dir != F10_DIR_NONE ? F10_IN_DIR : F10_IN_NONE);
  surf = f10s_surf_ativa(ctx);
  if (surf && surf->active && (ctx->navGuard.opening || ctx->navGuard.closing)) {
    F10Frame fr = f10_surf_eval(surf, agoraMs, red);
    F10GuardResult gr = f10_open_guard_input(&ctx->navGuard, &fr, inKind, dir);
    if (gr == F10_GR_REVERT_CLOSE) {
      if (ctx->camada == F10_CAM_SAIR_ENTRAR || ctx->camada == F10_CAM_SAIR) {
        f10s_fechar_pergunta_ficar(ctx, m, agoraMs);
      } else if (ctx->camada == F10_CAM_AJUSTES) {
        f10_surf_close(&ctx->surfAjustes, agoraMs, red);
        ctx->camada = F10_CAM_SALA;
        ctx->camadaVisual = F10_CAM_SALA;
      } else if (ctx->camada == F10_CAM_SALA && ctx->mostrarConvite) {
        f10_surf_close(&ctx->surfConvite, agoraMs, red);
        ctx->mostrarConvite = 0;
        if (ctx->conviteSobrePlayer) {
          ctx->camada = F10_CAM_NADA;
          ctx->camadaVisual = F10_CAM_NADA;
        }
      } else if (ctx->camada == F10_CAM_SALA) {
        f10_surf_close(&ctx->surfSala, agoraMs, red);
      }
      return 1;
    }
    if (gr != F10_GR_DELIVER_NOW) return 1;
  }

  /* Despacho por camada ativa */
  if (ctx->camada == F10_CAM_SAIR_ENTRAR || ctx->camada == F10_CAM_SAIR) {
    if (ehBack) {
      f10s_fechar_pergunta_ficar(ctx, m, agoraMs);
    } else if (dir != F10_DIR_NONE) {
      f10s_aplicar_dir(ctx, m, agoraMs, dir);
    } else if (ehOk) {
      f10s_executar_pergunta_ok(ctx, m, agoraMs);
    }
    return 1;
  }

  if (ctx->camada == F10_CAM_AJUSTES) {
    if (ehBack) {
      f10_surf_close(&ctx->surfAjustes, agoraMs, red);
      f10_open_guard_begin_close(&ctx->navGuard);
      ctx->camada = F10_CAM_SALA;
      ctx->camadaVisual = F10_CAM_SALA;
    } else if (dir != F10_DIR_NONE) {
      f10s_aplicar_dir_ajustes(ctx, m, dir);
    } else if (ehOk) {
      f10s_executar_ajustes_ok(ctx, m, agoraMs);
    }
    return 1;
  }

  if (ctx->camada == F10_CAM_SALA && ctx->mostrarConvite) {
    if (ehBack) {
      f10_surf_close(&ctx->surfConvite, agoraMs, red);
      f10_open_guard_begin_close(&ctx->navGuard);
      ctx->mostrarConvite = 0;
      if (ctx->conviteSobrePlayer) {
        ctx->camada = F10_CAM_NADA;
        ctx->camadaVisual = F10_CAM_NADA;
      }
    } else if (dir != F10_DIR_NONE) {
      f10s_aplicar_dir_convite(ctx, m, agoraMs, dir);
    } else if (ehOk) {
      f10s_executar_convite_ok(ctx, m, agoraMs);
    }
    return 1;
  }

  if (ctx->camada == F10_CAM_SALA) {
    if (ctx->cinemaAtivo) {
      if (ehBack) {
        /* M6: Back = OK (entra no player). */
        f10s_iniciar_m6(ctx, agoraMs);
      } else if (dir != F10_DIR_NONE) {
        f10s_aplicar_dir_sala(ctx, m, dir);
      } else if (ehOk) {
        f10s_executar_sala_ok(ctx, m, agoraMs);
      }
      return 1;
    }
    if (ehBack) {
      if (f10s_t28b() || (m && m->sala.n <= 1)) {
        int eraLobby = (!f10s_t28b()) && m && m->sala.rel.estado == JSE_LOBBY && juntos_sou_anfitriao();
        if (ctx->host.congelar_cena) ctx->host.congelar_cena(ctx->host.u);
        if (juntos_sou_anfitriao() && (!m || m->sala.n <= 1)) juntos_encerrar();
        juntos_sair();
        f10_sala_fechar(ctx);
        ctx->pediuFecharPlayer = 1;
        if (eraLobby) {
          ctx->t39Ativo = 1;
          ctx->t39DesdeMs = agoraMs;
          f10_surf_open(&ctx->surfT39, agoraMs);
        }
      } else {
        f10s_abrir_perguntar_sair(ctx, agoraMs);
      }
    } else if (dir != F10_DIR_NONE) {
      f10s_aplicar_dir_sala(ctx, m, dir);
    } else if (ehOk) {
      f10s_executar_sala_ok(ctx, m, agoraMs);
    }
    return 1;
  }

  return 0;
}

/* ---- Callbacks de ponteiro/toque da Trilha A (Codex P1-3) ---------------- */
static void f10s_ptr_focar_sala(int idx, int b) {
  F10FocusItem items[F10S_MAX_ITEMS];
  int ns = 0, na = 0, tot;
  int32_t pref = F10_ACT_CONVIDAR;
  (void)b;
  if (!f10s_ptr_ctx || f10s_ptr_ctx->camada != F10_CAM_SALA ||
      f10s_ptr_ctx->mostrarConvite || f10s_ptr_ctx->cinemaAtivo) return;
  if (!f10s_pont_pronto(f10s_ptr_ctx, &f10s_ptr_ctx->surfSala)) return;
  tot = f10s_sala_build_items(f10s_ptr_ctx, f10s_ptr_m, items, &ns, &na, &pref);
  if (idx >= 0 && idx < tot && items[idx].enabled) {
    f10_focus_capture(&f10s_ptr_ctx->focoSala, items, tot, idx);
  }
}

static void f10s_ptr_ativar_sala(int idx, int b) {
  F10FocusItem items[F10S_MAX_ITEMS];
  int ns = 0, na = 0, tot;
  int32_t pref = F10_ACT_CONVIDAR;
  (void)b;
  if (!f10s_ptr_ctx || f10s_ptr_ctx->camada != F10_CAM_SALA ||
      f10s_ptr_ctx->mostrarConvite || f10s_ptr_ctx->cinemaAtivo) return;
  if (!f10s_pont_pronto(f10s_ptr_ctx, &f10s_ptr_ctx->surfSala)) return;
  tot = f10s_sala_build_items(f10s_ptr_ctx, f10s_ptr_m, items, &ns, &na, &pref);
  if (idx >= 0 && idx < tot && items[idx].enabled) {
    f10_focus_capture(&f10s_ptr_ctx->focoSala, items, tot, idx);
    f10s_executar_sala_ok(f10s_ptr_ctx, f10s_ptr_m, f10s_ptr_agora);
  }
}

static void f10s_ptr_fechar_ajustes(int a, int b) {
  (void)a; (void)b;
  if (!f10s_ptr_ctx || f10s_ptr_ctx->camada != F10_CAM_AJUSTES) return;
  if (!f10s_pont_pronto(f10s_ptr_ctx, &f10s_ptr_ctx->surfAjustes)) return;
  f10_surf_close(&f10s_ptr_ctx->surfAjustes, f10s_ptr_agora, f10s_reduzido(f10s_ptr_ctx));
  f10_open_guard_begin_close(&f10s_ptr_ctx->navGuard);
  f10s_ptr_ctx->camada = F10_CAM_SALA;
  f10s_ptr_ctx->camadaVisual = F10_CAM_SALA;
}

static void f10s_ptr_focar_ajustes(int idx, int b) {
  F10FocusItem items[6];
  int n;
  (void)b;
  if (!f10s_ptr_ctx || f10s_ptr_ctx->camada != F10_CAM_AJUSTES) return;
  if (!f10s_pont_pronto(f10s_ptr_ctx, &f10s_ptr_ctx->surfAjustes)) return;
  n = f10s_ajustes_build_items(f10s_ptr_ctx, items);
  if (idx >= 0 && idx < n && items[idx].enabled) {
    f10_focus_capture(&f10s_ptr_ctx->focoAjustes, items, n, idx);
  }
}

static void f10s_ptr_ativar_ajustes(int idx, int b) {
  F10FocusItem items[6];
  int n;
  (void)b;
  if (!f10s_ptr_ctx || f10s_ptr_ctx->camada != F10_CAM_AJUSTES) return;
  if (!f10s_pont_pronto(f10s_ptr_ctx, &f10s_ptr_ctx->surfAjustes)) return;
  n = f10s_ajustes_build_items(f10s_ptr_ctx, items);
  if (idx >= 0 && idx < n && items[idx].enabled) {
    f10_focus_capture(&f10s_ptr_ctx->focoAjustes, items, n, idx);
    f10s_executar_ajustes_ok(f10s_ptr_ctx, f10s_ptr_m, f10s_ptr_agora);
  }
}

static void f10s_ptr_fechar_convite(int a, int b) {
  (void)a; (void)b;
  if (!f10s_ptr_ctx || f10s_ptr_ctx->camada != F10_CAM_SALA || !f10s_ptr_ctx->mostrarConvite) return;
  if (!f10s_pont_pronto(f10s_ptr_ctx, &f10s_ptr_ctx->surfConvite)) return;
  f10_surf_close(&f10s_ptr_ctx->surfConvite, f10s_ptr_agora, f10s_reduzido(f10s_ptr_ctx));
  f10_open_guard_begin_close(&f10s_ptr_ctx->navGuard);
  f10s_ptr_ctx->mostrarConvite = 0;
  if (f10s_ptr_ctx->conviteSobrePlayer) {
    f10s_ptr_ctx->camada = F10_CAM_NADA;
    f10s_ptr_ctx->camadaVisual = F10_CAM_NADA;
  }
}

static void f10s_ptr_focar_convite(int idx, int b) {
  F10FocusItem items[F10S_MAX_ITEMS];
  int32_t pref = F10_ACT_NONE;
  int n;
  (void)b;
  if (!f10s_ptr_ctx || f10s_ptr_ctx->camada != F10_CAM_SALA || !f10s_ptr_ctx->mostrarConvite) return;
  if (!f10s_pont_pronto(f10s_ptr_ctx, &f10s_ptr_ctx->surfConvite)) return;
  n = f10s_convite_build_items(f10s_ptr_ctx, f10s_ptr_m, f10s_ptr_agora, items, &pref);
  if (idx >= 0 && idx < n && items[idx].enabled) {
    f10_focus_capture(&f10s_ptr_ctx->focoConvite, items, n, idx);
  }
}

static void f10s_ptr_ativar_convite(int idx, int b) {
  F10FocusItem items[F10S_MAX_ITEMS];
  int32_t pref = F10_ACT_NONE;
  int n;
  (void)b;
  if (!f10s_ptr_ctx || f10s_ptr_ctx->camada != F10_CAM_SALA || !f10s_ptr_ctx->mostrarConvite) return;
  if (!f10s_pont_pronto(f10s_ptr_ctx, &f10s_ptr_ctx->surfConvite)) return;
  n = f10s_convite_build_items(f10s_ptr_ctx, f10s_ptr_m, f10s_ptr_agora, items, &pref);
  if (idx >= 0 && idx < n && items[idx].enabled) {
    f10_focus_capture(&f10s_ptr_ctx->focoConvite, items, n, idx);
    f10s_executar_convite_ok(f10s_ptr_ctx, f10s_ptr_m, f10s_ptr_agora);
  }
}

static void f10s_ptr_fechar_pergunta(int a, int b) {
  (void)a; (void)b;
  if (!f10s_ptr_ctx || (f10s_ptr_ctx->camada != F10_CAM_SAIR_ENTRAR && f10s_ptr_ctx->camada != F10_CAM_SAIR)) return;
  if (!f10s_pont_pronto(f10s_ptr_ctx, &f10s_ptr_ctx->surfPergunta)) return;
  f10s_fechar_pergunta_ficar(f10s_ptr_ctx, f10s_ptr_m, f10s_ptr_agora);
}

static void f10s_ptr_focar_pergunta(int idx, int b) {
  (void)b;
  if (!f10s_ptr_ctx || (f10s_ptr_ctx->camada != F10_CAM_SAIR_ENTRAR && f10s_ptr_ctx->camada != F10_CAM_SAIR)) return;
  if (!f10s_pont_pronto(f10s_ptr_ctx, &f10s_ptr_ctx->surfPergunta)) return;
  if (idx == 0 || idx == 1) f10s_ptr_ctx->focoPergunta = idx;
}

static void f10s_ptr_ativar_pergunta(int idx, int b) {
  (void)b;
  if (!f10s_ptr_ctx || (f10s_ptr_ctx->camada != F10_CAM_SAIR_ENTRAR && f10s_ptr_ctx->camada != F10_CAM_SAIR)) return;
  if (!f10s_pont_pronto(f10s_ptr_ctx, &f10s_ptr_ctx->surfPergunta)) return;
  if (idx == 0 || idx == 1) {
    f10s_ptr_ctx->focoPergunta = idx;
    f10s_executar_pergunta_ok(f10s_ptr_ctx, f10s_ptr_m, f10s_ptr_agora);
  }
}

static void f10s_ptr_focar_cinema(int idx, int b) {
  F10FocusItem items[2];
  int nb;
  (void)b;
  if (!f10s_ptr_ctx || !f10s_ptr_ctx->cinemaAtivo || f10s_ptr_ctx->cinemaStartMs > 0u) return;
  nb = f10s_cinema_build_items(f10s_ptr_m, items);
  if (idx >= 0 && idx < nb && items[idx].enabled) {
    f10_focus_capture(&f10s_ptr_ctx->focoSala, items, nb, idx);
  }
}

static void f10s_ptr_ativar_cinema(int idx, int b) {
  F10FocusItem items[2];
  int nb;
  (void)b;
  if (!f10s_ptr_ctx || !f10s_ptr_ctx->cinemaAtivo || f10s_ptr_ctx->cinemaStartMs > 0u) return;
  nb = f10s_cinema_build_items(f10s_ptr_m, items);
  if (idx >= 0 && idx < nb && items[idx].enabled) {
    f10_focus_capture(&f10s_ptr_ctx->focoSala, items, nb, idx);
    f10s_executar_sala_ok(f10s_ptr_ctx, f10s_ptr_m, f10s_ptr_agora);
  }
}

/* ---- Desenho: Fundo do lobby (Vidro x Solido + M13 + M14) ---------------- */
#define F10S_VEU_LOBBY_VIDRO 0.5f
/* `lobby`: 1 no lobby, 0 na contagem assentada. O veu da tela, a sombra da
 * esquerda e as rampas do topo e da base somem com ele, porque o veu da
 * contagem e chapado (C-01). */
static void f10s_desenhar_fundo(const F10UiCtx *ctx, const JsMotor *m, float a, float lobby) {
  GfxRect tela = f10s_tela_real(ctx);
  int vid = f10s_vidro(ctx);
  int red = f10s_reduzido(ctx);
  double artAlpha = vid ? 1.0 : ctx->artFade.alpha;
  double pushScale = f10_m13_scale(ctx->pushInSec, red);
  float aa = (float)artAlpha * a;

  if (ctx->host.desenhar_fundo_lobby) {
    ctx->host.desenhar_fundo_lobby(ctx->host.u, tela, a, pushScale, artAlpha);
  } else {
    /* Base chapada Solido (#181A1F = NV_C_SOLID_LOBBY_BG, zero blur). */
    f10s_cor_tok(tela, 0.0f, NV_C_SOLID_LOBBY_BG, a);
    if (artAlpha > 0.005) {
      const CatItem *ci = f10s_item_sala(m);
      const char *arte = (ci && ci->backdrop[0]) ? ci->backdrop : NULL;
      GLuint t = arte ? tex_obter_hero(arte) : 0;
      if (t) {
        float z = (float)(pushScale - 1.0);
        GfxRect zr = {
          tela.x - tela.w * z * 0.5f,
          tela.y - tela.h * z * 0.5f,
          tela.w * (1.0f + z),
          tela.h * (1.0f + z)
        };
        gfx_arte_cover(zr, t, tex_aspecto(arte), 0.0f, 0, aa);
      }
    }
  }
  if (artAlpha <= 0.005 || lobby <= 0.005f) return;
  aa *= lobby;
  /* L-01: no Vidro o veu da tela entra pela metade; no Solido, inteiro (L-03). */
  f10s_cor_tok(tela, 0.0f, vid ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO,
               vid ? aa * F10S_VEU_LOBBY_VIDRO : aa);
  {
    /* Sombra da esquerda, por tras do logo e do titulo da tela. */
    const float pos[3] = { 0.0f, 0.5f, 1.0f };
    const unsigned cor[3] = { f10s_pack_rgba(3, 7, 11, (int)(55.7f * aa)),
                              f10s_pack_rgba(3, 7, 11, (int)(44.6f * aa)),
                              f10s_pack_rgba(3, 7, 11, (int)(4.8f * aa)) };
    gfx_degrade((GfxRect){ tela.x, tela.y, tela.w * (1420.0f / 1920.0f), tela.h }, 0.0f, 1, 3, pos, cor);
  }
  {
    const float posB[2] = { 0.0f, 1.0f };
    const unsigned corB[2] = { f10s_pack_rgba(0, 0, 0, 0), f10s_pack_rgba(0, 0, 0, (int)(204.0f * aa)) };
    float yB = tela.y + tela.h * (560.0f / 1080.0f);
    gfx_degrade((GfxRect){ tela.x, yB, tela.w, (tela.y + tela.h) - yB + 2.0f }, 0.0f, 0, 2, posB, corB);
  }
  {
    const float posT[2] = { 0.0f, 1.0f };
    const unsigned corT[2] = { f10s_pack_rgba(0, 0, 0, (int)(89.0f * aa)), f10s_pack_rgba(0, 0, 0, 0) };
    gfx_degrade((GfxRect){ tela.x, tela.y, tela.w, 200.0f }, 0.0f, 0, 2, posT, corT);
  }
}

/* ---- Desenho: Lugar individual na Ilha 760x497 (232 px, M3/M10/M12) ------ */
static void f10s_desenhar_avatar_disco(GfxRect av, const char *url, const char *nome,
                                       const char *id, int idx, float a) {
  if (url && url[0] && tex_obter_larg(url, av.w)) {
    rec_avatar(av, url, nome, id, a);
    return;
  }
  {
    char ini[8];
    TxtLinha ti;
    f10s_inicial(nome, ini, sizeof ini);
    f10s_cor_tok(av, 0.5f, NV_C_SOLID_CHIP, a);
    f10s_cor_tok(av, 0.5f, f10_ui_cor_perfil(nome, idx), 0.36f * a);
    f10s_anel_tok(av, 0.5f, 1.5f, f10_ui_cor_perfil(nome, idx), 0.78f * a);
    ti = f10s_medir_tok(av.w >= 70.0f ? TXT_PAPEL_TITLE : TXT_PAPEL_BODY, ini, NV_C_GLASS_FG, 0.0f);
    txt_desenhar_alpha(ti, av.x + (av.w - (float)ti.w) * 0.5f, av.y + (av.h - (float)ti.h) * 0.5f, a);
  }
}

/* Segunda linha do lugar. */
static void f10s_lugar_frase(const JsMembro *p, int pronto, char *dst, size_t cap) {
  if (pronto) {
    if (p->altura > 0) {
      char res[24];
      snprintf(res, sizeof res, "%dp", p->altura);
      snprintf(dst, cap, i18n("%s · %s"), i18n("Pronto"), res);
    } else {
      snprintf(dst, cap, "%s", i18n("Pronto"));
    }
  } else if (!strcmp(f10s_plataforma_texto(p), i18n("Pelo celular"))) {
    snprintf(dst, cap, i18n("%s · pelo celular"), i18n("Carregando"));
  } else if (!strcmp(p->st, "procurando")) {
    snprintf(dst, cap, "%s", i18n("Procurando fonte"));
  } else if (p->pct > 0) {
    snprintf(dst, cap, "%s %d%%", i18n("Carregando"), p->pct);
  } else {
    snprintf(dst, cap, "%s", i18n("Carregando"));
  }
}

static void f10s_desenhar_lugar(F10UiCtx *ctx, const JsMotor *m, int i,
                                const JsMembro *p, int vazio, float x, float y,
                                float w, float h, float a, int regPtr) {
  int vid = f10s_vidro(ctx);
  int red = f10s_reduzido(ctx);
  /* i < 0: quem saiu, apagando onde estava. */
  F10SeatPose m3 = i >= 0 ? f10_m3_eval(&ctx->seatAnim[i], red) : (F10SeatPose){ 0.0, ctx->seatSaiuA, 1.0, 1.0 };
  F10M12Pose m12 = f10_m12_pose(i >= 0 ? ctx->seatFocus[i] : 0.0, red);
  float cardA = a * (float)m3.alpha;
  /* L-01 e L-05: o foco cresce 1,05 no lugar, sem subir. */
  float cy = y + (float)m3.dy;
  float cx = x + w * 0.5f;
  float maxW = w - 8.0f;
  GfxRect hitR = { x + 6.0f, cy, w - 12.0f, h };
  GfxRect avBox = { cx - 59.0f, cy + 2.0f, 118.0f, 118.0f };
  GfxRect focRing = { avBox.x - 3.0f, avBox.y - 3.0f, avBox.w + 6.0f, avBox.h + 6.0f };
  GfxRect avCir = { avBox.x + 11.0f, avBox.y + 11.0f, 96.0f, 96.0f };
  const TxtEstilo esSub = layout_tv_ativo() ? TXT_VOD_18M : TXT_PAPEL_CAPTION;
  uint32_t nameTok = NV_C_GLASS_FG;
  uint32_t subTok = vid ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_66;

  if (cardA <= 0.005f) return;
  if (regPtr) {
    f10s_pont_alvo(ctx, hitR, f10s_ptr_focar_sala, f10s_ptr_ativar_sala, i, 0);
  }

  gfx_transformar(cx, cy + h * 0.5f, (float)m12.scale, ctx->origemX, ctx->origemY);

  /* P2-01 / P2-07: discos limpos sem caixas retangulares; foco em anel externo branco #F2F7FC. */
  if (vazio) {
    f10s_cor_tok(avCir, 0.5f, vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, cardA);
    f10s_anel_tok(avCir, 0.5f, 2.0f, NV_C_GLASS_FG_45, cardA);
    if (m12.color_t > 0.01) {
      f10s_anel_tok(focRing, 0.5f, 4.0f, NV_C_GLASS_FG, (float)m12.color_t * cardA);
    }
    f10s_icone_tok((GfxRect){ avCir.x + 30.0f, avCir.y + 30.0f, 36.0f, 36.0f },
                   "aj_user-plus", NV_C_GLASS_FG, cardA);
    f10s_texto_centro_tok(TXT_PAPEL_LABEL, i18n("Convidar"), cx, cy + 134.0f, nameTok, cardA, maxW);
    f10s_texto_centro_tok(esSub, i18n("Lugar livre"), cx, cy + 167.0f, subTok, cardA, maxW);
    gfx_transformar(960.0f, 540.0f, 1.0f, ctx->origemX, ctx->origemY);
    return;
  }

  {
    const char *url = NULL, *quem = NULL;
    int semFonte = f10s_membro_sem_fonte(ctx, m, p);
    int pronto = !semFonte && f10s_membro_pronto(p);
    float opa = (p->on ? 1.0f : 0.45f) * cardA;
    char nomeBuf[160], stBuf[120];
    static char donoSem;
    const float sem = foco_vivo(&donoSem, f10_foco_id(p->id), semFonte);
    F10Spinner spCopy = { 0 };
    F10SpinnerPose sp;
    float resolvido, ok, giro;

    if (i >= 0) spCopy = ctx->seatSpin[i];
    else if (pronto) f10_m10_assentar(&spCopy);
    sp = f10_m10_step(&spCopy, 0.0, 1, pronto, red);
    resolvido = pronto ? (float)f10_unit(spCopy.resolve_ms / (red ? (double)F10_FADE : (double)F10_M10_RESOLVE_MS)) : 0.0f;
    ok = pronto ? (float)sp.icon_alpha * (1.0f - sem) : 0.0f;
    giro = p->on && !semFonte ? (1.0f - ok) * (1.0f - sem) : 0.0f;

    f10s_rosto_membro(ctx, m, p, &url, &quem);
    if (!ctx->discosVoando) {
      float avSc = (float)m3.avatar_scale;
      float aw = avCir.w * avSc, ah = avCir.h * avSc;
      GfxRect avScaled = { avCir.x + (avCir.w - aw) * 0.5f, avCir.y + (avCir.h - ah) * 0.5f, aw, ah };
      const char *avNome = (m && !strcmp(p->id, m->eu) && ctx->shotInicial[0]) ? ctx->shotInicial : quem;
      f10s_desenhar_avatar_disco(avScaled, url, avNome, p->id, i < 0 ? 0 : i, opa);
    }

    /* O arco fecha e o anel verde acende no lugar dele; o selo entra junto. */
    if (sem > 0.0f) f10s_anel_tok(avBox, 0.5f, 3.0f, NV_C_PRESSURE_WARN, cardA * sem);
    if (giro > 0.005f) {
      float sr, sg, sb, sa;
      f10s_anel_tok(avBox, 0.5f, 3.0f, NV_C_GLASS_DIVIDER, cardA * giro);
      f10s_unpack_tok(NV_C_GLASS_FG, &sr, &sg, &sb, &sa);
      gfx_arco(avBox, 3.0f, (float)sp.start_turns,
               p->pct > 0 && !pronto ? fmaxf(0.08f, (float)p->pct / 100.0f) : (float)sp.sweep_turns,
               sr, sg, sb, sa * (float)sp.ring_alpha * cardA * giro);
    }
    if (ok > 0.005f && !ctx->discosVoando) {
      const float ls = 32.0f * (red ? 1.0f : 0.7f + 0.3f * ok), li = ls * (18.0f / 32.0f);
      GfxRect selo = { avBox.x + 101.0f - ls * 0.5f, avBox.y + 101.0f - ls * 0.5f, ls, ls };
      f10s_anel_tok(avBox, 0.5f, 3.0f, NV_C_PRESSURE_OK, cardA * ok);
      f10s_cor_tok(selo, 0.5f, NV_C_PRESSURE_OK, cardA * ok);
      f10s_icone_tok((GfxRect){ selo.x + (ls - li) * 0.5f, selo.y + (ls - li) * 0.5f, li, li },
                     "aj_check", NV_C_GLASS_BG, cardA * ok);
    }
    if (m12.color_t > 0.01) {
      f10s_anel_tok(focRing, 0.5f, 4.0f, NV_C_GLASS_FG, (float)m12.color_t * cardA);
    }

    if (m && !strcmp(p->id, m->eu)) {
      if (p->anf) snprintf(nomeBuf, sizeof nomeBuf, i18n("%s · %s"), i18n("Você"), i18n("anfitrião"));
      else snprintf(nomeBuf, sizeof nomeBuf, "%s", i18n("Você"));
    } else if (p->anf && quem && quem[0]) {
      snprintf(nomeBuf, sizeof nomeBuf, i18n("%s · %s"), quem, i18n("anfitrião"));
    } else {
      snprintf(nomeBuf, sizeof nomeBuf, "%s", quem ? quem : "");
    }
    f10s_texto_centro_tok(TXT_PAPEL_LABEL, nomeBuf, cx, cy + 134.0f, nameTok, cardA, maxW);

    /* A frase velha sai antes de a nova entrar. */
    if (sem > 0.5f) {
      const float a2 = cardA * (2.0f * sem - 1.0f);
      TxtLinha tl = f10s_medir_tok(esSub, i18n("Sem fonte"), NV_C_PRESSURE_WARN, maxW - 22.0f);
      float sx = cx - (22.0f + (float)tl.w) * 0.5f;
      f10s_icone_tok((GfxRect){ sx, cy + 167.0f + ((float)tl.h - 16.0f) * 0.5f, 16.0f, 16.0f },
                     "aj_triangle-alert", NV_C_PRESSURE_WARN, a2);
      txt_desenhar_alpha(tl, sx + 22.0f, cy + 167.0f, a2);
    } else {
      const float a2 = cardA * (1.0f - 2.0f * sem) * (pronto ? fabsf(2.0f * resolvido - 1.0f) : 1.0f);
      f10s_lugar_frase(p, pronto && resolvido > 0.5f, stBuf, sizeof stBuf);
      f10s_texto_centro_tok(esSub, stBuf, cx, cy + 167.0f, subTok, a2, maxW);
    }
  }

  gfx_transformar(960.0f, 540.0f, 1.0f, ctx->origemX, ctx->origemY);
}

/* ---- Desenho: Folha Ajustes da Sala (L-02 / L-03, 1232,31 . 640x488) -----
 * `r` e a caixa pronta e `cx` a caixa do quadro: o conteudo ja nasce no lugar e
 * a caixa, que ainda muda de tamanho, so o recorta. */
static void f10s_corpo_ajustes(F10UiCtx *ctx, const JsMotor *m, F10Frame fr, GfxRect r, GfxRect cx, float bodyA) {
  int vid = f10s_vidro(ctx);
  float ry;
  F10FocusItem items[6];
  int n, focusedIdx, i;
  char valTitulo[160], valFontes[80], valEspera[32];
  static const char *const ICONS[6] = {
    "aj_clapperboard", "aj_layers", "aj_timer", "aj_lock", "aj_users", "aj_image"
  };
  const char *labels[6];
  const char *vals[6];
  F10FocusPalette pal = f10_ui_focus_palette();

  if (!m) return;
  {
    int regPtr = (ctx->camada == F10_CAM_AJUSTES && f10s_pont_pronto(ctx, &ctx->surfAjustes));
    if (regPtr) {
      ponteiro_alvo(0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H, NULL, f10s_ptr_fechar_ajustes, 0, 0);
      f10s_pont_alvo(ctx, cx, NULL, f10s_ptr_sem_acao, 0, 0);
    }
  if (bodyA <= 0.005f) return;

  f10s_texto_tok(TXT_PAPEL_TITLE, i18n("Ajustes da sala"),
                 r.x + 32.0f, r.y + 11.0f, NV_C_GLASS_FG, bodyA, r.w - 200.0f);

  {
    const char *tit = m->sala.titulo[0] ? m->sala.titulo : juntos_titulo();
    int tNum = 0, eNum = 0;
    const char *colon = strchr(m->sala.ep, ':');
    const JsMembro *eu = jsm_membro(m, m->eu);
    if (colon) (void)sscanf(colon + 1, "%d:%d", &tNum, &eNum);
    if (tNum > 0 && eNum > 0) snprintf(valTitulo, sizeof valTitulo, "%s · T%d E%d", tit, tNum, eNum);
    else snprintf(valTitulo, sizeof valTitulo, "%s", tit);

    if (eu && eu->fonte[0] && strcmp(eu->fonte, "nenhuma")) {
      char res[24], fcap[64];
      snprintf(res, sizeof res, "%dp", eu->altura > 0 ? eu->altura : 1080);
      snprintf(valFontes, sizeof valFontes, i18n("%s · %s"),
               f10s_fonte_texto_cap(eu->fonte, fcap, sizeof fcap), res);
    } else {
      snprintf(valFontes, sizeof valFontes, "%s", i18n("Mesma fonte · 1080p"));
    }
    snprintf(valEspera, sizeof valEspera, i18n("%d s"), m->sala.espera > 0 ? m->sala.espera : 20);
  }

  labels[0] = i18n("Escolher título");
  labels[1] = i18n("Fontes");
  labels[2] = i18n("Espera por quem chega");
  labels[3] = i18n("Controle");
  labels[4] = i18n("Entrar com código");
  labels[5] = i18n("Arte do título no fundo");

  vals[0] = valTitulo;
  vals[1] = valFontes;
  vals[2] = valEspera;
  vals[3] = m->sala.controleAnf ? i18n("Só eu") : i18n("Todos");
  vals[4] = "";
  vals[5] = "";

  n = f10s_ajustes_build_items(ctx, items);
  focusedIdx = fr.focus || !ctx->surfAjustes.open
             ? f10_focus_resolve(items, n, &ctx->focoAjustes, F10_ACT_ESCOLHER_TITULO)
             : -1;

  ry = r.y + 76.0f;
  for (i = 0; i < 6; i++, ry += 64.0f) {
    GfxRect lr = { r.x + 32.0f, ry, r.w - 64.0f, 60.0f };
    int desab = !items[i].enabled;
    static char dono;
    const float f = foco_vivo(&dono, i, !desab && i == focusedIdx);
    uint32_t inkTok = f10_meio(desab ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG, pal.ink, f);
    uint32_t detTok = f10_meio(NV_C_GLASS_FG_66, pal.detail, f);
    uint32_t icTok = f10_meio(NV_C_GLASS_FG_88, pal.ink, f);

    if (regPtr && !desab) {
      f10s_pont_alvo(ctx, lr, f10s_ptr_focar_ajustes, f10s_ptr_ativar_ajustes, i, 0);
    }
    f10s_desenhar_foco_linha(ctx, lr, NV_R_CARD / lr.h, bodyA * f);
    f10s_icone_tok((GfxRect){ lr.x + 16.0f, lr.y + 18.0f, 24.0f, 24.0f },
                   ICONS[i], desab ? NV_C_GLASS_FG_66 : icTok, bodyA);
    f10s_texto_vivo(labels[i], lr.x + 54.0f, lr.y + 16.0f, inkTok, f, bodyA, i == 5 ? 400.0f : 270.0f);
    if (i < 5) {
      float rx = lr.x + lr.w - 16.0f;
      f10s_icone_tok((GfxRect){ rx - 20.0f, lr.y + 20.0f, 20.0f, 20.0f },
                     "aj_chevron-right", icTok, bodyA);
      if (vals[i][0]) {
        TxtLinha vl = f10s_medir_tok(TXT_PAPEL_BODY, vals[i], 0xffffffffu, 240.0f);
        f10s_linha_vivo(vl, rx - 34.0f - (float)vl.w, lr.y + (lr.h - (float)vl.h) * 0.5f, detTok, bodyA);
      }
    } else {
      f10s_desenhar_switch(lr.x + lr.w - 16.0f - 64.0f, lr.y + 12.0f,
                           vid ? 1 : ctx->arteFundoSolido, vid, f, desab, bodyA);
    }
  }
  }
}

/* ---- Desenho: Folha Convidar (L-06 QR / L-07 N04 / L-08 Companion) ------- */
/* L-06/L-07 reservam o QR e a linha opcional do telefone. L-08 troca
 * esse bloco pelo comprovante de envio. A lista começa após o bloco. */
static float f10s_convite_y_amigos(int modo, int temCel) {
  return modo == 2 ? 258.0f : 150.0f + (modo == 1 ? 252.0f : 226.0f) + (temCel ? 80.0f : 0.0f);
}

/* O canto da hora na tela virtual (juntosui_priv.h). */
static F10Rect f10s_canto(const F10UiCtx *ctx, F10Rect r) {
  r.x += ctx->cantoX;
  r.y += ctx->cantoY;
  return r;
}

static F10Rect f10s_convite_rect(const F10UiCtx *ctx, uint64_t agoraMs) {
  char celId[COMP_ID_MAX], celNome[COMP_NOME_MAX];
  int temCel = f10s_companion_obter_alvo(ctx, celId, sizeof celId, celNome, sizeof celNome);
  float h = f10s_convite_y_amigos(f10s_conv_modo(ctx, agoraMs), temCel) + 27.0f +
            (float)(ctx->nAmigos > 0 ? ctx->nAmigos : 1) * 68.0f + 27.0f;
  return f10s_canto(ctx, (F10Rect){ 1232.0, 31.0, 640.0,
                                    (double)fminf(1001.0f + 2.0f * ctx->sobraY - (48.0f + REL_TOPO) * ctx->margem, h) });
}

static void f10s_corpo_convite(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs, F10Frame fr,
                               GfxRect r, GfxRect cx, float bodyA) {
  int vid = f10s_vidro(ctx);
  int red = f10s_reduzido(ctx);
  int modo;
  char celId[COMP_ID_MAX], celNome[COMP_NOME_MAX], codFmt[64];
  int temCel;
  float bx, bw, y;
  F10FocusItem items[F10S_MAX_ITEMS];
  int32_t prefSafe = F10_ACT_NONE;
  int nItems, focusedIdx, i;
  F10FocusPalette pal = f10_ui_focus_palette();

  modo = f10s_conv_modo(ctx, agoraMs);
  temCel = f10s_companion_obter_alvo(ctx, celId, sizeof celId, celNome, sizeof celNome);
  const float yAmigos = f10s_convite_y_amigos(modo, temCel);
  const float alturaQr = modo == 1 ? 252.0f : 226.0f;
  {
    int regPtr = (ctx->camada == F10_CAM_SALA && ctx->mostrarConvite && f10s_pont_pronto(ctx, &ctx->surfConvite));
    int itemIdxQr = -1, itemIdxGerar = -1, itemIdxCel = -1;
    if (regPtr) {
      ponteiro_alvo(0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H, NULL, f10s_ptr_fechar_convite, 0, 0);
      f10s_pont_alvo(ctx, cx, NULL, f10s_ptr_sem_acao, 0, 0);
    }
  if (bodyA <= 0.005f) return;

  nItems = f10s_convite_build_items(ctx, m, agoraMs, items, &prefSafe);
  for (i = 0; i < nItems; i++) {
    if (items[i].kind == F10_FK_ACTION) {
      if (items[i].action_id == F10_ACT_USAR_QR) itemIdxQr = i;
      else if (items[i].action_id == F10_ACT_GERAR_OUTRO_QR) itemIdxGerar = i;
      else if (items[i].action_id == F10_ACT_ENVIAR_CELULAR) itemIdxCel = i;
    }
  }
  focusedIdx = fr.focus || !ctx->surfConvite.open
             ? f10_focus_resolve(items, nItems, &ctx->focoConvite, prefSafe)
             : -1;

  f10s_texto_tok(TXT_PAPEL_TITLE, i18n("Convidar"),
                 r.x + 32.0f, r.y + 11.0f, NV_C_GLASS_FG, bodyA, r.w - 200.0f);

  bx = r.x + 32.0f;
  bw = r.w - 64.0f;
  y = r.y + 76.0f;
  if (juntos_codigo()[0] && strlen(juntos_codigo()) >= 6u) {
    snprintf(codFmt, sizeof codFmt, "%.3s-%s", juntos_codigo(), juntos_codigo() + 3);
  } else {
    snprintf(codFmt, sizeof codFmt, "%s", i18n("Preparando…"));
  }

  if (modo == 2) {
    /* L-08: Companion-first */
    char msgEnv[160], ini[8];
    const char *avUrl = NULL, *avNome = NULL;
    int fQr = (focusedIdx >= 0 && items[focusedIdx].kind == F10_FK_ACTION &&
               items[focusedIdx].action_id == F10_ACT_USAR_QR);
    GfxRect av = { bx, y, 56.0f, 56.0f };
    f10s_obter_perfil_ctx(ctx, m, ini, sizeof ini, &avUrl, &avNome);
    f10s_desenhar_avatar_disco(av, avUrl, avNome, avNome, 0, bodyA);
    if (f10s_celular_ativo(m)) snprintf(msgEnv, sizeof msgEnv, "%s", i18n("Celular conectado"));
    else if (juntos_alvo_celular_nome()[0]) snprintf(msgEnv, sizeof msgEnv, "%s", i18n("Esperando o celular"));
    else if (ctx->convCelNome[0] || celNome[0])
      snprintf(msgEnv, sizeof msgEnv, i18n("Enviado para o celular de %s"), ctx->convCelNome[0] ? ctx->convCelNome : celNome);
    else snprintf(msgEnv, sizeof msgEnv, "%s", i18n("Pelo celular"));
    f10s_texto_tok(TXT_PAPEL_BODY_L, msgEnv, bx + 76.0f, y + 4.0f, NV_C_GLASS_FG, bodyA, bw - 76.0f);
    f10s_texto_tok(TXT_PAPEL_CAPTION, i18n("Conversa, reações e pedido de pausa"),
                   bx + 76.0f, y + 34.0f, NV_C_GLASS_FG_66, bodyA, bw - 76.0f);
    y += 76.0f;

    f10s_texto_tok(TXT_PAPEL_CAPTION, i18n("Código da sala"), bx, y, NV_C_GLASS_FG_66, bodyA, 300.0f);
    f10s_texto_tok(TXT_PAPEL_HERO, codFmt, bx, y + 22.0f, NV_C_GLASS_FG, bodyA, 320.0f);
    {
      float wBtn = f10s_medir_botao(i18n("Usar QR"), "aj_qr-code");
      GfxRect bQr = { bx + bw - wBtn, y + 26.0f, wBtn, 60.0f };
      if (regPtr && itemIdxQr >= 0) {
        f10s_pont_alvo(ctx, bQr, f10s_ptr_focar_convite, f10s_ptr_ativar_convite, itemIdxQr, 0);
      }
      f10s_desenhar_botao(ctx, bQr, i18n("Usar QR"), "aj_qr-code", fQr, 0, 1, vid, bodyA);
    }
  } else {
    /* L-06 (QR valido) ou L-07 (QR vencido N04) */
    float cx, cw, cy;
    GfxRect qrCard;
    GLuint t;
    f10s_bloco_tok(TXT_PAPEL_BODY,
                   i18n("Pelo celular, a pessoa entra na sala, conversa, manda reações e pode pedir uma pausa."),
                   bx, y, bw - 24.0f, 26.0f, NV_C_GLASS_FG_66, bodyA, 2);
    y = r.y + 150.0f;
    qrCard = (GfxRect){ bx, y, 198.0f, 198.0f };
    {
      const char *qrUrl = juntos_url_celular();
      if (modo == 1 && (!qrUrl || !qrUrl[0]) && f10s_tex_qr_url[0]) qrUrl = f10s_tex_qr_url;
      t = f10s_qr_textura(qrUrl, modo == 1, ctx->genGuard.qr_gen);
    }
    f10s_cor_tok(qrCard, NV_R_BADGE / qrCard.h, NV_C_QR_PAPER, bodyA);
    if (t) {
      gfx_rect((GfxRect){ qrCard.x + 24.0f, qrCard.y + 24.0f, 150.0f, 150.0f },
               t, GFX_SNAP, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, bodyA);
    } else if (modo == 1) {
      /* L-07 vencido sem textura previa: icone estatico esmaecido (nunca spinner ativo). */
      f10s_icone_tok((GfxRect){ qrCard.x + 59.0f, qrCard.y + 59.0f, 80.0f, 80.0f },
                     "aj_qr-code", NV_C_QR_INK, 0.24f * bodyA);
    } else {
      F10Spinner spCopy = ctx->qrSpin;
      F10SpinnerPose sp = f10_m10_step(&spCopy, 0.0, 1, 0, red);
      float qr, qg, qb, qa;
      GfxRect anel = { qrCard.x + 63.0f, qrCard.y + 63.0f, 72.0f, 72.0f };
      f10s_unpack_tok(NV_C_QR_INK, &qr, &qg, &qb, &qa);
      gfx_anel(anel, 0.5f, 4.0f, qr, qg, qb, 0.16f * bodyA);
      gfx_arco(anel, 4.0f, (float)sp.start_turns, (float)sp.sweep_turns,
               qr, qg, qb, qa * (float)sp.ring_alpha * bodyA);
    }

    cx = bx + 230.0f;
    cw = bw - 230.0f;
    cy = y + (modo == 1 ? 0.0f : 40.0f);
    f10s_texto_tok(TXT_PAPEL_CAPTION, i18n("Código da sala"), cx, cy, NV_C_GLASS_FG_66, bodyA, cw);
    cy += 26.0f;
    f10s_texto_tok(TXT_PAPEL_HERO, codFmt, cx, cy, NV_C_GLASS_FG, bodyA, cw);
    cy += 72.0f;
    if (modo == 1) {
      int fGerar = (focusedIdx >= 0 && items[focusedIdx].kind == F10_FK_ACTION &&
                    items[focusedIdx].action_id == F10_ACT_GERAR_OUTRO_QR);
      float wGerar = f10s_medir_botao(i18n("Gerar outro"), "aj_refresh-cw");
      GfxRect bGerar;
      f10s_bloco_tok(TXT_PAPEL_BODY_L, i18n("O QR venceu. O código continua valendo."),
                     cx, cy, fminf(cw, 320.0f), 28.0f, NV_C_GLASS_FG_88, bodyA, 2);
      cy = y + 172.0f;
      bGerar = (GfxRect){ cx, cy, fminf(cw, wGerar), 60.0f };
      if (regPtr && itemIdxGerar >= 0) {
        f10s_pont_alvo(ctx, bGerar, f10s_ptr_focar_convite, f10s_ptr_ativar_convite, itemIdxGerar, 0);
      }
      f10s_desenhar_botao(ctx, bGerar, i18n("Gerar outro"), "aj_refresh-cw", fGerar, 0, 0, vid, bodyA);
    } else {
      f10s_texto_tok(TXT_PAPEL_CAPTION, i18n("O QR vale 10 minutos"), cx, cy, NV_C_GLASS_FG_66, bodyA, cw);
    }

    if (temCel) {
      int fCel = (focusedIdx >= 0 && items[focusedIdx].kind == F10_FK_ACTION &&
                  items[focusedIdx].action_id == F10_ACT_ENVIAR_CELULAR);
      GfxRect rowCel = { bx, y + alturaQr, bw, 60.0f };
      char envTxt[140];
      if (regPtr && itemIdxCel >= 0) {
        f10s_pont_alvo(ctx, rowCel, f10s_ptr_focar_convite, f10s_ptr_ativar_convite, itemIdxCel, 0);
      }
      static char dono;
      const float f = foco_vivo(&dono, 0, fCel);
      const uint32_t icTok = f10_meio(NV_C_GLASS_FG_88, pal.ink, f);
      f10s_desenhar_foco_linha(ctx, rowCel, NV_R_CARD / rowCel.h, bodyA * f);
      f10s_icone_tok((GfxRect){ rowCel.x + 26.0f, rowCel.y + 18.0f, 24.0f, 24.0f },
                     "aj_smartphone", icTok, bodyA);
      snprintf(envTxt, sizeof envTxt, i18n("Enviar para o celular de %s"), celNome);
      f10s_texto_vivo(envTxt, rowCel.x + 74.0f, rowCel.y + 16.0f,
                      f10_meio(NV_C_GLASS_FG, pal.ink, f), f, bodyA, bw - 120.0f);
      f10s_icone_tok((GfxRect){ rowCel.x + rowCel.w - 36.0f, rowCel.y + 20.0f, 20.0f, 20.0f },
                     "aj_chevron-right", icTok, bodyA);
    }
  }

  y = r.y + yAmigos;
  f10s_texto_tok(TXT_PAPEL_CAPTION, i18n("Amigos"), bx + 16.0f, y, NV_C_GLASS_FG_66, bodyA, bw - 32.0f);
  y += 27.0f;
  if (ctx->nAmigos <= 0) {
    f10s_texto_tok(TXT_PAPEL_BODY, i18n("Nenhum amigo na lista ainda."),
                   bx + 16.0f, y + 8.0f, NV_C_GLASS_FG_66, bodyA, bw - 32.0f);
    return;
  }

  /* A linha do celular reduz a área disponível. O amigo em foco fica visível: a
   * lista rola por mola, e quem cruza a borda apaga antes de sair dela. */
  static float rolagem, rolVel;
  static unsigned rolQuadro;
  const int linhas = (int)((r.y + r.h - 12.0f - y + 4.0f) / 68.0f);
  int primeiro = 0;
  if (focusedIdx >= 0 && items[focusedIdx].kind == F10_FK_FRIEND &&
      linhas > 0 && items[focusedIdx].action_id >= linhas)
    primeiro = items[focusedIdx].action_id - linhas + 1;
  if (red || anim_dt_quadro <= 0.0f || anim_quadro_id - rolQuadro > FOCO_VIVO_VAO) {
    rolagem = (float)primeiro;
    rolVel = 0.0f;
  } else if (rolQuadro != anim_quadro_id) {
    rolagem = anim_mola2(&rolVel, rolagem, (float)primeiro, fminf(anim_dt_quadro, 0.05f), NV_MOLA2_SCROLL);
  }
  rolQuadro = anim_quadro_id;
  const float corpoA = bodyA, listaY = y;
  for (i = (int)rolagem; i < ctx->nAmigos && (float)i < rolagem + (float)linhas; i++) {
    const float pos = (float)i - rolagem;
    bodyA = corpoA * anim_clamp(1.0f - 2.0f * fmaxf(-pos, pos - (float)(linhas - 1)), 0.0f, 1.0f);
    GfxRect lr = { bx, listaY + pos * 68.0f, bw, 64.0f };
    int dentro = 0, j, foc = 0, itemIdx = -1;
    const char *stRot, *ic;
    uint32_t stTok;
    float rx;

    for (j = 0; j < nItems; j++) {
      if (items[j].kind == F10_FK_FRIEND && items[j].action_id == i) { itemIdx = j; break; }
    }
    if (regPtr && itemIdx >= 0) {
      f10s_pont_alvo(ctx, lr, f10s_ptr_focar_convite, f10s_ptr_ativar_convite, itemIdx, 0);
    }
    for (j = 0; m && j < m->sala.n; j++) {
      if (!strcmp(m->sala.m[j].id, ctx->amigos[i].id)) dentro = 1;
    }
    if (focusedIdx >= 0 && items[focusedIdx].kind == F10_FK_FRIEND &&
        items[focusedIdx].action_id == i) {
      foc = 1;
    }
    static char dono;
    const float f = foco_vivo(&dono, i, foc);
    const uint32_t detTok = f10_meio(NV_C_GLASS_FG_66, pal.detail, f);
    f10s_desenhar_foco_linha(ctx, lr, NV_R_CARD / lr.h, bodyA * f);
    f10s_desenhar_avatar_disco((GfxRect){ lr.x + 16.0f, lr.y + 10.0f, 44.0f, 44.0f },
                               ctx->amigos[i].av, ctx->amigos[i].nome, ctx->amigos[i].id,
                               i + 1, bodyA);
    f10s_texto_vivo(ctx->amigos[i].nome, lr.x + 74.0f, lr.y + 18.0f,
                    f10_meio(NV_C_GLASS_FG, pal.ink, f), f, bodyA, bw - 240.0f);

    ic = (dentro || ctx->amigos[i].marcado) ? "aj_circle-check" : "aj_user-plus";
    stRot = dentro ? i18n("Na sala") : ctx->amigos[i].marcado ? i18n("Convidado") : f > 0.0f ? i18n("Convidar") : "";
    stTok = (dentro || ctx->amigos[i].marcado) ? NV_C_PRESSURE_OK
          : f10_meio(NV_C_GLASS_FG_66, pal.ink, f);
    rx = lr.x + lr.w - 16.0f;
    if (stRot[0]) {
      /* «Convidar» so existe com o foco: abre o lugar e acende com ele. */
      const float soFoco = dentro || ctx->amigos[i].marcado ? 1.0f : f;
      TxtLinha sl = f10s_medir_tok(TXT_PAPEL_BODY, stRot, 0xffffffffu, 140.0f);
      f10s_linha_vivo(sl, rx - (float)sl.w, lr.y + (lr.h - (float)sl.h) * 0.5f, detTok, bodyA * soFoco * soFoco);
      rx -= ((float)sl.w + 8.0f) * soFoco;
    }
    f10s_icone_tok((GfxRect){ rx - 22.0f, lr.y + 21.0f, 22.0f, 22.0f }, ic, stTok, bodyA);
  }
  }
}

static TxtEstilo f10s_estilo_pergunta(void) {
  return layout_tv_ativo() ? TXT_VOD_32B : TXT_PAPEL_T34B;
}

/* ---- Desenho: Pergunta M2 (L-04 Trocar de sala? / Sair da sala?) --------- */
typedef struct {
  const char *titulo, *b0, *b1, *ic0, *ic1;
  char corpo[220];
  float titH;
  F10Rect dest;
} F10sPergunta;

static void f10s_pergunta_montar(F10UiCtx *ctx, const JsMotor *m, F10sPergunta *q) {
  F10Rect base;
  const char *titulo, *b0, *b1, *ic0, *ic1;
  char corpoBuf[220];
  float titH, bodyH, calcH;

  if ((ctx->camada == F10_CAM_SAIR_ENTRAR) ||
      (ctx->camada == F10_CAM_AJUSTES && ctx->surfAjustes.active)) {
    titulo = i18n("Trocar de sala?");
    snprintf(corpoBuf, sizeof corpoBuf, "%s",
             i18n("Você sai desta sala e outra pessoa assume o controle."));
    b0 = i18n("Ficar nesta sala");
    b1 = i18n("Sair e entrar");
    ic0 = "aj_undo-2";
    ic1 = "aj_log-in";
  } else {
    char sucNome[F10_NAME_MAX];
    titulo = i18n("Sair da sala?");
    if (juntos_sou_anfitriao()) {
      if ((m && jsm_sucessor_confirmado(m, sucNome, sizeof sucNome)) ||
          juntos_sucessor_confirmado(sucNome, sizeof sucNome)) {
        snprintf(corpoBuf, sizeof corpoBuf,
                 i18n("%s assume o controle e a sessão continua sem você."), sucNome);
      } else {
        snprintf(corpoBuf, sizeof corpoBuf, "%s",
                 i18n("Outro membro assume o controle e a sessão continua sem você."));
      }
    } else {
      snprintf(corpoBuf, sizeof corpoBuf, "%s",
               i18n("Os outros continuam assistindo sem você."));
    }
    b0 = i18n("Ficar");
    b1 = i18n("Sair da sala");
    ic0 = "aj_undo-2";
    ic1 = "aj_log-out";
  }

  /* Medir altura antes de centralizar (idiomas longos; PT-BR fica exatamente 540,399 . 840x283). */
  base = f10_rect_pergunta();
  titH = f10s_bloco_tok(f10s_estilo_pergunta(), titulo, 0.0f, 0.0f,
                        (float)base.w - 96.0f - 140.0f, 40.0f, NV_C_GLASS_FG, 0.0f, 2);
  bodyH = f10s_bloco_tok(layout_tv_ativo() ? TXT_CB_24R : TXT_V2_26, corpoBuf, 0.0f, 0.0f,
                         (float)base.w - 96.0f, 32.0f, NV_C_GLASS_FG_88, 0.0f, 3);
  calcH = 44.0f + titH + 16.0f + bodyH + 28.0f + 68.0f + 44.0f;
  if (calcH > (float)base.h) base = (F10Rect){ base.x, (1080.0 - (double)calcH) * 0.5, base.w, (double)calcH };
  *q = (F10sPergunta){ titulo, b0, b1, ic0, ic1, "", titH, base };
  snprintf(q->corpo, sizeof q->corpo, "%s", corpoBuf);
}

static void f10s_corpo_pergunta(F10UiCtx *ctx, const F10sPergunta *q, F10Frame fr, GfxRect r, float bodyA) {
  int vid = f10s_vidro(ctx);
  GfxRect rb0, rb1;
  float btnW;
  {
    int regPtr = ((ctx->camada == F10_CAM_SAIR_ENTRAR || ctx->camada == F10_CAM_SAIR) &&
                  f10s_pont_pronto(ctx, &ctx->surfPergunta));
    if (regPtr) {
      ponteiro_alvo(0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H, NULL, f10s_ptr_fechar_pergunta, 0, 0);
      f10s_pont_alvo(ctx, r, NULL, f10s_ptr_sem_acao, 0, 0);
    }
    if (bodyA <= 0.005f) return;

    /* Padding 44 vertical, 48 horizontal; titulo 34, corpo 24, acoes 68, intervalo 16. */
    f10s_bloco_tok(f10s_estilo_pergunta(), q->titulo, r.x + 48.0f, r.y + 45.0f,
                   r.w - 96.0f - 140.0f, 40.0f, NV_C_GLASS_FG, bodyA, 2);
    f10s_bloco_tok(layout_tv_ativo() ? TXT_CB_24R : TXT_V2_26, q->corpo,
                   r.x + 48.0f, r.y + 44.0f + q->titH + 20.0f,
                   r.w - 96.0f, 32.0f, NV_C_GLASS_FG_88, bodyA, 3);

    btnW = (r.w - 96.0f - 16.0f) * 0.5f;
    rb0 = (GfxRect){ r.x + 48.0f, r.y + r.h - 44.0f - 68.0f, btnW, 68.0f };
    rb1 = (GfxRect){ rb0.x + btnW + 16.0f, rb0.y, btnW, 68.0f };
    if (regPtr) {
      f10s_pont_alvo(ctx, rb0, f10s_ptr_focar_pergunta, f10s_ptr_ativar_pergunta, 0, 0);
      f10s_pont_alvo(ctx, rb1, f10s_ptr_focar_pergunta, f10s_ptr_ativar_pergunta, 1, 0);
    }
    {
      const int temFoco = fr.focus || !ctx->surfPergunta.open;
      f10s_desenhar_botao_em(ctx, rb0, q->b0, q->ic0, temFoco && ctx->focoPergunta == 0, 0, 0, vid, bodyA, 1, 1.0f);
      f10s_desenhar_botao_em(ctx, rb1, q->b1, q->ic1, temFoco && ctx->focoPergunta == 1, 0, 0, vid, bodyA, 1, 1.0f);
    }
  }
}

/* ---- Desenho: Ilha da Sala 15/12 (L-01, L-05, L-09..L-12) ---------------- */
static void f10s_corpo_sala(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs, F10Frame fr,
                            GfxRect r, float bodyA, int regPtr) {
  const int vid = f10s_vidro(ctx), red = f10s_reduzido(ctx), t28a = f10s_t28a(), t28b = f10s_t28b();
  const int semLocal = f10s_local_sem_fonte(ctx, m);
  int i, nm, nSeats = 0, nActs = 0, total, focusedIdx = -1;
  int32_t prefSafe = F10_ACT_CONVIDAR;
  F10FocusItem items[F10S_MAX_ITEMS];

  /* Cabecalho da Ilha: so o titulo, branco, nos seis estados (L-01, L-09, L-10, L-12). */
  const float hx = r.x + 32.0f;
  const char *hdrTitulo = t28b ? i18n("Conexão perdida")
                        : t28a ? i18n("Reconectando…")
                        : semLocal ? i18n("Sem fonte nesta TV")
                        : i18n("Sala privada");
  f10s_texto_tok(TXT_PAPEL_TITLE, hdrTitulo, hx, r.y + 13.0f, NV_C_GLASS_FG, bodyA, r.w - 220.0f);

  /* Fileira de lugares: 3 lugares de 232 px com margem de 32 px (32 + 3*232 + 32 = 760). */
  total = f10s_sala_build_items(ctx, m, items, &nSeats, &nActs, &prefSafe);
  /* O foco de origem segue aceso enquanto a folha nasce dele. */
  if (total > 0 && (fr.focus || !ctx->surfSala.open)) {
    focusedIdx = f10_focus_resolve(items, total, &ctx->focoSala, prefSafe);
  }

  nm = m->sala.n < F10_UI_SEATS_MAX ? m->sala.n : F10_UI_SEATS_MAX;
  {
    const int vis = nm < F10_UI_SEATS_MAX ? nm + 1 : F10_UI_SEATS_MAX;
    const float mx = r.x + r.w * 0.5f, sy = r.y + 88.0f;
    const float filA = bodyA * ctx->seatFunde;
    float seatW;
    (void)f10s_lugar_x(ctx->seatPend ? ctx->seatVis - 1 : nm, 0, &seatW);
    for (i = 0; ctx->seatPend && i < ctx->seatVis; i++) {
      const int vazio = !ctx->seatMemberId[i][0];
      f10s_desenhar_lugar(ctx, m, i, vazio ? NULL : &ctx->seatCopia[i], vazio,
                          mx + ctx->seatX[i] - seatW * 0.5f, sy, seatW, 214.0f, filA, 0);
    }
    if (ctx->seatSaiuA > 0.0f) {
      f10s_desenhar_lugar(ctx, m, -1, &ctx->seatSaiu, ctx->seatSaiuVazio,
                          mx + ctx->seatSaiuX - seatW * 0.5f, sy, seatW, 214.0f, bodyA, 0);
    }
    for (i = 0; !ctx->seatPend && i < vis; i++) {
      f10s_desenhar_lugar(ctx, m, i, i < nm ? &m->sala.m[i] : NULL, i >= nm,
                          mx + ctx->seatX[i] - seatW * 0.5f, sy, seatW, 214.0f, filA,
                          regPtr && (i < nm || !t28b));
    }
  }

  /* Linha de status (M4 troca 110+110 ms + M10 spinner + M11 contador tabular espacado) */
  {
    F10SwapAnim swCopy = ctx->statusSwap;
    F10SwapPose sw = f10_m4_step(&swCopy, 0.0, red);
    float sy = r.y + 321.0f + (float)sw.dy;
    float stA = bodyA * (float)sw.alpha;
    F10StatusLinha L;
    if (sw.swapping && sw.shown_id != f10s_status_id(ctx, m)) L = ctx->statusLinha;
    else f10s_status_montar(ctx, m, agoraMs, &L);
    {
      const float marcaW = L.spin ? 42.0f : L.aviso ? 40.0f : 0.0f;
      const float vaoPonto = 12.0f;
      TxtLinha lDot = f10s_medir_tok(TXT_PAPEL_BODY_L, "·", L.tok, 0.0f);
      TxtLinha lSeg = L.seg[0] ? f10s_medir_tok(TXT_PAPEL_BODY_L, L.seg, L.tok, 70.0f) : (TxtLinha){0};
      TxtLinha lPro = L.prontos[0] ? f10s_medir_tok(TXT_PAPEL_BODY_L, L.prontos, L.tok, 320.0f) : (TxtLinha){0};
      const float juncao = vaoPonto + (float)lDot.w + vaoPonto;
      /* Caixa de dois digitos: o segundo troca sem mexer na linha centrada. */
      const float segBoxW = L.seg[0] ? juncao + fmaxf(38.0f, (float)lSeg.w) : 0.0f;
      const float proW = L.prontos[0] ? (float)lPro.w + juncao : 0.0f;
      TxtLinha tl = f10s_medir_tok(TXT_PAPEL_BODY_L, L.txt, L.tok, 690.0f - marcaW - proW - segBoxW);
      float totW = marcaW + proW + (float)tl.w + segBoxW;
      float tx = r.x + (r.w - totW) * 0.5f;
      float txA = stA * GFX_TOK_A(L.tok);
      if (L.spin) {
        F10Spinner spCopy = (L.falta >= 0 && L.falta < F10_UI_SEATS_MAX && !t28a) ? ctx->seatSpin[L.falta] : ctx->reconSpin;
        F10SpinnerPose sp = f10_m10_step(&spCopy, 0.0, 1, 0, red);
        float sr, sg, sb, sa;
        GfxRect irSp = { tx, sy + ((float)tl.h - 30.0f) * 0.5f, 30.0f, 30.0f };
        f10s_anel_tok(irSp, 0.5f, 3.0f, NV_C_GLASS_DIVIDER, stA);
        f10s_unpack_tok(NV_C_GLASS_FG, &sr, &sg, &sb, &sa);
        gfx_arco(irSp, 3.0f, (float)sp.start_turns, (float)sp.sweep_turns,
                 sr, sg, sb, sa * (float)sp.ring_alpha * stA);
      } else if (L.aviso) {
        f10s_icone_tok((GfxRect){ tx, sy + ((float)tl.h - 26.0f) * 0.5f, 26.0f, 26.0f },
                       "aj_triangle-alert", NV_C_PRESSURE_WARN, stA);
      }
      tx += marcaW;
      if (L.prontos[0]) {
        txt_desenhar_alpha(lPro, tx, sy, txA);
        tx += (float)lPro.w + vaoPonto;
        txt_desenhar_alpha(lDot, tx, sy, txA);
        tx += (float)lDot.w + vaoPonto;
      }
      txt_desenhar_alpha(tl, tx, sy, txA);
      if (L.seg[0]) {
        float dx = tx + (float)tl.w + vaoPonto;
        txt_desenhar_alpha(lDot, dx, sy, txA);
        txt_desenhar_alpha(lSeg, dx + (float)lDot.w + vaoPonto, sy, txA);
      }
    }
  }

  /* Divisor + Fileira de acoes na base da Ilha */
  f10s_cor_tok((GfxRect){ r.x + 32.0f, r.y + 376.0f, 696.0f, 1.0f }, 0.0f, NV_C_GLASS_DIVIDER, bodyA);
  if (nActs > 0) {
    /* Cada acao do tamanho do seu rotulo, a fileira centrada (L-01, L-10, L-12). */
    const float gap = 10.0f, pad = 16.0f;
    float larg[F10S_MAX_ITEMS], somaW = gap * (float)(nActs - 1), bx;
    float by = r.y + 405.0f;
    const char *rots[F10S_MAX_ITEMS], *ics[F10S_MAX_ITEMS];
    for (i = 0; i < nActs; i++) {
      const char *rot = "";
      const char *ic = NULL;
      switch (items[nSeats + i].action_id) {
        case F10_ACT_COMECAR:
          rot = ctx->rotuloJuntos > 0.5f ? i18n("Começar juntos") : i18n("Começar agora");
          ic = "aj_play";
          break;
        case F10_ACT_ESCOLHER_FONTE:
          rot = i18n("Escolher fonte");
          ic = "aj_layers";
          break;
        case F10_ACT_CONVIDAR:
          rot = i18n("Convidar");
          ic = "aj_user-plus";
          break;
        case F10_ACT_AJUSTES:
          rot = i18n("Ajustes da sala");
          ic = "aj_sliders-horizontal";
          break;
        case F10_ACT_ENCERRAR_SALA:
          rot = i18n("Encerrar sala");
          ic = "aj_power";
          break;
        case F10_ACT_SAIR_SALA:
          rot = i18n("Sair da sala");
          ic = "aj_log-out";
          break;
        case F10_ACT_TENTAR_NOVO:
          rot = i18n("Tentar de novo");
          ic = "aj_refresh-cw";
          break;
        default:
          break;
      }
      rots[i] = rot;
      ics[i] = ic;
      /* Medida sempre com o peso do foco: a fileira nao se mexe ao navegar.
       * «Escolher fonte» e o convite principal da L-12 e leva folga dupla. */
      larg[i] = f10s_medir_botao(rot, ic) - 64.0f +
                2.0f * (items[nSeats + i].action_id == F10_ACT_ESCOLHER_FONTE ? 32.0f : pad);
      somaW += larg[i];
    }
    if (somaW > 696.0f) {   /* idioma longo: divide a linha por igual, com reticencias */
      for (i = 0; i < nActs; i++) larg[i] = (696.0f - gap * (float)(nActs - 1)) / (float)nActs;
      somaW = 696.0f;
    }
    bx = r.x + (r.w - somaW) * 0.5f;
    for (i = 0; i < nActs; i++) {
      int idx = nSeats + i;
      GfxRect br = { bx, by, larg[i], 60.0f };
      bx += larg[i] + gap;
      if (regPtr) {
        f10s_pont_alvo(ctx, br, f10s_ptr_focar_sala, f10s_ptr_ativar_sala, idx, 0);
      }
      /* L-09: durante a reconexao as acoes continuam com a tinta normal; o OK
       * ja as ignora (f10s_executar_sala_ok). */
      f10s_desenhar_botao_em(ctx, br, rots[i], ics[i], focusedIdx == idx, 0,
                             items[idx].destructive, vid, bodyA, 0,
                             items[idx].action_id == F10_ACT_COMECAR ? fabsf(1.0f - 2.0f * ctx->rotuloJuntos) : 1.0f);
    }
  }
}

/* As folhas da sala sao UMA caixa que muda de forma: a ilha vira Ajustes,
 * Convidar ou a pergunta num movimento so e volta pelo mesmo caminho. Cada
 * camada parte da caixa que estiver por baixo, entao abrir uma com a outra
 * ainda fechando nao salta, e o conteudo de baixo sai antes de o de cima entrar.
 * Movimento reduzido: as duas caixas se fundem paradas.
 * `cena` apaga tudo junto (contagem); sem a ilha, a folha nasce do relogio. */
static void f10s_desenhar_camadas(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs,
                                  int comSala, F10Frame frSala, float cena) {
  enum { BASE, CONVITE, AJUSTES, PERGUNTA, NCAM };
  struct { int on; F10Rect d; F10Frame f; F10Surface *s; float mx, my; uint32_t veu; } c[NCAM] = { 0 };
  const int vid = f10s_vidro(ctx), red = f10s_reduzido(ctx);
  const uint32_t veuPlayer = vid ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
  float corpo[NCAM], mat = 0.0f, mx, my, fontes = 0.0f;
  F10sPergunta q;
  F10Rect cx = f10s_canto(ctx, f10_rect_island_rest());
  int k, j, topo = BASE;

  c[BASE].on = comSala;
  c[BASE].f = frSala;
  c[BASE].d = f10s_canto(ctx, f10_rect_lobby());
  c[CONVITE].s = &ctx->surfConvite;
  c[AJUSTES].s = &ctx->surfAjustes;
  c[PERGUNTA].s = &ctx->surfPergunta;
  for (k = CONVITE; k < NCAM; k++) {
    if (!c[k].s->active) continue;
    if (k == AJUSTES && ctx->plateia) continue;      // juntosfolha.inc
    if (k == PERGUNTA && ctx->camada != F10_CAM_SAIR_ENTRAR && ctx->camada != F10_CAM_SAIR && c[k].s->open) continue;
    c[k].f = f10_surf_eval(c[k].s, agoraMs, red);
    c[k].on = c[k].f.g > 0.005;
    if (c[k].on) topo = k;
  }
  if (c[CONVITE].on) {
    c[CONVITE].d = f10s_convite_rect(ctx, agoraMs);
    c[CONVITE].veu = ctx->conviteSobrePlayer ? veuPlayer : NV_C_VEU_TELA_SOLIDO;
  }
  if (c[AJUSTES].on) {
    c[AJUSTES].d = f10s_canto(ctx, f10_rect_ajustes());
    c[AJUSTES].veu = NV_C_VEU_TELA_SOLIDO;
  }
  if (c[PERGUNTA].on) {
    f10s_pergunta_montar(ctx, m, &q);
    c[PERGUNTA].d = q.dest;
    c[PERGUNTA].veu = veuPlayer;
  }
  c[CONVITE].mx = c[AJUSTES].mx = REL_PAD;
  c[CONVITE].my = c[AJUSTES].my = 12.0f;
  c[PERGUNTA].mx = 48.0f;
  c[PERGUNTA].my = 44.0f;

  /* A folha de Fontes (streams.c) cresce por cima desta mesma caixa. */
  if (comSala) fontes = fmaxf(stream_folha_anim(), ctx->surfFontes.active ? (float)f10_surf_eval(&ctx->surfFontes, agoraMs, red).g : 0.0f);
  if (comSala) {
    cx = f10_m1_rect(cx, c[BASE].d, frSala.g, red);
    mat = (float)f10_unit(frSala.g) * cena;
  }
  /* A hora fica parada no lugar que tem na capsula, no lobby e nas Folhas. O topo
   * vai de 35 a 31 enquanto a caixa cresce, e `my` compensa. */
  {
    const float g = (float)f10_unit(frSala.g) * (float)comSala, my0 = red ? 12.0f : REL_H * 0.5f - 20.0f;
    mx = REL_PAD;
    my = my0 + (12.0f - my0) * g;
  }

  for (k = BASE; k < NCAM; k++) {
    corpo[k] = c[k].on ? (float)(red && k ? f10_unit(2.0 * c[k].f.g - 1.0) : c[k].f.body) * cena : 0.0f;
    if (k == PERGUNTA && c[k].on && !red) corpo[k] = f10_corpo_longe(c[k].f, 0) * cena;
    if (k && c[k].on)
      for (j = BASE; j < k; j++) corpo[j] *= (float)(red ? f10_unit(1.0 - 2.0 * c[k].f.g) : f10_unit(1.0 - c[k].f.g / 0.7));
  }
  for (k = BASE; k < PERGUNTA; k++) corpo[k] *= (float)f10_unit(1.0 - fontes / 0.7);

  {
    const float some = (float)f10_unit(2.0 - 2.0 * fontes);
    float base = mat * some, folha = 1.0f;
    if (red) {
      for (k = CONVITE; k < NCAM; k++) if (c[k].on) base *= (float)f10_unit(2.0 - 2.0 * c[k].f.g);
    } else {
      for (k = CONVITE; k < NCAM; k++) {
        const float g = (float)f10_unit(c[k].f.g);
        if (!c[k].on) continue;
        cx = f10_rect_lerp(cx, c[k].d, g);
        folha *= 1.0f - g;
        mat += (cena - mat) * g;
        mx += (c[k].mx - mx) * g;
        my += (c[k].my - my) * g;
      }
      base = folha > 0.0f || !comSala ? mat * some : 0.0f;
    }
    folha = 1.0f - folha;
    /* O vidro da ilha le o fundo sem o veu e o da folha, com ele: a cor do
     * material muda. Aqui a caixa e pintada antes do veu e de novo depois, com
     * o alfa da folha, e uma cor vira a outra em vez de trocar num quadro. */
    if (comSala) f10s_desenhar_superficie(f10_ui_rect(cx), NV_R_ISLAND, vid, NV_C_SOLID_SHEET_BG, base, 1);

    for (k = CONVITE; k < NCAM; k++) {
      float a = (float)f10_unit(c[k].f.g);
      if (!c[k].on) continue;
      for (j = k + 1; j < NCAM; j++) if (c[j].on) a *= 1.0f - (float)f10_unit(c[j].f.g);
      f10s_cor_tok(f10s_tela_real(ctx), 0.0f, c[k].veu, a * cena);
    }

    if (red) {
      /* A caixa que chega ja cobre quando a que sai comeca a apagar: sem buraco. */
      for (k = CONVITE; k < NCAM; k++) {
        const float entra = (float)f10_unit(2.0 * c[k].f.g) * cena;
        float a = entra;
        if (!c[k].on) continue;
        for (j = k + 1; j < NCAM; j++) if (c[j].on) a *= (float)f10_unit(2.0 - 2.0 * c[j].f.g);
        gfx_vidro_camada = 1;
        f10s_desenhar_superficie(f10_ui_rect(c[k].d), NV_R_ISLAND, vid, NV_C_SOLID_SHEET_BG, k < PERGUNTA ? a * some : a, 1);
        gfx_vidro_camada = 0;
        if (k == PERGUNTA) continue;
        mat = fmaxf(mat, entra);
        mx += (c[k].mx - mx) * (float)c[k].f.g;
        my += (c[k].my - my) * (float)c[k].f.g;
      }
      cx = c[topo].d;
      if (topo == PERGUNTA) {
        mat *= (float)f10_unit(1.0 - 2.0 * c[PERGUNTA].f.g);
        f10s_desenhar_relogio(ctx, m, (float)(cx.x + cx.w) - 48.0f, (float)cx.y + 44.0f, corpo[PERGUNTA]);
      }
      f10s_desenhar_relogio(ctx, m, 1872.0f + ctx->cantoX - mx, 31.0f + ctx->cantoY + my, mat);
    } else {
      if (topo != BASE) {
        gfx_vidro_camada = 1;
        f10s_desenhar_superficie(f10_ui_rect(cx), NV_R_ISLAND, vid, NV_C_SOLID_SHEET_BG,
                                 (comSala ? folha * cena : mat) * some, !comSala || folha >= 1.0f);
        gfx_vidro_camada = 0;
      }
      if (!ctx->discosVoando) f10s_desenhar_relogio(ctx, m, (float)(cx.x + cx.w) - mx, (float)cx.y + my, mat);
    }
  }

  {
    const GfxRect rc = f10_ui_rect(cx);
    const GfxRect rec = red ? f10s_tela_real(ctx) : rc;   /* parada, a caixa nao corta ninguem */
    GfxRecorteAnt ant = gfx_recorte_dentro(rec.x, rec.y, rec.w, rec.h);
    if (corpo[BASE] > 0.005f) {
      f10s_corpo_sala(ctx, m, agoraMs, frSala, f10_ui_rect(c[BASE].d), corpo[BASE],
                      cena >= 1.0f && topo == BASE && ctx->camada == F10_CAM_SALA && !ctx->mostrarConvite &&
                      f10s_pont_pronto(ctx, &ctx->surfSala));
    }
    if (c[CONVITE].on) f10s_corpo_convite(ctx, m, agoraMs, c[CONVITE].f, f10_ui_rect(c[CONVITE].d), rc, corpo[CONVITE]);
    if (c[AJUSTES].on) f10s_corpo_ajustes(ctx, m, c[AJUSTES].f, f10_ui_rect(c[AJUSTES].d), rc, corpo[AJUSTES]);
    if (c[PERGUNTA].on) f10s_corpo_pergunta(ctx, &q, c[PERGUNTA].f, red ? f10_ui_rect(c[PERGUNTA].d) : rc, corpo[PERGUNTA]);
    gfx_recorte_voltar(ant);
  }
}

/* Titulo da tela e do que se vai assistir, sobre o fundo do lobby. */
static void f10s_desenhar_titulos(const F10UiCtx *ctx, const JsMotor *m, float islandA) {
  const float px = 96.0f * (1.0f + ctx->margem) - ctx->sobraX, yb = ctx->sobraY - 140.0f * ctx->margem;
  /* Topo esquerdo: "Assistir Juntos" */
  f10s_texto_tok(layout_tv_ativo() ? TXT_VOD_30B : TXT_PAPEL_TITLE, i18n("Assistir Juntos"),
                 px, 60.0f * (1.0f + ctx->margem) - ctx->sobraY, NV_C_GLASS_FG, islandA, 700.0f);

  /* Rodape esquerdo: logo do titulo + meta */
  {
    const CatItem *ci = f10s_item_sala(m);
    const char *tit = m->sala.titulo[0] ? m->sala.titulo : juntos_titulo();
    int tNum = 0, eNum = 0;
    const char *colon = strchr(m->sala.ep, ':');
    char meta[256];
    logotitulo_desenhar(ci, tit, TXT_PAPEL_HERO,
                        px, 762.0f + yb, 690.0f, 114.0f, 690.0f, islandA);
    if (colon) (void)sscanf(colon + 1, "%d:%d", &tNum, &eNum);
    if (ctx->shotMeta[0]) {
      snprintf(meta, sizeof meta, "%s", ctx->shotMeta);
    } else if (tNum > 0 && eNum > 0) {
      snprintf(meta, sizeof meta, i18n("Série · Temporada %d · Episódio %d"), tNum, eNum);
    } else {
      snprintf(meta, sizeof meta, "%s", tit);
    }
    f10s_texto_tok(layout_tv_ativo() ? TXT_VOD_26M : TXT_PAPEL_T28M, meta, px, 901.0f + yb, NV_C_GLASS_FG_88, islandA, 820.0f);
  }
}

static F10Frame f10s_frame_sala(F10UiCtx *ctx, uint64_t agoraMs) {
  return ctx->surfSala.active ? f10_surf_eval(&ctx->surfSala, agoraMs, f10s_reduzido(ctx))
                              : (F10Frame){ 1.0, 1.0, 1, 1 };
}

static int f10s_desenhar_volta_contagem(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs);

static void plDesenharSala(void);
static void plDesenharContagem(int num);

void f10_sala_desenhar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  F10Frame fr;
  float islandA;

  if (!ctx || !m) return;
  if (ctx->escolhendoFilme) return;
  if (!ctx->lobbyAberto && !ctx->countdown.active && !ctx->cinemaAtivo &&
      !ctx->conviteSobrePlayer && !ctx->surfSala.active) {
    return;
  }

  f10s_ptr_ctx = ctx;
  f10s_ptr_m = m;
  f10s_ptr_agora = agoraMs;

  if (ctx->plateia && m && ctx->camada != F10_CAM_SAIR && (ctx->countdown.active || ctx->cinemaAtivo)) {
    if (ctx->countdown.active) plDesenharContagem(ctx->countdown.last_digit);
    return;
  }
  if (ctx->plateia && m && !ctx->cinemaAtivo && !ctx->countdown.active) {
    plDesenharSala();
    if (ctx->surfAjustes.active || ctx->surfPergunta.active)
      f10s_desenhar_camadas(ctx, m, agoraMs, 0, (F10Frame){0}, 1.0f);
    return;
  }
  if (ctx->countdown.active) {
    f10_sala_desenhar_contagem(ctx, m, agoraMs);
    return;
  }
  if (ctx->cinemaAtivo) {
    f10_sala_desenhar_cinema(ctx, m, agoraMs);
    return;
  }
  if (ctx->conviteSobrePlayer) {
    f10s_desenhar_camadas(ctx, m, agoraMs, 0, (F10Frame){ 0.0, 0.0, 0, 0 }, 1.0f);
    return;
  }

  if (f10s_desenhar_volta_contagem(ctx, m, agoraMs)) return;

  fr = f10s_frame_sala(ctx, agoraMs);
  islandA = (float)f10_unit(fr.g);
  if (islandA <= 0.005f) return;
  /* A tela inteira entra macia; a ilha, que e pequena, vem na frente. */
  f10s_desenhar_fundo(ctx, m, (float)f10_smoothstep(fr.g), 1.0f);
  f10s_desenhar_titulos(ctx, m, islandA);
  f10s_desenhar_camadas(ctx, m, agoraMs, 1, fr, 1.0f);
}

/* ---- Desenho: Contagem 3-2-1 (C-01..C-03, M5) ---------------------------- */
static void f10s_frase_contagem(const F10UiCtx *ctx, const JsMotor *m, char *dst, size_t cap) {
  const char *outro = NULL;
  int i, outros = 0;
  for (i = 0; m && i < m->sala.n; i++) {
    if (strcmp(m->sala.m[i].id, m->eu) != 0) {
      if (!outro) {
        const char *u = NULL, *qn = NULL;
        f10s_rosto_membro(ctx, m, &m->sala.m[i], &u, &qn);
        outro = (qn && qn[0]) ? qn : m->sala.m[i].nome;
      }
      outros++;
    }
  }
  if (outros == 1 && outro && outro[0]) {
    snprintf(dst, cap, i18n("Você e %s vão assistir juntos"), outro);
  } else if (outros >= 2 && outro && outro[0]) {
    snprintf(dst, cap, i18n("Você, %s e mais %d vão assistir juntos"), outro, outros - 1);
  } else {
    snprintf(dst, cap, "%s", i18n("Vocês vão assistir juntos"));
  }
}

/* Quanto de cada parte da contagem esta na tela. A mesma cena serve para
 * entrar, voltar ao lobby (queda) e sair para o cinema. */
typedef struct {
  float lobby;      /* o que resta da ilha e dos titulos */
  float momento;    /* fundo da contagem */
  float texto;      /* cabecalho, frase e nomes */
  float disco;      /* 0 = no lugar da ilha, 1 = na fileira */
  float digA, digSc;
  float tudo;       /* saida para o cinema */
  int digito;
} F10sContagem;

static F10sContagem f10s_contagem_pose(const F10UiCtx *ctx, double ms, int red) {
  F10M5Enter ent = f10_m5_enter(ms, 1, red);
  F10sContagem p;
  p.lobby = (float)(red ? f10_unit(1.0 - 2.0 * ms / (double)F10_FADE) : 1.0 - f10_smoothstep(ms / 180.0));
  p.momento = (float)(red ? f10_unit(ms / (double)F10_FADE) : f10_smoothstep(ms / (double)F10_M5_ENTER_MS));
  p.texto = (float)(red ? f10_unit(2.0 * ms / (double)F10_FADE - 1.0) : ent.digit_alpha);
  p.disco = (float)(red ? 1.0 : f10_smoothstep(ms / (double)F10_M5_ENTER_MS));
  p.digA = p.texto;
  p.digSc = (float)ent.digit_scale;
  p.tudo = 1.0f;
  p.digito = ctx->countdown.last_digit;
  return p;
}

static void f10s_desenhar_cena_contagem(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs, F10sContagem p) {
  const int vid = f10s_vidro(ctx), red = f10s_reduzido(ctx);
  const float texA = p.texto * p.tudo;
  GfxRect tela = f10s_tela_real(ctx);
  char sDig[8], frase[200], meta[180];
  TxtLinha lNum, lFr;
  float yFrase;

  /* Vidro: a arte do lobby com o veu passando ao NV_C_VEU_MOMENTO_VIDRO (60%).
   * O veu e as rampas do lobby saem na mesma curva em que o da contagem entra.
   * Solido: chapado #181A1F sem blur! */
  if (vid) {
    f10s_desenhar_fundo(ctx, m, p.tudo, 1.0f - p.momento);
    f10s_cor_tok(tela, 0.0f, NV_C_VEU_MOMENTO_VIDRO, p.momento * p.tudo);
  } else {
    if (p.momento < 1.0f && ctx->artFade.alpha > 0.005) f10s_desenhar_fundo(ctx, m, p.tudo, 1.0f);
    else p.momento = 1.0f;
    f10s_cor_tok(tela, 0.0f, NV_C_SOLID_LOBBY_BG, p.momento * p.tudo);
  }

  if (p.lobby > 0.005f) {
    ctx->discosVoando = 1;
    f10s_desenhar_titulos(ctx, m, p.lobby);
    f10s_desenhar_camadas(ctx, m, agoraMs, 1, f10s_frame_sala(ctx, agoraMs), p.lobby);
    ctx->discosVoando = 0;
  }

  /* Cabecalho + relogio unico (suprimido se "Sair da sala?" estiver sobre a contagem). */
  if (texA > 0.005f) {
    TxtLinha th = f10s_medir_tok(TXT_PAPEL_DISPLAY, i18n("Começando juntos"), NV_C_GLASS_FG, 0.0f);
    const char *tit = (m && m->sala.titulo[0]) ? m->sala.titulo : juntos_titulo();
    int tNum = 0, eNum = 0;
    const char *colon = m ? strchr(m->sala.ep, ':') : NULL;
    txt_desenhar_alpha(th, 120.0f * (1.0f + ctx->margem) - ctx->sobraX, 39.0f + ctx->cantoY, texA);
    if (colon) (void)sscanf(colon + 1, "%d:%d", &tNum, &eNum);
    if (tNum > 0 && eNum > 0) snprintf(meta, sizeof meta, i18n("%s · Temporada %d · Episódio %d"), tit, tNum, eNum);
    else snprintf(meta, sizeof meta, "%s", tit);
    f10s_texto_tok(layout_tv_ativo() ? TXT_VOD_18M : TXT_PAPEL_CAPTION, meta,
                   120.0f * (1.0f + ctx->margem) - ctx->sobraX + (float)th.w + 24.0f, 52.0f + ctx->cantoY, NV_C_GLASS_FG_88, texA, 900.0f);
  }
  if (p.tudo >= 1.0f) {
    const float g = ctx->surfPergunta.active ? (float)f10_unit(f10_surf_eval(&ctx->surfPergunta, agoraMs, red).g) : 0.0f;
    f10s_desenhar_relogio(ctx, m, 1872.0f + ctx->cantoX - REL_PAD, REL_YC - 20.0f + ctx->cantoY, 1.0f - g);
  }

  if (p.digito > 0 && p.digA * p.tudo > 0.005f) {
    snprintf(sDig, sizeof sDig, "%d", p.digito);
    /* Numero de 112/600 na caixa de 112 (y 300 a 412); a frase comeca em 436. */
    lNum = f10s_medir_tok(layout_tv_ativo() ? TXT_VOD_112S : TXT_PAPEL_FLOW00_INITIAL,
                          sDig, NV_C_GLASS_FG, 0.0f);
    gfx_transformar(960.0f, 356.0f, p.digSc, ctx->origemX, ctx->origemY);
    txt_desenhar_alpha(lNum, (1920.0f - (float)lNum.w) * 0.5f, 356.0f - (float)lNum.h * 0.5f, p.digA * p.tudo);
    gfx_transformar(960.0f, 540.0f, 1.0f, ctx->origemX, ctx->origemY);
  }

  yFrase = 436.0f;
  f10s_frase_contagem(ctx, m, frase, sizeof frase);
  lFr = f10s_medir_tok(layout_tv_ativo() ? TXT_CB_24M : TXT_PAPEL_BODY_L, frase, NV_C_GLASS_FG_88, 1200.0f);
  f10s_linha_tok(lFr, (1920.0f - (float)lFr.w) * 0.5f, yFrase, NV_C_GLASS_FG_88,
                 texA * (float)f10_unit((p.disco - 0.8) / 0.2));   /* so depois que os discos passam por ela */

  /* Discos dos membros voando dos lugares da Ilha ate a fileira central (320 ms) */
  if (m && m->sala.n > 0) {
    int nm = m->sala.n < F10_UI_SEATS_MAX ? m->sala.n : F10_UI_SEATS_MAX;
    int i;
    float gap = 40.0f, itemW = 88.0f;
    float totW = (float)nm * itemW + (float)(nm - 1) * gap;
    float baseX = (1920.0f - totW) * 0.5f;
    float baseY = 529.0f;
    float tDisc = p.disco;

    for (i = 0; i < nm; i++) {
      const JsMembro *mb = &m->sala.m[i];
      const char *url = NULL, *quem = NULL;
      /* Sai do anel de 118 do lugar e chega ao de 88 da fileira. */
      float srcX = 1112.0f + ctx->cantoX + 380.0f + ctx->seatX[i] - 59.0f;
      float srcY = 121.0f + ctx->cantoY;
      float lado = 118.0f + (88.0f - 118.0f) * tDisc;
      float esc = lado / 88.0f;
      float dstX = baseX + (float)i * (itemW + gap);
      float dstY = baseY;
      float px = srcX + (dstX - srcX) * tDisc;
      float py = srcY + (dstY - srcY) * tDisc;
      float discA = (mb->on ? 1.0f : (float)F10_M5_DROP_ALPHA) * p.tudo;
      GfxRect ring = { px, py, lado, lado };
      GfxRect av = { px + 8.0f * esc, py + 8.0f * esc, 72.0f * esc, 72.0f * esc };

      f10s_rosto_membro(ctx, m, mb, &url, &quem);
      f10s_anel_tok(ring, 0.5f, 3.0f, mb->on ? NV_C_PRESSURE_OK : NV_C_GLASS_DIVIDER, discA);
      f10s_desenhar_avatar_disco(av, url, quem, mb->id, i, discA);
      if (mb->on && p.lobby > 0.005f) {   /* o selo de pronto fica com o lugar */
        GfxRect selo = { ring.x + 85.0f * lado / 118.0f, ring.y + 85.0f * lado / 118.0f, 32.0f, 32.0f };
        f10s_cor_tok(selo, 0.5f, NV_C_PRESSURE_OK, discA * p.lobby);
        f10s_icone_tok((GfxRect){ selo.x + 7.0f, selo.y + 7.0f, 18.0f, 18.0f }, "aj_check", NV_C_GLASS_BG, discA * p.lobby);
      }
      f10s_texto_centro_tok(TXT_PAPEL_CAPTION,
                            !strcmp(mb->id, m->eu) ? i18n("Você") : (quem ? quem : ""),
                            px + lado * 0.5f, py + lado + 12.0f, NV_C_GLASS_FG_88, discA * p.texto, 110.0f);
    }
  }
}

void f10_sala_desenhar_contagem(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  int red;
  F10sContagem p;

  if (!ctx) return;
  red = f10s_reduzido(ctx);
  p = f10s_contagem_pose(ctx, agoraMs >= ctx->cdEnterMs ? (double)(agoraMs - ctx->cdEnterMs) : 0.0, red);

  /* Digito grande com troca 110+110 ms sem sobreposicao (M5) */
  if (p.digito > 0 && ctx->cdSwapMs > 0u && agoraMs >= ctx->cdSwapMs && ctx->cdOldDigit > 0 && ctx->cdOldDigit != p.digito) {
    F10M5Digit sw = f10_m5_digit_swap((double)(agoraMs - ctx->cdSwapMs), ctx->cdOldDigit, p.digito, red);
    p.digito = sw.digit;
    p.digA *= (float)sw.alpha;
    p.digSc = (float)sw.scale;
  }
  f10s_desenhar_cena_contagem(ctx, m, agoraMs, p);

  /* Pergunta "Sair da sala?" (M2) sobre a contagem viva (sem suspender prazo do servidor). */
  if (p.lobby <= 0.005f) f10s_desenhar_camadas(ctx, m, agoraMs, 0, (F10Frame){ 0.0, 0.0, 0, 0 }, 1.0f);
}

/* A contagem caiu: os discos voltam aos lugares e a ilha reaparece por baixo. */
static int f10s_desenhar_volta_contagem(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  const int red = f10s_reduzido(ctx);
  const double dur = red ? (double)F10_FADE : (double)F10_M5_ENTER_MS;
  F10sContagem p;
  double ms;
  float v;
  if (!ctx->countdown.cancelled_by_drop || !ctx->cdExitMs || agoraMs < ctx->cdExitMs) return 0;
  ms = (double)(agoraMs - ctx->cdExitMs);
  if (ms >= dur) return 0;
  p = f10s_contagem_pose(ctx, (double)(ctx->cdExitMs - ctx->cdEnterMs), red);
  v = (float)(red ? ms / dur : f10_smoothstep(ms / dur));
  p.texto *= (float)f10_unit(1.0 - 2.5 * v);
  p.digA = p.texto;
  p.lobby += (1.0f - p.lobby) * (float)f10_unit((v - 0.3) / 0.7);
  p.momento *= 1.0f - v;
  p.disco *= red ? 1.0f : 1.0f - v;
  f10s_desenhar_cena_contagem(ctx, m, agoraMs, p);
  return 1;
}

/* ---- Desenho: Inicio no Cinema (C-04, M5 saida / M6 -> player) ----------- */
void f10_sala_desenhar_cinema(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  int vid, red, nb, focusedIdx = 0, i;
  F10FocusItem items[2];
  GfxRect tela;
  float headerA = 1.0f, veilA, restoA = 0.0f, x, y;
  TxtLinha th;

  if (!ctx) return;
  vid = f10s_vidro(ctx);
  red = f10s_reduzido(ctx);
  tela = f10s_tela_real(ctx);

  if (ctx->cinemaStartMs > 0u) {
    double elapsed = (agoraMs >= ctx->cinemaStartMs) ? (double)(agoraMs - ctx->cinemaStartMs) : 0.0;
    F10M6Frame m6 = f10_m6_eval(elapsed, vid, red);
    headerA = (float)m6.header_alpha;
    veilA = (float)(m6.veil / (vid ? F10_VEIL_GLASS_LOBBY : F10_VEIL_SOLID));
  } else if (ctx->cdExitMs > 0u && agoraMs >= ctx->cdExitMs) {
    double elapsed = (double)(agoraMs - ctx->cdExitMs);
    F10M5Exit ex = f10_m5_exit_to_cinema(elapsed, vid, red);
    /* A contagem apaga por cima do video que comecou; o cabecalho, que ocupa o
     * mesmo canto, so entra depois. O fundo dela cobre o veu enquanto existe. */
    headerA = (float)(red ? f10_unit((elapsed - 60.0) / 60.0) : f10_smoothstep((elapsed - 120.0) / 200.0));
    veilA = 1.0f;
    restoA = ctx->cdEnterMs > 0u ? (float)(red ? f10_unit(1.0 - elapsed / 60.0) : ex.content_alpha) : 0.0f;
  } else {
    veilA = 1.0f;
  }

  f10s_cor_tok(tela, 0.0f, vid ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO, veilA);
  {
    const float posT[2] = { 0.0f, 1.0f };
    const unsigned corT[2] = { f10s_pack_rgba(0, 0, 0, (int)(89.0f * headerA)), f10s_pack_rgba(0, 0, 0, 0) };
    gfx_degrade((GfxRect){ tela.x, tela.y, tela.w, 200.0f }, 0.0f, 0, 2, posT, corT);
  }
  {
    const float posB[2] = { 0.0f, 1.0f };
    const unsigned corB[2] = { f10s_pack_rgba(0, 0, 0, 0), f10s_pack_rgba(0, 0, 0, (int)(204.0f * headerA)) };
    float yB = tela.y + tela.h * (660.0f / 1080.0f);
    gfx_degrade((GfxRect){ tela.x, yB, tela.w, (tela.y + tela.h) - yB + 2.0f }, 0.0f, 0, 2, posB, corB);
  }

  if (restoA > 0.005f) {
    F10sContagem p = f10s_contagem_pose(ctx, 1000.0, red);
    p.digito = 1;
    p.tudo = restoA;
    f10s_desenhar_cena_contagem(ctx, m, agoraMs, p);
  }
  if (headerA > 0.005f) {
    const float px = 120.0f * (1.0f + ctx->margem) - ctx->sobraX;
    th = f10s_medir_tok(TXT_PAPEL_DISPLAY, i18n("O título começou"), NV_C_GLASS_FG, 0.0f);
    txt_desenhar_alpha(th, px, 39.0f + ctx->cantoY, headerA);
    if (m) {
      char leg[240];
      int tNum = 0, eNum = 0, outros = 0, j;
      const char *colon = strchr(m->sala.ep, ':');
      const char *tit = m->sala.titulo[0] ? m->sala.titulo : juntos_titulo();
      const char *outro = NULL;
      if (colon) (void)sscanf(colon + 1, "%d:%d", &tNum, &eNum);
      for (j = 0; j < m->sala.n; j++) {
        if (strcmp(m->sala.m[j].id, m->eu) != 0) {
          if (!outro) outro = m->sala.m[j].nome;
          outros++;
        }
      }
      if (outros == 1 && outro && outro[0] && tNum > 0 && eNum > 0) {
        snprintf(leg, sizeof leg, i18n("Você e %s · %s · Temporada %d · Episódio %d"), outro, tit, tNum, eNum);
      } else if (outros >= 2 && outro && outro[0]) {
        char eMais[96], epTit[180];
        snprintf(eMais, sizeof eMais, i18n("%s e mais %d"), outro, outros - 1);
        if (tNum > 0 && eNum > 0) snprintf(epTit, sizeof epTit, i18n("%s · Temporada %d · Episódio %d"), tit, tNum, eNum);
        else snprintf(epTit, sizeof epTit, "%s", tit);
        snprintf(leg, sizeof leg, i18n("%s · %s"), eMais, epTit);
      } else if (tNum > 0 && eNum > 0) {
        snprintf(leg, sizeof leg, i18n("%s · Temporada %d · Episódio %d"), tit, tNum, eNum);
      } else {
        snprintf(leg, sizeof leg, "%s", tit);
      }
      f10s_texto_tok(layout_tv_ativo() ? TXT_VOD_18M : TXT_PAPEL_CAPTION, leg, px + (float)th.w + 24.0f, 52.0f + ctx->cantoY,
                     NV_C_GLASS_FG_88, headerA, 1080.0f);
    }

    nb = f10s_cinema_build_items(m, items);
    if (nb > 0) focusedIdx = f10_focus_resolve(items, nb, &ctx->focoSala, F10_ACT_ASSISTIR);
    x = px;
    y = 928.0f + ctx->sobraY - 92.0f * ctx->margem;
    for (i = 0; i < nb; i++) {
      const char *rot = items[i].action_id == F10_ACT_ASSISTIR ? i18n("Assistir")
                      : items[i].action_id == F10_ACT_PEDIR_PAUSA ? i18n("Pedir pausa")
                      : items[i].action_id == F10_ACT_CONTINUAR ? i18n("Continuar")
                      : i18n("Pausar");
      const char *ic = (items[i].action_id == F10_ACT_ASSISTIR || items[i].action_id == F10_ACT_CONTINUAR)
                     ? "aj_play" : "aj_pause";
      float w = f10s_medir_botao(rot, ic);
      GfxRect br = { x, y, w, 60.0f };
      int transp = (items[i].action_id != F10_ACT_ASSISTIR);
      if (ctx->cinemaStartMs == 0u) {
        f10s_pont_alvo(ctx, br, f10s_ptr_focar_cinema, f10s_ptr_ativar_cinema, i, 0);
      }
      f10s_desenhar_botao(ctx, br, rot, ic, i == focusedIdx, 0, transp, vid, headerA);
      x += w + 12.0f;
    }
  }

  /* M6: 1 unico relogio sempre acima da superficie a 100% durante toda a transicao! */
  f10s_desenhar_relogio(ctx, m, 1872.0f + ctx->cantoX - REL_PAD, REL_YC - 20.0f + ctx->cantoY, 1.0f);
}

/* ---- Desenho: D-01 T39 Sala descartada no Detalhe (M15) ------------------ */
void f10_sala_desenhar_t39(F10UiCtx *ctx, uint64_t agoraMs) {
  int vid, red;
  F10Frame fr;
  F10M15Pose pose;
  GfxRect r;
  float bodyA, avA;
  TxtLinha tl;
  char hora[16], ini[8];
  const char *avUrl = NULL, *avNome = NULL;
  float rightEdge, clockY;

  if (!ctx) return;
  if (ctx->t39Ativo && !ctx->surfT39.active) {
    if (!ctx->t39DesdeMs) ctx->t39DesdeMs = agoraMs;
    f10_surf_open(&ctx->surfT39, ctx->t39DesdeMs);
  }
  if (!ctx->surfT39.active) return;

  vid = f10s_vidro(ctx);
  red = f10s_reduzido(ctx);
  fr = f10_surf_eval(&ctx->surfT39, agoraMs, red);
  if (fr.g <= 0.005 && !ctx->surfT39.open) return;

  pose = f10_m15_eval(fr, red);
  pose.rect = f10s_canto(ctx, pose.rect);
  r = f10_ui_rect(pose.rect);
  bodyA = (float)pose.content_alpha;
  avA = (float)pose.avatar_alpha;

  if (ctx->host.desenhar_ilha_aviso) {
    ctx->host.desenhar_ilha_aviso(ctx->host.u, F10_AVISO_T39_DESCARTADA, "aj_log-out",
                                  NULL, NULL, i18n("Sala descartada"),
                                  pose.rect.w, (float)fr.g, bodyA);
    return;
  }

  f10s_desenhar_superficie(r, r.h * 0.5f, vid, NV_C_ISLAND_SOLID_FILL, 1.0f, 1);

  if (bodyA > 0.01f) {
    GfxRecorteAnt clip = gfx_recorte_dentro(r.x + 8.0f, r.y, r.w - 16.0f, r.h);
    tl = f10s_medir_tok(TXT_PAPEL_BODY, i18n("Sala descartada"), NV_C_GLASS_FG, r.w - 200.0f);
    f10s_icone_tok((GfxRect){ r.x + 22.0f, r.y + (r.h - 24.0f) * 0.5f, 24.0f, 24.0f },
                   "aj_log-out", NV_C_GLASS_FG, bodyA);
    txt_desenhar_alpha(tl, r.x + 56.0f, r.y + (r.h - (float)tl.h) * 0.5f, bodyA);
    f10s_cor_tok((GfxRect){ r.x + 56.0f + (float)tl.w + 16.0f, r.y + (r.h - 20.0f) * 0.5f, 1.0f, 20.0f },
                 0.0f, NV_C_GLASS_DIVIDER, bodyA);
    gfx_recorte_voltar(clip);
  }

  /* M15 excecao confirmada: hora permanece visivel, avatar entra/sai em fade (pose.avatar_alpha). */
  rightEdge = r.x + r.w - REL_PAD;
  clockY = r.y + r.h * 0.5f;
  f10s_obter_hora_ctx(ctx, hora, sizeof hora);
  rel_so_hora(rightEdge - (avA > 0.01f ? REL_COLA : 0.0f), clockY, hora, 1.0f);
  if (avA > 0.01f) {
    GfxRect av = { rightEdge - REL_AV, clockY - REL_AV * 0.5f, REL_AV, REL_AV };
    rel_fio(rightEdge - REL_AV - REL_GAP - 1.0f, clockY, avA);
    f10s_obter_perfil_ctx(ctx, NULL, ini, sizeof ini, &avUrl, &avNome);
    if (avUrl && avUrl[0] && tex_obter_larg(avUrl, av.w)) {
      rec_avatar(av, avUrl, avNome, avNome, avA);
    } else {
      TxtLinha ti;
      f10s_cor_tok(av, 0.5f, NV_C_SOLID_CHIP, avA);
      f10s_cor_tok(av, 0.5f, f10_ui_cor_perfil(avNome, 0), 0.42f * avA);
      f10s_anel_tok(av, 0.5f, 1.5f, f10_ui_cor_perfil(avNome, 0), 0.80f * avA);
      ti = f10s_medir_tok(TXT_PAPEL_CAPTION, ini, NV_C_GLASS_FG, 0.0f);
      txt_desenhar_alpha(ti, av.x + (av.w - (float)ti.w) * 0.5f, av.y + (av.h - (float)ti.h) * 0.5f, avA);
    }
  }
}

/* ---- Bloco da Sala na Folha Fontes (L-13) -------------------------------- */
float f10_sala_bloco_fontes_h(const F10UiCtx *ctx, const JsMotor *m) {
  int n;
  (void)ctx;
  if (!m || m->sala.n <= 0) return 0.0f;
  n = m->sala.n < F10_UI_SEATS_MAX ? m->sala.n : F10_UI_SEATS_MAX;
  return 44.0f + 12.0f + (float)n * 60.0f + 21.0f;
}

void f10_sala_bloco_fontes_desenhar(F10UiCtx *ctx, const JsMotor *m,
                                    float x, float y, float w, float a) {
  int n, i, red;
  float blockH;
  GfxRect card;

  if (!m || m->sala.n <= 0 || a <= 0.005f) return;
  n = m->sala.n < F10_UI_SEATS_MAX ? m->sala.n : F10_UI_SEATS_MAX;
  red = f10s_reduzido(ctx);

  f10s_texto_tok(TXT_PAPEL_BODY_L,
                 juntos_sou_anfitriao() ? i18n("Escolha uma fonte para começar")
                                        : i18n("Esperando o anfitrião escolher uma fonte"),
                 x + 16.0f, y + 8.0f, NV_C_GLASS_FG, a, w - 32.0f);
  y += 44.0f;

  blockH = (float)n * 60.0f + 12.0f;
  card = (GfxRect){ x, y, w, blockH };
  f10s_cor_tok(card, 22.0f / blockH, NV_C_CARD_SOFT, a);

  for (i = 0; i < n; i++) {
    const JsMembro *p = &m->sala.m[i];
    const char *url = NULL, *quem = NULL;
    float ry = y + 6.0f + (float)i * 60.0f;
    int sem = f10s_membro_sem_fonte(ctx, m, p);
    int pr = !sem && f10s_membro_pronto(p);
    char detBuf[120], stBuf[80];
    const char *nomeExib;
    uint32_t stTok;
    TxtLinha ts;
    float rx;

    f10s_rosto_membro(ctx, m, p, &url, &quem);
    f10s_desenhar_avatar_disco((GfxRect){ x + 16.0f, ry + 8.0f, 44.0f, 44.0f },
                               url, quem, p->id, i, p->on ? a : 0.45f * a);

    nomeExib = !strcmp(p->id, m->eu) ? i18n("Você") : (quem ? quem : "");
    f10s_texto_tok(TXT_PAPEL_BODY_L, nomeExib, x + 76.0f, ry + 4.0f, NV_C_GLASS_FG, a, w * 0.42f);

    /* Sem a fonte pronta a linha diz o aparelho (L-13: «Samsung · Tizen»). */
    if (p->on && p->fonte[0] && pr) {
      if (p->altura > 0) {
        char res[24];
        snprintf(res, sizeof res, "%dp", p->altura);
        snprintf(detBuf, sizeof detBuf, i18n("%s · %s"), f10s_fonte_texto(p->fonte), res);
      } else {
        snprintf(detBuf, sizeof detBuf, "%s", f10s_fonte_texto(p->fonte));
      }
    } else {
      snprintf(detBuf, sizeof detBuf, "%s", f10s_plataforma_texto(p));
    }
    f10s_texto_tok(TXT_PAPEL_CAPTION, detBuf, x + 76.0f, ry + 35.0f, NV_C_GLASS_FG_66, a, w * 0.42f);

    stTok = sem ? NV_C_PRESSURE_WARN : pr ? NV_C_PRESSURE_OK : NV_C_GLASS_FG_88;
    if (sem) {
      snprintf(stBuf, sizeof stBuf, "%s", i18n("Sem fonte"));
    } else if (pr) {
      if (p->altura > 0) {
        char res[24];
        snprintf(res, sizeof res, "%dp", p->altura);
        snprintf(stBuf, sizeof stBuf, i18n("%s · %s"), i18n("Pronto"), res);
      } else {
        snprintf(stBuf, sizeof stBuf, "%s", i18n("Pronto"));
      }
    } else if (!strcmp(p->st, "procurando")) {
      snprintf(stBuf, sizeof stBuf, "%s", i18n("Procurando fonte"));
    } else if (p->pct > 0) {
      snprintf(stBuf, sizeof stBuf, "%s %d%%", i18n("Carregando"), p->pct);
    } else {
      snprintf(stBuf, sizeof stBuf, "%s", i18n("Carregando"));
    }

    ts = f10s_medir_tok(TXT_PAPEL_CAPTION_STRONG, stBuf, stTok, w * 0.42f);
    rx = x + w - 16.0f - (float)ts.w;
    if (!sem && !pr && strcmp(p->st, "procurando") != 0) {
      F10Spinner spCopy;
      F10SpinnerPose sp;
      float cr, cg, cb, ca;
      GfxRect irSp = { rx - 30.0f, ry + 20.0f, 20.0f, 20.0f };
      if (ctx) spCopy = ctx->seatSpin[i];
      else f10_m10_reset(&spCopy);
      sp = f10_m10_step(&spCopy, 0.0, 1, 0, red);
      f10s_anel_tok(irSp, 0.5f, 2.2f, NV_C_GLASS_DIVIDER, a);
      f10s_unpack_tok(stTok, &cr, &cg, &cb, &ca);
      gfx_arco(irSp, 2.2f, (float)sp.start_turns,
               (p->pct > 0 && p->pct < 100) ? fmaxf(0.25f, (float)p->pct / 100.0f) : (float)sp.sweep_turns,
               cr, cg, cb, ca * (float)sp.ring_alpha * a);
    } else {
      const char *ic = sem ? "aj_triangle-alert" : pr ? "aj_check" : "aj_search";
      f10s_icone_tok((GfxRect){ rx - 32.0f, ry + 19.0f, 22.0f, 22.0f }, ic, stTok, a);
    }
    txt_desenhar_alpha(ts, rx, ry + (60.0f - (float)ts.h) * 0.5f, a);
  }
}

#endif /* NV_JUNTOSUI_SALA_INC */
