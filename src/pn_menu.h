// pn_menu.h — Menu flutuante ancorado na pílula que o abriu (PR 14 · prancha 29fde6cd).
// Compartilha a mesma superfície de vidro (desfoque 40, canto 28, sem contorno) e a mesma
// ponta de 18 px com pn_dica (PR 15).
#ifndef NV_PN_MENU_H
#define NV_PN_MENU_H
#include "ajustes.h"
#include "anim.h"
#include "focovivo.h"
#include "gfx.h"
#include "idioma.h"
#include "nv_tokens.h"
#include "padrao_nuvio.h"
#include "tex_cache.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define PN_MENU_MAX        32
#define PN_MENU_MIN_W     340.0f
#define PN_MENU_RAIO       28.0f
#define PN_MENU_LINHA_H    64.0f
#define PN_MENU_LINHA_R    20.0f
#define PN_MENU_PAD        12.0f
#define PN_MENU_PONTA      18.0f
#define PN_MENU_ABRIR_MS  340.0f
#define PN_MENU_OP_IN_MS  220.0f
#define PN_MENU_FECHAR_MS 200.0f
#define PN_MENU_OP_OUT_MS 160.0f

typedef struct {
  char rotulo[96];
  char subtitulo[96];
  char contagem[32];
  const char *icone;
  const char *logo;
  int apagado;
  int valor;
} PnMenuItem;

typedef struct {
  int aberto;
  int fechando;
  int id;              // identificador do chamador (ex.: 0=Tipo, 1=Genero, 2=Ordem, 3=Assistidos)
  char titulo[64];
  GfxRect ancora;
  PnMenuItem itens[PN_MENU_MAX];
  int n;
  int escolhido;       // índice selecionado atual
  int foco;            // índice em foco
  int scroll;
  Uint32 tIni;
} PnMenu;

static inline float pn_balao_mola(float t) {
  t = anim_clamp(t, 0.0f, 1.0f);
  float u = 1.0f - t;
  return 1.0f - u * u * u;
}

// Superfície comum de pn_menu (PR 14) e pn_dica (PR 15):
// vidro com desfoque 40 (sólido quando "Vidro" desligado ou efeitos mínimos), sem contorno,
// sombra 0 24 60 55%, ponta de 18 px apontando para cima em `pontaX`.
static inline void pn_balao_superficie(GfxRect r, float pontaX, float a) {
  if (a <= 0.004f) return;
  float px = anim_clamp(pontaX, r.x + PN_MENU_RAIO + 8.0f, r.x + r.w - PN_MENU_RAIO - 8.0f);
  if (!gfx_efeitos_minimos())
    gfx_sombra_caixa(r, PN_MENU_RAIO, 0.0f, 24.0f, 60.0f, (unsigned)(0.55f * a * 255.0f));
  // Ponta 18 px (triângulo suave acima da borda superior, sem contorno)
  { int segs = 6;
    float half = PN_MENU_PONTA * 0.5f;
    for (int i = 0; i < segs; i++) {
      float frac = (float)(i + 1) / (float)segs;
      float w = PN_MENU_PONTA * frac;
      float h = half / (float)segs + 0.75f;
      float y = r.y - half + (float)i * (half / (float)segs);
      gfx_cor((GfxRect){ px - w * 0.5f, y, w, h }, i == 0 ? 0.45f : 0.0f,
              GFX_TOK_RGB(NV_C_GLASS_SOLID), (ajustes_vidro() ? 0.92f : 1.0f) * a);
    } }
  if (ajustes_vidro() && !gfx_efeitos_minimos()) {
    int semAroAnt = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    gfx_vidro_material(r, PN_MENU_RAIO / r.h, GFX_VIDRO_DENS, a);
    gfx_vidro_sem_aro = semAroAnt;
  } else {
    gfx_cor(r, PN_MENU_RAIO / r.h, GFX_TOK_RGB(NV_C_GLASS_SOLID), a);
  }
}

static inline int pn_menu_visivel(const PnMenu *m, Uint32 agora) {
  if (!m) return 0;
  if (m->aberto) return 1;
  if (m->fechando && (float)(agora - m->tIni) < PN_MENU_FECHAR_MS) return 1;
  return 0;
}

static inline void pn_menu_abrir(PnMenu *m, int id, const char *titulo, GfxRect ancora,
                                 const PnMenuItem *itens, int n, int escolhido, Uint32 agora) {
  if (!m || n <= 0) return;
  memset(m, 0, sizeof *m);
  m->aberto = 1;
  m->fechando = 0;
  m->id = id;
  snprintf(m->titulo, sizeof m->titulo, "%s", titulo ? titulo : "");
  m->ancora = ancora;
  if (n > PN_MENU_MAX) n = PN_MENU_MAX;
  memcpy(m->itens, itens, (size_t)n * sizeof(PnMenuItem));
  m->n = n;
  m->escolhido = (escolhido >= 0 && escolhido < n) ? escolhido : 0;
  m->foco = m->escolhido;
  m->tIni = agora ? agora : 1u;
}

static inline void pn_menu_fechar(PnMenu *m, Uint32 agora) {
  if (!m || !m->aberto) return;
  m->aberto = 0;
  m->fechando = 1;
  m->tIni = agora ? agora : 1u;
}

// Devolve: 0 = ignorado, 1 = consumido (navegou/fechou), 2 = confirmou (ler m->foco / m->itens[m->foco].valor)
static inline int pn_menu_evento(PnMenu *m, SDL_Keycode k, int ehVoltar, Uint32 agora) {
  if (!m || !m->aberto) return 0;
  if (ehVoltar || k == SDLK_LEFT || k == SDLK_RIGHT) {
    pn_menu_fechar(m, agora);
    return 1;
  }
  if (k == SDLK_UP) {
    if (m->foco > 0) m->foco--;
    return 1;
  }
  if (k == SDLK_DOWN) {
    if (m->foco + 1 < m->n) m->foco++;
    return 1;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    m->escolhido = m->foco;
    pn_menu_fechar(m, agora);
    return 2;
  }
  return 1;
}

static inline void pn_menu_desenhar(PnMenu *m, Uint32 agora, int reduzido) {
  if (!pn_menu_visivel(m, agora)) { if (m) m->fechando = 0; return; }
  float ms = (float)(agora - m->tIni);
  float tEsc, op;
  if (m->aberto) {
    tEsc = reduzido ? 1.0f : pn_balao_mola(ms / PN_MENU_ABRIR_MS);
    op   = reduzido ? 1.0f : pn_balao_mola(ms / PN_MENU_OP_IN_MS);
  } else {
    tEsc = reduzido ? 0.0f : 1.0f - pn_balao_mola(ms / PN_MENU_FECHAR_MS);
    op   = reduzido ? 0.0f : 1.0f - pn_balao_mola(ms / PN_MENU_OP_OUT_MS);
    if (ms >= PN_MENU_FECHAR_MS) { m->fechando = 0; return; }
  }
  if (op <= 0.004f) return;

  // Véu 35% sobre a tela mantendo a grade visível atrás
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_BG), 0.35f * op);

  // Largura mínima 340, cresce com o texto (e subtítulo se houver)
  int temSub = 0;
  float w = PN_MENU_MIN_W;
  for (int i = 0; i < m->n; i++) {
    if (m->itens[i].subtitulo[0]) temSub = 1;
    float lw = (float)txt_largura(TXT_VOD_22B, m->itens[i].rotulo) + 88.0f;
    if (m->itens[i].subtitulo[0]) {
      float sw = (float)txt_largura(TXT_VOD_16R, m->itens[i].subtitulo) + 88.0f;
      if (sw > lw) lw = sw;
    }
    if (m->itens[i].icone || m->itens[i].logo) lw += 46.0f;
    if (m->itens[i].contagem[0]) lw += (float)txt_largura(TXT_VOD_18M, m->itens[i].contagem) + 28.0f;
    if (lw > w) w = lw;
  }
  if (temSub && w < 410.0f) w = 410.0f;
  if (w > 560.0f) w = 560.0f;

  float rowH = temSub ? 76.0f : PN_MENU_LINHA_H;
  int maxVis = 8;
  int vis = m->n < maxVis ? m->n : maxVis;
  if (m->foco < m->scroll) m->scroll = m->foco;
  if (m->foco >= m->scroll + vis) m->scroll = m->foco - vis + 1;
  if (m->scroll < 0) m->scroll = 0;

  float cabH = m->titulo[0] ? 42.0f : 0.0f;
  float h = PN_MENU_PAD * 2.0f + cabH + (float)vis * rowH;

  // Ancorado abaixo da pílula, alinhado à esquerda dela; perto da borda direita alinha pela direita
  float pontaX = m->ancora.x + m->ancora.w * 0.5f;
  float x = m->ancora.x;
  if (x + w > NV_TELA_W - 64.0f) x = m->ancora.x + m->ancora.w - w;
  if (x + w < pontaX + PN_MENU_RAIO + 12.0f) x = pontaX + PN_MENU_RAIO + 12.0f - w;
  if (x + w > NV_TELA_W - 36.0f) x = NV_TELA_W - 36.0f - w;
  if (x < 64.0f) x = 64.0f;
  float y = m->ancora.y + m->ancora.h + 14.0f;
  if (y + h > NV_TELA_H - 36.0f) y = NV_TELA_H - 36.0f - h;

  GfxRect panel = { x, y, w, h };
  float esc = anim_mistura(0.86f, 1.0f, tEsc);
  float dy  = anim_mistura(-8.0f, 0.0f, tEsc);

  gfx_transformar(pontaX, y - 10.0f, esc, 0.0f, dy);
  pn_balao_superficie(panel, pontaX, op);

  if (m->titulo[0]) {
    char up[96];
    idioma_maiusc_em(ajustes_idioma(), up, sizeof up, m->titulo);
    txt_tracking(TXT_PAPEL_MIN, up, GFX_TOK_BYTES(NV_C_GLASS_FG_55),
                 x + PN_MENU_PAD + 16.0f, y + PN_MENU_PAD + 10.0f, 0.65f * op, 1.0f);
  }

  static char focoDono;
  int claro = ajustes_foco_branco();
  int temScroll = m->n > vis;
  float padDir = temScroll ? 10.0f : 0.0f;
  for (int i = m->scroll; i < m->scroll + vis && i < m->n; i++) {
    GfxRect row = { x + PN_MENU_PAD, y + PN_MENU_PAD + cabH + (float)(i - m->scroll) * rowH,
                    w - PN_MENU_PAD * 2.0f - padDir, rowH };
    float f = pn_vivo(&focoDono, m->id * 64 + i, i == m->foco && m->aberto);
    float tInk = claro ? pn_luz(f) : 0.0f;
    float itemA = (m->itens[i].apagado && f < 0.5f) ? 0.58f : 1.0f;
    if (f > 0.004f) pn_foco(row, PN_MENU_LINHA_R, f * op);

    unsigned cPri = pn_mistura(NV_C_GLASS_FG, NV_C_GLASS_BG, tInk);
    unsigned cMut = pn_mistura(NV_C_GLASS_FG_66, fluxo00_alfa(NV_C_GLASS_BG, 0.60f), tInk);
    float rx = row.x + 18.0f, yc = row.y + row.h * 0.5f;

    if (m->itens[i].logo && m->itens[i].logo[0]) {
      GLuint ltex = tex_obter_larg(m->itens[i].logo, 40.0f);
      if (ltex) {
        gfx_rect((GfxRect){ rx, yc - 14.0f, 28.0f, 28.0f }, ltex, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, op * itemA);
        rx += 42.0f;
      } else if (m->itens[i].icone && m->itens[i].icone[0]) {
        GfxRect ic = { rx, yc - 14.0f, 28.0f, 28.0f };
        gfx_cor(ic, 0.5f, GFX_TOK_RGB(cPri), (tInk > 0.5f ? 0.12f : 0.14f) * op * itemA);
        gfx_icone((GfxRect){ ic.x + 6.0f, ic.y + 6.0f, 16.0f, 16.0f }, m->itens[i].icone, GFX_TOK_RGB(cPri), op * itemA);
        rx += 42.0f;
      }
    } else if (m->itens[i].icone && m->itens[i].icone[0]) {
      GfxRect ic = { rx, yc - 14.0f, 28.0f, 28.0f };
      gfx_cor(ic, 0.5f, GFX_TOK_RGB(cPri), (tInk > 0.5f ? 0.12f : 0.14f) * op * itemA);
      gfx_icone((GfxRect){ ic.x + 6.0f, ic.y + 6.0f, 16.0f, 16.0f }, m->itens[i].icone, GFX_TOK_RGB(cPri), op * itemA);
      rx += 42.0f;
    }

    // Check à direita no valor escolhido
    float dir = row.x + row.w - 18.0f;
    if (i == m->escolhido) {
      gfx_icone((GfxRect){ dir - 22.0f, yc - 11.0f, 22.0f, 22.0f }, "aj_check", GFX_TOK_RGB(cPri), op);
      dir -= 34.0f;
    }
    if (m->itens[i].contagem[0]) {
      TxtLinha cl = txt_linha_bruta(TXT_VOD_18M, m->itens[i].contagem, GFX_TOK_BYTES(cMut), 255);
      dir -= (float)cl.w;
      txt_desenhar_alpha(cl, dir, yc - (float)cl.h * 0.5f, GFX_TOK_A(cMut) * op * itemA);
      dir -= 14.0f;
    }

    TxtEstilo te = (i == m->escolhido || f > 0.5f) ? TXT_VOD_22B : TXT_VOD_22M;
    float maxTxtW = fmaxf(80.0f, dir - rx);
    TxtLinha tl = txt_linha_corta_bruta(te, m->itens[i].rotulo, GFX_TOK_BYTES(cPri), 255, maxTxtW);
    if (m->itens[i].subtitulo[0]) {
      TxtLinha sl = txt_linha_corta_bruta(TXT_VOD_16R, m->itens[i].subtitulo, GFX_TOK_BYTES(cMut), 255, maxTxtW);
      txt_desenhar_alpha(tl, rx, row.y + 13.0f, op * itemA);
      txt_desenhar_alpha(sl, rx, row.y + 44.0f, GFX_TOK_A(cMut) * op * itemA);
    } else {
      txt_desenhar_alpha(tl, rx, yc - (float)tl.h * 0.5f, op * itemA);
    }
  }
  if (temScroll) {
    float trilho = (float)vis * rowH;
    float peg = fmaxf(44.0f, trilho * (float)vis / (float)m->n);
    float sx = x + w - 12.0f, sy = y + PN_MENU_PAD + cabH;
    gfx_cor((GfxRect){ sx, sy, 4.0f, trilho }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.14f * op);
    gfx_cor((GfxRect){ sx, sy + (trilho - peg) * (float)m->scroll / (float)(m->n - vis), 4.0f, peg },
            0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.45f * op);
  }
  gfx_sem_transformar();
}
#endif
