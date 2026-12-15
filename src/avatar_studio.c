// Studio de avatares v1 (OPa2d · 1920x1080): editor 6 indices + rodape.
#include "avatar_studio.h"
#include "avatar_kit.h"
#include "avatar_store.h"
#include "ajustes.h"
#include "anim.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "logoapp.h"
#include "nv_tokens.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
  ST_LIN_SKIN = 0,
  ST_LIN_CUT,
  ST_LIN_HAIR,
  ST_LIN_GEAR,
  ST_LIN_ACCENT,
  ST_LIN_FACE,
  ST_LIN_RODAPE,
  ST_LIN_TOTAL
};

enum { ST_MAX_COLS = 5 };

// Geometria 1:1 do Studio em 1920x1080 (studio.css + DIAGNOSTICO §2.2).
#define ST_LOGO_X        64.0f
#define ST_LOGO_Y        52.0f
#define ST_LOGO_LADO     64.0f

#define ST_ESQ_X        120.0f
#define ST_ESQ_Y        218.0f
#define ST_ESQ_W        700.0f
#define ST_PREVIA_LADO  484.0f

#define ST_DIR_X        946.0f
#define ST_DIR_Y         99.0f
#define ST_DIR_W        860.0f
#define ST_ROTULO_W     202.0f
#define ST_LIN_H        104.0f
#define ST_LIN_Y0       226.0f

#define ST_SWATCH_LADO   52.0f
#define ST_SWATCH_GAP    24.0f
#define ST_SWATCH_CHECK  28.0f

#define ST_PILULA_H      58.0f
#define ST_PILULA_PAD    24.0f
#define ST_PILULA_GAP    14.0f

#define ST_RODAPE_MT     48.0f
#define ST_RODAPE_H      74.0f
#define ST_RODAPE_PAD    36.0f
#define ST_RODAPE_GAP    14.0f

#define ST_HALO_W      1360.0f
#define ST_HALO_H      1160.0f
#define ST_HALO_ALFA   (68.0f / 255.0f)

static const unsigned CORES_SKIN[AVATAR_KIT_SKIN_N] = {
  NV_C_AV_SKIN_0, NV_C_AV_SKIN_1, NV_C_AV_SKIN_2, NV_C_AV_SKIN_3, NV_C_AV_SKIN_4
};
static const unsigned CORES_HAIR[AVATAR_KIT_HAIR_N] = {
  NV_C_AV_HAIR_0, NV_C_AV_HAIR_1, NV_C_AV_HAIR_2, NV_C_AV_HAIR_3, NV_C_AV_HAIR_4
};
static const unsigned CORES_ACCENT[AVATAR_KIT_ACCENT_N] = {
  NV_C_AV_ACCENT_0, NV_C_AV_ACCENT_1, NV_C_AV_ACCENT_2, NV_C_AV_ACCENT_3, NV_C_AV_ACCENT_4
};

static int aberto;
static int perfilAlvo;
static char nomePerfil[64];
static NvLook original;
static NvLook copia;
static int focoLin;
static int focoCol;
static int erroSalvar;

static unsigned geracao;
static unsigned geracaoPronta;
static GLuint previaTex;
static unsigned previaCtxGen;

static float animEntrada;
static float animHairAtivo;
static float haloR, haloG, haloB;
static float animFoco[ST_LIN_TOTAL][ST_MAX_COLS];

static int linhaDesabilitada(int lin) {
  return lin == ST_LIN_HAIR && copia.cut == 3;
}

static int linhaEhSwatch(int lin) {
  return lin == ST_LIN_SKIN || lin == ST_LIN_HAIR || lin == ST_LIN_ACCENT;
}

static int colunasDaLinha(int lin) {
  switch (lin) {
    case ST_LIN_SKIN:   return AVATAR_KIT_SKIN_N;
    case ST_LIN_CUT:    return AVATAR_KIT_CUT_N;
    case ST_LIN_HAIR:   return AVATAR_KIT_HAIR_N;
    case ST_LIN_GEAR:   return AVATAR_KIT_GEAR_N;
    case ST_LIN_ACCENT: return AVATAR_KIT_ACCENT_N;
    case ST_LIN_FACE:   return AVATAR_KIT_FACE_N;
    case ST_LIN_RODAPE: return 2;
    default:            return 0;
  }
}

static int valorDaLinha(int lin) {
  switch (lin) {
    case ST_LIN_SKIN:   return copia.skin;
    case ST_LIN_CUT:    return copia.cut;
    case ST_LIN_HAIR:   return copia.hair;
    case ST_LIN_GEAR:   return copia.gear;
    case ST_LIN_ACCENT: return copia.accent;
    case ST_LIN_FACE:   return copia.face;
    default:            return 0;
  }
}

static void aplicarValorLinha(int lin, int col) {
  int n = colunasDaLinha(lin);
  if (col < 0 || col >= n || linhaDesabilitada(lin)) return;
  int mudou = 0;
  switch (lin) {
    case ST_LIN_SKIN:   mudou = copia.skin != col;   copia.skin = col;   break;
    case ST_LIN_CUT:    mudou = copia.cut != col;    copia.cut = col;    break;
    case ST_LIN_HAIR:   mudou = copia.hair != col;   copia.hair = col;   break;
    case ST_LIN_GEAR:   mudou = copia.gear != col;   copia.gear = col;   break;
    case ST_LIN_ACCENT: mudou = copia.accent != col; copia.accent = col; break;
    case ST_LIN_FACE:   mudou = copia.face != col;   copia.face = col;   break;
    default: return;
  }
  if (mudou) {
    geracao++;
    if (!geracao) geracao = 1;
    erroSalvar = 0;
  }
}

static unsigned corSwatch(int lin, int col) {
  if (col < 0) col = 0;
  if (lin == ST_LIN_SKIN)   return CORES_SKIN[col < AVATAR_KIT_SKIN_N ? col : 0];
  if (lin == ST_LIN_HAIR)   return CORES_HAIR[col < AVATAR_KIT_HAIR_N ? col : 0];
  if (lin == ST_LIN_ACCENT) return CORES_ACCENT[col < AVATAR_KIT_ACCENT_N ? col : 0];
  return NV_C_AV_STUDIO_BTN;
}

static const char *rotuloLinha(int lin) {
  switch (lin) {
    case ST_LIN_SKIN:   return i18n("Tom de pele");
    case ST_LIN_CUT:    return i18n("Cabelo");
    case ST_LIN_HAIR:   return i18n("Cor do cabelo");
    case ST_LIN_GEAR:   return i18n("Acessórios");
    case ST_LIN_ACCENT: return i18n("Acento");
    case ST_LIN_FACE:   return i18n("Expressão");
    default:            return "";
  }
}

static const char *rotuloPilula(int lin, int col) {
  if (lin == ST_LIN_CUT) {
    switch (col) {
      case 0: return i18n("Ondulado");
      case 1: return i18n("Cachos");
      case 2: return i18n("Longo");
      case 3: return i18n("Touca");
      default: return "";
    }
  }
  if (lin == ST_LIN_GEAR) {
    switch (col) {
      case 0: return i18n("Nenhum");
      case 1: return i18n("Fones");
      case 2: return i18n("Óculos");
      case 3: return i18n("Ambos");
      default: return "";
    }
  }
  if (lin == ST_LIN_FACE) {
    switch (col) {
      case 0: return i18n("Sorriso");
      case 1: return i18n("Piscada");
      case 2: return i18n("Risada");
      default: return "";
    }
  }
  return "";
}

static unsigned corComAlfa(unsigned tok, float alfa) {
  float a = anim_clamp(GFX_TOK_A(tok) * alfa, 0.0f, 1.0f);
  unsigned a8 = (unsigned)(a * 255.0f + 0.5f);
  if (a8 > 255u) a8 = 255u;
  return (tok & ~255u) | a8;
}

static void liberarPrevia(void) {
  if (previaTex && previaCtxGen == gfx_ctx_geracao()) {
    gfx_tex_rgba_destruir(previaTex);
  }
  previaTex = 0;
  previaCtxGen = 0;
  geracaoPronta = 0;
}

void avatar_studio_abrir(int perfilIndice, const char *nome, Uint32 agora) {
  (void)agora;
  liberarPrevia();
  perfilAlvo = perfilIndice > 0 ? perfilIndice : 1;
  if (nome && nome[0]) snprintf(nomePerfil, sizeof nomePerfil, "%s", nome);
  else nomePerfil[0] = 0;

  if (!avatar_store_carregar_receita(perfilAlvo, &original)) {
    original = avatar_kit_exemplo(perfilAlvo - 1);
  }
  copia = original;
  erroSalvar = 0;
  aberto = 1;
  focoLin = ST_LIN_SKIN;
  focoCol = copia.skin;

  geracao++;
  if (!geracao) geracao = 1;
  geracaoPronta = 0;

  int red = ajustes_animacoes_reduzidas();
  animEntrada = red ? 1.0f : 0.0f;
  animHairAtivo = copia.cut == 3 ? 0.20f : 1.0f;

  unsigned ac = CORES_ACCENT[copia.accent >= 0 && copia.accent < AVATAR_KIT_ACCENT_N ? copia.accent : 0];
  haloR = GFX_TOK_R(ac);
  haloG = GFX_TOK_G(ac);
  haloB = GFX_TOK_B(ac);

  memset(animFoco, 0, sizeof animFoco);
  if (focoCol >= 0 && focoCol < ST_MAX_COLS) animFoco[focoLin][focoCol] = 1.0f;
}

int avatar_studio_aberto(void) {
  return aberto;
}

void avatar_studio_fechar(void) {
  aberto = 0;
  erroSalvar = 0;
  liberarPrevia();
  avatar_kit_liberar_cache();
}

static void moverLinha(int delta) {
  int lin = focoLin;
  for (int passo = 0; passo < ST_LIN_TOTAL; passo++) {
    lin += delta;
    if (lin < 0 || lin >= ST_LIN_TOTAL) return;
    if (!linhaDesabilitada(lin)) {
      focoLin = lin;
      focoCol = (lin == ST_LIN_RODAPE) ? 0 : valorDaLinha(lin);
      return;
    }
  }
}

static int confirmarSalvar(void) {
  if (avatar_store_salvar(perfilAlvo, copia) == 0) {
    avatar_studio_fechar();
    return 1;
  }
  erroSalvar = 1;
  return 0;
}

int avatar_studio_evento(const SDL_Event *e) {
  if (!aberto || !e) return 0;
  if (e->type != SDL_KEYDOWN) return 0;

  SDL_Keycode k = e->key.keysym.sym;
  int ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT);
  int voltar = nv_tecla_voltar(e);
  if (e->key.repeat && (ok || voltar)) return 0;

  if (voltar) {
    avatar_studio_fechar();
    return -1;
  }

  if (k == SDLK_UP) {
    moverLinha(-1);
    return 0;
  }
  if (k == SDLK_DOWN) {
    moverLinha(1);
    return 0;
  }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int n = colunasDaLinha(focoLin);
    int dir = (k == SDLK_RIGHT) ? 1 : -1;
    int novo = focoCol + dir;
    if (novo >= 0 && novo < n) {
      focoCol = novo;
      if (focoLin < ST_LIN_RODAPE) aplicarValorLinha(focoLin, focoCol);
    }
    return 0;
  }
  if (ok) {
    if (focoLin == ST_LIN_RODAPE) {
      if (focoCol == 0) return confirmarSalvar();
      avatar_studio_fechar();
      return -1;
    }
    aplicarValorLinha(focoLin, focoCol);
    return 0;
  }
  return 0;
}

static void focarOpcaoPonteiro(int lin, int col) {
  if (!aberto || lin < 0 || lin >= ST_LIN_TOTAL) return;
  if (linhaDesabilitada(lin)) return;
  int n = colunasDaLinha(lin);
  if (col < 0 || col >= n) return;
  focoLin = lin;
  focoCol = col;
}

static void ativarOpcaoPonteiro(int lin, int col) {
  if (!aberto || lin < 0 || lin >= ST_LIN_RODAPE) return;
  if (linhaDesabilitada(lin)) return;
  int n = colunasDaLinha(lin);
  if (col < 0 || col >= n) return;
  focoLin = lin;
  focoCol = col;
  aplicarValorLinha(lin, col);
}

static void recompoPreviaSeNecessario(void) {
  unsigned ctx = gfx_ctx_geracao();
  if (previaTex && previaCtxGen != ctx) {
    previaTex = 0;
    previaCtxGen = 0;
    geracaoPronta = 0;
  }
  if (geracao == geracaoPronta) return;

  unsigned alvoGen = geracao;
  NvLook alvoLook = copia;
  SDL_Surface *s = avatar_kit_compor_cache(NULL, alvoLook);
  if (alvoGen != geracao) {
    if (s) SDL_FreeSurface(s);
    return;
  }

  GLuint nova = 0;
  if (s && s->w > 0 && s->h > 0 && s->pixels) {
    int stride = s->w * 4;
    if (s->pitch == stride) {
      nova = gfx_tex_rgba_criar(s->w, s->h, (const unsigned char *)s->pixels);
    } else {
      unsigned char *buf = (unsigned char *)malloc((size_t)stride * (size_t)s->h);
      if (buf) {
        for (int y = 0; y < s->h; y++) {
          memcpy(buf + (size_t)y * (size_t)stride,
                 (const unsigned char *)s->pixels + (size_t)y * (size_t)s->pitch,
                 (size_t)stride);
        }
        nova = gfx_tex_rgba_criar(s->w, s->h, buf);
        free(buf);
      }
    }
  }
  if (s) SDL_FreeSurface(s);

  if (nova) {
    if (previaTex && previaCtxGen == ctx) gfx_tex_rgba_destruir(previaTex);
    previaTex = nova;
    previaCtxGen = ctx;
  }
  geracaoPronta = alvoGen;
}

void avatar_studio_atualizar(float dt, Uint32 agora) {
  (void)agora;
  if (!aberto) return;
  if (dt < 0.0f) dt = 0.0f;
  if (dt > 0.08f) dt = 0.08f;

  int red = ajustes_animacoes_reduzidas();
  animEntrada = anim_reduzida(anim_mola(animEntrada, 1.0f, dt, NV_MOTION_VEIL_K), 1.0f, red);

  float alvoHair = copia.cut == 3 ? 0.20f : 1.0f;
  animHairAtivo = anim_reduzida(anim_mola(animHairAtivo, alvoHair, dt, NV_MOTION_FOCUS_K), alvoHair, red);

  unsigned ac = CORES_ACCENT[copia.accent >= 0 && copia.accent < AVATAR_KIT_ACCENT_N ? copia.accent : 0];
  haloR = anim_reduzida(anim_mola(haloR, GFX_TOK_R(ac), dt, NV_MOTION_VEIL_K), GFX_TOK_R(ac), red);
  haloG = anim_reduzida(anim_mola(haloG, GFX_TOK_G(ac), dt, NV_MOTION_VEIL_K), GFX_TOK_G(ac), red);
  haloB = anim_reduzida(anim_mola(haloB, GFX_TOK_B(ac), dt, NV_MOTION_VEIL_K), GFX_TOK_B(ac), red);

  for (int r = 0; r < ST_LIN_TOTAL; r++) {
    int n = colunasDaLinha(r);
    for (int c = 0; c < n; c++) {
      float alvo = (!linhaDesabilitada(r) && focoLin == r && focoCol == c) ? 1.0f : 0.0f;
      animFoco[r][c] = anim_reduzida(anim_mola(animFoco[r][c], alvo, dt, NV_MOTION_FOCUS_K), alvo, red);
    }
  }

  recompoPreviaSeNecessario();
}

static GfxRect escalarRect(GfxRect base, float esc, float dy) {
  float nw = base.w * esc;
  float nh = base.h * esc;
  return (GfxRect){
    base.x + (base.w - nw) * 0.5f,
    base.y + (base.h - nh) * 0.5f + dy,
    nw,
    nh
  };
}

static void desenharSwatch(int lin, int col, GfxRect base, float alfaLinha) {
  float f = animFoco[lin][col];
  int selecionado = (valorDaLinha(lin) == col);
  GfxRect r = escalarRect(base, 1.0f + 0.18f * f, -4.0f * f);
  unsigned cor = corSwatch(lin, col);

  if (f > 0.01f && !gfx_efeitos_minimos()) {
    GfxRect glow = { r.x - 16.0f, r.y - 12.0f, r.w + 32.0f, r.h + 32.0f };
    gfx_rect(glow, 0, GFX_SOMBRA, 1.0f, 26.0f, 0.0f, 0.5f,
             GFX_TOK_RGB(NV_C_AV_STUDIO_SWATCH_GLOW),
             GFX_TOK_A(NV_C_AV_STUDIO_SWATCH_GLOW) * f * alfaLinha);
  }

  gfx_cor(r, 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * alfaLinha);

  if (f > 0.05f) {
    gfx_anel_fora(r, 0.5f, 3.0f, (float)NV_FOCUS_RING_W,
                  GFX_TOK_RGB(NV_C_AV_STUDIO_SAVE_FOCUS), f * alfaLinha);
  }

  if (selecionado) {
    GfxRect chk = {
      r.x + (r.w - ST_SWATCH_CHECK) * 0.5f,
      r.y + (r.h - ST_SWATCH_CHECK) * 0.5f,
      ST_SWATCH_CHECK,
      ST_SWATCH_CHECK
    };
    GfxRect chkSombra = { chk.x, chk.y + 2.0f, chk.w, chk.h };
    gfx_icone(chkSombra, "aj_check", GFX_TOK_RGB(NV_C_FLOW00_SHADOW),
              GFX_TOK_A(NV_C_FLOW00_SHADOW) * alfaLinha);
    gfx_icone(chk, "aj_check", GFX_TOK_RGB(NV_C_TEXT_PRIMARY), alfaLinha);
  }

  if (!linhaDesabilitada(lin) && !gfx_transformado()) {
    ponteiro_alvo(base.x - 6.0f, base.y - 6.0f, base.w + 12.0f, base.h + 12.0f,
                  focarOpcaoPonteiro, ativarOpcaoPonteiro, lin, col);
  }
}

static void desenharPilula(int lin, int col, GfxRect base, const char *texto, float alfaLinha) {
  float f = animFoco[lin][col];
  int selecionado = (valorDaLinha(lin) == col);
  int focada = (f > 0.5f);
  GfxRect r = escalarRect(base, 1.0f + 0.07f * f, 0.0f);

  if (f > 0.01f && !gfx_efeitos_minimos()) {
    GfxRect glow = { r.x - 18.0f, r.y - 10.0f, r.w + 36.0f, r.h + 28.0f };
    gfx_rect(glow, 0, GFX_SOMBRA, 1.0f, 28.0f, 0.0f, 0.5f,
             GFX_TOK_RGB(NV_C_P8_MANAGE_GLOW),
             GFX_TOK_A(NV_C_P8_MANAGE_GLOW) * f * alfaLinha);
  }

  if (focada) {
    const float pos[2] = { 0.0f, 1.0f };
    const unsigned cores[2] = {
      corComAlfa(NV_C_TEXT_PRIMARY, alfaLinha),
      corComAlfa(NV_C_P8_MANAGE_FOCUS_B, alfaLinha)
    };
    gfx_degrade(r, r.h * 0.5f, 0, 2, pos, cores);
  } else {
    unsigned fundo = selecionado ? NV_C_AV_STUDIO_BTN_ON : NV_C_AV_STUDIO_BTN;
    gfx_cor(r, 0.5f, GFX_TOK_RGB(fundo), GFX_TOK_A(fundo) * alfaLinha);
  }

  unsigned tinta = focada ? NV_C_P8_MANAGE_INK
                 : selecionado ? NV_C_TEXT_PRIMARY : NV_C_AV_STUDIO_BTN_FG;
  TxtEstilo estilo = (focada || selecionado) ? TXT_G21B : TXT_PAPEL_BODY_L;
  TxtLinha tl = txt_linha_corta_bruta(estilo, texto, GFX_TOK_BYTES(tinta), 255, r.w - 16.0f);
  txt_desenhar_alpha(tl, r.x + (r.w - tl.w) * 0.5f, r.y + (r.h - tl.h) * 0.5f,
                     alfaLinha * GFX_TOK_A(tinta));

  if (!gfx_transformado()) {
    ponteiro_alvo(base.x, base.y, base.w, base.h,
                  focarOpcaoPonteiro, ativarOpcaoPonteiro, lin, col);
  }
}

static void desenharBotaoRodape(int col, GfxRect base, const char *texto, float a) {
  float f = animFoco[ST_LIN_RODAPE][col];
  int focada = (f > 0.5f);
  GfxRect r = escalarRect(base, 1.0f + 0.07f * f, 0.0f);

  if (col == 0) {
    if (f > 0.01f && !gfx_efeitos_minimos()) {
      GfxRect glow = { r.x - 20.0f, r.y - 10.0f, r.w + 40.0f, r.h + 30.0f };
      gfx_rect(glow, 0, GFX_SOMBRA, 1.0f, 30.0f, 0.0f, 0.5f,
               GFX_TOK_RGB(NV_C_AV_STUDIO_GLOW),
               GFX_TOK_A(NV_C_AV_STUDIO_GLOW) * f * a);
    }
    unsigned fundo = focada ? NV_C_AV_STUDIO_SAVE_FOCUS : NV_C_AV_STUDIO_SAVE;
    gfx_cor(r, 0.5f, GFX_TOK_RGB(fundo), GFX_TOK_A(fundo) * a);
    unsigned tinta = focada ? NV_C_AV_STUDIO_SAVE_INK : NV_C_TEXT_PRIMARY;
    TxtLinha tl = txt_linha_corta_bruta(TXT_G23B, texto, GFX_TOK_BYTES(tinta), 255, r.w - 24.0f);
    txt_desenhar_alpha(tl, r.x + (r.w - tl.w) * 0.5f, r.y + (r.h - tl.h) * 0.5f,
                       a * GFX_TOK_A(tinta));
  } else {
    if (f > 0.01f) {
      gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_AV_STUDIO_BACK_FOCUS),
              GFX_TOK_A(NV_C_AV_STUDIO_BACK_FOCUS) * f * a);
    }
    unsigned tinta = focada ? NV_C_TEXT_PRIMARY : NV_C_AV_STUDIO_BTN_FG;
    TxtLinha tl = txt_linha_corta_bruta(TXT_G23B, texto, GFX_TOK_BYTES(tinta), 255, r.w - 24.0f);
    txt_desenhar_alpha(tl, r.x + (r.w - tl.w) * 0.5f, r.y + (r.h - tl.h) * 0.5f,
                       a * GFX_TOK_A(tinta));
  }

  // ativar == NULL permite que ponteiro_evento sintetize SDLK_RETURN para
  // avatar_studio_evento() retornar 1 (salvou) ou -1 (cancelou) ao chamador.
  if (!gfx_transformado()) {
    ponteiro_alvo(base.x, base.y, base.w, base.h, focarOpcaoPonteiro, NULL, ST_LIN_RODAPE, col);
  }
}

void avatar_studio_desenhar(Uint32 agora) {
  (void)agora;
  if (!aberto || animEntrada < 0.004f) return;

  float a = animEntrada;
  float ox = NV_TELA_W > NV_TELA_BASE_W ? (NV_TELA_W - NV_TELA_BASE_W) * 0.5f : 0.0f;
  float oy = NV_TELA_H > NV_TELA_BASE_H ? (NV_TELA_H - NV_TELA_BASE_H) * 0.5f : 0.0f;

  ponteiro_camada();
  ponteiro_alvo(0.0f, 0.0f, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);

  // Overlay + halo suave na cor do acento atras da previa (25%, 46%).
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f,
          GFX_TOK_RGB(NV_C_AV_STUDIO_VEIL), GFX_TOK_A(NV_C_AV_STUDIO_VEIL) * a);
  if (!gfx_efeitos_minimos()) {
    float hx = NV_TELA_W * 0.25f;
    float hy = NV_TELA_H * 0.46f;
    GfxRect halo = { hx - ST_HALO_W * 0.5f, hy - ST_HALO_H * 0.5f, ST_HALO_W, ST_HALO_H };
    gfx_rect(halo, 0, GFX_SOMBRA, 1.0f, ST_HALO_H * 0.45f, 0.0f, 0.5f,
             haloR, haloG, haloB, ST_HALO_ALFA * a);
  }

  // Logo Nuvio em (64, 52, 64, 64).
  logoapp_marca((GfxRect){ ox + ST_LOGO_X, oy + ST_LOGO_Y, ST_LOGO_LADO, ST_LOGO_LADO }, a);

  // --- Coluna esquerda (x=120, y=218, w=700) ---
  float esqX = ox + ST_ESQ_X;
  float esqY = oy + ST_ESQ_Y;
  float esqCx = esqX + ST_ESQ_W * 0.5f;
  GfxRect previa = {
    esqCx - ST_PREVIA_LADO * 0.5f,
    esqY,
    ST_PREVIA_LADO,
    ST_PREVIA_LADO
  };
  if (previaTex) {
    if (!gfx_efeitos_minimos()) {
      GfxRect sombra = {
        previa.x + 60.0f,
        previa.y + previa.h - 46.0f,
        previa.w - 120.0f,
        84.0f
      };
      gfx_rect(sombra, 0, GFX_SOMBRA, 1.0f, 28.0f, 0.0f, 0.5f,
               GFX_TOK_RGB(NV_C_FLOW00_SHADOW), GFX_TOK_A(NV_C_FLOW00_SHADOW) * a);
    }
    gfx_tex_aspect_atual = 1.0f;
    gfx_rect(previa, previaTex, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f,
             GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
    gfx_tex_aspect_atual = 0.0f;
  }

  float ny = previa.y + previa.h + 25.0f;
  if (nomePerfil[0]) {
    TxtLinha nm = txt_linha_corta_bruta(TXT_PAPEL_STAT, nomePerfil,
                                        GFX_TOK_BYTES(NV_C_AV_STUDIO_FG), 255, ST_ESQ_W - 24.0f);
    txt_desenhar_alpha(nm, esqCx - nm.w * 0.5f, ny, a * GFX_TOK_A(NV_C_AV_STUDIO_FG));
    ny += nm.h + 12.0f;
  }

  TxtLinha leg1 = txt_linha_corta_bruta(TXT_PAPEL_BODY, i18n("512 × 512 · PNG transparente"),
                                        GFX_TOK_BYTES(NV_C_AV_STUDIO_MUTED), 255, ST_ESQ_W - 24.0f);
  txt_desenhar_alpha(leg1, esqCx - leg1.w * 0.5f, ny, a * GFX_TOK_A(NV_C_AV_STUDIO_MUTED));
  ny += leg1.h + 10.0f;

  TxtLinha leg2 = txt_linha_corta_bruta(TXT_PAPEL_BODY,
                                        i18n("As alterações ficam salvas neste aparelho."),
                                        GFX_TOK_BYTES(NV_C_AV_STUDIO_MUTED), 255, ST_ESQ_W - 24.0f);
  txt_desenhar_alpha(leg2, esqCx - leg2.w * 0.5f, ny, a * GFX_TOK_A(NV_C_AV_STUDIO_MUTED));
  ny += leg2.h + 14.0f;

  if (erroSalvar) {
    TxtLinha err = txt_linha_corta_bruta(TXT_PAPEL_BODY_L_STRONG,
                                         i18n("Não foi possível salvar o avatar."),
                                         GFX_TOK_BYTES(NV_C_STATUS_RED), 255, ST_ESQ_W - 24.0f);
    txt_desenhar_alpha(err, esqCx - err.w * 0.5f, ny, a * GFX_TOK_A(NV_C_STATUS_RED));
  }

  // --- Coluna direita (x=946, y=99, w=860) ---
  float dirX = ox + ST_DIR_X;
  float dirY = oy + ST_DIR_Y;
  const char *kickerTxt = nomePerfil[0] ? i18n("Personalizar avatar") : i18n("GERENCIAR PERFIS");
  const char *tituloTxt = nomePerfil[0] ? nomePerfil : i18n("Personalizar avatar");

  TxtLinha kick = txt_linha_corta_bruta(TXT_PAPEL_LABEL_S, kickerTxt,
                                        GFX_TOK_BYTES(NV_C_AV_STUDIO_KICKER), 255, ST_DIR_W);
  txt_desenhar_alpha(kick, dirX, dirY, a * GFX_TOK_A(NV_C_AV_STUDIO_KICKER));

  TxtLinha tit = txt_linha_corta_bruta(TXT_AJ_NUM58, tituloTxt,
                                       GFX_TOK_BYTES(NV_C_AV_STUDIO_FG), 255, ST_DIR_W);
  txt_desenhar_alpha(tit, dirX, dirY + kick.h + 8.0f, a * GFX_TOK_A(NV_C_AV_STUDIO_FG));

  float yLin0 = oy + ST_LIN_Y0;
  float ctrlX0 = dirX + ST_ROTULO_W;
  float ctrlMaxW = ST_DIR_W - ST_ROTULO_W;

  for (int r = 0; r < ST_LIN_RODAPE; r++) {
    float ry = yLin0 + (float)r * ST_LIN_H;
    float alfaLinha = (r == ST_LIN_HAIR) ? (a * animHairAtivo) : a;

    // Separador inferior da fileira.
    gfx_cor((GfxRect){ dirX, ry + ST_LIN_H - 1.0f, ST_DIR_W, 1.0f }, 0.0f,
            GFX_TOK_RGB(NV_C_AV_STUDIO_SEP), GFX_TOK_A(NV_C_AV_STUDIO_SEP) * a);

    // Rotulo da fileira (24/500, largura 202).
    TxtLinha rot = txt_linha_corta_bruta(TXT_HERO_META_G, rotuloLinha(r),
                                         GFX_TOK_BYTES(NV_C_AV_STUDIO_FG), 255, ST_ROTULO_W - 14.0f);
    txt_desenhar_alpha(rot, dirX, ry + (ST_LIN_H - rot.h) * 0.5f,
                       alfaLinha * GFX_TOK_A(NV_C_AV_STUDIO_FG));

    int n = colunasDaLinha(r);
    if (linhaEhSwatch(r)) {
      float sy = ry + (ST_LIN_H - ST_SWATCH_LADO) * 0.5f;
      for (int c = 0; c < n; c++) {
        GfxRect sw = {
          ctrlX0 + (float)c * (ST_SWATCH_LADO + ST_SWATCH_GAP),
          sy,
          ST_SWATCH_LADO,
          ST_SWATCH_LADO
        };
        desenharSwatch(r, c, sw, alfaLinha);
      }
    } else {
      float largs[ST_MAX_COLS];
      float padH = ST_PILULA_PAD;
      float total = 0.0f;
      for (int c = 0; c < n; c++) {
        const char *txt = rotuloPilula(r, c);
        int wTxt = txt_largura(TXT_G21B, txt);
        largs[c] = (float)wTxt + 2.0f * padH;
        total += largs[c];
      }
      total += (float)(n - 1) * ST_PILULA_GAP;
      if (total > ctrlMaxW && total > 1.0f) {
        float fator = (ctrlMaxW - (float)(n - 1) * ST_PILULA_GAP) /
                      (total - (float)(n - 1) * ST_PILULA_GAP);
        for (int c = 0; c < n; c++) largs[c] = fmaxf(64.0f, largs[c] * fator);
      }
      float px = ctrlX0;
      float py = ry + (ST_LIN_H - ST_PILULA_H) * 0.5f;
      for (int c = 0; c < n; c++) {
        GfxRect pil = { px, py, largs[c], ST_PILULA_H };
        desenharPilula(r, c, pil, rotuloPilula(r, c), alfaLinha);
        px += largs[c] + ST_PILULA_GAP;
      }
    }
  }

  // Rodape (h=74): Usar avatar + Cancelar (sem Download PNG).
  float rodY = yLin0 + (float)ST_LIN_RODAPE * ST_LIN_H + ST_RODAPE_MT;
  const char *txtSalvar = i18n("Usar avatar");
  const char *txtCancelar = i18n("Cancelar");
  float wSalvar = (float)txt_largura(TXT_G23B, txtSalvar) + 2.0f * ST_RODAPE_PAD;
  float wCancelar = (float)txt_largura(TXT_G23B, txtCancelar) + 2.0f * ST_RODAPE_PAD;
  GfxRect btnSalvar = { dirX, rodY, wSalvar, ST_RODAPE_H };
  GfxRect btnCancelar = { dirX + wSalvar + ST_RODAPE_GAP, rodY, wCancelar, ST_RODAPE_H };
  desenharBotaoRodape(0, btnSalvar, txtSalvar, a);
  desenharBotaoRodape(1, btnCancelar, txtCancelar, a);
}
