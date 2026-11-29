// NUVIO SENSE OVERLAY — Glass UI + Generative UI (Onda 2).
// Sem armazenamento por thread; zero logs de frase, título, perfil, URL ou token.
#include "senseui.h"
#include "senseacao.h"
#include "ajustes.h"
#include "anim.h"
#include "botoes.h"
#include "celular.h"
#include "faroltexto.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "ponteiro.h"
#include "sistexto.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// Ganchos fracos para manter testes e builds sem subsistemas de voz/celular.
extern __attribute__((weak)) int st_voz_disponivel(void);
extern __attribute__((weak)) int st_voz_iniciar(int dono);
extern __attribute__((weak)) void st_fechar(int dono);
extern __attribute__((weak)) int st_ler(int dono, char *dst, size_t n);
extern __attribute__((weak)) int st_estado(void);
extern __attribute__((weak)) float st_nivel(void);
extern __attribute__((weak)) int st_evento(const SDL_Event *e);

#define SUI_W          1480.0f
#define SUI_H           920.0f
#define SUI_X          ((NV_TELA_W - SUI_W) * 0.5f)
#define SUI_Y          ((NV_TELA_H - SUI_H) * 0.5f)
#define SUI_PAD_X        42.0f
#define SUI_CONT_W     (SUI_W - SUI_PAD_X * 2.0f)
#define SUI_VIEW_Y     (SUI_Y + 184.0f)
#define SUI_VIEW_H      674.0f

#define SUI_TARG_MAX    32
#define SUI_IDLE_SUG_N   5

typedef enum {
  TARG_NENHUM = 0,
  TARG_INPUT,
  TARG_CENTRAL,
  TARG_LIMPAR,
  TARG_DESFAZER,
  TARG_ACAO_NAV,
  TARG_COMPARAR,
  TARG_TITULO,
  TARG_SUG_IDLE,
  TARG_SUG_RESP
} SuiTargTipo;

typedef struct {
  SuiTargTipo tipo;
  int         row;
  int         idx;
  GfxRect     r;
  char        frase[SENSE_FRASE_MAX];
} SuiTarg;

typedef struct {
  int           aberta;
  int           ouvindo;
  int           foco;
  int           pediuCentral;
  int           temPedTitulo;
  char          pedTituloImdb[64];
  int           pedTituloCatIdx;
  int           temPedComparar;
  int           pedCompararIdx[3];
  int           pedCompararN;
  char          pedTela[48];
  char          frase[SENSE_FRASE_MAX];
  char          parcial[SENSE_FRASE_MAX];
  uint64_t      ultimaGenPronta;
  uint64_t      ultimaGenFoco;
  float         alpha;
  float         auroraFase;
  float         scrollY;
  float         scrollAlvo;
  float         animTarg[SUI_TARG_MAX];
  SuiTarg       targs[SUI_TARG_MAX];
  int           nTargs;
  SenseResposta resp;
  SenseEstado   est;
} SenseUi;

static SenseUi S;

static const char *const IDLE_SUGS[SUI_IDLE_SUG_N] = {
  FT_SENSE_OV_SUG1,
  FT_SENSE_OV_SUG2,
  FT_SENSE_OV_SUG3,
  FT_SENSE_OV_SUG4,
  FT_SENSE_OV_SUG5
};

static float normR(float px, float h) {
  float v = h > 1.0f ? (px / h) : 0.1f;
  return v > 0.5f ? 0.5f : (v < 0.0f ? 0.0f : v);
}

static void copiarTxtUi(char *dst, size_t cap, const char *src) {
  size_t n;
  if (!dst || !cap) return;
  if (!src) { dst[0] = 0; return; }
  n = strlen(src);
  if (n >= cap) n = cap - 1;
  if (n) memcpy(dst, src, n);
  dst[n] = 0;
}

static void construirTargets(float dt);
static void garantirFocoValido(void);
static void acionarTarget(int tIdx);

static void focarPonteiro(int a, int b) {
  (void)b;
  if (a >= 0 && a < S.nTargs) S.foco = a;
}

static void ativarPonteiro(int a, int b) {
  (void)b;
  if (a >= 0 && a < S.nTargs) {
    S.foco = a;
    acionarTarget(a);
  }
}

static void iniciarVozSeDisponivel(void) {
  S.ouvindo = 1;
  if (st_voz_disponivel && st_voz_disponivel() && st_voz_iniciar)
    st_voz_iniciar(ST_BUSCA);
}

static void pararVozSeAtiva(void) {
  S.ouvindo = 0;
  if (st_fechar) st_fechar(ST_BUSCA);
}

static void submeterFrase(const char *txt) {
  char limpa[SENSE_FRASE_MAX];
  copiarTxtUi(limpa, sizeof limpa, txt);
  if (!limpa[0]) return;
  pararVozSeAtiva();
  copiarTxtUi(S.frase, sizeof S.frase, limpa);
  S.parcial[0] = 0;
  S.scrollY = 0.0f;
  S.scrollAlvo = 0.0f;
  S.ultimaGenFoco = 0;
  senseacao_pedir(limpa);
  S.est = senseacao_estado(&S.resp);
  construirTargets(0.0f);
  garantirFocoValido();
}

void senseui_abrir(int iniciarOuvindo) {
  S.aberta = 1;
  S.pediuCentral = 0;
  S.temPedTitulo = 0;
  S.temPedComparar = 0;
  S.pedTela[0] = 0;
  S.scrollY = 0.0f;
  S.scrollAlvo = 0.0f;
  if (iniciarOuvindo) {
    S.frase[0] = 0;
    S.parcial[0] = 0;
    S.ultimaGenPronta = 0;
    S.ultimaGenFoco = 0;
    senseacao_limpar();
    memset(&S.resp, 0, sizeof S.resp);
    S.est = SENSE_EST_LIVRE;
    iniciarVozSeDisponivel();
  }
  construirTargets(0.0f);
  S.foco = (S.nTargs > 3) ? 2 : 0; // foca primeira sugestao ou Central
  garantirFocoValido();
}

void senseui_abrir_frase(const char *frase) {
  senseui_abrir(0);
  if (frase && frase[0]) submeterFrase(frase);
}

void senseui_fechar(void) {
  pararVozSeAtiva();
  S.aberta = 0;
}

int senseui_aberto(void) {
  return S.aberta || S.alpha > 0.01f;
}

static void garantirFocoValido(void) {
  if (S.nTargs <= 0) { S.foco = 0; return; }
  if (S.foco < 0) S.foco = 0;
  if (S.foco >= S.nTargs) S.foco = S.nTargs - 1;
}

// -------------------------------------------- layout & tabela de foco --------
static float medirCardAltura(const SenseBloco *bl) {
  if (!bl) return 0.0f;
  if (bl->tipo == SENSE_B_ACAO) return 102.0f;
  if (bl->tipo == SENSE_B_TEXTO) {
    float h = bl->corpo[0]
      ? txt_bloco_bruto(TXT_ILHA_TEXTO, bl->corpo, 230, 232, 240,
                        0.0f, 0.0f, SUI_CONT_W - 56.0f, 30.0f, 0.0f, 5)
      : 32.0f;
    return 68.0f + h;
  }
  if (bl->tipo == SENSE_B_FICHA) {
    int linhasFatos = (bl->nFatos + 1) / 2;
    int maxSinopse = bl->nFatos > 0 ? 2 : 3;
    float tw = SUI_CONT_W - (bl->nTitulos > 0 ? 192.0f : 52.0f);
    float fH = linhasFatos > 0 ? (float)linhasFatos * 56.0f + 6.0f : 0.0f;
    float sH = bl->corpo[0]
      ? txt_bloco_bruto(TXT_ILHA_APOIO, bl->corpo, 200, 206, 220,
                        0.0f, 0.0f, tw, 24.0f, 0.0f, maxSinopse) + 10.0f
      : 0.0f;
    float corpoH = 62.0f + sH + fH;
    if (bl->nTitulos > 0 && corpoH < 210.0f) corpoH = 210.0f;
    return corpoH;
  }
  if (bl->tipo == SENSE_B_TITULOS) return 312.0f;
  if (bl->tipo == SENSE_B_COMPARAR) return 268.0f;
  return 0.0f;
}

static void addTarget(SuiTargTipo tipo, int row, int idx, GfxRect r, const char *frase) {
  if (S.nTargs >= SUI_TARG_MAX) return;
  SuiTarg *t = &S.targs[S.nTargs++];
  memset(t, 0, sizeof *t);
  t->tipo = tipo;
  t->row = row;
  t->idx = idx;
  t->r = r;
  if (frase) copiarTxtUi(t->frase, sizeof t->frase, frase);
}

static void construirTargets(float dt) {
  int prevCount = S.nTargs;
  int oldFocusedTipo = (S.foco >= 0 && S.foco < prevCount) ? S.targs[S.foco].tipo : TARG_NENHUM;
  int oldFocusedIdx = (S.foco >= 0 && S.foco < prevCount) ? S.targs[S.foco].idx : 0;

  S.nTargs = 0;

  // Linha 0: cabecalho + barra de pedido
  {
    const char *lblCentral = i18n(FT_SENSE_OV_CENTRAL);
    float wCentral = (float)txt_largura(TXT_ILHA_SEG, lblCentral) + 48.0f;
    if (wCentral < 210.0f) wCentral = 210.0f;
    float xLimpar = SUI_X + SUI_W - SUI_PAD_X;

    if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
      const char *lblLimpar = i18n(FT_SENSE_OV_LIMPAR);
      float wLimpar = (float)txt_largura(TXT_ILHA_SEG, lblLimpar) + 44.0f;
      if (wLimpar < 150.0f) wLimpar = 150.0f;
      xLimpar -= wLimpar;
      addTarget(TARG_LIMPAR, 0, 0, (GfxRect){ xLimpar, SUI_Y + 30.0f, wLimpar, 44.0f }, NULL);
      xLimpar -= 12.0f;
    }

    addTarget(TARG_CENTRAL, 0, 0, (GfxRect){ xLimpar - wCentral, SUI_Y + 30.0f, wCentral, 44.0f }, NULL);
    addTarget(TARG_INPUT, 0, 1,
              (GfxRect){ SUI_X + SUI_W - SUI_PAD_X - 186.0f, SUI_Y + 106.0f, 174.0f, 52.0f }, NULL);
  }

  if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
    float curY = SUI_VIEW_Y + 52.0f - S.scrollY;
    int nextRow = 1;

    for (int b = 0; b < S.resp.nBlocos; b++) {
      const SenseBloco *bl = &S.resp.blocos[b];
      float ch = medirCardAltura(bl);
      if (bl->tipo == SENSE_B_ACAO) {
        if (S.resp.temUndo && S.resp.undoDisponivel && !S.resp.undoDesfeito) {
          addTarget(TARG_DESFAZER, nextRow++, 0,
                    (GfxRect){ SUI_X + SUI_W - SUI_PAD_X - 208.0f, curY + 24.0f, 180.0f, 54.0f }, NULL);
        } else if (bl->acaoTipo == SENSE_AC_ABRIR_TELA || bl->acaoTipo == SENSE_AC_DIAGNOSTICAR) {
          addTarget(TARG_ACAO_NAV, nextRow++, b,
                    (GfxRect){ SUI_X + SUI_W - SUI_PAD_X - 188.0f, curY + 24.0f, 160.0f, 54.0f }, NULL);
        }
      } else if (bl->tipo == SENSE_B_TITULOS && bl->nTitulos > 0) {
        int show = bl->nTitulos > 5 ? 5 : bl->nTitulos;
        float cw = 186.0f, gap = 28.0f;
        float bx = SUI_X + SUI_PAD_X + 22.0f;
        int rowTit = nextRow++;
        for (int i = 0; i < show; i++) {
          addTarget(TARG_TITULO, rowTit, (b << 4) | i,
                    (GfxRect){ bx + (float)i * (cw + gap), curY + 46.0f, cw, 248.0f }, NULL);
        }
      } else if (bl->tipo == SENSE_B_COMPARAR && bl->nTitulos >= 2) {
        int temCat = 0;
        for (int i = 0; i < bl->nTitulos && i < 3; i++)
          if (bl->titulos[i].catIndice >= 0) temCat++;
        if (temCat >= 2) {
          addTarget(TARG_COMPARAR, nextRow++, b,
                    (GfxRect){ SUI_X + SUI_W - SUI_PAD_X - 216.0f, curY + ch - 68.0f, 188.0f, 48.0f }, NULL);
        }
      }
      curY += ch + 14.0f;
    }

    // Sugestoes de acompanhamento
    if (S.resp.nSugestoes > 0) {
      float cx = SUI_X + SUI_PAD_X;
      float cy = curY + 6.0f;
      int rowS = nextRow++;
      for (int i = 0; i < S.resp.nSugestoes; i++) {
        float w = (float)txt_largura(TXT_ILHA_SEG, S.resp.sugestoes[i]) + 44.0f;
        if (w < 140.0f) w = 140.0f;
        if (w > 460.0f) w = 460.0f;
        if (cx + w > SUI_X + SUI_W - SUI_PAD_X && cx > SUI_X + SUI_PAD_X + 1.0f) {
          cx = SUI_X + SUI_PAD_X;
          cy += 56.0f;
          rowS++;
        }
        addTarget(TARG_SUG_RESP, rowS, i, (GfxRect){ cx, cy, w, 46.0f }, S.resp.sugestoes[i]);
        cx += w + 14.0f;
      }
    }
  } else if (S.est != SENSE_EST_PENSANDO) {
    // Chips iniciais de sugestao
    float cx = SUI_X + SUI_PAD_X;
    float cy = SUI_VIEW_Y + 56.0f;
    int rowS = 1;
    for (int i = 0; i < SUI_IDLE_SUG_N; i++) {
      const char *lbl = i18n(IDLE_SUGS[i]);
      float w = (float)txt_largura(TXT_ILHA_SEG, lbl) + 48.0f;
      if (w < 200.0f) w = 200.0f;
      if (cx + w > SUI_X + SUI_W - SUI_PAD_X) {
        cx = SUI_X + SUI_PAD_X;
        cy += 64.0f;
        rowS++;
      }
      addTarget(TARG_SUG_IDLE, rowS, i, (GfxRect){ cx, cy, w, 50.0f }, lbl);
      cx += w + 16.0f;
    }
  }

  // Preserva foco semantico entre quadros
  if (S.est == SENSE_EST_PRONTO && S.resp.geracao != 0 && S.resp.geracao != S.ultimaGenFoco) {
    S.ultimaGenFoco = S.resp.geracao;
    int picked = -1;
    for (int i = 0; i < S.nTargs; i++) {
      if (S.targs[i].tipo == TARG_DESFAZER || S.targs[i].tipo == TARG_ACAO_NAV ||
          S.targs[i].tipo == TARG_TITULO || S.targs[i].tipo == TARG_COMPARAR) {
        picked = i;
        break;
      }
    }
    if (picked < 0) {
      for (int i = 0; i < S.nTargs; i++)
        if (S.targs[i].tipo == TARG_SUG_RESP) { picked = i; break; }
    }
    if (picked >= 0) S.foco = picked;
  } else if (oldFocusedTipo != TARG_NENHUM) {
    for (int i = 0; i < S.nTargs; i++) {
      if (S.targs[i].tipo == oldFocusedTipo && S.targs[i].idx == oldFocusedIdx) {
        S.foco = i;
        break;
      }
    }
  }
  garantirFocoValido();

  for (int i = 0; i < SUI_TARG_MAX; i++) {
    float alvo = (i == S.foco && i < S.nTargs) ? 1.0f : 0.0f;
    if (dt > 0.0f) S.animTarg[i] = anim_mola(S.animTarg[i], alvo, dt, 18.0f);
    else S.animTarg[i] = alvo;
  }
}

static void acionarTarget(int tIdx) {
  if (tIdx < 0 || tIdx >= S.nTargs) return;
  const SuiTarg *t = &S.targs[tIdx];

  if (t->tipo == TARG_CENTRAL) {
    S.pediuCentral = 1;
    senseui_fechar();
    return;
  }
  if (t->tipo == TARG_LIMPAR) {
    senseui_abrir(1);
    return;
  }
  if (t->tipo == TARG_INPUT) {
    if (S.frase[0]) submeterFrase(S.frase);
    else if (S.ouvindo) pararVozSeAtiva();
    else iniciarVozSeDisponivel();
    return;
  }
  if (t->tipo == TARG_DESFAZER) {
    if (senseacao_desfazer()) {
      S.est = senseacao_estado(&S.resp);
      construirTargets(0.0f);
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_ACAO_NAV) {
    int b = t->idx;
    if (b >= 0 && b < S.resp.nBlocos) {
      const SenseBloco *bl = &S.resp.blocos[b];
      if (bl->acaoTipo == SENSE_AC_DIAGNOSTICAR) {
        copiarTxtUi(S.pedTela, sizeof S.pedTela, "diagnostico");
        senseui_fechar();
      } else if (bl->acaoAlvo[0]) {
        if (!strcmp(bl->acaoAlvo, "central")) S.pediuCentral = 1;
        else copiarTxtUi(S.pedTela, sizeof S.pedTela, bl->acaoAlvo);
        senseui_fechar();
      }
    }
    return;
  }
  if (t->tipo == TARG_TITULO) {
    int b = t->idx >> 4;
    int i = t->idx & 0xF;
    if (b >= 0 && b < S.resp.nBlocos && i >= 0 && i < S.resp.blocos[b].nTitulos) {
      const SenseTitulo *st = &S.resp.blocos[b].titulos[i];
      if (st->imdb[0]) {
        copiarTxtUi(S.pedTituloImdb, sizeof S.pedTituloImdb, st->imdb);
        S.pedTituloCatIdx = st->catIndice;
        S.temPedTitulo = 1;
        senseui_fechar();
      }
    }
    return;
  }
  if (t->tipo == TARG_COMPARAR) {
    int b = t->idx;
    if (b >= 0 && b < S.resp.nBlocos) {
      S.pedCompararN = 0;
      for (int i = 0; i < S.resp.blocos[b].nTitulos && S.pedCompararN < 3; i++) {
        if (S.resp.blocos[b].titulos[i].catIndice >= 0)
          S.pedCompararIdx[S.pedCompararN++] = S.resp.blocos[b].titulos[i].catIndice;
      }
      if (S.pedCompararN >= 2) {
        S.temPedComparar = 1;
        senseui_fechar();
      }
    }
    return;
  }
  if (t->tipo == TARG_SUG_IDLE || t->tipo == TARG_SUG_RESP) {
    if (t->frase[0]) submeterFrase(t->frase);
    return;
  }
}

static void moverFocoVertical(int dir) {
  if (S.nTargs < 2) return;
  garantirFocoValido();
  int curRow = S.targs[S.foco].row;
  float curCx = S.targs[S.foco].r.x + S.targs[S.foco].r.w * 0.5f;
  int best = -1;
  int bestRow = dir > 0 ? 9999 : -9999;
  float bestDist = 1e9f;

  for (int i = 0; i < S.nTargs; i++) {
    int r = S.targs[i].row;
    if (dir > 0 && r <= curRow) continue;
    if (dir < 0 && r >= curRow) continue;
    float cx = S.targs[i].r.x + S.targs[i].r.w * 0.5f;
    float dist = fabsf(cx - curCx);
    int closerRow = dir > 0 ? (r < bestRow) : (r > bestRow);
    if (closerRow || (r == bestRow && dist < bestDist)) {
      best = i;
      bestRow = r;
      bestDist = dist;
    }
  }
  if (best >= 0) {
    S.foco = best;
    float tyTop = S.targs[best].r.y;
    float tyBot = tyTop + S.targs[best].r.h;
    if (tyBot > SUI_VIEW_Y + SUI_VIEW_H - 12.0f)
      S.scrollAlvo += tyBot - (SUI_VIEW_Y + SUI_VIEW_H - 18.0f);
    else if (tyTop < SUI_VIEW_Y + 48.0f && S.targs[best].row > 0)
      S.scrollAlvo -= (SUI_VIEW_Y + 56.0f) - tyTop;
    if (S.scrollAlvo < 0.0f) S.scrollAlvo = 0.0f;
  }
}

static void moverFocoHorizontal(int dir) {
  if (S.nTargs < 2) return;
  garantirFocoValido();
  if (dir > 0 && S.foco + 1 < S.nTargs) S.foco++;
  else if (dir < 0 && S.foco > 0) S.foco--;
}

// -------------------------------------------------- eventos e atualizacao ----
static void apagarUltimoCharUtf8(char *s) {
  size_t len = strlen(s);
  while (len > 0 && (((unsigned char)s[len - 1] & 0xC0) == 0x80)) len--;
  if (len > 0) len--;
  s[len] = 0;
}

void senseui_evento(const SDL_Event *e) {
  if (!e || !S.aberta) return;
  if (st_evento && st_evento(e)) return;

  if (e->type == SDL_TEXTINPUT) {
    size_t cur = strlen(S.frase);
    size_t add = strlen(e->text.text);
    if (cur + add < sizeof S.frase) {
      memcpy(S.frase + cur, e->text.text, add + 1);
      S.ouvindo = 0;
    }
    return;
  }

  if (e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;

  // CH+ / Azul curto fecha quando ja esta aberto
  if (k == SDLK_s || k == SDLK_F7 || k == SDLK_PAGEUP ||
      e->key.keysym.scancode == (SDL_Scancode)NV_SCANCODE_CH_UP) {
    senseui_fechar();
    return;
  }

  if (k == SDLK_BACKSPACE && S.frase[0]) {
    apagarUltimoCharUtf8(S.frase);
    return;
  }

  if (nv_tecla_voltar(e)) {
    senseui_fechar();
    return;
  }

  if (k == SDLK_UP) { moverFocoVertical(-1); return; }
  if (k == SDLK_DOWN) { moverFocoVertical(1); return; }
  if (k == SDLK_LEFT) { moverFocoHorizontal(-1); return; }
  if (k == SDLK_RIGHT) { moverFocoHorizontal(1); return; }

  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT || k == SDLK_SPACE) && !e->key.repeat) {
    if (S.frase[0] && S.foco >= 0 && S.foco < S.nTargs && S.targs[S.foco].tipo == TARG_INPUT) {
      submeterFrase(S.frase);
    } else if (S.frase[0] && S.est == SENSE_EST_LIVRE) {
      submeterFrase(S.frase);
    } else {
      acionarTarget(S.foco);
    }
    return;
  }

  // Entrada direta por teclas ASCII se nao vier via TEXTINPUT
  if (k >= SDLK_a && k <= SDLK_z && !(e->key.keysym.mod & (KMOD_CTRL | KMOD_ALT))) {
    size_t cur = strlen(S.frase);
    if (cur + 2 < sizeof S.frase) {
      S.frase[cur] = (char)k;
      S.frase[cur + 1] = 0;
      S.ouvindo = 0;
    }
  } else if (k >= SDLK_0 && k <= SDLK_9 && !(e->key.keysym.mod & (KMOD_CTRL | KMOD_ALT))) {
    size_t cur = strlen(S.frase);
    if (cur + 2 < sizeof S.frase) {
      S.frase[cur] = (char)k;
      S.frase[cur + 1] = 0;
      S.ouvindo = 0;
    }
  }
}

void senseui_atualizar(float dt, Uint32 agora) {
  (void)agora;
  float alvoA = S.aberta ? 1.0f : 0.0f;
  S.alpha = anim_mola(S.alpha, alvoA, dt, 16.0f);
  if (!S.aberta && S.alpha < 0.01f) { S.alpha = 0.0f; return; }

  if (!ajustes_animacoes_reduzidas())
    S.auroraFase += dt * 1.4f;

  // Poll de voz nativa (Android / Samsung TPK)
  if (S.ouvindo && st_ler && st_estado) {
    char buf[SENSE_FRASE_MAX] = "";
    int r = st_ler(ST_BUSCA, buf, sizeof buf);
    if (r == ST_TEXTO && buf[0]) {
      copiarTxtUi(S.parcial, sizeof S.parcial, buf);
    } else if (r == ST_FIM) {
      S.ouvindo = 0;
      if (buf[0]) submeterFrase(buf);
      else if (S.parcial[0]) submeterFrase(S.parcial);
    } else if (r == ST_CANCELOU || r == ST_PEDE_TECLADO) {
      S.ouvindo = 0;
    }
  }

  SenseEstado prevEst = S.est;
  S.est = senseacao_estado(&S.resp);
  if (S.est == SENSE_EST_PRONTO && (prevEst != SENSE_EST_PRONTO || S.resp.geracao != S.ultimaGenPronta)) {
    S.ultimaGenPronta = S.resp.geracao;
    char navAlvo[48] = "";
    if (senseacao_consumir_navegacao(navAlvo, sizeof navAlvo)) {
      if (!strcmp(navAlvo, "central")) S.pediuCentral = 1;
      else copiarTxtUi(S.pedTela, sizeof S.pedTela, navAlvo);
    }
  }

  S.scrollY = anim_mola(S.scrollY, S.scrollAlvo, dt, 14.0f);
  construirTargets(dt);
}

// ------------------------------------------------------------ desenho --------
static void desenharAuroraTopo(GfxRect stage, float a, Uint32 agora) {
  float red = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f;
  float t = red ? 0.0f : ((float)agora * 0.0014f);
  float cx1 = stage.w * (0.28f + 0.16f * sinf(t));
  float cx2 = stage.w * (0.72f + 0.16f * cosf(t * 0.8f));

  // Brilho suave prismatico no topo interno do painel
  gfx_luz_canto(stage, normR(32.0f, stage.h), cx1, -24.0f, 520.0f,
                0.18f, 0.80f, 0.98f, 0.22f * a);
  gfx_luz_canto(stage, normR(32.0f, stage.h), cx2, -24.0f, 520.0f,
                0.65f, 0.45f, 0.96f, 0.18f * a);

  // Fita luminosa prismatica superior de 5px
  gfx_recorte(stage.x + 26.0f, stage.y, stage.w - 52.0f, 6.0f);
  float segW = (stage.w - 52.0f) / 3.0f;
  gfx_cor((GfxRect){ stage.x + 26.0f, stage.y, segW + 20.0f, 5.0f }, 0.5f, 0.22f, 0.86f, 0.98f, 0.92f * a);
  gfx_cor((GfxRect){ stage.x + 26.0f + segW, stage.y, segW + 20.0f, 5.0f }, 0.5f, 0.52f, 0.48f, 0.98f, 0.92f * a);
  gfx_cor((GfxRect){ stage.x + 26.0f + segW * 2.0f, stage.y, segW, 5.0f }, 0.5f, 0.92f, 0.42f, 0.78f, 0.88f * a);
  gfx_sem_recorte();
}

static void desenharOndasVoz(float x, float y, float a, Uint32 agora) {
  float amp = (st_nivel && S.ouvindo) ? (0.35f + st_nivel() * 0.65f) : 0.55f;
  int red = ajustes_animacoes_reduzidas();
  float t = red ? 0.0f : (float)agora * 0.008f;

  for (int i = 0; i < 5; i++) {
    float ph = sinf(t + (float)i * 1.15f);
    float h = S.ouvindo
      ? (red ? 14.0f : (10.0f + (18.0f * amp) * (0.5f + 0.5f * ph)))
      : 8.0f;
    float bx = x + (float)i * 9.0f;
    float by = y - h * 0.5f;
    float cr = (i < 2) ? 0.22f : ((i < 4) ? 0.56f : 0.92f);
    float cg = (i < 2) ? 0.84f : ((i < 4) ? 0.52f : 0.44f);
    float cb = (i < 2) ? 0.98f : ((i < 4) ? 0.98f : 0.78f);
    gfx_cor((GfxRect){ bx, by, 5.0f, h }, 0.5f, cr, cg, cb, (S.ouvindo ? 0.95f : 0.45f) * a);
  }
}

static void desenharStatusChip(float x, float y, float a) {
  const char *txt = FT_SENSE_MARCA;
  float cr = 0.22f, cg = 0.85f, cb = 0.98f;

  if (S.est == SENSE_EST_PENSANDO) {
    txt = FT_SENSE_OV_PENSANDO;
    cr = 0.62f; cg = 0.48f; cb = 0.98f;
  } else if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
    txt = S.resp.undoDesfeito ? FT_SENSE_OV_DESFEITO : FT_SENSE_OV_CONCLUIDO;
    if (S.resp.undoDesfeito) { cr = 0.96f; cg = 0.62f; cb = 0.14f; }
    else { cr = 0.14f; cg = 0.84f; cb = 0.56f; }
  } else if (S.ouvindo) {
    txt = FT_OUVINDO;
  }

  TxtLinha tl = txt_linha(TXT_AJ_CHIP, txt, 232, 240, 250, 255);
  GfxRect pill = { x, y, tl.w + 38.0f, 32.0f };
  gfx_cor(pill, 0.5f, cr, cg, cb, 0.18f * a);
  gfx_anel(pill, 0.5f, 1.5f, cr, cg, cb, 0.48f * a);
  gfx_cor((GfxRect){ x + 12.0f, y + 11.0f, 10.0f, 10.0f }, 0.5f, cr, cg, cb, 0.95f * a);
  txt_desenhar_alpha(tl, x + 28.0f, y + (32.0f - tl.h) * 0.5f, a);
}

static void desenharPosterCard(const SenseTitulo *st, GfxRect r, float foco, float a) {
  float rp = normR(16.0f, r.h);
  GfxRect imgR = { r.x, r.y, r.w, 190.0f };
  GLuint tex = st->poster[0] ? tex_obter_larg(st->poster, imgR.w) : 0;

  gfx_vidro_painel(r, rp, 0.34f, a);
  if (foco > 0.01f) gfx_vidro_cartao(r, rp, foco, a);

  if (tex) {
    gfx_rect(imgR, tex, GFX_CARD, foco, 0.0f, 0.0f, normR(14.0f, imgR.h), 1.0f, 1, 1, a);
    gfx_veu_base(imgR, normR(14.0f, imgR.h), 0.38f, 0.68f * a);
  } else {
    gfx_cor(imgR, normR(14.0f, imgR.h), 0.12f, 0.15f, 0.22f, 0.92f * a);
    gfx_luz_canto(imgR, normR(14.0f, imgR.h), 30.0f, 30.0f, 140.0f, 0.22f, 0.78f, 0.96f, 0.20f * a);
  }

  // Badge nota / ano no canto superior direito da capa
  if (st->nota[0] || st->ano[0]) {
    const char *bd = st->nota[0] ? st->nota : st->ano;
    TxtLinha tb = txt_linha_bruta(TXT_AJ_MINI9B, bd, 240, 246, 255, 255);
    GfxRect br = { r.x + r.w - tb.w - 22.0f, r.y + 8.0f, tb.w + 14.0f, 22.0f };
    gfx_cor(br, 0.5f, 0.05f, 0.07f, 0.11f, 0.80f * a);
    txt_desenhar_alpha(tb, br.x + 7.0f, br.y + (22.0f - tb.h) * 0.5f, a);
  }

  TxtLinha tt = txt_linha_corta_bruta(TXT_ILHA_ITEM, st->titulo, 245, 247, 252, 255, r.w - 20.0f);
  txt_desenhar_alpha(tt, r.x + 10.0f, r.y + 196.0f, a);

  const char *sub = st->motivo[0] ? st->motivo : (st->ano[0] ? st->ano : st->tipo);
  if (sub[0]) {
    TxtLinha ts = txt_linha_corta_bruta(TXT_ILHA_HORA, sub, 165, 178, 198, 255, r.w - 20.0f);
    txt_desenhar_alpha(ts, r.x + 10.0f, r.y + 222.0f, a * 0.92f);
  }
}

static void desenharPillAcao(const SuiTarg *t, const char *chaveI18n, const char *bruta,
                             float foco, float a, int acentoCyan) {
  TxtLinha tl = chaveI18n
    ? txt_linha(TXT_ILHA_SEG, chaveI18n, gfx_vidro_tinta(foco), gfx_vidro_tinta(foco), gfx_vidro_tinta(foco), 255)
    : txt_linha_corta_bruta(TXT_ILHA_SEG, bruta ? bruta : "", gfx_vidro_tinta(foco),
                            gfx_vidro_tinta(foco), gfx_vidro_tinta(foco), 255, t->r.w - 24.0f);
  float rp = normR(22.0f, t->r.h);
  if (acentoCyan && foco < 0.3f) {
    gfx_cor(t->r, rp, 0.14f, 0.72f, 0.92f, 0.24f * a);
    gfx_anel(t->r, rp, 1.5f, 0.28f, 0.86f, 0.98f, 0.65f * a);
  } else {
    gfx_vidro_painel(t->r, rp, 0.42f, a);
    gfx_vidro_pilula_cheia(t->r, rp, foco, a);
  }
  if (foco > 0.05f) gfx_vidro_foco(t->r, rp, foco, a);
  txt_desenhar_alpha(tl, t->r.x + (t->r.w - tl.w) * 0.5f, t->r.y + (t->r.h - tl.h) * 0.5f, a);
}

void senseui_desenhar(Uint32 agora) {
  float a = S.alpha;
  if (!S.aberta && a < 0.01f) return;

  ponteiro_camada();

  // Veu de fundo + estagio Glass 1480x920
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 0.02f, 0.03f, 0.05f, 0.68f * a);
  gfx_vidro_cobrir();

  GfxRect stage = { SUI_X, SUI_Y, SUI_W, SUI_H };
  float sr = normR(32.0f, stage.h);
  gfx_vidro_ou_solido(stage, sr, GFX_VIDRO_DENS_MODAL, a, 0.07f, 0.08f, 0.12f, 0.96f);
  desenharAuroraTopo(stage, a, agora);
  gfx_vidro_borda(stage, sr, a);

  // Cabecalho: marca + status badge
  {
    gfx_cor((GfxRect){ SUI_X + SUI_PAD_X, SUI_Y + 38.0f, 22.0f, 22.0f }, 0.5f, 0.22f, 0.86f, 0.98f, a);
    gfx_anel((GfxRect){ SUI_X + SUI_PAD_X - 4.0f, SUI_Y + 34.0f, 30.0f, 30.0f }, 0.5f, 2.0f,
             0.56f, 0.48f, 0.98f, 0.72f * a);
    TxtLinha tMarca = txt_linha(TXT_ILHA_TITULO, FT_SENSE_MARCA, 245, 247, 252, 255);
    txt_desenhar_alpha(tMarca, SUI_X + SUI_PAD_X + 40.0f, SUI_Y + 26.0f, a);
    desenharStatusChip(SUI_X + SUI_PAD_X + 40.0f + tMarca.w + 20.0f, SUI_Y + 34.0f, a);
  }

  // Barra de pedido / voz
  {
    GfxRect bar = { SUI_X + SUI_PAD_X, SUI_Y + 96.0f, SUI_CONT_W, 72.0f };
    gfx_vidro_painel(bar, 0.5f, 0.34f, a);
    gfx_anel(bar, 0.5f, 1.5f, 0.24f, 0.84f, 0.98f, (S.ouvindo ? 0.55f : 0.20f) * a);

    desenharOndasVoz(bar.x + 26.0f, bar.y + bar.h * 0.5f, a, agora);

    const char *visTexto = S.frase[0] ? S.frase : (S.parcial[0] ? S.parcial : NULL);
    if (visTexto) {
      TxtLinha tv = txt_linha_corta_bruta(TXT_BODY, visTexto, 245, 247, 252, 255, bar.w - 310.0f);
      txt_desenhar_alpha(tv, bar.x + 86.0f, bar.y + (bar.h - tv.h) * 0.5f, a);
    } else {
      const char *ph = S.ouvindo ? FT_SENSE_OV_OUVINDO : FT_SENSE_OV_PRONTO;
      TxtLinha tp = txt_linha(TXT_BODY, ph, 155, 168, 188, 255);
      txt_desenhar_alpha(tp, bar.x + 86.0f, bar.y + (bar.h - tp.h) * 0.5f, a * 0.9f);
    }
  }

  // Targets da faixa superior (Central de controle, Novo pedido, Falar/Enviar)
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_CENTRAL && t->tipo != TARG_LIMPAR && t->tipo != TARG_INPUT) continue;
    float f = S.animTarg[i];
    if (t->tipo == TARG_CENTRAL) desenharPillAcao(t, FT_SENSE_OV_CENTRAL, NULL, f, a, 0);
    else if (t->tipo == TARG_LIMPAR) desenharPillAcao(t, FT_SENSE_OV_LIMPAR, NULL, f, a, 0);
    else desenharPillAcao(t, S.frase[0] ? FT_SENSE_OV_ENVIAR : FT_SENSE_OV_FALAR, NULL, f, a, 1);
    ponteiro_alvo(t->r.x, t->r.y, t->r.w, t->r.h, focarPonteiro, ativarPonteiro, i, 0);
  }

  // Conteudo Generative UI dentro de area recortada
  gfx_recorte(SUI_X + SUI_PAD_X - 4.0f, SUI_VIEW_Y - 4.0f, SUI_CONT_W + 8.0f, SUI_VIEW_H + 8.0f);

  if (S.est == SENSE_EST_PENSANDO) {
    TxtLinha tp = txt_linha(TXT_HEADLINE, FT_SENSE_OV_PENSANDO, 228, 238, 252, 255);
    txt_desenhar_alpha(tp, SUI_X + SUI_PAD_X, SUI_VIEW_Y + 12.0f, a);
    for (int k = 0; k < 2; k++) {
      GfxRect sk = { SUI_X + SUI_PAD_X, SUI_VIEW_Y + 64.0f + (float)k * 130.0f, SUI_CONT_W, 108.0f };
      gfx_esqueleto(sk, normR(20.0f, sk.h), 0.22f, 0.78f, 0.96f, 0.24f * a);
    }
  } else if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
    // Linha principal da resposta
    if (S.resp.fala[0]) {
      TxtLinha tf = txt_linha_corta_bruta(TXT_CALLOUT, S.resp.fala, 245, 248, 255, 255, SUI_CONT_W);
      txt_desenhar_alpha(tf, SUI_X + SUI_PAD_X, SUI_VIEW_Y + 4.0f, a);
    }

    float curY = SUI_VIEW_Y + 52.0f - S.scrollY;
    for (int b = 0; b < S.resp.nBlocos; b++) {
      const SenseBloco *bl = &S.resp.blocos[b];
      float ch = medirCardAltura(bl);
      GfxRect card = { SUI_X + SUI_PAD_X, curY, SUI_CONT_W, ch };
      float cr = normR(22.0f, ch);

      if (bl->tipo == SENSE_B_ACAO) {
        float srC = bl->acaoBloqueada ? 0.95f : (bl->acaoDesfeita ? 0.96f : 0.14f);
        float sgC = bl->acaoBloqueada ? 0.28f : (bl->acaoDesfeita ? 0.64f : 0.84f);
        float sbC = bl->acaoBloqueada ? 0.42f : (bl->acaoDesfeita ? 0.14f : 0.58f);
        const char *badgeKey = bl->acaoBloqueada ? FT_SENSE_OV_BLOQUEADO
          : (bl->acaoDesfeita ? FT_SENSE_OV_DESFEITO : FT_SENSE_OV_CONCLUIDO);

        gfx_vidro_painel(card, cr, 0.36f, a);
        gfx_cor((GfxRect){ card.x, card.y, 7.0f, card.h }, 0.4f, srC, sgC, sbC, 0.92f * a);

        TxtLinha tb = txt_linha(TXT_AJ_CHIP, badgeKey, 245, 248, 252, 255);
        GfxRect bRect = { card.x + 26.0f, card.y + 18.0f, tb.w + 26.0f, 30.0f };
        gfx_cor(bRect, 0.5f, srC, sgC, sbC, 0.24f * a);
        gfx_anel(bRect, 0.5f, 1.5f, srC, sgC, sbC, 0.65f * a);
        txt_desenhar_alpha(tb, bRect.x + 13.0f, bRect.y + (30.0f - tb.h) * 0.5f, a);

        TxtLinha th = txt_linha_corta_bruta(TXT_ILHA_NOME, bl->cabecalho, 245, 247, 252, 255, card.w - 300.0f);
        txt_desenhar_alpha(th, bRect.x + bRect.w + 16.0f, card.y + 18.0f, a);

        if (bl->acaoResumo[0]) {
          TxtLinha tr = txt_linha_corta_bruta(TXT_ILHA_CORPO, bl->acaoResumo, 200, 210, 228, 255, card.w - 280.0f);
          txt_desenhar_alpha(tr, card.x + 26.0f, card.y + 58.0f, a);
        }
      } else if (bl->tipo == SENSE_B_TEXTO) {
        gfx_vidro_painel(card, cr, 0.30f, a);
        if (bl->cabecalho[0]) {
          TxtLinha tk = txt_linha_corta_bruta(TXT_ILHA_SECAO, bl->cabecalho, 110, 224, 252, 255, card.w - 56.0f);
          txt_desenhar_alpha(tk, card.x + 26.0f, card.y + 18.0f, a);
        }
        if (bl->corpo[0]) {
          txt_bloco_bruto(TXT_ILHA_TEXTO, bl->corpo, 232, 236, 244,
                          card.x + 26.0f, card.y + 52.0f, card.w - 56.0f, 30.0f, a, 5);
        }
      } else if (bl->tipo == SENSE_B_FICHA) {
        gfx_vidro_painel(card, cr, 0.30f, a);
        float textX = card.x + 26.0f;
        float textW = card.w - 52.0f;

        if (bl->nTitulos > 0) {
          GfxRect pr = { card.x + 24.0f, card.y + 20.0f, 114.0f, 170.0f };
          GLuint tex = bl->titulos[0].poster[0] ? tex_obter_larg(bl->titulos[0].poster, pr.w) : 0;
          if (tex) gfx_rect(pr, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, normR(12.0f, pr.h), 1, 1, 1, a);
          else gfx_cor(pr, normR(12.0f, pr.h), 0.14f, 0.16f, 0.24f, 0.9f * a);
          textX += 140.0f;
          textW -= 140.0f;
        }

        if (bl->cabecalho[0]) {
          TxtLinha th = txt_linha_corta_bruta(TXT_ILHA_SECAO, bl->cabecalho, 110, 224, 252, 255, textW);
          txt_desenhar_alpha(th, textX, card.y + 16.0f, a);
        }
        float fy = card.y + 48.0f;
        if (bl->corpo[0]) {
          int maxSinopse = bl->nFatos > 0 ? 2 : 3;
          fy += txt_bloco_bruto(TXT_ILHA_APOIO, bl->corpo, 210, 216, 228,
                                textX, fy, textW, 24.0f, a, maxSinopse) + 10.0f;
        }
        float cellW = (textW - 14.0f) * 0.5f;
        for (int f = 0; f < bl->nFatos; f++) {
          int col = f % 2;
          int row = f / 2;
          GfxRect cell = { textX + (float)col * (cellW + 14.0f), fy + (float)row * 56.0f, cellW, 48.0f };
          gfx_cor(cell, normR(12.0f, cell.h), 0.95f, 0.97f, 1.0f, 0.06f * a);
          TxtLinha fk = txt_linha_corta_bruta(TXT_AJ_CAPS13, bl->fatos[f][0], 148, 168, 194, 255, cell.w - 24.0f);
          TxtLinha fv = txt_linha_corta_bruta(TXT_ILHA_SUB, bl->fatos[f][1], 244, 246, 252, 255, cell.w - 24.0f);
          txt_desenhar_alpha(fk, cell.x + 12.0f, cell.y + 5.0f, a);
          txt_desenhar_alpha(fv, cell.x + 12.0f, cell.y + 23.0f, a);
        }
      } else if (bl->tipo == SENSE_B_TITULOS) {
        gfx_vidro_painel(card, cr, 0.28f, a);
        if (bl->cabecalho[0]) {
          TxtLinha th = txt_linha_corta_bruta(TXT_ILHA_SECAO, bl->cabecalho, 228, 236, 250, 255, card.w - 56.0f);
          txt_desenhar_alpha(th, card.x + 22.0f, card.y + 16.0f, a);
        }
        for (int i = 0; i < S.nTargs; i++) {
          const SuiTarg *t = &S.targs[i];
          if (t->tipo != TARG_TITULO || (t->idx >> 4) != b) continue;
          int ti = t->idx & 0xF;
          if (ti < bl->nTitulos)
            desenharPosterCard(&bl->titulos[ti], t->r, S.animTarg[i], a);
          ponteiro_alvo(t->r.x, t->r.y, t->r.w, t->r.h, focarPonteiro, ativarPonteiro, i, 0);
        }
      } else if (bl->tipo == SENSE_B_COMPARAR) {
        gfx_vidro_painel(card, cr, 0.30f, a);
        if (bl->cabecalho[0]) {
          TxtLinha th = txt_linha_corta_bruta(TXT_ILHA_SECAO, bl->cabecalho, 110, 224, 252, 255, card.w - 56.0f);
          txt_desenhar_alpha(th, card.x + 24.0f, card.y + 18.0f, a);
        }
        int cols = bl->nTitulos > 3 ? 3 : bl->nTitulos;
        if (cols > 0) {
          float cw = (card.w - 48.0f - 16.0f * (float)(cols - 1)) / (float)cols;
          for (int c = 0; c < cols; c++) {
            const SenseTitulo *st = &bl->titulos[c];
            GfxRect crBox = { card.x + 24.0f + (float)c * (cw + 16.0f), card.y + 52.0f, cw, 146.0f };
            gfx_cor(crBox, normR(14.0f, crBox.h), 1.0f, 1.0f, 1.0f, 0.055f * a);
            TxtLinha ct = txt_linha_corta_bruta(TXT_ILHA_ITEM, st->titulo, 245, 247, 252, 255, cw - 28.0f);
            txt_desenhar_alpha(ct, crBox.x + 14.0f, crBox.y + 14.0f, a);
            char metaBuf[64];
            snprintf(metaBuf, sizeof metaBuf, "%s%s%s", st->ano, (st->ano[0] && st->nota[0]) ? " · " : "", st->nota);
            if (metaBuf[0]) {
              TxtLinha cm = txt_linha_corta_bruta(TXT_AJ_CHIP, metaBuf, 110, 224, 252, 255, cw - 28.0f);
              txt_desenhar_alpha(cm, crBox.x + 14.0f, crBox.y + 46.0f, a);
            }
            if (st->motivo[0]) {
              txt_bloco_bruto(TXT_ILHA_APOIO, st->motivo, 192, 204, 222,
                              crBox.x + 14.0f, crBox.y + 78.0f, cw - 28.0f, 24.0f, a, 2);
            }
          }
        }
        if (bl->corpo[0]) {
          TxtLinha cv = txt_linha_corta_bruta(TXT_ILHA_SUB, bl->corpo, 212, 220, 236, 255, card.w - 260.0f);
          txt_desenhar_alpha(cv, card.x + 24.0f, card.y + ch - 52.0f, a);
        }
      }

      curY += ch + 14.0f;
    }

    // Botoes Desfazer / Abrir / Comparar e chips de acompanhamento
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      if (t->tipo == TARG_DESFAZER) {
        desenharPillAcao(t, FT_SENSE_OV_DESFAZER, NULL, S.animTarg[i], a, 1);
        ponteiro_alvo(t->r.x, t->r.y, t->r.w, t->r.h, focarPonteiro, ativarPonteiro, i, 0);
      } else if (t->tipo == TARG_ACAO_NAV) {
        desenharPillAcao(t, FT_SENSE_OV_ABRIR, NULL, S.animTarg[i], a, 1);
        ponteiro_alvo(t->r.x, t->r.y, t->r.w, t->r.h, focarPonteiro, ativarPonteiro, i, 0);
      } else if (t->tipo == TARG_COMPARAR) {
        desenharPillAcao(t, FT_SENSE_OV_COMPARAR, NULL, S.animTarg[i], a, 1);
        ponteiro_alvo(t->r.x, t->r.y, t->r.w, t->r.h, focarPonteiro, ativarPonteiro, i, 0);
      } else if (t->tipo == TARG_SUG_RESP) {
        desenharPillAcao(t, NULL, t->frase, S.animTarg[i], a, 0);
        ponteiro_alvo(t->r.x, t->r.y, t->r.w, t->r.h, focarPonteiro, ativarPonteiro, i, 0);
      }
    }
  } else {
    // Chips iniciais de sugestao
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      if (t->tipo != TARG_SUG_IDLE) continue;
      desenharPillAcao(t, IDLE_SUGS[t->idx], NULL, S.animTarg[i], a, 0);
      ponteiro_alvo(t->r.x, t->r.y, t->r.w, t->r.h, focarPonteiro, ativarPonteiro, i, 0);
    }
  }

  gfx_sem_recorte();

  // Rodape com dica de controle
  {
    TxtLinha tr = txt_linha(TXT_ILHA_HORA, FT_SENSE_OV_DICA_RODAPE, 148, 160, 180, 255);
    txt_desenhar_alpha(tr, SUI_X + (SUI_W - tr.w) * 0.5f, SUI_Y + SUI_H - 42.0f, a);
  }
}

int senseui_pediu_central(void) {
  int v = S.pediuCentral;
  S.pediuCentral = 0;
  return v;
}

int senseui_pediu_titulo(char *imdbOut, size_t cap, int *catIdxOut) {
  if (!S.temPedTitulo) return 0;
  S.temPedTitulo = 0;
  if (imdbOut && cap) copiarTxtUi(imdbOut, cap, S.pedTituloImdb);
  if (catIdxOut) *catIdxOut = S.pedTituloCatIdx;
  S.pedTituloImdb[0] = 0;
  S.pedTituloCatIdx = -1;
  return 1;
}

int senseui_pediu_comparar(int *catIndices, int max) {
  int n = 0;
  if (!S.temPedComparar || !catIndices || max < 1) return 0;
  S.temPedComparar = 0;
  for (int i = 0; i < S.pedCompararN && i < max; i++)
    catIndices[n++] = S.pedCompararIdx[i];
  S.pedCompararN = 0;
  return n;
}

int senseui_pediu_tela(char *telaOut, size_t cap) {
  if (!S.pedTela[0]) return 0;
  if (telaOut && cap) copiarTxtUi(telaOut, cap, S.pedTela);
  S.pedTela[0] = 0;
  return 1;
}
