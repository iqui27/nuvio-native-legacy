// NUVIO SENSE OVERLAY — Glass UI + Generative UI (Onda 2).
// Sem armazenamento por thread; zero logs de frase, título, perfil, URL ou token.
#include "senseui.h"
#include "senseacao.h"
#include "sensemix.h"
#include "ajustes.h"
#include "anim.h"
#include "botoes.h"
#include "celular.h"
#include "farolilha.h"
#include "faroltexto.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "nv_tokens.h"
#include "perfis.h"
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
#define SUI_H_MAX       980.0f
#define SUI_X           392.0f
#define SUI_Y            30.0f
#define SUI_PAD_X        64.0f
#define SUI_CONT_W     (SUI_W - SUI_PAD_X * 2.0f)
#define SUI_BAR_PILL_Y (SUI_Y + 10.0f)
#define SUI_BAR_H        60.0f
#define SUI_CONT_Y     (SUI_Y + 126.0f)
#define SUI_PAD_BOT      28.0f
#define SUI_HERO_Y     (SUI_Y + 108.0f)
#define SUI_VIEW_Y     (SUI_Y + 96.0f)
#define SUI_VIEW_H     (SUI_H_MAX - 96.0f - 6.0f)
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
  TARG_CANCELAR,
  TARG_TENTAR,
  TARG_VER_SAUDE,
  TARG_ACAO_SEC,
  TARG_PERGUNTA,
  TARG_PERGUNTA_PULAR,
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
  float         dotAlpha;
  int           washPasses;
  int           dotOverflow;
  float         auroraFase;
  float         scrollY;
  float         scrollAlvo;
  float         inputW;
  float         stageH;
  float         conteudoFim;
  GfxRect       pagLabelRect;
  int           temPagLabel;
  float         animTarg[SUI_TARG_MAX];
  SuiTarg       targs[SUI_TARG_MAX];
  int           nTargs;
  SenseResposta resp;
  SenseEstado   est;
#ifdef NV_SHOT_HOOKS
  char          shotHoraFixa[8];
#endif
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
  "Comédia",
  "Anos 90",
  FT_SENSE_MIX_SERIES
};

static float normR(float px, float h) {
  float v = h > 1.0f ? (px / h) : 0.1f;
  return v > 0.5f ? 0.5f : (v < 0.0f ? 0.0f : v);
}

// Preenchimento com token RGBA (os vidros NV_C_GLASS_* carregam alfa no byte
// baixo; usar o alpha embutido evita o "branco lavado" de um alfa arbitrario).
static void corTok(GfxRect r, float raioNorm, unsigned tok, float k) {
  if (r.w <= 0.0f || r.h <= 0.0f || k <= 0.0f) return;
  gfx_cor(r, raioNorm, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * k);
}

static void anelTok(GfxRect r, float raioNorm, float largura, unsigned tok, float k) {
  if (r.w <= 0.0f || r.h <= 0.0f || k <= 0.0f) return;
  gfx_anel(r, raioNorm, largura, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * k);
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

// ====================== FLUXO 04 LOTE 4/5 — layout adaptativo do overlay =====
// O painel ancora no topo (y=30, x=392, 1480 de largura, como nas pranchas
// VdQGs/O1-O7) e cresce com o conteudo; a barra superior traz a pilula da
// frase com o glifo vivo e o chrome do lado direito. As medidas abaixo sao
// compartilhadas entre construirTargets (alvos/foco) e senseui_desenhar.

#define SUIP_POST_W    200.0f
#define SUIP_POST_H    300.0f
#define SUIP_POST_GAP   32.0f
#define SUIP_LABEL_H    76.0f
#define SUIP_PILL_H     56.0f

static int acaoEHero(const SenseBloco *bl) {
  // hero = cartao grande com titulo em Display e pilulas de acao. O marcador
  // e fatos[0][0] "progresso" (retomar, com barra) ou "hero" (abrir titulo).
  return bl && bl->nFatos > 0 && bl->fatos[0][0][0] &&
         (!strcmp(bl->fatos[0][0], "progresso") || !strcmp(bl->fatos[0][0], "hero"));
}

static int acaoTemProgresso(const SenseBloco *bl) {
  return bl && bl->nFatos > 0 && !strcmp(bl->fatos[0][0], "progresso");
}

// Linhas do corpo de TEXTO medidas uma vez por fluxo (o mesmo maxWidth dos
// dois lados garante resultado identico).
static float alturaTextoCorpo(const char *corpo) {
  if (!corpo || !corpo[0]) return 0.0f;
  return txt_bloco_bruto(TXT_PAPEL_BODY, corpo, 230, 232, 240,
                         0.0f, -9999.0f, SUI_CONT_W, 30.0f, 0.0f, 5);
}

static int acaoTemPartSessao(const SenseBloco *bl);

// Altura do resumo da acao (ate 2 linhas, com a largura real do conteudo).
static float alturaAcaoResumo(const SenseBloco *bl) {
  if (!bl || !bl->acaoResumo[0]) return 0.0f;
  return txt_bloco_corta_bruto(TXT_PAPEL_BODY, bl->acaoResumo, 230, 232, 240,
                               0.0f, -9999.0f, SUI_CONT_W - 80.0f, 26.0f, 0.0f, 2);
}

// Altura do conteudo de um bloco no fluxo (sem o cabecalho de cena, que a
// prancha desenha como titulo da resposta).
static float alturaBlocoNovo(const SenseBloco *bl) {
  if (!bl) return 0.0f;
  switch (bl->tipo) {
    case SENSE_B_TEXTO: {
      float h = bl->corpo[0] ? alturaTextoCorpo(bl->corpo) : 30.0f;
      return (bl->cabecalho[0] ? 46.0f : 8.0f) + h + 16.0f;
    }
    case SENSE_B_FICHA: {
      int linhasFatos = (bl->nFatos + 1) / 2;
      float fH = linhasFatos > 0 ? (float)linhasFatos * 52.0f : 0.0f;
      float sH = bl->corpo[0] ? alturaTextoCorpo(bl->corpo) + 8.0f : 0.0f;
      return 46.0f + sH + fH + 10.0f;
    }
    case SENSE_B_TITULOS:
      if (bl->nTitulos <= 0) return 46.0f;
      return 52.0f + (bl->corpo[0] ? 34.0f : 0.0f) + SUIP_POST_H + SUIP_LABEL_H + 18.0f;
    case SENSE_B_COMPARAR:
      return 52.0f + 428.0f + 14.0f;
    case SENSE_B_ACAO:
      if (acaoEHero(bl)) return 232.0f;
      if (bl->acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(bl)) return 172.0f;
      {
        float base = 158.0f;
        float rH = alturaAcaoResumo(bl);
        if (rH > 40.0f) base += 30.0f;
        if (bl->corpo[0]) base += 38.0f;
        return base;
      }
    case SENSE_B_ESCOLHA5:
      return 64.0f + 2.0f * 214.0f + 8.0f + 14.0f;
    case SENSE_B_SOFA: {
      int ns = senseacao_sofa_slot_n();
      int rows = (ns > 8) ? 2 : 1;
      return 84.0f + (float)rows * 208.0f + 18.0f;
    }
    case SENSE_B_TV: {
      int nLin = senseacao_tv_linha_n();
      int nProp = senseacao_tv_proposta_n();
      float h = 58.0f + (float)(nLin > 0 ? nLin : 1) * 64.0f + 16.0f;
      if (nProp > 0) h += 40.0f + (float)nProp * 28.0f + 92.0f;
      else h += 28.0f;
      return h;
    }
    case SENSE_B_MIX: {
      float h = 52.0f + 64.0f;
      if (bl->nTitulos > 0) h += SUIP_POST_H + 76.0f;
      return h + 16.0f;
    }
    case SENSE_B_PERGUNTA:
      // 4 cartoes + pilula Pular + a nota "You skipped ..." do JJRj8.
      return 84.0f + 2.0f * 118.0f + 18.0f + 64.0f;
    case SENSE_B_DIAG:
      return 556.0f;
  }
  return 0.0f;
}

static const char *tituloCena(void) {
  // Hero de acao: o titulo em Display do proprio cartao e o titulo da cena
  // (WKvNe/tNHPB) — nada duplicado no topo.
  if (S.resp.nBlocos > 0 && S.resp.blocos[0].tipo == SENSE_B_ACAO &&
      acaoEHero(&S.resp.blocos[0]))
    return "";
  // Sessao do sofa: os circulos dos participantes encabecam a cena e a
  // manchete sai dentro do bloco, logo abaixo deles (W9f8qA/s9twd).
  if (S.resp.nBlocos > 0 && S.resp.blocos[0].tipo == SENSE_B_ACAO &&
      S.resp.blocos[0].acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(&S.resp.blocos[0]))
    return "";
  // Bloco de acao (feito/desfeito/sofa): a fala e a manchete da cena —
  // o cabecalho vira legenda ou some quando repete a fala.
  if (S.resp.nBlocos > 0 && S.resp.blocos[0].tipo == SENSE_B_ACAO &&
      S.resp.fala[0])
    return S.resp.fala;
  for (int i = 0; i < S.resp.nBlocos; i++) {
    const SenseBloco *bl = &S.resp.blocos[i];
    if (bl->cabecalho[0]) return bl->cabecalho;
  }
  if (S.resp.fala[0]) return S.resp.fala;
  return "";
}

// Y onde começa o conteudo depois do titulo da cena (compartilhado).
static float conteudoInicioY(void) {
  const char *t = tituloCena();
  float y = SUI_CONT_Y;
  if (t[0]) y += 44.0f;
  return y;
}

// A pilula da frase na barra superior: largura pelo texto em todos os
// estados; no Ouvindo ela estica ate perto do botao de microfone.
static float larguraPilhaFrase(void) {
  const char *txt = S.frase[0] ? S.frase : (S.parcial[0] ? S.parcial : NULL);
  float w;
  if (!txt) {
    const char *ph = S.ouvindo ? i18n(FT_SENSE_OV_OUVINDO) : i18n(FT_SENSE_OV_PRONTO);
    w = (float)txt_largura(TXT_PAPEL_BODY_L, ph) + 120.0f;
  } else {
    w = (float)txt_largura(TXT_PAPEL_BODY_L, txt) + 120.0f;
  }
  if (S.ouvindo && w < 560.0f) w = 560.0f;
  if (w < 280.0f) w = 280.0f;
  if (w > 1140.0f) w = 1140.0f;
  return w;
}

static void construirTargets(float dt);
static void garantirFocoValido(void);
static void acionarTarget(int tIdx);
static int primeiroPillIdx(const SenseBloco *bl);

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
  } else {
    S.est = senseacao_estado(&S.resp);
  }
  construirTargets(0.0f);
  S.foco = (S.est == SENSE_EST_PENSANDO) ? 0 : ((S.nTargs > 3) ? 2 : 0);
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
static float barBtnLargura(const char *chaveI18n, float pad, float minW, float maxW) {
  float w = (float)txt_largura(TXT_ILHA_SEG, i18n(chaveI18n)) + pad;
  if (w < minW) w = minW;
  if (w > maxW) w = maxW;
  return w;
}

static void addTargetId(SuiTargTipo tipo, int row, int idx, GfxRect r,
                        const char *frase, const char *id);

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

  // A pilula da frase e o alvo de voz/teclado em todos os estados — fora do
  // Pensando, que congela a entrada e da foco unico ao Cancelar (contrato).
  if (S.est != SENSE_EST_PENSANDO) {
    float wIn = larguraPilhaFrase();
    S.inputW = wIn;
    addTarget(TARG_INPUT, 0, 0,
              (GfxRect){ SUI_X + 32.0f, SUI_BAR_PILL_Y, wIn, SUI_BAR_H }, NULL);
  } else {
    S.inputW = larguraPilhaFrase();
  }

  if (S.est == SENSE_EST_PENSANDO) {
    // nX81D: 5 esqueletos de poster em grade e a pilula Cancelar pedido em
    // vidro logo abaixo — foco unico do estado (contrato).
    float pw = 200.0f, ph = 300.0f, pgap = 32.0f;
    float skelY = SUI_CONT_Y + 116.0f;
    float pw2 = 250.0f;
    GfxRect r = { SUI_X + SUI_PAD_X, skelY + ph + 22.0f, pw2, 60.0f };
    (void)pw; (void)pgap;
    addTarget(TARG_CANCELAR, 1, 0, r, i18n("Cancelar pedido"));
    S.foco = S.nTargs - 1;
    S.conteudoFim = r.y + r.h + 40.0f;
    S.stageH = (S.conteudoFim - SUI_Y) + SUI_PAD_BOT;
    for (int i = 0; i < SUI_TARG_MAX; i++)
      S.animTarg[i] = (i == S.foco) ? 1.0f : 0.0f;
    return;
  }

  if (S.est == SENSE_EST_ERRO) {
    // xC9fh: titulo, corpo e duas pilulas de acao — Tentar de novo em foco.
    float curY = SUI_CONT_Y + 150.0f;
    int rowB = 1;
    float x = SUI_X + SUI_PAD_X;
    float wTent = barBtnLargura("Tentar de novo", 64.0f, 200.0f, 320.0f);
    addTarget(TARG_TENTAR, rowB, 0, (GfxRect){ x, curY, wTent, SUIP_PILL_H }, NULL);
    x += wTent + 16.0f;
    float wSaude = barBtnLargura("Ver saúde da TV", 64.0f, 220.0f, 360.0f);
    addTarget(TARG_VER_SAUDE, rowB, 1, (GfxRect){ x, curY, wSaude, SUIP_PILL_H }, NULL);
    S.conteudoFim = curY + SUIP_PILL_H;
    S.stageH = (S.conteudoFim - SUI_Y) + SUI_PAD_BOT;
    garantirFocoValido();
    for (int i = 0; i < SUI_TARG_MAX; i++)
      S.animTarg[i] = (i == S.foco && i < S.nTargs) ? 1.0f : 0.0f;
    return;
  }

  if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
    float curY = conteudoInicioY() - S.scrollY;
    int nextRow = 1;
    float pillsInicio = 0.0f;

    for (int b = 0; b < S.resp.nBlocos; b++) {
      const SenseBloco *bl = &S.resp.blocos[b];
      float ch = alturaBlocoNovo(bl);

      if (bl->tipo == SENSE_B_TITULOS && bl->nTitulos > 0) {
        int show = bl->nTitulos > 5 ? 5 : bl->nTitulos;
        float bx = SUI_X + SUI_PAD_X;
        int rowTit = nextRow++;
        float yTit = curY + 52.0f + (bl->corpo[0] ? 34.0f : 0.0f);
        for (int i = 0; i < show; i++) {
          addTarget(TARG_TITULO, rowTit, (b << 4) | i,
                    (GfxRect){ bx + (float)i * (SUIP_POST_W + SUIP_POST_GAP), yTit,
                               SUIP_POST_W, SUIP_POST_H + SUIP_LABEL_H }, NULL);
        }
      } else if (bl->tipo == SENSE_B_COMPARAR && bl->nTitulos >= 2) {
        int cols = bl->nTitulos > 3 ? 3 : bl->nTitulos;
        float gap = 24.0f;
        float cw = (SUI_CONT_W - gap * (float)(cols - 1)) / (float)cols;
        for (int c = 0; c < cols; c++) {
          addTarget(TARG_TITULO, nextRow, (b << 4) | c,
                    (GfxRect){ SUI_X + SUI_PAD_X + (float)c * (cw + gap), curY + 52.0f, cw, 428.0f }, NULL);
        }
        nextRow++;
      } else if (bl->tipo == SENSE_B_ACAO) {
        int hero = acaoEHero(bl);
        int sessao = !hero && bl->acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(bl);
        // Pilulas de acao: fatos[k>=2][0] = "pill:<tipo>" com o rotulo em
        // [k][1]; sem fatos vale o desenho padrao (Desfazer quando tem undo,
        // Retomar/Abrir da acao).
        int nPills = 0;
        for (int k = 0; k < bl->nFatos; k++)
          if (!strncmp(bl->fatos[k][0], "pill:", 5)) nPills++;
        float px = hero ? (SUI_X + SUI_PAD_X) : (SUI_X + SUI_PAD_X + 26.0f);
        float rHa = hero ? 0.0f : alturaAcaoResumo(bl);
        float py = curY + (hero ? 160.0f : 92.0f) + (rHa > 40.0f ? 30.0f : 0.0f);
        if (sessao) nPills = -nPills;   // marcador: reposicionadas no fim
        if (nPills < 0) {
          // sessao do sofa: as pilulas de acao saem depois da grade de
          // posters — os alvos sao criados na fileira final, mais abaixo.
          nextRow++;
        } else if (nPills == 0) {
          if (S.resp.temUndo && S.resp.undoDisponivel && !S.resp.undoDesfeito) {
            float w = barBtnLargura(FT_SENSE_OV_DESFAZER, 64.0f, 180.0f, 300.0f);
            addTarget(TARG_DESFAZER, nextRow, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          } else if (bl->acaoTipo == SENSE_AC_RETOMAR_ADDON && !bl->acaoExecutada) {
            float w = barBtnLargura(FT_SENSE_SAUDE_RETOMAR, 64.0f, 200.0f, 320.0f);
            addTargetId(TARG_RETOMAR_ADDON, nextRow, b, (GfxRect){ px, py, w, SUIP_PILL_H },
                        NULL, bl->acaoChave);
          } else if (bl->acaoTipo == SENSE_AC_ABRIR_TELA || bl->acaoTipo == SENSE_AC_DIAGNOSTICAR) {
            float w = barBtnLargura(FT_SENSE_OV_ABRIR, 64.0f, 180.0f, 300.0f);
            addTarget(TARG_ACAO_NAV, nextRow, b, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          }
          nextRow++;
        } else {
          for (int k = 0; k < bl->nFatos; k++) {
            if (strncmp(bl->fatos[k][0], "pill:", 5)) continue;
            const char *tipo = bl->fatos[k][0] + 5;
            float w = (float)txt_largura(TXT_PAPEL_BODY_L, bl->fatos[k][1]) + 64.0f;
            if (w < 160.0f) w = 160.0f;
            if (w > 420.0f) w = 420.0f;
            if (!strcmp(tipo, "desfazer"))
              addTarget(TARG_DESFAZER, nextRow, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
            else if (!strcmp(tipo, "nav"))
              addTarget(TARG_ACAO_NAV, nextRow, b, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
            else
              addTargetId(TARG_ACAO_SEC, nextRow, k, (GfxRect){ px, py, w, SUIP_PILL_H },
                          NULL, tipo);
            px += w + 16.0f;
          }
          nextRow++;
        }
      } else if (bl->tipo == SENSE_B_ESCOLHA5 && bl->nTitulos > 0) {
        int show = bl->nTitulos > 6 ? 6 : bl->nTitulos;
        float cellW = 168.0f, gapX = 24.0f;
        float cellH = 214.0f;
        float bx = SUI_X + SUI_PAD_X;
        for (int i = 0; i < show; i++) {
          int col = i % 3;
          int rowOff = i / 3;
          addTargetId(TARG_E5_CARD, nextRow + rowOff, (b << 4) | i,
                      (GfxRect){ bx + (float)col * (cellW + gapX),
                                 curY + 64.0f + (float)rowOff * (cellH + 8.0f),
                                 cellW, cellH },
                      bl->titulos[i].tipo, bl->titulos[i].imdb);
        }
        nextRow += (show + 2) / 3;
      } else if (bl->tipo == SENSE_B_SOFA) {
        int ns = senseacao_sofa_slot_n();
        float diam = 118.0f, gapX = 40.0f;
        int perRow = 8;
        float bx = SUI_X + SUI_PAD_X;
        int sIdx = 0;
        for (int i = 0; i < ns && i < 14; i++) {
          int idxSlot = 0, estSlot = 0, selSlot = 0;
          char nomeSlot[64];
          if (!senseacao_sofa_slot(i, &idxSlot, nomeSlot, sizeof nomeSlot, &estSlot, &selSlot))
            continue;
          int col = sIdx % perRow;
          int rowOff = sIdx / perRow;
          addTargetId(TARG_SOFA_PERFIL, nextRow + rowOff, idxSlot,
                      (GfxRect){ bx + (float)col * (diam + gapX),
                                 curY + 84.0f + (float)rowOff * 208.0f,
                                 diam, 184.0f },
                      nomeSlot, NULL);
          sIdx++;
        }
        nextRow += (ns + perRow - 1) / perRow;
        if (sIdx == 0) nextRow++;
      } else if (bl->tipo == SENSE_B_TV) {
        int nLin = senseacao_tv_linha_n();
        int nProp = senseacao_tv_proposta_n();
        if (nProp > 0) {
          float ry = curY + 40.0f + (float)(nLin > 0 ? nLin : 1) * 64.0f;
          float bh = 40.0f + (float)nProp * 28.0f + 92.0f;
          GfxRect box = { SUI_X + SUI_PAD_X, ry + 8.0f, SUI_CONT_W, bh - 14.0f };
          int aplicado = senseacao_tv_aplicado();
          float w = barBtnLargura(aplicado ? FT_SENSE_TV_DESFAZER_TUDO : FT_SENSE_TV_APLICAR,
                                  64.0f, 220.0f, 380.0f);
          addTarget(aplicado ? TARG_TV_DESFAZER : TARG_TV_APLICAR, nextRow, 0,
                    (GfxRect){ box.x + 18.0f, box.y + box.h - 66.0f, w, SUIP_PILL_H }, NULL);
          nextRow++;
        }
      } else if (bl->tipo == SENSE_B_MIX) {
        if (bl->nTitulos > 0) {
          int show = bl->nTitulos > 6 ? 6 : bl->nTitulos;
          float cw = 190.0f, gap = 30.0f;
          float bx = SUI_X + SUI_PAD_X;
          float cardY = curY + 52.0f + 64.0f;
          for (int i = 0; i < show; i++) {
            addTargetId(TARG_MIX_CARD, nextRow, (b << 4) | i,
                        (GfxRect){ bx + (float)i * (cw + gap), cardY, cw, SUIP_POST_H + 76.0f },
                        bl->titulos[i].tipo, bl->titulos[i].imdb);
          }
          nextRow++;
        }
        // Os chips de tipo ficam na linha do cabecalho
        {
          float cx = SUI_X + SUI_PAD_X;
          float cy = curY + 52.0f + 4.0f;
          for (int m = 0; m < SENSE_MIX_N; m++) {
            const char *lblM = i18n(MIX_CHIP_ROTS[m]);
            float wm = (float)txt_largura(TXT_PAPEL_BODY_L, lblM) + 44.0f;
            if (wm < 128.0f) wm = 128.0f;
            addTargetId(TARG_MIX_TIPO, nextRow, (b << 4) | m,
                        (GfxRect){ cx, cy, wm, 44.0f }, lblM, MIX_CHIP_ROTS[m]);
            cx += wm + 12.0f;
          }
          nextRow++;
        }
      } else if (bl->tipo == SENSE_B_PERGUNTA) {
        // Cartoes 2x2 de opcao: fatos[k][0] rotulo, fatos[k][1] apoio.
        float gapX = 18.0f, gapY = 18.0f;
        float cw = (SUI_CONT_W * 0.5f - 170.0f - gapX) ;
        if (cw > 408.0f) cw = 408.0f;
        float bx = SUI_X + SUI_PAD_X;
        int nOpt = bl->nFatos > 4 ? 4 : bl->nFatos;
        for (int i = 0; i < nOpt; i++) {
          int col = i % 2, rowOff = i / 2;
          addTargetId(TARG_PERGUNTA, nextRow + rowOff, i,
                      (GfxRect){ bx + (float)col * (cw + gapX),
                                 curY + 84.0f + (float)rowOff * (118.0f + gapY),
                                 cw, 118.0f },
                      bl->fatos[i][0], NULL);
        }
        nextRow += (nOpt + 1) / 2;
        {
          float wSkip = barBtnLargura("Pular", 56.0f, 140.0f, 220.0f);
          addTarget(TARG_PERGUNTA_PULAR, nextRow, 0,
                    (GfxRect){ bx, curY + 84.0f + 2.0f * 118.0f + 18.0f + 10.0f, wSkip, 48.0f }, NULL);
          nextRow++;
        }
      } else if (bl->tipo == SENSE_B_DIAG) {
        // V0kx8c: os 3 nos da cadeia sao focaveis (o 1º e o foco esperado
        // do wQKcx) e as pilulas de acao moram sob o no da falha. fatos[4+n]
        // carrega "pill:tentar"/"pill:sec" com o rotulo em [n][1].
        float chainY = curY + 8.0f + 250.0f;
        float nodeD = 72.0f;
        float spanT = SUI_CONT_W - nodeD;
        float xs[3] = { SUI_X + SUI_PAD_X + 40.0f,
                        SUI_X + SUI_PAD_X + spanT * 0.5f,
                        SUI_X + SUI_PAD_X + spanT - 180.0f };
        for (int nn = 0; nn < 3; nn++) {
          // wQKcx: o anel de foco contorna o no INTEIRO — o circulo mais a
          // linha mais larga de rotulo/detalhe (que nascem no x do circulo e
          // correm para a direita) e a folga lateral. Medida dinamica: os
          // detalhes longos ("Online · throughput not measured (nothing
          // played)") nao podem ser atravessados pela borda da caixa.
          float wRot = 0.0f, wDet = 0.0f, wNo;
          if (bl->nFatos > 1 + nn) {
            wRot = (float)txt_largura(TXT_PAPEL_BODY_L, bl->fatos[1 + nn][0]);
            wDet = (float)txt_largura(TXT_PAPEL_CAPTION, bl->fatos[1 + nn][1]);
            if (wDet > 290.0f) wDet = 290.0f;   // quebra em 290 no desenho
          }
          wNo = wRot > wDet ? wRot : wDet;
          if (wNo < nodeD) wNo = nodeD;
          addTargetId(TARG_ACAO_SEC, nextRow, 100 + nn,
                      (GfxRect){ xs[nn] - 14.0f, chainY - 14.0f, wNo + 32.0f, nodeD + 150.0f },
                      NULL, "no");
        }
        nextRow++;
        {
          float px2 = xs[2] - 14.0f;
          float py2 = chainY + nodeD + 120.0f;
          for (int k = 0; k < bl->nFatos; k++) {
            if (strncmp(bl->fatos[k][0], "pill:", 5)) continue;
            const char *tipo = bl->fatos[k][0] + 5;
            float w = (float)txt_largura(TXT_PAPEL_BODY_L, bl->fatos[k][1]) + 64.0f;
            if (w < 160.0f) w = 160.0f;
            if (w > 420.0f) w = 420.0f;
            if (!strcmp(tipo, "tentar"))
              addTarget(TARG_TENTAR, nextRow, 0, (GfxRect){ px2, py2, w, SUIP_PILL_H }, NULL);
            else
              addTargetId(TARG_ACAO_SEC, nextRow, k, (GfxRect){ px2, py2, w, SUIP_PILL_H },
                          NULL, tipo);
            py2 += SUIP_PILL_H + 14.0f;
          }
          nextRow++;
        }
      }
      curY += ch + 14.0f;
    }

    // ------- pilulas da sessao do sofa, depois da grade (W9f8qA) -------
    if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0 &&
        S.resp.blocos[0].tipo == SENSE_B_ACAO &&
        S.resp.blocos[0].acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(&S.resp.blocos[0])) {
      const SenseBloco *bl0 = &S.resp.blocos[0];
      float px = SUI_X + SUI_PAD_X;
      float py = curY + 8.0f;
      int nCriadas = 0;
      for (int k = 0; k < bl0->nFatos; k++) {
        if (strncmp(bl0->fatos[k][0], "pill:", 5)) continue;
        const char *tipo = bl0->fatos[k][0] + 5;
        float w = (float)txt_largura(TXT_PAPEL_BODY_L, bl0->fatos[k][1]) + 64.0f;
        if (w < 160.0f) w = 160.0f;
        if (w > 420.0f) w = 420.0f;
        if (!strcmp(tipo, "desfazer"))
          addTarget(TARG_DESFAZER, nextRow, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
        else if (!strcmp(tipo, "nav"))
          addTarget(TARG_ACAO_NAV, nextRow, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
        else
          addTargetId(TARG_ACAO_SEC, nextRow, k, (GfxRect){ px, py, w, SUIP_PILL_H },
                      NULL, tipo);
        px += w + 16.0f;
        nCriadas++;
      }
      if (nCriadas > 0) { nextRow++; curY = py + SUIP_PILL_H + 4.0f; }
    }

    // ------- barra de acoes e paginacao do fundo (interativos) -------
    {
      float py = curY + 4.0f;
      float px = SUI_X + SUI_PAD_X;
      int rowBar = nextRow++;
      int pagTot = senseacao_pagina_total();
      int temBarra = 0;
      if (senseacao_escolha5_ativo() || senseacao_tv_ativo() || senseacao_mix_ativo()) {
        if (pagTot > 1) {
          // as duas pilulas saem sempre (refs kMHPu/Ltnmh); a indisponivel
          // fica esmaecida no desenho e navegar nela nao faz nada.
          float w = barBtnLargura(FT_SENSE_PAG_ANTERIOR, 56.0f, 150.0f, 240.0f);
          addTarget(TARG_PAG_ANT, rowBar, 0, (GfxRect){ px, py, w, 48.0f }, NULL);
          px += w + 12.0f;
          float w2 = barBtnLargura(FT_SENSE_PAG_SEGUINTE, 56.0f, 150.0f, 240.0f);
          addTarget(TARG_PAG_PROX, rowBar, 1, (GfxRect){ px, py, w2, 48.0f }, NULL);
          px += w2 + 12.0f;
          temBarra = 1;
        }
        if (pagTot > 1) {
          // Pick 5: a frase-guia das pranchas substitui o "pagina x de y" da barra
          if (senseacao_escolha5_ativo()) {
            const char *guia = i18n("Suas marcas ficam quando você troca de página");
            float gw = (float)txt_largura(TXT_PAPEL_CAPTION, guia);
            S.pagLabelRect = (GfxRect){ px + 8.0f, py, gw + 24.0f, 48.0f };
            S.temPagLabel = 2;
          } else if (senseacao_mix_ativo()) {
            S.pagLabelRect = (GfxRect){ px + 8.0f, py, 90.0f, 48.0f };
            S.temPagLabel = 1;
            px += 104.0f;
          }
        }
        // Pick 5 ocupa duas linhas: o Concluir desce para a fileira do progresso
        if (senseacao_escolha5_ativo()) {
          px = SUI_X + SUI_PAD_X;
          py += 64.0f;
          rowBar = nextRow++;
        }
      }
      if (senseacao_escolha5_ativo()) {
        char finBuf[64];
        int cnt0 = senseacao_escolha5_contagem();
        if (cnt0 == 5) snprintf(finBuf, sizeof finBuf, "%s", i18n("Concluir escolha"));
        else snprintf(finBuf, sizeof finBuf, i18n("Concluir · %d de 5"), cnt0);
        float w = (float)txt_largura(TXT_PAPEL_BODY_L, finBuf) + 64.0f;
        if (w < 190.0f) w = 190.0f;
        if (w > 340.0f) w = 340.0f;
        // a trilha de progresso ocupa os primeiros ~300 px da linha; a
        // pilula do Concluir nasce depois dela (refs QktOE/lPgMf).
        px += 320.0f;
        addTarget(TARG_E5_CONCLUIR, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
        px += w + 16.0f;
        temBarra = 1;
      } else if (senseacao_sofa_ativo()) {
        int ativo = (sensesofa_ativo && sensesofa_ativo());
        if (ativo) {
          float w = barBtnLargura(FT_SENSE_SOFA_ENCERRAR, 64.0f, 200.0f, 340.0f);
          addTarget(TARG_SOFA_ENCERRAR, rowBar, 9, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          px += w + 16.0f;
        }
        float w;
        {
          // o rotulo real do desabilitado e mais longo que a chave curta —
          // mede o que o desenho vai escrever para nao truncar com reticencias.
          int nSelC = senseacao_sofa_contagem();
          if (nSelC >= 2) {
            w = barBtnLargura(FT_SENSE_SOFA_COMBINAR, 64.0f, 200.0f, 340.0f);
          } else {
            char combBuf[80];
            int faltamC = 2 - nSelC;
            snprintf(combBuf, sizeof combBuf,
                     i18n(faltamC == 1 ? "Combinar · marque mais %d" : "Combinar · marque %d"),
                     faltamC);
            w = (float)txt_largura(TXT_PAPEL_BODY_L, combBuf) + 64.0f;
            if (w < 200.0f) w = 200.0f;
            if (w > 400.0f) w = 400.0f;
          }
        }
        addTarget(TARG_SOFA_COMBINAR, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
        px += w + 16.0f;
        temBarra = 1;
      } else if (senseacao_mix_ativo()) {
        int temTit = (S.resp.nBlocos > 0 && S.resp.blocos[0].nTitulos > 0);
        int fixado = senseacao_mix_fixado();
        if (temTit) {
          float w = barBtnLargura(FT_SENSE_MIX_SORTEAR_OUTRO, 64.0f, 200.0f, 340.0f);
          addTarget(TARG_MIX_SORTEAR, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          px += w + 16.0f;
          float w2 = barBtnLargura(fixado ? FT_SENSE_OV_DESFAZER : FT_SENSE_MIX_FIXAR_HOME,
                                   64.0f, 200.0f, 340.0f);
          addTarget(fixado ? TARG_MIX_DESFAZER : TARG_MIX_FIXAR, rowBar, 1,
                    (GfxRect){ px, py, w2, SUIP_PILL_H }, NULL);
          px += w2 + 16.0f;
          temBarra = 1;
        }
      }
      if (temBarra) curY = py + SUIP_PILL_H + 6.0f;
      pillsInicio = py;
    }
    (void)pillsInicio;

    // Sugestoes de acompanhamento (chips de vidro na linha final)
    if (S.resp.nSugestoes > 0) {
      float cx = SUI_X + SUI_PAD_X;
      float cy = curY + 8.0f;
      int rowS = nextRow++;
      for (int i = 0; i < S.resp.nSugestoes; i++) {
        float w = (float)txt_largura(TXT_PAPEL_BODY_L, S.resp.sugestoes[i]) + 78.0f;
        if (w < 150.0f) w = 150.0f;
        if (w > 480.0f) w = 480.0f;
        if (cx + w > SUI_X + SUI_W - SUI_PAD_X && cx > SUI_X + SUI_PAD_X + 1.0f) {
          cx = SUI_X + SUI_PAD_X;
          cy += 64.0f;
          rowS++;
        }
        addTarget(TARG_SUG_RESP, rowS, i, (GfxRect){ cx, cy, w, 52.0f }, S.resp.sugestoes[i]);
        cx += w + 16.0f;
      }
      curY = cy + 52.0f;
    }

    S.conteudoFim = curY + S.scrollY;
    {
      float h = (S.conteudoFim + 20.0f - SUI_Y) + SUI_PAD_BOT;
      S.stageH = h > SUI_H_MAX ? SUI_H_MAX : h;
    }
  } else {
    // -------- estado de repouso (vazio / voz) --------
    if (S.est != SENSE_EST_ERRO) {
      if (S.ouvindo) {
        // Ouvindo (unHGa): so a pilula esticada e o pontilhado — o painel
        // colapsa para a altura da barra.
        S.conteudoFim = SUI_BAR_PILL_Y + SUI_BAR_H + 64.0f;
      } else {
        // Vazio (lSR68): caixa de vidro com a lista de sugestoes em linhas.
        float cy = SUI_CONT_Y + 56.0f;
        int rowS = 1;
        int nIdle = 4;
        for (int i = 0; i < nIdle && i < SUI_IDLE_SUG_N; i++) {
          addTarget(TARG_SUG_IDLE, rowS + i, i,
                    (GfxRect){ SUI_X + SUI_PAD_X, cy + (float)i * 46.0f, SUI_CONT_W - 44.0f, 40.0f },
                    i18n(IDLE_SUGS[i]));
        }
        S.conteudoFim = cy + (float)nIdle * 46.0f + 22.0f;
        S.idlePagTot = 1;
        S.idlePag = 0;
      }
      {
        float h = (S.conteudoFim - SUI_Y) + SUI_PAD_BOT;
        S.stageH = h > SUI_H_MAX ? SUI_H_MAX : h;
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
            S.targs[i].tipo == TARG_COMPARAR || S.targs[i].tipo == TARG_PERGUNTA) {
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
      // z0ztCB: a acao bloqueada foca a pilula UTIL ("Alert me when there's a
      // source") — a primeira "sec" e a inerte ("Open") e fica de fora.
      int blocoBloqueado = (S.resp.nBlocos > 0 && S.resp.blocos[0].tipo == SENSE_B_ACAO &&
                            S.resp.blocos[0].acaoBloqueada);
      int primSec = blocoBloqueado ? primeiroPillIdx(&S.resp.blocos[0]) : -1;
      for (int i = 0; i < S.nTargs; i++) {
        if (S.targs[i].tipo == TARG_ACAO_SEC && S.targs[i].id[0] &&
            strcmp(S.targs[i].id, "no") &&
            !(primSec >= 0 && S.targs[i].idx == primSec)) {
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
  } else if (S.est != SENSE_EST_PENSANDO && oldFocusedTipo != TARG_NENHUM) {
    int achou = -1;
    // z0ztCB: as pilulas "pill:sec" de um mesmo bloco dividem o MESMO id —
    // so o idx de fatos distingue "Open" de "Alert me when there's a source".
    // O casamento por id sozinho sempre grudava na primeira pilula e o foco
    // esperado nunca sobrevivia a reconstrucao dos alvos.
    if (oldFocusedId[0]) {
      for (int i = 0; i < S.nTargs; i++) {
        if (S.targs[i].tipo == oldFocusedTipo && S.targs[i].idx == oldFocusedIdx &&
            !strcmp(S.targs[i].id, oldFocusedId)) {
          achou = i;
          break;
        }
      }
      if (achou < 0) {
        for (int i = 0; i < S.nTargs; i++) {
          if (S.targs[i].tipo == oldFocusedTipo && !strcmp(S.targs[i].id, oldFocusedId)) {
            achou = i;
            break;
          }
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

  if (t->tipo == TARG_CANCELAR) {
    senseacao_cancelar();
    S.est = senseacao_estado(&S.resp);
    construirTargets(0.0f);
    garantirFocoValido();
    return;
  }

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
    for (int i = 0; i < S.nTargs; i++) {
      if (S.targs[i].tipo == TARG_MIX_DESFAZER) { S.foco = i; break; }
    }
    garantirFocoValido();
    return;
  }
  if (t->tipo == TARG_MIX_DESFAZER) {
    senseacao_mix_desfazer_fixar();
    S.est = senseacao_estado(&S.resp);
    S.ultimaGenFoco = S.resp.geracao;
    construirTargets(0.0f);
    for (int i = 0; i < S.nTargs; i++) {
      if (S.targs[i].tipo == TARG_MIX_FIXAR) { S.foco = i; break; }
    }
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
  if (t->tipo == TARG_TENTAR) {
    if (S.frase[0]) submeterFrase(S.frase);
    return;
  }
  if (t->tipo == TARG_VER_SAUDE) {
    copiarTxtUi(S.pedTela, sizeof S.pedTela, "diagnostico");
    senseui_fechar();
    return;
  }
  if (t->tipo == TARG_ACAO_SEC) {
    // Acoes secundarias de leitura (ex.: "Voltar à resposta", "Avisar quando
    // tiver fonte") mantem a cena; a de undo reexecuta o fluxo do Desfazer.
    if (!strcmp(t->id, "desfazer-voltar") && senseacao_desfazer()) {
      S.est = senseacao_estado(&S.resp);
      construirTargets(0.0f);
    }
    // V0kx8c/padeP: "See other sources" e acao de verdade — submete o pedido
    // de continuacao pela MESMA via dos chips de sugestao (o motor resolve a
    // busca alternativa de fontes localmente ou no servidor) e a cena passa
    // a acompanhar a geracao nova, com o foco no alvo valido da transicao.
    if (!strcmp(t->id, "sec") && t->idx >= 0 && t->idx < SENSE_FATOS_MAX) {
      int blocoDiag = -1;
      for (int b = 0; b < S.resp.nBlocos; b++)
        if (S.resp.blocos[b].tipo == SENSE_B_DIAG) { blocoDiag = b; break; }
      if (blocoDiag >= 0) {
        const SenseBloco *bl = &S.resp.blocos[blocoDiag];
        if (t->idx < bl->nFatos && !strcmp(bl->fatos[t->idx][0], "pill:sec")) {
          submeterFrase(i18n("mostrar outras fontes"));
        }
      }
    }
    garantirFocoValido();
    return;
  }
  if (t->tipo == TARG_PERGUNTA || t->tipo == TARG_PERGUNTA_PULAR) {
    // A motor de pergunta guiada ainda nao existe no backend: o cartao so
    // recebe foco nesta iteracao do layout.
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

  if (S.est == SENSE_EST_PENSANDO && e->type == SDL_TEXTINPUT) return;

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

#ifdef NV_SHOT_HOOKS
static SenseResposta shotRespFixa;
static int shotRespFixaAtiva;
#endif

void senseui_atualizar(float dt, Uint32 agora) {
  (void)agora;
  int red = ajustes_animacoes_reduzidas();
  float alvoA = S.aberta ? 1.0f : 0.0f;
  if (red) {
    float step = dt / ((float)NV_MOTION_FADE_REDUCED_MS * 0.001f);
    if (S.aberta) { S.alpha += step; if (S.alpha > 1.0f) S.alpha = 1.0f; }
    else { S.alpha -= step; if (S.alpha < 0.0f) S.alpha = 0.0f; }
  } else {
    S.alpha = anim_mola(S.alpha, alvoA, dt, 16.0f);
  }
  if (!S.aberta && S.alpha < 0.01f) { S.alpha = 0.0f; S.dotAlpha = 0.0f; return; }

  if (!red)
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
#ifdef NV_SHOT_HOOKS
  if (shotRespFixaAtiva && S.est != SENSE_EST_PRONTO) {
    // Pensando/Erro fabricados: senseacao_estado esvazia a resposta fora do
    // PRONTO; a copia fixa devolve fala/legendas para a cena da captura.
    S.resp = shotRespFixa;
  }
#endif
  if (S.est == SENSE_EST_PRONTO && (prevEst != SENSE_EST_PRONTO || S.resp.geracao != S.ultimaGenPronta)) {
    S.ultimaGenPronta = S.resp.geracao;
    char navAlvo[48] = "";
    if (senseacao_consumir_navegacao(navAlvo, sizeof navAlvo)) {
      if (!strcmp(navAlvo, "central")) S.pediuCentral = 1;
      else copiarTxtUi(S.pedTela, sizeof S.pedTela, navAlvo);
    }
  }

  // Pontilhado elV7Z: ativo so em Ouvindo e Pensando; some em 320 ms no Pronto (120 ms reduzido).
  {
    int pontosAtivos = (S.ouvindo || S.est == SENSE_EST_PENSANDO);
    float fadeS = red ? ((float)NV_MOTION_FADE_REDUCED_MS * 0.001f) : 0.32f;
    float riseS = red ? ((float)NV_MOTION_FADE_REDUCED_MS * 0.001f) : 0.22f;
    if (pontosAtivos) {
      S.dotAlpha += dt / riseS;
      if (S.dotAlpha > 1.0f) S.dotAlpha = 1.0f;
    } else {
      S.dotAlpha -= dt / fadeS;
      if (S.dotAlpha < 0.0f) S.dotAlpha = 0.0f;
    }
  }

  S.scrollY = red ? S.scrollAlvo : anim_mola(S.scrollY, S.scrollAlvo, dt, 14.0f);
  construirTargets(dt);
  // xC9fh: entrando no erro o foco nasce no Tentar de novo (esperado do spec).
  if (prevEst != SENSE_EST_ERRO && S.est == SENSE_EST_ERRO) {
    for (int i = 0; i < S.nTargs; i++) {
      if (S.targs[i].tipo == TARG_TENTAR) {
        S.foco = i;
        for (int j = 0; j < SUI_TARG_MAX; j++)
          S.animTarg[j] = (j == i) ? 1.0f : 0.0f;
        break;
      }
    }
  }
}

// ------------------------------------------------------------ desenho --------
// Lavagem prismatica O1-M1: assada em 320x180 (passes <= 2), recortada dentro do palco sem vazar 1 px.
static void desenharAuroraTopo(GfxRect stage, float a, Uint32 agora) {
  static GfxMini lavagem;
  static int assadoRed = -1;
  static int assadoPasso = -1;
  int red = ajustes_animacoes_reduzidas();
  int passo = red ? 0 : (int)((agora / 66u) % 180u);
  // unHGa/O1-M1: a lavagem da aurora e o pontilhado obedecem a MESMA regra —
  // nada renderiza abaixo da borda arredondada do painel, mesmo no estado
  // compacto de Ouvindo (192 px). Antes o recorte fixo de 340 px deixava a
  // neblina da aurora vazar ~150 px para fora do painel compacto.
  float washH = stage.h - 2.0f;
  if (washH > 340.0f) washH = 340.0f;
  if (washH < 8.0f) washH = 8.0f;
  GfxRecorteAnt ant = gfx_recorte_dentro(stage.x + 1.0f, stage.y + 1.0f, stage.w - 2.0f, washH);
  S.washPasses = 0;

  if (!gfx_mini_ativo() && gfx_mini_alvo(&lavagem, 320, 180)) {
    if (!lavagem.tex || assadoRed != red || assadoPasso != passo) {
      float t = red ? 0.0f : ((float)passo / 180.0f) * 6.2831853f;
      float cx1 = 320.0f * (0.26f + 0.10f * sinf(t));
      float cx2 = 320.0f * (0.56f + 0.08f * cosf(t * 0.8f));
      float cx3 = 320.0f * (0.82f + 0.08f * sinf(t * 1.1f));
      GfxRect alvo = { 0.0f, 0.0f, 320.0f, 180.0f };
      gfx_mini_comecar(&lavagem, 0.0f, 0.0f, 1.0f);
      gfx_luz_canto(alvo, 0.0f, cx1, 14.0f, 175.0f, GFX_TOK_RGB(NV_C_SENSE_CYAN), 0.30f);
      gfx_luz_canto(alvo, 0.0f, cx2, 18.0f, 195.0f, GFX_TOK_RGB(NV_C_SENSE_BLUE), 0.28f);
      gfx_luz_canto(alvo, 0.0f, cx3, 24.0f, 185.0f, GFX_TOK_RGB(NV_C_SENSE_VIOLET), 0.34f);
      gfx_luz_canto(alvo, 0.0f, 224.0f, 10.0f, 140.0f, GFX_TOK_RGB(NV_C_SENSE_MAGENTA), 0.18f);
      gfx_mini_terminar();
      assadoRed = red;
      assadoPasso = passo;
    }
    gfx_mini_desenhar(&lavagem, (GfxRect){ stage.x, stage.y, stage.w, washH }, (float)NV_R_PANEL_LG, 0.88f * a);
    S.washPasses = 1;
  } else {
    gfx_luz_canto(stage, normR((float)NV_R_PANEL_LG, stage.h), stage.w * 0.30f, -18.0f, 480.0f,
                  GFX_TOK_RGB(NV_C_SENSE_CYAN), 0.22f * a);
    gfx_luz_canto(stage, normR((float)NV_R_PANEL_LG, stage.h), stage.w * 0.72f, -18.0f, 480.0f,
                  GFX_TOK_RGB(NV_C_SENSE_VIOLET), 0.22f * a);
    S.washPasses = 2;
  }

  // Fita prismatica superior com 4 tokens sense-* em 1 passada (GFX_GRAD4)
  {
    static const float POS[4] = { 0.0f, 0.33f, 0.67f, 1.0f };
    static const unsigned COR[4] = {
      NV_C_SENSE_CYAN, NV_C_SENSE_BLUE, NV_C_SENSE_VIOLET, NV_C_SENSE_MAGENTA
    };
    gfx_degrade((GfxRect){ stage.x + 28.0f, stage.y + 1.0f, stage.w - 56.0f, 4.0f },
                2.0f, 1, 4, POS, COR);
  }
  gfx_recorte_voltar(ant);
}

// Pontilhado elV7Z: sempre atras de cartoes e texto, so em Ouvindo/Pensando, parado no reduzido.
// O recorte acompanha a altura REAL do palco — a matriz nunca vaza abaixo da
// borda arredondada do painel compacto do Ouvindo (unHGa): cada centro de
// ponto fora da faixa util conta em S.dotOverflow, medido pelas capturas.
static void desenharPontilhadoElV7Z(GfxRect stage, float dotA, float a, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  float level = red ? 0.40f : ((st_nivel && S.ouvindo) ? (0.35f + st_nivel() * 0.65f)
               : (0.45f + 0.25f * sinf((float)agora * 0.0045f)));
  float eff = dotA * a;
  float hClip = stage.h - 4.0f;
  int overflow = 0;
  if (eff <= 0.01f) { S.dotOverflow = 0; return; }
  if (hClip < 8.0f) hClip = 8.0f;
  // unHGa: a tesoura (scissor) e dura — nenhum pixel passa de clipFundo, que
  // fica 2 px DENTRO da borda inferior do painel. O overflow mede o que de
  // fato renderiza alem da borda: zero por construcao, e qualquer regressao
  // no recorte volta a contar aqui (alem do scan de pixels do harness).
  float clipFundo = stage.y + 2.0f + hClip;
  float painelFundo = stage.y + stage.h - 1.0f;

  GfxRecorteAnt ant = gfx_recorte_dentro(stage.x + 2.0f, stage.y + 2.0f, stage.w - 4.0f, hClip);
  for (int row = 0; row < 12; row++) {
    for (int col = 0; col < 58; col++) {
      float x = 20.0f + (float)col * 25.0f + (float)(row & 1) * 12.0f;
      float y = 16.0f + (float)row * 22.0f;
      float dx = 0.0f;
      if (x < 78.0f) dx = 78.0f - x;
      else if (x > stage.w - 78.0f) dx = x - (stage.w - 78.0f);
      float dy = y - 132.0f;
      float dist = sqrtf(dx * dx + dy * dy) - 36.0f;
      if (dist < 0.0f || dist > 110.0f) continue;
      float density = expf(-dist / 52.0f);
      unsigned h = (unsigned)(col * 2654435761u ^ row * 2246822519u);
      float frac = (float)(h & 1023u) / 1024.0f;
      if (frac >= density) continue;
      float diam = 2.8f + 1.2f * level + 0.4f * density;
      float fundoDot = stage.y + y + diam * 0.5f;
      if (fundoDot > clipFundo) fundoDot = clipFundo;
      if (fundoDot > painelFundo) overflow++;
      float alpha = (0.24f + 0.56f * level) * (0.50f + 0.50f * density) * eff;
      unsigned tok = (col < 20) ? NV_C_SENSE_VIOLET : ((col < 40) ? NV_C_SENSE_MAGENTA : NV_C_SENSE_CYAN);
      gfx_cor((GfxRect){ stage.x + x - diam * 0.5f, stage.y + y - diam * 0.5f, diam, diam },
              0.5f, GFX_TOK_RGB(tok), alpha);
    }
  }
  gfx_recorte_voltar(ant);
  S.dotOverflow = overflow;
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
  if (bl->acaoTipo == SENSE_AC_DIAGNOSTICAR) return FT_SENSE_DIAG_TITULO;
  if (bl->acaoTipo == SENSE_AC_ABRIR_TELA) return FT_SENSE_OV_ABRIR;
  return "Falhou";
}

// Cartaz de grade (TITULOS/MIX): capa 200x300 sem vidro proprio, titulo e
// meta embaixo — o foco e o anel branco da prancha, fora da capa.
// O titulo sai em UMA linha com reticencias, como nas pranchas Ltnmh/xL4PF:
// um titulo de 2 linhas empurraria a linha de meta para dentro das pilulas
// do rodape — e o orcamento vertical do bloco e fixo.
static void desenharPosterGrade(const SenseTitulo *st, GfxRect r, float foco, float a) {
  GfxRect imgR = { r.x, r.y, r.w, SUIP_POST_H };
  GLuint tex = st->poster[0] ? tex_obter_larg(st->poster, imgR.w) : 0;
  float ar = 0.0f, ag = 0.0f, ab = 0.0f;
  ajustes_acento(&ar, &ag, &ab);

  if (tex) {
    gfx_rect(imgR, tex, GFX_CARD, foco, 0.0f, 0.0f, normR(16.0f, imgR.h), 1.0f, 1, 1, a);
  } else {
    gfx_cor(imgR, normR(16.0f, imgR.h), GFX_TOK_RGB(NV_C_SOLID_INFO), 0.94f * a);
    gfx_luz_canto(imgR, normR(16.0f, imgR.h), 30.0f, 30.0f, 140.0f,
                  GFX_TOK_RGB(NV_C_SENSE_BLUE), 0.18f * a);
  }
  if (foco > 0.05f) {
    gfx_anel(imgR, normR(16.0f, imgR.h), 3.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.95f * foco * a);
  }

  // Ltnmh/Z01Irc/D8S0lj/xL4PF: o slot do titulo e SEMPRE de 2 linhas (como no
  // ref) — assim a linha de meta nasce na mesma coordenada em todos os cards
  // e nunca e empurrada para dentro da borda superior dos botoes do rodape
  // quando um titulo quebra em 2 linhas.
  txt_bloco_corta_bruto(TXT_PAPEL_CAPTION_STRONG, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY),
                        r.x + 2.0f, r.y + imgR.h + 12.0f, r.w - 4.0f, 20.0f, a, 2);
  {
    const char *sub = st->motivo[0] ? st->motivo : (st->ano[0] ? st->ano : "");
    if (sub[0]) {
      float sy = r.y + imgR.h + 12.0f + 2.0f * 20.0f + 6.0f;
      txt_bloco_corta_bruto(TXT_PAPEL_CAPTION, sub, GFX_TOK_BYTES(NV_C_GLASS_MUT),
                            r.x + 2.0f, sy, r.w - 4.0f, 18.0f, a * 0.92f, 1);
    }
  }
}

// Pilula de vidro com glifo de brilho Sense a esquerda (chips de sugestao
// das pranchas trazem a marquinha); primaria preenche com o acento.
static void desenharPilhaVidro(GfxRect r, const char *rotulo, int ehChaveI18n,
                               float foco, float a, int primaria, int brilho) {
  float ar = 0.0f, ag = 0.0f, ab = 0.0f;
  float tintaAcento = ajustes_acento_tinta(&ar, &ag, &ab);
  int usarAcento = primaria;
  float rp = 0.5f;
  float tx = r.x + 24.0f;

  if (usarAcento) {
    float fillA = (foco > 0.05f) ? (0.94f * a) : (0.88f * a);
    gfx_cor(r, rp, ar, ag, ab, fillA);
    if (foco > 0.05f) gfx_anel(r, rp, 2.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.92f * foco * a);
  } else {
    corTok(r, rp, NV_C_GLASS_CHIP, 1.35f * a);
    anelTok(r, rp, 1.0f, NV_C_GLASS_DIVIDER, 1.60f * a);
    if (foco > 0.05f) gfx_anel(r, rp, 2.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.92f * foco * a);
  }

  if (brilho) {
    float gx = r.x + 20.0f;
    gfx_cor((GfxRect){ gx, r.y + r.h * 0.5f - 7.0f, 14.0f, 14.0f }, 0.5f,
            GFX_TOK_RGB(NV_C_SENSE_CYAN), 0.95f * a);
    gfx_luz_canto((GfxRect){ gx - 6.0f, r.y + r.h * 0.5f - 13.0f, 26.0f, 26.0f }, 0.5f,
                  12.0f, 12.0f, 16.0f, GFX_TOK_RGB(NV_C_SENSE_MAGENTA), 0.55f * a);
    tx = gx + 24.0f;
  }

  int tr, tg, tb;
  if (usarAcento) {
    float luma = 0.2126f * ar + 0.7152f * ag + 0.0722f * ab;
    if (luma < 0.65f) {
      tr = (int)((NV_C_ACCENT_INK >> 24) & 255u);
      tg = (int)((NV_C_ACCENT_INK >> 16) & 255u);
      tb = (int)((NV_C_ACCENT_INK >> 8) & 255u);
    } else {
      int iv = (int)(tintaAcento * 255.0f + 0.5f);
      tr = tg = tb = iv;
    }
  } else {
    tr = (int)((NV_C_GLASS_FG >> 24) & 255u);
    tg = (int)((NV_C_GLASS_FG >> 16) & 255u);
    tb = (int)((NV_C_GLASS_FG >> 8) & 255u);
  }
  {
    float maxW = r.x + r.w - tx - 20.0f;
    if (maxW < 16.0f) maxW = 16.0f;
    TxtLinha tl = ehChaveI18n
      ? txt_linha_corta(TXT_PAPEL_BODY_L, rotulo, tr, tg, tb, 255, maxW)
      : txt_linha_corta_bruta(TXT_PAPEL_BODY_L, rotulo ? rotulo : "", tr, tg, tb, 255, maxW);
    txt_desenhar_alpha(tl, tx, r.y + (r.h - tl.h) * 0.5f, a);
  }
}

// O chrome fixo do lado direito da barra: circulos de vidro (voltar a Home,
// ajustes do Sense), relogio e o avatar do perfil — decorativo nas capturas,
// fora da malha de foco.
static void desenharChromeDireita(float a) {
  float cy = SUI_BAR_PILL_Y + SUI_BAR_H * 0.5f;
  float x = SUI_X + SUI_W - 32.0f;
  // avatar do perfil ativo
  {
    const char *nome = NULL;
    const ContaPerfil *cp = perfis_item_ativo();
    if (cp && cp->nome[0]) nome = cp->nome;
    char ini[4] = "M";
    if (nome) { ini[0] = nome[0]; ini[1] = 0; }
    float d = 34.0f;
    x -= d;
    gfx_cor((GfxRect){ x, cy - d * 0.5f, d, d }, 0.5f, GFX_TOK_RGB(NV_C_PROFILE_1), 0.9f * a);
    TxtLinha ti = txt_linha_bruta(TXT_PAPEL_CAPTION_STRONG, ini, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    txt_desenhar_alpha(ti, x + (d - ti.w) * 0.5f, cy - ti.h * 0.5f, a);
    x -= 10.0f;
  }
  // relogio
  {
    time_t agoraSeg = time(NULL);
    struct tm tmv;
    char hora[8] = "20:14";
#ifdef NV_SHOT_HOOKS
    if (S.shotHoraFixa[0]) copiarTxtUi(hora, sizeof hora, S.shotHoraFixa);
    else
#endif
#if defined(_WIN32)
    if (localtime_s(&tmv, &agoraSeg) == 0) snprintf(hora, sizeof hora, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
#else
    if (localtime_r(&agoraSeg, &tmv)) snprintf(hora, sizeof hora, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
#endif
    TxtLinha th = txt_linha_bruta(TXT_PAPEL_BODY_L, hora, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    x -= th.w;
    txt_desenhar_alpha(th, x, cy - th.h * 0.5f, a);
    x -= 18.0f;
  }
  // circulo de ajustes do Sense (tres tracos)
  {
    float d = 44.0f;
    x -= d;
    corTok((GfxRect){ x, cy - d * 0.5f, d, d }, 0.5f, NV_C_GLASS_CHIP, 1.4f * a);
    for (int i = 0; i < 3; i++) {
      gfx_cor((GfxRect){ x + 12.0f, cy - 7.0f + (float)i * 7.0f, 20.0f, 2.5f }, 0.5f,
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.85f * a);
      gfx_cor((GfxRect){ x + 12.0f + (float)(i % 2) * 9.0f, cy - 9.0f + (float)i * 7.0f, 6.0f, 6.0f }, 0.5f,
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.85f * a);
    }
    x -= 10.0f;
  }
  // circulo voltar a Home (seta para cima)
  {
    float d = 50.0f;
    x -= d;
    corTok((GfxRect){ x, cy - d * 0.5f, d, d }, 0.5f, NV_C_GLASS_CHIP, 1.4f * a);
    float ax = x + d * 0.5f, ay = cy;
    gfx_cor((GfxRect){ ax - 1.5f, ay - 8.0f, 3.0f, 16.0f }, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.9f * a);
    // hastes da seta
    for (int i = 0; i < 5; i++) {
      gfx_cor((GfxRect){ ax - 2.5f - (float)i, ay - 6.0f + (float)i, 2.5f, 2.5f }, 0.5f,
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.9f * a);
      gfx_cor((GfxRect){ ax + (float)i, ay - 6.0f + (float)i, 2.5f, 2.5f }, 0.5f,
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.9f * a);
    }
  }
}

// A pilula da frase com o glifo vivo — em Ouvindo estica e ganha o anel
// cyan de microfone ativo e as ondas de voz dentro.
static void desenharPilhaFrase(float a, Uint32 agora) {
  float wIn = S.inputW > 10.0f ? S.inputW : larguraPilhaFrase();
  GfxRect r = { SUI_X + 32.0f, SUI_BAR_PILL_Y, wIn, SUI_BAR_H };
  float rp = 0.5f;

  corTok(r, rp, NV_C_GLASS_CHIP, 1.4f * a);
  if (S.ouvindo)
    gfx_anel(r, rp, 2.0f, GFX_TOK_RGB(NV_C_SENSE_CYAN), 0.85f * a);
  else
    anelTok(r, rp, 1.0f, NV_C_GLASS_DIVIDER, 1.7f * a);
  if (!S.ouvindo && S.est != SENSE_EST_PENSANDO && S.foco >= 0 && S.foco < S.nTargs &&
      S.targs[S.foco].tipo == TARG_INPUT)
    gfx_anel(r, rp, 2.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.85f * a);

  // glifo vivo Sense
  unsigned corGlifo = farolilha_sense_rgb(
    S.est == SENSE_EST_PENSANDO ? FAROLILHA_SENSE_PENSANDO
    : S.est == SENSE_EST_PRONTO ? FAROLILHA_SENSE_PRONTO
    : FAROLILHA_SENSE_OUVINDO);
  float gx = r.x + 14.0f, gy = r.y + r.h * 0.5f;
  gfx_cor((GfxRect){ gx, gy - 11.0f, 22.0f, 22.0f }, 0.5f, GFX_RGB_NORMALIZADO(corGlifo), a);
  gfx_luz_canto((GfxRect){ gx - 8.0f, gy - 19.0f, 38.0f, 38.0f }, 0.5f,
                16.0f, 16.0f, 22.0f, GFX_TOK_RGB(NV_C_SENSE_MAGENTA), 0.6f * a);
  if (S.ouvindo) desenharOndasVoz(gx + 30.0f, gy, a, agora);

  const char *visTexto = S.frase[0] ? S.frase : (S.parcial[0] ? S.parcial : NULL);
  // unHGa: o texto nasce depois das 5 ondas de voz com respiro real — sem
  // folga aqui o 5º ponto rosa colide com a primeira letra.
  float textX = gx + (S.ouvindo ? 90.0f : 40.0f);
  float textMaxW = r.x + r.w - textX - 20.0f;
  if (visTexto) {
    TxtLinha tv = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, visTexto, 245, 247, 252, 255, textMaxW);
    txt_desenhar_alpha(tv, textX, r.y + (r.h - tv.h) * 0.5f, a);
  } else {
    const char *ph = S.ouvindo ? FT_SENSE_OV_OUVINDO : FT_SENSE_OV_PRONTO;
    TxtLinha tp = txt_linha_corta(TXT_PAPEL_BODY_L, ph, 165, 172, 188, 255, textMaxW);
    txt_desenhar_alpha(tp, textX, r.y + (r.h - tp.h) * 0.5f, a * 0.9f);
  }

  if (S.ouvindo) {
    // bolha do microfone no fim da pilula
    float d = 44.0f;
    float mx = r.x + r.w - d - 12.0f;
    gfx_cor((GfxRect){ mx, r.y + (r.h - d) * 0.5f, d, d }, 0.5f,
            GFX_TOK_RGB(NV_C_GLASS_BG), 0.9f * a);
    gfx_cor((GfxRect){ mx + d * 0.5f - 4.0f, r.y + r.h * 0.5f - 9.0f, 8.0f, 14.0f }, 0.5f,
            GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.9f * a);
    gfx_cor((GfxRect){ mx + d * 0.5f - 7.0f, r.y + r.h * 0.5f + 4.0f, 14.0f, 3.0f }, 0.5f,
            GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.9f * a);
  }

  // foco de verdade no alvo
  for (int i = 0; i < S.nTargs; i++) {
    if (S.targs[i].tipo == TARG_INPUT) {
      ponteiro_alvo(r.x, r.y, r.w, r.h, focarPonteiro, ativarPonteiro, i, 0);
      break;
    }
  }
}

// ---------------- desenho das cenas de conteudo ----------------

// Titulo grande da cena (28/700 branco), sempre no mesmo ponto.
static void desenharTituloCena(const char *titulo, float a) {
  if (!titulo || !titulo[0]) return;
  // Diagnostico usa a manchete Display das pranchas (V0kx8c/wQKcx).
  TxtEstilo papel = (S.resp.nBlocos > 0 && S.resp.blocos[0].tipo == SENSE_B_DIAG)
                    ? TXT_PAPEL_DISPLAY : TXT_PAPEL_TITLE;
  TxtLinha tt = txt_linha_corta_bruta(papel, titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, SUI_CONT_W - 130.0f);
  txt_desenhar_alpha(tt, SUI_X + SUI_PAD_X, SUI_CONT_Y, a);
}

static void desenharPaginaAoLadoTitulo(float a) {
  int pagTot = senseacao_pagina_total();
  if (pagTot <= 1) return;
  char pagBuf[64];
  snprintf(pagBuf, sizeof pagBuf, i18n("%d de %d"),
           senseacao_pagina_atual() + 1, pagTot);
  TxtLinha pt = txt_linha_bruta(TXT_PAPEL_CAPTION, pagBuf, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255);
  TxtLinha tt = txt_linha_bruta(TXT_PAPEL_TITLE, tituloCena(), 0, 0, 0, 0);
  txt_desenhar_alpha(pt, SUI_X + SUI_PAD_X + tt.w + 24.0f, SUI_CONT_Y + 12.0f, a);
}

// Foco circular de avatar (anel de acento fora, como nos trilhos).
static void anelFocoRedondo(GfxRect r, float f, float a) {
  float ar = 0.0f, ag = 0.0f, ab = 0.0f;
  ajustes_acento(&ar, &ag, &ab);
  if (f > 0.05f) gfx_anel_fora(r, 0.5f, 3.0f, (float)NV_FOCUS_RING_W, ar, ag, ab, f * a);
}

static int acaoTemPartSessao(const SenseBloco *bl) {
  for (int k = 0; k < bl->nFatos; k++)
    if (!strncmp(bl->fatos[k][0], "part:", 5)) return 1;
  return 0;
}

// indice (em fatos) da primeira pilula declarada do bloco — ela e a
// primaria no hero; as demais sao vidro.
static int primeiroPillIdx(const SenseBloco *bl) {
  for (int k = 0; k < bl->nFatos; k++)
    if (!strncmp(bl->fatos[k][0], "pill:", 5)) return k;
  return -1;
}

static void desenharCenaAcao(const SenseBloco *bl, float curY, float a) {
  int hero = acaoEHero(bl);
  int sessao = !hero && bl->acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(bl);
  if (sessao) {
    // W9f8qA: circulos dos participantes + nomes no lugar do cabecalho
    // repetido — os circulos ocupam a faixa do titulo da cena.
    static const unsigned PART_CORES[6] = {
      NV_C_PROFILE_1, NV_C_PROFILE_2, NV_C_PROFILE_3,
      NV_C_PROFILE_4, NV_C_PROFILE_5, NV_C_PROFILE_6
    };
    float px = SUI_X + SUI_PAD_X;
    float py = curY + 18.0f;
    int nPart = 0;
    for (int k = 0; k < bl->nFatos && nPart < 6; k++) {
      if (strncmp(bl->fatos[k][0], "part:", 5)) continue;
      const char *txt = bl->fatos[k][1];
      char ini[4] = "?";
      if (txt[0]) { ini[0] = txt[0]; ini[1] = 0; }
      float d = 42.0f;
      unsigned corAv = PART_CORES[nPart % 6];
      GfxRect av = { px, py - d * 0.5f, d, d };
      gfx_cor(av, 0.5f, GFX_TOK_RGB(corAv), 0.9f * a);
      TxtLinha ti = txt_linha_bruta(TXT_PAPEL_BODY_L, ini, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      txt_desenhar_alpha(ti, av.x + (av.w - ti.w) * 0.5f, av.y + (av.h - ti.h) * 0.5f, a);
      px += d + 10.0f;
      nPart++;
    }
    if (bl->acaoResumo[0]) {
      TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bl->acaoResumo,
                                          GFX_TOK_BYTES(NV_C_GLASS_MUT), 255, SUI_CONT_W - px + SUI_X - SUI_PAD_X - 8.0f);
      txt_desenhar_alpha(ts, px + 4.0f, py - ts.h * 0.5f, a * 0.95f);
    }
    // a manchete da cena (a fala) sai abaixo da fileira de participantes,
    // com o respiro das pranchas (W9f8qA).
    if (S.resp.fala[0]) {
      TxtLinha tm = txt_linha_corta_bruta(TXT_PAPEL_TITLE, S.resp.fala,
                                          GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, SUI_CONT_W - 40.0f);
      txt_desenhar_alpha(tm, SUI_X + SUI_PAD_X, curY + 56.0f, a);
    }
  }
  if (hero) {
    // WKvNe: nome do titulo em Display, linha de apoio, barra de progresso
    // e as pilulas de acao.
    TxtLinha th = txt_linha_corta_bruta(TXT_PAPEL_DISPLAY, bl->cabecalho, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, SUI_CONT_W - 40.0f);
    txt_desenhar_alpha(th, SUI_X + SUI_PAD_X, curY - 2.0f, a);
    if (bl->acaoResumo[0]) {
      TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_BODY, bl->acaoResumo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, SUI_CONT_W - 40.0f);
      txt_desenhar_alpha(ts, SUI_X + SUI_PAD_X, curY + 58.0f, a);
    }
    // progresso: fatos[0][1] = "0..100" (so na variante retomar)
    if (acaoTemProgresso(bl)) {
      int pct = atoi(bl->fatos[0][1]);
      if (pct < 0) pct = 0;
      if (pct > 100) pct = 100;
      float bw = 520.0f;
      GfxRect trilha = { SUI_X + SUI_PAD_X, curY + 104.0f, bw, 6.0f };
      corTok(trilha, 0.5f, NV_C_GLASS_CHIP, 2.4f * a);
      if (pct > 0) {
        GfxRect fill = { trilha.x, trilha.y, bw * (float)pct / 100.0f, 6.0f };
        gfx_cor(fill, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.92f * a);
      }
    }
  } else {
    // Cartao compacto com selo de estado: Feito/Desfeito/Indisponivel ou a
    // acao generica — sem o vidro cheio das pranchas antigas.
    int desfeito = bl->acaoDesfeita || S.resp.undoDesfeito;
    int falhou = !bl->acaoExecutada && !bl->acaoDesfeita &&
                 bl->acaoTipo != SENSE_AC_RETOMAR_ADDON &&
                 bl->acaoTipo != SENSE_AC_AVALIAR_TV &&
                 bl->acaoTipo != SENSE_AC_DIAGNOSTICAR &&
                 bl->acaoTipo != SENSE_AC_ABRIR_TELA;
    unsigned stTok = bl->acaoBloqueada || falhou ? NV_C_STATUS_RED
                   : desfeito ? NV_C_AMBER
                   : bl->acaoExecutada ? NV_C_GREEN : NV_C_AMBER;
    if (!sessao) {
      (void)rotuloAcao;
      (void)stTok;
      if (!bl->acaoResumo[0] || !hero) {
        TxtLinha th = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, bl->cabecalho, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255,
                                            SUI_CONT_W - 400.0f);
        // a manchete da acao so sai quando difere da fala (que ja e o
        // titulo da cena) — nas pranchas feito/desfeito nada se repete.
        if (strcmp(bl->cabecalho, S.resp.fala))
          txt_desenhar_alpha(th, SUI_X + SUI_PAD_X + 26.0f, curY + 8.0f, a);
      }
      if (bl->acaoResumo[0]) {
        txt_bloco_corta_bruto(TXT_PAPEL_BODY, bl->acaoResumo, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                              SUI_X + SUI_PAD_X + 26.0f, curY + 46.0f, SUI_CONT_W - 80.0f,
                              26.0f, a, 2);
      }
      // G6MdXo: a nota de validade do desfazer fecha a cena de encerramento.
      if (bl->corpo[0]) {
        TxtLinha tn = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bl->corpo, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255,
                                            SUI_CONT_W - 80.0f);
        {
        float cyCap = curY + 154.0f;
        if (alturaAcaoResumo(bl) > 40.0f) cyCap += 30.0f;
        txt_desenhar_alpha(tn, SUI_X + SUI_PAD_X + 26.0f, cyCap, a * 0.95f);
      }
      }
    }
  }
  // Pilulas desta acao
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    float f = S.animTarg[i];
    if (t->tipo == TARG_DESFAZER && bl == &S.resp.blocos[0]) {
      desenharPilhaVidro(t->r, FT_SENSE_OV_DESFAZER, 1, f, a, 0, 0);
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_RETOMAR_ADDON && (t->idx == (int)(bl - S.resp.blocos))) {
      desenharPilhaVidro(t->r, FT_SENSE_SAUDE_RETOMAR, 1, f, a, 1, 0);
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_ACAO_NAV) {
      // o rotulo vem do fato "pill:nav" quando existe; senao, o Abrir padrao
      const char *navLbl = NULL;
      for (int k = 0; k < bl->nFatos; k++)
        if (!strcmp(bl->fatos[k][0], "pill:nav")) { navLbl = bl->fatos[k][1]; break; }
      int primNav = hero;
      if (navLbl && navLbl[0])
        desenharPilhaVidro(t->r, navLbl, 0, f, a, primNav, 0);
      else
        desenharPilhaVidro(t->r, FT_SENSE_OV_ABRIR, 1, f, a, primNav, 0);
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_ACAO_SEC && t->idx >= 0 && t->idx < bl->nFatos) {
      // No hero a primeira pilula e a acao primaria em acento (WKvNe/tNHPB).
      // z0ztCB: com a acao bloqueada a PRIMEIRA pilula secundaria ("Open")
      // e inerte — vidro esmaecido, nunca acento nem anel de foco cheio; o
      // foco util e a segunda ("Alert me when there's a source").
      int inerte = bl->acaoBloqueada && t->idx == primeiroPillIdx(bl);
      int prim = hero && t->idx == primeiroPillIdx(bl) && !bl->acaoBloqueada;
      float aPill = inerte ? a * 0.42f : a;
      float fPill = inerte ? 0.0f : f;
      desenharPilhaVidro(t->r, bl->fatos[t->idx][1], 0, fPill, aPill, prim, 0);
      registrarAlvoRecorte(i, t->r);
    }
  }
}

static void desenharCenaEscolha5(const SenseBloco *bl, float curY, float a) {
  (void)curY;
  (void)senseacao_escolha5_contagem();
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_E5_CARD) continue;
    int bIdx = t->idx >> 4;
    int ti = t->idx & 0xF;
    if (&S.resp.blocos[bIdx] != bl || ti >= bl->nTitulos) continue;
    const SenseTitulo *st = &bl->titulos[ti];
    int sel = senseacao_escolha5_selecionado(st->tipo, st->imdb);
    float f = S.animTarg[i];
    GfxRect post = { t->r.x + 24.0f, t->r.y, 120.0f, 180.0f };
    GLuint tex = st->poster[0] ? tex_obter_larg(st->poster, post.w) : 0;
    if (tex) gfx_rect(post, tex, GFX_CARD, f, 0.0f, 0.0f, normR(12.0f, post.h), 1.0f, 1, 1, a);
    else gfx_cor(post, normR(12.0f, post.h), 0.14f, 0.17f, 0.25f, 0.92f * a);
    if (sel) gfx_anel(post, normR(12.0f, post.h), 2.5f, 0.16f, 0.86f, 0.98f, 0.95f * a);
    else if (f > 0.05f) gfx_anel(post, normR(12.0f, post.h), 2.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.9f * f * a);
    txt_bloco_corta_bruto(TXT_PAPEL_BODY_L, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY),
                          t->r.x, t->r.y + 186.0f, t->r.w, 25.0f, a, 1);
    if (sel) {
      TxtLinha ts = txt_linha(TXT_PAPEL_MIN, FT_SENSE_SELECIONADO, 245, 250, 255, 255);
      GfxRect sb = { t->r.x + 24.0f, t->r.y + 180.0f - 34.0f, ts.w + 20.0f, 24.0f };
      gfx_cor(sb, 0.5f, 0.14f, 0.78f, 0.96f, 0.85f * a);
      txt_desenhar_alpha(ts, sb.x + 10.0f, sb.y + (sb.h - ts.h) * 0.5f, a);
    }
    registrarAlvoRecorte(i, t->r);
  }
}

static void desenharCenaSofa(float curY, float a) {
  static const unsigned SOFA_CORES[6] = {
    NV_C_PROFILE_1, NV_C_PROFILE_2, NV_C_PROFILE_3,
    NV_C_PROFILE_4, NV_C_PROFILE_5, NV_C_PROFILE_6
  };
  (void)senseacao_sofa_contagem();
  // subtitulo sob o titulo da cena: a instrucao da prancha (swGsx/o9z2A)
  {
    const char *subHdr = i18n("Marque quem está assistindo. O Sense procura o que todos vão gostar.");
    TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_BODY, subHdr, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, SUI_CONT_W);
    txt_desenhar_alpha(ts, SUI_X + SUI_PAD_X, curY + 36.0f, a);
  }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_SOFA_PERFIL) continue;
    int idxSlot = t->idx;
    int estSlot = 0, selSlot = 0, idx2 = 0;
    char nomeSlot[64], iniStr[4] = "?";
    int encontrou = 0;
    int ns = senseacao_sofa_slot_n();
    for (int s = 0; s < ns; s++) {
      if (senseacao_sofa_slot(s, &idx2, nomeSlot, sizeof nomeSlot, &estSlot, &selSlot) && idx2 == idxSlot) {
        encontrou = 1;
        break;
      }
    }
    if (!encontrou) continue;
    if (nomeSlot[0]) { iniStr[0] = nomeSlot[0]; iniStr[1] = 0; }
    int bloqueado = (estSlot == 2 || estSlot == 3 || estSlot == 5);
    unsigned corAv = SOFA_CORES[(idxSlot > 0 ? (idxSlot - 1) : 0) % 6];
    float f = S.animTarg[i];
    GfxRect av = { t->r.x, t->r.y, t->r.w, t->r.w };
    gfx_cor(av, 0.5f, GFX_TOK_RGB(corAv), (bloqueado ? 0.34f : 0.85f) * a);
    if (selSlot) gfx_anel(av, 0.5f, 3.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.95f * a);
    anelFocoRedondo(av, f, a);
    {
      TxtLinha ti = txt_linha_bruta(TXT_PAPEL_DISPLAY, iniStr, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY),
                                    bloqueado ? 130 : 255);
      txt_desenhar_alpha(ti, av.x + (av.w - ti.w) * 0.5f, av.y + (av.h - ti.h) * 0.5f, a);
      TxtLinha tn = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, nomeSlot, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY),
                                          bloqueado ? 140 : 255, t->r.w + 30.0f);
      txt_desenhar_alpha(tn, av.x + av.w * 0.5f - tn.w * 0.5f, av.y + av.h + 10.0f, a);
      const char *subTxt = estSlot == 2 ? i18n(FT_SENSE_SOFA_PROTEGIDO)
                         : estSlot == 3 ? i18n("Perfil infantil")
                         : estSlot == 5 ? i18n("Sem acesso no momento")
                         : estSlot == 4 ? i18n(FT_SENSE_SOFA_SEM_GOSTO)
                         : selSlot ? i18n(FT_SENSE_SELECIONADO) : "";
      if (subTxt[0]) {
        TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, subTxt, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255, t->r.w + 30.0f);
        txt_desenhar_alpha(ts, av.x + av.w * 0.5f - ts.w * 0.5f, av.y + av.h + 42.0f, a * 0.92f);
      }
    }
    registrarAlvoRecorte(i, t->r);
  }
}

static void desenharCenaTv(float curY, float a) {
  int nLin = senseacao_tv_linha_n();
  float ry = curY + 40.0f;
  for (int rIdx = 0; rIdx < nLin && rIdx < 8; rIdx++) {
    char nome[64], res[64], val[128], just[160];
    int est = 0;
    if (!senseacao_tv_linha(rIdx, nome, sizeof nome, res, sizeof res, val, sizeof val, just, sizeof just, &est))
      continue;
    TxtLinha tn = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, nome, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, 280.0f);
    txt_desenhar_alpha(tn, SUI_X + SUI_PAD_X + 24.0f, ry + 10.0f, a);
    TxtLinha tv = txt_linha_corta_bruta(TXT_PAPEL_BODY, val, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 430.0f);
    txt_desenhar_alpha(tv, SUI_X + SUI_PAD_X + 288.0f, ry + 12.0f, a);
    unsigned stTok = (est == 1) ? NV_C_GREEN : ((est == 2) ? NV_C_STATUS_RED : NV_C_GLASS_MUT);
    gfx_cor((GfxRect){ SUI_X + SUI_PAD_X + 760.0f, ry + 14.0f, 14.0f, 14.0f }, 0.5f,
            GFX_TOK_RGB(stTok), 0.9f * a);
    char stLine[300];
    snprintf(stLine, sizeof stLine, "%s · %s", res, just);
    TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, stLine, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255, 520.0f);
    txt_desenhar_alpha(ts, SUI_X + SUI_PAD_X + 786.0f, ry + 12.0f, a);
    ry += 64.0f;
  }
  // pacote de propostas
  {
    int nProp = senseacao_tv_proposta_n();
    if (nProp > 0) {
      float bh = 40.0f + (float)nProp * 28.0f + 92.0f;
      GfxRect box = { SUI_X + SUI_PAD_X, ry + 8.0f, SUI_CONT_W, bh - 14.0f };
      corTok(box, normR((float)NV_R_CARD, box.h), NV_C_GLASS_INFO, 2.2f * a);
      {
        // refs da TV: "Proposed package" antes de aplicar, "Package
        // applied" depois, "Applied history" no conflito e "re-checked"
        // quando a reversao ja saiu.
        int aplicadoTv = senseacao_tv_aplicado();
        int desfeitoTv = (S.resp.undoDesfeito) ? 1 : 0;
        const char *corpoTv = "";
        for (int b = 0; b < S.resp.nBlocos; b++)
          if (S.resp.blocos[b].tipo == SENSE_B_TV) corpoTv = S.resp.blocos[b].corpo;
        int conflitoTv = (aplicadoTv && strstr(corpoTv, i18n(FT_SENSE_TV_CONFLITO)) != NULL);
        char pkgBuf[160];
        if (conflitoTv)
          snprintf(pkgBuf, sizeof pkgBuf,
                   i18n(nProp == 1 ? "Histórico aplicado · %d mudança (não é o ajuste atual)"
                                   : "Histórico aplicado · %d mudanças (não é o ajuste atual)"), nProp);
        else if (desfeitoTv)
          snprintf(pkgBuf, sizeof pkgBuf,
                   i18n(nProp == 1 ? "Pacote verificado agora · %d mudança, aplicadas juntas"
                                   : "Pacote verificado agora · %d mudanças, aplicadas juntas"), nProp);
        else if (aplicadoTv)
          snprintf(pkgBuf, sizeof pkgBuf,
                   i18n(nProp == 1 ? "Pacote aplicado · %d mudança"
                                   : "Pacote aplicado · %d mudanças"), nProp);
        else
          snprintf(pkgBuf, sizeof pkgBuf,
                   i18n(nProp == 1 ? "Pacote proposto · %d mudança, aplicadas juntas"
                                   : "Pacote proposto · %d mudanças, aplicadas juntas"), nProp);
        TxtLinha th = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, pkgBuf, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, box.w - 32.0f);
        txt_desenhar_alpha(th, box.x + 18.0f, box.y + 12.0f, a);
      }
      for (int pIdx = 0; pIdx < nProp; pIdx++) {
        char propLinha[220];
        if (senseacao_tv_proposta_linha(pIdx, propLinha, sizeof propLinha)) {
          TxtLinha pl = txt_linha_corta_bruta(TXT_PAPEL_BODY, propLinha, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, box.w - 32.0f);
          txt_desenhar_alpha(pl, box.x + 18.0f, box.y + 42.0f + (float)pIdx * 28.0f, a);
        }
      }
      // as pilulas Aplicar/Desfazer moram dentro do pacote
      for (int i = 0; i < S.nTargs; i++) {
        const SuiTarg *t = &S.targs[i];
        if (t->tipo != TARG_TV_APLICAR && t->tipo != TARG_TV_DESFAZER) continue;
        GfxRect rr = { box.x + 18.0f, box.y + box.h - 66.0f, t->r.w, t->r.h };
        desenharPilhaVidro(rr, t->tipo == TARG_TV_APLICAR ? FT_SENSE_TV_APLICAR : FT_SENSE_TV_DESFAZER_TUDO,
                           1, S.animTarg[i], a, 1, 0);
        registrarAlvoRecorte(i, rr);
      }
    } else {
      const SenseBloco *bl = NULL;
      for (int b = 0; b < S.resp.nBlocos; b++) if (S.resp.blocos[b].tipo == SENSE_B_TV) bl = &S.resp.blocos[b];
      if (bl && bl->corpo[0]) {
        TxtLinha tc = txt_linha_corta_bruta(TXT_PAPEL_BODY, bl->corpo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, SUI_CONT_W - 48.0f);
        txt_desenhar_alpha(tc, SUI_X + SUI_PAD_X + 24.0f, ry + 8.0f, a);
      }
    }
  }
}

static void desenharCenaMix(const SenseBloco *bl, float curY, float a) {
  (void)curY;
  int mAtivo = senseacao_mix_tipo();
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo == TARG_MIX_TIPO && (t->idx >> 4) == (int)(bl - S.resp.blocos)) {
      int m = t->idx & 0xF;
      float f = S.animTarg[i];
      int ativo = (m == mAtivo);
      desenharPilhaVidro(t->r, MIX_CHIP_ROTS[m], 1, f, a, ativo, 0);
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_MIX_CARD && (t->idx >> 4) == (int)(bl - S.resp.blocos)) {
      int ti = t->idx & 0xF;
      if (ti < bl->nTitulos) {
        GfxRect rr = { t->r.x, t->r.y, t->r.w, SUIP_POST_H + 76.0f };
        desenharPosterGrade(&bl->titulos[ti], rr, S.animTarg[i], a);
      }
      registrarAlvoRecorte(i, t->r);
    }
  }
}

static void desenharCenaPergunta(const SenseBloco *bl, float curY, float a) {
  // trilha de passos: acaoValor = "passo,total"
  int passo = 1, total = 3;
  if (bl->acaoValor[0]) sscanf(bl->acaoValor, "%d,%d", &passo, &total);
  if (total < 1) total = 3;
  {
    float dx = SUI_X + SUI_PAD_X;
    float dashY = curY - 66.0f;
    for (int i = 0; i < total; i++) {
      gfx_cor((GfxRect){ dx, dashY, 30.0f, 6.0f }, 0.5f,
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), (i < passo ? 0.95f : 0.25f) * a);
      dx += 40.0f;
    }
    char passoBuf[64];
    snprintf(passoBuf, sizeof passoBuf, i18n("Passo %d de %d"), passo, total);
    TxtLinha tp = txt_linha_bruta(TXT_PAPEL_CAPTION, passoBuf, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255);
    txt_desenhar_alpha(tp, dx + 12.0f, dashY + 3.0f - tp.h * 0.5f, a);
  }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_PERGUNTA) continue;
    int k = t->idx;
    float f = S.animTarg[i];
    float rp = normR(24.0f, t->r.h);
    corTok(t->r, rp, NV_C_GLASS_CHIP, 1.6f * a);
    if (f > 0.05f) {
      corTok(t->r, rp, NV_C_GLASS_SEG_ON, 0.55f * a);
      gfx_anel(t->r, rp, 2.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.92f * f * a);
    }
    if (k >= 0 && k < bl->nFatos) {
      TxtLinha tt = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, bl->fatos[k][0], GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, t->r.w - 40.0f);
      txt_desenhar_alpha(tt, t->r.x + 20.0f, t->r.y + 26.0f, a);
      if (bl->fatos[k][1][0]) {
        TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bl->fatos[k][1], GFX_TOK_BYTES(NV_C_GLASS_MUT), 255, t->r.w - 40.0f);
        txt_desenhar_alpha(ts, t->r.x + 20.0f, t->r.y + 62.0f, a * 0.92f);
      }
    }
    registrarAlvoRecorte(i, t->r);
  }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_PERGUNTA_PULAR) continue;
    desenharPilhaVidro(t->r, "Pular", 1, S.animTarg[i], a, 0, 0);
    registrarAlvoRecorte(i, t->r);
    // JJRj8: depois de pular, a nota "You skipped ..." sai sob a pilula.
    if (bl->corpo[0]) {
      TxtLinha tn = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bl->corpo,
                                          GFX_TOK_BYTES(NV_C_GLASS_MUT), 255, SUI_CONT_W - 40.0f);
      txt_desenhar_alpha(tn, t->r.x, t->r.y + t->r.h + 12.0f, a * 0.92f);
    }
  }
}

// Amostras do grafico de buffer: o bloco de diagnostico pode carregar a serie
// em fatos "chart:" (digitos, 0-9 por barra) e "pauses:" (indices separados
// por virgula). SEM a serie medida nao se inventa janela nenhuma: sintetizar
// 30 barras deterministicas rotuladas "30 s ago -> now" fingia medicao que
// nunca aconteceu — so entram no grafico as leituras que a sessao reportou
// de verdade (contrato do diagnostico). A leitura EV_BUFFER solta continua
// marcando a intensidade no quadro da esquerda, sem grafico.
static int diagTemEvBuffer(const SenseBloco *bl, int *pctOut) {
  if (!bl || bl->nFatos < 1) return 0;
  if (strncmp(bl->fatos[0][0], "EV_BUFFER", 9) != 0) return 0;
  if (pctOut) {
    const char *p = bl->fatos[0][0] + 9;
    int pct = atoi(p);
    if (pct < 5) pct = 38;
    if (pct > 100) pct = 100;
    *pctOut = pct;
  }
  return 1;
}

static int diagChartBarras(const SenseBloco *bl, int vals[30], int pauses[30]) {
  int n = 0;
  memset(pauses, 0, sizeof(int) * 30);
  for (int k = 1; k < bl->nFatos && n == 0; k++) {
    if (strncmp(bl->fatos[k][0], "chart:", 6) != 0) continue;
    const char *s = bl->fatos[k][0] + 6;
    while (*s && n < 30) {
      if (*s >= '0' && *s <= '9') {
        vals[n] = 10 + (*s - '0') * 10;
        if (vals[n] > 100) vals[n] = 100;
        n++;
      } else if (*s == '-') {
        vals[n++] = 0;
      }
      s++;
    }
  }
  if (n == 0) {
    return 0;
  } else {
    for (int k = 1; k < bl->nFatos; k++) {
      if (strncmp(bl->fatos[k][0], "pauses:", 7) != 0) continue;
      const char *s = bl->fatos[k][0] + 7;
      while (*s) {
        while (*s == ',' || *s == ' ') s++;
        int idx = atoi(s);
        if (idx >= 0 && idx < n) pauses[idx] = 1;
        while (*s >= '0' && *s <= '9') s++;
        if (*s != ',' && *s != ' ') break;
        if (*s) s++;
      }
    }
  }
  return n;
}

// padeP: grafico de barras EV_BUFFER — barras azuis, marcadores ambar de
// pausa "refill the buffer" e o eixo "30 s ago → now" das pranchas.
static void desenharGraficoBuffer(GfxRect box, const int *vals, const int *pauses, int n, float a) {
  corTok(box, normR((float)NV_R_CARD, box.h), NV_C_GLASS_CHIP, 1.6f * a);
  anelTok(box, normR((float)NV_R_CARD, box.h), 1.0f, NV_C_GLASS_DIVIDER, 1.4f * a);
  {
    TxtLinha tl = txt_linha(TXT_PAPEL_MIN, "Barra = leitura EV_BUFFER na chegada · vazio = sem leitura",
                          GFX_TOK_BYTES(NV_C_GLASS_MUT), 255);
    txt_desenhar_alpha(tl, box.x + 18.0f, box.y + 12.0f, a);
    TxtLinha tm = txt_linha(TXT_PAPEL_MIN, "pausa para encher a reserva",
                            GFX_TOK_BYTES(NV_C_AMBER), 255);
    float mx = box.x + box.w - tm.w - 44.0f;
    gfx_cor((GfxRect){ mx - 16.0f, box.y + 14.0f, 12.0f, 5.0f }, 0.5f, GFX_TOK_RGB(NV_C_AMBER), 0.95f * a);
    txt_desenhar_alpha(tm, mx, box.y + 10.0f, a);
  }
  float gx0 = box.x + 24.0f;
  float gx1 = box.x + box.w - 24.0f;
  float gy0 = box.y + 40.0f;
  float gy1 = box.y + box.h - 34.0f;
  // trilhas horizontais de referencia
  for (int tr = 1; tr <= 3; tr++) {
    float ty = gy0 + (gy1 - gy0) * (float)tr / 4.0f;
    corTok((GfxRect){ gx0, ty, gx1 - gx0, 1.0f }, 0.0f, NV_C_GLASS_DIVIDER, 2.0f * a);
  }
  if (n > 0) {
    float passo = (gx1 - gx0) / (float)n;
    float bw = passo * 0.58f;
    if (bw > 15.0f) bw = 15.0f;
    for (int i = 0; i < n; i++) {
      float bx = gx0 + (float)i * passo + (passo - bw) * 0.5f;
      if (vals[i] > 0) {
        float bh = (gy1 - gy0) * (float)vals[i] / 100.0f;
        if (bh < 3.0f) bh = 3.0f;
        // padeP: o raio do GFX_COR e fracao da ALTURA — 0.25 numa barra fina
        // e alta transformava o SDF em capsula vertical centralizada. Aqui
        // sao 2 px reais, limitados a um quarto da largura, com a base da
        // barra exatamente assentada em gy1.
        float raioBarra = normR(2.0f, bh);
        float raioMax = bw * 0.25f / bh;
        if (raioBarra > raioMax) raioBarra = raioMax;
        gfx_cor((GfxRect){ bx, gy1 - bh, bw, bh }, raioBarra, GFX_TOK_RGB(NV_C_SENSE_BLUE), 0.95f * a);
      }
      // Marca de pausa somente em slot vazio: nunca uma fita ambar colada sob
      // uma barra azul cheia. A marca ocupa os 4 px imediatamente acima da
      // linha de base (base comum em gy1), como nas pranchas.
      if (pauses[i] && vals[i] == 0) {
        gfx_cor((GfxRect){ bx, gy1 - 4.0f, bw, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_AMBER), 0.95f * a);
      }
    }
  }
  {
    TxtLinha t0 = txt_linha(TXT_PAPEL_MIN, "30 s atrás", GFX_TOK_BYTES(NV_C_GLASS_MUT), 255);
    txt_desenhar_alpha(t0, gx0, box.y + box.h - 22.0f, a);
    TxtLinha t1 = txt_linha(TXT_PAPEL_MIN, "agora", GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    txt_desenhar_alpha(t1, gx1 - t1.w, box.y + box.h - 22.0f, a);
  }
}

// V0kx8c/padeP/wQKcx: cadeia rede → resposta da fonte → reproducao, com o
// quadro da amostra na esquerda e, na direita, o grafico EV_BUFFER quando
// ha leitura — ou o aviso "sem grafico" quando nao ha sessao/amostra.
static void desenharCenaDiag(const SenseBloco *bl, float curY, float a) {
  float left = SUI_X + SUI_PAD_X;
  // wQKcx: respiro sob a manchete Display — sem ele o descendente do "y" de
  // "Nothing playing now: read-only check" raspa a borda superior do quadro.
  float top = curY + 24.0f;
  int evPct = 0;
  int temEv = diagTemEvBuffer(bl, &evPct);
  // coluna da amostra (esquerda): nivel/intensidade, valor curto e explicacao
  {
    if (temEv) {
      // padeP: com leitura EV_BUFFER o marcador mostra a intensidade ("Low")
      // em vez do tracinho orfao que so faz sentido sem amostra.
      const char *nivel = evPct < 50 ? "Reserva baixa" : "Reserva alta";
      TxtLinha tn = txt_linha(TXT_PAPEL_LABEL_S, nivel, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      txt_desenhar_alpha(tn, left + 4.0f, top - 2.0f, a);
    } else {
      gfx_cor((GfxRect){ left + 4.0f, top + 2.0f, 18.0f, 3.0f }, 0.5f,
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.9f * a);
    }
    TxtLinha tt = txt_linha_corta_bruta(TXT_PAPEL_BODY_L,
                                        bl->nFatos > 0 ? bl->fatos[0][0] : "",
                                        GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, 320.0f);
    if (tt.w > 0.5f) txt_desenhar_alpha(tt, left + 4.0f, top + 16.0f, a);
    if (bl->nFatos > 0 && bl->fatos[0][1][0]) {
      txt_bloco_bruto(TXT_PAPEL_CAPTION, bl->fatos[0][1], GFX_TOK_BYTES(NV_C_GLASS_MUT),
                      left + 4.0f, top + 52.0f, 310.0f, 22.0f, a, 4);
    }
  }
  {
    GfxRect box = { left + 380.0f, top - 8.0f, SUI_CONT_W - 380.0f, 176.0f };
    int vals[30], pauses[30];
    int nBars = diagChartBarras(bl, vals, pauses);
    if (nBars > 0) {
      desenharGraficoBuffer(box, vals, pauses, nBars, a);
    } else {
      corTok(box, normR((float)NV_R_CARD, box.h), NV_C_GLASS_CHIP, 1.6f * a);
      anelTok(box, normR((float)NV_R_CARD, box.h), 1.0f, NV_C_GLASS_DIVIDER, 1.4f * a);
      TxtLinha th = txt_linha(TXT_PAPEL_BODY_L, "Sem gráfico nesta sessão", GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      txt_desenhar_alpha(th, box.x + 24.0f, box.y + 18.0f, a);
      txt_bloco_bruto(TXT_PAPEL_BODY, bl->corpo[0] ? bl->corpo : "",
                      GFX_TOK_BYTES(NV_C_GLASS_FG_88), box.x + 24.0f, box.y + 52.0f, box.w - 48.0f, 26.0f, a, 3);
    }
  }

  // a cadeia rede -> fonte -> reproducao: 3 circulos vazados com anel de
  // estado, ligados por uma hairline; rotulo e detalhe embaixo de cada no.
  {
    float chainY = top + 234.0f;
    float nodeD = 72.0f;
    float span = SUI_CONT_W - nodeD;
    float xs[3] = { left + 40.0f,
                    left + span * 0.5f,
                    left + span - 180.0f };
    { GfxRect ln = { xs[0] + nodeD * 0.5f, chainY + nodeD * 0.5f - 1.0f,
                     xs[2] - xs[0], 2.0f };
      corTok(ln, 0.5f, NV_C_GLASS_DIVIDER, 2.8f * a); }
    for (int n = 0; n < 3; n++) {
      // fatos[1+n][0] = rotulo, [1] = detalhe; o terceiro no e o da falha
      // (ambar), os demais verdes.
      int ok = (n < 2);
      unsigned tok = ok ? NV_C_GREEN : NV_C_AMBER;
      GfxRect nd = { xs[n], chainY, nodeD, nodeD };
      corTok(nd, 0.5f, NV_C_GLASS_BG, 0.95f * a);
      gfx_anel(nd, 0.5f, 2.5f, GFX_TOK_RGB(tok), 0.9f * a);
      // glifo do no: arcos/tracos simples em linha, centrados
      {
        float gx = nd.x + nd.w * 0.5f, gy = nd.y + nd.h * 0.5f;
        if (n == 0) {
          // arcos de rede (3 meias-luas aproximadas por tracos)
          for (int arc = 0; arc < 3; arc++) {
            float w2 = 6.0f + (float)arc * 6.0f;
            gfx_cor((GfxRect){ gx - w2 * 0.5f, gy - 8.0f + (float)arc * 7.0f - 8.0f, w2, 2.4f },
                    0.5f, GFX_TOK_RGB(tok), 0.9f * a);
          }
          gfx_cor((GfxRect){ gx - 1.5f, gy + 8.0f, 3.0f, 3.0f }, 0.5f, GFX_TOK_RGB(tok), 0.9f * a);
        } else if (n == 1) {
          // janela da fonte
          gfx_anel((GfxRect){ gx - 11.0f, gy - 9.0f, 22.0f, 18.0f }, 0.2f, 1.6f,
                   GFX_TOK_RGB(tok), 0.9f * a);
          gfx_cor((GfxRect){ gx - 11.0f, gy - 9.0f, 22.0f, 3.0f }, 0.5f, GFX_TOK_RGB(tok), 0.9f * a);
          gfx_cor((GfxRect){ gx - 7.0f, gy - 2.0f, 14.0f, 2.0f }, 0.5f, GFX_TOK_RGB(tok), 0.8f * a);
        } else {
          // play da reproducao
          gfx_cor((GfxRect){ gx - 5.0f, gy - 9.0f, 3.0f, 18.0f }, 0.5f, GFX_TOK_RGB(tok), 0.9f * a);
          for (int row = 0; row < 5; row++) {
            gfx_cor((GfxRect){ gx - 2.0f + (float)row * 2.2f, gy - 7.0f + (float)row * 1.8f,
                               2.4f, 2.4f }, 0.5f, GFX_TOK_RGB(tok), 0.9f * a);
            gfx_cor((GfxRect){ gx - 2.0f + (float)row * 2.2f, gy + 7.0f - (float)row * 1.8f - 2.0f,
                               2.4f, 2.4f }, 0.5f, GFX_TOK_RGB(tok), 0.9f * a);
          }
        }
      }
      if (bl->nFatos > 1 + n) {
        TxtLinha tn = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, bl->fatos[1 + n][0],
                                            GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, 300.0f);
        txt_desenhar_alpha(tn, nd.x, nd.y + nd.h + 18.0f, a);
        if (bl->nFatos > 1 + n && bl->fatos[1 + n][1][0]) {
          txt_bloco_bruto(TXT_PAPEL_CAPTION, bl->fatos[1 + n][1], GFX_TOK_BYTES(NV_C_GLASS_MUT),
                          nd.x, nd.y + nd.h + 48.0f, 290.0f, 21.0f, a, 3);
        }
      }
    }
    // wQKcx: os nos da cadeia sao focaveis — o anel branco de foco precisa
    // contornar o no inteiro (circulo + rotulo), como o ref mostra no 1º bloco.
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      float f = S.animTarg[i];
      if (t->tipo == TARG_ACAO_SEC && !strcmp(t->id, "no")) {
        if (f > 0.05f) {
          GfxRect boxNo = { t->r.x - 10.0f, t->r.y - 8.0f, t->r.w + 20.0f, t->r.h + 8.0f };
          gfx_anel(boxNo, normR(20.0f, boxNo.h), 2.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.95f * f * a);
        }
        registrarAlvoRecorte(i, t->r);
      }
    }
    // pilulas de acao sob o no da falha (empilhadas, como no V0kx8c)
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      if (t->tipo == TARG_TENTAR) {
        desenharPilhaVidro(t->r, "Tentar de novo", 1, S.animTarg[i], a, 0, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_ACAO_SEC && t->id[0] && strcmp(t->id, "no") &&
                 t->idx >= 0 && t->idx < bl->nFatos) {
        int prim = !strcmp(t->id, "sec");
        desenharPilhaVidro(t->r, bl->fatos[t->idx][1], 0, S.animTarg[i], a, prim, 0);
        registrarAlvoRecorte(i, t->r);
      }
    }
  }
}

// O titulo generico do erro (xC9fh) e o corpo de apoio embaixo.
static void desenharCenaErro(float a) {
  const char *titulo = S.resp.fala[0] ? S.resp.fala : i18n("A resposta não chegou");
  const char *corpo = (S.resp.nBlocos > 0 && S.resp.blocos[0].corpo[0])
                      ? S.resp.blocos[0].corpo
                      : i18n("O pedido demorou demais ou a rede falhou no meio. Tente de novo.");
  TxtLinha tt = txt_linha_corta_bruta(TXT_PAPEL_TITLE, titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, SUI_CONT_W);
  txt_desenhar_alpha(tt, SUI_X + SUI_PAD_X, SUI_CONT_Y, a);
  txt_bloco_bruto(TXT_PAPEL_BODY, corpo, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                  SUI_X + SUI_PAD_X, SUI_CONT_Y + 52.0f, SUI_CONT_W - 220.0f, 28.0f, a, 3);
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo == TARG_TENTAR) {
      desenharPilhaVidro(t->r, "Tentar de novo", 1, S.animTarg[i], a, 0, 0);
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_VER_SAUDE) {
      desenharPilhaVidro(t->r, "Ver saúde da TV", 1, S.animTarg[i], a, 0, 0);
      registrarAlvoRecorte(i, t->r);
    }
  }
}

static void desenharCenaRepouso(float a) {
  if (S.ouvindo) return;   // unHGa: so a pilula + pontilhado
  // lSR68: caixa de vidro com as sugestoes em linhas de texto.
  float boxY = SUI_CONT_Y + 36.0f;
  float boxH = 4.0f * 46.0f + 40.0f;
  GfxRect box = { SUI_X + SUI_PAD_X - 24.0f, boxY - 12.0f, SUI_CONT_W + 48.0f - 24.0f, boxH };
  corTok(box, normR((float)NV_R_CONTAINER, box.h), NV_C_GLASS_CHIP, 1.5f * a);
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_SUG_IDLE) continue;
    float f = S.animTarg[i];
    if (f > 0.05f) {
      corTok((GfxRect){ t->r.x - 12.0f, t->r.y - 4.0f, t->r.w + 24.0f, t->r.h + 8.0f },
             normR(20.0f, t->r.h + 8.0f), NV_C_GLASS_ROW_FOCUS, 1.6f * a);
      gfx_anel((GfxRect){ t->r.x - 12.0f, t->r.y - 4.0f, t->r.w + 24.0f, t->r.h + 8.0f },
               normR(20.0f, t->r.h + 8.0f), 2.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.75f * f * a);
    }
    TxtLinha tl = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, t->frase, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, t->r.w);
    txt_desenhar_alpha(tl, t->r.x + 2.0f, t->r.y + (t->r.h - tl.h) * 0.5f, a);
    registrarAlvoRecorte(i, t->r);
  }
}

void senseui_desenhar(Uint32 agora) {
  float a = S.alpha;
  if (!S.aberta && a < 0.01f) return;

  ponteiro_camada();

  // Veu de fundo
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 0.02f, 0.03f, 0.05f, 0.68f * a);
  gfx_vidro_cobrir();

  float stageH = S.stageH > 8.0f ? S.stageH : 220.0f;
  GfxRect stage = { SUI_X, SUI_Y, SUI_W, stageH };
  float sr = normR(28.0f, stage.h);
  gfx_vidro_ou_solido(stage, sr, GFX_VIDRO_DENS_MODAL, a, GFX_TOK_RGB(NV_C_GLASS_BG), 0.96f);
  desenharAuroraTopo(stage, a, agora);
  desenharPontilhadoElV7Z(stage, S.dotAlpha, a, agora);
  gfx_vidro_borda(stage, sr, a);

  // Barra superior: pilula da frase + chrome da direita
  desenharPilhaFrase(a, agora);
  desenharChromeDireita(a);

  // Conteudo dentro de area recortada
  gfx_recorte(SUI_X + 4.0f, SUI_VIEW_Y - 4.0f, SUI_W - 8.0f, stageH - 96.0f + 2.0f);

  if (S.est == SENSE_EST_PENSANDO) {
    // nX81D: titulo do pedido em andamento (fala, quando veio no job; senao
    // "Pensando…"), subtitulo, 5 esqueletos de poster e a pilula Cancelar.
    const char *titPen = (S.resp.fala[0]) ? S.resp.fala : i18n(FT_SENSE_OV_PENSANDO);
    TxtLinha tp = txt_linha_corta_bruta(TXT_PAPEL_TITLE, titPen, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, SUI_CONT_W);
    txt_desenhar_alpha(tp, SUI_X + SUI_PAD_X, SUI_CONT_Y, a);
    if (S.resp.nBlocos > 0 && S.resp.blocos[0].corpo[0]) {
      TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_BODY, S.resp.blocos[0].corpo,
                                          GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, SUI_CONT_W);
      txt_desenhar_alpha(ts, SUI_X + SUI_PAD_X, SUI_CONT_Y + 62.0f, a);
    }
    {
      // esqueletos: 5 posters de vidro vazio em tons alternados
      float pw = 200.0f, ph = 300.0f, pgap = 32.0f;
      float skelY = SUI_CONT_Y + 116.0f;
      for (int sk = 0; sk < 5; sk++) {
        GfxRect sr2 = { SUI_X + SUI_PAD_X + (float)sk * (pw + pgap), skelY, pw, ph };
        float tinta = 0.10f + 0.05f * (float)(sk % 3);
        corTok(sr2, normR(16.0f, ph), NV_C_GLASS_CHIP, (0.85f + tinta * 1.6f) * a);
      }
    }
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      if (t->tipo != TARG_CANCELAR) continue;
      float f = S.animTarg[i];
      desenharPilhaVidro(t->r, NULL, 0, f, a, 0, 1);
      TxtLinha tc = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, t->frase, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, t->r.w - 78.0f);
      txt_desenhar_alpha(tc, t->r.x + 62.0f, t->r.y + (t->r.h - tc.h) * 0.5f, a);
      registrarAlvoRecorte(i, t->r);
    }
  } else if (S.est == SENSE_EST_ERRO) {
    desenharCenaErro(a);
  } else if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
    desenharTituloCena(tituloCena(), a);
    desenharPaginaAoLadoTitulo(a);

    float curY = conteudoInicioY() - S.scrollY;
    for (int b = 0; b < S.resp.nBlocos; b++) {
      const SenseBloco *bl = &S.resp.blocos[b];
      float ch = alturaBlocoNovo(bl);

      if (bl->tipo == SENSE_B_TEXTO) {
        txt_bloco_bruto(TXT_PAPEL_BODY, bl->corpo, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                        SUI_X + SUI_PAD_X, curY + 6.0f, SUI_CONT_W, 30.0f, a, 5);
      } else if (bl->tipo == SENSE_B_FICHA) {
        txt_bloco_bruto(TXT_PAPEL_BODY, bl->corpo, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                        SUI_X + SUI_PAD_X, curY + 6.0f, SUI_CONT_W - 40.0f, 28.0f, a, 3);
        float fy = curY + 46.0f + (bl->corpo[0] ? 66.0f : 0.0f);
        float cellW = (SUI_CONT_W - 60.0f) * 0.5f;
        for (int f = 0; f < bl->nFatos; f++) {
          int col = f % 2;
          int row = f / 2;
          GfxRect cell = { SUI_X + SUI_PAD_X + (float)col * (cellW + 20.0f), fy + (float)row * 52.0f, cellW, 46.0f };
          corTok(cell, normR((float)NV_R_COMPACT, cell.h), NV_C_GLASS_INFO, 2.2f * a);
          TxtLinha fk = txt_linha_corta_bruta(TXT_PAPEL_MIN, bl->fatos[f][0], GFX_TOK_BYTES(NV_C_GLASS_MUT), 255, cell.w - 24.0f);
          TxtLinha fv = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bl->fatos[f][1], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cell.w - 24.0f);
          txt_desenhar_alpha(fk, cell.x + 12.0f, cell.y + 4.0f, a);
          txt_desenhar_alpha(fv, cell.x + 12.0f, cell.y + 21.0f, a);
        }
      } else if (bl->tipo == SENSE_B_TITULOS) {
        // HIAFt: a legenda do bloco ("I counted 1 h 50 free ...") sai entre
        // o titulo da cena e a grade de posters.
        if (bl->corpo[0]) {
          TxtLinha tsb = txt_linha_corta_bruta(TXT_PAPEL_BODY, bl->corpo,
                                               GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, SUI_CONT_W - 40.0f);
          txt_desenhar_alpha(tsb, SUI_X + SUI_PAD_X, curY + 22.0f, a);
        }
        for (int i = 0; i < S.nTargs; i++) {
          const SuiTarg *t = &S.targs[i];
          if (t->tipo != TARG_TITULO || (t->idx >> 4) != b) continue;
          int ti = t->idx & 0xF;
          if (ti < bl->nTitulos)
            desenharPosterGrade(&bl->titulos[ti], t->r, S.animTarg[i], a);
          registrarAlvoRecorte(i, t->r);
        }
      } else if (bl->tipo == SENSE_B_COMPARAR) {
        int cols = bl->nTitulos > 3 ? 3 : bl->nTitulos;
        for (int i = 0; i < S.nTargs; i++) {
          const SuiTarg *t = &S.targs[i];
          if (t->tipo != TARG_TITULO || (t->idx >> 4) != b) continue;
          int c = t->idx & 0xF;
          if (c >= cols) continue;
          const SenseTitulo *st = &bl->titulos[c];
          float f = S.animTarg[i];
          float rp = normR(24.0f, t->r.h);
          corTok(t->r, rp, NV_C_GLASS_CHIP, 1.5f * a);
          if (f > 0.05f) gfx_anel(t->r, rp, 2.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.9f * f * a);
          // poster + titulo + ano/min
          GfxRect pr = { t->r.x + 24.0f, t->r.y + 22.0f, 80.0f, 120.0f };
          GLuint tex = st->poster[0] ? tex_obter_larg(st->poster, pr.w) : 0;
          if (tex) gfx_rect(pr, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, normR(10.0f, pr.h), 1.0f, 1, 1, a);
          else gfx_cor(pr, normR(10.0f, pr.h), 0.14f, 0.16f, 0.24f, 0.9f * a);
          float txCol = t->r.x + 126.0f;
          TxtLinha ct = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, t->r.w - 164.0f);
          txt_desenhar_alpha(ct, txCol, t->r.y + 26.0f, a);
          char metaBuf[64];
          snprintf(metaBuf, sizeof metaBuf, "%s%s%s", st->ano, (st->ano[0] && st->nota[0]) ? " · " : "", st->nota);
          if (metaBuf[0]) {
            TxtLinha cm = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, metaBuf, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255, t->r.w - 164.0f);
            txt_desenhar_alpha(cm, txCol, t->r.y + 58.0f, a);
          }
          // fatos lado a lado (rotulo / valor): fatos[linha*cols+col]
          float fy = t->r.y + 178.0f;
          float colW = 108.0f;
          for (int ff = 0; ff < 4 && fy + 40.0f < t->r.y + t->r.h - 64.0f; ff++) {
            const char *k = NULL, *v = NULL;
            int fidx = ff * cols + c;
            if (fidx < bl->nFatos) { k = bl->fatos[fidx][0]; v = bl->fatos[fidx][1]; }
            if ((!k || !v || !v[0]) && ff == 0 && st->motivo[0]) { k = "Why"; v = st->motivo; }
            if (!k || !v || !v[0]) continue;
            TxtLinha fk = txt_linha_bruta(TXT_PAPEL_CAPTION, k, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255);
            txt_desenhar_alpha(fk, t->r.x + 24.0f, fy, a);
            TxtLinha fvv = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, v, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, t->r.w - colW - 64.0f);
            txt_desenhar_alpha(fvv, t->r.x + 24.0f + colW, fy - 4.0f, a);
            fy += 38.0f;
          }
          // pilula Abrir da coluna
          {
            float f2 = f;
            GfxRect open = { t->r.x + 24.0f, t->r.y + t->r.h - 64.0f, 150.0f, 48.0f };
            corTok(open, 0.5f, NV_C_GLASS_CHIP, 1.5f * a);
            if (f2 > 0.05f) gfx_anel(open, 0.5f, 2.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.85f * f2 * a);
            TxtLinha to = txt_linha(TXT_PAPEL_BODY_L, FT_SENSE_OV_ABRIR, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
            txt_desenhar_alpha(to, open.x + (open.w - to.w) * 0.5f, open.y + (open.h - to.h) * 0.5f, a);
          }
          registrarAlvoRecorte(i, t->r);
        }
      } else if (bl->tipo == SENSE_B_ACAO) {
        desenharCenaAcao(bl, curY, a);
      } else if (bl->tipo == SENSE_B_ESCOLHA5) {
        desenharCenaEscolha5(bl, curY, a);
      } else if (bl->tipo == SENSE_B_SOFA) {
        desenharCenaSofa(curY, a);
      } else if (bl->tipo == SENSE_B_TV) {
        desenharCenaTv(curY, a);
      } else if (bl->tipo == SENSE_B_MIX) {
        desenharCenaMix(bl, curY, a);
      } else if (bl->tipo == SENSE_B_PERGUNTA) {
        desenharCenaPergunta(bl, curY, a);
      } else if (bl->tipo == SENSE_B_DIAG) {
        desenharCenaDiag(bl, curY, a);
      }
      curY += ch + 14.0f;
    }

    // barra do fundo: paginacao + acoes interativas
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      float f = S.animTarg[i];
      if (t->tipo == TARG_PAG_ANT) {
        int disp = (senseacao_pagina_atual() > 0);
        desenharPilhaVidro(t->r, FT_SENSE_PAG_ANTERIOR, 1, f, disp ? a : a * 0.45f, 0, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_PAG_PROX) {
        int disp = (senseacao_pagina_atual() + 1 < senseacao_pagina_total());
        desenharPilhaVidro(t->r, FT_SENSE_PAG_SEGUINTE, 1, f, disp ? a : a * 0.45f, 0, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_E5_CONCLUIR) {
        int cnt5 = senseacao_escolha5_contagem();
        int pronto5 = (cnt5 == 5);
        char finBuf[64];
        if (pronto5) snprintf(finBuf, sizeof finBuf, "%s", i18n("Concluir escolha"));
        else snprintf(finBuf, sizeof finBuf, i18n("Concluir · %d de 5"), cnt5);
        if (!pronto5 && f <= 0.05f) {
          desenharPilhaVidro(t->r, finBuf, 0, 0.0f, a * 0.45f, 0, 0);
        } else {
          desenharPilhaVidro(t->r, finBuf, 0, f, a, pronto5, 0);
        }
        // trilha de progresso a esquerda do pilula, como nas pranchas do Pick 5
        {
          float bw = 286.0f;
          float bx = SUI_X + SUI_PAD_X;
          float by = t->r.y + SUIP_PILL_H * 0.5f - 3.0f;
          GfxRect trilha = { bx, by, bw, 6.0f };
          corTok(trilha, 0.5f, NV_C_GLASS_CHIP, 2.4f * a);
          if (cnt5 > 0) {
            GfxRect fill = { bx, by, bw * (float)cnt5 / 5.0f, 6.0f };
            gfx_cor(fill, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.92f * a);
          }
          // dica textual a direita do pilula
          char hintBuf[96];
          if (!pronto5)
            snprintf(hintBuf, sizeof hintBuf, i18n("Escolha mais %d para concluir"), 5 - cnt5);
          else
            snprintf(hintBuf, sizeof hintBuf, "%s", "");
          if (hintBuf[0]) {
            TxtLinha th = txt_linha_bruta(TXT_PAPEL_CAPTION, hintBuf, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255);
            txt_desenhar_alpha(th, t->r.x + t->r.w + 18.0f, t->r.y + (t->r.h - th.h) * 0.5f, a * 0.9f);
          }
        }
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_SOFA_COMBINAR) {
        int nSel = senseacao_sofa_contagem();
        if (nSel >= 2) {
          desenharPilhaVidro(t->r, FT_SENSE_SOFA_COMBINAR, 1, f, a, 1, 0);
        } else {
          // refs swGsx/o9z2A/pKO1L: "Match · mark N more" — 2 quando nada
          // marcado, "1 more" com uma marca so (a chave plural entra na
          // fila do Devin; a singular e sempre a forma "more" das pranchas).
          char combBuf[80];
          int faltam = 2 - nSel;
          snprintf(combBuf, sizeof combBuf,
                   i18n(faltam == 1 ? "Combinar · marque mais %d" : "Combinar · marque %d"),
                   faltam);
          desenharPilhaVidro(t->r, combBuf, 0, f, a * 0.75f, 0, 0);
        }
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_SOFA_ENCERRAR) {
        desenharPilhaVidro(t->r, FT_SENSE_SOFA_ENCERRAR, 1, f, a, 0, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_SORTEAR) {
        desenharPilhaVidro(t->r, FT_SENSE_MIX_SORTEAR_OUTRO, 1, f, a, 0, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_FIXAR) {
        desenharPilhaVidro(t->r, FT_SENSE_MIX_FIXAR_HOME, 1, f, a, 0, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_DESFAZER) {
        desenharPilhaVidro(t->r, FT_SENSE_OV_DESFAZER, 1, f, a, 0, 0);
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_SUG_RESP) {
        desenharPilhaVidro(t->r, t->frase, 0, f, a, 0, 1);
        registrarAlvoRecorte(i, t->r);
      }
    }

    if (S.temPagLabel) {
      const char *txtPag;
      char pagBuf[64];
      if (S.temPagLabel == 2) txtPag = i18n("Suas marcas ficam quando você troca de página");
      else {
        snprintf(pagBuf, sizeof pagBuf, i18n(FT_SENSE_PAG_CONTAGEM),
                 senseacao_pagina_atual() + 1, senseacao_pagina_total());
        txtPag = pagBuf;
      }
      TxtLinha pt = txt_linha_bruta(TXT_PAPEL_CAPTION, txtPag, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255);
      txt_desenhar_alpha(pt, S.pagLabelRect.x, S.pagLabelRect.y + 14.0f, a);
    }
    // status das acoes interativas sob a barra: "Pinned to Home." (mix) e
    // "Done."/"Failed to save." (TV), como nas pranchas.
    if ((senseacao_mix_ativo() || senseacao_tv_ativo()) && S.resp.nBlocos > 0) {
      const SenseBloco *bs = &S.resp.blocos[0];
      int statusProprio = bs->corpo[0] && strcmp(bs->corpo, i18n(FT_SENSE_TV_PROPOSTA)) != 0 &&
                          strcmp(bs->corpo, i18n(FT_SENSE_MIX_SEM_CANDIDATOS)) != 0;
      if (statusProprio) {
        float sy = 0.0f;
        for (int i = 0; i < S.nTargs; i++)
          if (S.targs[i].tipo == TARG_PAG_ANT || S.targs[i].tipo == TARG_PAG_PROX ||
              S.targs[i].tipo == TARG_MIX_SORTEAR || S.targs[i].tipo == TARG_MIX_FIXAR ||
              S.targs[i].tipo == TARG_MIX_DESFAZER || S.targs[i].tipo == TARG_E5_CONCLUIR) {
            float b = S.targs[i].r.y + S.targs[i].r.h;
            if (b > sy) sy = b;
          }
        if (sy > 0.0f) {
          TxtLinha tst = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bs->corpo,
                                               GFX_TOK_BYTES(NV_C_GLASS_MUT), 255, SUI_CONT_W - 40.0f);
          txt_desenhar_alpha(tst, SUI_X + SUI_PAD_X, sy + 12.0f, a * 0.95f);
        }
      }
    }
  } else {
    desenharCenaRepouso(a);
  }

  gfx_sem_recorte();
}


#ifdef NV_SHOT_HOOKS
int senseui_shot_n_alvos(void) { return S.nTargs; }
int senseui_shot_cancelar_focado(void) {
  return S.foco >= 0 && S.foco < S.nTargs && S.targs[S.foco].tipo == TARG_CANCELAR;
}
int senseui_shot_foco_tipo(void) {
  return (S.foco >= 0 && S.foco < S.nTargs) ? (int)S.targs[S.foco].tipo : 0;
}
float senseui_shot_dot_alpha(void) { return S.dotAlpha; }
float senseui_shot_alpha(void) { return S.alpha; }
int senseui_shot_wash_passes(void) { return S.washPasses; }
void senseui_shot_set_ouvindo(int on) { S.ouvindo = on ? 1 : 0; }
uint64_t senseui_shot_resposta_geracao(void) { return S.resp.geracao; }
void senseui_shot_frase(char *dst, size_t cap) {
  copiarTxtUi(dst, cap, S.frase);
}
// A FRASE preservada e CONTRATO do overlay (D8-08), mas as capturas dos
// estados seguintes (D8-09/D8-10 e a proxima abertura do lote) nao podem
// herdar o texto digitado no estado anterior — nem o "Pedido preservado" do
// contrato, que vazava PT no locale=en. O gancho limpa o campo entre specs
// sem mexer no comportamento de producao nem no contrato.
void senseui_shot_limpar_frase(void) {
  S.frase[0] = 0;
  S.parcial[0] = 0;
  memset(&S.resp, 0, sizeof S.resp);
  shotRespFixaAtiva = 0;
  S.est = SENSE_EST_LIVRE;
  senseacao_limpar();
}
// A transcricao parcial so chega por voz (st_ler) — ausente na captura.
// O O1-01 precisa do texto "something short for tonight, no hor…" na
// pilula com o microfone vivo, entao o gancho escreve o parcial direto.
void senseui_shot_set_parcial(const char *txt) {
  copiarTxtUi(S.parcial, sizeof S.parcial, txt ? txt : "");
}
// A frase do pedido na pilula sem digitar caractere a caractere — as
// capturas 1:1 do lote mostram sempre o pedido original (ex. "check my TV").
void senseui_shot_definir_frase(const char *txt) {
  copiarTxtUi(S.frase, sizeof S.frase, txt ? txt : "");
}
// Foco deterministico por tipo+indice de alvo (as capturas 1:1 do lote
// exigem o foco exato do CAPTURE-MAP sem navegar a rota inteira). Devolve
// 1 quando achou; os animTarg assentam no ato para o anel sair cheio.
int senseui_shot_definir_foco(int tipo, int idx) {
  int alvo = -1;
  for (int i = 0; i < S.nTargs; i++) {
    if ((int)S.targs[i].tipo == tipo && (idx < 0 || S.targs[i].idx == idx)) {
      alvo = i;
      break;
    }
  }
  if (alvo < 0) {
    for (int i = 0; i < S.nTargs; i++) {
      if ((int)S.targs[i].tipo == tipo) { alvo = i; break; }
    }
  }
  if (alvo < 0) return 0;
  S.foco = alvo;
  for (int i = 0; i < SUI_TARG_MAX; i++)
    S.animTarg[i] = (i == S.foco) ? 1.0f : 0.0f;
  return 1;
}
// Injeta a resposta fabricada no estado da UI — necessario no Pensando,
// porque senseacao_estado() esvazia `out` fora do PRONTO por contrato.
// A copia fica aderente: os quadros seguintes continuam esvaziando S.resp
// e o aplicar a restaura ate a proxima limpeza de frase/estado.
void senseui_shot_aplicar_resp(const SenseResposta *resp) {
  if (resp) {
    shotRespFixa = *resp;
    shotRespFixaAtiva = 1;
    S.resp = *resp;
  } else {
    shotRespFixaAtiva = 0;
  }
}
// Relogio do chrome: deterministico nas capturas ("20:14" dos refs Pencil).
void senseui_shot_hora(const char *hhmm) {
  copiarTxtUi(S.shotHoraFixa, sizeof S.shotHoraFixa, hhmm ? hhmm : "");
}
// Pontos da matriz elV7Z com centro fora da faixa util do painel no ultimo
// desenho — 0 quando o recorte do O1-M1 esta estrito (contrato leak_px=0).
int senseui_shot_dot_overflow(void) { return S.dotOverflow; }
// Leitura semantica do foco corrente nas capturas: o indice de fatos permite
// assegurar que a pilula focada e a "See other sources", nao o primeiro no
// da cadeia (idx 100) escolhido pelo fallback generico de tipo.
int senseui_shot_foco_idx(void) {
  return (S.foco >= 0 && S.foco < S.nTargs) ? S.targs[S.foco].idx : -1;
}
const char *senseui_shot_foco_id(void) {
  return (S.foco >= 0 && S.foco < S.nTargs) ? S.targs[S.foco].id : "";
}
// Aciona um alvo por tipo+indice como o OK do controle faria — assegura nas
// capturas que as pilulas de acao secundaria fazem algo de verdade.
int senseui_shot_acionar(int tipo, int idx) {
  int alvo = -1;
  for (int i = 0; i < S.nTargs; i++) {
    if ((int)S.targs[i].tipo == tipo && (idx < 0 || S.targs[i].idx == idx)) {
      alvo = i;
      break;
    }
  }
  if (alvo < 0) return 0;
  acionarTarget(alvo);
  return 1;
}
#endif

void senseui_frase_atual(char *dst, size_t cap) {
  if (!dst || !cap) return;
  copiarTxtUi(dst, cap, S.frase);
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
