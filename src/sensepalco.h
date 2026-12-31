#ifndef NV_SENSE_PALCO_H
#define NV_SENSE_PALCO_H

#include "ajustes.h"
#include "relogiocap.h"
#include "gfx.h"
#include "nv_tokens.h"
#include "perfis.h"
#include "tex_cache.h"
#include "text.h"
#include <time.h>

// As suites isoladas ligam o desenho a um subconjunto do motor grafico.
#ifdef RESOLVER_TESTE
#pragma weak gfx_sombra_caixa
#pragma weak gfx_material_tv
#pragma weak gfx_degrade
#pragma weak gfx_girar
#pragma weak gfx_sem_girar
#pragma weak txt_desenhar_rect
#pragma weak perfis_item_ativo
#pragma weak menu_avatar_d21
#pragma weak gfx_arte_cover
#pragma weak gfx_desfocado_tela
#pragma weak gfx_mini_ativo
#pragma weak tex_obter_palco
#pragma weak tex_aspecto
#define SENSE_TEM(fn) ((fn) != NULL)
#else
#define SENSE_TEM(fn) 1
#endif

static inline void sense_texto(TxtEstilo estilo, const char *s, float x, float cy,
                               float largura, unsigned cor, float a) {
  TxtLinha l = txt_linha_corta(estilo, s, GFX_TOK_BYTES(cor), 255, largura);
  txt_desenhar_alpha(l, x, cy - l.h * 0.5f, GFX_TOK_A(cor) * a);
}

static inline void sense_cor(GfxRect r, float raio, unsigned cor, float a) {
  gfx_cor(r, raio, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

static inline void sense_sombra(GfxRect r, float raio, float dy, float blur, float a) {
  if (SENSE_TEM(gfx_sombra_caixa)) {
    unsigned sombra = (NV_C_FLOW00_SHADOW & ~255u) | (unsigned)(255 * a + 0.5f);
    gfx_sombra_caixa(r, raio, 0, dy, blur, sombra);
  }
}

static inline void sense_relogio(float x, float cy, const char *hora, const char *inicial, float a) {
  char hhmm[8] = "", letra[5] = "";
  int doPerfil = !inicial;   // sem letra pedida, o rosto e o da capsula do relogio
  if (!hora) {
    time_t t = time(NULL);
    struct tm local;
#ifdef _WIN32
    if (localtime_s(&local, &t) == 0)
#else
    if (localtime_r(&t, &local))
#endif
      strftime(hhmm, sizeof hhmm, "%H:%M", &local);
    hora = hhmm;
  }
  if (!inicial) {
    const ContaPerfil *perfil = SENSE_TEM(perfis_item_ativo) ? perfis_item_ativo() : NULL;
    const char *nome = perfil && perfil->nome[0] ? perfil->nome : "N";
    int n = 0;
    do { letra[n] = nome[n]; n++; } while (n < 4 && (nome[n] & 192) == 128);
    inicial = letra;
  }
  // `x` + 119 e a borda direita do avatar; as medidas sao as da capsula.
  GfxRect avatar = { x + 119 - REL_AV, cy - REL_AV / 2, REL_AV, REL_AV };
  rel_so_hora(avatar.x + REL_AV - REL_COLA, cy, hora, a);
  rel_fio(avatar.x - REL_GAP - 1, cy, a);
  if (doPerfil && SENSE_TEM(menu_avatar_d21)) { menu_avatar_d21(avatar.x, avatar.y, REL_AV, a); return; }
  sense_cor(avatar, 0.5f, NV_C_SOLID_ROW_FOCUS, a);
  sense_cor(avatar, 0.5f, NV_C_PROFILE_1, 0.34f * a);
  gfx_anel(avatar, 0.5f, 1, GFX_TOK_RGB(NV_C_STROKE_SOFT), GFX_TOK_A(NV_C_STROKE_SOFT) * a);
  TxtLinha l = txt_linha_corta(TXT_PAPEL_CAPTION, inicial, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 30);
  txt_desenhar_alpha(l, avatar.x + (REL_AV - l.w) * 0.5f, cy - l.h * 0.5f, a);
}

typedef enum { SENSE_BASE, SENSE_TESTANDO, SENSE_CAUSA, SENSE_ERRO } SensePalcoEstado;

static inline void sense_palco_arte(GfxRect r, const char *pergunta, const char *hora,
                                    const char *inicial, SensePalcoEstado estado,
                                    const char *arte, float a) {
  int vidro = ajustes_vidro();
  float raio = NV_R_ISLAND / r.h;
  float lavagem = (vidro ? 1.0f : 0.78f) * a;
  sense_sombra(r, NV_R_ISLAND, 24, 64, 0.6f * a);
  if (vidro && SENSE_TEM(gfx_material_tv)) gfx_material_tv(r, raio, GFX_MAT_MODAL, a);
  else if (vidro) gfx_vidro_painel(r, raio, GFX_TOK_A(NV_C_GLASS_MODAL), a);
  else sense_cor(r, raio, NV_C_SOLID_INFO, a);
  if (arte && *arte && SENSE_TEM(tex_obter_palco) && SENSE_TEM(tex_aspecto) && SENSE_TEM(gfx_arte_cover)) {
    GLuint tex = tex_obter_palco(arte);
    if (tex && vidro && SENSE_TEM(gfx_desfocado_tela) && SENSE_TEM(gfx_mini_ativo) && !gfx_mini_ativo())
      tex = gfx_desfocado_tela(tex, arte, NV_BLUR_SURFACE * 2);
    if (tex) gfx_arte_cover(r, tex, tex_aspecto(arte), NV_R_ISLAND, 0, (vidro ? 0.24f : 0.10f) * a);
  }

  // Lavagem do palco Tk0rR. O recorte arredondado pertence ao painel inteiro.
  unsigned esquerda = NV_C_SENSE_BLUE, centro = NV_C_SENSE_CYAN, direita = NV_C_SENSE_VIOLET;
  if (estado == SENSE_TESTANDO) {
    esquerda = NV_C_SENSE_CYAN;
    centro = NV_C_SENSE_VIOLET;
    direita = NV_C_SENSE_MAGENTA;
  } else if (estado == SENSE_ERRO) {
    esquerda = direita = NV_C_PRESSURE_CRIT;
    centro = NV_C_SENSE_VIOLET;
  }
  unsigned meio = estado == SENSE_ERRO ? NV_C_SENSE_VIOLET : NV_C_SENSE_BLUE;
  unsigned luzDireita = estado == SENSE_BASE || estado == SENSE_CAUSA ? NV_C_SENSE_BLUE : NV_C_SENSE_VIOLET;
  if (vidro && estado != SENSE_CAUSA) sense_cor(r, raio, NV_C_GLASS_BG, 0.28f * a);
  gfx_luz_canto(r, raio, 80, -55, 680, GFX_TOK_RGB(esquerda), 0.53f * lavagem);
  gfx_luz_canto(r, raio, 365, -88, 640, GFX_TOK_RGB(meio), 0.36f * lavagem);
  gfx_luz_canto(r, raio, 515, 34, 523, GFX_TOK_RGB(centro), 0.30f * lavagem);
  gfx_luz_canto(r, raio, 775, -68, 650, GFX_TOK_RGB(meio), 0.43f * lavagem);
  gfx_luz_canto(r, raio, 1070, -57, 620, GFX_TOK_RGB(luzDireita), 0.40f * lavagem);
  gfx_luz_canto(r, raio, 1405, 20, 600, GFX_TOK_RGB(direita), 0.39f * lavagem);
  if (vidro && (estado == SENSE_BASE || estado == SENSE_CAUSA))
    gfx_luz_canto(r, raio, 740, -48, 555, GFX_TOK_RGB(NV_C_GLASS_FG), 0.14f * a);
  if (estado == SENSE_CAUSA && vidro && (!arte || !*arte)) {
    gfx_luz_canto(r, raio, 190, 115, 710, GFX_TOK_RGB(NV_C_GLASS_FG), 0.11f * a);
    gfx_luz_canto(r, raio, 1330, 88, 635, GFX_TOK_RGB(NV_C_GLASS_FG), 0.15f * a);
  }
  unsigned borda = vidro ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE;
  gfx_anel(r, raio, 1, GFX_TOK_RGB(borda), GFX_TOK_A(borda) * a);

  float x = r.x + NV_SP_FLOW00_PANEL, cy = r.y + 56;
  GfxRect campo = { x, cy - 28, r.w - 283, 56 };
  sense_cor(campo, 0.5f, vidro ? NV_C_GLASS_BG : NV_C_V3_BG, (vidro ? 0.55f : 1.0f) * a);
  gfx_anel(campo, 0.5f, 1, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
  GfxRect glifo = { x + 19, cy - 12, 24, 24 };
  gfx_luz_canto(campo, 0.5f, 31, 28, 48, GFX_TOK_RGB(NV_C_SENSE_CYAN), 0.38f * a);
  if (SENSE_TEM(gfx_degrade)) {
    const float pos[] = { 0, 0.48f, 1 };
    const unsigned cor[] = { NV_C_SENSE_MAGENTA, NV_C_SENSE_VIOLET, NV_C_SENSE_CYAN };
    float ant = gfx_opacidade_grupo;
    gfx_opacidade_grupo *= a;
    if (SENSE_TEM(gfx_girar)) gfx_girar(-0.78f, x + 31, cy);
    gfx_degrade(glifo, 12, 0, 3, pos, cor);
    if (SENSE_TEM(gfx_sem_girar)) gfx_sem_girar();
    gfx_opacidade_grupo = ant;
  } else sense_cor(glifo, 0.5f, NV_C_SENSE_CYAN, a);
  if (estado == SENSE_ERRO || estado == SENSE_TESTANDO) {
    unsigned tinta = estado == SENSE_ERRO ? NV_C_PRESSURE_CRIT : NV_C_SENSE_CYAN;
    gfx_anel((GfxRect){ x + 15, cy - 16, 32, 32 }, 0.5f, 2, GFX_TOK_RGB(tinta), a);
    if (estado == SENSE_ERRO) {
      sense_cor(glifo, 0.5f, NV_C_GLASS_BG, a);
      sense_cor((GfxRect){ x + 33, cy, 18, 18 }, 0.5f, tinta, a);
      sense_cor((GfxRect){ x + 37, cy + 8, 10, 2 }, 0.5f, NV_C_GLASS_FG, a);
    }
  }
  sense_texto(TXT_PAPEL_BODY_L, pergunta, x + 62, cy, campo.w - 128, NV_C_GLASS_FG, a);
  unsigned chip = vidro ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
  float fim = x + campo.w;
  sense_cor((GfxRect){ fim - 48, cy - 18, 36, 36 }, 0.5f, chip, a);
  gfx_icone((GfxRect){ fim - 39, cy - 9, 18, 18 }, "aj_arrow-up", GFX_TOK_RGB(NV_C_GLASS_FG), 0.66f * a);
  sense_cor((GfxRect){ fim + 14, cy - 24, 48, 48 }, 0.5f, chip, a);
  gfx_icone((GfxRect){ fim + 27, cy - 11, 22, 22 }, "aj_sliders-horizontal", GFX_TOK_RGB(NV_C_GLASS_FG), 0.88f * a);
  sense_relogio(fim + 76, cy, hora, inicial, a);
}

static inline void sense_palco_estado(GfxRect r, const char *pergunta, const char *hora,
                                      const char *inicial, SensePalcoEstado estado, float a) {
  sense_palco_arte(r, pergunta, hora, inicial, estado, NULL, a);
}

static inline void sense_palco(GfxRect r, const char *pergunta, const char *hora,
                               const char *inicial, float a) {
  sense_palco_estado(r, pergunta, hora, inicial, SENSE_BASE, a);
}
#endif
