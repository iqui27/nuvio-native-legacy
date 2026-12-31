// Studio de avatares v1 (OPa2d · 1920x1080): editor 6 indices + rodape.
#define NV_TXT_TELA   // antes dos headers: NV_TELA_W/H medem a tela virtual
#include "escala.h"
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
#include "perfis.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "text.h"
#include <math.h>
#include <stdint.h>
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

enum { ST_MAX_COLS = AVATAR_KIT_SKIN_N, ST_ACOES = 4 };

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

// Tons em ordem de luminosidade, sem renumerar as receitas v1 persistidas.
static const int tonsPele[AVATAR_KIT_SKIN_N] = { 0, 5, 1, 6, 2, 7, 3, 8, 4 };

static int aberto;
static int perfilAlvo;
static char caminhoAlvo[1024];
static uint64_t identidadeAlvo;
static int alvoListado;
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
static float mobScrollY;
static float mobScrollMax;
static float mobFaixaY0;
static float mobFaixaY1;
static int modo3D;
static void iniciarStudio3D(NvLook3D look, Uint32 agora, int rascunho, int doClassico);
static void limparStudio3D(void);
static int eventoStudio3D(const SDL_Event *e);
static void atualizarStudio3D(float dt, Uint32 agora);
static void desenharStudio3D(void);

static int studioEhMobile(void) {
  float w = NV_TELA_W;
  float h = NV_TELA_H;
  return layout_modo_mobile() || w < h || w < 1280.0f;
}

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
    case ST_LIN_RODAPE: return ST_ACOES;
    default:            return 0;
  }
}

static int valorDaLinha(int lin) {
  switch (lin) {
    case ST_LIN_SKIN:
      for (int i = 0; i < AVATAR_KIT_SKIN_N; i++)
        if (tonsPele[i] == copia.skin) return i;
      return 0;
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
    case ST_LIN_SKIN:   mudou = copia.skin != tonsPele[col]; copia.skin = tonsPele[col]; break;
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
  if (lin == ST_LIN_SKIN)   return avatar_kit_cor_pele(tonsPele[col < AVATAR_KIT_SKIN_N ? col : 0]);
  if (lin == ST_LIN_HAIR)   return avatar_kit_cor_cabelo(col);
  if (lin == ST_LIN_ACCENT) return avatar_kit_cor_acento(col);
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
      case 4: return i18n("Nenhum");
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

static int definirAlvo(int indice) {
  perfilAlvo = indice;
  identidadeAlvo = perfis_identidade_geracao();
  alvoListado = perfis_n() > 0;
  return avatar_store_caminho_receita(indice,caminhoAlvo,sizeof caminhoAlvo);
}

// O mesmo perfil deve continuar presente e pertencer à conta da abertura.
// Atualização do token na mesma conta não invalida o editor. A trava evita
// publicar metade do par PNG/receita quando há uma troca de sessão.
static int publicarAvatar(const NvLook3D *novo) {
  if (perfis_sessao_tentar(perfis_sessao_geracao()) != 1) return 0;
  char caminho[sizeof caminhoAlvo];
  int presente = !alvoListado;
  for (int i = 0; !presente && i < perfis_n(); i++) {
    const ContaPerfil *p = perfis_item(i);
    presente = p && p->indice == perfilAlvo;
  }
  int ok = presente && perfis_identidade_atual(identidadeAlvo) &&
           avatar_store_caminho_receita(perfilAlvo,caminho,sizeof caminho) &&
           !strcmp(caminho,caminhoAlvo);
  if (ok) ok = (novo ? avatar_store_salvar_3d(perfilAlvo,*novo) : avatar_store_salvar(perfilAlvo,copia)) == 0;
  perfis_sessao_destravar();
  return ok;
}

void avatar_studio_abrir(int perfilIndice, const char *nome, Uint32 agora) {
  avatar_studio_fechar();
  if (!definirAlvo(perfilIndice)) return;
  if (nome && nome[0]) snprintf(nomePerfil, sizeof nomePerfil, "%s", nome);
  else nomePerfil[0] = 0;

  if (!avatar_store_carregar_receita(perfilAlvo, &original)) {
    NvLook3D look;
    if (!avatar_store_carregar_3d(perfilAlvo, &look)) look = avatar_kit_padrao_3d(perfilAlvo);
    iniciarStudio3D(look, agora, 0, 0);
    return;
  }
  copia = original;
  erroSalvar = 0;
  aberto = 1;
  focoLin = ST_LIN_SKIN;
  focoCol = valorDaLinha(focoLin);

  geracao++;
  if (!geracao) geracao = 1;
  geracaoPronta = 0;

  int red = ajustes_animacoes_reduzidas();
  animEntrada = red ? 1.0f : 0.0f;
  animHairAtivo = copia.cut == 3 ? 0.20f : 1.0f;

  unsigned ac = avatar_kit_cor_acento(copia.accent);
  haloR = GFX_TOK_R(ac);
  haloG = GFX_TOK_G(ac);
  haloB = GFX_TOK_B(ac);

  memset(animFoco, 0, sizeof animFoco);
  if (focoCol >= 0 && focoCol < ST_MAX_COLS) animFoco[focoLin][focoCol] = 1.0f;
  mobScrollY = 0.0f;
  mobScrollMax = 0.0f;
  mobFaixaY0 = 0.0f;
  mobFaixaY1 = 0.0f;
}

int avatar_studio_aberto(void) {
  return aberto;
}

int avatar_studio_cobre_tela(void) {
  // fundoStudio3D começa com um preenchimento opaco. O clássico usa um véu.
  return aberto && modo3D && gfx_opacidade_grupo >= 1.0f && !gfx_transformado();
}

void avatar_studio_fechar(void) {
  aberto = 0;
  caminhoAlvo[0] = 0;
  erroSalvar = 0;
  limparStudio3D();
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
  if (publicarAvatar(NULL)) {
    avatar_studio_fechar();
    return 1;
  }
  erroSalvar = 1;
  return 0;
}

// So altera a copia em edicao. Voltar e Cancelar continuam descartando tudo.
static void sortearAvatar(void) {
  Uint32 estado = SDL_GetTicks() ^ geracao;
  int peleAnterior = valorDaLinha(ST_LIN_SKIN);
  for (int lin = 0; lin < ST_LIN_RODAPE; lin++) {
    estado = estado * 1664525u + 1013904223u;
    int n = colunasDaLinha(lin);
    int col = (int)((estado >> 8) % (Uint32)n);
    if (lin == ST_LIN_SKIN && col == peleAnterior) col = (col + 1) % n;
    aplicarValorLinha(lin, col);
  }
}

int avatar_studio_evento(const SDL_Event *e) {
  if (!aberto || !e) return 0;
  if (modo3D) return eventoStudio3D(e);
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
      if (focoCol == 2) {
        sortearAvatar();
        return 0;
      }
      if (focoCol == 3) {
        // Só entra no novo editor por ação explícita. Voltar restaura inclusive
        // a cópia clássica ainda não salva e o foco de onde o usuário partiu.
        iniciarStudio3D(avatar_kit_adaptar_3d(perfilAlvo,copia), SDL_GetTicks(), 0, 1);
        return 0;
      }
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
  if (!aberto) return;
  if (dt < 0.0f) dt = 0.0f;
  if (dt > 0.08f) dt = 0.08f;
  if (modo3D) { atualizarStudio3D(dt, agora); return; }

  int red = ajustes_animacoes_reduzidas();
  animEntrada = anim_reduzida(anim_mola(animEntrada, 1.0f, dt, NV_MOTION_VEIL_K), 1.0f, red);

  float alvoHair = copia.cut == 3 ? 0.20f : 1.0f;
  animHairAtivo = anim_reduzida(anim_mola(animHairAtivo, alvoHair, dt, NV_MOTION_FOCUS_K), alvoHair, red);

  unsigned ac = avatar_kit_cor_acento(copia.accent);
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

static void voltarToque(int a, int b) {
  (void)a;
  (void)b;
  if (aberto) avatar_studio_fechar();
}

static int studioToqueRolar(const PonteiroRolagem *e) {
  if (!aberto || !e || !e->eixoY || mobScrollMax <= 0.5f) return 0;
  if (e->fase == PONT_ROL_INICIO) {
    return e->y >= mobFaixaY0 && e->y <= mobFaixaY1;
  }
  if (e->fase == PONT_ROL_MOVER) {
    mobScrollY = anim_clamp(mobScrollY - e->delta, 0.0f, mobScrollMax);
    return 1;
  }
  if (e->fase == PONT_ROL_INERCIA) {
    float novo = anim_clamp(mobScrollY - e->delta, 0.0f, mobScrollMax);
    if (fabsf(novo - mobScrollY) < 0.01f) {
      mobScrollY = novo;
      return 0;
    }
    mobScrollY = novo;
    return 1;
  }
  return 0;
}

static float srgbLin(float c) {
  return c <= 0.03928f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}

static float lumWcag(uint32_t tok) {
  return 0.2126f * srgbLin(GFX_TOK_R(tok)) +
         0.7152f * srgbLin(GFX_TOK_G(tok)) +
         0.0722f * srgbLin(GFX_TOK_B(tok));
}

static float contrasteWcag(uint32_t a, uint32_t b) {
  float la = lumWcag(a);
  float lb = lumWcag(b);
  float hi = la >= lb ? la : lb;
  float lo = la >= lb ? lb : la;
  return (hi + 0.05f) / (lo + 0.05f);
}

uint32_t avatar_studio_cor_check(uint32_t fundoTok) {
  float cInk = contrasteWcag(fundoTok, NV_C_AV_STUDIO_SAVE_INK);
  float cBranco = contrasteWcag(fundoTok, NV_C_TEXT_PRIMARY);
  return (cInk >= cBranco) ? NV_C_AV_STUDIO_SAVE_INK : NV_C_TEXT_PRIMARY;
}

static void desenharSwatch(int lin, int col, GfxRect base, float alfaLinha,
                           float aTela, int emFaixa, float faixaY0, float faixaY1) {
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

  // Aro fino translucido delimita swatches escuros (ex.: Cor do cabelo #0)
  // contra o fundo do Studio, mantendo nitidez mesmo em Touca (opFileira 0.20).
  {
    float aroA = fmaxf(0.22f * aTela, (72.0f / 255.0f) * alfaLinha);
    gfx_anel(r, 0.5f, 1.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), aroA);
  }

  if (f > 0.05f) {
    gfx_anel_fora(r, 0.5f, 3.0f, (float)NV_FOCUS_RING_W,
                  GFX_TOK_RGB(NV_C_AV_STUDIO_SAVE_FOCUS), f * alfaLinha);
  }

  if (selecionado) {
    float checkLado = base.w * (ST_SWATCH_CHECK / ST_SWATCH_LADO);
    GfxRect chk = {
      r.x + (r.w - checkLado) * 0.5f,
      r.y + (r.h - checkLado) * 0.5f,
      checkLado,
      checkLado
    };
    uint32_t corChk = avatar_studio_cor_check(cor);
    if (corChk == NV_C_TEXT_PRIMARY) {
      GfxRect chkSombra = { chk.x, chk.y + 2.0f, chk.w, chk.h };
      gfx_icone(chkSombra, "aj_check", GFX_TOK_RGB(NV_C_FLOW00_SHADOW),
                GFX_TOK_A(NV_C_FLOW00_SHADOW) * alfaLinha);
    }
    gfx_icone(chk, "aj_check", GFX_TOK_RGB(corChk), alfaLinha);
  }

  if (!linhaDesabilitada(lin) && !gfx_transformado()) {
    float tx = base.x - 6.0f, ty = base.y - 6.0f, tw = base.w + 12.0f, th = base.h + 12.0f;
    if (emFaixa) {
      ponteiro_alvo_faixa(tx, ty, tw, th, faixaY0, faixaY1,
                          focarOpcaoPonteiro, ativarOpcaoPonteiro, lin, col);
    } else {
      ponteiro_alvo(tx, ty, tw, th, focarOpcaoPonteiro, ativarOpcaoPonteiro, lin, col);
    }
  }
}

static void desenharPilula(int lin, int col, GfxRect base, const char *texto,
                           float alfaLinha, int emFaixa, float faixaY0, float faixaY1) {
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
    if (emFaixa) {
      ponteiro_alvo_faixa(base.x, base.y, base.w, base.h, faixaY0, faixaY1,
                          focarOpcaoPonteiro, ativarOpcaoPonteiro, lin, col);
    } else {
      ponteiro_alvo(base.x, base.y, base.w, base.h,
                    focarOpcaoPonteiro, ativarOpcaoPonteiro, lin, col);
    }
  }
}

static void desenharBotaoRodape(int col, GfxRect base, const char *texto, float a, int mobile) {
  float f = animFoco[ST_LIN_RODAPE][col];
  int focada = (f > 0.5f);
  GfxRect r = escalarRect(base, 1.0f + (mobile ? 0.03f : 0.07f) * f, 0.0f);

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
    if (mobile && f <= 0.01f) {
      gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_AV_STUDIO_BTN), GFX_TOK_A(NV_C_AV_STUDIO_BTN) * a);
      gfx_anel(r, 0.5f, (float)NV_BORDER_FLOW00_HAIRLINE,
               GFX_TOK_RGB(NV_C_AV_STUDIO_SEP), GFX_TOK_A(NV_C_AV_STUDIO_SEP) * a);
    } else if (f > 0.01f) {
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

static void desenharMobile(float a) {
  float telaW = NV_TELA_W;
  float telaH = NV_TELA_H;
  float padX = fminf(48.0f, telaW * 0.05f);
  float left = padX + nv_inset_e;
  float right = telaW - padX - nv_inset_d;
  float areaW = fmaxf(320.0f, right - left);
  float colW = fminf(areaW, 984.0f);
  float colX = left + (areaW - colW) * 0.5f;
  float cx = colX + colW * 0.5f;

  // Cabecalho fixo: Voltar no topo esquerdo + logo + titulo no topo.
  float topY = fmaxf(44.0f, 24.0f + nv_inset_t);
  const float voltarH = 58.0f;
  const float voltarIc = 22.0f;
  const float voltarGap = 10.0f;
  const float voltarPad = 24.0f;
  const char *rotVoltar = i18n("Voltar");
  float voltarW = fmaxf(120.0f,
                        (float)txt_largura(TXT_G21B, rotVoltar) + voltarIc + voltarGap + 2.0f * voltarPad);
  voltarW = fminf(voltarW, areaW * 0.45f);
  GfxRect btnVoltar = { left, topY, voltarW, voltarH };

  const char *kickerTxt = nomePerfil[0] ? i18n("Personalizar avatar") : i18n("GERENCIAR PERFIS");
  const char *tituloTxt = nomePerfil[0] ? nomePerfil : i18n("Personalizar avatar");
  int compactoH = telaH < 1300.0f;
  float titMaxW = compactoH ? fmaxf(200.0f, areaW - 2.0f * (voltarW + 16.0f)) : colW;
  TxtLinha kick = txt_linha_corta_bruta(TXT_PAPEL_LABEL_S, kickerTxt,
                                        GFX_TOK_BYTES(NV_C_AV_STUDIO_KICKER), 255, titMaxW);
  TxtLinha tit = txt_linha_corta_bruta(compactoH ? TXT_PAPEL_STAT : TXT_AJ_NUM58, tituloTxt,
                                       GFX_TOK_BYTES(NV_C_AV_STUDIO_FG), 255, titMaxW);

  float kickY = compactoH ? (topY + 2.0f) : (topY + voltarH + 18.0f);
  float titY = kickY + (float)kick.h + (compactoH ? 2.0f : 6.0f);
  float headerEndY = fmaxf(topY + voltarH, titY + (float)tit.h);
  float bodyY0 = headerEndY + 18.0f;

  // Rodape fixo na base com Usar avatar + Cancelar 100% dentro de [pad .. W - pad].
  float footPadB = fmaxf(40.0f, 24.0f + nv_inset_b);
  float footH = ST_RODAPE_H;
  float footY = telaH - footPadB - footH;
  float footSepY = footY - 24.0f;
  float bodyY1 = fmaxf(bodyY0 + 120.0f, footSepY - 8.0f);
  float viewH = bodyY1 - bodyY0;

  // Medidas do corpo rolavel (previa + legendas + 6 fileiras).
  float prevLado = anim_clamp(fminf(colW * 0.44f, telaH * 0.22f), 220.0f, 440.0f);
  TxtLinha leg1 = txt_linha_corta_bruta(TXT_PAPEL_BODY, i18n("512 × 512 · PNG transparente"),
                                        GFX_TOK_BYTES(NV_C_AV_STUDIO_MUTED), 255, colW);
  TxtLinha leg2 = txt_linha_corta_bruta(TXT_PAPEL_BODY,
                                        i18n("As alterações ficam salvas neste aparelho."),
                                        GFX_TOK_BYTES(NV_C_AV_STUDIO_MUTED), 255, colW);
  const float rowH = 172.0f;
  int porLinha = (int)((colW + 14.0f) / (52.0f + 14.0f));
  if (porLinha > ST_MAX_COLS) porLinha = ST_MAX_COLS;
  const float swLado = fminf(68.0f, (colW - (porLinha - 1) * 14.0f) / porLinha);
  const float swGap = fminf(30.0f, (colW - porLinha * swLado) / (porLinha - 1));
  float alturas[ST_LIN_RODAPE];
  const float pilH = 64.0f;
  const float pilGap = 14.0f;

  float infoH = 12.0f + prevLado + 18.0f + (float)leg1.h + 8.0f + (float)leg2.h +
                (erroSalvar ? 44.0f : 0.0f) + 28.0f;
  float contentH = infoH + 24.0f;
  for (int r = 0; r < ST_LIN_RODAPE; r++) {
    int extra = linhaEhSwatch(r) ? (colunasDaLinha(r) - 1) / porLinha : 0;
    alturas[r] = rowH + (float)extra * (swLado + swGap);
    contentH += alturas[r];
  }

  mobFaixaY0 = bodyY0;
  mobFaixaY1 = bodyY1;
  mobScrollMax = fmaxf(0.0f, contentH - viewH);
  mobScrollY = anim_clamp(mobScrollY, 0.0f, mobScrollMax);

  if (mobScrollMax > 0.5f && !gfx_transformado()) {
    ponteiro_rolagem(studioToqueRolar);
  }

  float folgaTopo = mobScrollMax <= 0.5f ? fminf(36.0f, (viewH - contentH) * 0.25f) : 0.0f;
  float yCur = bodyY0 + folgaTopo - mobScrollY;

  // Overlay + halo suave centralizado atras da previa.
  gfx_cor((GfxRect){ 0.0f, 0.0f, telaW, telaH }, 0.0f,
          GFX_TOK_RGB(NV_C_AV_STUDIO_VEIL), GFX_TOK_A(NV_C_AV_STUDIO_VEIL) * a);
  if (!gfx_efeitos_minimos()) {
    float hx = cx;
    float hy = yCur + 12.0f + prevLado * 0.5f;
    float hw = colW * 1.15f;
    float hh = prevLado * 1.75f;
    GfxRect halo = { hx - hw * 0.5f, hy - hh * 0.5f, hw, hh };
    gfx_rect(halo, 0, GFX_SOMBRA, 1.0f, hh * 0.45f, 0.0f, 0.5f,
             haloR, haloG, haloB, ST_HALO_ALFA * a);
  }

  // --- Corpo rolavel recortado em [bodyY0 .. bodyY1] ---
  GfxRecorteAnt rec = gfx_recorte_dentro(0.0f, bodyY0, telaW, viewH);

  GfxRect previa = { cx - prevLado * 0.5f, yCur + 12.0f, prevLado, prevLado };
  if (previaTex) {
    gfx_tex_aspect_atual = 1.0f;
    gfx_rect(previa, previaTex, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f,
             GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
    gfx_tex_aspect_atual = 0.0f;
  }

  float ny = previa.y + previa.h + 18.0f;
  txt_desenhar_alpha(leg1, cx - leg1.w * 0.5f, ny, a * GFX_TOK_A(NV_C_AV_STUDIO_MUTED));
  ny += (float)leg1.h + 8.0f;
  txt_desenhar_alpha(leg2, cx - leg2.w * 0.5f, ny, a * GFX_TOK_A(NV_C_AV_STUDIO_MUTED));
  ny += (float)leg2.h + 12.0f;

  if (erroSalvar) {
    TxtLinha err = txt_linha_corta_bruta(TXT_PAPEL_BODY_L_STRONG,
                                         i18n("Não foi possível salvar o avatar."),
                                         GFX_TOK_BYTES(NV_C_PRESSURE_CRIT), 255, colW);
    txt_desenhar_alpha(err, cx - err.w * 0.5f, ny, a * GFX_TOK_A(NV_C_PRESSURE_CRIT));
    ny += (float)err.h + 12.0f;
  }

  float yLin0 = yCur + infoH;
  for (int r = 0; r < ST_LIN_RODAPE; r++) {
    float ry = yLin0;
    yLin0 += alturas[r];
    float alfaLinha = (r == ST_LIN_HAIR) ? (a * animHairAtivo) : a;

    // Separador inferior da fileira.
    gfx_cor((GfxRect){ colX, ry + alturas[r] - 1.0f, colW, 1.0f }, 0.0f,
            GFX_TOK_RGB(NV_C_AV_STUDIO_SEP), GFX_TOK_A(NV_C_AV_STUDIO_SEP) * a);

    // Rotulo da fileira no topo da linha.
    TxtLinha rot = txt_linha_corta_bruta(TXT_HERO_META_G, rotuloLinha(r),
                                         GFX_TOK_BYTES(NV_C_AV_STUDIO_FG), 255, colW);
    txt_desenhar_alpha(rot, colX, ry + 18.0f, alfaLinha * GFX_TOK_A(NV_C_AV_STUDIO_FG));

    int n = colunasDaLinha(r);
    if (linhaEhSwatch(r)) {
      float sy = ry + 68.0f;
      for (int c = 0; c < n; c++) {
        GfxRect sw = {
          colX + (float)(c % porLinha) * (swLado + swGap),
          sy + (float)(c / porLinha) * (swLado + swGap),
          swLado,
          swLado
        };
        desenharSwatch(r, c, sw, alfaLinha, a, 1, bodyY0, bodyY1);
      }
    } else {
      float largs[ST_MAX_COLS];
      float total = 0.0f;
      for (int c = 0; c < n; c++) {
        int wTxt = txt_largura(TXT_G21B, rotuloPilula(r, c));
        largs[c] = fmaxf(64.0f, (float)wTxt + 2.0f * ST_PILULA_PAD);
        total += largs[c];
      }
      total += (float)(n - 1) * pilGap;
      if (total > colW && total > 1.0f) {
        float disp = fmaxf((float)n * 48.0f, colW - (float)(n - 1) * pilGap);
        float somaL = total - (float)(n - 1) * pilGap;
        float fator = somaL > 0.0f ? (disp / somaL) : 1.0f;
        for (int c = 0; c < n; c++) largs[c] = fmaxf(48.0f, largs[c] * fator);
      }
      float px = colX;
      float py = ry + 70.0f;
      for (int c = 0; c < n; c++) {
        GfxRect pil = { px, py, largs[c], pilH };
        desenharPilula(r, c, pil, rotuloPilula(r, c), alfaLinha, 1, bodyY0, bodyY1);
        px += largs[c] + pilGap;
      }
    }
  }

  gfx_recorte_voltar(rec);

  // --- Cabecalho fixo por cima do corpo ---
  {
    gfx_cor(btnVoltar, 0.5f, GFX_TOK_RGB(NV_C_AV_STUDIO_BTN), GFX_TOK_A(NV_C_AV_STUDIO_BTN) * a);
    gfx_anel(btnVoltar, 0.5f, (float)NV_BORDER_FLOW00_HAIRLINE,
             GFX_TOK_RGB(NV_C_AV_STUDIO_SEP), GFX_TOK_A(NV_C_AV_STUDIO_SEP) * a);
    TxtLinha vl = txt_linha_corta_bruta(TXT_G21B, rotVoltar,
                                        GFX_TOK_BYTES(NV_C_AV_STUDIO_FG), 255,
                                        btnVoltar.w - voltarIc - voltarGap - 20.0f);
    float totV = voltarIc + voltarGap + (float)vl.w;
    float vx = btnVoltar.x + (btnVoltar.w - totV) * 0.5f;
    gfx_icone((GfxRect){ vx, btnVoltar.y + (btnVoltar.h - voltarIc) * 0.5f, voltarIc, voltarIc },
              "aj_arrow-left", GFX_TOK_RGB(NV_C_AV_STUDIO_FG),
              GFX_TOK_A(NV_C_AV_STUDIO_FG) * a);
    txt_desenhar_alpha(vl, vx + voltarIc + voltarGap,
                       btnVoltar.y + (btnVoltar.h - (float)vl.h) * 0.5f,
                       a * GFX_TOK_A(NV_C_AV_STUDIO_FG));
    if (!gfx_transformado()) {
      ponteiro_alvo(btnVoltar.x, btnVoltar.y, btnVoltar.w, btnVoltar.h, NULL, voltarToque, 0, 0);
    }
  }
  logoapp_marca((GfxRect){ right - 52.0f, topY + (voltarH - 52.0f) * 0.5f, 52.0f, 52.0f }, a);
  txt_desenhar_alpha(kick, cx - (float)kick.w * 0.5f, kickY, a * GFX_TOK_A(NV_C_AV_STUDIO_KICKER));
  txt_desenhar_alpha(tit, cx - (float)tit.w * 0.5f, titY, a * GFX_TOK_A(NV_C_AV_STUDIO_FG));

  // --- Rodape fixo na base por cima do corpo ---
  gfx_cor((GfxRect){ 0.0f, footSepY, telaW, telaH - footSepY }, 0.0f,
          GFX_TOK_RGB(NV_C_AV_STUDIO_VEIL), GFX_TOK_A(NV_C_AV_STUDIO_VEIL) * a);
  gfx_cor((GfxRect){ colX, footSepY, colW, 1.0f }, 0.0f,
          GFX_TOK_RGB(NV_C_AV_STUDIO_SEP), GFX_TOK_A(NV_C_AV_STUDIO_SEP) * a);
  {
    const float btnGap = 18.0f;
    float btnW = (colW - (ST_ACOES - 1) * btnGap) / ST_ACOES;
    GfxRect btnSalvar = { colX, footY, btnW, footH };
    GfxRect btnCancelar = { colX + btnW + btnGap, footY, btnW, footH };
    desenharBotaoRodape(0, btnSalvar, i18n("Usar avatar"), a, 1);
    desenharBotaoRodape(1, btnCancelar, i18n("Cancelar"), a, 1);
    GfxRect btnSortear = { colX + 2.0f * (btnW + btnGap), footY, btnW, footH };
    desenharBotaoRodape(2, btnSortear, i18n("Aleatório"), a, 1);
    GfxRect btnStudio = { colX + 3.0f * (btnW + btnGap), footY, btnW, footH };
    desenharBotaoRodape(3, btnStudio, i18n("Avatar 3D"), a, 1);
  }
}

static void desenharStudio(void) {
  if (aberto && modo3D) { desenharStudio3D(); return; }
  if (!aberto || animEntrada < 0.004f) return;

  float a = animEntrada;
  ponteiro_camada();
  ponteiro_alvo(0.0f, 0.0f, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);

  if (studioEhMobile()) {
    desenharMobile(a);
    return;
  }

  float oxReal = NV_LAYOUT_REAL_W > NV_TELA_BASE_W ? (NV_LAYOUT_REAL_W - NV_TELA_BASE_W) * 0.5f : 0.0f;
  float oyReal = NV_LAYOUT_REAL_H > NV_TELA_BASE_H ? (NV_LAYOUT_REAL_H - NV_TELA_BASE_H) * 0.5f : 0.0f;
  float ox = NV_TELA_W > NV_TELA_BASE_W ? (NV_TELA_W - NV_TELA_BASE_W) * 0.5f : 0.0f;
  float oy = NV_TELA_H > NV_TELA_BASE_H ? (NV_TELA_H - NV_TELA_BASE_H) * 0.5f : 0.0f;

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
  logoapp_marca((GfxRect){ ANC(oxReal + ST_LOGO_X), ANC(oyReal + ST_LOGO_Y), ST_LOGO_LADO, ST_LOGO_LADO }, a);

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
                                         GFX_TOK_BYTES(NV_C_PRESSURE_CRIT), 255, ST_ESQ_W - 24.0f);
    txt_desenhar_alpha(err, esqCx - err.w * 0.5f, ny, a * GFX_TOK_A(NV_C_PRESSURE_CRIT));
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
      float gap = fminf(ST_SWATCH_GAP, (ctrlMaxW - n * ST_SWATCH_LADO) / (n - 1));
      for (int c = 0; c < n; c++) {
        GfxRect sw = {
          ctrlX0 + (float)c * (ST_SWATCH_LADO + gap),
          sy,
          ST_SWATCH_LADO,
          ST_SWATCH_LADO
        };
        desenharSwatch(r, c, sw, alfaLinha, a, 0, 0.0f, 0.0f);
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
        desenharPilula(r, c, pil, rotuloPilula(r, c), alfaLinha, 0, 0.0f, 0.0f);
        px += largs[c] + ST_PILULA_GAP;
      }
    }
  }

  // Rodape (h=74): Usar avatar + Cancelar (sem Download PNG).
  float rodY = yLin0 + (float)ST_LIN_RODAPE * ST_LIN_H + ST_RODAPE_MT;
  const char *acoes[ST_ACOES] = {
    i18n("Usar avatar"), i18n("Cancelar"), i18n("Aleatório"), i18n("Avatar 3D")
  };
  float larg[ST_ACOES], soma = 0.0f;
  for (int i = 0; i < ST_ACOES; i++) {
    larg[i] = (float)txt_largura(TXT_G23B, acoes[i]) + 2.0f * ST_RODAPE_PAD;
    soma += larg[i];
  }
  float k = fminf(1.0f, (ST_DIR_W - (ST_ACOES - 1) * ST_RODAPE_GAP) / soma);
  float x = dirX;
  for (int i = 0; i < ST_ACOES; i++) {
    GfxRect btn = { x, rodY, larg[i] * k, ST_RODAPE_H };
    desenharBotaoRodape(i, btn, acoes[i], a, 0);
    x += btn.w + ST_RODAPE_GAP;
  }
}

// Interface abaixo de 100%: o Studio inteiro encolhe. So o desenho mede a tela (evento e
// atualizacao andam por linha e coluna). No toque e acima de 100% fica como era.
void avatar_studio_desenhar(Uint32 agora) {
  (void)agora;
  float ant = gfx_escala(), k = gfx_escala_txt();
  gfx_escala_sair(1.0f);
  if (k < 1.0f && !studioEhMobile()) gfx_escala_sair(k);
  desenharStudio();
  gfx_escala_sair(ant);
}

#include "avatar_studio_3d.inc"
