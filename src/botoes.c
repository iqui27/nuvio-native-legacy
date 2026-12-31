#include "botoes.h"
#include "ajustes.h"
#include "anim.h"
#include "text.h"
#include "movfoco.h"
#include "plrui.h"
#include "layout.h"
#include "ponteiro.h"

// Superficie de repouso do primario: o cinza do painel flutuante (0.055/0.058/
// 0.068) um degrau acima, tingido para o azul do mesmo jeito. Nunca #000 nem
// cinza neutro puro — sobre o painel translucido o neutro puro sai esverdeado.
#define BT_REP_R 0.14f
#define BT_REP_G 0.15f
#define BT_REP_B 0.17f
// Texto em repouso: 235, o mesmo dos selos (badges.h). 255 sobre 0.15 vibra.
#define BT_TEXTO_REP 235

// A COR DO FOCO (dono, 29/09/2026): o acento ESCURECIDO do player de filme,
// e nao o acento cheio. Era a conta de corFocoPlayer (player.c), que agora
// chama esta: o foco dos botoes redondos do filme e o das pilulas do ao vivo e
// do resto do app sao a mesma cor. O acento vai 74% do caminho a partir do
// painel escuro (0.055/0.058/0.068); o branco e o quase branco vao 88%, para
// nao virarem cinza.
// A TINTA continua a regra do dono de 21/09 (ajustes_acento_tinta): so o
// acento branco ou quase branco leva texto escuro. Escurecer so ajuda o texto
// branco sobre cor; o branco escurecido a 88% fica em ~0.89 de luminancia, e
// o texto escuro sobre ele segue com contraste de sobra.
//
// ACENTOS DE 03/10/2026 (acentos-mockup.html): a cor do foco e o PROPRIO
// acento, sem escurecer. Os acentos novos ja foram medidos para isso — os
// profundos estao no limite do branco a 4,6:1 e os claros levam tinta escura;
// escurecer 74% deixaria o Dourado marrom com tinta escura a menos de 7:1, e
// tiraria do botao a assinatura que liga Gradiente e Textura (gfx_rect).
float botao_cor_foco(float *r, float *g, float *b) {
  if (ajustes_player_foco) {   // Claro ou Discreto (gfx.h)
    float c = ajustes_player_foco == 1 ? 0.957f : 0.30f;
    if (r) *r = c;
    if (g) *g = c;
    if (b) *b = c;
    return ajustes_player_foco == 1 ? 0.043f : 1.0f;
  }
  return ajustes_acento_tinta(r, g, b);
}

// Foco no VIDRO: a mesma pilula cheia de gfx_vidro_pilula_cheia, mas na cor
// escurecida de botao_cor_foco — com vidro ou sem, o botao focado e da mesma cor.
static void vidroFoco(GfxRect r, float foco, float a) {
  float fr, fg, fb, f = foco < 0.0f ? 0.0f : (foco > 1.0f ? 1.0f : foco);
  if (f <= 0.01f || a <= 0.001f) return;
  botao_cor_foco(&fr, &fg, &fb);
  gfx_cor(r, 0.5f, fr, fg, fb, f * a);
}

void botao_luz(GfxRect r, float foco, float a) {
  float fr, fg, fb;
  GfxRect luz;
  if (foco < 0.01f) return;
  // Vidro: foco e a pilula branca, sem brilho colorido por tras.
  if (ajustes_vidro() || ajustes_player_foco) return;
  botao_cor_foco(&fr, &fg, &fb);
  // 0,9x a altura de folga em cada lado e alpha 0,35 x mola: a luz da pilula
  // em foco do menu lateral, copiada e nao reinterpretada.
  luz.x = r.x - r.h * 0.9f; luz.y = r.y - r.h * 0.9f;
  luz.w = r.w + r.h * 1.8f; luz.h = r.h * 2.8f;
  gfx_rect(luz, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, fr, fg, fb, 0.35f * foco * a);
}

float botao_largura(const char *rotulo, const char *icone, int primario) {
  TxtLinha l = txt_linha(TXT_DET_BOTAO, rotulo, 0, 0, 0, 255);
  float w = (float)l.w + (primario ? BOTAO_PAD_X : BOTAO_PAD_X2) * 2.0f;
  if (icone && icone[0]) w += BOTAO_ICONE + BOTAO_ICONE_GAP;
  return w;
}

static int desenharSuperficie(GfxRect r, float foco, float a, float *tiOut) {
  float fr, fg, fb, ti = botao_cor_foco(&fr, &fg, &fb);
  if (tiOut) *tiOut = ti;
  if (layout_desktop_ativo()) {
    gfx_cor(r,.5f,1,1,1,(.12f+.08f*foco)*a);
    if (!ponteiro_mouse() && foco>.01f) gfx_anel(r,.5f,2/gfx_escala(),fr,fg,fb,foco*a);
    return 1;
  }
  if (ajustes_vidro()) {
    // Acao principal: em repouso o vidro leva a lavagem e o aro do realce (e
    // assim o tema continua visivel); em foco, a pilula CHEIA no realce, como
    // na 2.0.8. A pilula de vidro com lavagem deixava o foco apagado e com
    // degrade (dono, 14/12/2026).
    gfx_vidro_painel_acento(r, 0.5f, 0.55f, a);
    vidroFoco(r, foco, a);
    return 2;
  }
  botao_luz(r, foco, a);
  gfx_cor(r, 0.5f, anim_mistura(BT_REP_R, fr, foco),
          anim_mistura(BT_REP_G, fg, foco), anim_mistura(BT_REP_B, fb, foco), a);
  return 0;
}

int botao_superficie(GfxRect r, float foco, float a) {
  float ti;
  int modo = desenharSuperficie(r, foco, a, &ti);
  if (modo == 1) return 243;
  if (modo == 2) return gfx_vidro_tinta(foco);
  return foco >= 0.5f ? (int)(ti * 255.0f + 0.5f) : BT_TEXTO_REP;
}

unsigned botao_superficie_rgb(GfxRect r, float foco, float a) {
  int modo = desenharSuperficie(r, foco, a, NULL);
  if (modo == 1) return GFX_CINZA_RGB(243);
  if (modo == 2) return gfx_vidro_tinta_rgb(foco);
  return foco >= 0.5f ? ajustes_tinta_preenchimento(18, 255) : GFX_CINZA_RGB(BT_TEXTO_REP);
}

enum PilulaEstilo { PILULA_PADRAO, PILULA_SEM_ARO, PILULA_PLANA };
static void desenharPilula(GfxRect r, const char *rotulo, const char *icone,
                          float foco, int primario, int alinhar, float a,
                          enum PilulaEstilo estilo) {
  float fr, fg, fb;
  ajustes_acento(&fr, &fg, &fb);
  int emFoco = foco >= 0.5f;
  unsigned tinta = emFoco ? ajustes_tinta_preenchimento(18, 255) : GFX_CINZA_RGB(BT_TEXTO_REP);
  int vidro = ajustes_vidro();
  float raio = 0.5f;
  TxtLinha l;
  float temIcone = (icone && icone[0]) ? 1.0f : 0.0f;
  float grupo, x0, padx = primario ? BOTAO_PAD_X : BOTAO_PAD_X2;

  if (layout_tv_ativo()) {
    float k = anim_clamp(foco, 0.0f, 1.0f), q = ajustes_foco_branco() ? 1.0f - k * k : 1.0f;
    if (q > 0.004f) {
      if (vidro) gfx_vidro_painel_sem_aro(r, raio, 0.55f, a * q);
      else gfx_cor(r, raio, BT_REP_R, BT_REP_G, BT_REP_B, a * q);
    }
    if (!ajustes_foco_branco()) {
      if (k > 0.004f) gfx_cor((GfxRect){ r.x - 4.0f * k, r.y - 4.0f * k, r.w + 8.0f * k, r.h + 8.0f * k }, raio, 1, 1, 1, 0.17f * k * a);
      tinta = GFX_CINZA_RGB(emFoco ? 255 : BT_TEXTO_REP);
    } else {
      if (k > 0.004f) movfoco_acetinado(r, 1.0f, k, a);
      tinta = movfoco_tinta(k, 1.0f) >> 8;
    }
  } else if (estilo != PILULA_PADRAO) {
    if (vidro) gfx_vidro_painel_sem_aro(r, raio, 0.55f, a);
    else gfx_cor(r, raio, BT_REP_R, BT_REP_G, BT_REP_B, a);
    if (estilo == PILULA_PLANA) {
      if (foco * a > 0.002f) gfx_cor(r, raio, fr, fg, fb, foco * a);
    } else plrui_pilula_foco(r, foco * a);
  } else if (vidro) {
    // O mesmo vidro nos dois tamanhos: a hierarquia continua sendo a altura
    // (72 x 56) e a lavagem do realce so vai no primario. O foco e a pilula
    // cheia no realce (branca no tema padrao) com a tinta que contrasta.
    if (primario) {
      int cinza = botao_superficie(r, foco, a);
      tinta = layout_desktop_ativo() ? GFX_CINZA_RGB(cinza) : gfx_vidro_tinta_rgb(foco);
    }
    else {
      gfx_vidro_painel(r, 0.5f, 0.55f, a);
      vidroFoco(r, foco, a);
      tinta = gfx_vidro_tinta_rgb(foco);
    }
  } else if (primario) {
    botao_superficie(r, foco, a);
    if (emFoco && layout_desktop_ativo()) tinta = GFX_CINZA_RGB(ajustes_tinta_foco());
  } else {
    botao_luz(r, foco, a);
    if (layout_tv_ativo()) {
      gfx_cor(r, raio, anim_mistura(0.110f, fr, foco),
              anim_mistura(0.114f, fg, foco), anim_mistura(0.133f, fb, foco), a);
      if (ajustes_vidro_contorno() && !gfx_vidro_sem_aro && foco < 0.99f)
        gfx_anel(r, raio, 1.0f, 1, 1, 1, 0.18f * (1.0f - foco) * a);
    } else {
      gfx_cor(r, raio, anim_mistura(BT_REP_R, fr, foco),
              anim_mistura(BT_REP_G, fg, foco), anim_mistura(BT_REP_B, fb, foco),
              (0.82f + 0.18f * foco) * a);
      if (!gfx_vidro_sem_aro && foco < 0.99f)
        gfx_anel(r, raio, 1.5f, 1, 1, 1, 0.22f * (1.0f - foco) * a);
    }
  }

  l = txt_linha(TXT_DET_BOTAO, rotulo, GFX_RGB_BYTES(tinta), 255);
  grupo = (float)l.w + temIcone * (BOTAO_ICONE + BOTAO_ICONE_GAP);
  x0 = alinhar ? r.x + padx : r.x + (r.w - grupo) * 0.5f;
  if (temIcone > 0.0f) {
    GfxRect ig = { x0, r.y + (r.h - BOTAO_ICONE) * 0.5f, BOTAO_ICONE, BOTAO_ICONE };
    gfx_icone(ig, icone, GFX_RGB_NORMALIZADO(tinta), a);
    x0 += BOTAO_ICONE + BOTAO_ICONE_GAP;
  }
  txt_desenhar_alpha(l, x0, r.y + (r.h - (float)l.h) * 0.5f, a);
}

void botao_pilula(GfxRect r, const char *rotulo, const char *icone,
                  float foco, int primario, int alinhar, float a) {
  desenharPilula(r, rotulo, icone, foco, primario, alinhar, a, PILULA_PADRAO);
}
void botao_pilula_sem_aro(GfxRect r, const char *rotulo, const char *icone,
                         float foco, int primario, int alinhar, float a) {
  desenharPilula(r, rotulo, icone, foco, primario, alinhar, a, PILULA_SEM_ARO);
}
void botao_pilula_plana(GfxRect r, const char *rotulo, const char *icone,
                       float foco, int primario, int alinhar, float a) {
  desenharPilula(r, rotulo, icone, foco, primario, alinhar, a, PILULA_PLANA);
}

void botao_disco(GfxRect r, const char *icone, float foco, float a) {
  float fr, fg, fb;
  ajustes_acento(&fr, &fg, &fb);
  unsigned tinta = GFX_CINZA_RGB(255);
  int vidro = ajustes_vidro();
  // O glifo mede um terco do disco — proporcao medida no aparelho (detail.h,
  // NV_DETW2_CIRC_GLIFO).
  float g = r.w * 0.333f;
  GfxRect ig = { r.x + (r.w - g) * 0.5f, r.y + (r.h - g) * 0.5f, g, g };
  if (vidro) {
    if (foco >= 0.5f) tinta = gfx_vidro_tinta_rgb(foco);
    gfx_vidro_painel(r, 0.5f, 0.55f, a);
    vidroFoco(r, foco, a);
  } else {
    if (foco >= 0.5f) tinta = ajustes_tinta_preenchimento(18, 255);
    botao_luz(r, foco, a);
    gfx_cor(r, 0.5f, anim_mistura(BT_REP_R, fr, foco),
            anim_mistura(BT_REP_G, fg, foco), anim_mistura(BT_REP_B, fb, foco), a);
  }
  gfx_icone(ig, icone, GFX_RGB_NORMALIZADO(tinta), a);
}
