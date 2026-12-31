// Ver plrguia.h.
#include "plrguia.h"
#include "plrilha.h"
#include "plrui.h"
#include "parental.h"
#include "ajustes.h"
#include "anim.h"
#include "idioma.h"
#include "text.h"
#include "gfx.h"
#include "layout.h"
#include "nv_tokens.h"
#define NV_ESCALA_TELA   // desenha na tela virtual (escala.h)
#include "escala.h"
#include <stdio.h>
#include <string.h>

// F11-17/18: cabecalho de 64 (escudo + rotulo a esquerda, hora e avatar da
// Ilha a direita) e as categorias em passos de 49 (fio de 1 + linha de 48).
#define CAB_H    64.0f
#define LIN_H    49.0f
#define TOPO_PAD  4.0f
#define BASE_PAD 14.0f
#define LARG     PLRGUIA_LARG_PX
#define LADO     24.0f

static float tgAtual;
static char cab[64];

int plrguia_admitir(Uint32 decorridoMs, int nLinhas) {
  return nLinhas > 0 && decorridoMs <= PLRGUIA_ADMISSAO_MS;
}

int plrguia_ativa(Uint32 abertaMs) {
  return abertaMs < PLRGUIA_JANELA_MS;
}

// O corpo: o retangulo e o da ilha abaixo do cabecalho de 64; `a` ja vem com o
// alfa da forma e da entrada do corpo.
static void corpo(GfxRect c, float a, void *u) {
  int i, np = parental_n();
  int red = ajustes_animacoes_reduzidas() || anim_politica_reduzida;
  (void)u;
  { float yc = c.y - CAB_H * 0.5f;
    TxtLinha lc = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, cab, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, c.w - 2.0f * LADO - 180.0f);
    gfx_icone((GfxRect){ c.x + LADO, yc - 10.0f, 20.0f, 20.0f }, "aj_shield",
              GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_88) * a);
    txt_desenhar_alpha(lc, c.x + LADO + 30.0f, yc - (float)lc.h * 0.5f, a); }
  for (i = 0; i < np; i++) {
    float yl = c.y + TOPO_PAD + i * LIN_H;
    float ts = red ? anim_clamp(tgAtual / ((float)NV_MOTION_FADE_REDUCED_MS / 1000.0f), 0.0f, 1.0f)
                   : anim_clamp((tgAtual - PLRGUIA_ATRASO_INI_S - i * PLRGUIA_ATRASO_PASSO) / 0.30f, 0.0f, 1.0f);
    float ag = red ? (a * ts) : (a * (1.0f - (1.0f - ts) * (1.0f - ts)));
    const char *gv = parental_gravidade(i);
    int forte = gv && (!strcmp(gv, "Severo") || !strcmp(gv, "Severe"));
    TxtLinha lr, lg;
    if (ag <= 0.004f) continue;
    gfx_cor((GfxRect){ c.x + LADO, yl, c.w - 2.0f * LADO, 1.0f }, 0.0f,
            GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * ag);
    lr = txt_linha_corta(TXT_G19M, parental_rotulo(i), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, c.w - 2.0f * LADO - 160.0f);
    lg = forte ? txt_linha(TXT_AJ_16B, gv, GFX_TOK_BYTES(NV_C_PRESSURE_WARN), 255)
               : txt_linha(TXT_VOD_17M, gv, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(lr, c.x + LADO, yl + 25.0f - (float)lr.h * 0.5f, ag);
    txt_desenhar_alpha(lg, c.x + c.w - LADO - (float)lg.w, yl + 25.0f - (float)lg.h * 0.5f,
                       forte ? ag : ag * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_62)));
  }
}

void plrguia_pedir(float tg, float osd, const char *classificacao) {
  PlrIlhaPedido pd;
  int np = parental_n();
  if (np < 1) return;
  tgAtual = tg;
  if (classificacao && classificacao[0]) snprintf(cab, sizeof cab, i18n("Guia parental \xc2\xb7 %s"), classificacao);
  else snprintf(cab, sizeof cab, "%s", i18n("Guia parental"));
  memset(&pd, 0, sizeof pd);
  pd.semFim = 1; pd.semDivisor = 1; pd.folha = 1; pd.insetEsq = LADO;   // o rotulo e do corpo: a pilula da hora cresce
  pd.w = LARG; pd.h = TOPO_PAD + np * LIN_H + BASE_PAD;
  pd.corpo = corpo; pd.baixa = 1; pd.voltaRelogio = 1;
  plrilha_pedir(&pd);
  // Sem o OSD, o veu de cima segura a ilha em cena clara (como o dos avisos).
  { float e = anim_clamp(tg / 0.30f, 0.0f, 1.0f);
    ESCALA_INI();
    gfx_veu_css((GfxRect){ 0, 0, NV_VTELA_W, 260.0f }, 1, 1.38f, 1.0f, 0.52f * e * (1.0f - osd));
    ESCALA_FIM(); }
}
