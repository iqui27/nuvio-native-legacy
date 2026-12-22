// Fluxo 11, k4vOg. A mesma caixa serve ao desenho e ao ponteiro em P1, P3 e P5a.
#ifndef NV_PLRACAO_H
#define NV_PLRACAO_H
#include "anim.h"
#include "gfx.h"
#include "nv_tokens.h"
#include "text.h"
#include <math.h>
#include <string.h>

#define PLR_ACAO_H 60.0f
#define PLR_ACAO_BASE 136.0f
#define PLR_ACAO_TRILHO 180.0f

// F11: o mesmo degradê de borda no OSD e na pausa. Compor a camada de
// tela cheia na própria rampa mantém uma passada com dither (GFX_GRAD4).
static inline void plrVeuBase(float w, float h, float altura, float base, float ponto, float meio, float fim) {
  if (w <= 0 || h <= 0 || altura <= 0) return;
  float topo = fmaxf(0, h - altura);
  GfxRect r = {0, base > 0 ? 0 : topo, w, base > 0 ? h : h - topo};
  float inicio = (topo - r.y) / r.h;
  float pos[] = {inicio, inicio + ponto * (1 - inicio), 1};
  unsigned cor[] = {(unsigned)lroundf(255 * base),
                    (unsigned)lroundf(255 * (base + (1 - base) * meio)),
                    (unsigned)lroundf(255 * (base + (1 - base) * fim))};
  gfx_degrade(r, 0, 0, 3, pos, cor);
}

// P3 · M5 (prancha u5l3PM): luz que atravessa a peca de ponta a ponta a cada
// `periodo` segundos; `t` = segundos desde a entrada do painel. t <= 0 (movimento
// reduzido) ou aparelho fraco: nada. O primeiro quadro e o desenho parado.
static inline void plrLuzPassa(GfxRect r, float raioPx, float t, float periodo, float alcance,
                               unsigned cor, float a) {
  if (t <= 0 || a <= 0.004f || r.w <= 0 || r.h <= 0 || gfx_efeitos_leves()) return;
  float fase = fmodf(t, periodo) / periodo;
  gfx_luz_canto(r, raioPx / r.h, r.w * fase, r.h * 0.5f, alcance, GFX_TOK_RGB(cor),
                GFX_TOK_A(cor) * a * sinf(fase * 3.14159265f));
}

// Onda de -1 a 1 com esse periodo em segundos; 0 parada.
static inline float plrOnda(float t, float periodo) {
  return t > 0 ? sinf(t * 6.2831853f / periodo) : 0;
}

typedef struct {
  const char *icone, *rotulo, *extra; // extra = contador de cenas ou convite a enviar
  float foco, largura;
  int marcada;
  float pulso;   // P3 · M5: respiro de 1,4% da pilula em foco (-1..1; 0 = parada)
} PlrAcaoTV;

static inline PlrAcaoTV plrAcaoMedir(const char *icone, const char *rotulo, float foco,
                                      const char *extra, int marcada) {
  float f = anim_clamp(foco, 0, 1);
  int play = !strcmp(icone, "pl_play-f");
  float repouso = (marcada ? 65 : 66) + txt_largura(marcada ? TXT_G20B : TXT_G20M, rotulo);
  float ativo = (marcada ? 80 : play ? 88 : 89) + txt_largura(TXT_G21B, rotulo);
  if (extra) {
    float w = (float)txt_largura(TXT_G18M, extra);
    repouso += (marcada ? 24 : 12) + w;
    ativo += (marcada ? 44 : 12) + w;
  }
  return (PlrAcaoTV){icone, rotulo, extra, f, roundf(anim_mistura(repouso, ativo, f)), marcada, 0.0f};
}

// Preserve as acoes curtas. So as mais largas dividem o espaco que sobrou.
static inline void plrAcaoEncaixar(PlrAcaoTV *lista, int n, float espaco, float gap) {
  float livre = espaco - gap * (n - 1);
  float teto = 0;
  int pendentes = n;
  while (pendentes > 0) {
    float cota = livre / pendentes;
    int antes = pendentes;
    for (int i = 0; i < n; i++) {
      float w = lista[i].largura;
      if (w > teto && w <= cota) { livre -= w; pendentes--; }
    }
    teto = cota;
    if (pendentes == antes) break;
  }
  for (int i = 0; i < n; ++i) lista[i].largura = fmaxf(0, fminf(lista[i].largura, teto));
}

static inline GfxRect plrAcaoDesenhar(PlrAcaoTV b, float x, float y, float a) {
  GfxRect r = {x, y, b.largura, PLR_ACAO_H};
  float f = b.foco, cy = y + r.h * 0.5f;
  int foco = f >= 0.5f;
  unsigned tinta = foco ? NV_C_GLASS_BG : b.marcada ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG;
  TxtEstilo estilo = foco ? TXT_G21B : b.marcada ? TXT_G20B : TXT_G20M;
  float tam = foco ? (b.marcada || !strcmp(b.icone, "pl_play-f") ? 18 : 19) : b.marcada ? 19 : 20;
  if (a <= 0.002f || r.w < tam) return r;
  if (f > 0.002f) {
    gfx_rect((GfxRect){x-24, y-16, r.w+48, r.h+48}, 0, GFX_SOMBRA, 1, 0, 0, 0.5f,
             GFX_TOK_RGB(NV_C_FLOW00_SHADOW), GFX_TOK_A(NV_C_FLOW00_SHADOW) * f * a);
    // So a caixa respira: o texto fica no lugar e nao perde nitidez.
    float ew = r.w * 0.007f * b.pulso * f, eh = r.h * 0.007f * b.pulso * f;
    gfx_cor((GfxRect){r.x - ew, r.y - eh, r.w + ew * 2, r.h + eh * 2}, 0.5f,
            GFX_TOK_RGB(NV_C_AC_GRAFITE), f * a);
  }
  // Durante a mola a fonte ja pode ter trocado de peso. Ceda primeiro a
  // margem interna, sem cortar as ultimas letras no meio da transicao.
  float extra = b.extra ? (b.marcada ? (foco ? 44 : 24) : 12) + txt_largura(TXT_G18M, b.extra) : 0;
  float conteudo = tam + 10 + txt_largura(estilo, b.rotulo) + extra;
  float pad = fminf(anim_mistura(18, b.marcada ? 26 : 30, f), fmaxf(8, (r.w - conteudo) * 0.5f));
  pad = fminf(pad, (r.w - tam) * 0.5f);
  float ix = x + pad, tx = ix + tam + 10;
  float disponivel = x + r.w - pad - tx;
  // Em repouso o play e so contorno; cheio e o foco (P3 · poses de foco).
  gfx_icone((GfxRect){ix, cy - tam * 0.5f, tam, tam},
            !foco && !strcmp(b.icone, "pl_play-f") ? "aj_play" : b.icone, GFX_TOK_RGB(tinta),
            a * (foco || b.marcada ? 1 : GFX_TOK_A(NV_C_GLASS_FG_66)));
  if (disponivel < 12) return r;
  if (extra + 40 > disponivel) extra = 0;
  TxtLinha l = txt_linha_corta(estilo, b.rotulo, GFX_TOK_BYTES(tinta), 255, disponivel - extra + 0.5f);
  txt_desenhar_alpha(l, tx, cy - l.h * 0.5f, a * (foco || b.marcada ? 1 : GFX_TOK_A(NV_C_GLASS_FG_88)));
  if (extra) {
    float ex = tx + l.w + 12;
    if (b.marcada) {
      if (foco) {
        gfx_cor((GfxRect){ex-2, cy-9, 1, 18}, 0, GFX_TOK_RGB(tinta), 0.24f*a);
        gfx_icone((GfxRect){ex+9, cy-8, 16, 16}, "aj_send", GFX_TOK_RGB(tinta), a);
        ex += 32;
      } else {
        gfx_cor((GfxRect){ex-2, cy-2, 4, 4}, 0.5f, GFX_TOK_RGB(tinta), a);
        ex += 12;
      }
    }
    TxtLinha item = txt_linha(TXT_G18M, b.extra, GFX_TOK_BYTES(tinta), 255);
    txt_desenhar_alpha(item, ex, cy - item.h * 0.5f, a * (foco ? 1 : GFX_TOK_A(NV_C_GLASS_FG_55)));
  }
  return r;
}
#endif
