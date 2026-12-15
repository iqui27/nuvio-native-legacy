// FAROLCONSENTUI — tela "Vai junto / Nunca vai" do gosto (issue 53).
// Zero armazenamento por thread; zero log com URL/token/titulo/perfil.
#include "farolconsentui.h"
#include "farolconsent.h"
#include "farolcompor.h"
#include "faroltexto.h"
#include "ajustes.h"
#include "anim.h"
#include "botoes.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "ponteiro.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define FCUI_MARGEM   185.0f   /* F-23 pGpXo: cartao em (130,130), texto em x=185 */
#define FCUI_ABRIR_MS 320.0f
#define FCUI_FECHAR_MS 180.0f
#define FCUI_MAX_IT   4
#define FCUI_VT_Y     596.0f
#define FCUI_VT_W     590.0f
#define FCUI_VT_H     72.0f

// VAI TOCAR NESTA TV (4.2), unificado aqui: um consentimento so, na tela do
// Farol, em vez de um segundo cartao no arranque. Fraco porque o teste do
// Farol (tests/farol_consent.sh) liga esta tela sem ajustes.c: sem o ajuste,
// a linha some e a tela fica exatamente como era.
extern int  ajustes_vaitocar(void) __attribute__((weak));
extern void ajustes_definir_vaitocar(int ligado) __attribute__((weak));
#define FCUI_TEXTO_VT     "Compartilhar compatibilidade"
#define FCUI_TEXTO_VT_SUB "Conta, sem título nem endereço, se o vídeo tocou neste aparelho."

typedef struct {
  int     id;
  GfxRect r;
} FcuiItem;

static int   aberto;
static int   focoAtual = FCUI_B_SO_TV;
static float entrada;
static int   vtPendente;

static int vt_presente(void) { return ajustes_vaitocar && ajustes_definir_vaitocar; }

// A decisao da tela leva junto a escolha da linha de compatibilidade.
static void vt_aplicar(void) {
  if (vt_presente()) ajustes_definir_vaitocar(vtPendente);
}

static int foco_padrao(void) {
  return (farolconsent_estado() == FAROL_CONSENT_SIM) ? FCUI_B_PERMITIR : FCUI_B_SO_TV;
}

static void poe(FcuiItem *it, int *n, int id, float ox, float oy,
                float x, float y, float w, float h) {
  if (*n >= FCUI_MAX_IT) return;
  it[*n].id = id;
  it[*n].r = (GfxRect){ ox + x, oy + y, w, h };
  (*n)++;
}

static int montar(FcuiItem *it, float ox, float oy) {
  int n = 0;
  float x = FCUI_MARGEM;
  const char *rotSoTv = i18n(FT_GOSTO_LLM_SO_ESTA_TV);
  const char *rotPerm = i18n(FT_GOSTO_CONSENT_PERMITIR);
  float wSoTv = botao_largura(rotSoTv, NULL, 1);
  float wPerm = botao_largura(rotPerm, "aj_check", 0);
  if (vt_presente()) poe(it, &n, FCUI_B_VAITOCAR, ox, oy, x, FCUI_VT_Y, FCUI_VT_W, FCUI_VT_H);
  /* pGpXo: Só nesta TV e Permitir lado a lado em y=686, 60 de altura */
  (void)wSoTv; (void)wPerm;
  wSoTv = (float)txt_largura(TXT_G21B, rotSoTv) + 64.0f;
  wPerm = (float)txt_largura(TXT_G21B, rotPerm) + 64.0f;
  poe(it, &n, FCUI_B_SO_TV, ox, oy, x, 686.0f, wSoTv, 60.0f);
  poe(it, &n, FCUI_B_PERMITIR, ox, oy, x + wSoTv + 16.0f, 686.0f, wPerm, 60.0f);
  return n;
}

static void mover(int dx, int dy) {
  FcuiItem it[FCUI_MAX_IT];
  int n = montar(it, 0.0f, 0.0f), i, cur = -1, melhor = -1;
  float cx, cy, bs = 1e9f;
  for (i = 0; i < n; i++) if (it[i].id == focoAtual) cur = i;
  if (cur < 0) { focoAtual = FCUI_B_SO_TV; return; }
  cx = it[cur].r.x + it[cur].r.w * 0.5f;
  cy = it[cur].r.y + it[cur].r.h * 0.5f;
  for (i = 0; i < n; i++) {
    float ax, ay, along, cross, s;
    if (i == cur) continue;
    ax = it[i].r.x + it[i].r.w * 0.5f - cx;
    ay = it[i].r.y + it[i].r.h * 0.5f - cy;
    along = ax * (float)dx + ay * (float)dy;
    cross = dx ? fabsf(ay) : fabsf(ax);
    if (along < 1.0f) continue;
    s = along + 3.0f * cross;
    if (s < bs) { bs = s; melhor = i; }
  }
  if (melhor >= 0) focoAtual = it[melhor].id;
}

static void acionar_ok(void) {
  if (focoAtual == FCUI_B_VAITOCAR) {
    vtPendente = !vtPendente;
  } else if (focoAtual == FCUI_B_SO_TV) {
    vt_aplicar();
    (void)farolconsent_definir(FAROL_CONSENT_SO_TV);
    farolcompor_definir_consentimento(0);
    farolconsentui_fechar();
  } else if (focoAtual == FCUI_B_PERMITIR) {
    vt_aplicar();
    (void)farolconsent_definir(FAROL_CONSENT_SIM);
    farolconsentui_fechar();
  }
}

int farolconsentui_presente(void) { return 1; }
int farolconsentui_aberto(void) { return aberto; }
int farolconsentui_foco(void) { return focoAtual; }
int farolconsentui_vaitocar_pendente(void) { return vtPendente; }

void farolconsentui_abrir(void) {
  aberto = 1;
  focoAtual = foco_padrao();
  vtPendente = vt_presente() ? (ajustes_vaitocar() != 0) : 0;
  entrada = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f;
}

void farolconsentui_fechar(void) {
  aberto = 0;
}

void farolconsentui_esquecer(void) {
  aberto = 0;
  focoAtual = FCUI_B_SO_TV;
  vtPendente = 0;
  entrada = 0.0f;
}

void farolconsentui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberto || !e || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_LEFT)  { mover(-1, 0); return; }
  if (k == SDLK_RIGHT) { mover(1, 0); return; }
  if (k == SDLK_UP)    { mover(0, -1); return; }
  if (k == SDLK_DOWN)  { mover(0, 1); return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (e->key.repeat != 0) return;
    acionar_ok();
    return;
  }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    farolconsentui_fechar();
  }
}

void farolconsentui_atualizar(float dt) {
  if (ajustes_animacoes_reduzidas()) {
    entrada = aberto ? 1.0f : 0.0f;
    return;
  }
  if (!aberto && entrada < 0.002f) { entrada = 0.0f; return; }
  entrada = anim_rampa(entrada, aberto ? 1.0f : 0.0f, dt,
                       aberto ? FCUI_ABRIR_MS : FCUI_FECHAR_MS);
}

static void txt_em(TxtEstilo est, const char *s, float x, float y, float maxW,
                   int r, int g, int b, float a) {
  TxtLinha l = txt_linha_corta(est, s, r, g, b, 255, maxW);
  txt_desenhar_alpha(l, x, y, a);
}

static void pt_foco(int id, int nada) { (void)nada; focoAtual = id; }

static void alvo(GfxRect r, int id) {
  ponteiro_alvo(r.x, r.y, r.w, r.h, pt_foco, NULL, id, 0);
}

static void painel(GfxRect r, float raioPx, float a) {
  if (ajustes_vidro()) gfx_vidro_painel(r, raioPx / r.h, 0.78f, a);
  else {
    gfx_cor(r, raioPx / r.h, 0.12f, 0.125f, 0.145f, 0.9f * a);
    gfx_anel(r, raioPx / r.h, 1.0f, 1, 1, 1, 0.08f * a);
  }
}

/* F-23 (pGpXo): dois cartoes 442 x 535 em (830,348) e (1290,348), raio 24:
 * "O que e compartilhado" em teal (#203D55 -> #182737, titulo #94E6FF, check)
 * e "Nunca compartilhado" em lilas (#2B2A45 -> #20233A, titulo #C8B9FF, traco).
 * Itens 18/400 de 60 em 60 a partir de y=456. */
static void desenha_espelho(float ox, float oy, float a) {
  size_t nVai = 0, nNunca = 0, i;
  const char *const *vai = farolconsent_vai_junto(&nVai);
  const char *const *nunca = farolconsent_nunca_vai(&nNunca);
  for (int k = 0; k < 2; k++) {
    GfxRect c = { ox + (k ? 1290.0f : 830.0f), oy + 348.0f, 442.0f, 535.0f };
    float pos[2] = { 0.0f, 1.0f };
    unsigned al = (unsigned)(255.0f * a);
    unsigned cor[2] = { (k ? 0x2B2A4500u : 0x203D5500u) | al, (k ? 0x20233A00u : 0x18273700u) | al };
    const char *const *lst = k ? nunca : vai;
    size_t nl = k ? nNunca : nVai;
    gfx_degrade(c, 24.0f, 0, 2, pos, cor);
    { TxtLinha h = txt_linha(TXT_PAPEL_T28M, k ? "Nunca compartilhado" : "O que é compartilhado",
                             k ? 0xC8 : 0x94, k ? 0xB9 : 0xE6, 0xFF, 255);
      txt_desenhar_alpha(h, c.x + 24.0f, c.y + 46.0f - (float)h.h * 0.5f, a); }
    for (i = 0; i < nl && i < 7; i++) {
      float ry = c.y + 108.0f + (float)i * 60.0f;
      if (k) gfx_cor((GfxRect){ c.x + 26.0f, ry - 1.0f, 10.0f, 2.0f }, 0.5f, 0xC8 / 255.0f, 0xCF / 255.0f, 0xE0 / 255.0f, 0.8f * a);
      else gfx_icone((GfxRect){ c.x + 22.0f, ry - 9.0f, 18.0f, 18.0f }, "aj_check", 0xC8 / 255.0f, 0xCF / 255.0f, 0xE0 / 255.0f, a);
      txt_bloco(TXT_EX_META, i18n(lst[i]), 0xD6, 0xDB, 0xE6, c.x + 54.0f, ry - 12.0f, c.w - 78.0f, 24.0f, a, 2);
    }
  }
}

/* foco = pilula clara #F2F6FF com tinta #101827; repouso #2A2F3D */
static void desenha_botao(FcuiItem *it, const char *rot, const char *ic, int prim, float a) {
  float f = focoAtual == it->id ? 1.0f : 0.0f;
  int tr = f > 0.5f ? 0x10 : 0xF6, tg = f > 0.5f ? 0x18 : 0xF7, tb = f > 0.5f ? 0x27 : 0xFB;
  TxtLinha l = txt_linha(TXT_G21B, rot, tr, tg, tb, 255);
  (void)ic; (void)prim;
  if (f > 0.5f) {
    gfx_cor(it->r, 0.5f, 0xF2 / 255.0f, 0xF6 / 255.0f, 1.0f, a);
    if (ajustes_vidro_contorno()) gfx_anel_fora(it->r, 0.5f, 3.0f, 2.0f, 1, 1, 1, a);
  } else gfx_cor(it->r, 0.5f, 0x2A / 255.0f, 0x2F / 255.0f, 0x3D / 255.0f, 0.95f * a);
  txt_desenhar_alpha(l, it->r.x + (it->r.w - (float)l.w) * 0.5f, it->r.y + (it->r.h - (float)l.h) * 0.5f, a);
  alvo(it->r, it->id);
}

// A linha de compatibilidade: superficie de botao (mesmo foco de todo o app),
// caixa de marcar, o nome do ajuste e o que vai, sem titulo nem endereco.
static void desenha_vaitocar(FcuiItem *it, float a) {
  float f = focoAtual == it->id ? 1.0f : 0.0f, ar, ag, ab;
  GfxRect cx = { it->r.x + 20.0f, it->r.y + (it->r.h - 32.0f) * 0.5f, 32.0f, 32.0f };
  // Em repouso, o painel neutro da tela (nao o primario rosado, que parece
  // foco); em foco, a superficie de botao de todo o app.
  int tx = 235;
  if (f > 0.5f) tx = botao_superficie(it->r, f, a);
  else painel(it->r, it->r.h * 0.5f, a);
  float tx0 = cx.x + cx.w + 24.0f, tw = it->r.w - (tx0 - it->r.x) - 28.0f;
  ajustes_acento(&ar, &ag, &ab);
  if (vtPendente) {
    gfx_cor(cx, 0.28f, ar, ag, ab, a);
    gfx_icone((GfxRect){ cx.x + 6.0f, cx.y + 6.0f, 24.0f, 24.0f }, "aj_check", 1, 1, 1, a);
  } else {
    gfx_anel(cx, 0.28f, 2.0f, tx / 255.0f, tx / 255.0f, tx / 255.0f, 0.7f * a);
  }
  txt_em(TXT_G21B, i18n(FCUI_TEXTO_VT), tx0, it->r.y + 10.0f, tw, tx, tx, tx, a);
  txt_em(TXT_EX_META, i18n(FCUI_TEXTO_VT_SUB), tx0, it->r.y + 40.0f, tw, tx, tx, tx, 0.72f * a);
  alvo(it->r, it->id);
}

void farolconsentui_desenhar(float ox, float oy, float a) {
  FcuiItem it[FCUI_MAX_IT];
  float x = ox + FCUI_MARGEM, effA;
  GfxRect card = { ox + 130.0f, oy + 130.0f, 1660.0f, 820.0f };
  int n, i;

  if (!aberto && entrada < 0.002f) return;
  effA = a * (entrada > 0.0f ? anim_suave(entrada) : (aberto ? 1.0f : 0.0f));
  if (effA <= 0.001f) return;
  /* F-23: veu #060915C9 e o cartao central em degrade #131F31 -> #1C2B43
     (topo) ate #101323 -> #101828 (base), raio 42 */
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 0x06 / 255.0f, 0x09 / 255.0f, 0x15 / 255.0f, 0.86f * effA);
  gfx_vidro_cobrir();   /* blur 20 do veu */
  { float pos[2] = { 0.0f, 1.0f };
    unsigned al = (unsigned)(0xF6 * effA);
    unsigned cor[2] = { 0x16243800u | al, 0x10152600u | al };
    gfx_degrade(card, 42.0f, 0, 2, pos, cor);
    gfx_luz_canto(card, 42.0f / card.h, 0.0f, 0.0f, 700.0f, 0x1F / 255.0f, 0x4A / 255.0f, 0x60 / 255.0f, 0.35f * effA);
    gfx_anel(card, 42.0f / card.h, 1.0f, 1, 1, 1, 0.07f * effA); }
  /* kicker: marca do Sense 28, "Sense > Seu gosto" 22/500 */
  { GfxRect m = { x + 2.0f, oy + 180.0f, 28.0f, 28.0f };
    TxtLinha k1 = txt_linha(TXT_HERO_META, "Sense", 0xF6, 0xF7, 0xFB, 255);
    TxtLinha k2 = txt_linha(TXT_HERO_META, i18n("Seu gosto"), 0xF6, 0xF7, 0xFB, 255);
    gfx_cor(m, 0.5f, 0x1B / 255.0f, 0x22 / 255.0f, 0x3A / 255.0f, effA);
    gfx_anel(m, 0.5f, 2.5f, 0xA4 / 255.0f, 0xBB / 255.0f, 1.0f, effA);
    gfx_icone((GfxRect){ m.x + 7.0f, m.y + 7.0f, 14.0f, 14.0f }, "aj_sparkle", 1, 1, 1, effA);
    txt_desenhar_alpha(k1, x + 48.0f, oy + 194.0f - (float)k1.h * 0.5f, effA);
    gfx_icone((GfxRect){ x + 48.0f + (float)k1.w + 14.0f, oy + 187.0f, 14.0f, 14.0f }, "aj_chevron-right", 0xC8 / 255.0f, 0xD0 / 255.0f, 0xE0 / 255.0f, effA);
    txt_desenhar_alpha(k2, x + 48.0f + (float)k1.w + 42.0f, oy + 194.0f - (float)k2.h * 0.5f, effA); }
  { TxtLinha t = txt_linha_corta(TXT_SENSE_HEROI, i18n("Usar o servidor para recomendações?"), 0xF6, 0xF7, 0xFB, 255, 1560.0f);
    txt_desenhar_alpha(t, x, oy + 281.0f - (float)t.h * 0.5f, effA); }
  txt_bloco(TXT_EX_SUB, i18n("Escolha se o Sense pode usar o servidor para sugerir títulos e montar fileiras para você."),
            0xD6, 0xDB, 0xE6, x, oy + 356.0f, 590.0f, 32.0f, effA, 3);
  txt_bloco(TXT_EX_SUB, i18n("Escolha Só nesta TV para manter as recomendações neste aparelho. Não vamos perguntar de novo."),
            0xD6, 0xDB, 0xE6, x, oy + 508.0f, 590.0f, 32.0f, effA, 3);
  desenha_espelho(ox, oy, effA);
  { TxtLinha r = txt_linha_corta(TXT_EX_META, i18n("Mude isso quando quiser em Ajustes › Gosto."), 0xC8, 0xD0, 0xE0, 255, 590.0f);
    txt_desenhar_alpha(r, x, oy + 874.0f - (float)r.h * 0.5f, effA); }

  n = montar(it, ox, oy);
  for (i = 0; i < n; i++) {
    if (it[i].id == FCUI_B_VAITOCAR) desenha_vaitocar(&it[i], effA);
    else if (it[i].id == FCUI_B_SO_TV) desenha_botao(&it[i], i18n(FT_GOSTO_LLM_SO_ESTA_TV), NULL, 1, effA);
    else if (it[i].id == FCUI_B_PERMITIR) desenha_botao(&it[i], i18n(FT_GOSTO_CONSENT_PERMITIR), NULL, 0, effA);
  }
}
