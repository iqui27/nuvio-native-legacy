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
#include "relogiocap.h"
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

/* Icone girado em volta do centro (voltas em sentido horario). */
static void f10p_icone_girado(GfxRect r, const char *nome, float voltas, uint32_t tok, float aMult) {
  if (voltas != 0.0f) gfx_girar(voltas * 6.2831853f, r.x + r.w * 0.5f, r.y + r.h * 0.5f);
  f10p_icone_tok(r, nome, tok, aMult);
  if (voltas != 0.0f) gfx_sem_girar();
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

/* juntos_mov.h e so conta e nao inclui o desenho: os numeros da capsula de la
 * tem de ser os de relogiocap.h. */
_Static_assert((int)REL_W == 155 && (int)REL_H == 56 && (int)REL_TOPO == 35, "f10_rect_island_rest != relogiocap.h");
/* Da borda direita da superficie ate o fio que separa o texto da hora. */
#define F10P_REL_BLOCO (REL_PAD + REL_COLA + REL_VAGA)
#define F10P_REL_SEP   (F10P_REL_BLOCO + REL_GAP + 1.0f)
/* O `y` do relogio (20 acima da linha dele) numa superficie que vira folha. */
static inline float f10p_rel_y(float topo) { return rel_linha_de(topo, REL_TOPO) - 20.0f; }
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

/* O aviso do N02 guarda so o nome de quem saiu; o rosto vem do membro com esse nome. */
static const char *f10p_av_nome(const JsMotor *m, const char *nome) {
  int i;
  if (!m || !m->temSala || !nome || !nome[0]) return "";
  for (i = 0; i < m->sala.n; i++) {
    if (!strcmp(m->sala.m[i].nome, nome)) return m->sala.m[i].av;
  }
  return "";
}

static int f10p_prox_espera(const JsMotor *m) {
  int cur = (m && m->temSala && m->sala.espera > 0) ? m->sala.espera : 20;
  return cur == 20 ? 60 : (cur == 60 ? 10 : 20);
}

/* O que nasce da hora fica no canto dela; o resto, no meio. */
static F10Rect f10p_canto(const F10UiCtx *ctx, F10Rect r) {
  r.x += ctx->cantoX;
  r.y += ctx->cantoY;
  return r;
}
static float f10p_rel_y_canto(const F10UiCtx *ctx, float topo) {
  return f10p_rel_y(topo - ctx->cantoY) + ctx->cantoY;
}

static GfxRect f10p_tela_rect(const F10UiCtx *ctx) {
  float ox = ctx ? ctx->origemX : 0.0f;
  float oy = ctx ? ctx->origemY : 0.0f;
  return (GfxRect){ -ox, -oy, 1920.0f + ox * 2.0f, 1080.0f + oy * 2.0f };
}

/* Desenha casca de superficie (Folha ou Pergunta) respeitando Vidro x Solido (sem blur no Solido). */
/* A caixa nasce da capsula da hora e volta a ela. Sem os controles na tela nao ha
 * capsula por baixo: ela acende ao sair do canto e apaga ao chegar, sem estalo. */
static float f10p_caixa_alfa(const F10UiCtx *ctx, F10Frame fr, int semCapsula) {
  float a = f10_caixa_alfa(fr, ctx->reduzido);
  if (semCapsula && !ctx->reduzido) a *= (float)f10_smoothstep(fr.g / 0.35);
  return a;
}

/* No canto a caixa tem o vidro da capsula e passa ao da folha enquanto cresce. */
static void f10p_vidro_caixa(GfxRect r, float raio, float a, float g) {
  float k = layout_tv_ativo() ? (float)f10_smoothstep(g / 0.5) : 1.0f;
  if (k < 1.0f) gfx_material_tv(r, raio, GFX_MAT_ILHA, a * (1.0f - k));   /* os dois inteiros somavam e escureciam no meio */
  gfx_vidro_folha(r, raio, a * k);
}

static void f10p_desenhar_casca(const F10UiCtx *ctx, GfxRect r, float raioPx,
                                float g, float veuA, float alpha) {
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
    f10p_vidro_caixa(r, raio, alpha, g);
    gfx_luz_canto(r, raio, 0.0f, 0.0f, 0.65f, 1.0f, 1.0f, 1.0f, 0.07f * alpha * fminf(1.0f, g));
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
    ctx->chatHistSaiu = ctx->chatHist[0];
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
static void f10p_chat_sombra(const F10UiCtx *ctx, float a) {
  const GfxRect r = { 1225.0f + ctx->cantoX, -165.0f + ctx->cantoY, 1010.0f, 650.0f };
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
  const float bordaDir = 1872.0f + ctx->cantoX;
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
  if (sombra > 0.01f) f10p_chat_sombra(ctx, sombra);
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
      lNome = txt_linha_corta(layout_tv_ativo() ? TXT_VOD_22B : TXT_PAPEL_BODY_L_STRONG, ln->nome,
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
                       GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255);
      celW = (float)lCel.w;
    }

    w = avD + (temNome ? gap + nomeW : 0.0f) + (temTxt ? gap + txtW : 0.0f) +
        (temIco ? gap + icoW : 0.0f) + (temCel ? gap + celW : 0.0f);
    x0 = bordaDir - w + (float)pose.dx;
    y = (float)ln->yCur + ctx->cantoY;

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
      uint32_t icTok = !strcmp(ln->icone, "jt_coracao") ? NV_C_PRESSURE_CRIT : NV_C_TEXT_PRIMARY;
      x += gap;
      f10p_icone_tok((GfxRect){ x, y + (avD - 24.0f) * 0.5f, 24.0f, 24.0f },
                     ln->icone, icTok, a);
      x += icoW;
    }
    if (temCel) {
      x += gap;
      txt_desenhar_alpha(lCel, x, y + (avD - (float)lCel.h) * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_88));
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
  /* P-04 a P-22: 22 | marca 24 | 14 | texto | 15 | fio 1 e o relogio. */
  (void)temRosto;
  w = 22.0 + 24.0 + 14.0 + (double)tl.w + 15.0 + (double)F10P_REL_SEP;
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
      snprintf(ctx->ilhaRostoUrlAnt, sizeof ctx->ilhaRostoUrlAnt, "%s", ctx->ilhaRostoUrl);
      snprintf(ctx->ilhaRostoNomeAnt, sizeof ctx->ilhaRostoNomeAnt, "%s", ctx->ilhaRostoNome);
      snprintf(ctx->ilhaIconeAnt, sizeof ctx->ilhaIconeAnt, "%s", ctx->ilhaIcone);
      ctx->ilhaTipoAnt = ctx->ilhaAvisoAtual;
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
      f10_surf_reset(&ctx->surfIlha);   /* a largura ja parte da que esta na tela */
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
      rUrl = f10p_av_nome(m, rNome);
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

/* Marca e frase de um aviso. `esq` e a borda da pilula ja aberta: o conteudo
 * nasce no lugar e a pilula, que ainda cresce, so o descobre. */
static void f10p_ilha_conteudo(const F10UiCtx *ctx, F10IlhaAvisoTipo tipo, const char *icone,
                               const char *rostoUrl, const char *rostoNome, const char *texto,
                               float esq, float sepX, uint64_t agoraMs, float a) {
  const float y = REL_TOPO + ctx->cantoY, h = REL_H, textoX = esq + 22.0f + 24.0f + 14.0f;
  /* No N05 a pilula tem largura fixa (453): a folga ate o fio cobre os digitos mais largos. */
  float maxTxtW = sepX - (tipo == F10_AVISO_N05_ESPERA ? 6.0f : 15.0f) - textoX;
  GfxRect marca = { esq + 22.0f, y + (h - 24.0f) * 0.5f, 24.0f, 24.0f };
  if (a <= 0.01f) return;

  if (tipo == F10_AVISO_RECONECTANDO) {
    /* P-08: as duas setas da prancha, girando no ritmo do M10 (paradas no reduzido). */
    F10Spinner sp = ctx->reconSpin;
    F10SpinnerPose spPose = f10_m10_step(&sp, 0.0, sp.frozen, sp.resolving, ctx->reduzido);
    f10p_icone_girado(marca, "aj_refresh-cw",
                      ctx->reduzido ? 0.0f : (float)spPose.start_turns, NV_C_GLASS_FG,
                      (float)spPose.ring_alpha * a);
  } else if (tipo == F10_AVISO_N02_POSSE) {
    /* P3 #5 (P-15): avatar do usuario no lugar da coroa verde (ref pMxHD.png). */
    const char *euNome = f10p_eu_avatar_nome(ctx, f10p_ptr_m, NULL);
    const char *euUrl = f10p_eu_avatar_url(ctx, f10p_ptr_m, NULL);
    f10p_desenhar_avatar_circulo(marca, euUrl, euNome, "nuvio:eu", 0, a);
  } else if (rostoNome[0] &&
             (tipo == F10_AVISO_N05_ESPERA || tipo == F10_AVISO_N02_CONTROLE || tipo == F10_AVISO_MSG ||
              tipo == F10_AVISO_TRAVA_SAIU || tipo == F10_AVISO_COMPANION)) {
    f10p_desenhar_avatar_circulo(marca, rostoUrl, rostoNome, rostoNome, 1, a);
  } else {
    uint32_t icTok = tipo == F10_AVISO_CAIU ? NV_C_PRESSURE_CRIT
                   : tipo == F10_AVISO_RECONECTADO ? NV_C_PRESSURE_OK
                   : NV_C_GLASS_FG;
    f10p_icone_tok(marca, icone[0] ? icone : "aj_users", icTok, a);
  }

  /* M11 N05: 453x64 em x1419, 2 digitos tabulares fixos e nome truncado ANTES dos segundos! */
  if (tipo == F10_AVISO_N05_ESPERA && ctx->island.n05_active && maxTxtW > 40.0f) {
    uint64_t seg = f10_n05_seconds(&ctx->island, agoraMs);
    char pref[128], segBuf[24], refSeg[24];
    TxtLinha lRef, lSeg, lDot, lPref;
    float segBoxW, prefMaxW, dx;
    const float vao = 6.0f;
    snprintf(refSeg, sizeof refSeg, i18n("%d s"), 88);
    lRef = txt_linha(TXT_PAPEL_BODY, refSeg, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    segBoxW = (float)lRef.w + 2.0f;
    snprintf(segBuf, sizeof segBuf, i18n("%d s"), (int)seg);
    lSeg = txt_linha(TXT_PAPEL_BODY, segBuf, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    lDot = txt_linha(TXT_PAPEL_BODY, "·", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    snprintf(pref, sizeof pref, i18n("Esperando %s"),
             ctx->island.n05_member_name[0] ? ctx->island.n05_member_name : "?");
    prefMaxW = maxTxtW - segBoxW - (float)lDot.w - 2.0f * vao;
    if (prefMaxW < 40.0f) prefMaxW = 40.0f;
    lPref = txt_linha_corta(TXT_PAPEL_BODY, pref, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, prefMaxW);
    txt_desenhar_alpha(lPref, textoX, y + (h - (float)lPref.h) * 0.5f, a);
    dx = textoX + (float)lPref.w + vao;
    txt_desenhar_alpha(lDot, dx, y + (h - (float)lDot.h) * 0.5f, a);
    dx += (float)lDot.w + vao;
    txt_desenhar_alpha(lSeg, dx, y + (h - (float)lSeg.h) * 0.5f, a);
  } else if (maxTxtW > 20.0f) {
    /* P-10: na queda so o icone e vermelho; a frase fica branca. */
    f10p_texto_tok(TXT_PAPEL_BODY, texto, textoX, y + 15.0f, NV_C_GLASS_FG, a, maxTxtW + 2.0f);
  }
}

static void f10p_ilha_desenhar(const F10UiCtx *ctx, uint64_t agoraMs) {
  F10Frame fr;
  double wCur;
  GfxRect r;
  int vid, trocando;
  float alpha;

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
  trocando = ctx->ilhaTextoAnt[0] && ctx->surfIlha.open;
  alpha = trocando ? 1.0f : f10p_caixa_alfa(ctx, fr, !f10p_osd_visivel(ctx));

  vid = f10p_vidro(ctx);
  r = (GfxRect){ (float)(1872.0 - wCur) + ctx->cantoX, REL_TOPO + ctx->cantoY, (float)wCur, REL_H };
  gfx_sombra_caixa(r, REL_H * 0.5f, 0.0f, 6.0f, 18.0f,
                   f10p_pack_rgba(0, 0, 0, (int)((vid ? 150.0f : 190.0f) * alpha)));
  if (vid) {
    int rim = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    f10p_vidro_caixa(r, 0.5f, alpha, trocando || ctx->reduzido ? 1.0f : (float)fr.g);
    gfx_vidro_sem_aro = rim;
  } else {
    f10p_cor_tok(r, 0.5f, NV_C_ISLAND_SOLID_FILL, alpha);
  }
  f10p_anel_tok(r, 0.5f, 1.0f, vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE, alpha);

  {
    const float sepX = r.x + r.w - F10P_REL_SEP;
    GfxRecorteAnt clip = gfx_recorte_dentro(r.x + 8.0f, r.y, r.w - 16.0f, r.h);
    /* O aviso velho sai antes de o novo entrar; os dois nunca dividem a linha. */
    if (trocando) {
      f10p_ilha_conteudo(ctx, ctx->ilhaTipoAnt, ctx->ilhaIconeAnt, ctx->ilhaRostoUrlAnt, ctx->ilhaRostoNomeAnt,
                         ctx->ilhaTextoAnt, (float)(1872.0 - ctx->ilhaLarguraAtual) + ctx->cantoX, sepX, agoraMs,
                         (float)f10_unit(1.0 - fr.g / 0.6));
    }
    f10p_ilha_conteudo(ctx, ctx->ilhaAvisoAtual, ctx->ilhaIcone, ctx->ilhaRostoUrl, ctx->ilhaRostoNome,
                       ctx->ilhaTexto, (float)(1872.0 - ctx->ilhaLarguraAlvo) + ctx->cantoX, sepX, agoraMs,
                       trocando && ctx->reduzido ? (float)f10_unit(fr.g / 0.4 - 1.5) : (float)fr.body);
    f10p_cor_tok((GfxRect){ sepX, r.y + (r.h - REL_FIO) * 0.5f, 1.0f, REL_FIO }, 0.0f, NV_C_GLASS_DIVIDER,
                 trocando ? 1.0f : (float)fr.body);
    gfx_recorte_voltar(clip);
  }

  /* Relogio + avatar unicos a direita, sempre 100% visiveis. */
  f10p_desenhar_relogio(ctx, r.x + r.w - REL_PAD, f10p_rel_y_canto(ctx, r.y), alpha);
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
  GfxRect r, cx;   /* r: a regua aberta, onde o conteudo ja nasce; cx: a caixa agora */
  int vid, nItens, i, regPtr;
  float bodyA, a;

  if (!ctx || !ctx->surfRegua.active) return;
  fr = ctx->surfRegua.last;
  rr = f10p_canto(ctx, f10_m8_tray_rect(inf, fr.g, ctx->reduzido));
  cx = f10_ui_rect(rr);
  r = f10_ui_rect(f10p_canto(ctx, f10_rect_regua(inf)));
  a = f10p_caixa_alfa(ctx, fr, !ctx->surfRegua.open && !f10p_osd_visivel(ctx));   /* na abertura o OK segurado ja trouxe a capsula */
  vid = f10p_vidro(ctx);
  regPtr = (ctx->camada == F10_CAM_REACOES && f10p_pont_pronto(ctx, &ctx->surfRegua));

  if (regPtr) {
    f10p_pont_fundo(ctx, f10p_ptr_fechar_regua);
    f10p_pont_alvo(ctx, cx, NULL, f10p_ptr_sem_acao, 0, 0);
  }

  /* Regua preserva o video limpo: ZERO veu! */
  gfx_sombra_caixa(cx, 36.0f, 0.0f, 6.0f, 18.0f,
                   f10p_pack_rgba(0, 0, 0, (int)((vid ? 150.0f : 190.0f) * a)));
  if (vid) {
    int rim = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    f10p_vidro_caixa(cx, 36.0f / cx.h, a, ctx->reduzido ? 1.0f : (float)fr.g);
    gfx_vidro_sem_aro = rim;
  } else {
    f10p_cor_tok(cx, 36.0f / cx.h, NV_C_ISLAND_SOLID_FILL, a);
    f10p_anel_tok(cx, 36.0f / cx.h, 1.0f, NV_C_ISLAND_SOLID_STROKE, a);
  }

  bodyA = (float)fr.body;
  if (bodyA > 0.01f) {
    static char focoRegua;
    GfxRect clipRect = { cx.x + 8.0f, cx.y, fmaxf(0.0f, cx.w - 168.0f), fmaxf(0.0f, cx.h) };
    GfxRecorteAnt clip = gfx_recorte_dentro(clipRect.x, clipRect.y, clipRect.w, clipRect.h);
    float x = r.x + 12.0f;
    float cy = r.y + 10.0f;
    float cellW = 92.0f;
    float cellGap = 8.0f;
    nItens = f10_tray_item_count(inf);
    for (i = 0; i < F10_UI_REACOES_N; i++) {
      const float f = foco_vivo(&focoRegua, i, ctx->camada == F10_CAM_REACOES && ctx->focoRegua == i && fr.focus);
      GfxRect cell = { x, cy, cellW, 60.0f };
      uint32_t icTok = (i == 0) ? NV_C_REACTION_HEART
                     : f10_meio(NV_C_GLASS_FG, NV_C_FOCUS_ROW_INK, f);
      if (regPtr) f10p_alvo_recortado(ctx, cell, clipRect, f10p_ptr_focar_regua, f10p_ptr_ativar_regua, i, 0);
      f10p_desenhar_foco_linha(ctx, cell, 30.0f, bodyA * f);
      f10p_icone_tok((GfxRect){ cell.x + (cell.w - 28.0f) * 0.5f, cell.y + 16.0f, 28.0f, 28.0f },
                     f10_ui_reacao_icone(i), icTok, bodyA);
      x += cellW + cellGap;
    }
    if (!inf && nItens > F10_UI_REACOES_N) {
      /* P-02: fio em 512, frases de 521 a 1032 com folga 32 e vao 8; o fio do
       * relogio em 1040. Idioma longo reparte a zona por igual. */
      float divX = x;
      float phrEnd = r.x + r.w - 168.0f;
      float px = divX + 9.0f, larg[F10_UI_FRASES_N], soma = 8.0f * (float)(F10_UI_FRASES_N - 1);
      for (i = 0; i < F10_UI_FRASES_N; i++) {
        TxtLinha lm = txt_linha(TXT_PAPEL_LABEL, f10p_frase_rotulo(f10_ui_frase_chave(i)),
                                GFX_TOK_BYTES(NV_C_FOCUS_ROW_INK), 255);
        larg[i] = (float)lm.w + 64.0f;
        soma += larg[i];
      }
      if (px + soma > phrEnd) {
        float corte = (px + soma - phrEnd) / (float)F10_UI_FRASES_N;
        for (i = 0; i < F10_UI_FRASES_N; i++) larg[i] -= corte;
      }
      f10p_cor_tok((GfxRect){ divX, r.y + 24.0f, 1.0f, 32.0f }, 0.0f, NV_C_GLASS_DIVIDER, bodyA);
      for (i = 0; i < F10_UI_FRASES_N; i++) {
        const char *rot = f10p_frase_rotulo(f10_ui_frase_chave(i));
        int idxItem = F10_UI_REACOES_N + i;
        const float f = foco_vivo(&focoRegua, idxItem, ctx->camada == F10_CAM_REACOES && ctx->focoRegua == idxItem && fr.focus);
        const F10Rotulo lt = f10_rotulo(TXT_PAPEL_BODY_L, TXT_PAPEL_LABEL, rot, 0.0f, f);
        GfxRect pill = { px, cy, larg[i], 60.0f };
        px += larg[i] + 8.0f;
        if (regPtr) f10p_alvo_recortado(ctx, pill, clipRect, f10p_ptr_focar_regua, f10p_ptr_ativar_regua, idxItem, 0);
        f10p_desenhar_foco_linha(ctx, pill, 30.0f, bodyA * f);
        f10_rotulo_desenhar(&lt, pill.x + (pill.w - lt.w) * 0.5f, pill.y + pill.h * 0.5f,
                            f10_meio(NV_C_GLASS_FG, NV_C_FOCUS_ROW_INK, f), f, bodyA);
      }
    }
    gfx_recorte_voltar(clip);
  }

  if (bodyA > 0.01f) {
    f10p_cor_tok((GfxRect){ r.x + r.w - F10P_REL_SEP, r.y + (r.h - REL_FIO) * 0.5f, 1.0f, REL_FIO }, 0.0f, NV_C_GLASS_DIVIDER, bodyA);
  }
  /* Unico relogio nativo no canto direito da regua. */
  f10p_desenhar_relogio(ctx, cx.x + cx.w - REL_PAD, cx.y + (cx.h - 40.0f) * 0.5f, a);
}

/* Faixa de conexao do painel: icone e frase centrados na mesma linha. */
static void f10p_faixa_conexao(float x, float cy, float w, const char *icone,
                               const char *frase, float bodyA) {
  TxtLinha l = txt_linha_corta(TXT_PAPEL_BODY_L, frase, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 33.0f);
  f10p_icone_tok((GfxRect){ x, cy - 11.0f, 22.0f, 22.0f }, icone, NV_C_GLASS_FG_88, bodyA);
  txt_desenhar_alpha(l, x + 33.0f, cy - (float)l.h * 0.5f, bodyA);
}

/* Largura natural da pilula do painel: folga 32, icone 22, vao 10. */
static float f10p_pilula_w(const char *rotulo) {
  return (float)txt_linha(TXT_PAPEL_LABEL, rotulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255).w + 96.0f;
}

/* Pilula do painel da Sala (P-03 / P-11 / P-19 / P-20): sem fundo em repouso,
 * superficie de foco quando focada, icone 22 a 32 da borda. */
static void f10p_pilula(const F10UiCtx *ctx, GfxRect r, const char *icone,
                        const char *rotulo, float f, float bodyA, float aMult) {
  const uint32_t tinta = f10_meio(NV_C_GLASS_FG, NV_C_FOCUS_ROW_INK, f);
  const F10Rotulo l = f10_rotulo(TXT_PAPEL_BODY_L, TXT_PAPEL_LABEL, rotulo, r.w - 80.0f, f);
  f10p_desenhar_foco_linha(ctx, r, r.h * 0.5f, bodyA * f);
  f10p_icone_tok((GfxRect){ r.x + 32.0f, r.y + (r.h - 22.0f) * 0.5f, 22.0f, 22.0f },
                 icone, tinta, aMult);
  f10_rotulo_desenhar(&l, r.x + 64.0f, r.y + r.h * 0.5f, tinta, f, aMult);
}

/* Foco da acao do painel: o item e a acao, e nao a posicao na lista (quem entra
 * ou sai da sala muda os indices). */
static float f10p_painel_foco(int32_t acao, int focado) {
  static char dono;
  return foco_vivo(&dono, (int)acao, focado);
}

/* Uma mensagem do historico: rosto, nome, texto ou reacao, e a origem. */
static void f10p_hist_linha(const F10ChatLine *hl, int cor, float bx, float bw, float y,
                            float h, float avD, float a) {
  float mx = bx + 16.0f;
  if (a <= 0.004f) return;
  f10p_desenhar_avatar_circulo((GfxRect){ mx, y + (h - avD) * 0.5f, avD, avD }, hl->av, hl->nome, hl->quem, cor, a);
  mx += 40.0f;
  if (hl->nome[0]) {
    TxtLinha l = txt_linha_corta(TXT_PAPEL_CAPTION, hl->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 130.0f);
    txt_desenhar_alpha(l, mx, y + (h - (float)l.h) * 0.5f, a);
    mx += (float)l.w + 12.0f;
  }
  if (hl->txt[0]) {
    TxtLinha l = txt_linha_corta(TXT_PAPEL_BODY, hl->txt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                 bx + bw - mx - (hl->viaCelular ? 116.0f : 8.0f));
    txt_desenhar_alpha(l, mx, y + (h - (float)l.h) * 0.5f, a);
    mx += (float)l.w + 12.0f;
  } else if (hl->icone[0] && strcmp(hl->icone, "aj_message-square") != 0) {
    uint32_t itk = !strcmp(hl->icone, "jt_coracao") ? NV_C_PRESSURE_CRIT : NV_C_GLASS_FG;
    f10p_icone_tok((GfxRect){ mx, y + (h - 20.0f) * 0.5f, 20.0f, 20.0f }, hl->icone, itk, a);
    mx += 28.0f;
  }
  if (hl->viaCelular) {
    TxtLinha l = txt_linha(TXT_PAPEL_CAPTION, i18n("pelo celular"), GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255);
    txt_desenhar_alpha(l, mx, y + (h - (float)l.h) * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_88));
  }
}

static void f10p_desenhar_painel(F10UiCtx *ctx, const JsMotor *m) {
  F10Frame fr;
  int modoQueda, recon, vid, inf, n = 0, focoIdx, i, regPtr;
  F10Rect orig, dest, cur;
  GfxRect r, cx;   /* r: o painel aberto, onde o conteudo ja nasce; cx: a caixa agora */
  double veu;
  float bodyA, caixaA;
  F10FocusItem items[F10P_PAINEL_MAX_ITENS];

  if (!ctx || !ctx->surfPainel.active) return;
  fr = ctx->surfPainel.last;
  modoQueda = ctx->painelModoQueda || juntos_conexao_caiu();
  recon = !modoQueda && juntos_reconectando();
  vid = f10p_vidro(ctx);
  inf = f10p_eh_infantil(m);
  regPtr = (ctx->camada == F10_CAM_PAINEL && f10p_pont_pronto(ctx, &ctx->surfPainel));

  orig = f10p_canto(ctx, modoQueda ? f10_rect_aviso_erro() : f10_rect_island_rest());
  dest = f10p_canto(ctx, (modoQueda || recon) ? f10_rect_painel_erro() : f10_rect_painel());
  cur = f10_m1_rect(orig, dest, fr.g, ctx->reduzido);
  veu = f10_m1_veil(fr.g, vid, 1);
  cx = f10_ui_rect(cur);
  r = f10_ui_rect(dest);
  caixaA = f10p_caixa_alfa(ctx, fr, !ctx->surfRegua.active && !f10p_osd_visivel(ctx));

  if (regPtr) {
    f10p_pont_fundo(ctx, f10p_ptr_fechar_painel);
    f10p_pont_alvo(ctx, cx, NULL, f10p_ptr_sem_acao, 0, 0);
  }

  f10p_desenhar_casca(ctx, cx, (float)NV_R_ISLAND, ctx->reduzido ? 1.0f : (float)fr.g, (float)veu, caixaA);
  f10p_desenhar_relogio(ctx, cx.x + cx.w - REL_PAD, f10p_rel_y_canto(ctx, cx.y), caixaA);

  /* Cabecalho com titulo "Sala" e relogio unico */
  f10p_texto_tok(TXT_PAPEL_TITLE, i18n("Sala"), r.x + 32.0f,
                 r.y + (layout_tv_ativo() ? 11.0f : 18.0f),
                 NV_C_GLASS_FG, (float)fr.body, r.w - 200.0f);

  bodyA = (float)fr.body;
  if (bodyA <= 0.01f) return;

  focoIdx = f10p_painel_resolver_foco(ctx, m, items, &n);

  {
    GfxRect clipRect = { r.x + 12.0f, r.y + 66.0f, r.w - 24.0f, r.h - 80.0f };
    GfxRecorteAnt clip = gfx_recorte_dentro(cx.x + 12.0f, cx.y + 66.0f, fmaxf(0.0f, cx.w - 24.0f),
                                            fmaxf(0.0f, cx.h - 80.0f));
    float bx = r.x + 32.0f;
    float bw = r.w - 64.0f;
    float clipBottom = clipRect.y + clipRect.h;
    int nm = (m && m->temSala) ? m->sala.n : 0;
    int maxM = (m && m->temSala && m->sala.max > 0) ? m->sala.max : 5;
    int souAnf = f10p_sou_anfitriao(m);
    int podeCtrl = f10p_pode_controlar(m);
    int idxReagir = -1, idxCtrl = -1, idxEsp = -1, idxPausa = -1, idxTentar = -1, idxSair = -1;
    int memberCount = 0, hasModSub = 0, histVisN = 0;
    static char dono;
    float cmp;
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
        if ((mod && isFoco) || (!hasModSub && (modoQueda || recon) && souAnf && !eu && p != NULL)) {
          hasModSub = 1;
        }
      }
    }
    for (i = 0; i < ctx->chatHistN; i++) {
      if (f10_kids_allow_display(inf, ctx->chatHist[i].kind)) histVisN++;
    }

    hasCtrlRow = (souAnf || modoQueda || (!podeCtrl && idxPausa >= 0)) ? 1 : 0;
    /* Medidas da prancha: linhas de 72 a cada 76, mensagens de 44, pilulas de 60.
     * As mensagens mais antigas saem primeiro; so quando nem uma cabe e que o
     * painel inteiro passa para as medidas compactas. */
    botH = 60.0f;
    botYPref = r.y + r.h - 32.0f - 60.0f;
    botYMax = clipBottom - botH;
    naturalBotTop = r.y + 103.0f
                  + ((modoQueda || recon) ? 37.0f : 0.0f)
                  + (float)memberCount * 76.0f
                  + (hasModSub ? 84.0f : 0.0f)
                  + 41.0f
                  + (inf ? 28.0f : 0.0f)
                  + (histVisN > 0 ? 44.0f : 0.0f)
                  + 18.0f + 60.0f
                  + (hasCtrlRow ? 80.0f : 0.0f)
                  + 4.0f;
    compact = (naturalBotTop > botYPref + 0.5f || naturalBotTop > botYMax + 0.5f) ? 1 : 0;

    /* As medidas passam de uma para a outra por mola, junto com a sub-linha. */
    cmp = foco_vivo(&dono, 0, compact);
    y = r.y + anim_mistura(77.0f, 72.0f, cmp);
    hdrStep = 26.0f;
    bannerStep = anim_mistura(37.0f, 36.0f, cmp);
    rowH = anim_mistura(72.0f, 58.0f, cmp);
    rowStep = anim_mistura(76.0f, 60.0f, cmp);
    avD = anim_mistura(44.0f, 40.0f, cmp);
    avOffY = anim_mistura(14.0f, 9.0f, cmp);
    nameOffY = anim_mistura(25.0f, 19.0f, cmp);
    subOffY = anim_mistura(51.0f, 42.0f, cmp);
    modOffY = 4.0f;
    modH = anim_mistura(60.0f, 48.0f, cmp);
    modStep = anim_mistura(84.0f, 58.0f, cmp);
    msgPreGap = anim_mistura(16.0f, 8.0f, cmp);
    msgHdrStep = anim_mistura(25.0f, 24.0f, cmp);
    infStep = anim_mistura(28.0f, 24.0f, cmp);
    histStep = anim_mistura(44.0f, 32.0f, cmp);
    reactPreGap = anim_mistura(18.0f, 8.0f, cmp);
    reactH = anim_mistura(60.0f, 44.0f, cmp);
    reactStep = anim_mistura(60.0f, 52.0f, cmp);
    ctrlPreGap = anim_mistura(20.0f, 8.0f, cmp);
    ctrlH = anim_mistura(60.0f, 48.0f, cmp);
    ctrlStep = anim_mistura(60.0f, 54.0f, cmp);
    botGap = anim_mistura(4.0f, 8.0f, cmp);

    /* 1. Secao "Na sala . N de 5" (presente tanto em P-03 quanto em P-11) */
    snprintf(sec, sizeof sec, i18n("Na sala · %d de %d"), nm, maxM);
    f10p_texto_tok(TXT_PAPEL_CAPTION, sec, bx + 16.0f, y, NV_C_GLASS_FG_66, bodyA, bw - 32.0f);
    y += hdrStep;

    /* Aviso inline discreto em P-11 (queda) ou P-19 (reconexao) */
    if (modoQueda) {
      f10p_faixa_conexao(bx + 16.0f, y + 17.0f, bw - 32.0f, "aj_wifi-off", i18n("A conexão com a sala caiu"), bodyA);
      y += bannerStep;
    } else if (recon) {
      f10p_faixa_conexao(bx + 16.0f, y + 17.0f, bw - 32.0f, "aj_refresh-cw", i18n("Reconectando à sala…"), bodyA);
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
      static char focoMembro, subMembro;
      float f, abre;
      int idMembro;
      const char *nomeExib, *avNome, *avUrl;
      char subBuf[120];
      if (it->kind != F10_FK_MEMBER) continue;

      p = (m && m->temSala) ? jsm_membro(m, it->member_id) : NULL;
      eu = (m && p && !strcmp(p->id, m->eu));
      mod = f10p_painel_membro_moderavel(ctx, m, it);
      isFoco = (ctx->camada == F10_CAM_PAINEL && fr.focus && i == focoIdx);
      linhaFoco = isFoco && (!mod || ctx->painelAcaoMembroIdx == 0);
      itemA = modoQueda ? bodyA : (it->enabled ? bodyA : (bodyA * 0.45f));
      row = (GfxRect){ bx, y, bw, rowH };
      idMembro = f10_foco_id(it->member_id);
      f = foco_vivo(&focoMembro, idMembro, linhaFoco);
      ink = f10_meio(NV_C_GLASS_FG, NV_C_FOCUS_ROW_INK, f);
      det = f10_meio(NV_C_GLASS_FG_66, NV_C_FOCUS_ROW_DETAIL, f);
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
      f10p_desenhar_foco_linha(ctx, row, (float)NV_R_CARD, bodyA * f);
      f10p_desenhar_avatar_circulo((GfxRect){ bx + 16.0f, y + avOffY, avD, avD },
                                   avUrl, avNome, eu ? "nuvio:eu" : it->member_id, eu ? 0 : i,
                                   (p && !p->on) ? itemA * 0.48f : itemA);
      {
        const F10Rotulo ln = f10_rotulo(TXT_PAPEL_BODY_L, TXT_PAPEL_LABEL, nomeExib, bw - 90.0f, f);
        TxtLinha ls = txt_linha_corta(TXT_PAPEL_CAPTION, subBuf, 255, 255, 255, 255, bw - 90.0f);
        f10_rotulo_desenhar(&ln, bx + 74.0f, y + nameOffY, ink, f, itemA);
        txt_desenhar_tom(ls, bx + 74.0f, y + subOffY - (float)ls.h * 0.5f, GFX_TOK_RGB(det), itemA * GFX_TOK_A(det));
      }
      y += rowStep;

      showModSub = (mod && isFoco) ||
                   (!modSubDrawn && (modoQueda || recon) && souAnf && !eu && p != NULL);
      /* A sub-linha abre e fecha empurrando o que vem abaixo, sem salto de 84 px. */
      abre = foco_vivo(&subMembro, idMembro, showModSub);
      if (showModSub || abre > 0.0f) {
        int frozenSub = modoQueda || recon || !it->enabled;
        int fPass = !frozenSub && isFoco && ctx->painelAcaoMembroIdx == 1;
        int fRem = !frozenSub && isFoco && ctx->painelAcaoMembroIdx == 2;
        float subA = (frozenSub ? (bodyA * 0.36f) : bodyA) * abre * abre;
        static char focoSub;
        const char *rPass = i18n("Passar o controle"), *rRem = i18n("Remover da sala");
        float wDisp = bw - 76.0f - 12.0f;
        float wPass = fminf(f10p_pilula_w(rPass), wDisp * 0.55f);
        GfxRect bPass = { bx + 76.0f, y + modOffY, wPass, modH };
        GfxRect bRem = { bPass.x + bPass.w + 12.0f, y + modOffY,
                         fminf(f10p_pilula_w(rRem), wDisp - wPass), modH };
        if (showModSub) modSubDrawn = 1;
        if (regPtr && !frozenSub && showModSub) {
          f10p_alvo_recortado(ctx, bPass, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, i, 1);
          f10p_alvo_recortado(ctx, bRem, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, i, 2);
        }
        f10p_pilula(ctx, bPass, "aj_crown", rPass, foco_vivo(&focoSub, idMembro ^ 1, fPass), bodyA * abre, subA);
        f10p_pilula(ctx, bRem, "aj_user-x", rRem, foco_vivo(&focoSub, idMembro ^ 2, fRem), bodyA * abre, subA);
        y += modStep * abre;
      }
    }

    /* 3. Secao Mensagens: historico real + barra de 5 reacoes + Frases */
    y += msgPreGap;
    f10p_texto_tok(TXT_PAPEL_CAPTION, i18n("Mensagens"), bx + 16.0f, y, NV_C_GLASS_FG_66, bodyA, bw - 32.0f);
    y += msgHdrStep;
    if (inf) {
      f10p_texto_tok(TXT_PAPEL_CAPTION, i18n("Chat desligado · perfil infantil"),
                     bx + 16.0f, y, NV_C_PRESSURE_WARN, bodyA, bw - 32.0f);
      y += infStep;
    }
    {
      float belowHistH = reactPreGap + reactStep + ctrlPreGap +
                         (hasCtrlRow ? ctrlStep : 0.0f) + botGap + botH;
      float availHistH = fminf(clipBottom, r.y + r.h - 32.0f) - belowHistH - y;
      int maxHistShow = histVisN;
      int skipHist = 0, seenVis = 0, hi;
      float hAvD = anim_mistura(28.0f, 24.0f, cmp);
      float hRowC = anim_mistura(44.0f, 32.0f, cmp);
      if (histStep > 0.0f) {
        int fitN = (availHistH > 0.0f) ? (int)floorf((availHistH + 0.5f) / histStep) : 0;
        if (fitN < maxHistShow) maxHistShow = fitN;
      }
      if (maxHistShow < 0) maxHistShow = 0;
      skipHist = histVisN - maxHistShow;
      if (maxHistShow > 0) {
        /* A que chega empurra a pilha uma linha para cima; a mais antiga apaga
         * na frente. No reduzido a pilha velha apaga e a nova acende, paradas. */
        const F10ChatLine *saiu = ctx->chatHistSaiu.desdeMs ? &ctx->chatHistSaiu : NULL;
        const uint64_t chegou = ctx->chatHist[ctx->chatHistN - 1].desdeMs;
        const float t = f10p_ptr_agora < chegou ? 1.0f
                      : (float)f10_unit((double)(f10p_ptr_agora - chegou) / (ctx->reduzido ? 120.0 : (double)F10_M7_FADE_MS));
        const float g = ctx->reduzido ? (t < 0.5f ? 0.0f : 1.0f) : (float)f10_smoothstep(t);
        const float fica = ctx->reduzido ? fabsf(1.0f - 2.0f * t) : 1.0f;
        const float sai = anim_clamp(1.0f - (ctx->reduzido ? 2.0f : 3.0f) * t, 0.0f, 1.0f);
        const float entra = anim_clamp(ctx->reduzido ? 2.0f * t - 1.0f : (t - 0.3f) / 0.7f, 0.0f, 1.0f);
        int cheio;
        float yl;
        for (hi = 0; hi < ctx->chatHistN && seenVis < skipHist; hi++) {
          if (!f10_kids_allow_display(inf, ctx->chatHist[hi].kind)) continue;
          seenVis++;
          saiu = &ctx->chatHist[hi];
        }
        if (saiu && !f10_kids_allow_display(inf, saiu->kind)) saiu = NULL;
        cheio = saiu != NULL;
        yl = y + (cheio ? (1.0f - g) * histStep : 0.0f);
        if (cheio && sai > 0.0f)
          f10p_hist_linha(saiu, hi, bx, bw, yl - histStep, hRowC, hAvD, bodyA * sai);
        for (; hi < ctx->chatHistN; hi++) {
          if (!f10_kids_allow_display(inf, ctx->chatHist[hi].kind)) continue;
          f10p_hist_linha(&ctx->chatHist[hi], hi + 1, bx, bw, yl, hRowC, hAvD,
                          bodyA * (hi == ctx->chatHistN - 1 ? entra : fica));
          yl += histStep;
        }
        y += ((float)maxHistShow - (cheio ? 0.0f : 1.0f - g)) * histStep;
      }
    }

    /* Barra inline de 5 reacoes + divisor + Frases (esmaecida em P-11; em P-19 fica sem foco, com a tinta normal da prancha) */
    {
      float barA = modoQueda ? (bodyA * 0.36f) : bodyA;
      float rx = bx + 8.0f;
      const float celW = 86.0f, step = 94.0f;
      const char *rotR = inf ? i18n("Reagir") : i18n("Frases");
      int ri;
      int focReagir = (!modoQueda && !recon && ctx->camada == F10_CAM_PAINEL && fr.focus && idxReagir >= 0 && focoIdx == idxReagir);
      GfxRect rFr;
      y += reactPreGap;
      for (ri = 0; ri < F10_UI_REACOES_N; ri++) {
        GfxRect rc = { rx, y, celW, reactH };
        if (regPtr && !modoQueda && !recon) {
          f10p_alvo_recortado(ctx, rc, clipRect, NULL, f10p_ptr_reacao_painel, ri, 0);
        }
        f10p_icone_tok((GfxRect){ rx + (celW - 22.0f) * 0.5f, y + (reactH - 22.0f) * 0.5f, 22.0f, 22.0f },
                       f10_ui_reacao_icone(ri), NV_C_GLASS_FG, barA);
        rx += step;
      }
      f10p_cor_tok((GfxRect){ rx, y + (reactH - 32.0f) * 0.5f, 1.0f, 32.0f }, 0.0f, NV_C_GLASS_DIVIDER, barA);
      rFr = (GfxRect){ rx + 9.0f, y, fminf(f10p_pilula_w(rotR), bx + bw - rx - 9.0f), reactH };
      if (regPtr && idxReagir >= 0 && items[idxReagir].enabled) {
        f10p_alvo_recortado(ctx, rFr, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxReagir, 0);
      }
      f10p_pilula(ctx, rFr, "aj_message-square", rotR, f10p_painel_foco(F10_ACT_REAGIR, focReagir), bodyA, barA);
      y += reactStep;
    }

    /* 4. Linha de controles em 2 colunas (esmaecida em P-11; em P-19 fica sem foco, com a tinta normal da prancha) */
    {
      float ctrlA = modoQueda ? (bodyA * 0.36f) : bodyA;
      y += ctrlPreGap;
      if (souAnf || modoQueda) {
        int fCtrl = (!modoQueda && !recon && ctx->camada == F10_CAM_PAINEL && fr.focus && idxCtrl >= 0 && focoIdx == idxCtrl);
        int fEsp = (!modoQueda && !recon && ctx->camada == F10_CAM_PAINEL && fr.focus && idxEsp >= 0 && focoIdx == idxEsp);
        const char *rotC = (m && m->temSala && m->sala.controleAnf) ? i18n("Controle: só eu") : i18n("Controle: todos");
        const float dispC = bw - 8.0f - 10.0f;
        char espBuf[96];
        float wC, wE;
        GfxRect rCtrl, rEsp;
        snprintf(espBuf, sizeof espBuf, i18n("Espera por quem chega: %d s"),
                 (m && m->temSala && m->sala.espera > 0) ? m->sala.espera : 20);
        wC = f10p_pilula_w(rotC);
        wE = f10p_pilula_w(espBuf);
        if (wC + wE > dispC) { float k = dispC / (wC + wE); wC *= k; wE *= k; }
        rCtrl = (GfxRect){ bx + 8.0f, y, wC, ctrlH };
        rEsp = (GfxRect){ rCtrl.x + wC + 10.0f, y, wE, ctrlH };
        if (regPtr && idxCtrl >= 0 && items[idxCtrl].enabled) {
          f10p_alvo_recortado(ctx, rCtrl, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxCtrl, 0);
        }
        if (regPtr && idxEsp >= 0 && items[idxEsp].enabled) {
          f10p_alvo_recortado(ctx, rEsp, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxEsp, 0);
        }
        f10p_pilula(ctx, rCtrl, "aj_lock", rotC, f10p_painel_foco(F10_ACT_CONTROLE, fCtrl), bodyA, ctrlA);
        f10p_pilula(ctx, rEsp, "aj_timer", espBuf, f10p_painel_foco(F10_ACT_ESPERA_CHEGADA, fEsp), bodyA, ctrlA);
        y += ctrlStep;
      } else if (!podeCtrl && idxPausa >= 0) {
        int fPausa = (ctx->camada == F10_CAM_PAINEL && fr.focus && focoIdx == idxPausa);
        GfxRect rPausa = { bx + 8.0f, y, f10p_pilula_w(i18n("Pedir pausa")), ctrlH };
        if (regPtr && items[idxPausa].enabled) {
          f10p_alvo_recortado(ctx, rPausa, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxPausa, 0);
        }
        f10p_pilula(ctx, rPausa, "aj_pause", i18n("Pedir pausa"), f10p_painel_foco(F10_ACT_PEDIR_PAUSA, fPausa), bodyA, ctrlA);
        y += ctrlStep;
      }
    }

    /* 5. Acoes finais na base: "Tentar de novo" + "Sair da sala" (P-11) ou "Sair da sala" (P-03) */
    {
      float botY = fmaxf(y + botGap, botYPref);
      if (modoQueda && idxTentar >= 0) {
        int fTen = (ctx->camada == F10_CAM_PAINEL && fr.focus && focoIdx == idxTentar);
        int fSair = (ctx->camada == F10_CAM_PAINEL && fr.focus && idxSair >= 0 && focoIdx == idxSair);
        GfxRect bTen = { bx + 8.0f, botY, f10p_pilula_w(i18n("Tentar de novo")), botH };
        GfxRect bSair = { bTen.x + bTen.w + 8.0f, botY, f10p_pilula_w(i18n("Sair da sala")), botH };
        if (regPtr && items[idxTentar].enabled) {
          f10p_alvo_recortado(ctx, bTen, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxTentar, 0);
        }
        if (regPtr && idxSair >= 0 && items[idxSair].enabled) {
          f10p_alvo_recortado(ctx, bSair, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxSair, 0);
        }
        {
          const float f = f10p_painel_foco(F10_ACT_TENTAR_NOVO, fTen);
          f10p_cor_tok(bTen, 0.5f, vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, bodyA * (1.0f - f));
          f10p_pilula(ctx, bTen, "aj_refresh-cw", i18n("Tentar de novo"), f, bodyA, bodyA);
        }
        if (idxSair >= 0) {
          f10p_pilula(ctx, bSair, "aj_log-out", i18n("Sair da sala"), f10p_painel_foco(F10_ACT_SAIR_SALA, fSair), bodyA, bodyA);
        }
      } else if (idxSair >= 0) {
        int fSair = (ctx->camada == F10_CAM_PAINEL && fr.focus && focoIdx == idxSair);
        GfxRect bSair = { bx + 8.0f, botY, f10p_pilula_w(i18n("Sair da sala")), botH };
        if (regPtr && items[idxSair].enabled) {
          f10p_alvo_recortado(ctx, bSair, clipRect, f10p_ptr_focar_painel, f10p_ptr_ativar_painel, idxSair, 0);
        }
        f10p_pilula(ctx, bSair, "aj_log-out", i18n("Sair da sala"), f10p_painel_foco(F10_ACT_SAIR_SALA, fSair), bodyA, bodyA);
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
  float bodyA, g, caixaA;
  GfxRecorteAnt clip;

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
    ic0 = "aj_undo-2";
    b1 = i18n("Sair da sala");
    ic1 = "aj_log-out";
  }

  /* P-05..P-07: 540, 399 . 840x283 (padding 44v/48h, titulo 34, corpo 24, acoes 68, gap 16).
   * Em idiomas longos, mede a altura do corpo antes de centralizar verticalmente. */
  dest = f10_rect_pergunta();
  {
    float corpoW = (float)txt_largura(layout_tv_ativo() ? TXT_CB_24R : TXT_ILHA_CORPO, corpo);
    float maxLineW = (float)dest.w - 96.0f;
    int linhas = (maxLineW > 1.0f && corpoW > maxLineW) ? (int)ceil((double)(corpoW / maxLineW)) : 1;
    if (linhas > 2) {
      if (linhas > 4) linhas = 4;
      dest.h += (double)(linhas - 2) * 30.0;
      dest.y = (1080.0 - dest.h) * 0.5;
    }
  }
  pose = f10_m2_pose(f10p_canto(ctx, f10_rect_island_rest()), dest, fr, vid, 1, ctx->reduzido);
  r = f10_ui_rect(pose.rect);

  if (regPtr) {
    f10p_pont_fundo(ctx, f10p_ptr_fechar_pergunta);
    f10p_pont_alvo(ctx, r, NULL, f10p_ptr_sem_acao, 0, 0);
  }

  g = ctx->reduzido ? 1.0f : (float)fr.g;
  caixaA = f10p_caixa_alfa(ctx, fr, !f10p_osd_visivel(ctx));
  f10p_desenhar_casca(ctx, r, (float)NV_R_ISLAND, g, (float)pose.veil, caixaA);
  f10p_desenhar_relogio(ctx, r.x + r.w - anim_mistura(REL_PAD, 48.0f, g), r.y + anim_mistura(REL_H * 0.5f - 20.0f, 44.0f, g), caixaA);

  bodyA = f10_corpo_longe(fr, ctx->reduzido);
  if (bodyA <= 0.01f) return;
  /* O corpo ja nasce na medida final, preso ao canto da hora, e a caixa o descobre:
   * na largura do momento a frase quebrava em duas linhas por cima dos botoes. */
  clip = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  r = (GfxRect){ r.x + r.w - (float)dest.w, r.y, (float)dest.w, (float)dest.h };

  {
    const int tv = layout_tv_ativo();
    float padX = 48.0f, padY = 44.0f;
    float tx = r.x + padX;
    float btnW = (r.w - padX * 2.0f - 16.0f) * 0.5f;
    float btnY = r.y + r.h - padY - 68.0f;
    GfxRect rb0 = { r.x + padX, btnY, btnW, 68.0f };
    GfxRect rb1 = { rb0.x + btnW + 16.0f, btnY, btnW, 68.0f };
    int f0 = (pose.focus && ctx->focoPergunta == 0);
    int f1 = (pose.focus && ctx->focoPergunta == 1);

    if (regPtr) {
      f10p_pont_alvo(ctx, rb0, f10p_ptr_focar_pergunta, f10p_ptr_ativar_pergunta, 0, 0);
      f10p_pont_alvo(ctx, rb1, f10p_ptr_focar_pergunta, f10p_ptr_ativar_pergunta, 1, 0);
    }

    f10p_texto_tok(tv ? TXT_VOD_32B : TXT_LOG_T34, tit, tx, r.y + padY + (tv ? 1.0f : 0.0f), NV_C_GLASS_FG, bodyA,
                   r.x + r.w - 48.0f - 140.0f - tx);
    txt_bloco_corta(tv ? TXT_CB_24R : TXT_ILHA_CORPO, corpo, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                    r.x + padX, r.y + padY + 60.0f, r.w - padX * 2.0f, 30.0f,
                    bodyA * GFX_TOK_A(NV_C_GLASS_FG_88), 2);

    /* P2-06: botoes centralizados com contorno sutil em repouso (paridade L-04 / Z8wjC.png). */
    for (int i = 0; i < 2; i++) {
      static char dono;
      const GfxRect rb = i ? rb1 : rb0;
      const float f = foco_vivo(&dono, i, i ? f1 : f0);
      const uint32_t tinta = f10_meio(NV_C_GLASS_FG, NV_C_FOCUS_ROW_INK, f);
      const F10Rotulo l = f10_rotulo(tv ? TXT_CB_24M : TXT_PAPEL_BODY_L, tv ? TXT_CB_24S : TXT_PAPEL_LABEL,
                                     i ? b1 : b0, rb.w - 56.0f, f);
      const float cx = rb.x + (rb.w - 32.0f - l.w) * 0.5f;
      if (f < 1.0f) {
        f10p_cor_tok(rb, 0.5f, vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, bodyA * (1.0f - f));
        f10p_anel_tok(rb, 0.5f, 1.0f, vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE, bodyA * (1.0f - f));
      }
      f10p_desenhar_foco_linha(ctx, rb, 34.0f, bodyA * f);
      f10p_icone_tok((GfxRect){ cx, rb.y + 23.0f, 22.0f, 22.0f }, i ? ic1 : ic0, tinta, bodyA);
      f10_rotulo_desenhar(&l, cx + 32.0f, rb.y + rb.h * 0.5f, tinta, f, bodyA);
    }
  }
  gfx_recorte_voltar(clip);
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
  float bodyA, g, caixaA;
  GfxRecorteAnt clip;

  if (!ctx || !ctx->surfTrava.active) return;
  (void)juntos_trava_bloqueado(imdb, sizeof imdb, &t, &e, dono, sizeof dono);
  if (e <= 0) e = 2;
  if (!dono[0]) snprintf(dono, sizeof dono, "%s", "?");

  fr = ctx->surfTrava.last;
  vid = f10p_vidro(ctx);
  regPtr = (ctx->camada == F10_CAM_TRAVA && f10p_pont_pronto(ctx, &ctx->surfTrava));
  pose = f10_m2_pose(f10p_canto(ctx, f10_rect_island_rest()), f10_rect_trava(), fr, vid, 1, ctx->reduzido);
  r = f10_ui_rect(pose.rect);

  if (regPtr) {
    f10p_pont_fundo(ctx, f10p_ptr_fechar_trava);
    f10p_pont_alvo(ctx, r, NULL, f10p_ptr_sem_acao, 0, 0);
  }

  g = ctx->reduzido ? 1.0f : (float)fr.g;
  caixaA = f10p_caixa_alfa(ctx, fr, !f10p_osd_visivel(ctx));
  f10p_desenhar_casca(ctx, r, (float)NV_R_ISLAND, g, (float)pose.veil, caixaA);
  f10p_desenhar_relogio(ctx, r.x + r.w - anim_mistura(REL_PAD, 48.0f, g), r.y + anim_mistura(REL_H * 0.5f - 20.0f, 40.0f, g), caixaA);

  bodyA = f10_corpo_longe(fr, ctx->reduzido);
  if (bodyA <= 0.01f) return;
  /* O corpo ja nasce na medida final, preso ao canto da hora, e a caixa o descobre:
   * na largura do momento a frase quebrava em duas linhas por cima dos botoes. */
  clip = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  r = (GfxRect){ r.x + r.w - (float)f10_rect_trava().w, r.y, (float)f10_rect_trava().w, (float)f10_rect_trava().h };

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
    const int tv = layout_tv_ativo();
    float padX = 48.0f, y;
    GfxRect th = { r.x + padX, r.y + 110.0f, 224.0f, 126.0f };
    float tr = 16.0f / th.h;
    float tx = th.x + th.w + 24.0f;
    float tw = r.x + r.w - padX - tx;
    float ty = th.y + 1.0f;
    GLuint t2 = ctx->travaThumb[0] ? tex_obter_larg(ctx->travaThumb, th.w) : 0;

    f10p_texto_tok(tv ? TXT_VOD_32B : TXT_PAPEL_T34B, hdr, r.x + padX, r.y + 41.0f, NV_C_GLASS_FG, bodyA,
                   r.w - padX * 2.0f - 150.0f);

    if (t2) {
      gfx_tex_aspect_atual = 16.0f / 9.0f;
      gfx_rect(th, t2, GFX_CARD, 0.0f, 0.0f, 0.0f, tr, 0.0f, 0.0f, 0.0f, bodyA);
      gfx_tex_aspect_atual = 0.0f;
    } else {
      f10p_cor_tok(th, tr, NV_C_SOLID_CHIP, bodyA);
    }
    f10p_anel_tok(th, tr, 1.0f, NV_C_STROKE_SOFT, bodyA);

    ty += (float)txt_bloco_corta(tv ? TXT_CB_24S : TXT_PAPEL_BODY_L_STRONG, tit, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                 tx, ty, tw, 29.0f, bodyA, 2) + 8.0f;
    ty += (float)txt_bloco_corta(tv ? TXT_VOD_20M : TXT_PAPEL_BODY, b1, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                                 tx, ty, tw, 27.0f, bodyA * GFX_TOK_A(NV_C_GLASS_FG_88), 2) + 8.0f;
    f10p_texto_tok(tv ? TXT_VOD_20M : TXT_PAPEL_CAPTION, b2, tx, ty, NV_C_GLASS_FG_88, bodyA, tw);

    /* 3 acoes verticais de 66 px centralizadas, 1a acao segura "Pedir licenca a %s" em foco. */
    y = r.y + r.h - 40.0f - (3.0f * 66.0f + 2.0f * 12.0f);
    for (i = 0; i < 3; i++, y += 78.0f) {
      static char dono;
      const float f = foco_vivo(&dono, i, pose.focus && ctx->focoTrava == i);
      GfxRect br = { r.x + padX, y, r.w - padX * 2.0f, 66.0f };
      uint32_t tokInk = f10_meio(NV_C_GLASS_FG, NV_C_FOCUS_ROW_INK, f);
      F10Rotulo tl;
      float cw, cx;
      if (regPtr) f10p_pont_alvo(ctx, br, f10p_ptr_focar_trava, f10p_ptr_ativar_trava, i, 0);
      if (i == 1 && f < 1.0f) {
        f10p_cor_tok(br, 0.5f, vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, bodyA * (1.0f - f));
        f10p_anel_tok(br, 0.5f, 1.0f, vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE, bodyA * (1.0f - f));
      }
      f10p_desenhar_foco_linha(ctx, br, 33.0f, bodyA * f);
      tl = f10_rotulo(tv ? TXT_CB_24M : TXT_PAPEL_BODY_L, tv ? TXT_CB_24S : TXT_PAPEL_LABEL, actLbl[i], br.w - 64.0f, f);
      cw = 22.0f + 10.0f + tl.w;
      cx = br.x + (br.w - cw) * 0.5f;
      f10p_icone_tok((GfxRect){ cx, br.y + (br.h - 22.0f) * 0.5f, 22.0f, 22.0f },
                     actIc[i], tokInk, bodyA);
      f10_rotulo_desenhar(&tl, cx + 32.0f, br.y + br.h * 0.5f, tokInk, f, bodyA);
    }
  }
  gfx_recorte_voltar(clip);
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
  memset(&ctx->chatHistSaiu, 0, sizeof ctx->chatHistSaiu);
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
  if (!ctx->plateia && ctx->camada != F10_CAM_PAINEL && ctx->camada != F10_CAM_TRAVA) {
    f10p_chat_desenhar(ctx, m, agoraMs);
  }

  /* 2. P-17: anel de carga em volta do avatar na Ilha (sem barra legada em y=1010!). */
  ringFill = f10_player_anel_carga(ctx, agoraMs, &ringAlpha);
  if (ringFill > 0.001 && ringAlpha > 0.001) {
    GfxRect anel = { 1810.0f + ctx->cantoX, 41.0f + ctx->cantoY, 44.0f, 44.0f };
    f10p_anel_tok(anel, 0.5f, 3.0f, NV_C_GLASS_DIVIDER, (float)ringAlpha);
    gfx_arco(anel, 3.0f, 0.0f, (float)ringFill,
             GFX_TOK_RGB(NV_C_TEXT_PRIMARY), (float)ringAlpha);
  }

  /* 3. Aviso unificado da Ilha (M9 / N05 / N02 / P-08..P-10 / P-16 / P-22 / P-04). */
  if (!ctx->plateia || (ctx->camada != F10_CAM_REACOES && ctx->camada != F10_CAM_PAINEL &&
      ctx->camada != F10_CAM_ESCREVER && ctx->camada != F10_CAM_VOLTAR)) f10p_ilha_desenhar(ctx, agoraMs);

  /* 4. Superficies ativas do player (1 camada com foco por vez). */
  if (!ctx->plateia || f10p_eh_infantil(m)) f10p_desenhar_regua(ctx, m);
  if (!ctx->plateia || f10p_eh_infantil(m) || ctx->painelModoQueda) f10p_desenhar_painel(ctx, m);
  f10p_desenhar_pergunta(ctx, m);
  f10p_desenhar_trava(ctx);
}

#endif /* NV_JUNTOSUI_PLAYER_INC */
