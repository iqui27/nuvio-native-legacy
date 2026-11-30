// NUVIO SENSE OVERLAY — Glass UI + Generative UI (Onda 2).
// Sem armazenamento por thread; zero logs de frase, título, perfil, URL ou token.
#include "senseui.h"
#include "senseacao.h"
#include "sensemix.h"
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
extern __attribute__((weak)) int perfil_infantil_ativo(void);
extern __attribute__((weak)) int seguro_perfil_ativo(void);
extern __attribute__((weak)) int farolsinal_recomendar(void);
extern __attribute__((weak)) int sensesofa_ativo(void);

#define SUI_W          1480.0f
#define SUI_H           920.0f
#define SUI_X          ((NV_TELA_W - SUI_W) * 0.5f)
#define SUI_Y          ((NV_TELA_H - SUI_H) * 0.5f)
#define SUI_PAD_X        42.0f
#define SUI_CONT_W     (SUI_W - SUI_PAD_X * 2.0f)
#define SUI_VIEW_Y     (SUI_Y + 184.0f)
#define SUI_VIEW_H      674.0f

#define SUI_TARG_MAX    32
#define SUI_IDLE_SUG_N   9

typedef enum {
  TARG_NENHUM = 0,
  TARG_INPUT,
  TARG_CENTRAL,
  TARG_LIMPAR,
  TARG_DESFAZER,
  TARG_ACAO_NAV,
  TARG_RETOMAR_ADDON,
  TARG_COMPARAR,
  TARG_TITULO,
  TARG_E5_CARD,
  TARG_E5_CONCLUIR,
  TARG_SOFA_PERFIL,
  TARG_SOFA_COMBINAR,
  TARG_SOFA_ENCERRAR,
  TARG_TV_APLICAR,
  TARG_TV_DESFAZER,
  TARG_MIX_TIPO,
  TARG_MIX_CARD,
  TARG_MIX_SORTEAR,
  TARG_MIX_FIXAR,
  TARG_MIX_DESFAZER,
  TARG_PAG_ANT,
  TARG_PAG_PROX,
  TARG_IDLE_PAG_ANT,
  TARG_IDLE_PAG_PROX,
  TARG_SUG_IDLE,
  TARG_SUG_RESP
} SuiTargTipo;

typedef struct {
  SuiTargTipo tipo;
  int         row;
  int         idx;
  GfxRect     r;
  char        frase[SENSE_FRASE_MAX];
  char        id[64];
} SuiTarg;

typedef struct {
  int           aberta;
  int           ouvindo;
  int           foco;
  int           pediuCentral;
  int           temPedTitulo;
  char          pedTituloImdb[64];
  int           pedTituloCatIdx;
  int           pedTituloEpT;
  int           pedTituloEpE;
  int           idlePag;
  int           idlePagTot;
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
  float         inputW;
  GfxRect       pagLabelRect;
  int           temPagLabel;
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
  FT_SENSE_OV_SUG5,
  FT_SENSE_SOFA_QUEM,
  FT_SENSE_FAMILIA_NOITE,
  FT_SENSE_CALIBRAR_GOSTO,
  FT_SENSE_MIX_TITULO
};

static const char *const MIX_CHIP_ROTS[SENSE_MIX_N] = {
  FT_SENSE_MIX_COMEDIA,
  FT_SENSE_MIX_ANOS_90,
  FT_SENSE_MIX_SERIES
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
  S.pedTituloEpT = 0;
  S.pedTituloEpE = 0;
  S.idlePag = 0;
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

void senseui_abrir_pedido(SensePedidoLocal pedido) {
  senseui_abrir(0);
  pararVozSeAtiva();
  S.frase[0] = 0;
  S.parcial[0] = 0;
  S.scrollY = 0.0f;
  S.scrollAlvo = 0.0f;
  S.ultimaGenFoco = 0;
  senseacao_pedir_local(pedido);
  S.est = senseacao_estado(&S.resp);
  construirTargets(0.0f);
  garantirFocoValido();
}

void senseui_fechar(void) {
  pararVozSeAtiva();
  if (senseacao_escolha5_ativo()) senseacao_escolha5_descartar();
  if (senseacao_sofa_ativo()) senseacao_sofa_descartar();
  if (senseacao_mix_ativo()) senseacao_mix_descartar();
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
static float medirTvLinhaAltura(int pos, float cardW) {
  char nome[64], res[64], val[128], just[160];
  int est = 0;
  float leftW = (cardW - 48.0f) * 0.56f;
  float jh = 22.0f;
  if (senseacao_tv_linha(pos, nome, sizeof nome, res, sizeof res, val, sizeof val, just, sizeof just, &est) && just[0]) {
    jh = txt_bloco_bruto(TXT_ILHA_APOIO, just, 178, 192, 214,
                         0.0f, 0.0f, leftW, 22.0f, 0.0f, 4);
  }
  float h = 42.0f + jh + 12.0f;
  return h < 64.0f ? 64.0f : h;
}

static int mixChipPosicoes(GfxRect rects[SENSE_MIX_N]) {
  float bx = SUI_X + SUI_PAD_X + 22.0f;
  float maxX = SUI_X + SUI_W - SUI_PAD_X - 22.0f;
  float maxChipW = SUI_CONT_W - 44.0f;
  float cx = bx;
  float cy = 0.0f;
  int row = 0;
  for (int m = 0; m < SENSE_MIX_N; m++) {
    const char *lblM = i18n(MIX_CHIP_ROTS[m]);
    float wm = (float)txt_largura(TXT_ILHA_SEG, lblM) + 42.0f;
    if (wm < 170.0f) wm = 170.0f;
    if (wm > maxChipW) wm = maxChipW;
    if (cx + wm > maxX && cx > bx + 1.0f) {
      cx = bx;
      cy += 52.0f;
      row++;
    }
    if (rects) rects[m] = (GfxRect){ cx, cy, wm, 44.0f };
    cx += wm + 12.0f;
  }
  return row + 1;
}

static float barBtnLargura(const char *chaveI18n, float pad, float minW, float maxW) {
  float w = (float)txt_largura(TXT_ILHA_SEG, i18n(chaveI18n)) + pad;
  if (w < minW) w = minW;
  if (w > maxW) w = maxW;
  return w;
}

static void addTargetId(SuiTargTipo tipo, int row, int idx, GfxRect r,
                        const char *frase, const char *id);

static void adicionarBarraPagAcao(float *curY, int *nextRow,
                                  int pagCur, int pagTot,
                                  SuiTargTipo leftExtraTipo, const char *leftExtraLbl,
                                  const char *leftExtraId, float leftExtraMin, float leftExtraMax,
                                  int nRight, const SuiTargTipo rTipo[2], const char *const rLbl[2],
                                  const char *const rId[2], const float rPad[2],
                                  const float rMin[2], const float rMax[2], float barH) {
  SuiTargTipo lTipo[2] = { TARG_NENHUM, TARG_NENHUM };
  int lIdx[2] = { 0, 0 };
  const char *lId[2] = { NULL, NULL };
  float lW[2] = { 0.0f, 0.0f };
  int nLeft = 0;
  float rW[2] = { 0.0f, 0.0f };
  float py = *curY + (barH >= 50.0f ? 6.0f : 4.0f);
  float leftEnd = SUI_X + SUI_PAD_X;
  float rightW = 0.0f;
  float rightStart = SUI_X + SUI_W - SUI_PAD_X;
  float pagW = 0.0f;
  int wrapRight = 0;
  int rowBar, rowRight;

  if (leftExtraTipo != TARG_NENHUM && leftExtraLbl) {
    lTipo[nLeft] = leftExtraTipo;
    lIdx[nLeft] = 0;
    lId[nLeft] = leftExtraId;
    lW[nLeft] = barBtnLargura(leftExtraLbl, 48.0f, leftExtraMin, leftExtraMax);
    nLeft++;
  } else if (pagTot > 1) {
    if (pagCur > 0) {
      lTipo[nLeft] = TARG_PAG_ANT;
      lIdx[nLeft] = 0;
      lId[nLeft] = "pag_ant";
      lW[nLeft] = barBtnLargura(FT_SENSE_PAG_ANTERIOR, 44.0f, 180.0f, 280.0f);
      nLeft++;
    }
    if (pagCur + 1 < pagTot) {
      lTipo[nLeft] = TARG_PAG_PROX;
      lIdx[nLeft] = 1;
      lId[nLeft] = "pag_prox";
      lW[nLeft] = barBtnLargura(FT_SENSE_PAG_SEGUINTE, 44.0f, 180.0f, 280.0f);
      nLeft++;
    }
  }

  for (int i = 0; i < nLeft; i++) {
    leftEnd += lW[i];
    if (i + 1 < nLeft) leftEnd += 14.0f;
  }
  for (int i = 0; i < nRight && i < 2; i++) {
    rW[i] = barBtnLargura(rLbl[i], rPad[i], rMin[i], rMax[i]);
    rightW += rW[i];
    if (i + 1 < nRight) rightW += 14.0f;
  }
  rightStart -= rightW;

  if (pagTot > 1) {
    char pagBuf[64];
    snprintf(pagBuf, sizeof pagBuf, i18n(FT_SENSE_PAG_CONTAGEM), pagCur + 1, pagTot);
    pagW = (float)txt_largura(TXT_ILHA_HORA, pagBuf);
    if (pagW > 260.0f) pagW = 260.0f;
  }

  if (nRight > 0) {
    float needGap = (pagTot > 1) ? (pagW + 32.0f) : 16.0f;
    if (nLeft > 0 && leftEnd + needGap > rightStart) wrapRight = 1;
    else if (nLeft == 0 && pagTot > 1 && (SUI_X + SUI_PAD_X + needGap > rightStart)) wrapRight = 1;
  }

  if (nLeft == 0 && nRight == 0 && pagTot <= 1) return;

  rowBar = (*nextRow)++;
  {
    float lx = SUI_X + SUI_PAD_X;
    for (int i = 0; i < nLeft; i++) {
      addTargetId(lTipo[i], rowBar, lIdx[i],
                  (GfxRect){ lx, py, lW[i], barH }, NULL, lId[i]);
      lx += lW[i] + 14.0f;
    }
  }

  if (pagTot > 1) {
    float minPx = (nLeft > 0) ? (leftEnd + 16.0f) : (SUI_X + SUI_PAD_X);
    float maxPx = (!wrapRight && nRight > 0) ? (rightStart - 16.0f) : (SUI_X + SUI_W - SUI_PAD_X);
    float avail = maxPx - minPx;
    if (avail >= 40.0f) {
      float pw = pagW < avail ? pagW : avail;
      float px = SUI_X + (SUI_W - pw) * 0.5f;
      if (px < minPx) px = minPx;
      if (px + pw > maxPx) px = maxPx - pw;
      S.pagLabelRect = (GfxRect){ px, py, pw, barH };
      S.temPagLabel = 1;
    }
  }

  if (nRight > 0) {
    float pyR = wrapRight ? (py + barH + 10.0f) : py;
    float rx = rightStart;
    rowRight = wrapRight ? (*nextRow)++ : rowBar;
    for (int i = 0; i < nRight && i < 2; i++) {
      addTargetId(rTipo[i], rowRight, 2 + i,
                  (GfxRect){ rx, pyR, rW[i], barH }, NULL, rId[i]);
      rx += rW[i] + 14.0f;
    }
    if (wrapRight) *curY += barH + 10.0f;
  }

  *curY += barH + (barH >= 50.0f ? 12.0f : 14.0f);
}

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
  if (bl->tipo == SENSE_B_ESCOLHA5) return 482.0f;
  if (bl->tipo == SENSE_B_SOFA) {
    int ns = senseacao_sofa_slot_n();
    int rows = (ns > 0) ? ((ns + 1) / 2) : 1;
    if (rows > 4) rows = 4;
    return 54.0f + (float)rows * 84.0f + (float)(rows - 1) * 12.0f + 18.0f;
  }
  if (bl->tipo == SENSE_B_TV) {
    int nLin = senseacao_tv_linha_n();
    int nProp = senseacao_tv_proposta_n();
    float h = 52.0f;
    for (int i = 0; i < nLin; i++) h += medirTvLinhaAltura(i, SUI_CONT_W) + 10.0f;
    if (nProp > 0) h += 38.0f + (float)nProp * 30.0f + 18.0f;
    else if (bl->corpo[0]) h += 42.0f;
    else h += 12.0f;
    return h;
  }
  if (bl->tipo == SENSE_B_MIX) {
    float h = 58.0f + (float)mixChipPosicoes(NULL) * 54.0f;
    if (bl->nTitulos > 0) h += 264.0f;
    else h += 46.0f;
    if (bl->corpo[0] && bl->nTitulos > 0) h += 36.0f;
    return h;
  }
  return 0.0f;
}

static void addTargetId(SuiTargTipo tipo, int row, int idx, GfxRect r,
                        const char *frase, const char *id) {
  if (S.nTargs >= SUI_TARG_MAX) return;
  SuiTarg *t = &S.targs[S.nTargs++];
  memset(t, 0, sizeof *t);
  t->tipo = tipo;
  t->row = row;
  t->idx = idx;
  t->r = r;
  if (frase) copiarTxtUi(t->frase, sizeof t->frase, frase);
  if (id) copiarTxtUi(t->id, sizeof t->id, id);
}

static void addTarget(SuiTargTipo tipo, int row, int idx, GfxRect r, const char *frase) {
  addTargetId(tipo, row, idx, r, frase, NULL);
}

static void construirTargets(float dt) {
  int prevCount = S.nTargs;
  SuiTargTipo oldFocusedTipo = (S.foco >= 0 && S.foco < prevCount) ? S.targs[S.foco].tipo : TARG_NENHUM;
  int oldFocusedIdx = (S.foco >= 0 && S.foco < prevCount) ? S.targs[S.foco].idx : 0;
  char oldFocusedId[64];
  if (S.foco >= 0 && S.foco < prevCount) copiarTxtUi(oldFocusedId, sizeof oldFocusedId, S.targs[S.foco].id);
  else oldFocusedId[0] = 0;

  S.nTargs = 0;
  S.temPagLabel = 0;

  // Linha 0: cabecalho + barra de pedido
  {
    float wCentral = barBtnLargura(FT_SENSE_OV_CENTRAL, 48.0f, 210.0f, 280.0f);
    const char *lblIn = i18n(S.frase[0] ? FT_SENSE_OV_ENVIAR : FT_SENSE_OV_FALAR);
    float wIn = (float)txt_largura(TXT_ILHA_SEG, lblIn) + 48.0f;
    float xLimpar = SUI_X + SUI_W - SUI_PAD_X;

    if (wIn < 174.0f) wIn = 174.0f;
    if (wIn > 260.0f) wIn = 260.0f;
    S.inputW = wIn;

    if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
      float wLimpar = barBtnLargura(FT_SENSE_OV_LIMPAR, 44.0f, 150.0f, 220.0f);
      xLimpar -= wLimpar;
      addTarget(TARG_LIMPAR, 0, 0, (GfxRect){ xLimpar, SUI_Y + 30.0f, wLimpar, 44.0f }, NULL);
      xLimpar -= 12.0f;
    }

    addTarget(TARG_CENTRAL, 0, 0, (GfxRect){ xLimpar - wCentral, SUI_Y + 30.0f, wCentral, 44.0f }, NULL);
    addTarget(TARG_INPUT, 0, 1,
              (GfxRect){ SUI_X + SUI_W - SUI_PAD_X - wIn - 12.0f, SUI_Y + 106.0f, wIn, 52.0f }, NULL);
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
        } else if (bl->acaoTipo == SENSE_AC_RETOMAR_ADDON && !bl->acaoExecutada) {
          addTargetId(TARG_RETOMAR_ADDON, nextRow++, b,
                      (GfxRect){ SUI_X + SUI_W - SUI_PAD_X - 208.0f, curY + 24.0f, 180.0f, 54.0f },
                      NULL, bl->acaoChave);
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
      } else if (bl->tipo == SENSE_B_ESCOLHA5 && bl->nTitulos > 0) {
        int show = bl->nTitulos > 6 ? 6 : bl->nTitulos;
        float gapX = 20.0f, gapY = 16.0f;
        float cw = (SUI_CONT_W - 44.0f - gapX * 2.0f) / 3.0f;
        float cellH = 196.0f;
        float bx = SUI_X + SUI_PAD_X + 22.0f;
        int rowBase = nextRow;
        for (int i = 0; i < show; i++) {
          int col = i % 3;
          int rowOff = i / 3;
          addTargetId(TARG_E5_CARD, rowBase + rowOff, (b << 4) | i,
                      (GfxRect){ bx + (float)col * (cw + gapX),
                                 curY + 56.0f + (float)rowOff * (cellH + gapY),
                                 cw, cellH },
                      bl->titulos[i].tipo, bl->titulos[i].imdb);
        }
        nextRow += (show + 2) / 3;
      } else if (bl->tipo == SENSE_B_SOFA) {
        int ns = senseacao_sofa_slot_n();
        float gapX = 18.0f, gapY = 12.0f;
        float cw = (SUI_CONT_W - 44.0f - gapX) * 0.5f;
        float cellH = 84.0f;
        float bx = SUI_X + SUI_PAD_X + 22.0f;
        int rowBase = nextRow;
        for (int i = 0; i < ns && i < 8; i++) {
          int idxSlot = 0, estSlot = 0, selSlot = 0;
          char nomeSlot[64];
          if (!senseacao_sofa_slot(i, &idxSlot, nomeSlot, sizeof nomeSlot, &estSlot, &selSlot))
            continue;
          int col = i % 2;
          int rowOff = i / 2;
          addTargetId(TARG_SOFA_PERFIL, rowBase + rowOff, idxSlot,
                      (GfxRect){ bx + (float)col * (cw + gapX),
                                 curY + 54.0f + (float)rowOff * (cellH + gapY),
                                 cw, cellH },
                      nomeSlot, NULL);
        }
        nextRow += (ns > 0 ? (ns + 1) / 2 : 1);
      } else if (bl->tipo == SENSE_B_MIX) {
        GfxRect mixChips[SENSE_MIX_N];
        int mixRows = mixChipPosicoes(mixChips);
        int rowBaseChips = nextRow;
        int maxChipRowOff = 0;
        for (int m = 0; m < SENSE_MIX_N; m++) {
          const char *lblM = i18n(MIX_CHIP_ROTS[m]);
          int rOff = (int)(mixChips[m].y / 52.0f + 0.5f);
          if (rOff > maxChipRowOff) maxChipRowOff = rOff;
          mixChips[m].y += curY + 52.0f;
          addTargetId(TARG_MIX_TIPO, rowBaseChips + rOff, (b << 4) | m,
                      mixChips[m], lblM, MIX_CHIP_ROTS[m]);
        }
        nextRow += maxChipRowOff + 1;
        if (bl->nTitulos > 0) {
          int show = bl->nTitulos > 6 ? 6 : bl->nTitulos;
          float gap = 18.0f;
          float cw = (SUI_CONT_W - 44.0f - gap * 5.0f) / 6.0f;
          float bx = SUI_X + SUI_PAD_X + 22.0f;
          float cardTopY = curY + 54.0f + (float)mixRows * 54.0f;
          int rowTit = nextRow++;
          for (int i = 0; i < show; i++) {
            addTargetId(TARG_MIX_CARD, rowTit, (b << 4) | i,
                        (GfxRect){ bx + (float)i * (cw + gap), cardTopY, cw, 248.0f },
                        bl->titulos[i].tipo, bl->titulos[i].imdb);
          }
        }
      }
      curY += ch + 14.0f;
    }

    if (senseacao_escolha5_ativo()) {
      const SuiTargTipo rT[2] = { TARG_E5_CONCLUIR, TARG_NENHUM };
      const char *const rL[2] = { FT_SENSE_ESCOLHA5_CONCLUIR, NULL };
      const char *const rI[2] = { "e5_concluir", NULL };
      const float rP[2] = { 56.0f, 0.0f };
      const float rMn[2] = { 200.0f, 0.0f };
      const float rMx[2] = { 420.0f, 0.0f };
      adicionarBarraPagAcao(&curY, &nextRow,
                            senseacao_pagina_atual(), senseacao_pagina_total(),
                            TARG_NENHUM, NULL, NULL, 0.0f, 0.0f,
                            1, rT, rL, rI, rP, rMn, rMx, 52.0f);
    } else if (senseacao_sofa_ativo()) {
      int ativo = (sensesofa_ativo && sensesofa_ativo());
      const SuiTargTipo rT[2] = { TARG_SOFA_COMBINAR, TARG_NENHUM };
      const char *const rL[2] = { FT_SENSE_SOFA_COMBINAR, NULL };
      const char *const rI[2] = { "sofa_combinar", NULL };
      const float rP[2] = { 56.0f, 0.0f };
      const float rMn[2] = { 210.0f, 0.0f };
      const float rMx[2] = { 420.0f, 0.0f };
      adicionarBarraPagAcao(&curY, &nextRow, 0, 1,
                            ativo ? TARG_SOFA_ENCERRAR : TARG_NENHUM,
                            ativo ? FT_SENSE_SOFA_ENCERRAR : NULL,
                            "sofa_encerrar", 210.0f, 380.0f,
                            1, rT, rL, rI, rP, rMn, rMx, 52.0f);
    } else if (senseacao_tv_ativo()) {
      int nProp = senseacao_tv_proposta_n();
      int aplicado = senseacao_tv_aplicado();
      const SuiTargTipo rT[2] = { aplicado ? TARG_TV_DESFAZER : TARG_TV_APLICAR, TARG_NENHUM };
      const char *const rL[2] = { aplicado ? FT_SENSE_TV_DESFAZER_TUDO : FT_SENSE_TV_APLICAR, NULL };
      const char *const rI[2] = { aplicado ? "tv_desfazer" : "tv_aplicar", NULL };
      const float rP[2] = { 56.0f, 0.0f };
      const float rMn[2] = { 220.0f, 0.0f };
      const float rMx[2] = { 420.0f, 0.0f };
      adicionarBarraPagAcao(&curY, &nextRow,
                            senseacao_pagina_atual(), senseacao_pagina_total(),
                            TARG_NENHUM, NULL, NULL, 0.0f, 0.0f,
                            nProp > 0 ? 1 : 0, rT, rL, rI, rP, rMn, rMx, 52.0f);
    } else if (senseacao_mix_ativo()) {
      int temTit = (S.resp.nBlocos > 0 && S.resp.blocos[0].nTitulos > 0);
      int fixado = senseacao_mix_fixado();
      const SuiTargTipo rT[2] = { TARG_MIX_SORTEAR, fixado ? TARG_MIX_DESFAZER : TARG_MIX_FIXAR };
      const char *const rL[2] = { FT_SENSE_MIX_SORTEAR_OUTRO, fixado ? FT_SENSE_OV_DESFAZER : FT_SENSE_MIX_FIXAR_HOME };
      const char *const rI[2] = { "mix_sortear", fixado ? "mix_desfazer" : "mix_fixar" };
      const float rP[2] = { 52.0f, 52.0f };
      const float rMn[2] = { 190.0f, 190.0f };
      const float rMx[2] = { 320.0f, 320.0f };
      adicionarBarraPagAcao(&curY, &nextRow,
                            senseacao_pagina_atual(), senseacao_pagina_total(),
                            TARG_NENHUM, NULL, NULL, 0.0f, 0.0f,
                            temTit ? 2 : 0, rT, rL, rI, rP, rMn, rMx, 52.0f);
    } else {
      adicionarBarraPagAcao(&curY, &nextRow,
                            senseacao_pagina_atual(), senseacao_pagina_total(),
                            TARG_NENHUM, NULL, NULL, 0.0f, 0.0f,
                            0, NULL, NULL, NULL, NULL, NULL, NULL, 48.0f);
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
    // Chips iniciais de sugestao paginados em no maximo 2 linhas por pagina
    struct { int idx; int pag; int row; GfxRect r; const char *lbl; } chips[SUI_IDLE_SUG_N];
    int nChips = 0, pag = 0, rLocal = 0, maxRowPg = 0;
    float cx = SUI_X + SUI_PAD_X;
    float baseY = SUI_VIEW_Y + 56.0f;
    int podeCal = !(perfil_infantil_ativo && perfil_infantil_ativo()) &&
                  !(seguro_perfil_ativo && seguro_perfil_ativo()) &&
                  !(farolsinal_recomendar && !farolsinal_recomendar());
    for (int i = 0; i < SUI_IDLE_SUG_N; i++) {
      if (!strcmp(IDLE_SUGS[i], FT_SENSE_CALIBRAR_GOSTO) && !podeCal) continue;
      const char *lbl = i18n(IDLE_SUGS[i]);
      float w = (float)txt_largura(TXT_ILHA_SEG, lbl) + 48.0f;
      if (w < 200.0f) w = 200.0f;
      if (w > SUI_CONT_W) w = SUI_CONT_W;
      if (cx + w > SUI_X + SUI_W - SUI_PAD_X && cx > SUI_X + SUI_PAD_X + 1.0f) {
        cx = SUI_X + SUI_PAD_X;
        rLocal++;
        if (rLocal >= 2) {
          pag++;
          rLocal = 0;
        }
      }
      chips[nChips].idx = i;
      chips[nChips].pag = pag;
      chips[nChips].row = rLocal;
      chips[nChips].lbl = lbl;
      chips[nChips].r = (GfxRect){ cx, baseY + (float)rLocal * 64.0f, w, 50.0f };
      nChips++;
      cx += w + 16.0f;
    }
    S.idlePagTot = pag + 1;
    if (S.idlePag < 0) S.idlePag = 0;
    if (S.idlePag >= S.idlePagTot) S.idlePag = S.idlePagTot - 1;
    for (int k = 0; k < nChips; k++) {
      if (chips[k].pag != S.idlePag) continue;
      if (chips[k].row > maxRowPg) maxRowPg = chips[k].row;
      addTarget(TARG_SUG_IDLE, 1 + chips[k].row, chips[k].idx, chips[k].r, chips[k].lbl);
    }
    if (S.idlePagTot > 1) {
      float py = baseY + (float)(maxRowPg + 1) * 64.0f + 8.0f;
      int rowP = 2 + maxRowPg;
      if (S.idlePag > 0) {
        float wAnt = (float)txt_largura(TXT_ILHA_SEG, i18n(FT_SENSE_PAG_ANTERIOR)) + 44.0f;
        if (wAnt < 180.0f) wAnt = 180.0f;
        addTargetId(TARG_IDLE_PAG_ANT, rowP, 0,
                    (GfxRect){ SUI_X + SUI_PAD_X, py, wAnt, 46.0f }, NULL, "idle_pag_ant");
      }
      if (S.idlePag + 1 < S.idlePagTot) {
        float wProx = (float)txt_largura(TXT_ILHA_SEG, i18n(FT_SENSE_PAG_SEGUINTE)) + 44.0f;
        if (wProx < 180.0f) wProx = 180.0f;
        addTargetId(TARG_IDLE_PAG_PROX, rowP, 1,
                    (GfxRect){ SUI_X + SUI_W - SUI_PAD_X - wProx, py, wProx, 46.0f }, NULL, "idle_pag_prox");
      }
    }
  }

  // Preserva foco semantico entre quadros
  if (S.est == SENSE_EST_PRONTO && S.resp.geracao != 0 && S.resp.geracao != S.ultimaGenFoco) {
    S.ultimaGenFoco = S.resp.geracao;
    int picked = -1;
    if (senseacao_escolha5_ativo()) {
      SuiTargTipo alvoT = senseacao_escolha5_contagem() == 5 ? TARG_E5_CONCLUIR : TARG_E5_CARD;
      for (int i = 0; i < S.nTargs; i++) {
        if (S.targs[i].tipo == alvoT) { picked = i; break; }
      }
    } else if (senseacao_sofa_ativo()) {
      SuiTargTipo alvoT = senseacao_sofa_contagem() >= 2 ? TARG_SOFA_COMBINAR : TARG_SOFA_PERFIL;
      for (int i = 0; i < S.nTargs; i++) {
        if (S.targs[i].tipo == alvoT) { picked = i; break; }
      }
    } else if (senseacao_tv_ativo()) {
      SuiTargTipo alvoT = senseacao_tv_aplicado() ? TARG_TV_DESFAZER : TARG_TV_APLICAR;
      for (int i = 0; i < S.nTargs; i++) {
        if (S.targs[i].tipo == alvoT) { picked = i; break; }
      }
    } else if (senseacao_mix_ativo()) {
      for (int i = 0; i < S.nTargs; i++) {
        if (S.targs[i].tipo == TARG_MIX_CARD) { picked = i; break; }
      }
      if (picked < 0) {
        for (int i = 0; i < S.nTargs; i++) {
          if (S.targs[i].tipo == TARG_MIX_TIPO) { picked = i; break; }
        }
      }
    }
    if (picked < 0) {
      for (int i = 0; i < S.nTargs; i++) {
        if (S.targs[i].tipo == TARG_DESFAZER || S.targs[i].tipo == TARG_RETOMAR_ADDON ||
            S.targs[i].tipo == TARG_ACAO_NAV || S.targs[i].tipo == TARG_TITULO ||
            S.targs[i].tipo == TARG_COMPARAR) {
          picked = i;
          break;
        }
      }
    }
    if (picked < 0) {
      for (int i = 0; i < S.nTargs; i++) {
        if (S.targs[i].tipo == TARG_PAG_PROX || S.targs[i].tipo == TARG_PAG_ANT) {
          picked = i;
          break;
        }
      }
    }
    if (picked < 0) {
      for (int i = 0; i < S.nTargs; i++)
        if (S.targs[i].tipo == TARG_SUG_RESP) { picked = i; break; }
    }
    if (picked >= 0) S.foco = picked;
  } else if (oldFocusedTipo != TARG_NENHUM) {
    int achou = -1;
    if (oldFocusedId[0]) {
      for (int i = 0; i < S.nTargs; i++) {
        if (S.targs[i].tipo == oldFocusedTipo && !strcmp(S.targs[i].id, oldFocusedId)) {
          achou = i;
          break;
        }
      }
    }
    if (achou < 0) {
      for (int i = 0; i < S.nTargs; i++) {
        if (S.targs[i].tipo == oldFocusedTipo && S.targs[i].idx == oldFocusedIdx) {
          achou = i;
          break;
        }
      }
    }
    if (achou >= 0) S.foco = achou;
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
  if (t->tipo == TARG_RETOMAR_ADDON) {
    if (t->id[0] && senseacao_retomar_addon(t->id)) {
      S.est = senseacao_estado(&S.resp);
      S.ultimaGenFoco = S.resp.geracao;
      construirTargets(0.0f);
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_PAG_ANT || t->tipo == TARG_PAG_PROX) {
    int dir = (t->tipo == TARG_PAG_PROX) ? 1 : -1;
    if (senseacao_pagina_mover(dir)) {
      S.est = senseacao_estado(&S.resp);
      S.scrollY = 0.0f;
      S.scrollAlvo = 0.0f;
      S.ultimaGenFoco = S.resp.geracao;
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
  if (t->tipo == TARG_E5_CARD) {
    int antes = senseacao_escolha5_contagem();
    char savedId[64];
    copiarTxtUi(savedId, sizeof savedId, t->id);
    if (senseacao_escolha5_alternar(t->frase, savedId)) {
      int depois = senseacao_escolha5_contagem();
      S.est = senseacao_estado(&S.resp);
      S.ultimaGenFoco = S.resp.geracao;
      construirTargets(0.0f);
      if (antes < 5 && depois == 5) {
        for (int i = 0; i < S.nTargs; i++) {
          if (S.targs[i].tipo == TARG_E5_CONCLUIR) { S.foco = i; break; }
        }
      } else {
        for (int i = 0; i < S.nTargs; i++) {
          if (S.targs[i].tipo == TARG_E5_CARD && !strcmp(S.targs[i].id, savedId)) {
            S.foco = i;
            break;
          }
        }
      }
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_E5_CONCLUIR) {
    if (senseacao_escolha5_contagem() == 5 && senseacao_escolha5_concluir()) {
      S.est = senseacao_estado(&S.resp);
      S.scrollY = 0.0f;
      S.scrollAlvo = 0.0f;
      S.ultimaGenFoco = 0;
      construirTargets(0.0f);
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_SOFA_PERFIL) {
    int antes = senseacao_sofa_contagem();
    int indice = t->idx;
    if (senseacao_sofa_alternar(indice)) {
      int depois = senseacao_sofa_contagem();
      S.est = senseacao_estado(&S.resp);
      S.ultimaGenFoco = S.resp.geracao;
      construirTargets(0.0f);
      if (antes < 2 && depois >= 2) {
        for (int i = 0; i < S.nTargs; i++)
          if (S.targs[i].tipo == TARG_SOFA_COMBINAR) { S.foco = i; break; }
      } else {
        for (int i = 0; i < S.nTargs; i++)
          if (S.targs[i].tipo == TARG_SOFA_PERFIL && S.targs[i].idx == indice) { S.foco = i; break; }
      }
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_SOFA_COMBINAR) {
    if (senseacao_sofa_contagem() >= 2 && senseacao_sofa_combinar()) {
      S.est = senseacao_estado(&S.resp);
      S.scrollY = 0.0f;
      S.scrollAlvo = 0.0f;
      S.ultimaGenFoco = 0;
      construirTargets(0.0f);
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_SOFA_ENCERRAR) {
    if (senseacao_sofa_encerrar()) {
      S.est = senseacao_estado(&S.resp);
      S.scrollY = 0.0f;
      S.scrollAlvo = 0.0f;
      S.ultimaGenFoco = 0;
      construirTargets(0.0f);
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_TV_APLICAR) {
    senseacao_tv_aplicar();
    S.est = senseacao_estado(&S.resp);
    S.ultimaGenFoco = 0;
    construirTargets(0.0f);
    garantirFocoValido();
    return;
  }
  if (t->tipo == TARG_TV_DESFAZER) {
    senseacao_tv_desfazer_tudo();
    S.est = senseacao_estado(&S.resp);
    S.ultimaGenFoco = 0;
    construirTargets(0.0f);
    garantirFocoValido();
    return;
  }
  if (t->tipo == TARG_MIX_TIPO) {
    int m = t->idx & 0xF;
    if (senseacao_mix_trocar_tipo(m)) {
      S.est = senseacao_estado(&S.resp);
      S.scrollY = 0.0f;
      S.scrollAlvo = 0.0f;
      S.ultimaGenFoco = S.resp.geracao;
      construirTargets(0.0f);
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_MIX_CARD) {
    int b = t->idx >> 4;
    int ti = t->idx & 0xF;
    int catIdx = -1, epT = 0, epE = 0;
    if (b >= 0 && b < S.resp.nBlocos && ti >= 0 && ti < S.resp.blocos[b].nTitulos) {
      const SenseTitulo *st = &S.resp.blocos[b].titulos[ti];
      if (senseacao_mix_revalidar_titulo(ti, &catIdx, &epT, &epE)) {
        copiarTxtUi(S.pedTituloImdb, sizeof S.pedTituloImdb, st->imdb);
        S.pedTituloCatIdx = catIdx;
        S.pedTituloEpT = epT;
        S.pedTituloEpE = epE;
        S.temPedTitulo = 1;
        senseui_fechar();
      } else {
        S.est = senseacao_estado(&S.resp);
        S.ultimaGenFoco = S.resp.geracao;
        construirTargets(0.0f);
        garantirFocoValido();
      }
    }
    return;
  }
  if (t->tipo == TARG_MIX_SORTEAR) {
    if (senseacao_mix_sortear_outro()) {
      S.est = senseacao_estado(&S.resp);
      S.scrollY = 0.0f;
      S.scrollAlvo = 0.0f;
      S.ultimaGenFoco = S.resp.geracao;
      construirTargets(0.0f);
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_MIX_FIXAR) {
    senseacao_mix_fixar_home();
    S.est = senseacao_estado(&S.resp);
    S.ultimaGenFoco = S.resp.geracao;
    construirTargets(0.0f);
    garantirFocoValido();
    return;
  }
  if (t->tipo == TARG_MIX_DESFAZER) {
    senseacao_mix_desfazer_fixar();
    S.est = senseacao_estado(&S.resp);
    S.ultimaGenFoco = S.resp.geracao;
    construirTargets(0.0f);
    garantirFocoValido();
    return;
  }
  if (t->tipo == TARG_IDLE_PAG_ANT || t->tipo == TARG_IDLE_PAG_PROX) {
    int dir = (t->tipo == TARG_IDLE_PAG_PROX) ? 1 : -1;
    S.idlePag += dir;
    construirTargets(0.0f);
    for (int i = 0; i < S.nTargs; i++) {
      if (S.targs[i].tipo == TARG_SUG_IDLE) { S.foco = i; break; }
    }
    garantirFocoValido();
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
  if (t->tipo == TARG_SUG_IDLE) {
    if (t->idx >= 0 && t->idx < SUI_IDLE_SUG_N) {
      const char *k = IDLE_SUGS[t->idx];
      if (!strcmp(k, FT_SENSE_SOFA_QUEM)) {
        senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_SOFA });
        return;
      }
      if (!strcmp(k, FT_SENSE_FAMILIA_NOITE)) {
        senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_FAMILIA, .arg = 1 });
        return;
      }
      if (!strcmp(k, FT_SENSE_CALIBRAR_GOSTO)) {
        senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_ESCOLHA5 });
        return;
      }
      if (!strcmp(k, FT_SENSE_MIX_TITULO)) {
        senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_MIX, .arg = 0 });
        return;
      }
    }
    if (t->frase[0]) submeterFrase(t->frase);
    return;
  }
  if (t->tipo == TARG_SUG_RESP) {
    if (t->frase[0]) submeterFrase(t->frase);
    return;
  }
}

static void registrarAlvoRecorte(int idx, GfxRect r) {
  float vx0 = SUI_X + SUI_PAD_X;
  float vx1 = SUI_X + SUI_W - SUI_PAD_X;
  float vy0 = SUI_VIEW_Y;
  float vy1 = SUI_VIEW_Y + SUI_VIEW_H;
  float x0 = r.x < vx0 ? vx0 : r.x;
  float y0 = r.y < vy0 ? vy0 : r.y;
  float x1 = r.x + r.w > vx1 ? vx1 : r.x + r.w;
  float y1 = r.y + r.h > vy1 ? vy1 : r.y + r.h;
  if (x1 <= x0 || y1 <= y0) return;
  ponteiro_alvo(x0, y0, x1 - x0, y1 - y0, focarPonteiro, ativarPonteiro, idx, 0);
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
    if (S.targs[best].row == 0)
      S.scrollAlvo = 0.0f;
    else if (tyBot > SUI_VIEW_Y + SUI_VIEW_H - 12.0f)
      S.scrollAlvo += tyBot - (SUI_VIEW_Y + SUI_VIEW_H - 18.0f);
    else if (tyTop < SUI_VIEW_Y + 48.0f)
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

static const char *rotuloAcao(const SenseBloco *bl) {
  if (bl->acaoBloqueada) return FT_SENSE_OV_BLOQUEADO;
  if (bl->acaoDesfeita) return FT_SENSE_OV_DESFEITO;
  if (bl->acaoExecutada) return FT_SENSE_OV_CONCLUIDO;
  if (bl->acaoTipo == SENSE_AC_RETOMAR_ADDON) return FT_ADDON_DE_LADO;
  if (bl->acaoTipo == SENSE_AC_AVALIAR_TV) return "Esperando";
  return "Falhou";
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
    else {
      cr = 0.14f; cg = 0.84f; cb = 0.56f;
      for (int i = 0; i < S.resp.nBlocos; i++) {
        const SenseBloco *bl = &S.resp.blocos[i];
        if (bl->acaoExecutada) continue;
        if (bl->tipo == SENSE_B_MIX) txt = bl->corpo[0] ? bl->corpo : "Esperando";
        else if (bl->acaoTipo != SENSE_AC_NENHUMA || bl->acaoBloqueada || bl->acaoDesfeita)
          txt = rotuloAcao(bl);
        else continue;
        cr = 0.96f; cg = 0.62f; cb = 0.14f;
        break;
      }
    }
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
  float maxW = t->r.w - 24.0f;
  int tinta = gfx_vidro_tinta(foco);
  if (maxW < 16.0f) maxW = 16.0f;
  TxtLinha tl = chaveI18n
    ? txt_linha_corta(TXT_ILHA_SEG, chaveI18n, tinta, tinta, tinta, 255, maxW)
    : txt_linha_corta_bruta(TXT_ILHA_SEG, bruta ? bruta : "", tinta, tinta, tinta, 255, maxW);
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
    float textMaxW = bar.w - 110.0f - (S.inputW > 174.0f ? S.inputW : 174.0f);
    if (visTexto) {
      TxtLinha tv = txt_linha_corta_bruta(TXT_BODY, visTexto, 245, 247, 252, 255, textMaxW);
      txt_desenhar_alpha(tv, bar.x + 86.0f, bar.y + (bar.h - tv.h) * 0.5f, a);
    } else {
      const char *ph = S.ouvindo ? FT_SENSE_OV_OUVINDO : FT_SENSE_OV_PRONTO;
      TxtLinha tp = txt_linha_corta(TXT_BODY, ph, 155, 168, 188, 255, textMaxW);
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
        int esperarManual = (bl->acaoTipo == SENSE_AC_RETOMAR_ADDON && !bl->acaoExecutada);
        int pendente = esperarManual || (bl->acaoTipo == SENSE_AC_AVALIAR_TV && !bl->acaoExecutada);
        int falhou = !bl->acaoExecutada && !pendente && !bl->acaoDesfeita;
        int alerta = bl->acaoBloqueada || falhou;
        int aviso = bl->acaoDesfeita || pendente;
        float srC = alerta ? 0.95f : (aviso ? 0.96f : 0.14f);
        float sgC = alerta ? 0.28f : (aviso ? 0.64f : 0.84f);
        float sbC = alerta ? 0.42f : (aviso ? 0.14f : 0.58f);
        const char *badgeKey = rotuloAcao(bl);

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
          registrarAlvoRecorte(i, t->r);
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
      } else if (bl->tipo == SENSE_B_ESCOLHA5) {
        char cntBuf[64];
        int selCnt = senseacao_escolha5_contagem();
        gfx_vidro_painel(card, cr, 0.28f, a);
        if (bl->cabecalho[0]) {
          TxtLinha th = txt_linha_corta_bruta(TXT_ILHA_SECAO, bl->cabecalho, 228, 236, 250, 255, card.w - 220.0f);
          txt_desenhar_alpha(th, card.x + 22.0f, card.y + 15.0f, a);
        }
        snprintf(cntBuf, sizeof cntBuf, i18n(FT_SENSE_ESCOLHA5_CONTAGEM), selCnt);
        {
          TxtLinha tc = txt_linha_corta_bruta(TXT_AJ_CHIP, cntBuf, 235, 245, 255, 255, 160.0f);
          GfxRect prCnt = { card.x + card.w - 22.0f - (tc.w + 26.0f), card.y + 12.0f, tc.w + 26.0f, 30.0f };
          gfx_cor(prCnt, 0.5f, selCnt == 5 ? 0.14f : 0.22f, selCnt == 5 ? 0.84f : 0.78f,
                  selCnt == 5 ? 0.58f : 0.96f, 0.24f * a);
          gfx_anel(prCnt, 0.5f, 1.5f, selCnt == 5 ? 0.14f : 0.28f,
                   selCnt == 5 ? 0.86f : 0.84f, selCnt == 5 ? 0.62f : 0.98f, 0.72f * a);
          txt_desenhar_alpha(tc, prCnt.x + 13.0f, prCnt.y + (prCnt.h - tc.h) * 0.5f, a);
        }
        for (int i = 0; i < S.nTargs; i++) {
          const SuiTarg *t = &S.targs[i];
          if (t->tipo != TARG_E5_CARD || (t->idx >> 4) != b) continue;
          int ti = t->idx & 0xF;
          if (ti < bl->nTitulos) {
            const SenseTitulo *st = &bl->titulos[ti];
            int sel = senseacao_escolha5_selecionado(st->tipo, st->imdb);
            float f = S.animTarg[i];
            float rC = normR(16.0f, t->r.h);
            GfxRect post = { t->r.x + 12.0f, t->r.y + 14.0f, 108.0f, 168.0f };
            GLuint tex = st->poster[0] ? tex_obter_larg(st->poster, post.w) : 0;
            gfx_vidro_painel(t->r, rC, sel ? 0.44f : 0.30f, a);
            if (f > 0.01f) gfx_vidro_cartao(t->r, rC, f, a);
            if (sel) gfx_anel(t->r, rC, 2.0f, 0.16f, 0.86f, 0.98f, 0.92f * a);
            if (tex) {
              gfx_rect(post, tex, GFX_CARD, f, 0.0f, 0.0f, normR(10.0f, post.h), 1.0f, 1, 1, a);
            } else {
              gfx_cor(post, normR(10.0f, post.h), 0.14f, 0.17f, 0.25f, 0.92f * a);
            }
            {
              float tx = post.x + post.w + 16.0f;
              float tw = t->r.w - (tx - t->r.x) - 16.0f;
              TxtLinha tt = txt_linha_corta_bruta(TXT_ILHA_ITEM, st->titulo, 245, 247, 252, 255, tw);
              txt_desenhar_alpha(tt, tx, t->r.y + 20.0f, a);
              if (st->motivo[0] || st->ano[0]) {
                const char *sub = st->motivo[0] ? st->motivo : st->ano;
                txt_bloco_bruto(TXT_ILHA_APOIO, sub, 174, 188, 212,
                                tx, t->r.y + 54.0f, tw, 24.0f, a, 2);
              }
              if (sel) {
                TxtLinha ts = txt_linha(TXT_AJ_CHIP, FT_SENSE_SELECIONADO, 245, 250, 255, 255);
                GfxRect sbRect = { tx, t->r.y + t->r.h - 46.0f, ts.w + 24.0f, 28.0f };
                gfx_cor(sbRect, 0.5f, 0.14f, 0.78f, 0.96f, 0.32f * a);
                gfx_anel(sbRect, 0.5f, 1.5f, 0.22f, 0.88f, 0.98f, 0.88f * a);
                txt_desenhar_alpha(ts, sbRect.x + 12.0f, sbRect.y + (sbRect.h - ts.h) * 0.5f, a);
              }
            }
          }
          registrarAlvoRecorte(i, t->r);
        }
      } else if (bl->tipo == SENSE_B_SOFA) {
        int ns = senseacao_sofa_slot_n();
        int selCnt = senseacao_sofa_contagem();
        gfx_vidro_painel(card, cr, 0.28f, a);
        if (bl->cabecalho[0]) {
          TxtLinha th = txt_linha_corta_bruta(TXT_ILHA_SECAO, bl->cabecalho, 228, 236, 250, 255, card.w - 300.0f);
          txt_desenhar_alpha(th, card.x + 22.0f, card.y + 15.0f, a);
        }
        {
          const char *subHdr = selCnt >= 2 ? i18n(FT_SENSE_SOFA_COMBINAR) : i18n(FT_SENSE_SOFA_MINIMO);
          TxtLinha tc = txt_linha_corta_bruta(TXT_AJ_CHIP, subHdr, 235, 245, 255, 255, 280.0f);
          txt_desenhar_alpha(tc, card.x + card.w - 22.0f - tc.w, card.y + 16.0f, a * 0.85f);
        }
        int sIdx = 0;
        for (int i = 0; i < S.nTargs && sIdx < ns; i++) {
          const SuiTarg *t = &S.targs[i];
          if (t->tipo != TARG_SOFA_PERFIL) continue;
          int idxSlot = 0, estSlot = 0, selSlot = 0;
          char nomeSlot[64];
          if (!senseacao_sofa_slot(sIdx, &idxSlot, nomeSlot, sizeof nomeSlot, &estSlot, &selSlot))
            break;
          sIdx++;
          float f = S.animTarg[i];
          float rC = normR(16.0f, t->r.h);
          int bloqueado = (estSlot == 2 || estSlot == 3 || estSlot == 5); // PROTEGIDO/INFANTIL/INDISP
          gfx_vidro_painel(t->r, rC, selSlot ? 0.44f : (bloqueado ? 0.18f : 0.30f), a);
          if (f > 0.01f) gfx_vidro_cartao(t->r, rC, f, a);
          if (selSlot) gfx_anel(t->r, rC, 2.0f, 0.16f, 0.86f, 0.98f, 0.92f * a);
          {
            const char *ic = bloqueado ? "aj_shield" : (selSlot ? "aj_check" : "aj_users");
            gfx_icone((GfxRect){ t->r.x + 18.0f, t->r.y + (t->r.h - 24.0f) * 0.5f, 24.0f, 24.0f },
                      ic, selSlot ? 0.24f : 0.86f, selSlot ? 0.90f : 0.90f,
                      selSlot ? 0.98f : 0.94f, a * (bloqueado ? 0.55f : 0.95f));
            float tx = t->r.x + 56.0f;
            float tw = t->r.w - 74.0f;
            TxtLinha tn = txt_linha_corta_bruta(TXT_ILHA_ITEM, nomeSlot, 245, 247, 252,
                                                bloqueado ? 148 : 255, tw);
            txt_desenhar_alpha(tn, tx, t->r.y + 18.0f, a);
            const char *subTxt = estSlot == 2 ? i18n(FT_SENSE_SOFA_PROTEGIDO)
                               : estSlot == 4 ? i18n(FT_SENSE_SOFA_SEM_GOSTO)
                               : selSlot ? i18n(FT_SENSE_SELECIONADO) : "";
            if (subTxt[0]) {
              TxtLinha ts = txt_linha_corta_bruta(TXT_ILHA_APOIO, subTxt,
                                                  selSlot ? 120 : 184, selSlot ? 226 : 196, 255, 255, tw);
              txt_desenhar_alpha(ts, tx, t->r.y + 50.0f, a * 0.90f);
            }
          }
          registrarAlvoRecorte(i, t->r);
        }
      } else if (bl->tipo == SENSE_B_TV) {
        int nLin = senseacao_tv_linha_n();
        int nProp = senseacao_tv_proposta_n();
        gfx_vidro_painel(card, cr, 0.28f, a);
        if (bl->cabecalho[0]) {
          TxtLinha th = txt_linha_corta_bruta(TXT_ILHA_SECAO, bl->cabecalho, 110, 224, 252, 255, card.w - 240.0f);
          txt_desenhar_alpha(th, card.x + 24.0f, card.y + 15.0f, a);
        }
        float ry = card.y + 52.0f;
        float rowW = card.w - 48.0f;
        float leftW = rowW * 0.56f;
        for (int rIdx = 0; rIdx < nLin; rIdx++) {
          char nome[64], res[64], val[128], just[160];
          int est = 0;
          if (!senseacao_tv_linha(rIdx, nome, sizeof nome, res, sizeof res, val, sizeof val, just, sizeof just, &est))
            continue;
          float rh = medirTvLinhaAltura(rIdx, card.w);
          GfxRect rowBox = { card.x + 24.0f, ry, rowW, rh };
          gfx_cor(rowBox, normR(12.0f, rh), 1.0f, 1.0f, 1.0f, 0.055f * a);

          TxtLinha tn = txt_linha_corta_bruta(TXT_ILHA_ITEM, nome, 245, 247, 252, 255, leftW);
          txt_desenhar_alpha(tn, rowBox.x + 16.0f, ry + 10.0f, a);
          if (just[0]) {
            txt_bloco_bruto(TXT_ILHA_APOIO, just, 178, 192, 214,
                            rowBox.x + 16.0f, ry + 38.0f, leftW, 22.0f, a, 4);
          }

          float br = (est == 1) ? 0.14f : ((est == 2) ? 0.95f : 0.56f);
          float bg = (est == 1) ? 0.84f : ((est == 2) ? 0.34f : 0.68f);
          float bb = (est == 1) ? 0.58f : ((est == 2) ? 0.42f : 0.84f);
          TxtLinha trs = txt_linha_corta_bruta(TXT_AJ_CHIP, res, 245, 248, 252, 255, rowW * 0.36f);
          float pw = trs.w + 24.0f;
          GfxRect pRect = { rowBox.x + rowBox.w - 16.0f - pw, ry + 10.0f, pw, 26.0f };
          gfx_cor(pRect, 0.5f, br, bg, bb, 0.24f * a);
          gfx_anel(pRect, 0.5f, 1.5f, br, bg, bb, 0.68f * a);
          txt_desenhar_alpha(trs, pRect.x + 12.0f, pRect.y + (pRect.h - trs.h) * 0.5f, a);

          if (val[0]) {
            float rightW = rowW - leftW - 48.0f;
            TxtLinha tv = txt_linha_corta_bruta(TXT_ILHA_SUB, val, 232, 240, 252, 255, rightW);
            float vx = rowBox.x + rowBox.w - 16.0f - tv.w;
            if (vx < rowBox.x + 16.0f + leftW + 14.0f) vx = rowBox.x + 16.0f + leftW + 14.0f;
            txt_desenhar_alpha(tv, vx, ry + 40.0f, a);
          }
          ry += rh + 10.0f;
        }
        if (nProp > 0) {
          float propH = 32.0f + (float)nProp * 30.0f + 8.0f;
          GfxRect propBox = { card.x + 24.0f, ry + 2.0f, rowW, propH };
          gfx_cor(propBox, normR(12.0f, propH), 0.14f, 0.72f, 0.92f, 0.12f * a);
          gfx_anel(propBox, normR(12.0f, propH), 1.0f, 0.24f, 0.84f, 0.98f, 0.34f * a);
          if (bl->corpo[0]) {
            TxtLinha tpHdr = txt_linha_corta_bruta(TXT_ILHA_SECAO, bl->corpo, 140, 226, 255, 255, rowW - 28.0f);
            txt_desenhar_alpha(tpHdr, propBox.x + 14.0f, propBox.y + 8.0f, a);
          }
          for (int pIdx = 0; pIdx < nProp; pIdx++) {
            char propLinha[220];
            if (senseacao_tv_proposta_linha(pIdx, propLinha, sizeof propLinha)) {
              TxtLinha pl = txt_linha_corta_bruta(TXT_ILHA_SUB, propLinha, 242, 247, 255, 255, rowW - 28.0f);
              txt_desenhar_alpha(pl, propBox.x + 14.0f, propBox.y + 34.0f + (float)pIdx * 30.0f, a);
            }
          }
        } else if (bl->corpo[0]) {
          TxtLinha tc = txt_linha_corta_bruta(TXT_ILHA_SUB, bl->corpo, 198, 212, 232, 255, rowW);
          txt_desenhar_alpha(tc, card.x + 24.0f, ry + 8.0f, a);
        }
      } else if (bl->tipo == SENSE_B_MIX) {
        int mAtivo = senseacao_mix_tipo();
        gfx_vidro_painel(card, cr, 0.28f, a);
        if (bl->cabecalho[0]) {
          TxtLinha th = txt_linha_corta_bruta(TXT_ILHA_SECAO, bl->cabecalho, 110, 224, 252, 255, card.w - 56.0f);
          txt_desenhar_alpha(th, card.x + 22.0f, card.y + 15.0f, a);
        }
        for (int i = 0; i < S.nTargs; i++) {
          const SuiTarg *t = &S.targs[i];
          if (t->tipo == TARG_MIX_TIPO && (t->idx >> 4) == b) {
            int m = t->idx & 0xF;
            desenharPillAcao(t, MIX_CHIP_ROTS[m], NULL, S.animTarg[i], a, m == mAtivo);
            registrarAlvoRecorte(i, t->r);
          } else if (t->tipo == TARG_MIX_CARD && (t->idx >> 4) == b) {
            int ti = t->idx & 0xF;
            if (ti < bl->nTitulos)
              desenharPosterCard(&bl->titulos[ti], t->r, S.animTarg[i], a);
            registrarAlvoRecorte(i, t->r);
          }
        }
        if (bl->corpo[0]) {
          float ty = bl->nTitulos > 0 ? (card.y + card.h - 34.0f)
                                      : (card.y + 54.0f + (float)mixChipPosicoes(NULL) * 54.0f);
          TxtLinha tb = txt_linha_corta_bruta(TXT_ILHA_SUB, bl->corpo, 212, 226, 244, 255, card.w - 48.0f);
          txt_desenhar_alpha(tb, card.x + 22.0f, ty, a);
        }
      }

      curY += ch + 14.0f;
    }

    if (S.temPagLabel && senseacao_pagina_total() > 1) {
      char pagBuf[64];
      snprintf(pagBuf, sizeof pagBuf, i18n(FT_SENSE_PAG_CONTAGEM),
               senseacao_pagina_atual() + 1, senseacao_pagina_total());
      TxtLinha pt = txt_linha_corta_bruta(TXT_ILHA_HORA, pagBuf, 198, 212, 232, 255, S.pagLabelRect.w);
      txt_desenhar_alpha(pt, S.pagLabelRect.x + (S.pagLabelRect.w - pt.w) * 0.5f,
                         S.pagLabelRect.y + (S.pagLabelRect.h - pt.h) * 0.5f, a);
    }

    // Botoes Desfazer / Retomar / Abrir / Comparar / Concluir / Paginar e chips de acompanhamento
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      if (t->tipo == TARG_DESFAZER) {
        desenharPillAcao(t, FT_SENSE_OV_DESFAZER, NULL, S.animTarg[i], a, 1);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_RETOMAR_ADDON) {
        desenharPillAcao(t, FT_SENSE_SAUDE_RETOMAR, NULL, S.animTarg[i], a, 1);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_ACAO_NAV) {
        desenharPillAcao(t, FT_SENSE_OV_ABRIR, NULL, S.animTarg[i], a, 1);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_COMPARAR) {
        desenharPillAcao(t, FT_SENSE_OV_COMPARAR, NULL, S.animTarg[i], a, 1);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_E5_CONCLUIR) {
        desenharPillAcao(t, FT_SENSE_ESCOLHA5_CONCLUIR, NULL, S.animTarg[i], a,
                         senseacao_escolha5_contagem() == 5);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_SOFA_COMBINAR) {
        desenharPillAcao(t, FT_SENSE_SOFA_COMBINAR, NULL, S.animTarg[i], a,
                         senseacao_sofa_contagem() >= 2);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_SOFA_ENCERRAR) {
        desenharPillAcao(t, FT_SENSE_SOFA_ENCERRAR, NULL, S.animTarg[i], a, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_TV_APLICAR) {
        desenharPillAcao(t, FT_SENSE_TV_APLICAR, NULL, S.animTarg[i], a, 1);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_TV_DESFAZER) {
        desenharPillAcao(t, FT_SENSE_TV_DESFAZER_TUDO, NULL, S.animTarg[i], a, 1);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_SORTEAR) {
        desenharPillAcao(t, FT_SENSE_MIX_SORTEAR_OUTRO, NULL, S.animTarg[i], a, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_FIXAR) {
        desenharPillAcao(t, FT_SENSE_MIX_FIXAR_HOME, NULL, S.animTarg[i], a, 1);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_DESFAZER) {
        desenharPillAcao(t, FT_SENSE_OV_DESFAZER, NULL, S.animTarg[i], a, 1);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_PAG_ANT) {
        desenharPillAcao(t, FT_SENSE_PAG_ANTERIOR, NULL, S.animTarg[i], a, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_PAG_PROX) {
        desenharPillAcao(t, FT_SENSE_PAG_SEGUINTE, NULL, S.animTarg[i], a, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_SUG_RESP) {
        desenharPillAcao(t, t->frase, NULL, S.animTarg[i], a, 0);
        registrarAlvoRecorte(i, t->r);
      }
    }
  } else {
    // Chips iniciais de sugestao e botoes de pagina
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      if (t->tipo == TARG_SUG_IDLE) {
        desenharPillAcao(t, IDLE_SUGS[t->idx], NULL, S.animTarg[i], a, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_IDLE_PAG_ANT) {
        desenharPillAcao(t, FT_SENSE_PAG_ANTERIOR, NULL, S.animTarg[i], a, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_IDLE_PAG_PROX) {
        desenharPillAcao(t, FT_SENSE_PAG_SEGUINTE, NULL, S.animTarg[i], a, 0);
        registrarAlvoRecorte(i, t->r);
      }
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

int senseui_pediu_titulo_ep(char *imdbOut, size_t cap, int *catIdxOut,
                            int *tempOut, int *epOut) {
  if (!S.temPedTitulo) return 0;
  S.temPedTitulo = 0;
  if (imdbOut && cap) copiarTxtUi(imdbOut, cap, S.pedTituloImdb);
  if (catIdxOut) *catIdxOut = S.pedTituloCatIdx;
  if (tempOut) *tempOut = S.pedTituloEpT;
  if (epOut) *epOut = S.pedTituloEpE;
  S.pedTituloImdb[0] = 0;
  S.pedTituloCatIdx = -1;
  S.pedTituloEpT = 0;
  S.pedTituloEpE = 0;
  return 1;
}

int senseui_pediu_titulo(char *imdbOut, size_t cap, int *catIdxOut) {
  return senseui_pediu_titulo_ep(imdbOut, cap, catIdxOut, NULL, NULL);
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
