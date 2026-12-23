/* Fluxo 10 (Assistir Juntos) - Onda 1 Trilha B:
 * Player P-01..P-23:
 *  - Chat M7 (P-01), Regua M8 (P-02/P-21), Anel de pressao P-17 (500 ms)
 *  - Painel da sala M1b/M1c (P-03, P-11, P-19, P-20) com moderacao N13/N14 e foco por ID
 *  - Perguntas M2 (P-05, P-06 T33, P-07 sucessor confirmado)
 *  - Reconexao & Avisos unificados da Ilha M9/M10/M10b/M11 (P-04, P-08..P-10, P-12 N05,
 *    P-14/P-15 N02 pos-posse, P-16 Companion confirmado, P-22 Trava saiu)
 *  - Trava T41b no player (P-23: 540,276 . 840x529, 3 acoes 66 px, licenca nao libera antes da resposta)
 *
 * Propriedade exclusiva da Trilha B. Todos os simbolos internos usam prefixo f10p_
 * para convivencia limpa com juntosui.c e juntosui_sala.inc na costura da Onda 2.
 */
#ifndef NV_JUNTOSUI_PLAYER_INC
#define NV_JUNTOSUI_PLAYER_INC

#include "juntosui_priv.h"
#include "ajustes.h"
#include "idioma.h"
#include "layout.h"
#include "player.h"
#include "recomenda.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Contexto transiente de ponteiro durante o quadro de desenho (Codex P1-3). */
static F10UiCtx *f10p_ptr_ctx;
static const JsMotor *f10p_ptr_m;
static uint64_t f10p_ptr_agora;

static int f10p_pont_pronto(const F10UiCtx *ctx, const F10Surface *surf) {
  if (!ctx) return 0;
  if (ctx->navGuard.opening || ctx->navGuard.closing) return 0;
  if (surf && surf->active && !surf->last.input) return 0;
  return 1;
}

static void f10p_pont_alvo(const F10UiCtx *ctx, GfxRect r,
                           PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (!ctx) return;
  ponteiro_alvo(r.x + ctx->origemX, r.y + ctx->origemY, r.w, r.h, focar, ativar, a, b);
}

static void f10p_alvo_recortado(const F10UiCtx *ctx, GfxRect r, GfxRect clip,
                                PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  float x0, y0, x1, y1;
  if (!ctx || r.w <= 0.0f || r.h <= 0.0f || clip.w <= 0.0f || clip.h <= 0.0f) return;
  x0 = fmaxf(r.x, clip.x);
  y0 = fmaxf(r.y, clip.y);
  x1 = fminf(r.x + r.w, clip.x + clip.w);
  y1 = fminf(r.y + r.h, clip.y + clip.h);
  if (x1 <= x0 || y1 <= y0) return;
  f10p_pont_alvo(ctx, (GfxRect){ x0, y0, x1 - x0, y1 - y0 }, focar, ativar, a, b);
}

static void f10p_pont_fundo(const F10UiCtx *ctx, PonteiroFn ativar) {
  float w = 1920.0f + (ctx ? ctx->origemX * 2.0f : 0.0f);
  float h = 1080.0f + (ctx ? ctx->origemY * 2.0f : 0.0f);
  ponteiro_alvo(0.0f, 0.0f, w, h, NULL, ativar, 0, 0);
}

static void f10p_ptr_sem_acao(int a, int b) { (void)a; (void)b; }

/* ---- Helpers puros de cor, texto e ambiente (zero hex literal / zero RGB solto) ---- */
static void f10p_unpack_tok(uint32_t tok, float *r, float *g, float *b, float *a) {
  if (r) *r = GFX_TOK_R(tok);
  if (g) *g = GFX_TOK_G(tok);
  if (b) *b = GFX_TOK_B(tok);
  if (a) *a = GFX_TOK_A(tok);
}

static unsigned f10p_pack_rgba(int r, int g, int b, int a) {
  return ((unsigned)(r & 255) << 24) | ((unsigned)(g & 255) << 16) |
         ((unsigned)(b & 255) << 8) | (unsigned)(a & 255);
}

static void f10p_cor_tok(GfxRect r, float raio, uint32_t tok, float aMult) {
  float cr, cg, cb, ca;
  f10p_unpack_tok(tok, &cr, &cg, &cb, &ca);
  gfx_cor(r, raio, cr, cg, cb, ca * aMult);
}

static void f10p_anel_tok(GfxRect r, float raio, float esp, uint32_t tok, float aMult) {
  float cr, cg, cb, ca;
  f10p_unpack_tok(tok, &cr, &cg, &cb, &ca);
  gfx_anel(r, raio, esp, cr, cg, cb, ca * aMult);
}

static void f10p_icone_tok(GfxRect r, const char *nome, uint32_t tok, float aMult) {
  float cr, cg, cb, ca;
  if (!nome || !nome[0]) return;
  f10p_unpack_tok(tok, &cr, &cg, &cb, &ca);
  gfx_icone(r, nome, cr, cg, cb, ca * aMult);
}

static void f10p_texto_tok(TxtEstilo es, const char *s, float x, float y,
                           uint32_t tok, float aMult, float maxW) {
  float cr, cg, cb, ca;
  int ir, ig, ib;
  TxtLinha l;
  if (!s || !s[0] || aMult <= 0.004f) return;
  f10p_unpack_tok(tok, &cr, &cg, &cb, &ca);
  ir = (int)(cr * 255.0f + 0.5f);
  ig = (int)(cg * 255.0f + 0.5f);
  ib = (int)(cb * 255.0f + 0.5f);
  l = maxW > 0.0f ? txt_linha_corta(es, s, ir, ig, ib, 255, maxW)
                  : txt_linha(es, s, ir, ig, ib, 255);
  txt_desenhar_alpha(l, x, y, aMult * ca);
}

static void f10p_desenhar_foco_linha(const F10UiCtx *ctx, GfxRect r, float raioPx, float alpha) {
  F10FocusPalette pal;
  float raio;
  if (alpha <= 0.004f || r.h <= 0.0f) return;
  if (ctx && ctx->host.desenhar_foco_linha) {
    ctx->host.desenhar_foco_linha(ctx->host.u, r, raioPx, alpha);
    return;
  }
  pal = f10_ui_focus_palette();
  raio = raioPx > 0.0f ? (raioPx / r.h) : 0.5f;
  if (raio > 0.5f) raio = 0.5f;
  f10p_cor_tok(r, raio, pal.bg, alpha);
  f10p_anel_tok(r, raio, pal.inner_stroke_px, NV_C_TEXT_PRIMARY, alpha);
}

static void f10p_desenhar_relogio(const F10UiCtx *ctx, float rightEdge, float y, float alpha) {
  if (alpha <= 0.004f) return;
  if (ctx && ctx->host.desenhar_relogio) {
    ctx->host.desenhar_relogio(ctx->host.u, rightEdge, y, alpha);
    return;
  }
  juntosui_desenhar_relogio(rightEdge, y, alpha);
}

static int f10p_vidro(const F10UiCtx *ctx) {
  if (ctx && ctx->host.vidro) return ctx->host.vidro(ctx->host.u) ? 1 : 0;
  return ajustes_vidro() ? 1 : 0;
}

static int f10p_reduzido(const F10UiCtx *ctx) {
  if (ctx && ctx->host.reduzido) return ctx->host.reduzido(ctx->host.u) ? 1 : 0;
  return ajustes_animacoes_reduzidas_usuario() ? 1 : 0;
}

static int f10p_osd_visivel(const F10UiCtx *ctx) {
  if (ctx && ctx->host.osd_visivel) return ctx->host.osd_visivel(ctx->host.u) ? 1 : 0;
  return player_controles_visiveis() ? 1 : 0;
}

static int f10p_no_player(const F10UiCtx *ctx) {
  if (ctx && ctx->host.no_player) return ctx->host.no_player(ctx->host.u) ? 1 : 0;
  return juntos_no_player() ? 1 : 0;
}

static int f10p_eh_infantil(const JsMotor *m) {
  if (m && jsm_sou_infantil(m)) return 1;
  return juntos_perfil_infantil() ? 1 : 0;
}

static int f10p_sou_anfitriao(const JsMotor *m) {
  if (m && m->temSala) return jsm_sou_anfitriao(m) ? 1 : 0;
  return juntos_sou_anfitriao() ? 1 : 0;
}

static int f10p_pode_controlar(const JsMotor *m) {
  if (m && m->temSala) return jsm_pode_controlar(m) ? 1 : 0;
  return juntos_pode_controlar() ? 1 : 0;
}

static int f10p_sucessor_confirmado(const JsMotor *m, char *dst, size_t cap) {
  if (dst && cap > 0u) dst[0] = '\0';
  if (m && m->temSala && jsm_sucessor_confirmado(m, dst, cap)) return 1;
  if (juntos_sucessor_confirmado(dst, cap)) return 1;
  return 0;
}

static int f10p_eh_ok(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}

static int f10p_eh_ch_up(const SDL_Event *e) {
  SDL_Keycode k;
  int sc;
  if (!e) return 0;
  k = e->key.keysym.sym;
  sc = (int)e->key.keysym.scancode;
  return k == SDLK_PAGEUP || sc == NV_SCANCODE_CH_UP || k == SDLK_s || sc == NV_SCANCODE_BLUE;
}

static int f10p_eh_ch_down(const SDL_Event *e) {
  SDL_Keycode k;
  int sc;
  if (!e) return 0;
  k = e->key.keysym.sym;
  sc = (int)e->key.keysym.scancode;
  return k == SDLK_PAGEDOWN || sc == NV_SCANCODE_CH_DOWN;
}

static F10Dir f10p_dir_de_tecla(SDL_Keycode k) {
  if (k == SDLK_LEFT) return F10_DIR_LEFT;
  if (k == SDLK_RIGHT) return F10_DIR_RIGHT;
  if (k == SDLK_UP) return F10_DIR_UP;
  if (k == SDLK_DOWN) return F10_DIR_DOWN;
  return F10_DIR_NONE;
}

static const char *f10p_frase_rotulo(const char *k) {
  if (!k || !k[0]) return "";
  if (!strcmp(k, "que_cena")) return i18n("Que cena!");
  if (!strcmp(k, "volta_10s")) return i18n("Volta 10 s?");
  if (!strcmp(k, "ja_volto")) return i18n("Já volto");
  /* Compatibilidade com chaves legadas enviadas por clientes antigos. */
  if (!strcmp(k, "pausa_rapidinho")) return i18n("Pausa rapidinho");
  if (!strcmp(k, "volta_um_pouco")) return i18n("Volta um pouco");
  if (!strcmp(k, "legenda")) return i18n("Legenda?");
  return "";
}

static const char *f10p_nome_membro(const JsMotor *m, const char *id, const char *reserva) {
  const JsMembro *p = (m && id && id[0]) ? jsm_membro(m, id) : NULL;
  if (p && p->nome[0]) return p->nome;
  return (reserva && reserva[0]) ? reserva : "?";
}

static const char *f10p_av_membro(const JsMotor *m, const char *id) {
  const JsMembro *p = (m && id && id[0]) ? jsm_membro(m, id) : NULL;
  return (p && p->av[0]) ? p->av : "";
}

static int f10p_prox_espera(const JsMotor *m) {
  int cur = (m && m->temSala && m->sala.espera > 0) ? m->sala.espera : 20;
  return cur == 20 ? 60 : (cur == 60 ? 10 : 20);
}

static GfxRect f10p_tela_rect(const F10UiCtx *ctx) {
  float ox = ctx ? ctx->origemX : 0.0f;
  float oy = ctx ? ctx->origemY : 0.0f;
  return (GfxRect){ -ox, -oy, 1920.0f + ox * 2.0f, 1080.0f + oy * 2.0f };
}

/* Desenha casca de superficie (Folha ou Pergunta) respeitando Vidro x Solido (sem blur no Solido). */
static void f10p_desenhar_casca(const F10UiCtx *ctx, GfxRect r, float raioPx,
                                int modal, float veuA, float alpha) {
  int vid = f10p_vidro(ctx);
  float raio = (r.h > 1.0f) ? (raioPx / r.h) : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  if (veuA > 0.002f) {
    /* Veu oficial sobre player: 45% Vidro (NV_C_VEU_PERGUNTA_VIDRO) / 42% Solido (NV_C_VEU_TELA_SOLIDO). */
    GfxRect tela = f10p_tela_rect(ctx);
    uint32_t tokVeu = vid ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    gfx_cor(tela, 0.0f, GFX_TOK_RGB(tokVeu), veuA);
  }
  if (alpha <= 0.004f) return;
  gfx_sombra_caixa(r, raioPx, 0.0f, 8.0f, 24.0f,
                   f10p_pack_rgba(0, 0, 0, (int)((vid ? 150.0f : 190.0f) * alpha)));
  if (vid) {
    int rimAnt = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    (void)modal;
    gfx_vidro_folha(r, raio, alpha);
    gfx_luz_canto(r, raio, 0.0f, 0.0f, 0.65f, 1.0f, 1.0f, 1.0f, 0.07f * alpha);
    gfx_vidro_sem_aro = rimAnt;
  } else {
    f10p_cor_tok(r, raio, NV_C_SOLID_SHEET_BG, alpha);
    f10p_anel_tok(r, raio, 1.0f, NV_C_ISLAND_SOLID_STROKE, alpha);
  }
}

static const char *f10p_eu_avatar_nome(const F10UiCtx *ctx, const JsMotor *m, const JsMembro *eu) {
  if (ctx && ctx->euAvatarNome[0]) return ctx->euAvatarNome;
  if (ctx && ctx->shotInicial[0]) return ctx->shotInicial;
  if (eu && eu->nome[0]) return eu->nome;
  if (m && m->temSala) {
    const JsMembro *p = jsm_membro(m, m->eu);
    if (p && p->nome[0]) return p->nome;
  }
  return "Ana";
}

static const char *f10p_eu_avatar_url(const F10UiCtx *ctx, const JsMotor *m, const JsMembro *eu) {
  if (eu && eu->av[0]) return eu->av;
  if (ctx && ctx->euAvatarUrl[0]) return ctx->euAvatarUrl;
  if (m && m->temSala) {
    const JsMembro *p = jsm_membro(m, m->eu);
    if (p && p->av[0]) return p->av;
  }
  return "";
}

static void f10p_desenhar_avatar_circulo(GfxRect av, const char *url, const char *nome,
                                         const char *chaveId, int idxCor, float alpha) {
  if (alpha <= 0.004f) return;
  if (url && url[0] && tex_obter_larg(url, av.w)) {
    rec_avatar(av, url, nome, chaveId, alpha);
    return;
  }
  {
    char ini[8];
    const char *src = (nome && nome[0]) ? nome : "?";
    uint32_t corP = f10_ui_cor_perfil(nome && nome[0] ? nome : chaveId, idxCor);
    TxtLinha ti;
    float fr, fg, fb, fa;
    f10_utf8_inicial(src, ini, sizeof ini);
    f10p_cor_tok(av, 0.5f, NV_C_SOLID_CHIP, alpha);
    f10p_cor_tok(av, 0.5f, corP, 0.42f * alpha);
    f10p_anel_tok(av, 0.5f, 1.5f, corP, 0.80f * alpha);
    f10p_unpack_tok(NV_C_GLASS_FG, &fr, &fg, &fb, &fa);
    ti = txt_linha(av.w >= 40.0f ? TXT_PAPEL_BODY : TXT_PAPEL_CAPTION, ini,
                   (int)(fr * 255.0f + 0.5f), (int)(fg * 255.0f + 0.5f),
                   (int)(fb * 255.0f + 0.5f), 255);
    txt_desenhar_alpha(ti, av.x + (av.w - (float)ti.w) * 0.5f,
                       av.y + (av.h - (float)ti.h) * 0.5f, alpha * fa);
  }
}

/* ---- Chat M7 (P-01): pilha de ate 3 linhas, x+24, passo 52 px, filtro infantil ---- */
static void f10p_chat_inserir(F10UiCtx *ctx, const JsMotor *m, F10MsgKind kind,
                              const char *quem, const char *icone, const char *txt,
                              uint64_t agoraMs, uint64_t vidaMs) {
  int inf = f10p_eh_infantil(m);
  const JsMembro *p;
  int i, alvo = -1;
  double baseY;

  if (!ctx || !f10_kids_allow_display(inf, kind)) return;

  /* 4a linha expulsa a mais antiga (menor desdeMs) na mesma hora (contrato M7). */
  for (i = 0; i < F10_UI_CHAT_MAX; i++) {
    if (ctx->chat[i].ateMs <= agoraMs) {
      alvo = i;
      break;
    }
  }
  if (alvo < 0) {
    alvo = 0;
    for (i = 1; i < F10_UI_CHAT_MAX; i++) {
      if (ctx->chat[i].desdeMs < ctx->chat[alvo].desdeMs) alvo = i;
    }
  }

  /* Desloca slots existentes para manter a mais nova no topo (indice 0). */
  if (alvo > 0) {
    memmove(&ctx->chat[1], &ctx->chat[0], sizeof(ctx->chat[0]) * (size_t)alvo);
  }

  memset(&ctx->chat[0], 0, sizeof ctx->chat[0]);
  p = (m && quem && quem[0]) ? jsm_membro(m, quem) : NULL;
  snprintf(ctx->chat[0].quem, sizeof ctx->chat[0].quem, "%s", quem ? quem : "");
  snprintf(ctx->chat[0].nome, sizeof ctx->chat[0].nome, "%s",
           p && p->nome[0] ? p->nome : "");
  snprintf(ctx->chat[0].av, sizeof ctx->chat[0].av, "%s", p ? p->av : "");
  if (icone && icone[0]) snprintf(ctx->chat[0].icone, sizeof ctx->chat[0].icone, "%s", icone);
  if (txt && txt[0]) snprintf(ctx->chat[0].txt, sizeof ctx->chat[0].txt, "%s", txt);
  ctx->chat[0].kind = kind;
  ctx->chat[0].viaCelular = (p && (p->cel || !strcmp(p->plat, "celular"))) ? 1 : 0;
  ctx->chat[0].desdeMs = agoraMs;
  ctx->chat[0].ateMs = agoraMs + vidaMs;
  baseY = f10_m7_base_y(ctx->surfRegua.active ? ctx->surfRegua.last.g : 0.0, ctx->reduzido);
  ctx->chat[0].yCur = baseY;
  ctx->chat[0].yInit = 1;

  /* Historico persistente (mais antigo -> mais novo) para a secao Mensagens de P-03 / P-11. */
  if (ctx->chatHistN < F10_UI_CHAT_MAX) {
    ctx->chatHist[ctx->chatHistN++] = ctx->chat[0];
  } else {
    memmove(&ctx->chatHist[0], &ctx->chatHist[1], sizeof(ctx->chatHist[0]) * (F10_UI_CHAT_MAX - 1));
    ctx->chatHist[F10_UI_CHAT_MAX - 1] = ctx->chat[0];
  }
}

/* P-04 já mostra o último texto na Ilha. M7 mantém a linha no histórico e
 * volta a desenhá-la quando outra superfície ocupa a Ilha (por exemplo, P-02). */
static int f10p_chat_linha_na_ilha(const F10UiCtx *ctx) {
  int i;
  if (ctx->camada != F10_CAM_NADA || !ctx->surfIlha.active ||
      ctx->ilhaAvisoAtual != F10_AVISO_MSG || !ctx->island.toast_active ||
      strcmp(ctx->island.toast_key, "p04_msg") != 0) return -1;
  for (i = 0; i < F10_UI_CHAT_MAX; i++) {
    const F10ChatLine *ln = &ctx->chat[i];
    if (ln->kind == F10_MSG_CHAT && ln->ateMs == ctx->island.toast_until_ms &&
        ln->txt[0] && strstr(ctx->ilhaTexto, ln->txt)) return i;
  }
  return -1;
}

static void f10p_chat_atualizar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs, float dt) {
  int i, slot = 0;
  int naIlha = f10p_chat_linha_na_ilha(ctx);
  int inf = f10p_eh_infantil(m);
  double trayG = ctx->surfRegua.active ? ctx->surfRegua.last.g : 0.0;
  double baseY = f10_m7_base_y(trayG, ctx->reduzido);
  for (i = 0; i < F10_UI_CHAT_MAX; i++) {
    F10ChatLine *ln = &ctx->chat[i];
    if (ln->ateMs <= agoraMs) {
      ln->ateMs = 0u;
      continue;
    }
    if (!f10_kids_allow_display(inf, ln->kind)) {
      ln->ateMs = 0u;
      continue;
    }
    if (i == naIlha) continue;
    if (!ln->yInit) {
      ln->yCur = baseY + (double)slot * F10_M7_STEP_Y;
      ln->yInit = 1;
    } else {
      ln->yCur = f10_m7_slot_y_step(ln->yCur, slot, baseY, (double)dt, ctx->reduzido);
    }
    slot++;
  }
}

/* "Sombra de leitura · sem aresta" das pranchas F11-31, P-01 e P-02: mancha
 * preta radial no canto da Ilha (0,88 no centro, 0,70 a 35%, zero na borda).
 * Duas rampas da vinheta dao a curva inteira sem textura e sem ler a tela. */
static void f10p_chat_sombra(float a) {
  const GfxRect r = { 1225.0f, -165.0f, 1010.0f, 650.0f };
  gfx_rect(r, 0, GFX_VINHETA, 0.0f, 1.0f, 0.55f, 0.0f, 0.0f, 0.0f, 0.0f, 0.38f * a);
  gfx_rect(r, 0, GFX_VINHETA, 0.0f, 1.0f, 0.05f, 0.0f, 0.0f, 0.0f, 0.0f, 0.80f * a);
}

/* Rosto da linha de chat: cor do perfil sob $glass-bg, sem aro colorido. */
static void f10p_chat_avatar(GfxRect av, const F10ChatLine *ln, int idx, float a) {
  char ini[8];
  TxtLinha ti;
  if (ln->av[0] && tex_obter_larg(ln->av, av.w)) {
    rec_avatar(av, ln->av, ln->nome, ln->quem, a);
    return;
  }
  f10_utf8_inicial(ln->nome[0] ? ln->nome : "?", ini, sizeof ini);
  f10p_cor_tok(av, 0.5f, f10_ui_cor_perfil(ln->nome[0] ? ln->nome : ln->quem, idx), a);
  f10p_cor_tok(av, 0.5f, NV_C_GLASS_BG, 0.58f * a);
  f10p_anel_tok(av, 0.5f, 1.0f, NV_C_GLASS_DIVIDER, a);
  ti = txt_linha(TXT_PAPEL_CAPTION, ini, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
  txt_desenhar_alpha(ti, av.x + (av.w - (float)ti.w) * 0.5f, av.y + (av.h - (float)ti.h) * 0.5f, a);
}

static float f10p_chat_alfa(const F10UiCtx *ctx, const F10ChatLine *ln, uint64_t agoraMs, F10M7LinePose *pose) {
  *pose = f10_m7_line_eval(agoraMs >= ln->desdeMs ? (double)(agoraMs - ln->desdeMs) : 0.0,
                           (double)(ln->ateMs - agoraMs), ctx->reduzido);
  return (float)pose->alpha;
}

static void f10p_chat_desenhar(const F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  const float bordaDir = 1872.0f;
  const float avD = 36.0f;
  float sombra = 0.0f;
  int naIlha = f10p_chat_linha_na_ilha(ctx);
  const float gap = 12.0f;
  int i, inf = f10p_eh_infantil(m);
  /* Uma sombra so para a pilha, com a linha mais visivel: nao soma por linha. */
  for (i = 0; i < F10_UI_CHAT_MAX; i++) {
    const F10ChatLine *ln = &ctx->chat[i];
    F10M7LinePose pose;
    if (i == naIlha || !ln->ateMs || agoraMs >= ln->ateMs || !f10_kids_allow_display(inf, ln->kind)) continue;
    sombra = fmaxf(sombra, f10p_chat_alfa(ctx, ln, agoraMs, &pose));
  }
  if (sombra > 0.01f) f10p_chat_sombra(sombra);
  for (i = 0; i < F10_UI_CHAT_MAX; i++) {
    const F10ChatLine *ln = &ctx->chat[i];
    F10M7LinePose pose;
    float a, y, x0, x, w, nomeW = 0.0f, txtW = 0.0f, icoW = 0.0f, celW = 0.0f;
    int temNome, temTxt, temIco, temCel;
    TxtLinha lNome = { 0 }, lTxt = { 0 }, lCel = { 0 };
    if (i == naIlha || !ln->ateMs || agoraMs >= ln->ateMs) continue;
    if (!f10_kids_allow_display(inf, ln->kind)) continue;
    a = f10p_chat_alfa(ctx, ln, agoraMs, &pose);
    if (a <= 0.01f) continue;

    temNome = ln->nome[0] != '\0';
    temTxt = ln->txt[0] != '\0';
    temIco = ln->icone[0] != '\0' && strcmp(ln->icone, "aj_message-square") != 0;
    temCel = ln->viaCelular != 0;
    if (temNome) {
      lNome = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, ln->nome,
                              GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, 220.0f);
      nomeW = (float)lNome.w;
    }
    if (temTxt) {
      lTxt = txt_linha_corta(TXT_PAPEL_BODY_L, ln->txt,
                             GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, 560.0f);
      txtW = (float)lTxt.w;
    }
    if (temIco) icoW = 24.0f;
    if (temCel) {
      lCel = txt_linha(TXT_PAPEL_CAPTION, i18n("pelo celular"),
                       GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
      celW = (float)lCel.w;
    }

    w = avD + (temNome ? gap + nomeW : 0.0f) + (temTxt ? gap + txtW : 0.0f) +
        (temIco ? gap + icoW : 0.0f) + (temCel ? gap + celW : 0.0f);
    x0 = bordaDir - w + (float)pose.dx;
    y = (float)ln->yCur;

    x = x0;
    f10p_chat_avatar((GfxRect){ x, y, avD, avD }, ln, i, a);
    x += avD;
    if (temNome) {
      x += gap;
      txt_desenhar_alpha(lNome, x, y + (avD - (float)lNome.h) * 0.5f, 0.94f * a);
      x += nomeW;
    }
    if (temTxt) {
      x += gap;
      txt_desenhar_alpha(lTxt, x, y + (avD - (float)lTxt.h) * 0.5f, a);
      x += txtW;
    }
    if (temIco) {
      uint32_t icTok = !strcmp(ln->icone, "jt_coracao") ? NV_C_REACTION_HEART : NV_C_TEXT_PRIMARY;
      x += gap;
      f10p_icone_tok((GfxRect){ x, y + (avD - 24.0f) * 0.5f, 24.0f, 24.0f },
                     ln->icone, icTok, a);
      x += icoW;
    }
    if (temCel) {
      x += gap;
      txt_desenhar_alpha(lCel, x, y + (avD - (float)lCel.h) * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    }
  }
}

/* ---- Aviso unificado da Ilha (M9 / M10 / M11): N05 x N02 x Reconexao x Toast ---- */
static double f10p_ilha_medir_largura(F10IlhaAvisoTipo tipo, const char *texto, int temRosto) {
  TxtLinha tl;
  double w;
  if (tipo == F10_AVISO_N05_ESPERA) return f10_rect_n05().w;      /* 453 px exatos (M11) */
  if (tipo == F10_AVISO_CAIU) return f10_rect_aviso_erro().w;     /* 505 px exatos (M1c) */
  tl = txt_linha(TXT_PAPEL_BODY, (texto && texto[0]) ? texto : "",
                 GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  w = 22.0 + (temRosto ? 36.0 : 24.0) + 12.0 + (double)tl.w + 16.0 + 1.0 + 16.0 + 129.0 + 22.0;
  if (w < 320.0) w = 320.0;
  if (w > 980.0) w = 980.0;
  return w;
}

static void f10p_ilha_trocar(F10UiCtx *ctx, F10IlhaAvisoTipo tipo, const char *icone,
                             const char *rostoUrl, const char *rostoNome,
                             const char *texto, uint64_t agoraMs) {
  double wNova;
  int mudouTipo, mudouTexto;
  if (!ctx) return;
  mudouTipo = (ctx->ilhaAvisoAtual != tipo);
  mudouTexto = strcmp(ctx->ilhaTexto, texto ? texto : "") != 0;
  wNova = f10p_ilha_medir_largura(tipo, texto, rostoNome && rostoNome[0]);

  if (mudouTipo || mudouTexto) {
    /* M9: troca durante aviso parte da largura atual e preserva texto anterior para crossfade. */
    if (ctx->ilhaAvisoAtual != F10_AVISO_NENHUM && ctx->surfIlha.active) {
      snprintf(ctx->ilhaTextoAnt, sizeof ctx->ilhaTextoAnt, "%s", ctx->ilhaTexto);
      ctx->ilhaLarguraAtual = f10_m9_width(ctx->ilhaLarguraAtual, ctx->ilhaLarguraAlvo,
                                           ctx->surfIlha.last.g, ctx->reduzido);
    } else {
      ctx->ilhaTextoAnt[0] = '\0';
      ctx->ilhaLarguraAtual = f10_rect_island_rest().w;
    }
    ctx->ilhaAvisoAtual = tipo;
    ctx->ilhaLarguraAlvo = wNova;
    snprintf(ctx->ilhaTexto, sizeof ctx->ilhaTexto, "%s", texto ? texto : "");
    snprintf(ctx->ilhaIcone, sizeof ctx->ilhaIcone, "%s", icone ? icone : "");
    snprintf(ctx->ilhaRostoUrl, sizeof ctx->ilhaRostoUrl, "%s", rostoUrl ? rostoUrl : "");
    snprintf(ctx->ilhaRostoNome, sizeof ctx->ilhaRostoNome, "%s", rostoNome ? rostoNome : "");
    /* Apenas dispara nova curva de abertura quando o tipo muda ou a ilha estava fechada.
     * Em contadores M11 (N05 / N02), trocar o segundo e seco sem reanimar a largura! */
    if (mudouTipo || !ctx->surfIlha.active || !ctx->surfIlha.open) {
      f10_surf_open(&ctx->surfIlha, agoraMs);
    }
  }
}

static void f10p_ilha_disparar_toast(F10UiCtx *ctx, F10IlhaAvisoTipo tipo, const char *chave,
                                     const char *icone, const char *rostoUrl, const char *rostoNome,
                                     const char *texto, uint64_t agoraMs, uint64_t durMs) {
  if (!ctx || !texto || !texto[0]) return;
  f10_toast_start(&ctx->island, agoraMs, durMs, chave);
  /* Nao sobrescreve estados vivos prioritarios (CAIU / RECONECTANDO / N05 / N02) enquanto duram. */
  if (ctx->ilhaAvisoAtual == F10_AVISO_CAIU || ctx->ilhaAvisoAtual == F10_AVISO_RECONECTANDO ||
      ctx->island.n05_active || ctx->island.n02_active) {
    return;
  }
  f10p_ilha_trocar(ctx, tipo, icone, rostoUrl, rostoNome, texto, agoraMs);
}

static void f10p_ilha_atualizar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs, float dt) {
  uint64_t n05Seg = 0u, n02Seg = 0u;
  char n05Id[F10_ID_MAX] = "", n05Nome[F10_NAME_MAX] = "";
  char n02Host[F10_NAME_MAX] = "", celNome[64] = "";
  int n02ParaMim = 0, motorN05 = 0, motorN02 = 0, posseConf = 0, compOk = 0;
  int caiu, recon;
  F10IlhaAvisoTipo alvoTipo = F10_AVISO_NENHUM;
  char txt[200] = "";
  const char *ic = "aj_users";
  const char *rUrl = "";
  const char *rNome = "";

  if (!ctx) return;

  /* 1. Sincroniza prazo vivo N05 (separado do toast 4000 ms!) */
  motorN05 = juntos_n05_estado(agoraMs, &n05Seg, n05Id, sizeof n05Id, n05Nome, sizeof n05Nome);
  if (!motorN05 && m && m->temSala) {
    motorN05 = jsm_n05_ativo(m, agoraMs, &n05Seg, n05Id, sizeof n05Id, n05Nome, sizeof n05Nome);
  }
  if (motorN05 && n05Seg > 0u) {
    if (!ctx->island.n05_active || strcmp(ctx->island.n05_member_id, n05Id) != 0) {
      f10_n05_start(&ctx->island, agoraMs, (int)n05Seg, n05Id, n05Nome);
    } else if (m && m->n05PrazoLocalMs > 0u) {
      ctx->island.n05_deadline_ms = m->n05PrazoLocalMs;
    }
  } else if (ctx->island.n05_active && m && m->temSala && ctx->island.n05_member_id[0]) {
    const JsMembro *mp = jsm_membro(m, ctx->island.n05_member_id);
    if (mp && mp->on && (!strcmp(mp->st, "pronto") || !strcmp(mp->st, "tocando"))) {
      (void)f10_n05_member_returned(&ctx->island, ctx->island.n05_member_id);
    }
  }
  n05Seg = f10_n05_tick(&ctx->island, agoraMs);

  /* 2. Sincroniza transferencia N02 (P-14 -> P-15 SOMENTE apos confirmacao de posse!) */
  motorN02 = juntos_n02_estado(agoraMs, &n02Seg, n02Host, sizeof n02Host, &n02ParaMim);
  if (!motorN02 && m && m->temSala) {
    motorN02 = jsm_n02_ativo(m, agoraMs, &n02Seg, n02Host, sizeof n02Host, &n02ParaMim);
  }
  if (motorN02 && n02Seg > 0u && !ctx->island.n02_posse_confirmada) {
    if (!ctx->island.n02_active) {
      f10_n02_start(&ctx->island, agoraMs, (int)n02Seg, n02Host,
                    (m && m->temSala) ? m->sala.proximoAnf : "", n02ParaMim);
    } else if (m && m->n02PrazoLocalMs > 0u) {
      ctx->island.n02_deadline_ms = m->n02PrazoLocalMs;
    }
  }
  n02Seg = f10_n02_seconds(&ctx->island, agoraMs);
  if (ctx->island.n02_active && n02Seg == 0u) {
    /* Zerar contagem NAO promove P-15 sozinho: aguarda confirmacao explicita de posse. */
    ctx->island.n02_active = 0;
  }
  posseConf = juntos_n02_posse_confirmada() || (m && jsm_n02_posse_confirmada(m));
  if (posseConf && !ctx->island.n02_posse_confirmada) {
    f10_n02_confirm_ownership(&ctx->island, 1);
    f10_toast_start(&ctx->island, agoraMs, 4000u, "n02_posse");
  } else if (f10_n02_show_p15(&ctx->island) && !ctx->island.toast_active &&
             ctx->ilhaAvisoAtual == F10_AVISO_N02_CONTROLE) {
    f10_toast_start(&ctx->island, agoraMs, 4000u, "n02_posse");
  }

  /* 3. Companion P-16: condicionado ao envio confirmado (f10_companion_can_show_p16). */
  compOk = juntos_celular_enviado_confirmado(celNome, sizeof celNome);
  if (f10_companion_can_show_p16(compOk, celNome)) {
    juntos_limpar_envio_celular();
    snprintf(txt, sizeof txt, i18n("Enviado para o celular de %s"), celNome);
    f10_toast_start(&ctx->island, agoraMs, 4000u, "p16_companion");
    if (!ctx->island.n05_active && !ctx->island.n02_active) {
      f10p_ilha_trocar(ctx, F10_AVISO_COMPANION, "aj_smartphone",
                       m ? f10p_av_membro(m, m->eu) : "",
                       celNome, txt, agoraMs);
    }
  }

  /* 4. Expira APENAS o toast comum (4000 ms) — N05 e N02 permanecem intocados! */
  f10_toast_tick(&ctx->island, agoraMs);

  /* 5. Reconexao P-08 / P-09 / P-10 (sem capturar foco) */
  caiu = juntos_conexao_caiu();
  recon = !caiu && juntos_reconectando();
  if (caiu) {
    (void)f10_m10_step(&ctx->reconSpin, (double)dt * 1000.0, 1, 0, ctx->reduzido);
    alvoTipo = F10_AVISO_CAIU;
    ic = "aj_wifi-off";
    snprintf(txt, sizeof txt, "%s", i18n("A conexão com a sala caiu"));
  } else if (recon) {
    (void)f10_m10_step(&ctx->reconSpin, (double)dt * 1000.0, 0, 0, ctx->reduzido);
    alvoTipo = F10_AVISO_RECONECTANDO;
    ic = "aj_refresh-cw";
    snprintf(txt, sizeof txt, "%s", i18n("Reconectando à sala…"));
  } else {
    if (juntos_consumir_reconectado()) {
      (void)f10_m10_step(&ctx->reconSpin, (double)dt * 1000.0, 0, 1, ctx->reduzido);
      f10_toast_start(&ctx->island, agoraMs, 3000u, "p09_reconectado");
      f10p_ilha_trocar(ctx, F10_AVISO_RECONECTADO, "aj_check", "", "",
                       i18n("Reconectado"), agoraMs);
    } else if (ctx->reconSpin.resolving) {
      (void)f10_m10_step(&ctx->reconSpin, (double)dt * 1000.0, 0, 1, ctx->reduzido);
    }

    if (ctx->island.n05_active && n05Seg > 0u) {
      alvoTipo = F10_AVISO_N05_ESPERA;
      ic = "aj_clock";
      rUrl = f10p_av_membro(m, ctx->island.n05_member_id);
      rNome = ctx->island.n05_member_name;
      snprintf(txt, sizeof txt, i18n("Esperando %s · %d s"),
               ctx->island.n05_member_name[0] ? ctx->island.n05_member_name : "?",
               (int)n05Seg);
    } else if (ctx->island.n02_active && n02Seg > 0u) {
      alvoTipo = F10_AVISO_N02_CONTROLE;
      ic = "aj_crown";
      rNome = ctx->island.n02_prev_host;
      snprintf(txt, sizeof txt, i18n("%s saiu · o controle passa para você em %d s"),
               ctx->island.n02_prev_host[0] ? ctx->island.n02_prev_host : "?",
               (int)n02Seg);
    } else if (f10_n02_show_p15(&ctx->island) && ctx->island.toast_active &&
               !strcmp(ctx->island.toast_key, "n02_posse")) {
      alvoTipo = F10_AVISO_N02_POSSE;
      ic = "aj_crown";
      snprintf(txt, sizeof txt, "%s", i18n("Você controla a sala"));
    } else if (ctx->island.toast_active && ctx->ilhaAvisoAtual != F10_AVISO_NENHUM &&
               ctx->ilhaAvisoAtual != F10_AVISO_CAIU &&
               ctx->ilhaAvisoAtual != F10_AVISO_RECONECTANDO &&
               ctx->ilhaAvisoAtual != F10_AVISO_N05_ESPERA &&
               ctx->ilhaAvisoAtual != F10_AVISO_N02_CONTROLE) {
      alvoTipo = ctx->ilhaAvisoAtual;
      ic = ctx->ilhaIcone;
      rUrl = ctx->ilhaRostoUrl;
      rNome = ctx->ilhaRostoNome;
      snprintf(txt, sizeof txt, "%s", ctx->ilhaTexto);
    }
  }

  if (alvoTipo != F10_AVISO_NENHUM) {
    f10p_ilha_trocar(ctx, alvoTipo, ic, rUrl, rNome, txt, agoraMs);
    (void)f10_surf_eval(&ctx->surfIlha, agoraMs, ctx->reduzido);
  } else {
    if (ctx->surfIlha.active && ctx->surfIlha.open) {
      (void)f10_surf_close(&ctx->surfIlha, agoraMs, ctx->reduzido);
    }
    if (ctx->surfIlha.active) {
      (void)f10_surf_eval(&ctx->surfIlha, agoraMs, ctx->reduzido);
    }
    if (!ctx->surfIlha.active) {
      ctx->ilhaAvisoAtual = F10_AVISO_NENHUM;
      ctx->ilhaTexto[0] = '\0';
      ctx->ilhaTextoAnt[0] = '\0';
      ctx->ilhaLarguraAtual = f10_rect_island_rest().w;
      ctx->ilhaLarguraAlvo = f10_rect_island_rest().w;
    }
  }
}

static void f10p_ilha_desenhar(const F10UiCtx *ctx, uint64_t agoraMs) {
  F10Frame fr;
  double wCur;
  GfxRect r;
  int vid;
  float alpha = 1.0f;

  if (!ctx || !ctx->surfIlha.active || ctx->ilhaAvisoAtual == F10_AVISO_NENHUM) return;
  /* Camada modal/folha/regua tem prioridade sobre o aviso passivo na Ilha. */
  if (ctx->camada != F10_CAM_NADA) return;

  fr = ctx->surfIlha.last;
  wCur = f10_m9_width(ctx->ilhaLarguraAtual, ctx->ilhaLarguraAlvo, fr.g, ctx->reduzido);
  if (ctx->host.desenhar_ilha_aviso) {
    ctx->host.desenhar_ilha_aviso(ctx->host.u, ctx->ilhaAvisoAtual, ctx->ilhaIcone,
                                  ctx->ilhaRostoUrl, ctx->ilhaRostoNome, ctx->ilhaTexto,
                                  wCur, (float)fr.g, (float)fr.body);
    return;
  }

  vid = f10p_vidro(ctx);
  r = (GfxRect){ (float)(1872.0 - wCur), 31.0f, (float)wCur, 64.0f };
  gfx_sombra_caixa(r, 32.0f, 0.0f, 6.0f, 18.0f,
                   f10p_pack_rgba(0, 0, 0, (int)((vid ? 150.0f : 190.0f) * alpha)));
  if (vid) {
    int rim = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    gfx_vidro_folha(r, 0.5f, alpha);
    gfx_vidro_sem_aro = rim;
  } else {
    f10p_cor_tok(r, 0.5f, NV_C_ISLAND_SOLID_FILL, alpha);
  }
  f10p_anel_tok(r, 0.5f, 1.0f,
                ctx->ilhaAvisoAtual == F10_AVISO_CAIU ? NV_C_V3_ERRO
                : (vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE),
                alpha);

  if (fr.body > 0.01) {
    float bodyA = (float)fr.body;
    float contentLeft = r.x + 20.0f;
    float sepX = r.x + r.w - 22.0f - 129.0f - 16.0f;
    float maxTxtW = sepX - 16.0f - (contentLeft + 36.0f);
    GfxRecorteAnt clip = gfx_recorte_dentro(r.x + 8.0f, r.y, r.w - 16.0f, r.h);

    if (ctx->ilhaAvisoAtual == F10_AVISO_RECONECTANDO) {
      F10Spinner sp = ctx->reconSpin;
      F10SpinnerPose spPose = f10_m10_step(&sp, 0.0, sp.frozen, sp.resolving, ctx->reduzido);
      GfxRect anel = { contentLeft, r.y + 20.0f, 24.0f, 24.0f };
      f10p_anel_tok(anel, 0.5f, 2.5f, NV_C_GLASS_DIVIDER, bodyA);
      gfx_arco(anel, 2.5f, (float)spPose.start_turns, (float)spPose.sweep_turns,
               GFX_TOK_RGB(NV_C_GLASS_FG), (float)spPose.ring_alpha * bodyA);
    } else if (ctx->ilhaAvisoAtual == F10_AVISO_N02_POSSE) {
      /* P3 #5 (P-15): avatar do usuario no lugar da coroa verde (ref pMxHD.png). */
      const char *euNome = f10p_eu_avatar_nome(ctx, f10p_ptr_m, NULL);
      const char *euUrl = f10p_eu_avatar_url(ctx, f10p_ptr_m, NULL);
      f10p_desenhar_avatar_circulo((GfxRect){ contentLeft, r.y + 16.0f, 32.0f, 32.0f },
                                   euUrl, euNome, "nuvio:eu", 0, bodyA);
    } else if (ctx->ilhaRostoNome[0] &&
               (ctx->ilhaAvisoAtual == F10_AVISO_N05_ESPERA ||
                ctx->ilhaAvisoAtual == F10_AVISO_N02_CONTROLE ||
                ctx->ilhaAvisoAtual == F10_AVISO_MSG ||
                ctx->ilhaAvisoAtual == F10_AVISO_TRAVA_SAIU ||
                ctx->ilhaAvisoAtual == F10_AVISO_COMPANION)) {
      f10p_desenhar_avatar_circulo((GfxRect){ contentLeft, r.y + 16.0f, 32.0f, 32.0f },
                                   ctx->ilhaRostoUrl, ctx->ilhaRostoNome,
                                   ctx->ilhaRostoNome, 1, bodyA);
    } else {
      uint32_t icTok = ctx->ilhaAvisoAtual == F10_AVISO_CAIU ? NV_C_V3_ERRO
                     : (ctx->ilhaAvisoAtual == F10_AVISO_RECONECTADO) ? NV_C_PRESSURE_OK
                     : NV_C_GLASS_FG;
      f10p_icone_tok((GfxRect){ contentLeft, r.y + 20.0f, 24.0f, 24.0f },
                     ctx->ilhaIcone[0] ? ctx->ilhaIcone : "aj_users", icTok, bodyA);
    }

    /* M11 N05: 453x64 em x1419, 2 digitos tabulares fixos e nome truncado ANTES dos segundos! */
    if (ctx->ilhaAvisoAtual == F10_AVISO_N05_ESPERA && maxTxtW > 40.0f) {
      uint64_t seg = f10_n05_seconds(&ctx->island, agoraMs);
      char pref[128], segBuf[24], refSeg[24];
      TxtLinha lRef, lSeg, lDot, lPref;
      float segBoxW, prefMaxW, segX;
      snprintf(refSeg, sizeof refSeg, i18n("%d s"), 88);
      lRef = txt_linha(TXT_PAPEL_BODY, refSeg, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      segBoxW = (float)lRef.w + 4.0f;
      snprintf(segBuf, sizeof segBuf, i18n("%d s"), (int)seg);
      lSeg = txt_linha(TXT_PAPEL_BODY, segBuf, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      lDot = txt_linha(TXT_PAPEL_BODY, "·", GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
      snprintf(pref, sizeof pref, i18n("Esperando %s"),
               ctx->island.n05_member_name[0] ? ctx->island.n05_member_name : "?");
      prefMaxW = maxTxtW - segBoxW - (float)lDot.w - 20.0f;
      if (prefMaxW < 40.0f) prefMaxW = 40.0f;
      lPref = txt_linha_corta(TXT_PAPEL_BODY, pref, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, prefMaxW);
      txt_desenhar_alpha(lPref, contentLeft + 40.0f, r.y + (r.h - (float)lPref.h) * 0.5f, bodyA);
      segX = sepX - 16.0f - segBoxW;
      txt_desenhar_alpha(lDot, segX - (float)lDot.w - 8.0f,
                         r.y + (r.h - (float)lDot.h) * 0.5f, bodyA * GFX_TOK_A(NV_C_GLASS_FG_66));
      txt_desenhar_alpha(lSeg, segX + (segBoxW - (float)lSeg.w),
                         r.y + (r.h - (float)lSeg.h) * 0.5f, bodyA);
    } else if (maxTxtW > 20.0f) {
      double oldA = 0.0, newA = 1.0;
      f10_m9_swap_alpha(fr.body, &oldA, &newA);
      if (ctx->ilhaTextoAnt[0] && oldA > 0.02) {
        f10p_texto_tok(TXT_PAPEL_BODY, ctx->ilhaTextoAnt, contentLeft + 40.0f,
                       r.y + 20.0f, NV_C_GLASS_FG, (float)oldA, maxTxtW);
      }
      f10p_texto_tok(TXT_PAPEL_BODY, ctx->ilhaTexto, contentLeft + 40.0f,
                     r.y + 20.0f,
                     ctx->ilhaAvisoAtual == F10_AVISO_CAIU ? NV_C_V3_ERRO : NV_C_GLASS_FG,
                     (float)newA, maxTxtW);
    }

    f10p_cor_tok((GfxRect){ sepX, r.y + 22.0f, 1.0f, 20.0f }, 0.0f, NV_C_GLASS_DIVIDER, bodyA);
    gfx_recorte_voltar(clip);
  }

  /* Relogio + avatar unicos a direita, sempre 100% visiveis. */
  f10p_desenhar_relogio(ctx, r.x + r.w - 22.0f, r.y + 12.0f, alpha);
}

/* ---- Painel da sala (P-03 / P-11 / P-19 / P-20): construcao por ID estavel ---- */
#define F10P_PAINEL_MAX_ITENS 24

static int f10p_painel_itens(const F10UiCtx *ctx, const JsMotor *m,
                             F10FocusItem out[F10P_PAINEL_MAX_ITENS]) {
  int n = 0, i;
  int modoQueda = ctx && (ctx->painelModoQueda || juntos_conexao_caiu());
  int recon = !modoQueda && juntos_reconectando();
  int serverOk = !modoQueda && !recon;
  int souAnf = f10p_sou_anfitriao(m);
  int podeCtrl = f10p_pode_controlar(m);
  int nm = (m && m->temSala) ? (m->sala.n < F10_UI_SEATS_MAX ? m->sala.n : F10_UI_SEATS_MAX) : 0;

  if (modoQueda) {
    /* P-11 (G-17): erro de queda -> foco em "Tentar de novo" (bloqueia repeticao em voo). */
    memset(&out[n], 0, sizeof out[n]);
    out[n].kind = F10_FK_ACTION;
    out[n].action_id = F10_ACT_TENTAR_NOVO;
    out[n].enabled = !juntos_reconectar_em_voo();
    out[n].destructive = 0;
    n++;

    memset(&out[n], 0, sizeof out[n]);
    out[n].kind = F10_FK_ACTION;
    out[n].action_id = F10_ACT_SAIR_SALA;
    out[n].enabled = 1;
    out[n].destructive = 1;
    n++;

    /* Ultimo estado conhecido dos membros exibido congelado/desabilitado. */
    for (i = 0; i < nm && n < F10P_PAINEL_MAX_ITENS; i++) {
      memset(&out[n], 0, sizeof out[n]);
      out[n].kind = F10_FK_MEMBER;
      out[n].action_id = F10_ACT_NONE;
      f10_focus_copy_str(out[n].member_id, sizeof out[n].member_id, m->sala.m[i].id);
      out[n].enabled = 0;
      out[n].destructive = 0;
      n++;
    }
    return n;
  }

  /* Membros na sala (P-03 / P-19 / P-20) — ID estavel por member_id. */
  for (i = 0; i < nm && n < F10P_PAINEL_MAX_ITENS; i++) {
    memset(&out[n], 0, sizeof out[n]);
    out[n].kind = F10_FK_MEMBER;
    out[n].action_id = F10_ACT_NONE;
    f10_focus_copy_str(out[n].member_id, sizeof out[n].member_id, m->sala.m[i].id);
    out[n].enabled = 1;
    out[n].destructive = 0;
    n++;
  }

  /* Acao rapida de reacoes/frases (desabilitada em P-19 reconectando). */
  if (n < F10P_PAINEL_MAX_ITENS) {
    memset(&out[n], 0, sizeof out[n]);
    out[n].kind = F10_FK_ACTION;
    out[n].action_id = F10_ACT_REAGIR;
    out[n].enabled = serverOk;
    out[n].destructive = 0;
    n++;
  }

  /* Ajustes da sala no painel */
  if (souAnf) {
    if (n < F10P_PAINEL_MAX_ITENS) {
      memset(&out[n], 0, sizeof out[n]);
      out[n].kind = F10_FK_ACTION;
      out[n].action_id = F10_ACT_CONTROLE;
      out[n].enabled = serverOk;
      out[n].destructive = 0;
      n++;
    }
    if (n < F10P_PAINEL_MAX_ITENS) {
      memset(&out[n], 0, sizeof out[n]);
      out[n].kind = F10_FK_ACTION;
      out[n].action_id = F10_ACT_ESPERA_CHEGADA;
      out[n].enabled = serverOk;
      out[n].destructive = 0;
      n++;
    }
  } else if (!podeCtrl) {
    if (n < F10P_PAINEL_MAX_ITENS) {
      memset(&out[n], 0, sizeof out[n]);
      out[n].kind = F10_FK_ACTION;
      out[n].action_id = F10_ACT_PEDIR_PAUSA;
      out[n].enabled = serverOk;
      out[n].destructive = 0;
      n++;
    }
  }

  if (n < F10P_PAINEL_MAX_ITENS) {
    memset(&out[n], 0, sizeof out[n]);
    out[n].kind = F10_FK_ACTION;
    out[n].action_id = F10_ACT_SAIR_SALA;
    out[n].enabled = 1;
    out[n].destructive = 1;
    n++;
  }
  return n;
}

static int f10p_painel_membro_moderavel(const F10UiCtx *ctx, const JsMotor *m,
                                        const F10FocusItem *it) {
  int modoQueda = ctx && (ctx->painelModoQueda || juntos_conexao_caiu());
  int recon = !modoQueda && juntos_reconectando();
  if (!it || it->kind != F10_FK_MEMBER || modoQueda || recon) return 0;
  if (!m || !m->temSala || !f10p_sou_anfitriao(m)) return 0;
  return it->member_id[0] != '\0' && strcmp(it->member_id, m->eu) != 0;
}

static int f10p_painel_resolver_foco(F10UiCtx *ctx, const JsMotor *m,
                                     F10FocusItem items[F10P_PAINEL_MAX_ITENS], int *nOut) {
  int n = f10p_painel_itens(ctx, m, items);
  int modoQueda = ctx && (ctx->painelModoQueda || juntos_conexao_caiu());
  int32_t pref = modoQueda ? F10_ACT_TENTAR_NOVO : F10_ACT_REAGIR;
  int idx;
  if (nOut) *nOut = n;
  if (n <= 0) {
    ctx->painelAcaoMembroIdx = 0;
    return -1;
  }
  if (!ctx->focoPainel.valid && !modoQueda && m && m->temSala && m->eu[0]) {
    ctx->focoPainel.valid = 1;
    ctx->focoPainel.kind = F10_FK_MEMBER;
    ctx->focoPainel.action_id = F10_ACT_NONE;
    f10_focus_copy_str(ctx->focoPainel.member_id, sizeof ctx->focoPainel.member_id, m->eu);
  }
  /* Detecta se o membro antes focado sumiu (ex.: saiu/removido): zera sub-acao destrutiva! */
  if (ctx->focoPainel.valid && ctx->focoPainel.kind == F10_FK_MEMBER) {
    int achou = 0, i;
    for (i = 0; i < n; i++) {
      if (items[i].enabled && f10_focus_item_matches(&items[i], &ctx->focoPainel)) {
        achou = 1;
        break;
      }
    }
    if (!achou) ctx->painelAcaoMembroIdx = 0;
  }
  idx = f10_focus_resolve(items, n, &ctx->focoPainel, pref);
  if (idx >= 0) {
    f10_focus_capture(&ctx->focoPainel, items, n, idx);
    if (!f10p_painel_membro_moderavel(ctx, m, &items[idx])) ctx->painelAcaoMembroIdx = 0;
  } else {
    ctx->painelAcaoMembroIdx = 0;
  }
  return idx;
}

static void f10p_painel_aplicar_dir(F10UiCtx *ctx, const JsMotor *m, F10Dir dir) {
  F10FocusItem items[F10P_PAINEL_MAX_ITENS];
  int n = 0, idx = f10p_painel_resolver_foco(ctx, m, items, &n);
  if (idx < 0 || n <= 0) return;

  if (dir == F10_DIR_RIGHT) {
    if (f10p_painel_membro_moderavel(ctx, m, &items[idx])) {
      if (ctx->painelAcaoMembroIdx < 2) ctx->painelAcaoMembroIdx++;
    }
    return;
  }
  if (dir == F10_DIR_LEFT) {
    if (ctx->painelAcaoMembroIdx > 0) ctx->painelAcaoMembroIdx--;
    return;
  }
  if (dir == F10_DIR_UP) {
    int j;
    for (j = idx - 1; j >= 0; j--) {
      if (items[j].enabled) {
        f10_focus_capture(&ctx->focoPainel, items, n, j);
        ctx->painelAcaoMembroIdx = 0;
        return;
      }
    }
  } else if (dir == F10_DIR_DOWN) {
    int j;
    for (j = idx + 1; j < n; j++) {
      if (items[j].enabled) {
        f10_focus_capture(&ctx->focoPainel, items, n, j);
        ctx->painelAcaoMembroIdx = 0;
        return;
      }
    }
  }
}

static void f10p_painel_executar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  F10FocusItem items[F10P_PAINEL_MAX_ITENS];
  int n = 0, idx = f10p_painel_resolver_foco(ctx, m, items, &n);
  const F10FocusItem *it;
  int modoQueda = ctx && (ctx->painelModoQueda || juntos_conexao_caiu());
  int recon = !modoQueda && juntos_reconectando();

  if (idx < 0 || idx >= n) return;
  it = &items[idx];
  if (!it->enabled) return;

  if (it->kind == F10_FK_MEMBER) {
    if (!f10p_painel_membro_moderavel(ctx, m, it)) return;
    if (ctx->painelAcaoMembroIdx == 1) {
      /* N14: Passar o controle por ID estavel. */
      (void)juntos_passar_controle(it->member_id);
      ctx->painelAcaoMembroIdx = 0;
    } else if (ctx->painelAcaoMembroIdx == 2) {
      /* N13: Remover da sala por ID estavel (zera sub-acao para nunca reusar indice destrutivo). */
      (void)juntos_remover_membro(it->member_id);
      ctx->painelAcaoMembroIdx = 0;
    } else {
      /* OK na linha de membro moderavel avanca para 1a acao segura (Passar o controle). */
      ctx->painelAcaoMembroIdx = 1;
    }
    return;
  }

  switch ((F10ActId)it->action_id) {
    case F10_ACT_TENTAR_NOVO:
      /* P-11: bloqueia repeticao enquanto reconexao ja esta em voo. */
      if (!juntos_reconectar_em_voo()) {
        juntos_tentar_reconectar();
        ctx->painelModoQueda = 0;
      }
      break;
    case F10_ACT_REAGIR:
      if (!recon && !modoQueda) {
        (void)f10_surf_close(&ctx->surfPainel, agoraMs, ctx->reduzido);
        (void)f10_player_abrir_regua(ctx, agoraMs);
      }
      break;
    case F10_ACT_CONTROLE:
      if (!recon && !modoQueda && m && m->temSala) {
        (void)juntos_controle_anfitriao(!m->sala.controleAnf);
      }
      break;
    case F10_ACT_ESPERA_CHEGADA:
      if (!recon && !modoQueda) {
        (void)juntos_definir_espera(f10p_prox_espera(m));
      }
      break;
    case F10_ACT_PEDIR_PAUSA:
      if (!recon && !modoQueda) {
        (void)juntos_pedir_pausa();
        (void)f10_surf_close(&ctx->surfPainel, agoraMs, ctx->reduzido);
        f10_open_guard_begin_close(&ctx->navGuard);
        ctx->camada = F10_CAM_NADA;
        f10p_ilha_disparar_toast(ctx, F10_AVISO_MSG, "pedir_pausa", "aj_pause",
                                 "", "", i18n("Pedido de pausa enviado"), agoraMs, 2500u);
      }
      break;
    case F10_ACT_CHAMAR_ALGUEM:
      if (!recon && !modoQueda) {
        (void)f10_surf_close(&ctx->surfPainel, agoraMs, ctx->reduzido);
        f10_open_guard_begin_close(&ctx->navGuard);
        ctx->camada = F10_CAM_NADA;
        juntosui_abrir_convidar_player();
      }
      break;
    case F10_ACT_ESCOLHER_FONTE:
      if (!recon && !modoQueda) {
        (void)f10_surf_close(&ctx->surfPainel, agoraMs, ctx->reduzido);
        f10_open_guard_begin_close(&ctx->navGuard);
        ctx->camada = F10_CAM_NADA;
        if (ctx->host.abrir_fontes) ctx->host.abrir_fontes(ctx->host.u);
        else ctx->pediuFontes = 1;
      }
      break;
    case F10_ACT_SAIR_SALA:
      if (modoQueda) {
        juntos_sair();
        ctx->pediuFecharPlayer = 1;
        (void)f10_surf_close(&ctx->surfPainel, agoraMs, ctx->reduzido);
        f10_open_guard_begin_close(&ctx->navGuard);
        ctx->camada = F10_CAM_NADA;
      } else {
        (void)f10_surf_close(&ctx->surfPainel, agoraMs, ctx->reduzido);
        f10_player_perguntar_sair(ctx, m, agoraMs);
      }
      break;
    default:
      break;
  }
}

/* ---- Callbacks de ponteiro/toque da Trilha B (Codex P1-3) ---------------- */
static void f10p_ptr_fechar_regua(int a, int b) {
  (void)a; (void)b;
  if (!f10p_ptr_ctx || f10p_ptr_ctx->camada != F10_CAM_REACOES) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfRegua)) return;
  (void)f10_surf_close(&f10p_ptr_ctx->surfRegua, f10p_ptr_agora, f10p_reduzido(f10p_ptr_ctx));
  f10_open_guard_begin_close(&f10p_ptr_ctx->navGuard);
  f10p_ptr_ctx->camada = F10_CAM_NADA;
}

static void f10p_ptr_focar_regua(int idx, int b) {
  int maxN;
  (void)b;
  if (!f10p_ptr_ctx || f10p_ptr_ctx->camada != F10_CAM_REACOES) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfRegua)) return;
  maxN = f10_tray_item_count(f10p_eh_infantil(f10p_ptr_m));
  if (idx >= 0 && idx < maxN) f10p_ptr_ctx->focoRegua = idx;
}

static void f10p_ptr_ativar_regua(int idx, int b) {
  int inf, maxN;
  (void)b;
  if (!f10p_ptr_ctx || f10p_ptr_ctx->camada != F10_CAM_REACOES) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfRegua)) return;
  inf = f10p_eh_infantil(f10p_ptr_m);
  maxN = f10_tray_item_count(inf);
  if (idx < 0 || idx >= maxN) return;
  f10p_ptr_ctx->focoRegua = idx;
  if (idx < F10_UI_REACOES_N) {
    if (f10_kids_allow_send(inf, F10_MSG_REACTION) && f10p_ptr_m) {
      (void)jsm_reacao((JsMotor *)f10p_ptr_m, f10_ui_reacao_chave(idx));
    }
  } else if (idx < F10_UI_REACOES_N + F10_UI_FRASES_N) {
    if (f10_kids_allow_send(inf, F10_MSG_PHRASE) && f10p_ptr_m) {
      (void)jsm_frase((JsMotor *)f10p_ptr_m, f10_ui_frase_chave(idx - F10_UI_REACOES_N));
    }
  }
  (void)f10_surf_close(&f10p_ptr_ctx->surfRegua, f10p_ptr_agora, f10p_reduzido(f10p_ptr_ctx));
  f10_open_guard_begin_close(&f10p_ptr_ctx->navGuard);
  f10p_ptr_ctx->camada = F10_CAM_NADA;
}

static void f10p_ptr_fechar_painel(int a, int b) {
  (void)a; (void)b;
  if (!f10p_ptr_ctx || f10p_ptr_ctx->camada != F10_CAM_PAINEL) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfPainel)) return;
  (void)f10_surf_close(&f10p_ptr_ctx->surfPainel, f10p_ptr_agora, f10p_reduzido(f10p_ptr_ctx));
  f10_open_guard_begin_close(&f10p_ptr_ctx->navGuard);
  f10p_ptr_ctx->camada = F10_CAM_NADA;
}

static void f10p_ptr_focar_painel(int idx, int subIdx) {
  F10FocusItem items[F10P_PAINEL_MAX_ITENS];
  int n;
  if (!f10p_ptr_ctx || f10p_ptr_ctx->camada != F10_CAM_PAINEL) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfPainel)) return;
  n = f10p_painel_itens(f10p_ptr_ctx, f10p_ptr_m, items);
  if (idx >= 0 && idx < n && items[idx].enabled) {
    f10_focus_capture(&f10p_ptr_ctx->focoPainel, items, n, idx);
    f10p_ptr_ctx->painelAcaoMembroIdx = (subIdx >= 0 && subIdx <= 2) ? subIdx : 0;
  }
}

static void f10p_ptr_ativar_painel(int idx, int subIdx) {
  F10FocusItem items[F10P_PAINEL_MAX_ITENS];
  int n;
  if (!f10p_ptr_ctx || f10p_ptr_ctx->camada != F10_CAM_PAINEL) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfPainel)) return;
  n = f10p_painel_itens(f10p_ptr_ctx, f10p_ptr_m, items);
  if (idx >= 0 && idx < n && items[idx].enabled) {
    f10_focus_capture(&f10p_ptr_ctx->focoPainel, items, n, idx);
    f10p_ptr_ctx->painelAcaoMembroIdx = (subIdx >= 0 && subIdx <= 2) ? subIdx : 0;
    f10p_painel_executar(f10p_ptr_ctx, f10p_ptr_m, f10p_ptr_agora);
  }
}

static void f10p_ptr_reacao_painel(int rIdx, int b) {
  int inf;
  (void)b;
  if (!f10p_ptr_ctx || f10p_ptr_ctx->camada != F10_CAM_PAINEL) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfPainel)) return;
  if (f10p_ptr_ctx->painelModoQueda || juntos_conexao_caiu() || juntos_reconectando()) return;
  inf = f10p_eh_infantil(f10p_ptr_m);
  if (rIdx >= 0 && rIdx < F10_UI_REACOES_N && f10_kids_allow_send(inf, F10_MSG_REACTION) && f10p_ptr_m) {
    (void)jsm_reacao((JsMotor *)f10p_ptr_m, f10_ui_reacao_chave(rIdx));
  }
}

static void f10p_ptr_fechar_pergunta(int a, int b) {
  (void)a; (void)b;
  if (!f10p_ptr_ctx || (f10p_ptr_ctx->camada != F10_CAM_SAIR && f10p_ptr_ctx->camada != F10_CAM_PAUSA_PEDIDA)) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfPergunta)) return;
  (void)f10_surf_close(&f10p_ptr_ctx->surfPergunta, f10p_ptr_agora, f10p_reduzido(f10p_ptr_ctx));
  f10_open_guard_begin_close(&f10p_ptr_ctx->navGuard);
  f10p_ptr_ctx->camada = F10_CAM_NADA;
}

static void f10p_ptr_focar_pergunta(int idx, int b) {
  (void)b;
  if (!f10p_ptr_ctx || (f10p_ptr_ctx->camada != F10_CAM_SAIR && f10p_ptr_ctx->camada != F10_CAM_PAUSA_PEDIDA)) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfPergunta)) return;
  if (idx == 0 || idx == 1) f10p_ptr_ctx->focoPergunta = idx;
}

static void f10p_ptr_ativar_pergunta(int idx, int b) {
  int ehPausa;
  (void)b;
  if (!f10p_ptr_ctx || (f10p_ptr_ctx->camada != F10_CAM_SAIR && f10p_ptr_ctx->camada != F10_CAM_PAUSA_PEDIDA)) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfPergunta)) return;
  if (idx != 0 && idx != 1) return;
  f10p_ptr_ctx->focoPergunta = idx;
  ehPausa = (f10p_ptr_ctx->camada == F10_CAM_PAUSA_PEDIDA);
  if (idx == 1) {
    if (ehPausa) {
      (void)juntos_ao_alternar(1);
    } else {
      if (f10p_sou_anfitriao(f10p_ptr_m) && f10p_ptr_m && f10p_ptr_m->temSala && f10p_ptr_m->sala.n <= 1) {
        (void)juntos_encerrar();
      }
      juntos_sair();
      f10p_ptr_ctx->pediuFecharPlayer = 1;
    }
  }
  (void)f10_surf_close(&f10p_ptr_ctx->surfPergunta, f10p_ptr_agora, f10p_reduzido(f10p_ptr_ctx));
  f10_open_guard_begin_close(&f10p_ptr_ctx->navGuard);
  f10p_ptr_ctx->camada = F10_CAM_NADA;
}

static void f10p_ptr_fechar_trava(int a, int b) {
  (void)a; (void)b;
  if (!f10p_ptr_ctx || f10p_ptr_ctx->camada != F10_CAM_TRAVA) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfTrava)) return;
  juntos_trava_limpar();
  f10p_ptr_ctx->pediuFecharPlayer = 1;
  (void)f10_surf_close(&f10p_ptr_ctx->surfTrava, f10p_ptr_agora, f10p_reduzido(f10p_ptr_ctx));
  f10_open_guard_begin_close(&f10p_ptr_ctx->navGuard);
  f10p_ptr_ctx->camada = F10_CAM_NADA;
}

static void f10p_ptr_focar_trava(int idx, int b) {
  (void)b;
  if (!f10p_ptr_ctx || f10p_ptr_ctx->camada != F10_CAM_TRAVA) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfTrava)) return;
  if (idx >= 0 && idx <= 2) f10p_ptr_ctx->focoTrava = idx;
}

static void f10p_ptr_ativar_trava(int idx, int b) {
  (void)b;
  if (!f10p_ptr_ctx || f10p_ptr_ctx->camada != F10_CAM_TRAVA) return;
  if (!f10p_pont_pronto(f10p_ptr_ctx, &f10p_ptr_ctx->surfTrava)) return;
  if (idx < 0 || idx > 2) return;
  f10p_ptr_ctx->focoTrava = idx;
  if (idx == 0) {
    if (f10_trava_license_allows_play(1, juntos_trava_pode_reproduzir())) {
      juntos_trava_limpar();
      (void)f10_surf_close(&f10p_ptr_ctx->surfTrava, f10p_ptr_agora, f10p_reduzido(f10p_ptr_ctx));
      f10_open_guard_begin_close(&f10p_ptr_ctx->navGuard);
      f10p_ptr_ctx->camada = F10_CAM_NADA;
    } else {
      juntos_trava_pedir_licenca();
      f10p_ilha_disparar_toast(f10p_ptr_ctx, F10_AVISO_MSG, "trava_lic", "aj_send",
                               "", "", i18n("Pedido de licença enviado"), f10p_ptr_agora, 4000u);
    }
  } else if (idx == 1) {
    char imdb[24] = "", dono[64] = "";
    int t = 0, ep = 0;
    (void)juntos_trava_bloqueado(imdb, sizeof imdb, &t, &ep, dono, sizeof dono);
    if (f10p_ptr_ctx->host.abrir_trava) f10p_ptr_ctx->host.abrir_trava(f10p_ptr_ctx->host.u, imdb, t, ep, dono);
  } else {
    f10p_ptr_fechar_trava(0, 0);
  }
}

/* ---- Desenho das camadas: Regua (P-02/P-21), Painel (P-03/11/19/20), Perguntas (P-05..07), Trava (P-23) ---- */
static void f10p_desenhar_regua(F10UiCtx *ctx, const JsMotor *m) {
  int inf = f10p_eh_infantil(m);
  F10Frame fr;
  F10Rect rr;
  GfxRect r;
  int vid, nItens, i, regPtr;
  float bodyA;

  if (!ctx || !ctx->surfRegua.active) return;
  fr = ctx->surfRegua.last;
  rr = f10_m8_tray_rect(inf, fr.g, ctx->reduzido);
  r = f10_ui_rect(rr);
  vid = f10p_vidro(ctx);
  regPtr = (ctx->camada == F10_CAM_REACOES && f10p_pont_pronto(ctx, &ctx->surfRegua));

  if (regPtr) {
    f10p_pont_fundo(ctx, f10p_ptr_fechar_regua);
    f10p_pont_alvo(ctx, r, NULL, f10p_ptr_sem_acao, 0, 0);
  }

  /* Regua preserva o video limpo: ZERO veu! */
  gfx_sombra_caixa(r, 36.0f, 0.0f, 6.0f, 18.0f,
                   f10p_pack_rgba(0, 0, 0, (int)((vid ? 150.0f : 190.0f))));
  if (vid) {
    int rim = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    gfx_vidro_folha(r, 36.0f / r.h, 1.0f);
    gfx_vidro_sem_aro = rim;
  } else {
    f10p_cor_tok(r, 36.0f / r.h, NV_C_ISLAND_SOLID_FILL, 1.0f);
    f10p_anel_tok(r, 36.0f / r.h, 1.0f, NV_C_ISLAND_SOLID_STROKE, 1.0f);
  }

  bodyA = (float)fr.body;
  if (bodyA > 0.01f) {
    GfxRect clipRect = { r.x + 8.0f, r.y, fmaxf(0.0f, r.w - 168.0f), fmaxf(0.0f, r.h) };
    GfxRecorteAnt clip = gfx_recorte_dentro(clipRect.x, clipRect.y, clipRect.w, clipRect.h);
    float x = r.x + 12.0f;
    float cy = r.y + (r.h - 56.0f) * 0.5f;
    float cellW = 88.0f;
    float cellGap = 8.0f;
    nItens = f10_tray_item_count(inf);
    for (i = 0; i < F10_UI_REACOES_N; i++) {
      int foc = (ctx->camada == F10_CAM_REACOES && ctx->focoRegua == i && fr.focus);
      GfxRect cell = { x, cy, cellW, 56.0f };
      uint32_t icTok = (i == 0) ? NV_C_REACTION_HEART
                     : (foc ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG);
      if (regPtr) f10p_alvo_recortado(ctx, cell, clipRect, f10p_ptr_focar_regua, f10p_ptr_ativar_regua, i, 0);
      if (foc) f10p_desenhar_foco_linha(ctx, cell, 28.0f, bodyA);
      f10p_icone_tok((GfxRect){ cell.x + (cell.w - 28.0f) * 0.5f, cell.y + 14.0f, 28.0f, 28.0f },
                     f10_ui_reacao_icone(i), icTok, bodyA);
      x += cellW + cellGap;
    }
    if (!inf && nItens > F10_UI_REACOES_N) {
      float divX = x + 6.0f;
      float phrStart = divX + 16.0f;
      float phrEnd = r.x + r.w - 168.0f;
      float phrZone = phrEnd - phrStart;
      float slotW = phrZone / (float)F10_UI_FRASES_N;
      f10p_cor_tok((GfxRect){ divX, r.y + 24.0f, 1.0f, 32.0f }, 0.0f, NV_C_GLASS_DIVIDER, bodyA);
      for (i = 0; i < F10_UI_FRASES_N; i++) {
        const char *rot = f10p_frase_rotulo(f10_ui_frase_chave(i));
        int idxItem = F10_UI_REACOES_N + i;
        int foc = (ctx->camada == F10_CAM_REACOES && ctx->focoRegua == idxItem && fr.focus);
        TxtLinha lt = txt_linha(foc ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, rot,
                                GFX_TOK_BYTES(foc ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG), 255);
        float pw = fmaxf((float)lt.w + 36.0f, slotW - 10.0f);
        float px = phrStart + (float)i * slotW + (slotW - pw) * 0.5f;
        GfxRect pill = { px, cy, pw, 56.0f };
        if (regPtr) f10p_alvo_recortado(ctx, pill, clipRect, f10p_ptr_focar_regua, f10p_ptr_ativar_regua, idxItem, 0);
        if (foc) f10p_desenhar_foco_linha(ctx, pill, 28.0f, bodyA);
        txt_desenhar_alpha(lt, pill.x + (pill.w - (float)lt.w) * 0.5f,
                           pill.y + (pill.h - (float)lt.h) * 0.5f, bodyA);
      }
    }
    gfx_recorte_voltar(clip);
  }

  /* Unico relogio nativo no canto direito da regua. */
  f10p_desenhar_relogio(ctx, r.x + r.w - 22.0f, r.y + (r.h - 40.0f) * 0.5f, 1.0f);
}

static void f10p_desenhar_painel(F10UiCtx *ctx, const JsMotor *m) {
  F10Frame fr;
  int modoQueda, recon, vid, inf, n = 0, focoIdx, i, regPtr;
  F10Rect orig, dest, cur;
  GfxRect r;
  double veu;
  float bodyA;
  F10FocusItem items[F10P_PAINEL_MAX_ITENS];

  if (!ctx || !ctx->surfPainel.active) return;
  fr = ctx->surfPainel.last;
  modoQueda = ctx->painelModoQueda || juntos_conexao_caiu();
  recon = !modoQueda && juntos_reconectando();
  vid = f10p_vidro(ctx);
  inf = f10p_eh_infantil(m);
  regPtr = (ctx->camada == F10_CAM_PAINEL && f10p_pont_pronto(ctx, &ctx->surfPainel));

  orig = modoQueda ? f10_rect_aviso_erro() : f10_rect_island_rest();
  dest = (modoQueda || recon) ? f10_rect_painel_erro() : f10_rect_painel();
  cur = f10_m1_rect(orig, dest, fr.g, ctx->reduzido);
  veu = f10_m1_veil(fr.g, vid, 1);
  r = f10_ui_rect(cur);

  if (regPtr) {
    f10p_pont_fundo(ctx, f10p_ptr_fechar_painel);
    f10p_pont_alvo(ctx, r, NULL, f10p_ptr_sem_acao, 0, 0);
  }

  f10p_desenhar_casca(ctx, r, (float)NV_R_ISLAND, 0, (float)veu, 1.0f);

  /* Cabecalho com titulo "Sala" e relogio unico */
  f10p_texto_tok(TXT_PAPEL_TITLE, i18n("Sala"), r.x + 32.0f, r.y + 18.0f,
                 NV_C_GLASS_FG, (float)fr.body, r.w - 200.0f);
  f10p_desenhar_relogio(ctx, r.x + r.w - 22.0f, r.y + 12.0f, 1.0f);

  bodyA = (float)fr.body;
  if (bodyA <= 0.01f) return;

  focoIdx = f10p_painel_resolver_foco(ctx, m, items, &n);

  {
    GfxRect clipRect = {
      r.x + 12.0f,
      r.y + 66.0f,
      fmaxf(0.0f, r.w - 24.0f),
      fmaxf(0.0f, r.h - 80.0f)
    };
    GfxRecorteAnt clip = gfx_recorte_dentro(clipRect.x, clipRect.y, clipRect.w, clipRect.h);
    float bx = r.x + 32.0f;
    float bw = r.w - 64.0f;
    float clipBottom = clipRect.y + clipRect.h;
    int nm = (m && m->temSala) ? m->sala.n : 0;
    int maxM = (m && m->temSala && m->sala.max > 0) ? m->sala.max : 5;
    int souAnf = f10p_sou_anfitriao(m);
    int podeCtrl = f10p_pode_controlar(m);
    int idxReagir = -1, idxCtrl = -1, idxEsp = -1, idxPausa = -1, idxTentar = -1, idxSair = -1;
    int memberCount = 0, hasModSub = 0, histVisN = 0;
    int hasCtrlRow, compact, modSubDrawn = 0;
    float botH, botYPref, botYMax, naturalBotTop;
    float y, hdrStep, bannerStep, rowH, rowStep, avD, avOffY, nameOffY, subOffY;
    float modOffY, modH, modStep, msgPreGap, msgHdrStep, infStep, histStep;
    float reactPreGap, reactH, reactStep, ctrlPreGap, ctrlH, ctrlStep, botGap;
    char sec[96];

    for (i = 0; i < n; i++) {
      if (items[i].kind == F10_FK_ACTION) {
        if (items[i].action_id == F10_ACT_REAGIR) idxReagir = i;
        else if (items[i].action_id == F10_ACT_CONTROLE) idxCtrl = i;
        else if (items[i].action_id == F10_ACT_ESPERA_CHEGADA) idxEsp = i;
        else if (items[i].action_id == F10_ACT_PEDIR_PAUSA) idxPausa = i;
        else if (items[i].action_id == F10_ACT_TENTAR_NOVO) idxTentar = i;
        else if (items[i].action_id == F10_ACT_SAIR_SALA) idxSair = i;
      } else if (items[i].kind == F10_FK_MEMBER) {
        const JsMembro *p = (m && m->temSala) ? jsm_membro(m, items[i].member_id) : NULL;
        int eu = (m && p && !strcmp(p->id, m->eu));
        int mod = f10p_painel_membro_moderavel(ctx, m, &items[i]);
        int isFoco = (ctx->camada == F10_CAM_PAINEL && fr.focus && i == focoIdx);
        memberCount++;
        if ((mod && isFoco) || (!hasModSub && modoQueda && souAnf && !eu && p != NULL)) {
          hasModSub = 1;
        }
      }
    }
    for (i = 0; i < ctx->chatHistN; i++) {
      if (f10_kids_allow_display(inf, ctx->chatHist[i].kind)) histVisN++;
    }

    hasCtrlRow = (souAnf || modoQueda || (!podeCtrl && idxPausa >= 0)) ? 1 : 0;
    botH = (modoQueda && idxTentar >= 0) ? 60.0f : 54.0f;
    botYPref = r.y + r.h - 28.0f - 60.0f;
    botYMax = clipBottom - botH;
    naturalBotTop = (r.y + 74.0f)
                  + 28.0f
                  + ((modoQueda || recon) ? 40.0f : 0.0f)
                  + (float)memberCount * 66.0f
                  + (hasModSub ? 74.0f : 0.0f)
                  + 12.0f + 28.0f
                  + (inf ? 28.0f : 0.0f)
                  + (float)histVisN * 36.0f
                  + 14.0f + 62.0f
                  + 10.0f + (hasCtrlRow ? 62.0f : 0.0f)
                  + 12.0f;
    compact = (naturalBotTop > botYPref || naturalBotTop > botYMax) ? 1 : 0;

    y = r.y + (compact ? 72.0f : 74.0f);
    hdrStep = compact ? 26.0f : 28.0f;
    bannerStep = compact ? 36.0f : 40.0f;
    rowH = compact ? 58.0f : 64.0f;
    rowStep = compact ? 60.0f : 66.0f;
    avD = compact ? 40.0f : 44.0f;
    avOffY = compact ? 9.0f : 10.0f;
    nameOffY = compact ? 6.0f : 8.0f;
    subOffY = compact ? 33.0f : 36.0f;
    modOffY = compact ? 4.0f : 6.0f;
    modH = compact ? 48.0f : 56.0f;
    modStep = compact ? 58.0f : 74.0f;
    msgPreGap = compact ? 8.0f : 12.0f;
    msgHdrStep = compact ? 24.0f : 28.0f;
    infStep = compact ? 24.0f : 28.0f;
    histStep = compact ? 32.0f : 36.0f;
    reactPreGap = compact ? 8.0f : 14.0f;
    reactH = compact ? 44.0f : 48.0f;
    reactStep = compact ? 52.0f : 62.0f;
    ctrlPreGap = compact ? 8.0f : 10.0f;
    ctrlH = compact ? 48.0f : 52.0f;
    ctrlStep = compact ? 54.0f : 62.0f;
    botGap = compact ? 8.0f : 12.0f;

    /* 1. Secao "Na sala . N de 5" (presente tanto em P-03 quanto em P-11) */
    snprintf(sec, sizeof sec, i18n("Na sala · %d de %d"), nm, maxM);
    f10p_texto_tok(TXT_PAPEL_CAPTION_STRONG, sec, bx, y, NV_C_GLASS_FG_66, bodyA, bw);
    y += hdrStep;

    /* Aviso inline discreto em P-11 (queda) ou P-19 (reconexao) */
    if (modoQueda) {
      f10p_icone_tok((GfxRect){ bx, y + 4.0f, 22.0f, 22.0f }, "aj_wifi-off", NV_C_GLASS_FG_88, bodyA);
      f10p_texto_tok(TXT_PAPEL_BODY_L, i18n("A conexão com a sala caiu"),
                     bx + 32.0f, y + 2.0f, NV_C_GLASS_FG, bodyA, bw - 36.0f);
      y += bannerStep;
    } else if (recon) {
      f10p_icone_tok((GfxRect){ bx, y + 4.0f, 22.0f, 22.0f }, "aj_refresh-cw", NV_C_GLASS_FG_88, bodyA);
      f10p_texto_tok(TXT_PAPEL_BODY_L, i18n("Reconectando à sala…"),
                     bx + 32.0f, y + 2.0f, NV_C_GLASS_FG_88, bodyA, bw - 36.0f);
      y += bannerStep;
    }

    /* 2. Lista limpa de membros + sub-linha indentada de moderacao SOMENTE no membro focado (ou 1o moderavel em P-11) */
    for (i = 0; i < n; i++) {
      const F10FocusItem *it = &items[i];
      const JsMembro *p;
      int eu, mod, isFoco, linhaFoco, showModSub;
      float itemA;
      GfxRect row;
      uint32_t ink, det;
      const char *nomeExib, *avNome, *avUrl;
      char subBuf[120];
      if (it->kind != F10_FK_MEMBER) continue;

      p = (m && m->temSala) ? jsm_membro(m, it->member_id) : NULL;
      eu = (m && p && !strcmp(p->id, m->eu));
      mod = f10p_painel_membro_moderavel(ctx, m, it);
      isFoco = (ctx->camada == F10_CAM_PAINEL && fr.focus && i == focoIdx);
      linhaFoco = isFoco && (!mod || ctx->painelAcaoMembroIdx == 0);
      itemA = modoQueda ? bodyA : (it->enabled ? bodyA : (bodyA * 0.45f));
      row = (GfxRect){ bx - 8.0f, y, bw + 16.0f, rowH };
      ink = linhaFoco ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG;
      det = linhaFoco ? NV_C_FOCUS_ROW_DETAIL : NV_C_GLASS_FG_66;
      nomeExib = eu ? i18n("Você") : (p && p->nome[0] ? p->nome : "?");
      avNome = eu ? f10p_eu_avatar_nome(ctx, m, p) : nomeExib;
      avUrl = eu ? f10p_eu_avatar_url(ctx, m, p) : (p ? p->av : "");

      if (p && p->anf) {
        snprintf(subBuf, sizeof subBuf, "%s", i18n("Anfitrião · controla a reprodução"));
      } else if (p && p->infantil) {
        snprintf(subBuf, sizeof subBuf, "%s", i18n("Chat desligado · perfil infantil"));
      } else {
        const char *stStr = (p && (!strcmp(p->st, "carregando") || !strcmp(p->st, "procurando")))
                          ? i18n("Carregando") : i18n("Assistindo");
        const char *fnStr = (p && !strcmp(p->fonte, "diferente"))
                          ? i18n("versão diferente") : i18n("mesma fonte");
        snprintf(subBuf, sizeof subBuf, i18n("%s · %s"), stStr, fnStr);
      }

      if (regPtr && it->enabled) {
        f10p_alvo_recortado(ctx, row, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, i, 0);
      }
      if (linhaFoco) f10p_desenhar_foco_linha(ctx, row, (float)NV_R_CARD, bodyA);
      f10p_desenhar_avatar_circulo((GfxRect){ bx, y + avOffY, avD, avD },
                                   avUrl, avNome, eu ? "nuvio:eu" : it->member_id, eu ? 0 : i,
                                   (p && !p->on) ? itemA * 0.48f : itemA);
      f10p_texto_tok(linhaFoco ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L_STRONG, nomeExib,
                     bx + 58.0f, y + nameOffY, ink, itemA, bw - 76.0f);
      f10p_texto_tok(TXT_PAPEL_CAPTION, subBuf,
                     bx + 58.0f, y + subOffY, det, itemA, bw - 76.0f);
      y += rowStep;

      showModSub = (mod && isFoco) ||
                   (!modSubDrawn && modoQueda && souAnf && !eu && p != NULL);
      if (showModSub) {
        int frozenSub = modoQueda || recon || !it->enabled;
        int fPass = !frozenSub && isFoco && ctx->painelAcaoMembroIdx == 1;
        int fRem = !frozenSub && isFoco && ctx->painelAcaoMembroIdx == 2;
        float subA = frozenSub ? (bodyA * 0.36f) : bodyA;
        GfxRect bPass = { bx + 58.0f, y + modOffY, 256.0f, modH };
        GfxRect bRem = { bPass.x + bPass.w + 18.0f, y + modOffY, 232.0f, modH };
        float modIcOff = (modH - 22.0f) * 0.5f;
        TxtLinha lp, lr2;
        float cpw, crw;
        modSubDrawn = 1;
        if (regPtr && !frozenSub) {
          f10p_alvo_recortado(ctx, bPass, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, i, 1);
          f10p_alvo_recortado(ctx, bRem, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, i, 2);
        }
        if (fPass) f10p_desenhar_foco_linha(ctx, bPass, modH * 0.5f, bodyA);
        lp = txt_linha(fPass ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, i18n("Passar o controle"),
                       GFX_TOK_BYTES(fPass ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG), 255);
        cpw = 22.0f + 10.0f + (float)lp.w;
        f10p_icone_tok((GfxRect){ bPass.x + (bPass.w - cpw) * 0.5f, bPass.y + modIcOff, 22.0f, 22.0f },
                       "aj_crown", fPass ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, subA);
        txt_desenhar_alpha(lp, bPass.x + (bPass.w - cpw) * 0.5f + 32.0f,
                           bPass.y + (bPass.h - (float)lp.h) * 0.5f, subA);

        if (fRem) f10p_desenhar_foco_linha(ctx, bRem, modH * 0.5f, bodyA);
        lr2 = txt_linha(fRem ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, i18n("Remover da sala"),
                        GFX_TOK_BYTES(fRem ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG), 255);
        crw = 22.0f + 10.0f + (float)lr2.w;
        f10p_icone_tok((GfxRect){ bRem.x + (bRem.w - crw) * 0.5f, bRem.y + modIcOff, 22.0f, 22.0f },
                       "aj_user-x", fRem ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, subA);
        txt_desenhar_alpha(lr2, bRem.x + (bRem.w - crw) * 0.5f + 32.0f,
                           bRem.y + (bRem.h - (float)lr2.h) * 0.5f, subA);
        y += modStep;
      }
    }

    /* 3. Secao Mensagens: historico real + barra de 5 reacoes + Frases */
    y += msgPreGap;
    f10p_texto_tok(TXT_PAPEL_CAPTION_STRONG, i18n("Mensagens"), bx, y, NV_C_GLASS_FG_66, bodyA, bw);
    y += msgHdrStep;
    if (inf) {
      f10p_texto_tok(TXT_PAPEL_CAPTION, i18n("Chat desligado · perfil infantil"),
                     bx, y, NV_C_AMBER, bodyA, bw);
      y += infStep;
    }
    {
      float belowHistH = reactPreGap + reactStep + ctrlPreGap +
                         (hasCtrlRow ? ctrlStep : 0.0f) + botGap + botH;
      float availHistH = clipBottom - belowHistH - y;
      int maxHistShow = histVisN;
      int skipHist = 0, seenVis = 0, hi;
      float hAvD = compact ? 24.0f : 26.0f;
      float hAvY = compact ? 4.0f : 3.0f;
      float hRowC = compact ? 30.0f : 32.0f;
      float hIcY = compact ? 5.0f : 6.0f;
      if (compact && histStep > 0.0f) {
        int fitN = (availHistH > 0.0f) ? (int)floorf(availHistH / histStep) : 0;
        if (fitN < maxHistShow) maxHistShow = fitN;
      }
      if (maxHistShow < 0) maxHistShow = 0;
      skipHist = histVisN - maxHistShow;
      for (hi = 0; hi < ctx->chatHistN; hi++) {
        const F10ChatLine *hl = &ctx->chatHist[hi];
        float mx = bx;
        if (!f10_kids_allow_display(inf, hl->kind)) continue;
        if (seenVis++ < skipHist) continue;
        f10p_desenhar_avatar_circulo((GfxRect){ mx, y + hAvY, hAvD, hAvD },
                                     hl->av, hl->nome, hl->quem, hi + 1, bodyA);
        mx += 36.0f;
        if (hl->nome[0]) {
          TxtLinha ln2 = txt_linha_corta(TXT_PAPEL_CAPTION, hl->nome,
                                         GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, 130.0f);
          txt_desenhar_alpha(ln2, mx, y + (hRowC - (float)ln2.h) * 0.5f, bodyA * GFX_TOK_A(NV_C_GLASS_FG_88));
          mx += (float)ln2.w + 12.0f;
        }
        if (hl->txt[0]) {
          TxtLinha lt2 = txt_linha_corta(TXT_PAPEL_BODY_L, hl->txt,
                                         GFX_TOK_BYTES(NV_C_GLASS_FG), 255, bx + bw - mx - (hl->viaCelular ? 116.0f : 8.0f));
          txt_desenhar_alpha(lt2, mx, y + (hRowC - (float)lt2.h) * 0.5f, bodyA);
          mx += (float)lt2.w + 12.0f;
        } else if (hl->icone[0] && strcmp(hl->icone, "aj_message-square") != 0) {
          uint32_t itk = !strcmp(hl->icone, "jt_coracao") ? NV_C_REACTION_HEART : NV_C_GLASS_FG;
          f10p_icone_tok((GfxRect){ mx, y + hIcY, 20.0f, 20.0f }, hl->icone, itk, bodyA);
          mx += 28.0f;
        }
        if (hl->viaCelular) {
          TxtLinha lc2 = txt_linha(TXT_PAPEL_CAPTION, i18n("pelo celular"),
                                   GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
          txt_desenhar_alpha(lc2, mx, y + (hRowC - (float)lc2.h) * 0.5f, bodyA * GFX_TOK_A(NV_C_GLASS_FG_66));
        }
        y += histStep;
      }
    }

    /* Barra inline de 5 reacoes + divisor + Frases (esmaecida em P-11 / P-19) */
    {
      float barA = (modoQueda || recon) ? (bodyA * 0.36f) : bodyA;
      float rx = bx + 16.0f;
      float step = 88.0f;
      int ri;
      int focReagir = (!modoQueda && !recon && ctx->camada == F10_CAM_PAINEL && fr.focus && idxReagir >= 0 && focoIdx == idxReagir);
      GfxRect rFr;
      y += reactPreGap;
      for (ri = 0; ri < F10_UI_REACOES_N; ri++) {
        GfxRect rc = { rx - 14.0f, y, 54.0f, reactH };
        if (regPtr && !modoQueda && !recon) {
          f10p_alvo_recortado(ctx, rc, clipRect, NULL, f10p_ptr_reacao_painel, ri, 0);
        }
        f10p_icone_tok((GfxRect){ rx, y + (reactH - 24.0f) * 0.5f, 24.0f, 24.0f },
                       f10_ui_reacao_icone(ri), NV_C_GLASS_FG, barA);
        rx += step;
      }
      f10p_cor_tok((GfxRect){ rx - 18.0f, y + (reactH - 28.0f) * 0.5f, 1.0f, 28.0f }, 0.0f, NV_C_GLASS_DIVIDER, barA);
      rFr = (GfxRect){ rx + 2.0f, y, bx + bw - (rx + 2.0f), reactH };
      if (regPtr && idxReagir >= 0 && items[idxReagir].enabled) {
        f10p_alvo_recortado(ctx, rFr, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxReagir, 0);
      }
      if (focReagir) f10p_desenhar_foco_linha(ctx, rFr, reactH * 0.5f, bodyA);
      f10p_icone_tok((GfxRect){ rFr.x + 14.0f, rFr.y + (reactH - 22.0f) * 0.5f, 22.0f, 22.0f },
                     "aj_message-square", focReagir ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, barA);
      f10p_texto_tok(focReagir ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L,
                     inf ? i18n("Reagir") : i18n("Frases"),
                     rFr.x + 44.0f, rFr.y + (compact ? 10.0f : 12.0f),
                     focReagir ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, barA, rFr.w - 52.0f);
      y += reactStep;
    }

    /* 4. Linha de controles em 2 colunas (esmaecida em P-11 / P-19) */
    {
      float ctrlA = (modoQueda || recon) ? (bodyA * 0.36f) : bodyA;
      float ctrlIcOff = (ctrlH - 22.0f) * 0.5f;
      float ctrlTxtOff = compact ? 12.0f : 14.0f;
      y += ctrlPreGap;
      if (souAnf || modoQueda) {
        int fCtrl = (!modoQueda && !recon && ctx->camada == F10_CAM_PAINEL && fr.focus && idxCtrl >= 0 && focoIdx == idxCtrl);
        int fEsp = (!modoQueda && !recon && ctx->camada == F10_CAM_PAINEL && fr.focus && idxEsp >= 0 && focoIdx == idxEsp);
        GfxRect rCtrl = { bx, y, 276.0f, ctrlH };
        GfxRect rEsp = { bx + 288.0f, y, bw - 288.0f, ctrlH };
        char espBuf[96];
        snprintf(espBuf, sizeof espBuf, i18n("Espera por quem chega: %d s"),
                 (m && m->temSala && m->sala.espera > 0) ? m->sala.espera : 20);
        if (regPtr && idxCtrl >= 0 && items[idxCtrl].enabled) {
          f10p_alvo_recortado(ctx, rCtrl, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxCtrl, 0);
        }
        if (regPtr && idxEsp >= 0 && items[idxEsp].enabled) {
          f10p_alvo_recortado(ctx, rEsp, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxEsp, 0);
        }
        if (fCtrl) f10p_desenhar_foco_linha(ctx, rCtrl, ctrlH * 0.5f, bodyA);
        f10p_icone_tok((GfxRect){ rCtrl.x + 12.0f, rCtrl.y + ctrlIcOff, 22.0f, 22.0f },
                       "aj_lock", fCtrl ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, ctrlA);
        f10p_texto_tok(fCtrl ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L,
                       (m && m->temSala && m->sala.controleAnf) ? i18n("Controle: só eu") : i18n("Controle: todos"),
                       rCtrl.x + 42.0f, rCtrl.y + ctrlTxtOff,
                       fCtrl ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, ctrlA, rCtrl.w - 48.0f);

        if (fEsp) f10p_desenhar_foco_linha(ctx, rEsp, ctrlH * 0.5f, bodyA);
        f10p_icone_tok((GfxRect){ rEsp.x + 12.0f, rEsp.y + ctrlIcOff, 22.0f, 22.0f },
                       "aj_timer", fEsp ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, ctrlA);
        f10p_texto_tok(fEsp ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, espBuf,
                       rEsp.x + 42.0f, rEsp.y + ctrlTxtOff,
                       fEsp ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, ctrlA, rEsp.w - 48.0f);
        y += ctrlStep;
      } else if (!podeCtrl && idxPausa >= 0) {
        int fPausa = (ctx->camada == F10_CAM_PAINEL && fr.focus && focoIdx == idxPausa);
        GfxRect rPausa = { bx, y, 260.0f, ctrlH };
        if (regPtr && items[idxPausa].enabled) {
          f10p_alvo_recortado(ctx, rPausa, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxPausa, 0);
        }
        if (fPausa) f10p_desenhar_foco_linha(ctx, rPausa, ctrlH * 0.5f, bodyA);
        f10p_icone_tok((GfxRect){ rPausa.x + 12.0f, rPausa.y + ctrlIcOff, 22.0f, 22.0f },
                       "aj_pause", fPausa ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, ctrlA);
        f10p_texto_tok(fPausa ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, i18n("Pedir pausa"),
                       rPausa.x + 42.0f, rPausa.y + ctrlTxtOff,
                       fPausa ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, ctrlA, rPausa.w - 48.0f);
        y += ctrlStep;
      }
    }

    /* 5. Acoes finais na base: "Tentar de novo" + "Sair da sala" (P-11) ou "Sair da sala" (P-03) */
    {
      float botY = fmaxf(y + botGap, botYPref);
      if (modoQueda && idxTentar >= 0) {
        int fTen = (ctx->camada == F10_CAM_PAINEL && fr.focus && focoIdx == idxTentar);
        int fSair = (ctx->camada == F10_CAM_PAINEL && fr.focus && idxSair >= 0 && focoIdx == idxSair);
        GfxRect bTen = { bx, botY, 256.0f, 60.0f };
        GfxRect bSair = { bTen.x + bTen.w + 20.0f, botY, 210.0f, 60.0f };
        TxtLinha ltTen, ltSair;
        float cwTen, cwSair;
        if (regPtr && items[idxTentar].enabled) {
          f10p_alvo_recortado(ctx, bTen, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxTentar, 0);
        }
        if (regPtr && idxSair >= 0 && items[idxSair].enabled) {
          f10p_alvo_recortado(ctx, bSair, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxSair, 0);
        }
        if (fTen) f10p_desenhar_foco_linha(ctx, bTen, 30.0f, bodyA);
        else f10p_cor_tok(bTen, 0.5f, vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, bodyA);
        ltTen = txt_linha(fTen ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, i18n("Tentar de novo"),
                          GFX_TOK_BYTES(fTen ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG), 255);
        cwTen = 22.0f + 10.0f + (float)ltTen.w;
        f10p_icone_tok((GfxRect){ bTen.x + (bTen.w - cwTen) * 0.5f, bTen.y + 19.0f, 22.0f, 22.0f },
                       "aj_refresh-cw", fTen ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, bodyA);
        txt_desenhar_alpha(ltTen, bTen.x + (bTen.w - cwTen) * 0.5f + 32.0f,
                           bTen.y + (bTen.h - (float)ltTen.h) * 0.5f, bodyA);

        if (fSair) f10p_desenhar_foco_linha(ctx, bSair, 30.0f, bodyA);
        ltSair = txt_linha(fSair ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, i18n("Sair da sala"),
                           GFX_TOK_BYTES(fSair ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG), 255);
        cwSair = 22.0f + 10.0f + (float)ltSair.w;
        f10p_icone_tok((GfxRect){ bSair.x + (bSair.w - cwSair) * 0.5f, bSair.y + 19.0f, 22.0f, 22.0f },
                       "aj_log-out", fSair ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, bodyA);
        txt_desenhar_alpha(ltSair, bSair.x + (bSair.w - cwSair) * 0.5f + 32.0f,
                           bSair.y + (bSair.h - (float)ltSair.h) * 0.5f, bodyA);
      } else if (idxSair >= 0) {
        int fSair = (ctx->camada == F10_CAM_PAINEL && fr.focus && focoIdx == idxSair);
        GfxRect bSair = { bx, botY, 210.0f, 54.0f };
        if (regPtr && items[idxSair].enabled) {
          f10p_alvo_recortado(ctx, bSair, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxSair, 0);
        }
        if (fSair) f10p_desenhar_foco_linha(ctx, bSair, 27.0f, bodyA);
        f10p_icone_tok((GfxRect){ bSair.x + 12.0f, bSair.y + 16.0f, 22.0f, 22.0f },
                       "aj_log-out", fSair ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, bodyA);
        f10p_texto_tok(fSair ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, i18n("Sair da sala"),
                       bSair.x + 42.0f, bSair.y + 15.0f,
                       fSair ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, bodyA, bSair.w - 48.0f);
      }
    }
    gfx_recorte_voltar(clip);
  }
}

static void f10p_desenhar_pergunta(F10UiCtx *ctx, const JsMotor *m) {
  F10Frame fr;
  F10M2Pose pose;
  F10Rect dest;
  GfxRect r;
  int vid, ehPausa, regPtr;
  char tit[160], corpo[220], sucNome[64];
  const char *b0, *b1, *ic0, *ic1;
  float bodyA;

  if (!ctx || !ctx->surfPergunta.active) return;
  if (ctx->camada != F10_CAM_SAIR && ctx->camada != F10_CAM_PAUSA_PEDIDA &&
      ctx->camadaVisual != F10_CAM_SAIR && ctx->camadaVisual != F10_CAM_PAUSA_PEDIDA) {
    return;
  }

  fr = ctx->surfPergunta.last;
  vid = f10p_vidro(ctx);
  ehPausa = (ctx->camada == F10_CAM_PAUSA_PEDIDA ||
             (ctx->camada == F10_CAM_NADA && ctx->camadaVisual == F10_CAM_PAUSA_PEDIDA));
  regPtr = ((ctx->camada == F10_CAM_SAIR || ctx->camada == F10_CAM_PAUSA_PEDIDA) &&
            f10p_pont_pronto(ctx, &ctx->surfPergunta));

  if (ehPausa) {
    /* P-06 T33: "<Nome> pediu uma pausa", foco seguro "Continuar". */
    snprintf(tit, sizeof tit, i18n("%s pediu uma pausa"),
             ctx->pausaPedidaNome[0] ? ctx->pausaPedidaNome : "?");
    snprintf(corpo, sizeof corpo, "%s", i18n("Só você pode pausar o vídeo para todos."));
    b0 = i18n("Continuar");
    ic0 = "aj_play";
    b1 = i18n("Pausar");
    ic1 = "aj_pause";
  } else {
    /* P-05 (convidado) e P-07 (anfitriao com sucessor confirmado). */
    snprintf(tit, sizeof tit, "%s", i18n("Sair da sala?"));
    if (f10p_sou_anfitriao(m)) {
      if (f10p_sucessor_confirmado(m, sucNome, sizeof sucNome)) {
        snprintf(corpo, sizeof corpo, i18n("%s assume o controle e a sessão continua sem você."), sucNome);
      } else {
        snprintf(corpo, sizeof corpo, "%s", i18n("Outro membro assume o controle e a sessão continua sem você."));
      }
    } else {
      snprintf(corpo, sizeof corpo, "%s", i18n("Os outros continuam assistindo sem você."));
    }
    b0 = i18n("Ficar");
    ic0 = "aj_corner-up-left";
    b1 = i18n("Sair da sala");
    ic1 = "aj_log-out";
  }

  /* P-05..P-07: 540, 399 . 840x283 (padding 44v/48h, titulo 34, corpo 24, acoes 68, gap 16).
   * Em idiomas longos, mede a altura do corpo antes de centralizar verticalmente. */
  dest = f10_rect_pergunta();
  {
    float corpoW = (float)txt_largura(TXT_ILHA_CORPO, corpo);
    float maxLineW = (float)dest.w - 96.0f;
    int linhas = (maxLineW > 1.0f && corpoW > maxLineW) ? (int)ceil((double)(corpoW / maxLineW)) : 1;
    if (linhas > 2) {
      if (linhas > 4) linhas = 4;
      dest.h += (double)(linhas - 2) * 30.0;
      dest.y = (1080.0 - dest.h) * 0.5;
    }
  }
  pose = f10_m2_pose(f10_rect_island_rest(), dest, fr, vid, 1, ctx->reduzido);
  r = f10_ui_rect(pose.rect);

  if (regPtr) {
    f10p_pont_fundo(ctx, f10p_ptr_fechar_pergunta);
    f10p_pont_alvo(ctx, r, NULL, f10p_ptr_sem_acao, 0, 0);
  }

  f10p_desenhar_casca(ctx, r, (float)NV_R_ISLAND, 1, (float)pose.veil, 1.0f);
  f10p_desenhar_relogio(ctx, r.x + r.w - 48.0f, r.y + 40.0f, 1.0f);

  bodyA = (float)pose.body;
  if (bodyA <= 0.01f) return;

  {
    float padX = 48.0f, padY = 44.0f;
    float tx = r.x + padX;
    float btnW = (r.w - padX * 2.0f - 16.0f) * 0.5f;
    float btnY = r.y + r.h - padY - 68.0f;
    GfxRect rb0 = { r.x + padX, btnY, btnW, 68.0f };
    GfxRect rb1 = { rb0.x + btnW + 16.0f, btnY, btnW, 68.0f };
    int f0 = (pose.focus && ctx->focoPergunta == 0);
    int f1 = (pose.focus && ctx->focoPergunta == 1);
    TxtLinha l0, l1;
    float cw0, cw1;

    if (regPtr) {
      f10p_pont_alvo(ctx, rb0, f10p_ptr_focar_pergunta, f10p_ptr_ativar_pergunta, 0, 0);
      f10p_pont_alvo(ctx, rb1, f10p_ptr_focar_pergunta, f10p_ptr_ativar_pergunta, 1, 0);
    }

    if (ehPausa && ctx->pausaPedidaNome[0]) {
      f10p_desenhar_avatar_circulo((GfxRect){ tx, r.y + padY, 44.0f, 44.0f },
                                   ctx->pausaPedidaAv, ctx->pausaPedidaNome,
                                   ctx->pausaPedidaId, 1, bodyA);
      tx += 58.0f;
    }
    f10p_texto_tok(TXT_LOG_T34, tit, tx, r.y + padY, NV_C_GLASS_FG, bodyA,
                   r.x + r.w - 48.0f - 140.0f - tx);
    txt_bloco_corta(TXT_ILHA_CORPO, corpo, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                    r.x + padX, r.y + padY + 56.0f, r.w - padX * 2.0f, 30.0f,
                    bodyA * GFX_TOK_A(NV_C_GLASS_FG_88), 2);

    /* P2-06: botoes centralizados com contorno sutil em repouso (paridade L-04 / Z8wjC.png). */
    if (f0) f10p_desenhar_foco_linha(ctx, rb0, 34.0f, bodyA);
    else {
      f10p_cor_tok(rb0, 0.5f, vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, bodyA);
      f10p_anel_tok(rb0, 0.5f, 1.0f, vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE, bodyA);
    }
    l0 = txt_linha_corta(f0 ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, b0,
                         GFX_TOK_BYTES(f0 ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG), 255, rb0.w - 56.0f);
    cw0 = 22.0f + 10.0f + (float)l0.w;
    f10p_icone_tok((GfxRect){ rb0.x + (rb0.w - cw0) * 0.5f, rb0.y + 23.0f, 22.0f, 22.0f },
                   ic0, f0 ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, bodyA);
    txt_desenhar_alpha(l0, rb0.x + (rb0.w - cw0) * 0.5f + 32.0f,
                       rb0.y + (rb0.h - (float)l0.h) * 0.5f, bodyA);

    if (f1) f10p_desenhar_foco_linha(ctx, rb1, 34.0f, bodyA);
    else {
      f10p_cor_tok(rb1, 0.5f, vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, bodyA);
      f10p_anel_tok(rb1, 0.5f, 1.0f, vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE, bodyA);
    }
    l1 = txt_linha_corta(f1 ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, b1,
                         GFX_TOK_BYTES(f1 ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG), 255, rb1.w - 56.0f);
    cw1 = 22.0f + 10.0f + (float)l1.w;
    f10p_icone_tok((GfxRect){ rb1.x + (rb1.w - cw1) * 0.5f, rb1.y + 23.0f, 22.0f, 22.0f },
                   ic1, f1 ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, bodyA);
    txt_desenhar_alpha(l1, rb1.x + (rb1.w - cw1) * 0.5f + 32.0f,
                       rb1.y + (rb1.h - (float)l1.h) * 0.5f, bodyA);
  }
}

static void f10p_desenhar_trava(F10UiCtx *ctx) {
  F10Frame fr;
  F10M2Pose pose;
  GfxRect r;
  int vid, t = 0, e = 0, i, regPtr;
  char imdb[24] = "", dono[64] = "";
  char hdr[160], tit[160], b1[220], b2[160];
  char actLbl[3][128];
  const char *actIc[3] = { "aj_send", "aj_key-round", "aj_log-out" };
  const char *serieTit;
  float bodyA;

  if (!ctx || !ctx->surfTrava.active) return;
  (void)juntos_trava_bloqueado(imdb, sizeof imdb, &t, &e, dono, sizeof dono);
  if (e <= 0) e = 2;
  if (!dono[0]) snprintf(dono, sizeof dono, "%s", "?");

  fr = ctx->surfTrava.last;
  vid = f10p_vidro(ctx);
  regPtr = (ctx->camada == F10_CAM_TRAVA && f10p_pont_pronto(ctx, &ctx->surfTrava));
  pose = f10_m2_pose(f10_rect_island_rest(), f10_rect_trava(), fr, vid, 1, ctx->reduzido);
  r = f10_ui_rect(pose.rect);

  if (regPtr) {
    f10p_pont_fundo(ctx, f10p_ptr_fechar_trava);
    f10p_pont_alvo(ctx, r, NULL, f10p_ptr_sem_acao, 0, 0);
  }

  f10p_desenhar_casca(ctx, r, (float)NV_R_ISLAND, 1, (float)pose.veil, 1.0f);
  f10p_desenhar_relogio(ctx, r.x + r.w - 48.0f, r.y + 40.0f, 1.0f);

  bodyA = (float)pose.body;
  if (bodyA <= 0.01f) return;

  {
    const JsMotor *m = juntos_motor();
    serieTit = ctx->travaTitulo[0] ? ctx->travaTitulo
             : ((m && m->sala.titulo[0]) ? m->sala.titulo : i18n("Trava de série"));
  }
  snprintf(hdr, sizeof hdr, i18n("%s travada com %s"), serieTit, dono);
  snprintf(tit, sizeof tit, i18n("Você chegou ao E%d. O E%d está travado."), e > 1 ? e - 1 : 1, e);
  snprintf(b1, sizeof b1, i18n("A resposta de %s aparece na Ilha. Sem resposta, o E%d é liberado em 10 min."), dono, e);
  snprintf(b2, sizeof b2, i18n("Para assistir agora, use o PIN de %s."), dono);
  snprintf(actLbl[0], sizeof actLbl[0], i18n("Pedir licença a %s"), dono);
  snprintf(actLbl[1], sizeof actLbl[1], "%s", i18n("Assistir mesmo assim"));
  snprintf(actLbl[2], sizeof actLbl[2], "%s", i18n("Sair desta trava"));

  {
    float padX = 48.0f, y;
    GfxRect th = { r.x + padX, r.y + 110.0f, 224.0f, 126.0f };
    float tr = 16.0f / th.h;
    float tx = th.x + th.w + 24.0f;
    float tw = r.x + r.w - padX - tx;
    float ty = th.y;
    GLuint t2 = ctx->travaThumb[0] ? tex_obter_larg(ctx->travaThumb, th.w) : 0;

    f10p_texto_tok(TXT_PAPEL_T34B, hdr, r.x + padX, r.y + 42.0f, NV_C_GLASS_FG, bodyA,
                   r.w - padX * 2.0f - 150.0f);

    if (t2) {
      gfx_tex_aspect_atual = 16.0f / 9.0f;
      gfx_rect(th, t2, GFX_CARD, 0.0f, 0.0f, 0.0f, tr, 0.0f, 0.0f, 0.0f, bodyA);
      gfx_tex_aspect_atual = 0.0f;
    } else {
      f10p_cor_tok(th, tr, NV_C_SOLID_CHIP, bodyA);
    }
    f10p_anel_tok(th, tr, 1.0f, NV_C_STROKE_SOFT, bodyA);

    ty += (float)txt_bloco_corta(TXT_PAPEL_BODY_L_STRONG, tit, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                 tx, ty, tw, 28.0f, bodyA, 2) + 8.0f;
    ty += (float)txt_bloco_corta(TXT_PAPEL_BODY, b1, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                                 tx, ty, tw, 26.0f, bodyA * GFX_TOK_A(NV_C_GLASS_FG_88), 2) + 6.0f;
    f10p_texto_tok(TXT_PAPEL_CAPTION, b2, tx, ty, NV_C_GLASS_FG_66, bodyA, tw);

    /* 3 acoes verticais de 66 px centralizadas, 1a acao segura "Pedir licenca a %s" em foco. */
    y = r.y + r.h - 40.0f - (3.0f * 66.0f + 2.0f * 10.0f);
    for (i = 0; i < 3; i++, y += 76.0f) {
      int foc = (pose.focus && ctx->focoTrava == i);
      GfxRect br = { r.x + padX, y, r.w - padX * 2.0f, 66.0f };
      uint32_t tokInk = foc ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG;
      TxtLinha tl;
      float cw, cx;
      if (regPtr) f10p_pont_alvo(ctx, br, f10p_ptr_focar_trava, f10p_ptr_ativar_trava, i, 0);
      if (foc) f10p_desenhar_foco_linha(ctx, br, 33.0f, bodyA);
      else if (i == 1) {
        f10p_cor_tok(br, 0.5f, vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, bodyA);
        f10p_anel_tok(br, 0.5f, 1.0f, vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE, bodyA);
      }
      tl = txt_linha_corta(foc ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, actLbl[i],
                           GFX_TOK_BYTES(tokInk), 255, br.w - 64.0f);
      cw = 22.0f + 10.0f + (float)tl.w;
      cx = br.x + (br.w - cw) * 0.5f;
      f10p_icone_tok((GfxRect){ cx, br.y + (br.h - 22.0f) * 0.5f, 22.0f, 22.0f },
                     actIc[i], tokInk, bodyA);
      txt_desenhar_alpha(tl, cx + 32.0f, br.y + (br.h - (float)tl.h) * 0.5f, bodyA);
    }
  }
}

/* ---- API publica privada de Trilha B (declarada em src/juntosui_priv.h) ---- */

void f10_player_init(F10UiCtx *ctx) {
  if (!ctx) return;
  f10_surf_reset(&ctx->surfPainel);
  f10_surf_reset(&ctx->surfRegua);
  f10_surf_reset(&ctx->surfPergunta);
  f10_surf_reset(&ctx->surfIlha);
  f10_surf_reset(&ctx->surfTrava);
  f10_open_guard_reset(&ctx->navGuard);
  f10_press_cancel(&ctx->okPress);
  memset(&ctx->okDownEv, 0, sizeof ctx->okDownEv);
  ctx->ringRecoilFill = 0.0;
  ctx->ringRecoilStartMs = 0u;
  ctx->ringRecoiling = 0;
  ctx->painelModoQueda = 0;
  ctx->painelAcaoMembroIdx = 0;
  ctx->focoRegua = 0;
  ctx->focoPergunta = 0;
  ctx->focoTrava = 0;
  memset(&ctx->focoPainel, 0, sizeof ctx->focoPainel);
  memset(&ctx->focoOpcoes, 0, sizeof ctx->focoOpcoes);
  f10_island_reset(&ctx->island);
  ctx->ilhaAvisoAtual = F10_AVISO_NENHUM;
  ctx->ilhaLarguraAtual = f10_rect_island_rest().w;
  ctx->ilhaLarguraAlvo = f10_rect_island_rest().w;
  ctx->ilhaTexto[0] = '\0';
  ctx->ilhaTextoAnt[0] = '\0';
  ctx->ilhaRostoUrl[0] = '\0';
  ctx->ilhaRostoNome[0] = '\0';
  ctx->ilhaIcone[0] = '\0';
  f10_m10_reset(&ctx->reconSpin);
  memset(ctx->chat, 0, sizeof ctx->chat);
  memset(ctx->chatHist, 0, sizeof ctx->chatHist);
  ctx->chatHistN = 0;
  ctx->pausaPedidaId[0] = '\0';
  ctx->pausaPedidaNome[0] = '\0';
  ctx->pausaPedidaAv[0] = '\0';
}

void f10_player_fechar(F10UiCtx *ctx) {
  if (!ctx) return;
  if (ctx->camada == F10_CAM_REACOES || ctx->camada == F10_CAM_PAINEL ||
      ctx->camada == F10_CAM_SAIR || ctx->camada == F10_CAM_PAUSA_PEDIDA ||
      ctx->camada == F10_CAM_TRAVA) {
    ctx->camada = F10_CAM_NADA;
  }
  f10_player_init(ctx);
}

void f10_player_cancelar_pressao_foco(F10UiCtx *ctx) {
  if (!ctx) return;
  f10_press_cancel(&ctx->okPress);
  ctx->ringRecoiling = 0;
  ctx->ringRecoilFill = 0.0;
}

double f10_player_anel_carga(const F10UiCtx *ctx, uint64_t agoraMs, double *alphaOut) {
  if (alphaOut) *alphaOut = 0.0;
  if (!ctx) return 0.0;
  if (ctx->okPress.active) {
    double fill = f10_m8_ring_hold(&ctx->okPress, agoraMs);
    if (alphaOut) *alphaOut = (fill > 0.0) ? 1.0 : 0.0;
    return fill;
  }
  if (ctx->surfRegua.active && ctx->surfRegua.open) {
    double a = f10_m8_ring_tray_alpha(ctx->surfRegua.last.g);
    if (alphaOut) *alphaOut = a;
    return (a > 0.001) ? 1.0 : 0.0;
  }
  if (ctx->ringRecoiling) {
    double elapsed = agoraMs >= ctx->ringRecoilStartMs
                     ? (double)(agoraMs - ctx->ringRecoilStartMs) : 0.0;
    double fill = f10_m8_ring_recoil(ctx->ringRecoilFill, elapsed, ctx->reduzido);
    if (alphaOut) *alphaOut = (fill > 0.001) ? 1.0 : 0.0;
    return fill;
  }
  return 0.0;
}

int f10_player_suprime_plrilha(const F10UiCtx *ctx) {
  if (!ctx) return 0;
  if (ctx->camada == F10_CAM_REACOES || ctx->camada == F10_CAM_PAINEL ||
      ctx->camada == F10_CAM_SAIR || ctx->camada == F10_CAM_PAUSA_PEDIDA ||
      ctx->camada == F10_CAM_TRAVA) {
    return 1;
  }
  if (ctx->surfRegua.active || ctx->surfPainel.active ||
      ctx->surfPergunta.active || ctx->surfTrava.active ||
      ctx->surfIlha.active || ctx->ilhaAvisoAtual != F10_AVISO_NENHUM) {
    return 1;
  }
  return 0;
}

int f10_player_abrir_regua(F10UiCtx *ctx, uint64_t agoraMs) {
  if (!ctx) return 0;
  f10_press_cancel(&ctx->okPress);
  ctx->ringRecoiling = 0;
  ctx->camada = F10_CAM_REACOES;
  ctx->camadaVisual = F10_CAM_REACOES;
  ctx->focoRegua = 0; /* Foco inicial canonico em coracao (P-02 / P-21) */
  f10_surf_open(&ctx->surfRegua, agoraMs);
  f10_open_guard_begin_open(&ctx->navGuard);
  (void)f10_surf_eval(&ctx->surfRegua, agoraMs, ctx->reduzido);
  return 1;
}

int f10_player_abrir_painel(F10UiCtx *ctx, uint64_t agoraMs, int modoQueda) {
  const JsMotor *m = juntos_motor();
  F10FocusItem items[F10P_PAINEL_MAX_ITENS];
  int n = 0;
  if (!ctx) return 0;
  f10_player_cancelar_pressao_foco(ctx);
  ctx->painelModoQueda = modoQueda ? 1 : 0;
  ctx->painelAcaoMembroIdx = 0;
  ctx->camada = F10_CAM_PAINEL;
  ctx->camadaVisual = F10_CAM_PAINEL;
  memset(&ctx->focoPainel, 0, sizeof ctx->focoPainel);
  if (ctx->painelModoQueda) {
    ctx->focoPainel.valid = 1;
    ctx->focoPainel.kind = F10_FK_ACTION;
    ctx->focoPainel.action_id = F10_ACT_TENTAR_NOVO;
    (void)f10p_painel_resolver_foco(ctx, m, items, &n);
  } else if (m && m->temSala && m->eu[0]) {
    ctx->focoPainel.valid = 1;
    ctx->focoPainel.kind = F10_FK_MEMBER;
    ctx->focoPainel.action_id = F10_ACT_NONE;
    f10_focus_copy_str(ctx->focoPainel.member_id, sizeof ctx->focoPainel.member_id, m->eu);
    (void)f10p_painel_resolver_foco(ctx, m, items, &n);
  }
  f10_surf_open(&ctx->surfPainel, agoraMs);
  f10_open_guard_begin_open(&ctx->navGuard);
  (void)f10_surf_eval(&ctx->surfPainel, agoraMs, ctx->reduzido);
  return 1;
}

void f10_player_perguntar_sair(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  (void)m;
  if (!ctx) return;
  f10_player_cancelar_pressao_foco(ctx);
  ctx->camada = F10_CAM_SAIR;
  ctx->camadaVisual = F10_CAM_SAIR;
  ctx->focoPergunta = 0; /* Foco inicial seguro em "Ficar" (P-05 / P-07) */
  f10_surf_open(&ctx->surfPergunta, agoraMs);
  f10_open_guard_begin_open(&ctx->navGuard);
  (void)f10_surf_eval(&ctx->surfPergunta, agoraMs, ctx->reduzido);
}

void f10_player_perguntar_pausa(F10UiCtx *ctx, const char *quemId, const char *quemNome,
                                const char *rostoUrl, uint64_t agoraMs) {
  if (!ctx) return;
  f10_player_cancelar_pressao_foco(ctx);
  snprintf(ctx->pausaPedidaId, sizeof ctx->pausaPedidaId, "%s", quemId ? quemId : "");
  snprintf(ctx->pausaPedidaNome, sizeof ctx->pausaPedidaNome, "%s",
           (quemNome && quemNome[0]) ? quemNome : "?");
  snprintf(ctx->pausaPedidaAv, sizeof ctx->pausaPedidaAv, "%s", rostoUrl ? rostoUrl : "");
  ctx->camada = F10_CAM_PAUSA_PEDIDA;
  ctx->camadaVisual = F10_CAM_PAUSA_PEDIDA;
  ctx->focoPergunta = 0; /* Foco inicial seguro em "Continuar" (P-06 T33) */
  f10_surf_open(&ctx->surfPergunta, agoraMs);
  f10_open_guard_begin_open(&ctx->navGuard);
  (void)f10_surf_eval(&ctx->surfPergunta, agoraMs, ctx->reduzido);
}

void f10_player_on_evento(F10UiCtx *ctx, const JsMotor *m, const JsEvento *ev, uint64_t agoraMs) {
  int souEu, inf;
  char txt[220];
  const char *nome;
  const char *av;

  if (!ctx || !ev) return;
  souEu = (m && ev->quem[0] && !strcmp(ev->quem, m->eu));
  inf = f10p_eh_infantil(m);
  nome = ev->nome[0] ? ev->nome : (ev->txt[0] && ev->tipo == JSV_AVISO ? ev->txt : f10p_nome_membro(m, ev->quem, "?"));
  av = f10p_av_membro(m, ev->quem);

  switch (ev->tipo) {
    case JSV_REACAO: {
      char ic[40];
      snprintf(ic, sizeof ic, "jt_%s", ev->k);
      f10p_chat_inserir(ctx, m, F10_MSG_REACTION, ev->quem, ic, NULL,
                        agoraMs, (uint64_t)F10_M7_LIFE_REACT_MS);
      break;
    }
    case JSV_FRASE:
      /* P-20/P-21: bloqueio infantil tambem no despacho/recebimento de evento. */
      if (!f10_kids_allow_display(inf, F10_MSG_PHRASE)) break;
      f10p_chat_inserir(ctx, m, F10_MSG_PHRASE, ev->quem, NULL, f10p_frase_rotulo(ev->k),
                        agoraMs, (uint64_t)F10_M7_LIFE_PHRASE_MS);
      break;
    case JSV_CHAT:
      if (!f10_kids_allow_display(inf, F10_MSG_CHAT)) break;
      f10p_chat_inserir(ctx, m, F10_MSG_CHAT, ev->quem, NULL, ev->txt,
                        agoraMs, (uint64_t)F10_M7_LIFE_CHAT_MS);
      /* P-04: com painel fechado, exibe mensagem como aviso da Ilha com rosto (sem capturar foco). */
      if (ctx->camada != F10_CAM_PAINEL && ev->txt[0]) {
        const char *autor = f10p_nome_membro(m, ev->quem, ev->nome);
        snprintf(txt, sizeof txt, "%s · %s", autor, ev->txt);
        f10p_ilha_disparar_toast(ctx, F10_AVISO_MSG, "p04_msg", "aj_message-square",
                                 av, autor, txt, agoraMs, (uint64_t)F10_M7_LIFE_CHAT_MS);
      }
      break;
    case JSV_PEDIR_PAUSA:
      if (f10p_sou_anfitriao(m)) {
        f10_player_perguntar_pausa(ctx, ev->quem, f10p_nome_membro(m, ev->quem, ev->txt),
                                   av, agoraMs);
      }
      break;
    case JSV_ACAO:
      if (souEu) break;
      txt[0] = '\0';
      if (!strcmp(ev->k, "pausa")) snprintf(txt, sizeof txt, i18n("%s pausou"), nome);
      else if (!strcmp(ev->k, "play")) snprintf(txt, sizeof txt, i18n("%s continuou"), nome);
      else if (!strcmp(ev->k, "proximo")) snprintf(txt, sizeof txt, i18n("%s foi para o próximo episódio"), nome);
      else if (!strcmp(ev->k, "seek")) {
        if (ev->n < 0) snprintf(txt, sizeof txt, i18n("%s voltou %d s"), nome, -ev->n);
        else snprintf(txt, sizeof txt, i18n("%s avançou %d s"), nome, ev->n);
      }
      if (txt[0]) {
        f10p_ilha_disparar_toast(ctx, F10_AVISO_MSG, "acao",
                                 !strcmp(ev->k, "pausa") ? "aj_pause" : "aj_play",
                                 av, nome, txt, agoraMs, 2500u);
      }
      break;
    case JSV_AVISO:
      if (!strcmp(ev->k, "esperando") && ev->n > 0) {
        /* N05 separado do toast de 4000 ms! */
        f10_n05_start(&ctx->island, agoraMs, ev->n, ev->quem, nome);
        snprintf(txt, sizeof txt, i18n("Esperando %s · %d s"), nome, ev->n);
        f10p_ilha_trocar(ctx, F10_AVISO_N05_ESPERA, "aj_clock", av, nome, txt, agoraMs);
      } else if (!strcmp(ev->k, "voltou") || !strcmp(ev->k, "seguindo")) {
        int eraN05 = f10_n05_member_returned(&ctx->island, ev->quem);
        if (!souEu) {
          if (!strcmp(ev->k, "voltou")) snprintf(txt, sizeof txt, i18n("%s voltou"), nome);
          else snprintf(txt, sizeof txt, i18n("%s continua carregando. A sala segue sem esperar."), nome);
          f10p_ilha_disparar_toast(ctx, F10_AVISO_MSG, ev->k, "aj_users", av, nome, txt, agoraMs, 3500u);
        }
        (void)eraN05;
      } else if (!strcmp(ev->k, "trava") || !strcmp(ev->k, "saiu")) {
        (void)f10_n05_member_returned(&ctx->island, ev->quem);
        if (!souEu) {
          /* P-22 (T41): membro barrado pela trava sai -> aviso da Ilha com rosto, sem foco. */
          snprintf(txt, sizeof txt, i18n("%s saiu da sala"), nome);
          f10p_ilha_disparar_toast(ctx, F10_AVISO_TRAVA_SAIU, "p22_saiu", "aj_log-out",
                                   av, nome, txt, agoraMs, 4000u);
        }
      } else if (!strcmp(ev->k, "removido")) {
        if (souEu) {
          f10p_ilha_disparar_toast(ctx, F10_AVISO_MSG, "removido", "aj_user-x",
                                   "", "", i18n("Você foi removido da sala"), agoraMs, 4000u);
        } else {
          snprintf(txt, sizeof txt, i18n("%s saiu da sala"), nome);
          f10p_ilha_disparar_toast(ctx, F10_AVISO_MSG, "saiu", "aj_user-x",
                                   av, nome, txt, agoraMs, 3500u);
        }
      } else if (!strcmp(ev->k, "ausente") && ev->n > 0) {
        const JsMembro *aus = (m && ev->quem[0]) ? jsm_membro(m, ev->quem) : NULL;
        if (aus && aus->anf) {
          /* P-14 N02: anfitriao saiu -> contagem regressiva (nao transfere antes da confirmacao). */
          int paraMim = (m && m->sala.proximoAnf[0] && !strcmp(m->sala.proximoAnf, m->eu)) ? 1 : 0;
          f10_n02_start(&ctx->island, agoraMs, ev->n, nome, m ? m->sala.proximoAnf : "", paraMim);
          snprintf(txt, sizeof txt, i18n("%s saiu · o controle passa para você em %d s"), nome, ev->n);
          f10p_ilha_trocar(ctx, F10_AVISO_N02_CONTROLE, "aj_crown", av, nome, txt, agoraMs);
        } else if (!souEu) {
          snprintf(txt, sizeof txt, i18n("%s saiu por um momento"), nome);
          f10p_ilha_disparar_toast(ctx, F10_AVISO_MSG, "ausente", "aj_users", av, nome, txt, agoraMs, 3500u);
        }
      } else if (!strcmp(ev->k, "anfitriao")) {
        /* P-15: posse confirmada pelo servidor! */
        f10_n02_confirm_ownership(&ctx->island, souEu ? 1 : 0);
        if (souEu) {
          f10_toast_start(&ctx->island, agoraMs, 4000u, "n02_posse");
          f10p_ilha_trocar(ctx, F10_AVISO_N02_POSSE, "aj_crown", "", "",
                           i18n("Você controla a sala"), agoraMs);
        } else {
          snprintf(txt, sizeof txt, i18n("Agora %s controla"), nome);
          f10p_ilha_disparar_toast(ctx, F10_AVISO_MSG, "anfitriao", "aj_crown", av, nome, txt, agoraMs, 3500u);
        }
      } else if (!strcmp(ev->k, "entrou") && !souEu) {
        snprintf(txt, sizeof txt, i18n("%s entrou"), nome);
        f10p_ilha_disparar_toast(ctx, F10_AVISO_MSG, "entrou", "aj_users", av, nome, txt, agoraMs, 3500u);
      }
      break;
    case JSV_SINCRONIZANDO:
      f10p_ilha_disparar_toast(ctx, F10_AVISO_MSG, "sync", "aj_refresh-cw",
                               "", "", i18n("Sincronizando…"), agoraMs, 1500u);
      break;
    default:
      break;
  }
}

void f10_player_atualizar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs, float dt) {
  int red;
  if (!ctx) return;
  ctx->agoraMs = agoraMs;
  ctx->dt = dt;
  ctx->vidro = f10p_vidro(ctx);
  red = f10p_reduzido(ctx);
  ctx->reduzido = red;

  /* M8: verifica se pressao de OK atingiu 500 ms no tick (499/500/501 ms). */
  if (ctx->okPress.active && ctx->camada == F10_CAM_NADA) {
    F10Action act = f10_press(&ctx->okPress, agoraMs, 0);
    if (act == F10_TRAY) {
      (void)f10_player_abrir_regua(ctx, agoraMs);
    }
  }

  /* M8 recuo do anel apos toque curto (120 ms; 0 no reduzido). */
  if (ctx->ringRecoiling) {
    double elapsed = agoraMs >= ctx->ringRecoilStartMs
                     ? (double)(agoraMs - ctx->ringRecoilStartMs) : 0.0;
    if (f10_m8_ring_recoil(ctx->ringRecoilFill, elapsed, red) <= 0.001) {
      ctx->ringRecoiling = 0;
      ctx->ringRecoilFill = 0.0;
    }
  }

  /* P-23 Trava bloqueada ativa no motor: abre camada Trava se fechada ou fecha se limpa (Codex P1-5). */
  if (ctx->camada != F10_CAM_TRAVA &&
      juntos_trava_bloqueado(NULL, 0u, NULL, NULL, NULL, 0u) &&
      !f10_trava_license_allows_play(1, juntos_trava_pode_reproduzir())) {
    ctx->camada = F10_CAM_TRAVA;
    ctx->camadaVisual = F10_CAM_TRAVA;
    ctx->focoTrava = 0; /* 1a acao segura "Pedir licenca a <Nome>" */
    f10_surf_open(&ctx->surfTrava, agoraMs);
    f10_open_guard_begin_open(&ctx->navGuard);
  } else if (ctx->camada == F10_CAM_TRAVA &&
             !juntos_trava_bloqueado(NULL, 0u, NULL, NULL, NULL, 0u)) {
    (void)f10_surf_close(&ctx->surfTrava, agoraMs, red);
    f10_open_guard_begin_close(&ctx->navGuard);
    ctx->camada = F10_CAM_NADA;
    ctx->camadaVisual = F10_CAM_NADA;
  }

  /* Avalia superficies e esvazia eventual direcao enfileirada na abertura (q7 / q4 reduzido). */
  if (ctx->surfRegua.active) {
    F10Frame fr = f10_surf_eval(&ctx->surfRegua, agoraMs, red);
    if (ctx->camada == F10_CAM_REACOES) {
      int maxN = f10_tray_item_count(f10p_eh_infantil(m));
      F10Dir qd = f10_open_guard_flush(&ctx->navGuard, &fr);
      if (ctx->focoRegua >= maxN) ctx->focoRegua = maxN - 1;
      if (ctx->focoRegua < 0) ctx->focoRegua = 0;
      if (qd == F10_DIR_LEFT && ctx->focoRegua > 0) ctx->focoRegua--;
      else if (qd == F10_DIR_RIGHT && ctx->focoRegua + 1 < maxN) ctx->focoRegua++;
    }
  }
  if (ctx->surfPainel.active) {
    F10Frame fr = f10_surf_eval(&ctx->surfPainel, agoraMs, red);
    if (ctx->camada == F10_CAM_PAINEL) {
      F10Dir qd = f10_open_guard_flush(&ctx->navGuard, &fr);
      if (qd != F10_DIR_NONE) f10p_painel_aplicar_dir(ctx, m, qd);
    }
  }
  if (ctx->surfPergunta.active) {
    F10Frame fr = f10_surf_eval(&ctx->surfPergunta, agoraMs, red);
    if (ctx->camada == F10_CAM_SAIR || ctx->camada == F10_CAM_PAUSA_PEDIDA) {
      F10Dir qd = f10_open_guard_flush(&ctx->navGuard, &fr);
      if (qd == F10_DIR_LEFT) ctx->focoPergunta = 0;
      else if (qd == F10_DIR_RIGHT) ctx->focoPergunta = 1;
    }
  }
  if (ctx->surfTrava.active) {
    F10Frame fr = f10_surf_eval(&ctx->surfTrava, agoraMs, red);
    if (ctx->camada == F10_CAM_TRAVA) {
      F10Dir qd = f10_open_guard_flush(&ctx->navGuard, &fr);
      if (qd == F10_DIR_UP && ctx->focoTrava > 0) ctx->focoTrava--;
      else if (qd == F10_DIR_DOWN && ctx->focoTrava < 2) ctx->focoTrava++;
    }
  }

  /* Ilha unificada (N05 / N02 / P-08..P-10 / P-16 / P-22 / P-04) e Chat M7 */
  f10p_ilha_atualizar(ctx, m, agoraMs, dt);
  f10p_chat_atualizar(ctx, m, agoraMs, dt);
}

int f10_player_evento(F10UiCtx *ctx, const JsMotor *m, const SDL_Event *e, uint64_t agoraMs) {
  SDL_Keycode k;
  int red;

  if (!ctx || !e) return 0;
  red = f10p_reduzido(ctx);
  ctx->reduzido = red;
  ctx->agoraMs = agoraMs;

  /* Perda de foco da janela cancela pressao de OK (M8) e nao consome o evento de janela. */
  if (e->type == SDL_WINDOWEVENT &&
      (e->window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
       e->window.event == SDL_WINDOWEVENT_HIDDEN ||
       e->window.event == SDL_WINDOWEVENT_MINIMIZED)) {
    f10_player_cancelar_pressao_foco(ctx);
    return 0;
  }

  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  k = e->key.keysym.sym;

  /* 1. Sem camada ativa sobre o player: OK curto/500ms, CH+ painel, Voltar pergunta, OK em P-10. */
  if (ctx->camada == F10_CAM_NADA) {
    if (!f10p_no_player(ctx) || ctx->lobbyAberto) return 0;
    if (f10p_osd_visivel(ctx)) {
      f10_player_cancelar_pressao_foco(ctx);
      return 0;
    }

    if (f10p_eh_ok(k)) {
      /* P-10: OK no aviso de queda abre P-11 imediatamente (sem iniciar segurar OK). */
      if (ctx->ilhaAvisoAtual == F10_AVISO_CAIU || juntos_conexao_caiu()) {
        if (e->type == SDL_KEYDOWN && !e->key.repeat) {
          (void)f10_player_abrir_painel(ctx, agoraMs, 1);
          return 1;
        }
        return 1;
      }
      if (e->type == SDL_KEYDOWN) {
        if (!e->key.repeat && !ctx->okPress.active) {
          ctx->okDownEv = *e;
          ctx->ringRecoiling = 0;
        }
        f10_down(&ctx->okPress, agoraMs, e->key.repeat ? 1 : 0);
        return 1;
      }
      /* SDL_KEYUP */
      {
        double fillAntes = f10_m8_ring_hold(&ctx->okPress, agoraMs);
        F10Action act = f10_press(&ctx->okPress, agoraMs, 1);
        if (act == F10_TRAY) {
          /* Aos >= 500 ms abre regua e consome a soltura (nao manda coracao!). */
          (void)f10_player_abrir_regua(ctx, agoraMs);
          return 1;
        }
        if (act == F10_SHORT) {
          ctx->ringRecoilFill = fillAntes;
          ctx->ringRecoilStartMs = agoraMs;
          ctx->ringRecoiling = (!red && fillAntes > 0.001) ? 1 : 0;
          if (ctx->host.encaminhar_ok_curto) {
            ctx->host.encaminhar_ok_curto(ctx->host.u, &ctx->okDownEv);
          } else {
            player_evento(&ctx->okDownEv);
          }
          return 1;
        }
        return 0;
      }
    }

    if (e->type == SDL_KEYDOWN && !e->key.repeat) {
      if (f10p_eh_ch_up(e)) {
        (void)f10_player_abrir_painel(ctx, agoraMs, juntos_conexao_caiu());
        return 1;
      }
      if (nv_tecla_voltar(e)) {
        f10_player_perguntar_sair(ctx, m, agoraMs);
        return 1;
      }
    }
    return 0;
  }

  /* 2. Uma camada do player esta ativa: consome KEYUP (descarta soltura que abriu a regua!). */
  if (e->type == SDL_KEYUP) return 1;

  /* 3. Despacho por camada ativa com F10OpenGuard (<=1 direcao, descarta OK, Back reverte). */
  switch (ctx->camada) {
    case F10_CAM_REACOES: {
      F10Frame fr = f10_surf_eval(&ctx->surfRegua, agoraMs, red);
      int inf = f10p_eh_infantil(m);
      int maxN = f10_tray_item_count(inf);
      F10Dir dir = f10p_dir_de_tecla(k);
      F10InputKind ik = nv_tecla_voltar(e) ? F10_IN_BACK
                      : f10p_eh_ok(k) ? F10_IN_OK
                      : (dir != F10_DIR_NONE) ? F10_IN_DIR : F10_IN_NONE;
      F10GuardResult gr;
      if (e->key.repeat && ik != F10_IN_DIR) return 1;
      gr = f10_open_guard_input(&ctx->navGuard, &fr, ik, dir);
      if (gr == F10_GR_REVERT_CLOSE) {
        (void)f10_surf_close(&ctx->surfRegua, agoraMs, red);
        ctx->camada = F10_CAM_NADA;
        return 1;
      }
      if (gr != F10_GR_DELIVER_NOW) return 1;

      if (ik == F10_IN_BACK) {
        (void)f10_surf_close(&ctx->surfRegua, agoraMs, red);
        f10_open_guard_begin_close(&ctx->navGuard);
        ctx->camada = F10_CAM_NADA;
      } else if (dir == F10_DIR_LEFT) {
        if (ctx->focoRegua >= maxN) ctx->focoRegua = maxN - 1;
        if (ctx->focoRegua > 0) ctx->focoRegua--;
      } else if (dir == F10_DIR_RIGHT) {
        if (ctx->focoRegua < 0) ctx->focoRegua = 0;
        if (ctx->focoRegua + 1 < maxN) ctx->focoRegua++;
        else if (ctx->focoRegua >= maxN) ctx->focoRegua = maxN - 1;
      } else if (ik == F10_IN_OK) {
        if (ctx->focoRegua >= 0 && ctx->focoRegua < F10_UI_REACOES_N) {
          if (f10_kids_allow_send(inf, F10_MSG_REACTION) && m) {
            (void)jsm_reacao((JsMotor *)m, f10_ui_reacao_chave(ctx->focoRegua));
          }
        } else if (ctx->focoRegua >= F10_UI_REACOES_N &&
                   ctx->focoRegua < F10_UI_REACOES_N + F10_UI_FRASES_N) {
          /* P-20/P-21: bloqueio infantil tambem no despacho! */
          if (f10_kids_allow_send(inf, F10_MSG_PHRASE) && m) {
            (void)jsm_frase((JsMotor *)m, f10_ui_frase_chave(ctx->focoRegua - F10_UI_REACOES_N));
          }
        }
        (void)f10_surf_close(&ctx->surfRegua, agoraMs, red);
        f10_open_guard_begin_close(&ctx->navGuard);
        ctx->camada = F10_CAM_NADA;
      }
      return 1;
    }

    case F10_CAM_PAINEL: {
      F10Frame fr = f10_surf_eval(&ctx->surfPainel, agoraMs, red);
      F10Dir dir = f10p_dir_de_tecla(k);
      int fechaCanal = !e->key.repeat && (f10p_eh_ch_up(e) || f10p_eh_ch_down(e));
      F10InputKind ik = (nv_tecla_voltar(e) || fechaCanal) ? F10_IN_BACK
                      : f10p_eh_ok(k) ? F10_IN_OK
                      : (dir != F10_DIR_NONE) ? F10_IN_DIR : F10_IN_NONE;
      F10GuardResult gr;
      if (e->key.repeat && ik != F10_IN_DIR) return 1;
      gr = f10_open_guard_input(&ctx->navGuard, &fr, ik, dir);
      if (gr == F10_GR_REVERT_CLOSE) {
        (void)f10_surf_close(&ctx->surfPainel, agoraMs, red);
        ctx->camada = F10_CAM_NADA;
        return 1;
      }
      if (gr != F10_GR_DELIVER_NOW) return 1;

      if (ik == F10_IN_BACK) {
        (void)f10_surf_close(&ctx->surfPainel, agoraMs, red);
        f10_open_guard_begin_close(&ctx->navGuard);
        ctx->camada = F10_CAM_NADA;
      } else if (ik == F10_IN_DIR) {
        f10p_painel_aplicar_dir(ctx, m, dir);
      } else if (ik == F10_IN_OK) {
        f10p_painel_executar(ctx, m, agoraMs);
      }
      return 1;
    }

    case F10_CAM_SAIR:
    case F10_CAM_PAUSA_PEDIDA: {
      F10Frame fr = f10_surf_eval(&ctx->surfPergunta, agoraMs, red);
      F10Dir dir = f10p_dir_de_tecla(k);
      F10InputKind ik = nv_tecla_voltar(e) ? F10_IN_BACK
                      : f10p_eh_ok(k) ? F10_IN_OK
                      : (dir != F10_DIR_NONE) ? F10_IN_DIR : F10_IN_NONE;
      F10GuardResult gr;
      int ehPausa = (ctx->camada == F10_CAM_PAUSA_PEDIDA);
      if (e->key.repeat && ik != F10_IN_DIR) return 1;
      gr = f10_open_guard_input(&ctx->navGuard, &fr, ik, dir);
      if (gr == F10_GR_REVERT_CLOSE) {
        (void)f10_surf_close(&ctx->surfPergunta, agoraMs, red);
        ctx->camada = F10_CAM_NADA;
        return 1;
      }
      if (gr != F10_GR_DELIVER_NOW) return 1;

      if (ik == F10_IN_BACK) {
        /* P-05..P-07: Voltar mantem sessao / reproducao (equivale a Ficar / Continuar). */
        (void)f10_surf_close(&ctx->surfPergunta, agoraMs, red);
        f10_open_guard_begin_close(&ctx->navGuard);
        ctx->camada = F10_CAM_NADA;
      } else if (dir == F10_DIR_LEFT) {
        ctx->focoPergunta = 0;
      } else if (dir == F10_DIR_RIGHT) {
        ctx->focoPergunta = 1;
      } else if (ik == F10_IN_OK) {
        if (ctx->focoPergunta == 1) {
          if (ehPausa) {
            (void)juntos_ao_alternar(1); /* Pausar para todos */
          } else {
            if (f10p_sou_anfitriao(m) && m && m->temSala && m->sala.n <= 1) (void)juntos_encerrar();
            juntos_sair();
            ctx->pediuFecharPlayer = 1;
          }
        }
        (void)f10_surf_close(&ctx->surfPergunta, agoraMs, red);
        f10_open_guard_begin_close(&ctx->navGuard);
        ctx->camada = F10_CAM_NADA;
      }
      return 1;
    }

    case F10_CAM_TRAVA: {
      F10Frame fr = f10_surf_eval(&ctx->surfTrava, agoraMs, red);
      F10Dir dir = f10p_dir_de_tecla(k);
      F10InputKind ik = nv_tecla_voltar(e) ? F10_IN_BACK
                      : f10p_eh_ok(k) ? F10_IN_OK
                      : (dir != F10_DIR_NONE) ? F10_IN_DIR : F10_IN_NONE;
      F10GuardResult gr;
      if (e->key.repeat && ik != F10_IN_DIR) return 1;
      gr = f10_open_guard_input(&ctx->navGuard, &fr, ik, dir);
      if (gr == F10_GR_REVERT_CLOSE) {
        (void)f10_surf_close(&ctx->surfTrava, agoraMs, red);
        ctx->camada = F10_CAM_NADA;
        return 1;
      }
      if (gr != F10_GR_DELIVER_NOW) return 1;

      if (ik == F10_IN_BACK) {
        juntos_trava_limpar();
        ctx->pediuFecharPlayer = 1;
        (void)f10_surf_close(&ctx->surfTrava, agoraMs, red);
        f10_open_guard_begin_close(&ctx->navGuard);
        ctx->camada = F10_CAM_NADA;
      } else if ((dir == F10_DIR_UP || dir == F10_DIR_LEFT) && ctx->focoTrava > 0) {
        ctx->focoTrava--;
      } else if ((dir == F10_DIR_DOWN || dir == F10_DIR_RIGHT) && ctx->focoTrava < 2) {
        ctx->focoTrava++;
      } else if (ik == F10_IN_OK) {
        if (ctx->focoTrava == 0) {
          /* P-23: pedir licenca NUNCA libera reproducao antes da resposta! */
          if (f10_trava_license_allows_play(1, juntos_trava_pode_reproduzir())) {
            juntos_trava_limpar();
            (void)f10_surf_close(&ctx->surfTrava, agoraMs, red);
            f10_open_guard_begin_close(&ctx->navGuard);
            ctx->camada = F10_CAM_NADA;
          } else {
            juntos_trava_pedir_licenca();
            f10p_ilha_disparar_toast(ctx, F10_AVISO_MSG, "trava_lic", "aj_send",
                                     "", "", i18n("Pedido de licença enviado"), agoraMs, 4000u);
          }
        } else if (ctx->focoTrava == 1) {
          char imdb[24] = "", dono[64] = "";
          int t = 0, ep = 0;
          (void)juntos_trava_bloqueado(imdb, sizeof imdb, &t, &ep, dono, sizeof dono);
          if (ctx->host.abrir_trava) ctx->host.abrir_trava(ctx->host.u, imdb, t, ep, dono);
        } else {
          juntos_trava_limpar();
          ctx->pediuFecharPlayer = 1;
          (void)f10_surf_close(&ctx->surfTrava, agoraMs, red);
          f10_open_guard_begin_close(&ctx->navGuard);
          ctx->camada = F10_CAM_NADA;
        }
      }
      return 1;
    }

    default:
      return 0;
  }
}

void f10_player_desenhar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs) {
  double ringFill, ringAlpha = 0.0;
  if (!ctx) return;

  f10p_ptr_ctx = ctx;
  f10p_ptr_m = m;
  f10p_ptr_agora = agoraMs;

  /* 1. Chat M7 a direita (y=131 fechada, y=147 com regua aberta), sem superficie. */
  if (ctx->camada != F10_CAM_PAINEL && ctx->camada != F10_CAM_TRAVA) {
    f10p_chat_desenhar(ctx, m, agoraMs);
  }

  /* 2. P-17: anel de carga em volta do avatar na Ilha (sem barra legada em y=1010!). */
  ringFill = f10_player_anel_carga(ctx, agoraMs, &ringAlpha);
  if (ringFill > 0.001 && ringAlpha > 0.001) {
    GfxRect anel = { 1810.0f, 41.0f, 44.0f, 44.0f };
    f10p_anel_tok(anel, 0.5f, 3.0f, NV_C_GLASS_DIVIDER, (float)ringAlpha);
    gfx_arco(anel, 3.0f, 0.0f, (float)ringFill,
             GFX_TOK_RGB(NV_C_TEXT_PRIMARY), (float)ringAlpha);
  }

  /* 3. Aviso unificado da Ilha (M9 / N05 / N02 / P-08..P-10 / P-16 / P-22 / P-04). */
  f10p_ilha_desenhar(ctx, agoraMs);

  /* 4. Superficies ativas do player (1 camada com foco por vez). */
  f10p_desenhar_regua(ctx, m);
  f10p_desenhar_painel(ctx, m);
  f10p_desenhar_pergunta(ctx, m);
  f10p_desenhar_trava(ctx);
}

#endif /* NV_JUNTOSUI_PLAYER_INC */
