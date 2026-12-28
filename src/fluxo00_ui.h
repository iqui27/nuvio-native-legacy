#ifndef NV_FLUXO00_UI_H
#define NV_FLUXO00_UI_H

#include "gfx.h"
#include "layout.h"
#include "nv_tokens.h"
#include "text.h"

// As pranchas do Fluxo 00 usam a Inter de texto ($font-ui), 3 a 9% mais larga
// que a Display do resto do app no mesmo corpo. Mesmo motivo de txt_papel_vod;
// aqui entram os pares de corpo e peso que so este fluxo pede.
static inline TxtEstilo fluxo00_txt(int corpo, int peso) {
  static const struct { short corpo, peso; TxtEstilo estilo; } pares[] = {
    {52, 700, TXT_VOD_52B}, {40, 700, TXT_VOD_40B},
    {88, 700, TXT_VOD_88B}, {66, 600, TXT_VOD_66S}, {32, 600, TXT_VOD_32S}, {32, 500, TXT_VOD_32M},
    {30, 600, TXT_VOD_30S}, {30, 500, TXT_VOD_30M}, {26, 600, TXT_VOD_26S},
    {26, 500, TXT_VOD_26M}, {25, 600, TXT_VOD_25S}, {25, 500, TXT_VOD_25M},
    {23, 500, TXT_VOD_23M}, {17, 700, TXT_VOD_17B},
  };
  for (unsigned i = 0; i < sizeof pares / sizeof *pares; i++)
    if (pares[i].corpo == corpo && pares[i].peso == peso) return pares[i].estilo;
  return txt_papel_vod(corpo, peso);
}
#define F00_TXT(papel) fluxo00_txt(NV_TXT_##papel##_SIZE, NV_TXT_##papel##_WEIGHT)

// O mesmo papel em todas as ações em foco, inclusive a tecla do PIN.
static inline unsigned fluxo00_alfa(unsigned cor, float a) {
  unsigned op = a >= 1 ? 255u : a > 0 ? (unsigned)(a * 255.0f + 0.5f) : 0u;
  return (cor & ~255u) | op;
}

static inline void fluxo00_papel(GfxRect r, float raio, float a) {
  const float pos[] = {0, 1};
  const unsigned cores[] = {fluxo00_alfa(NV_C_TEXT_PRIMARY, a), fluxo00_alfa(NV_C_P8_MANAGE_FOCUS_B, a)};
  gfx_degrade(r, raio, 0, 2, pos, cores);
}

// O FOCO DOS AJUSTES, das folhas e do teclado, conforme "Estilo do foco". Claro: branco com letra
// escura. Discreto: o item so cresce (tfCresce) e os vizinhos apagam; o botao e a tecla, que nao
// tem superficie propria para crescer, ganham um vidro branco a 17%, 4 px maior de cada lado.
int ajustes_foco_branco(void);
static inline unsigned foco_tinta(void) { return ajustes_foco_branco() ? NV_C_AJ_FOCO_TINTA : NV_C_TEXT_PRIMARY; }
static inline void foco_papel(GfxRect r, float raio, float a) {
  if (ajustes_foco_branco()) {
    const float pos[] = {0, 1};
    const unsigned cores[] = {fluxo00_alfa(NV_C_TEXT_PRIMARY, a), fluxo00_alfa(NV_C_AJ_FOCO_CLARO_2, a)};
    gfx_degrade(r, raio, 0, 2, pos, cores);
    return;
  }
  r.x -= 4; r.y -= 4; r.w += 8; r.h += 8;
  gfx_cor(r, fminf((raio + 4) / r.h, 0.5f), 1, 1, 1, 0.17f * a);
}

// Preserva o acento escolhido no tema e o tratamento de outras plataformas.
static inline int fluxo00_padrao(float r, float g, float b) {
  return layout_tv_ativo() && r == GFX_TOK_R(NV_C_ACCENT) &&
         g == GFX_TOK_G(NV_C_ACCENT) && b == GFX_TOK_B(NV_C_ACCENT);
}

// Sombra solta com os cantos do alvo: r desce dy e cresce o blur para fora.
static inline void fluxo00_sombra(GfxRect r, float raio, float dy, float blur, unsigned cor, float a) {
  GfxRect s = {r.x - blur, r.y + dy - blur, r.w + 2 * blur, r.h + 2 * blur};
  if (a > 0.01f && !gfx_efeitos_minimos())
    gfx_rect(s, 0, GFX_SOMBRA, 1, 2 * blur, 0, (raio + blur) / s.h, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

static inline void fluxo00_campo(GfxRect r, float raio, float a) {
  fluxo00_sombra(r, raio, 9, 20, NV_C_FLOW00_SHADOW, 0x48 / 92.0f * a);
  fluxo00_sombra(r, raio, 3, 32, NV_C_P8_MANAGE_GLOW, 0x24 / 51.0f * a);
  const float pos[] = {0, 1};
  const unsigned cores[] = {fluxo00_alfa(NV_C_FLOW00_FOCUS_A, a), fluxo00_alfa(NV_C_FLOW00_FOCUS_B, a)};
  gfx_degrade(r, raio, 0, 2, pos, cores);
}

// O foco do Fluxo 00 nao tem aro: a peca acende e sobe. As duas sombras da
// prancha (#00000048 y9 blur 20 e o brilho y3 blur 32) usam as tintas que ja
// existem, com o alfa na proporcao pedida.
static inline void fluxo00_elevar(GfxRect r, float raio, float a) {
  fluxo00_sombra(r, raio, 9, 20, NV_C_FLOW00_SHADOW, 0x48 / 92.0f * a);
  fluxo00_sombra(r, raio, 3, 32, NV_C_P8_MANAGE_GLOW, a);
}

static inline void fluxo00_luz(GfxRect r, float a) { fluxo00_elevar(r, r.h * 0.5f, a); }

#endif
