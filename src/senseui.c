// NUVIO SENSE OVERLAY — Glass UI + Generative UI (Onda 2).
// Sem armazenamento por thread; zero logs de frase, título, perfil, URL ou token.
#include "senseui.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "senseoverlay.h"
#include "idiomacod.h"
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
#include "perfisessao.h"
#include "ponteiro.h"
#include "sistexto.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"
#include "senseoverlay_render.h"

#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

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
#include "sensesaude.h"
extern unsigned sensesaude_prazo_ref_ms(void) __attribute__((weak));
extern __attribute__((weak)) int senseacao_saude_linhas(SenseSaudeLinha *out, int max);
extern __attribute__((weak)) int farolacao_rede_hdr_desligado_ativo(void);

#define SUI_W          larguraSense()
#define SUI_H_MAX       980.0f
#define SUI_X          (1872.0f - SUI_W)
#define SUI_Y            31.0f
#define SUI_PAD_BASE   padBaseSense()
// SENSE.md 7/8: respostas sobre UMA obra reservam a coluna da capa a esquerda
// (Retomar 144, Abrir 134, Indisponivel 160, Feito 112, Texto 172; vao 28).
#define SUI_PAD_X      (SUI_PAD_BASE + capaColuna())
#define SUI_CONT_W     (SUI_W - SUI_PAD_BASE * 2.0f - capaColuna())
#define SUI_BAR_PILL_Y (SUI_Y + 12.0f)
#define SUI_BAR_H        56.0f
#define SUI_CONT_Y     (SUI_Y + 116.0f)   /* refs: titulo ~10 abaixo */
#define SUI_PAD_BOT      28.0f
#define SUI_HERO_Y     (SUI_Y + 102.0f)
#define SUI_VIEW_Y     (SUI_Y + 82.0f)
#define SUI_VIEW_H     (SUI_H_MAX - 82.0f - 6.0f)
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
  TARG_SUG_RESP,
  TARG_DIAL,          // O7-01: o mostrador de tempo (no fim: os ids de teste ficam)
  TARG_DIAL_OK,       // Continuar
  TARG_DIAL_NOITE,    // A noite toda
  TARG_LISTA_CANCELAR,
  TARG_LISTA_CRIAR,
  TARG_OVERLAY_FECHAR,
  TARG_OVERLAY_RESULTADOS
} SuiTargTipo;

typedef struct {
  SuiTargTipo tipo;
  int         row;
  int         idx;
  int         bloco;
  GfxRect     r;
  char        frase[SENSE_FRASE_MAX];
  char        id[64];
} SuiTarg;

typedef enum {
  OVERLAY_NENHUM = 0,
  OVERLAY_ERRO,
  OVERLAY_CONFIRMA,
  OVERLAY_DESFEITO
} SuiOverlay;

typedef struct {
  int           aberta;
  SuiOverlay    overlay;
  uint64_t      overlayGen;
  GfxRect       overlayPalco;
  float         overlayCorpoY;
  char          overlayDescricao[640];
  float         overlayPostersY;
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
  char          pedTela[64];
  char          frase[SENSE_FRASE_MAX];
  char          parcial[SENSE_FRASE_MAX];
  char          ultimoPedido[SENSE_FRASE_MAX];
  uint64_t      ultimaGenPronta;
  uint64_t      ultimaGenFoco;
  float         alpha;
  float         dotAlpha;
  int           sessaoInicializada;
  int           perfilAtivo;
  uint64_t      sessaoGen;
  int           washPasses;
  int           dotDrawCalls;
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
  char          shotInicialFixa[8];
#endif
} SenseUi;

static SenseUi S;
static int daDock, voltarDock;
// RECOLHIDO (I1): Voltar em Pensando/Pronto fecha o overlay e o pedido segue;
// a pilula do relogio mostra o estado ate o usuario reabrir ou o pedido
// acabar em Livre.
static int recolhida;
static float revelarDock = 1;
static int acaoEHero(const SenseBloco *bl);
static int acaoTemProgresso(const SenseBloco *bl);
// ESCUTA COMPACTA (Ask Sense pela Dock): enquanto ouve sem texto, nao ha
// painel nem frase nem botoes; so a faixa de luz dentro da pilula do relogio.
// SENSE.md 1 (etapa 3): a parcial da voz NAO tira a escuta da pilula; so a
// edicao (texto digitado em S.frase) abre a superficie expandida.
static int perguntaTempo(const SenseBloco *bl);
static int diagChartBarras(const SenseBloco *bl, int *vals, int *pauses);
// O7-04..06 (V0kx8c/padeP/wQKcx): faixa de cima = medidor + grafico (com
// amostras), quadro de estado (sem sessao) ou so a linha de apoio (falha
// recuperavel); depois os 3 cartoes de etapa e as acoes numa fileira.
static int diagTemPilula(const SenseBloco *bl) {
  for (int k = 0; bl && k < bl->nFatos; k++) if (!strncmp(bl->fatos[k][0], "pill:", 5)) return 1;
  return 0;
}
static float diagTopoH(const SenseBloco *bl) {
  int v[30], pz[30];
  if (diagChartBarras(bl, v, pz) > 0) return 276.0f + 28.0f;
  if (diagTemPilula(bl)) return 54.0f;
  return 114.0f + 26.0f;
}
static int cenaTempo(void);
static int cenaGuiada(void);
static int cenaPergunta(void);
static int perguntaGuiada(const SenseBloco *bl);
static int perguntaNovidade(const SenseBloco *bl);
static void dialLarguras(float w[3]);
static int cenaJanela(void);
static void desenharPassosGuia(const SenseBloco *bl, float cx, float base, float a);
static int escutaCompacta(void) { return daDock && S.ouvindo && S.est == SENSE_EST_LIVRE && !S.frase[0]; }
static int acaoEHero(const SenseBloco *b);
static int acaoTemProgresso(const SenseBloco *b);
/* D8-09/10 (yBL1F/xXvSU): "como esta minha TV?" abre a Saude no palco. */
static int cenaSaude(void) {
  return S.est == SENSE_EST_PRONTO && !strncmp(S.resp.intencao, "saude", 5);
}
static float capaLargura(void) {
  const SenseBloco *b;
  if (S.est != SENSE_EST_PRONTO || S.resp.nBlocos < 1) return 0.0f;
  if (cenaSaude()) return 0.0f;
  b = S.resp.blocos;
  if (S.resp.nBlocos > 1) return 0.0f;   /* com fileira de titulos a capa repetiria o 1o cartaz */
  if (!b->nTitulos || !b->titulos[0].poster[0]) return 0.0f;
  if (b->tipo == SENSE_B_ACAO && (acaoEHero(b) || b->acaoBloqueada) && !b->acaoExecutada)
    return acaoTemProgresso(b) ? 144.0f : (b->acaoBloqueada ? 160.0f : 134.0f);
  if (b->tipo == SENSE_B_ACAO && b->acaoExecutada && !b->acaoDesfeita && b->acaoTipo != SENSE_AC_SOFA) return 112.0f;
  if (b->tipo == SENSE_B_TEXTO && S.resp.nBlocos == 1) return 172.0f;
  return 0.0f;
}
static float capaColuna(void) { float w = capaLargura(); return w > 0.0f ? w + 28.0f : 0.0f; }
static float larguraSense(void);
static int cenaTempo(void);
static int cenaGuiada(void);
/* Margem interna medida nas refs do pacote: 56 na maioria das cenas; a acao
 * heroi (SENSE.md 8: "margens internas de 32"), a Escolha 5 e a guiada
 * ficam com a margem propria. */
static float padBaseSense(void) {
  float w = larguraSense();
  if (S.est == SENSE_EST_PRONTO && senseacao_escolha5_ativo()) return 32.0f;
  if (cenaSaude()) return 64.0f;   /* yBL1F: colunas em x+64 e x+776 */
  if (S.est == SENSE_EST_PRONTO && (cenaTempo() || cenaGuiada())) return w < 1480.0f ? 32.0f : 64.0f;
  if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos >= 1) {
    const SenseBloco *b = S.resp.blocos;
    if (b->tipo == SENSE_B_ACAO && (acaoEHero(b) || b->acaoBloqueada) && !b->acaoExecutada) return 32.0f;
  }
  if (S.est == SENSE_EST_LIVRE && !S.ouvindo) return 48.0f;   /* rfEqe */
  if (S.est == SENSE_EST_PENSANDO || S.est == SENSE_EST_LIVRE) return w < 1480.0f ? 32.0f : 64.0f;
  return 56.0f;
}
static int acaoTemPartSessao(const SenseBloco *bl);
static int sofaSessaoCena(void);
static int cenaGuiadaResultado(void);
static float larguraSense(void) {
  // O3-04..06 (QktOE): Escolha 5 em painel de 688 a direita, grade 3x2.
  if (S.est == SENSE_EST_PRONTO && senseacao_escolha5_ativo()) return 688;
  if (cenaSaude()) return 1480;   /* yBL1F: palco 1480 */
  if (S.est == SENSE_EST_PENSANDO) return 1200;
  if (S.est == SENSE_EST_PRONTO && (cenaTempo() || cenaGuiada())) return 1200;   /* O7 · F-24..F-26: 1200 */
  // X3 (refs do pacote): o painel tem a largura do conteudo, ancorado em 1872.
  if (S.est == SENSE_EST_ERRO) return 1024;                       /* O1-06 xC9fh */
  if (S.est == SENSE_EST_LIVRE && !S.ouvindo) return 1200;          /* O7-07 rfEqe: (672, 31) x 1200 */
  if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos >= 1) {
    const SenseBloco *b = S.resp.blocos;
    if (b->tipo == SENSE_B_TITULOS && cenaJanela()) return 1300;   /* HIAFt */
    /* F-27 (lsUsf): ate dois resultados guiados em 730; F-28 vazio em 1200 */
    if (b->tipo == SENSE_B_TITULOS && cenaGuiadaResultado()) return b->nTitulos <= 0 ? 1200 : b->nTitulos <= 2 ? 730 : 1200;
    if (b->tipo == SENSE_B_TITULOS) return (b->nTitulos == 4 || cenaPergunta()) ? 1120 : 1208;
    // O3-01..03 (SENSE.md 8): Retomar 704, Abrir 752, Indisponivel 832; com
    // capa somam a coluna dela + 28 (876 / 914 / 1012).
    if (b->tipo == SENSE_B_ACAO && (acaoEHero(b) || (b->acaoBloqueada && b->nTitulos)) && !b->acaoExecutada) {
      int capa = b->nTitulos > 0 && b->titulos[0].poster[0];
      if (acaoTemProgresso(b)) return capa ? 876 : 704;
      if (b->acaoBloqueada) return capa ? 1012 : 832;
      return capa ? 914 : 752;
    }
    /* W9f8qA/s9twd: sessao do sofa com a fileira em comum = 1088; G6MdXo (encerrada) 968 */
    if (b->tipo == SENSE_B_ACAO && b->acaoTipo == SENSE_AC_SOFA)
      return (b->nTitulos > 0 || acaoTemPartSessao(b)) ? 1088 : 968;
    if (b->tipo == SENSE_B_ACAO && S.resp.nBlocos > 1 && b->acaoTipo != SENSE_AC_SOFA) return 1208;   /* acao + fileira (criar lista) */
    if (b->tipo == SENSE_B_ACAO && b->acaoDesfeita) return 840;    /* O1-05 ZtwJg */
    if (b->tipo == SENSE_B_ACAO && b->acaoExecutada && !acaoEHero(b) &&
        b->acaoTipo != SENSE_AC_SOFA && !b->acaoBloqueada) return 832;   /* O1-04 */
    if (b->tipo == SENSE_B_ACAO && b->acaoTipo == SENSE_AC_SOFA) return b->nTitulos > 0 ? 1088 : 968;   /* O4-04/06 · O4-05 */
    if (b->tipo == SENSE_B_COMPARAR) return b->nTitulos >= 3 ? 1480 : 1264;
    if (b->tipo == SENSE_B_TV) return 1380;
    if (b->tipo == SENSE_B_DIAG) { int v[30], pz[30]; return diagChartBarras(b, v, pz) > 0 ? 1440 : 1200; }   /* padeP 1440 */
    if (b->tipo == SENSE_B_SOFA) {
      if (senseacao_sofa_ativo()) return 1088;                    /* O4-04/06 */
      return senseacao_sofa_slot_n() > 5 ? 1480 : 944;            /* O4-01 / 02 */
    }
    /* Ltnmh 1480 com seis; xL4PF 968 com dois (pagina 2): a largura segue a pagina */
    if (b->tipo == SENSE_B_MIX) { int n = b->nTitulos; return n > 0 && n <= 3 ? 968 : n <= 4 ? 1100 : n == 5 ? 1290 : 1480; }
    if (b->tipo == SENSE_B_TEXTO && cenaJanela()) return 1180;   /* B4nOkh */
    if (b->tipo == SENSE_B_TEXTO || b->tipo == SENSE_B_FICHA)
      return S.resp.nSugestoes > 0 && !b->nTitulos ? 1160 : 1120; /* O1-07 / O2-01 */
  }
  return 1480;
}

static GfxMini lavagem;
static int lavagemRed = -1;
static int lavagemPasso = -1;
static int lavagemModo = -1;


static void liberarMinis(void) {
  gfx_mini_liberar(&lavagem);
  lavagemRed = -1;
  lavagemPasso = -1;
  lavagemModo = -1;
}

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

/* O7-07 (rfEqe): exemplos de acao permitida — titulo, frase copiada e icone */
static const char *const O77_TIT[4] = { "Criar uma lista", "Lembrar mais tarde", "Personalizar o início", "Configurar legendas" };
static const char *const O77_FRASE[4] = { "Crie uma lista de ficção científica.", "Me lembre de assistir às 21h.",
                                          "Adicione uma fileira de suspense.", "Como ajusto as legendas?" };
static const char *const O77_ICO[4] = { "aj_list-plus", "aj_bell", "aj_layout-panel-top", "aj_captions" };
static const unsigned O77_COR[4] = { (NV_C_HOME21_C_9FB2FF >> 8), (NV_C_HOME21_C_F0B860 >> 8), (NV_C_HOME21_C_B79AFF >> 8), (NV_C_HOME21_C_5FD3B0 >> 8) };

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
static unsigned tokChipBg(void) {
  return ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
}

static unsigned tokInfoBg(void) {
  return ajustes_vidro() ? NV_C_GLASS_INFO : NV_C_SOLID_INFO;
}

static unsigned tokBorda(void) {
  return ajustes_vidro() ? NV_C_GLASS_DIVIDER : NV_C_ISLAND_SOLID_STROKE;
}

static float mulSup(float glassMul) {
  return ajustes_vidro() ? glassMul : 0.96f;
}

static void corTok(GfxRect r, float raioNorm, unsigned tok, float k) {
  if (r.w <= 0.0f || r.h <= 0.0f || k <= 0.0f) return;
  gfx_cor(r, raioNorm, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * k);
}

static void anelTok(GfxRect r, float raioNorm, float largura, unsigned tok, float k) {
  if (r.w <= 0.0f || r.h <= 0.0f || k <= 0.0f) return;
  gfx_anel(r, raioNorm, largura, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * k);
}

static void primeiraInicialUtf8(const char *s, char out[8], const char *fallback) {
  unsigned char b0;
  size_t len = 0;
  if (!s || !s[0]) {
    const char *fb = (fallback && fallback[0]) ? fallback : "?";
    size_t fl = strlen(fb);
    if (fl > 7) fl = 7;
    memcpy(out, fb, fl);
    out[fl] = 0;
    return;
  }
  b0 = (unsigned char)s[0];
  if (b0 < 0x80u) len = 1;
  else if ((b0 & 0xE0u) == 0xC0u) len = 2;
  else if ((b0 & 0xF0u) == 0xE0u) len = 3;
  else if ((b0 & 0xF8u) == 0xF0u) len = 4;
  else len = 1;
  for (size_t i = 0; i < len && s[i] && i < 7; i++) {
    if (i > 0 && (((unsigned char)s[i] & 0xC0u) != 0x80u)) {
      len = i;
      break;
    }
    out[i] = s[i];
  }
  out[len] = 0;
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
// O painel ancora na direita (1872,31) e cresce com o conteudo; a barra superior traz a pilula da
// frase com o glifo vivo e o chrome do lado direito. As medidas abaixo sao
// compartilhadas entre construirTargets (alvos/foco) e senseui_desenhar.

#define SUIP_POST_W    200.0f
#define SUIP_POST_H    300.0f
#define SUI_MIX_POST_H 286.0f   /* Ltnmh: 190 x 286, passo 214 */
#define SUIP_POST_GAP   32.0f
/* SfyXN: o resultado das perguntas guiadas mostra cartazes maiores (230x346,
 * vao 22) sob manchete Display. */
static int cenaGuiadaResultado(void) {
  return S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0 && S.resp.blocos[0].tipo == SENSE_B_TITULOS &&
         !strcmp(S.resp.intencao, "escolha_guiada");
}
static int guiadaPoucos(void) { return S.resp.nBlocos > 0 && S.resp.blocos[0].nTitulos <= 2; }
#define SUIP_PW  (cenaGuiadaResultado() ? (guiadaPoucos() ? 212.0f : 230.0f) : SUIP_POST_W)
#define SUIP_PH  (cenaGuiadaResultado() ? (guiadaPoucos() ? 318.0f : 346.0f) : SUIP_POST_H)
#define SUIP_PG  (cenaGuiadaResultado() ? (guiadaPoucos() ? 24.0f : 22.0f) : SUIP_POST_GAP)
#define SUIP_LABEL_H    76.0f
#define SUIP_PILL_H     56.0f

static int acaoEHero(const SenseBloco *bl) {
  // hero = cartao grande com titulo em Display e pilulas de acao. O marcador
  // e fatos[0][0] "progresso" (retomar, com barra) ou "hero" (abrir titulo).
  return bl && bl->nFatos > 0 && bl->fatos[0][0][0] &&
         (!strcmp(bl->fatos[0][0], "progresso") || !strcmp(bl->fatos[0][0], "hero"));
}

/* z0ztCB: indisponivel com capa = manchete Display, conteudo 24 abaixo.
 * b4bJ5z: feito compacto = tudo mais junto do topo. Retorna o deslocamento. */
static float acaoDesloc(const SenseBloco *bl) {
  if (!bl || bl->tipo != SENSE_B_ACAO || acaoEHero(bl)) return 0.0f;
  if (bl->acaoBloqueada && !bl->acaoExecutada && bl->nTitulos > 0) return 24.0f;
  if (bl->acaoExecutada && !bl->acaoDesfeita && bl->acaoTipo != SENSE_AC_SOFA) return -16.0f;
  return 0.0f;
}

static int acaoTemProgresso(const SenseBloco *bl) {
  return bl && bl->nFatos > 0 && !strcmp(bl->fatos[0][0], "progresso");
}

// Linhas do corpo de TEXTO medidas uma vez por fluxo (o mesmo maxWidth dos
// dois lados garante resultado identico).
static float alturaTextoCorpo(const char *corpo) {
  if (!corpo || !corpo[0]) return 0.0f;
  return txt_bloco_bruto(TXT_PAPEL_BODY, corpo, GFX_TOK_BYTES(NV_C_GLASS_FG),
                         0.0f, -9999.0f, SUI_CONT_W, 30.0f, 0.0f, 5);
}

static int acaoTemPartSessao(const SenseBloco *bl);

// Altura do resumo da acao (ate 2 linhas, com a largura real do conteudo).
static float alturaAcaoResumo(const SenseBloco *bl) {
  if (!bl || !bl->acaoResumo[0]) return 0.0f;
  return txt_bloco_corta_bruto(TXT_PAPEL_BODY, bl->acaoResumo, GFX_TOK_BYTES(NV_C_GLASS_FG),
                               0.0f, -9999.0f, SUI_CONT_W, 26.0f, 0.0f, 2);
}

// Altura do conteudo de um bloco no fluxo (sem o cabecalho de cena, que a
// prancha desenha como titulo da resposta).
static int tvTemStatusCorpo(const SenseBloco *bl) {
  return bl && bl->corpo[0] && strcmp(bl->corpo, i18n(FT_SENSE_TV_PROPOSTA)) != 0;
}

static float alturaBlocoNovo(const SenseBloco *bl) {
  if (!bl) return 0.0f;
  switch (bl->tipo) {
    case SENSE_B_TEXTO: {
      float h = bl->corpo[0] ? alturaTextoCorpo(bl->corpo) : 30.0f;
      return (bl->cabecalho[0] ? 46.0f : 8.0f) + h + 40.0f;
    }
    case SENSE_B_FICHA: {
      int linhasFatos = (bl->nFatos + 1) / 2;
      float fH = linhasFatos > 0 ? (float)linhasFatos * 52.0f : 0.0f;
      float sH = bl->corpo[0] ? alturaTextoCorpo(bl->corpo) + 8.0f : 0.0f;
      return 46.0f + sH + fH + 10.0f;
    }
    case SENSE_B_TITULOS:
      if (bl->nTitulos <= 0) return 46.0f + (bl->corpo[0] ? 30.0f : 0.0f);   /* Fc5Pp */
      return 52.0f + (bl->corpo[0] ? 34.0f : 0.0f) + SUIP_PH + SUIP_LABEL_H + 18.0f + (cenaGuiadaResultado() ? 22.0f : 0.0f);
    case SENSE_B_COMPARAR:
      return bl->nTitulos >= 3 ? 52.0f + 468.0f + 14.0f : 42.0f + 436.0f + 3.0f;
    case SENSE_B_ACAO:
      if (acaoEHero(bl)) return 176.0f;   /* WKvNe: 32 abaixo das pilulas */
      if (bl->acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(bl)) return 96.0f;   /* W9f8qA: cartazes 136 abaixo dos rostos */
      {
        float base = 158.0f + (acaoDesloc(bl) < 0.0f ? -35.0f : 0.0f);
        float rH = alturaAcaoResumo(bl);
        if (rH > 40.0f) base += 30.0f;
        if (bl->corpo[0]) base += 23.0f;
        return base;
      }
    case SENSE_B_ESCOLHA5:
      return 24.0f + 294.0f + 20.0f + 294.0f + 20.0f;   /* QktOE: grade 608 + ar */
    case SENSE_B_SOFA: {
      int ns = senseacao_sofa_slot_n();
      int rows = (ns > 8) ? 2 : 1;
      return 66.0f + (float)rows * 184.0f + (float)(rows - 1) * 24.0f + 5.0f;   /* swGsx */
    }
    case SENSE_B_TV: {
      int nLin = senseacao_tv_linha_n();
      int nLinVis = nLin > 8 ? 8 : (nLin > 0 ? nLin : 0);
      int nProp = senseacao_tv_proposta_n();
      int aplicado = senseacao_tv_aplicado();
      float ryRel = 34.0f + (float)nLinVis * 70.0f;   /* kMHPu: cartoes de 60, passo 70 */
      if (nProp > 0) {
        float bh = aplicado
          ? (40.0f + (float)nProp * 28.0f + 16.0f)
          : (42.0f + (float)nProp * 28.0f + 12.0f + SUIP_PILL_H + 18.0f);
        float extraStatus = tvTemStatusCorpo(bl) ? 38.0f : 12.0f;
        return ryRel + 8.0f + bh + extraStatus;
      }
      return ryRel + 8.0f + 36.0f;
    }
    case SENSE_B_MIX: {
      float h = 84.0f;   /* Ltnmh: chips 13 abaixo, cartazes 84 abaixo */
      if (bl->nTitulos > 0) h += SUI_MIX_POST_H + 76.0f;
      return h + 21.0f;
    }
    case SENSE_B_PERGUNTA:
      if (perguntaTempo(bl)) return 44.0f + 368.0f + 16.0f;
      if (perguntaNovidade(bl)) return 34.0f + 273.0f + 54.0f;   /* Ywqy5 */
      if (perguntaGuiada(bl)) return 44.0f + 368.0f + 16.0f;   /* JJRj8: mesma altura do mostrador */
      // 4 cartoes + pilula Pular + a nota "You skipped ..." do JJRj8.
      return 9.0f + 2.0f * 120.0f + 16.0f + 20.0f + 56.0f + 40.0f;
    case SENSE_B_DIAG:
      return 46.0f + diagTopoH(bl) + 206.0f + (diagTemPilula(bl) ? 28.0f + 56.0f : 0.0f) + 24.0f;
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
      S.resp.fala[0]) {
    // B10: o resumo da lista ja aparece abaixo do titulo. Preserve a fala completa.
    const SenseBloco *bl = &S.resp.blocos[0];
    if (bl->acaoTipo == SENSE_AC_CRIAR_LISTA && bl->acaoExecutada && !bl->acaoDesfeita &&
        !strcmp(bl->acaoResumo, S.resp.fala))
      return i18n(FT_SENSE_OV_CONCLUIDO);
    return S.resp.fala;
  }
  for (int i = 0; i < S.resp.nBlocos; i++) {
    const SenseBloco *bl = &S.resp.blocos[i];
    if (bl->cabecalho[0]) return bl->cabecalho;
  }
  if (S.resp.fala[0]) return S.resp.fala;
  return "";
}

// Y onde começa o conteudo depois do titulo da cena (compartilhado).
// O7-01 (SENSE.md 12, Sense-tempo.html): a pergunta de TEMPO troca a grade
// pelo mostrador. Reconhecida pelas opcoes (1 h / 2 h / noite).
static int perguntaGuiada(const SenseBloco *bl) {
  return bl && bl->tipo == SENSE_B_PERGUNTA && !strncmp(bl->acaoAlvo, "escolha guiada|", 15);
}
static int cenaGuiada(void) { return S.resp.nBlocos > 0 && perguntaGuiada(&S.resp.blocos[0]); }
/* O7-08 (Ywqy5): duas opcoes 278 x 181 (vao 16) e Tanto faz 572 x 129 abaixo */
static int guiaPasso(const SenseBloco *bl) {
  int passo = 1, total = 3;
  if (bl && bl->acaoValor[0]) sscanf(bl->acaoValor, "%d,%d", &passo, &total);
  return passo;
}
static int perguntaNovidade(const SenseBloco *bl) {
  return perguntaGuiada(bl) && !strcmp(bl->acaoAlvo, "escolha guiada|novidade");
}
static int perguntaTempo(const SenseBloco *bl) {
  if (!bl || bl->tipo != SENSE_B_PERGUNTA) return 0;
  if (bl->acaoAlvo[0]) return !strcmp(bl->acaoAlvo, "escolha guiada|tempo");
  for (int k = 0; k < bl->nFatos && k < 4; k++) {
    const char *r = bl->fatos[k][0];
    if (strstr(r, "1 h") || strstr(r, "2 h") || strstr(r, "noite") || strstr(r, "night")) return 1;
  }
  return 0;
}
static int cenaTempo(void) { return S.resp.nBlocos > 0 && perguntaTempo(&S.resp.blocos[0]); }
// Rascunho x confirmado: o rascunho anda com <- / ->; so Continuar, Pular ou
// A noite toda gravam. 0 = sem resposta, >0 minutos, -1 sem limite, -2 pulado.
static int   dialMin = 75, dialResp = 0;
static float dialMostra = 75.0f, dialDe = 75.0f;
static Uint32 dialT0;
static uint64_t dialGer;
static void dialDefinir(int m) {
  if (m < 15) m = 15;
  if (m > 180) m = 180;
  dialDe = dialMostra;
  dialMin = m;
  dialT0 = SDL_GetTicks();
}
// O7 (xenpq): a trilha de passos vem ANTES da manchete, que desce 40.
static int cenaPergunta(void) { return S.resp.nBlocos > 0 && S.resp.blocos[0].tipo == SENSE_B_PERGUNTA; }
static float conteudoInicioY(void) {
  const char *t = tituloCena();
  float y = SUI_CONT_Y;
  if (cenaTempo() || cenaGuiada()) return y;   /* O7: a manchete mora no bloco */
  if (t[0]) y += 12.0f;   /* VdQGs: o conteudo nasce ~57 abaixo da manchete (que subiu 14) */
  if (cenaPergunta()) y += 40.0f;
  return y;
}

// A pilula da frase na barra superior: largura pelo texto em todos os
// estados; no Ouvindo ela estica ate perto do botao de microfone.
static float larguraPilhaFrase(void) {
  if (SUI_W < 1480) return SUI_W - 264;
  const char *txt = S.frase[0] ? S.frase : (S.parcial[0] ? S.parcial : NULL);
  float w;
  if (!S.ouvindo && (S.est != SENSE_EST_LIVRE || S.frase[0]))
    return 1168.0f;
  if (!txt) {
    const char *ph = S.ouvindo ? i18n(FT_SENSE_OV_OUVINDO) : i18n(FT_SENSE_OV_PRONTO);
    w = (float)txt_largura(TXT_PAPEL_BODY_L, ph) + 120.0f;
  } else {
    w = (float)txt_largura(TXT_PAPEL_BODY_L, txt) + 120.0f;
  }
  if (S.ouvindo && w < 560.0f) w = 560.0f;
  if (w < 300.0f) w = 300.0f;
  if (w > 1168.0f) w = 1168.0f;
  return w;
}

static void pararVozSeAtiva(void);

static void verificarTrocaPerfilSessao(int fecharSeAberto) {
  int perfilAtual = perfis_ativo();
  uint64_t sessaoAtual = nv_perfil_sessao_ler();
  if (!S.sessaoInicializada) {
    S.sessaoInicializada = 1;
    S.perfilAtivo = perfilAtual;
    S.sessaoGen = sessaoAtual;
    return;
  }
  if (perfilAtual == S.perfilAtivo && sessaoAtual == S.sessaoGen) return;
  S.perfilAtivo = perfilAtual;
  S.sessaoGen = sessaoAtual;
  pararVozSeAtiva();
  senseacao_limpar();
  S.frase[0] = 0;
  S.parcial[0] = 0;
  S.ultimoPedido[0] = 0;
  S.overlay = OVERLAY_NENHUM;
  S.ultimaGenPronta = 0;
  S.ultimaGenFoco = 0;
  memset(&S.resp, 0, sizeof S.resp);
  S.est = SENSE_EST_LIVRE;
  S.pediuCentral = 0;
  S.temPedTitulo = 0;
  S.pedTituloImdb[0] = 0;
  S.pedTituloCatIdx = -1;
  S.pedTituloEpT = 0;
  S.pedTituloEpE = 0;
  S.temPedComparar = 0;
  S.pedCompararN = 0;
  S.pedTela[0] = 0;
  S.scrollY = 0.0f;
  S.scrollAlvo = 0.0f;
  S.idlePag = 0;
  S.nTargs = 0;
  S.foco = 0;
  recolhida = 0;   /* I1-05: troca de perfil descarta o pedido recolhido */
  if (fecharSeAberto) {
    daDock = voltarDock = 0;
    S.aberta = 0;
    S.alpha = 0.0f;
    S.dotAlpha = 0.0f;
  }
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

// Passo da selecao guiada: pede o proximo sem trocar a frase da pilula.
static void pedirGuiada(const char *estado) {
  S.scrollY = S.scrollAlvo = 0.0f;
  S.ultimaGenFoco = 0;
  senseacao_pedir(estado);
  S.est = senseacao_overlay_estado(&S.resp);
  construirTargets(0.0f);
  garantirFocoValido();
}
static void submeterPedido(const char *txt, const char *pedido) {
  char limpa[SENSE_FRASE_MAX];
  copiarTxtUi(limpa, sizeof limpa, txt);
  if (!limpa[0]) return;
  pararVozSeAtiva();
  copiarTxtUi(S.frase, sizeof S.frase, limpa);
  if (pedido != S.ultimoPedido) copiarTxtUi(S.ultimoPedido, sizeof S.ultimoPedido, pedido);
  S.parcial[0] = 0;
  S.scrollY = 0.0f;
  S.scrollAlvo = 0.0f;
  S.ultimaGenFoco = 0;
  S.overlay = OVERLAY_NENHUM;
  senseacao_pedir(S.ultimoPedido);
  S.est = senseacao_overlay_estado(&S.resp);
  construirTargets(0.0f);
  garantirFocoValido();
}

static void submeterFrase(const char *txt) { submeterPedido(txt, txt); }

static int alvoInicialCena(void) {
  if (S.nTargs <= 0) return 0;
  if (S.est == SENSE_EST_PENSANDO) {
    for (int i = 0; i < S.nTargs; i++)
      if (S.targs[i].tipo == TARG_CANCELAR) return i;
    return 0;
  }
  if (S.est == SENSE_EST_ERRO) {
    for (int i = 0; i < S.nTargs; i++)
      if (S.targs[i].tipo == TARG_TENTAR) return i;
    return 0;
  }
  if (S.est == SENSE_EST_PRONTO) {
    for (int i = 0; i < S.nTargs; i++)
      if (S.targs[i].tipo != TARG_INPUT) return i;
    return 0;
  }
  if (S.ouvindo) {
    for (int i = 0; i < S.nTargs; i++)
      if (S.targs[i].tipo == TARG_INPUT) return i;
    return 0;
  }
  /* O7-07: o foco nasce no campo vazio; Descer entra na grade */
  for (int i = 0; i < S.nTargs; i++)
    if (S.targs[i].tipo == TARG_INPUT) return i;
  return 0;
}

// O ESTADO NA PILULA DO RELOGIO (I1/I2): 0 nada, 1 pensando, 2 pronto
// (aguarda OK), 3 erro. `txt` recebe o pedido (pensando) ou o resumo (pronto).
/* I1-07: o Feito na ilha (estado 5) — ver postarFeitoIlha. */
static Uint32 feitoAte;
static char feitoTxt[48];
static int feitoVivo(void);
int senseui_ilha_estado(char *txt, size_t tam) {
  SenseResposta r;
  SenseEstado e;
  if (txt && tam) txt[0] = 0;
  // 4 = escuta compacta: a ilha nao muda (a faixa e daqui); com o relogio
  // desligado ela mostra so o glifo, na medida virtual de repouso.
  if (S.aberta && escutaCompacta() && S.alpha > 0.01f) return 4;
  /* O Feito vale por cima da resposta reabrivel (a mesma resposta ficou
     recolhida ao fechar): Pensando/Erro de outro pedido ainda ganham. */
  if (!S.aberta && feitoVivo() &&
      (!recolhida || senseacao_estado(NULL) == SENSE_EST_PRONTO)) {
    if (txt) copiarTxtUi(txt, tam, feitoTxt);
    return 5;
  }
  if (S.aberta || !recolhida) return 0;
  e = senseacao_estado(&r);
  if (e == SENSE_EST_LIVRE) { recolhida = 0; return 0; }
  if (e == SENSE_EST_PENSANDO) { if (txt) copiarTxtUi(txt, tam, S.frase); return 1; }
  if (e == SENSE_EST_ERRO) return 3;
  if (txt) {
    int nt = 0;
    for (int b = 0; b < r.nBlocos; b++) nt += r.blocos[b].nTitulos;
    /* U6h8j: a pilula leva a fala ate a primeira virgula ("3 short titles"
       de "3 short titles, no horror"); sem fala, a contagem */
    if (r.fala[0]) {
      size_t k = 0;
      while (r.fala[k] && r.fala[k] != ',' && k + 1 < tam) { txt[k] = r.fala[k]; k++; }
      txt[k] = 0;
    } else if (nt > 0) snprintf(txt, tam, i18n(nt == 1 ? "%d título" : "%d títulos"), nt);
    else copiarTxtUi(txt, tam, r.fala[0] ? r.fala : i18n("Resposta pronta"));
  }
  return 2;
}
/* F-04: a resposta recolhida na ilha, quando e uma lista de titulos (um
 * bloco TITULOS, fora da escolha guiada), vai para o Explorar. Devolve quantos
 * catIndice copiou; 0 = abrir o overlay como sempre. */
int senseui_ilha_resposta_titulos(char *titulo, size_t tam, int *idx, int max) {
  SenseResposta r;
  int n = 0;
  if (S.aberta || !recolhida || senseacao_estado(&r) != SENSE_EST_PRONTO) return 0;
  if (r.nBlocos != 1 || r.blocos[0].tipo != SENSE_B_TITULOS) return 0;
  /* I1-06: o catalogo pode ter mudado desde a resposta (um item saiu de
     Continuar assistindo e as fileiras se refizeram): o indice guardado
     apontaria para outro titulo. Vale o imdb; sem ele, o indice. */
  for (int i = 0; i < r.blocos[0].nTitulos && n < max; i++) {
    const SenseTitulo *t = &r.blocos[0].titulos[i];
    int ci = t->imdb[0] ? cat_indice_por_imdb(t->imdb) : t->catIndice;
    if (ci >= 0) idx[n++] = ci;
  }
  if (n > 0 && titulo && tam) copiarTxtUi(titulo, tam, r.blocos[0].cabecalho[0] ? r.blocos[0].cabecalho : r.fala);
  return n;
}
void senseui_ilha_consumir(void) { recolhida = 0; }
// V-20: a linha do Sense no painel de pausa some no perfil infantil/seguro.
int senseui_disponivel_pausa(void) { return !(seguro_perfil_ativo && seguro_perfil_ativo()); }
void senseui_abrir_dock(void) {
  senseui_abrir(1);
  daDock = 1;
  if (ajustes_animacoes_reduzidas()) S.alpha = 1;
}
void senseui_revelar_dock(float alfa) { revelarDock = alfa; }
int senseui_voltou_dock(void) {
  int pediu = voltarDock;
  voltarDock = 0;
  return pediu;
}
// O1 <-> I1 (SENSE.md 18): quanto dura a transicao corrente do overlay.
// Reabrir da pilula 480 ms; recolher o pedido na pilula 360 ms; fechar uma
// resposta 240 ms; reduzido dissolve em 200 ms (I1/I2: 120 ms, 15/12).
static float duracaoA = .24f;
static int abertaDaIlha;   /* I1-04: reaberto pela pilula (pedido recolhido) */
void senseui_abrir(int iniciarOuvindo) {
  daDock = voltarDock = 0;
  abertaDaIlha = recolhida && !iniciarOuvindo;
  duracaoA = recolhida ? .48f : .24f;
  recolhida = 0;
  revelarDock = 1;
  verificarTrocaPerfilSessao(0);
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
    S.ultimoPedido[0] = 0;
    S.ultimaGenPronta = 0;
    S.ultimaGenFoco = 0;
    senseacao_limpar();
    memset(&S.resp, 0, sizeof S.resp);
    S.est = SENSE_EST_LIVRE;
    iniciarVozSeDisponivel();
  } else {
    S.est = senseacao_overlay_estado(&S.resp);
  }
  S.ultimaGenFoco = 0;
  construirTargets(0.0f);
  if (S.est != SENSE_EST_PRONTO || S.foco < 0 || S.foco >= S.nTargs)
    S.foco = alvoInicialCena();
  garantirFocoValido();
}

void senseui_abrir_frase(const char *frase) {
  senseui_abrir(0);
  if (frase && frase[0]) submeterFrase(frase);
}

/* D8-07: a frase digitada na Dock vai ao painel; Voltar volta a Dock */
void senseui_frase_dock(const char *frase) {
  senseui_abrir_frase(frase);
  daDock = 1;
}
/* D8-03: o pedido que nasce na Dock (Escolha 5, Avaliar TV, Sofa, Familia)
 * volta a Dock no Voltar, como a frase (D8-08). */
void senseui_pedido_dock(SensePedidoLocal pedido) {
  senseui_abrir_pedido(pedido);
  daDock = 1;
}
/* O1-03 "Ver mais" e as respostas que nao cabem no cartao da Dock: a mesma
 * geracao, sem pedir de novo. */
void senseui_resposta_dock(const char *frase) {
  senseui_abrir(0);
  copiarTxtUi(S.frase, sizeof S.frase, frase);
  copiarTxtUi(S.ultimoPedido, sizeof S.ultimoPedido, frase);
  daDock = 1;
}
int senseui_pediu_resposta(void) { return S.aberta && !S.ouvindo && S.est != SENSE_EST_LIVRE; }
/* O1-02: o pedido saiu da escuta; a Dock mostra a resposta no lugar deste palco. */
void senseui_passar_dock(void) {
  senseui_fechar();
  recolhida = 0;
  S.alpha = 0;
}
void senseui_perguntas_dock(void) {
  senseui_abrir_frase("Me ajuda a escolher?");
  daDock = 1;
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
  S.est = senseacao_overlay_estado(&S.resp);
  construirTargets(0.0f);
  garantirFocoValido();
}

// F-01..03: a fileira criada/renovada pelo Sense deixa "Feito" na ilha por
// 10 s; Cima no relogio alcanca o aviso e o OK abre o Desfazer. Uma vez por
// resposta; Desfazer usa o mesmo inverso do cartao (senseacao_desfazer, que
// recusa se outra acao ja trocou o estado).
static uint64_t feitoIlhaGer;
/* I1-07 (ZaJR6): o Feito mora NA ILHA DO SENSE (estado 5): check em degrade,
   resumo curto e a capsula Desfazer, por 10 s. A capsula nao toma o foco: Cima
   ate a ilha e OK desfaz (nunca o OK do cartao). */
static void postarFeitoIlha(void) {
  const SenseBloco *b = NULL;
  if (!S.resp.temUndo || !S.resp.undoDisponivel || S.resp.undoDesfeito) return;
  if (S.resp.geracao == feitoIlhaGer) return;
  for (int i = 0; i < S.resp.nBlocos; i++) {
    const SenseBloco *x = &S.resp.blocos[i];
    if (x->tipo == SENSE_B_ACAO && x->acaoExecutada && !x->acaoDesfeita &&
        (x->acaoTipo == SENSE_AC_CRIAR_FILEIRA || x->acaoTipo == SENSE_AC_MIX)) { b = x; break; }
  }
  if (!b) return;
  feitoIlhaGer = S.resp.geracao;
  copiarTxtUi(feitoTxt, sizeof feitoTxt,
              i18n(b->acaoTipo == SENSE_AC_MIX ? "Mix embaralhado" : "Fileira criada"));
  feitoAte = SDL_GetTicks() + 10000u;
  if (!feitoAte) feitoAte = 1;
}
static int feitoVivo(void) {
  if (!feitoAte) return 0;
  if ((Sint32)(SDL_GetTicks() - feitoAte) >= 0) { feitoAte = 0; return 0; }
  return 1;
}
int senseui_ilha_desfazer(void) {
  if (S.aberta || !feitoVivo()) return 0;
  feitoAte = 0;
  senseacao_desfazer();
  /* A resposta recolhida falava da fileira que acabou de sair: o relogio
     volta neutro em vez de oferecer "fileira publicada · OK". */
  recolhida = 0;
  return 1;
}

void senseui_fechar(void) {
  verificarTrocaPerfilSessao(1);
  if (S.aberta && S.overlay == OVERLAY_CONFIRMA)
    senseacao_overlay_lista(S.resp.geracao, 0);
  pararVozSeAtiva();
  if (S.aberta) postarFeitoIlha();
  if (senseacao_escolha5_ativo()) { senseacao_escolha5_guardar(); senseacao_escolha5_descartar(); }
  if (senseacao_sofa_ativo()) senseacao_sofa_descartar();
  if (senseacao_mix_ativo()) senseacao_mix_descartar();
  S.aberta = daDock = 0;
}

void senseui_encerrar(void) {
  senseui_fechar();
  liberarMinis();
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
static const char *iconeDoRotulo(const char *rot);
static float pillLarguraTxt(const char *rotulo, int ehChave, int primaria, int comIcone,
                            float minW, float maxW) {
  const char *lbl = (ehChave && rotulo) ? i18n(rotulo) : (rotulo ? rotulo : "");
  TxtEstilo est = primaria ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L;
  /* o icone pelo sentido (iconeDoRotulo) tambem ocupa lugar; o texto nunca corta */
  if (!comIcone && iconeDoRotulo(lbl)) comIcone = 1;
  float w = (float)txt_largura(est, lbl) + 48.0f + (comIcone ? 26.0f : 0.0f);
  if (w < minW) w = minW;
  if (w > maxW && (float)txt_largura(est, lbl) + 74.0f <= SUI_CONT_W) w = (float)txt_largura(est, lbl) + 74.0f;
  else if (w > maxW) w = maxW;
  return w;
}

static int targetsBlocoAtual = -1;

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
  t->bloco = targetsBlocoAtual;
  t->r = r;
  if (frase) copiarTxtUi(t->frase, sizeof t->frase, frase);
  if (id) copiarTxtUi(t->id, sizeof t->id, id);
}

static void addTarget(SuiTargTipo tipo, int row, int idx, GfxRect r, const char *frase) {
  addTargetId(tipo, row, idx, r, frase, NULL);
}

static const SenseBloco *blocoLista(void) {
  if (S.est != SENSE_EST_PRONTO) return NULL;
  for (int i = 0; i < S.resp.nBlocos; i++) {
    const SenseBloco *b = &S.resp.blocos[i];
    if (b->tipo == SENSE_B_ACAO)
      return b->acaoTipo == SENSE_AC_CRIAR_LISTA && !b->acaoBloqueada ? b : NULL;
  }
  return NULL;
}

static int overlayTemResultados(const SenseBloco *lista) {
  if (lista && lista->nTitulos > 0) return 1;
  for (int i = 0; i < S.resp.nBlocos; i++)
    if (S.resp.blocos[i].tipo == SENSE_B_TITULOS && S.resp.blocos[i].nTitulos > 0) return 1;
  return 0;
}

static void prepararOverlayDescricao(SuiOverlay tela, const SenseBloco *lista) {
  const char *texto;
  if (tela == OVERLAY_CONFIRMA && lista->nTitulos > 1) {
    snprintf(S.overlayDescricao, sizeof S.overlayDescricao, i18n(SENSE_LISTA_PREVIA), lista->nTitulos);
    return;
  }
  if (tela == OVERLAY_CONFIRMA) texto = i18n(lista->nTitulos ? SENSE_LISTA_PREVIA_UM : SENSE_LISTA_VAZIA);
  else if (tela == OVERLAY_DESFEITO) texto = i18n(SENSE_LISTA_DESFEITA_CORPO);
  else if (S.resp.nBlocos > 0 && S.resp.blocos[0].corpo[0]) texto = S.resp.blocos[0].corpo;
  else texto = i18n(SENSE_OVERLAY_FALHOU);
  copiarTxtUi(S.overlayDescricao, sizeof S.overlayDescricao, texto);
}

static TxtEstilo overlayFonteCorpo(SuiOverlay tela) {
  return tela == OVERLAY_CONFIRMA ? TXT_PAPEL_BODY : TXT_PAPEL_BODY_L;
}

static float overlayLarguraCorpo(SuiOverlay tela) {
  if (tela == OVERLAY_CONFIRMA) return 1392.0f;
  return tela == OVERLAY_DESFEITO ? 810.0f : 875.0f;
}

static const char *overlayIcone(SuiTargTipo tipo) {
  switch (tipo) {
    case TARG_TENTAR: return "aj_rotate-cw";
    case TARG_VER_SAUDE: return "aj_activity";
    case TARG_LISTA_CRIAR: return "aj_plus";
    case TARG_OVERLAY_RESULTADOS: return "aj_arrow-left";
    default: return NULL;
  }
}

static void overlayAlvo(SuiTargTipo tipo, const char *id, const char *chave, float *x, float y) {
  const char *rot = i18n(chave);
  float padding = tipo == TARG_OVERLAY_RESULTADOS ? 14.0f : 31.0f;
  float w = (float)txt_largura(TXT_PAPEL_T22B, rot) + 2 * padding;
  if (overlayIcone(tipo)) w += 30.0f;
  if (w > 416.0f) w = 416.0f;
  addTargetId(tipo, 1, S.nTargs, (GfxRect){ *x, y, w, 56.0f }, rot, id);
  *x += w + 14.0f;
}

static void construirOverlay(SuiOverlay tela, const SenseBloco *lista) {
  float x = 264.0f;
  float y = tela == OVERLAY_CONFIRMA ? 142.0f : tela == OVERLAY_ERRO ? 256.0f : 268.0f;
  int confirma = tela == OVERLAY_CONFIRMA;
  float leading = confirma ? 28.0f : 32.0f;
  S.overlayCorpoY = y + (confirma ? 174.0f : 182.0f);
  prepararOverlayDescricao(tela, lista);
  float corpoH = txt_bloco_bruto(overlayFonteCorpo(tela), S.overlayDescricao, 255, 255, 255,
                                 x, S.overlayCorpoY, overlayLarguraCorpo(tela), leading, 0, 4);
  float acoesY;
  if (confirma) {
    S.overlayPostersY = S.overlayCorpoY + corpoH + 28.0f;
    acoesY = S.overlayPostersY + (lista->nTitulos > 0 ? 421.0f : 28.0f);
    overlayAlvo(TARG_LISTA_CANCELAR, "cancelar-lista", "Cancelar", &x, acoesY);
    overlayAlvo(TARG_LISTA_CRIAR, "criar-lista", "Criar lista", &x, acoesY);
  } else {
    acoesY = fmaxf(y + 277.0f, S.overlayCorpoY + corpoH + 33.0f);
    if (tela == OVERLAY_ERRO) {
      if (S.frase[0]) overlayAlvo(TARG_TENTAR, "tentar", "Tentar de novo", &x, acoesY);
      overlayAlvo(TARG_VER_SAUDE, "saude", "Ver saúde da TV", &x, acoesY);
    }
    overlayAlvo(TARG_OVERLAY_FECHAR, "fechar", "Fechar", &x, acoesY);
    if (tela == OVERLAY_DESFEITO && overlayTemResultados(lista))
      overlayAlvo(TARG_OVERLAY_RESULTADOS, "resultados", SENSE_LISTA_RESULTADOS, &x, acoesY);
  }
  S.overlayPalco = (GfxRect){220.0f, y, 1480.0f, acoesY + 96.0f - y};
}


/* ---- D8-09/10 · Saude no palco (yBL1F/xXvSU) ----
 * Esquerda (x+64, 640): manchete 46/600 (ate 2 linhas), apoio 19/400,
 * Diagnosticar (primaria #A4BBFF) e Avaliar TV; "O que o Sense mudou" com
 * Desfazer quando o Sense mexeu; Seu gosto embaixo. Direita (x+776, 640):
 * "Servicos agora" e seis linhas de 84 por pagina (bolinha 14, nome 21/500,
 * ms 21/500 + estado 16/500; isolado com Retomar a direita) e o paginador
 * (1a pagina so Seguinte; a ultima so Anterior). */
#define SAU_POR_PAG 6
static SenseSaudeLinha sauLin[132];
static int sauN, sauPagMudou;
static int sauProbs(int *nFora, int *nLento, int *nOk, int *nTot, int *iF, int *iL) {
  *nFora = *nLento = *nOk = *nTot = 0; *iF = *iL = -1;
  for (int i = 0; i < sauN; i++) {
    const SenseSaudeLinha *l = &sauLin[i];
    if (l->estado == SENSE_SAUDE_DESLIGADO) continue;
    (*nTot)++;
    if (l->estado == SENSE_SAUDE_FORA || l->quarentena) { (*nFora)++; if (*iF < 0) *iF = i; }
    else if (l->estado == SENSE_SAUDE_LENTO) { (*nLento)++; if (*iL < 0) *iL = i; }
    else if (l->estado == SENSE_SAUDE_OK) (*nOk)++;
  }
  return *nFora + *nLento;
}
static void sauManchete(char *head, size_t cap, char *sub, size_t capS) {
  int nF, nL, nOk, nTot, iF, iL, p = sauProbs(&nF, &nL, &nOk, &nTot, &iF, &iL);
  if (nTot == 0) snprintf(head, cap, "%s", i18n("Nenhum serviço configurado"));
  else if (nF == 1 && nL == 1) snprintf(head, cap, i18n("%s está lento e %s está fora"), sauLin[iL].nome, sauLin[iF].nome);
  else if (p == 1) snprintf(head, cap, i18n(nF ? "%s está fora do ar" : "%s está lento"), sauLin[nF ? iF : iL].nome);
  else if (p > 1) snprintf(head, cap, i18n("%d serviços precisam de atenção"), p);
  else if (nOk == nTot) snprintf(head, cap, "%s", i18n("Tudo certo nesta TV"));
  else snprintf(head, cap, "%s", i18n("Sem problemas no que foi medido"));
  if (nTot > 0) snprintf(sub, capS, i18n("%d de %d serviços respondem bem."), nOk, nTot);
  else sub[0] = 0;
}
static int sauMudou(char *corpo, size_t cap, char *alvo, size_t alvoCap) {
  corpo[0] = 0;
  if (alvo && alvoCap) alvo[0] = 0;
  for (int i = 0; i < sauN && !corpo[0]; i++)
    if (sauLin[i].quarentena) {
      time_t fim = time(NULL) + (time_t)sauLin[i].restamS; struct tm tmF; char hf[16] = "";
      if (localtime_r(&fim, &tmF)) strftime(hf, sizeof hf, "%H:%M", &tmF);
      snprintf(corpo, cap, i18n("O Sense pausou %s até %s porque ele parou de responder. Desfaça para tentar de novo agora."), sauLin[i].nome, hf);
      if (alvo && alvoCap && sauLin[i].chave[0]) snprintf(alvo, alvoCap, "saude-dfa:%s", sauLin[i].chave);
    }
  if (!corpo[0] && farolacao_rede_hdr_desligado_ativo && farolacao_rede_hdr_desligado_ativo()) {
    snprintf(corpo, cap, "%s", i18n("O Sense desligou o HDR para o vídeo não travar. Desfaça para ligar de novo."));
    if (alvo && alvoCap) copiarTxtUi(alvo, alvoCap, "saude-dfhdr");
  }
  return corpo[0] != 0;
}
static float sauHeadH(void) {
  char head[200], sub[160];
  sauManchete(head, sizeof head, sub, sizeof sub);
  return txt_bloco_bruto(TXT_SENSE_HEROI, head, 255, 255, 255, 0, 0, 640.0f, 50.0f, 0.0f, 2);
}
static float sauBotaoW(const char *rot, int ico) {
  return (ico ? 22.0f + 56.0f : 48.0f) + (float)txt_largura(TXT_HERO_META, rot);
}
static void construirTargetsSaude(void) {
  float L = SUI_X + 64.0f, R = SUI_X + 776.0f, top = SUI_Y + 108.0f;
  int pag = senseacao_pagina_atual(), pagTot = senseacao_pagina_total();
  int ini, fim, rowR = 1;
  float y, yAc, leftEnd, pagY;
  char corpo[240], alvoDesfazer[64];
  sauN = senseacao_saude_linhas ? senseacao_saude_linhas(sauLin, 132) : 0;
  ini = pag * SAU_POR_PAG; fim = ini + SAU_POR_PAG; if (fim > sauN) fim = sauN;
  /* esquerda */
  y = top + sauHeadH() + 16.0f;
  yAc = y + 23.0f + 32.0f;   /* apoio 23 + 16 + 16 */
  { const char *d = i18n(FT_SENSE_DIAGNOSTICAR), *t = i18n(FT_SENSE_TV_AVALIAR);
    float wd = sauBotaoW(d, 1), wt = sauBotaoW(t, 1);
    addTargetId(TARG_ACAO_SEC, 1, 0, (GfxRect){ L, yAc, wd, 56.0f }, d, "saude-diag");
    addTargetId(TARG_ACAO_SEC, 1, 1, (GfxRect){ L + wd + 16.0f, yAc, wt, 56.0f }, t, "saude-tv"); }
  leftEnd = yAc + 56.0f;
  if (sauMudou(corpo, sizeof corpo, alvoDesfazer, sizeof alvoDesfazer)) {
    float ym = leftEnd + 85.0f;   /* 451 - 366 */
    float hb = txt_bloco_bruto(TXT_ILHA_SUB, corpo, 255, 255, 255, 0, 0, 640.0f, 23.0f, 0.0f, 3);
    float yb = ym + 37.0f + hb + 20.0f;
    const char *u = i18n(FT_ACAO_DESFAZER);
    addTargetId(TARG_ACAO_SEC, 2, 2, (GfxRect){ L, yb, sauBotaoW(u, 1), 56.0f }, u,
                alvoDesfazer[0] ? alvoDesfazer : "saude-desfazer");
    leftEnd = yb + 56.0f;
  }
  /* direita */
  y = top + 25.0f;
  for (int i = ini; i < fim; i++, y += 85.0f) {
    const SenseSaudeLinha *l = &sauLin[i];
    if (l->origem == SENSE_SAUDE_ADDON && l->quarentena && l->chave[0]) {
      const char *rt = i18n(FT_SENSE_SAUDE_RETOMAR);
      float w = sauBotaoW(rt, 1);
      addTargetId(TARG_RETOMAR_ADDON, 10 + rowR++, i, (GfxRect){ R + 640.0f - w, y + 14.0f, w, 56.0f }, rt, l->chave);
    }
  }
  pagY = y + 16.0f;
  if (pagTot > 1) {
    if (pag > 0) {
      const char *an = i18n("Anterior");
      addTarget(TARG_PAG_ANT, 30, 0, (GfxRect){ R, pagY, sauBotaoW(an, 1), 56.0f }, an);
    } else {
      const char *pr = i18n("Seguinte");
      addTarget(TARG_PAG_PROX, 30, 1, (GfxRect){ R, pagY, sauBotaoW(pr, 1), 56.0f }, pr);
    }
  }
  /* Seu gosto: embaixo, alinhado ao paginador (695 x 690) */
  { const char *g = i18n("Seu gosto");
    /* xXvSU: na pagina curta o painel guarda a altura da pagina cheia */
    float pagCheia = top + 25.0f + (float)SAU_POR_PAG * 85.0f + 16.0f;
    float yg = leftEnd + 40.0f, alvo = (pagTot > 1 ? pagCheia : y) + 5.0f;
    if (yg < alvo) yg = alvo;
    addTargetId(TARG_ACAO_SEC, 3, 3, (GfxRect){ L, yg, sauBotaoW(g, 1), 56.0f }, g, "saude-gosto");
    leftEnd = yg + 56.0f; }
  { float fimR = pagTot > 1 ? top + 25.0f + (float)SAU_POR_PAG * 85.0f + 16.0f + 56.0f : y;
    S.conteudoFim = (leftEnd > fimR ? leftEnd : fimR);
    S.stageH = (S.conteudoFim - SUI_Y) + 24.0f;
    if (S.stageH > SUI_H_MAX) S.stageH = SUI_H_MAX; }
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

  const SenseBloco *lista = blocoLista();
  SuiOverlay tela = OVERLAY_NENHUM;
  if (S.est == SENSE_EST_ERRO) tela = OVERLAY_ERRO;
  else if (lista && lista->acaoDesfeita) tela = OVERLAY_DESFEITO;
  else if (lista && !lista->acaoExecutada) tela = OVERLAY_CONFIRMA;
  int mudouOverlay = tela != S.overlay || S.resp.geracao != S.overlayGen;
  S.overlay = tela;
  S.overlayGen = S.resp.geracao;
  if (tela != OVERLAY_NENHUM) {
    construirOverlay(tela, lista);
    if (mudouOverlay) S.foco = 0;
    garantirFocoValido();
    return;
  }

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
    float skelY = SUI_CONT_Y + 89.0f;
    const char *rotCanc = i18n("Cancelar pedido");
    float pw2 = (float)txt_largura(TXT_PAPEL_BODY_L, rotCanc) + 92.0f;
    if (pw2 < 220.0f) pw2 = 220.0f;
    if (pw2 > 460.0f) pw2 = 460.0f;
    GfxRect r = { SUI_X + SUI_PAD_X, skelY + ph + 26.0f, pw2, 56.0f };
    (void)pw; (void)pgap;
    addTarget(TARG_CANCELAR, 1, 0, r, rotCanc);
    S.foco = S.nTargs - 1;
    S.conteudoFim = r.y + r.h + 40.0f;
    S.stageH = (S.conteudoFim - SUI_Y) + SUI_PAD_BOT;
    for (int i = 0; i < SUI_TARG_MAX; i++)
      S.animTarg[i] = (i == S.foco) ? 1.0f : 0.0f;
    return;
  }

  if (cenaSaude()) {
    construirTargetsSaude();
  } else if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
    float curY = conteudoInicioY() - S.scrollY;
    int nextRow = 1;
    float pillsInicio = 0.0f;

    for (int b = 0; b < S.resp.nBlocos; b++) {
      const SenseBloco *bl = &S.resp.blocos[b];
      targetsBlocoAtual = b;
      float ch = alturaBlocoNovo(bl);

      if (bl->tipo == SENSE_B_TITULOS && bl->nTitulos > 0) {
        int show = bl->nTitulos > 5 ? 5 : bl->nTitulos;
        float bx = SUI_X + SUI_PAD_X;
        int rowTit = nextRow++;
        float yTit = curY + 52.0f + (bl->corpo[0] ? 34.0f : 0.0f);
        if (b > 0 && sofaSessaoCena()) yTit -= 35.0f;   /* W9f8qA: cartazes logo abaixo da manchete */
        for (int i = 0; i < show; i++) {
          addTarget(TARG_TITULO, rowTit, (b << 4) | i,
                    (GfxRect){ bx + (float)i * (SUIP_PW + SUIP_PG), yTit,
                               SUIP_PW, SUIP_PH + SUIP_LABEL_H }, NULL);
        }
      } else if (bl->tipo == SENSE_B_COMPARAR && bl->nTitulos >= 2) {
        int cols = bl->nTitulos > 3 ? 3 : bl->nTitulos;
        /* UWCYc/nS9qV: colunas de 560 (duas) ou 420 (tres), vao 24 */
        float gap = 24.0f;
        float cw = cols >= 3 ? 420.0f : 560.0f;
        float chh = cols >= 3 ? 468.0f : 436.0f;
        if (cw * (float)cols + gap * (float)(cols - 1) > SUI_CONT_W)
          cw = (SUI_CONT_W - gap * (float)(cols - 1)) / (float)cols;
        for (int c = 0; c < cols; c++) {
          addTarget(TARG_TITULO, nextRow, (b << 4) | c,
                    (GfxRect){ SUI_X + SUI_PAD_X + (float)c * (cw + gap), curY + (cols >= 3 ? 52.0f : 42.0f), cw, chh }, NULL);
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
        float px = SUI_X + SUI_PAD_X;
        float rHa = hero ? 0.0f : alturaAcaoResumo(bl);
        float py = curY + (hero ? 149.0f : 92.0f + acaoDesloc(bl)) + (rHa > 40.0f ? 30.0f : 0.0f);
        if (sessao) nPills = -nPills;   // marcador: reposicionadas no fim
        if (nPills < 0) {
          // sessao do sofa: as pilulas de acao saem depois da grade de
          // posters — os alvos sao criados na fileira final, mais abaixo.
          nextRow++;
        } else if (nPills == 0) {
          if (S.resp.temUndo && S.resp.undoDisponivel && !S.resp.undoDesfeito) {
            float w = pillLarguraTxt(FT_SENSE_OV_DESFAZER, 1, 0, 1, 120.0f, 300.0f);
            addTarget(TARG_DESFAZER, nextRow, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          } else if (bl->acaoTipo == SENSE_AC_RETOMAR_ADDON && !bl->acaoExecutada) {
            float w = pillLarguraTxt(FT_SENSE_SAUDE_RETOMAR, 1, 1, 1, 140.0f, 320.0f);
            addTargetId(TARG_RETOMAR_ADDON, nextRow, b, (GfxRect){ px, py, w, SUIP_PILL_H },
                        NULL, bl->acaoChave);
          } else if (bl->acaoTipo == SENSE_AC_ABRIR_TELA || bl->acaoTipo == SENSE_AC_DIAGNOSTICAR) {
            float w = pillLarguraTxt(FT_SENSE_OV_ABRIR, 1, 0, 1, 120.0f, 300.0f);
            addTarget(TARG_ACAO_NAV, nextRow, b, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          }
          nextRow++;
        } else {
          int primIdx = primeiroPillIdx(bl);
          for (int k = 0; k < bl->nFatos; k++) {
            if (strncmp(bl->fatos[k][0], "pill:", 5)) continue;
            const char *tipo = bl->fatos[k][0] + 5;
            int prim = hero && (k == primIdx) && !bl->acaoBloqueada;
            int comIco = (!strcmp(tipo, "desfazer") || !strcmp(tipo, "nav") ||
                          !strcmp(tipo, "encerrar") || !strcmp(tipo, "desfazer-voltar"));
            float w = pillLarguraTxt(bl->fatos[k][1], 0, prim, comIco, 110.0f, 420.0f);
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
        // QktOE: celulas de 192 (capa 192x236 + titulo em ate 2 linhas),
        // 24 entre colunas, fileiras a cada 314; a grade nasce 52 abaixo.
        int show = bl->nTitulos > 6 ? 6 : bl->nTitulos;
        float cellW = 192.0f, gapX = 24.0f;
        float cellH = 294.0f;
        float bx = SUI_X + SUI_PAD_X;
        for (int i = 0; i < show; i++) {
          int col = i % 3;
          int rowOff = i / 3;
          addTargetId(TARG_E5_CARD, nextRow + rowOff, (b << 4) | i,
                      (GfxRect){ bx + (float)col * (cellW + gapX),
                                 curY + 24.0f + (float)rowOff * (cellH + 20.0f),
                                 cellW, cellH },
                      bl->titulos[i].tipo, bl->titulos[i].imdb);
        }
        nextRow += (show + 2) / 3;
      } else if (bl->tipo == SENSE_B_SOFA) {
        int ns = senseacao_sofa_slot_n();
        /* swGsx: passo 168; com 6+ perfis (o9z2A) passo 196 com 7 visiveis */
        float diam = 120.0f, gapX = ns > 5 ? 76.0f : 48.0f;
        int perRow = 8;
        float bx = SUI_X + SUI_PAD_X, passoS = diam + gapX;
        int sIdx = 0, colFoco = 0;
        static float sofaRol;
        /* SENSE.md 9: com 8 perfis, 7 visiveis; o trilho rola ate revelar o foco */
        int nCol = 0;
        for (int i = 0; i < ns && i < 14; i++) {
          int ix = 0, es = 0, sl = 0; char nm[64];
          if (!senseacao_sofa_slot(i, &ix, nm, sizeof nm, &es, &sl)) continue;
          if (oldFocusedTipo == TARG_SOFA_PERFIL && ix == oldFocusedIdx) colFoco = nCol;
          nCol++;
        }
        { int vis = (int)((SUI_CONT_W + gapX) / passoS);
          if (vis < 1) vis = 1;
          if ((float)colFoco * passoS - sofaRol > (float)(vis - 1) * passoS) sofaRol = (float)(colFoco - vis + 1) * passoS;
          if ((float)colFoco * passoS < sofaRol) sofaRol = (float)colFoco * passoS;
          if (sofaRol > (float)(nCol - vis) * passoS) sofaRol = (float)(nCol - vis) * passoS;
          if (sofaRol < 0.0f) sofaRol = 0.0f; }
        for (int i = 0; i < ns && i < 14; i++) {
          int idxSlot = 0, estSlot = 0, selSlot = 0;
          char nomeSlot[64];
          if (!senseacao_sofa_slot(i, &idxSlot, nomeSlot, sizeof nomeSlot, &estSlot, &selSlot))
            continue;
          int col = sIdx % perRow;
          int rowOff = sIdx / perRow;
          addTargetId(TARG_SOFA_PERFIL, nextRow + rowOff, idxSlot,
                      (GfxRect){ bx + (float)col * passoS - sofaRol,
                                 curY + 66.0f + (float)rowOff * 208.0f,
                                 diam, 184.0f },
                      nomeSlot, NULL);
          sIdx++;
        }
        nextRow += (ns + perRow - 1) / perRow;
        if (sIdx == 0) nextRow++;
      } else if (bl->tipo == SENSE_B_TV) {
        int nProp = senseacao_tv_proposta_n();
        if (nProp > 0 && !senseacao_tv_aplicado()) {
          int nLin = senseacao_tv_linha_n();
          int nLinVis = nLin > 8 ? 8 : (nLin > 0 ? nLin : 0);
          float boxY = curY + 34.0f + (float)nLinVis * 70.0f + 8.0f;
          float btnY = boxY + 42.0f + (float)nProp * 28.0f + 12.0f;
          float w = pillLarguraTxt(FT_SENSE_TV_APLICAR, 1, 1, 1, 150.0f, 380.0f);
          addTarget(TARG_TV_APLICAR, nextRow++, 0,
                    (GfxRect){ SUI_X + SUI_PAD_X + 18.0f, btnY, w, SUIP_PILL_H }, NULL);
        }
      } else if (bl->tipo == SENSE_B_MIX) {
        // Os chips de tipo ficam acima da grade (curY + 56 vs curY + 116):
        // registrar TARG_MIX_TIPO antes de TARG_MIX_CARD alinha o foco com Y.
        {
          float cx = SUI_X + SUI_PAD_X;
          float cy = curY + 13.0f;
          for (int m = 0; m < SENSE_MIX_N; m++) {
            const char *lblM = i18n(MIX_CHIP_ROTS[m]);
            float wm = (float)txt_largura(TXT_PAPEL_BODY_L, lblM) + 40.0f;
            if (wm < 80.0f) wm = 80.0f;
            addTargetId(TARG_MIX_TIPO, nextRow, (b << 4) | m,
                        (GfxRect){ cx, cy, wm, 48.0f }, lblM, MIX_CHIP_ROTS[m]);
            cx += wm + 12.0f;
          }
          nextRow++;
        }
        if (bl->nTitulos > 0) {
          int show = bl->nTitulos > 6 ? 6 : bl->nTitulos;
          float cw = 190.0f, gap = 24.0f;
          float bx = SUI_X + SUI_PAD_X;
          float cardY = curY + 84.0f;
          for (int i = 0; i < show; i++) {
            addTargetId(TARG_MIX_CARD, nextRow, (b << 4) | i,
                        (GfxRect){ bx + (float)i * (cw + gap), cardY, cw, SUI_MIX_POST_H + 76.0f },
                        bl->titulos[i].tipo, bl->titulos[i].imdb);
          }
          nextRow++;
        }
      } else if (bl->tipo == SENSE_B_PERGUNTA) {
        if (perguntaTempo(bl)) {
          /* Sense-tempo.html, base 1920: coluna em x+62, passos 44 abaixo,
             mostrador 448 a 573 da coluna e 55 acima dos passos, botoes 58. */
          float cx = SUI_X + 62.0f, base = curY + 34.0f;
          float dx = cx + 573.0f, dy = base - 55.0f;
          float by = base + 310.0f;
          if (S.resp.geracao != dialGer) {
            dialGer = S.resp.geracao;
            /* SENSE.md 12: a ultima duracao confirmada, ou 75 como sugestao */
            dialMin = dialResp > 0 ? dialResp : 75; dialResp = 0; dialMostra = dialDe = (float)dialMin; dialT0 = 0;
          }
          addTarget(TARG_DIAL, nextRow, 0, (GfxRect){ dx, dy, 448.0f, 448.0f }, NULL);
          nextRow++;
          float w[3]; dialLarguras(w);
          addTarget(TARG_DIAL_OK, nextRow, 0, (GfxRect){ cx, by, w[0], 58.0f }, NULL);
          addTarget(TARG_PERGUNTA_PULAR, nextRow, 1, (GfxRect){ cx + w[0] + 14.0f, by, w[1], 58.0f }, NULL);
          addTarget(TARG_DIAL_NOITE, nextRow, 2, (GfxRect){ cx + w[0] + w[1] + 30.0f, by, w[2], 58.0f }, NULL);
          nextRow++;
        } else if (perguntaGuiada(bl)) {
          /* mesma coluna do mostrador: passos, manchete 50 e a grade 2x2 */
          /* JJRj8: coluna de texto a esquerda (x+62) e a grade 2x2 de 278 x 184
             a direita (x+578, passo 294 x 200), Pular na coluna. */
          float cx = SUI_X + 62.0f, base = curY + 34.0f, gx = SUI_X + 578.0f, gy = base - 24.0f;
          int nOpt = bl->nFatos > 4 ? 4 : bl->nFatos;
          if (perguntaNovidade(bl) && nOpt == 3) {
            for (int i = 0; i < 2; i++)
              addTargetId(TARG_PERGUNTA, nextRow, i, (GfxRect){ gx + (float)i * 294.0f, gy, 278.0f, 181.0f },
                          bl->fatos[i][0], NULL);
            addTargetId(TARG_PERGUNTA, nextRow + 1, 2, (GfxRect){ gx, gy + 197.0f, 572.0f, 129.0f },
                        bl->fatos[2][0], NULL);
            nextRow += 2;
          } else {
          for (int i = 0; i < nOpt; i++)
            addTargetId(TARG_PERGUNTA, nextRow + i / 2, i,
                        (GfxRect){ gx + (float)(i % 2) * 294.0f, gy + (float)(i / 2) * 200.0f, 278.0f, 184.0f },
                        bl->fatos[i][0], NULL);
          nextRow += (nOpt + 1) / 2;
          }
          { float w[3]; dialLarguras(w);
            addTarget(TARG_PERGUNTA_PULAR, nextRow, 0, (GfxRect){ cx, base + (perguntaNovidade(bl) ? 273.0f : 310.0f), w[1] + 34.0f, 54.0f }, NULL); }
          nextRow++;
        } else {
        // Cartoes 2x2 de opcao (xenpq): 408 x 120, vao 16; Pular 56 de altura
        // 20 abaixo. fatos[k][0] rotulo, fatos[k][1] apoio.
        float cw = 408.0f, ch = 120.0f, gap = 16.0f;
        float bx = SUI_X + SUI_PAD_X;
        float cy0 = curY + 9.0f;
        int nOpt = bl->nFatos > 4 ? 4 : bl->nFatos;
        for (int i = 0; i < nOpt; i++) {
          int col = i % 2, rowOff = i / 2;
          addTargetId(TARG_PERGUNTA, nextRow + rowOff, i,
                      (GfxRect){ bx + (float)col * (cw + gap), cy0 + (float)rowOff * (ch + gap), cw, ch },
                      bl->fatos[i][0], NULL);
        }
        nextRow += (nOpt + 1) / 2;
        {
          float wSkip = pillLarguraTxt("Pular", 1, 0, 0, 110.0f, 220.0f) + 28.0f;
          addTarget(TARG_PERGUNTA_PULAR, nextRow, 0,
                    (GfxRect){ bx, cy0 + 2.0f * ch + gap + 20.0f, wSkip, 56.0f }, NULL);
          nextRow++;
        }
        }
      } else if (bl->tipo == SENSE_B_DIAG) {
        /* 3 cartoes de etapa focaveis e a fileira de acoes embaixo */
        float cy = curY + 46.0f + diagTopoH(bl);
        float cw = (SUI_CONT_W - 44.0f) / 3.0f;
        for (int nn = 0; nn < 3; nn++)
          addTargetId(TARG_ACAO_SEC, nextRow, 100 + nn,
                      (GfxRect){ SUI_X + SUI_PAD_X + (float)nn * (cw + 22.0f), cy, cw, 206.0f }, NULL, "no");
        nextRow++;
        { float px2 = SUI_X + SUI_PAD_X, py2 = cy + 206.0f + 28.0f;
          for (int k = 0; k < bl->nFatos; k++) {
            if (strncmp(bl->fatos[k][0], "pill:", 5)) continue;
            const char *tipo = bl->fatos[k][0] + 5;
            float w = pillLarguraTxt(bl->fatos[k][1], 0, 0, 1, 120.0f, 420.0f);
            if (!strcmp(tipo, "tentar"))
              addTarget(TARG_TENTAR, nextRow, 0, (GfxRect){ px2, py2, w, SUIP_PILL_H }, NULL);
            else
              addTargetId(TARG_ACAO_SEC, nextRow, k, (GfxRect){ px2, py2, w, SUIP_PILL_H }, NULL, tipo);
            px2 += w + 14.0f;
          }
          nextRow++; }
      }
      curY += ch + 14.0f;
    }
    targetsBlocoAtual = -1;

    // ------- pilulas da sessao do sofa, depois da grade (W9f8qA) -------
    if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0 &&
        S.resp.blocos[0].tipo == SENSE_B_ACAO &&
        S.resp.blocos[0].acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(&S.resp.blocos[0])) {
      const SenseBloco *bl0 = &S.resp.blocos[0];
      float px = SUI_X + SUI_PAD_X;
      float py = curY + 8.0f;
      int nCriadas = 0;
      targetsBlocoAtual = 0;
      for (int k = 0; k < bl0->nFatos; k++) {
        if (strncmp(bl0->fatos[k][0], "pill:", 5)) continue;
        const char *tipo = bl0->fatos[k][0] + 5;
        int comIco = !strcmp(tipo, "desfazer") || !strcmp(tipo, "nav") || !strcmp(tipo, "encerrar");
        float w = pillLarguraTxt(bl0->fatos[k][1], 0, 0, comIco, 110.0f, 420.0f);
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
      targetsBlocoAtual = -1;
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
        if (pagTot > 1 && senseacao_escolha5_ativo()) {
          /* SENSE.md 8: na Escolha 5 a direcao indisponivel some */
          int pag = senseacao_pagina_atual();
          if (pag > 0) {
            float w = pillLarguraTxt(FT_SENSE_PAG_ANTERIOR, 1, 0, 1, 120.0f, 240.0f);
            addTarget(TARG_PAG_ANT, rowBar, 0, (GfxRect){ px, py, w, 48.0f }, NULL);
            px += w + 12.0f;
          }
          if (pag + 1 < pagTot) {
            float w2 = pillLarguraTxt(FT_SENSE_PAG_SEGUINTE, 1, 0, 1, 110.0f, 240.0f);
            addTarget(TARG_PAG_PROX, rowBar, 1, (GfxRect){ px, py, w2, 48.0f }, NULL);
            px += w2 + 12.0f;
          }
          temBarra = 1;
        } else if (pagTot > 1) {
          float w = pillLarguraTxt(FT_SENSE_PAG_ANTERIOR, 1, 0, 1, 120.0f, 240.0f);
          addTarget(TARG_PAG_ANT, rowBar, 0, (GfxRect){ px, py + (senseacao_tv_ativo() ? 4.0f : 0.0f), w, senseacao_mix_ativo() ? SUIP_PILL_H : 48.0f }, NULL);
          px += w + 12.0f;
          float w2 = pillLarguraTxt(FT_SENSE_PAG_SEGUINTE, 1, 0, 1, 110.0f, 240.0f);
          addTarget(TARG_PAG_PROX, rowBar, 1, (GfxRect){ px, py + (senseacao_tv_ativo() ? 4.0f : 0.0f), w2, senseacao_mix_ativo() ? SUIP_PILL_H : 48.0f }, NULL);
          px += w2 + 12.0f;
          /* Ltnmh: no Mix o "1 de 2" mora depois do Seguinte */
          if (senseacao_mix_ativo()) px += (float)txt_largura(TXT_PAPEL_CAPTION, "00 de 00") + 24.0f;
          temBarra = 1;
        }
        if (senseacao_tv_ativo() && senseacao_tv_proposta_n() > 0 && senseacao_tv_aplicado()) {
          if (pagTot > 1) px += 4.0f;
          float w = pillLarguraTxt(FT_SENSE_TV_DESFAZER_TUDO, 1, 1, 1, 150.0f, 380.0f);
          addTarget(TARG_TV_DESFAZER, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          px += w + 16.0f;
          temBarra = 1;
        }
        if (pagTot > 1 && senseacao_escolha5_ativo()) {
          const char *guia = i18n("Suas marcas ficam quando você troca de página");
          float gw = (float)txt_largura(TXT_PAPEL_CAPTION, guia);
          S.pagLabelRect = (GfxRect){ px + 8.0f, py, gw + 24.0f, 48.0f };
          S.temPagLabel = 2;
        }
        // Pick 5 ocupa duas linhas: o Concluir desce para a fileira do progresso
        if (senseacao_escolha5_ativo()) {
          px = SUI_X + SUI_PAD_X;
          py += 76.0f;   /* QktOE: a fileira do progresso 76 abaixo */
          rowBar = nextRow++;
        }
      }
      if (senseacao_escolha5_ativo()) {
        char finBuf[64];
        int cnt0 = senseacao_escolha5_contagem();
        if (cnt0 == 5) snprintf(finBuf, sizeof finBuf, "%s", i18n("Concluir escolha"));
        else snprintf(finBuf, sizeof finBuf, i18n("Concluir · %d de 5"), cnt0);
        float w = pillLarguraTxt(finBuf, 0, cnt0 == 5, 1, 130.0f, 340.0f);
        px += 232.0f;   /* QktOE: barra de 208 + 24 */
        if (cnt0 == 5) px = SUI_X + SUI_W - SUI_PAD_BASE - w;   /* lPgMf: completo, a direita */
        addTarget(TARG_E5_CONCLUIR, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
        px += w + 16.0f;
        temBarra = 1;
      } else if (senseacao_sofa_ativo()) {
        int ativo = (sensesofa_ativo && sensesofa_ativo());
        if (ativo) {
          float w = pillLarguraTxt(FT_SENSE_SOFA_ENCERRAR, 1, 0, 1, 140.0f, 340.0f);
          addTarget(TARG_SOFA_ENCERRAR, rowBar, 9, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          px += w + 16.0f;
        }
        float w;
        {
          int nSelC = senseacao_sofa_contagem();
          if (nSelC >= 2) {
            w = pillLarguraTxt(FT_SENSE_SOFA_COMBINAR, 1, 1, 1, 120.0f, 340.0f);
          } else {
            char combBuf[80];
            int faltamC = 2 - nSelC;
            snprintf(combBuf, sizeof combBuf,
                     i18n(faltamC == 1 ? "Combinar · marque mais %d" : "Combinar · marque %d"),
                     faltamC);
            w = pillLarguraTxt(combBuf, 0, 0, 1, 180.0f, 420.0f);
          }
        }
        addTarget(TARG_SOFA_COMBINAR, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
        px += w + 16.0f;
        temBarra = 1;
      } else if (senseacao_mix_ativo()) {
        int temTit = (S.resp.nBlocos > 0 && S.resp.blocos[0].nTitulos > 0);
        int fixado = senseacao_mix_fixado();
        if (temTit) {
          float w = pillLarguraTxt(FT_SENSE_MIX_SORTEAR_OUTRO, 1, 0, 1, 150.0f, 340.0f);
          addTarget(TARG_MIX_SORTEAR, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          px += w + 16.0f;
          float w2 = pillLarguraTxt(fixado ? FT_SENSE_OV_DESFAZER : FT_SENSE_MIX_FIXAR_HOME,
                                    1, 0, 1, 130.0f, 340.0f);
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
        const char *rotulo = i18n(S.resp.sugestoes[i]);
        float w = (float)txt_largura(TXT_PAPEL_BODY_L, rotulo) + 78.0f;
        if (w < 150.0f) w = 150.0f;
        if (w > SUI_CONT_W) w = SUI_CONT_W;
        if (cx + w > SUI_X + SUI_W - SUI_PAD_BASE && cx > SUI_X + SUI_PAD_X + 1.0f) {
          cx = SUI_X + SUI_PAD_X;
          cy += 64.0f;
          rowS++;
        }
        addTarget(TARG_SUG_RESP, rowS, i, (GfxRect){ cx, cy, w, 52.0f }, rotulo);
        cx += w + 16.0f;
      }
      curY = cy + 52.0f;
    }

    S.conteudoFim = curY + S.scrollY;
    {
      /* UWCYc: no comparar em duas colunas a ilha fecha 42 px abaixo dos
       * chips; o respiro generico de 48 px deixava o rodape longo demais. */
      float folgaFim = (S.resp.nBlocos == 1 && S.resp.blocos[0].tipo == SENSE_B_COMPARAR &&
                        S.resp.blocos[0].nTitulos == 2) ? 14.0f : 20.0f;
      float h = (S.conteudoFim + folgaFim - SUI_Y) + SUI_PAD_BOT;
      S.stageH = h > SUI_H_MAX ? SUI_H_MAX : h;
    }
  } else {
    // -------- estado de repouso (vazio / voz) --------
    if (S.est != SENSE_EST_ERRO) {
      if (S.ouvindo) {
        // Ouvindo (unHGa): apenas a ilha de 82 px.
        S.conteudoFim = SUI_BAR_PILL_Y + SUI_BAR_H + 14.0f;
      } else {
        // O7-07 (rfEqe): "Como posso ajudar?" e a grade 2 x 2 de exemplos
        // (545 x 112, vao 16). OK copia a frase para o campo; enviar e outro OK.
        float cy = SUI_Y + 185.0f;
        float cw = (SUI_CONT_W - 16.0f) * 0.5f;
        for (int i = 0; i < 4; i++)
          addTarget(TARG_SUG_IDLE, 1 + i / 2, i,
                    (GfxRect){ SUI_X + SUI_PAD_X + (float)(i % 2) * (cw + 16.0f), cy + (float)(i / 2) * 128.0f, cw, 112.0f },
                    i18n(O77_FRASE[i]));
        S.conteudoFim = cy + 2.0f * 128.0f - 16.0f + 12.0f;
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
    if (cenaSaude()) {
      /* D8-09: Diagnosticar; D8-10 (pagina nova): 1a acao de servico ou o paginador */
      for (int i = 0; i < S.nTargs && picked < 0; i++)
        if (sauPagMudou ? S.targs[i].tipo == TARG_RETOMAR_ADDON : !strcmp(S.targs[i].id, "saude-diag")) picked = i;
      for (int i = 0; i < S.nTargs && picked < 0; i++)
        if (S.targs[i].tipo == TARG_PAG_ANT || S.targs[i].tipo == TARG_PAG_PROX) picked = i;
      sauPagMudou = 0;
      if (picked >= 0) S.foco = picked;
    } else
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

  if (t->tipo == TARG_LISTA_CANCELAR || t->tipo == TARG_LISTA_CRIAR ||
      t->tipo == TARG_OVERLAY_RESULTADOS) {
    if (t->tipo == TARG_OVERLAY_RESULTADOS) {
      senseacao_overlay_resultados(S.resp.geracao);
      S.ultimaGenFoco = 0;
    } else {
      if (t->tipo == TARG_LISTA_CRIAR) S.ultimaGenFoco = 0;
      senseacao_overlay_lista(S.resp.geracao, t->tipo == TARG_LISTA_CRIAR);
    }
    S.est = senseacao_overlay_estado(&S.resp);
    construirTargets(0.0f);
    return;
  }
  if (t->tipo == TARG_OVERLAY_FECHAR) {
    senseui_fechar();
    return;
  }

  if (t->tipo == TARG_CANCELAR) {
    senseacao_cancelar();
    /* I1-04 (TlIUr): o pedido reaberto pela pilula e cancelado volta ao
       relogio neutro e devolve o controle a origem */
    if (abertaDaIlha) { abertaDaIlha = 0; senseui_fechar(); return; }
    S.est = senseacao_overlay_estado(&S.resp);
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
      S.est = senseacao_overlay_estado(&S.resp);
      construirTargets(0.0f);
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_RETOMAR_ADDON) {
    if (t->id[0] && senseacao_retomar_addon(t->id)) {
      S.est = senseacao_overlay_estado(&S.resp);
      S.ultimaGenFoco = S.resp.geracao;
      construirTargets(0.0f);
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_PAG_ANT || t->tipo == TARG_PAG_PROX) {
    int dir = (t->tipo == TARG_PAG_PROX) ? 1 : -1;
    if (cenaSaude()) sauPagMudou = 1;
    if (senseacao_pagina_mover(dir)) {
      if (cenaSaude()) {   /* D8-10: a geracao nova escolhe o foco */
        S.est = senseacao_overlay_estado(&S.resp);
        S.scrollY = S.scrollAlvo = 0.0f;
        construirTargets(0.0f);
        garantirFocoValido();
        return;
      }
      S.est = senseacao_overlay_estado(&S.resp);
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
      S.est = senseacao_overlay_estado(&S.resp);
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
      S.est = senseacao_overlay_estado(&S.resp);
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
      S.est = senseacao_overlay_estado(&S.resp);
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
      S.est = senseacao_overlay_estado(&S.resp);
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
      S.est = senseacao_overlay_estado(&S.resp);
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
    S.est = senseacao_overlay_estado(&S.resp);
    S.ultimaGenFoco = 0;
    construirTargets(0.0f);
    garantirFocoValido();
    return;
  }
  if (t->tipo == TARG_TV_DESFAZER) {
    senseacao_tv_desfazer_tudo();
    S.est = senseacao_overlay_estado(&S.resp);
    S.ultimaGenFoco = 0;
    construirTargets(0.0f);
    garantirFocoValido();
    return;
  }
  if (t->tipo == TARG_MIX_TIPO) {
    int m = t->idx & 0xF;
    if (senseacao_mix_trocar_tipo(m)) {
      S.est = senseacao_overlay_estado(&S.resp);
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
        S.est = senseacao_overlay_estado(&S.resp);
        S.ultimaGenFoco = S.resp.geracao;
        construirTargets(0.0f);
        garantirFocoValido();
      }
    }
    return;
  }
  if (t->tipo == TARG_MIX_SORTEAR) {
    if (senseacao_mix_sortear_outro()) {
      S.est = senseacao_overlay_estado(&S.resp);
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
    S.est = senseacao_overlay_estado(&S.resp);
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
    S.est = senseacao_overlay_estado(&S.resp);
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
    if (S.frase[0]) submeterPedido(S.frase, S.ultimoPedido[0] ? S.ultimoPedido : S.frase);
    return;
  }
  if (t->tipo == TARG_VER_SAUDE) {
    copiarTxtUi(S.pedTela, sizeof S.pedTela, "diagnostico");
    senseui_fechar();
    return;
  }
  if (t->tipo == TARG_ACAO_SEC && !strncmp(t->id, "saude-", 6)) {
    if (!strcmp(t->id, "saude-diag")) { copiarTxtUi(S.pedTela, sizeof S.pedTela, "diagnostico"); senseui_fechar(); }
    else if (!strcmp(t->id, "saude-gosto")) { copiarTxtUi(S.pedTela, sizeof S.pedTela, "gosto"); senseui_fechar(); }
    else if (!strcmp(t->id, "saude-desfazer") || !strncmp(t->id, "saude-df", 8))
      copiarTxtUi(S.pedTela, sizeof S.pedTela, t->id);
    else if (!strcmp(t->id, "saude-tv")) {
      int dock = daDock;
      SensePedidoLocal ped = { .tipo = SENSE_PED_AVALIAR_TV };
      senseui_abrir_pedido(ped);
      daDock = dock;
    }
    return;
  }
  if (t->tipo == TARG_ACAO_SEC) {
    // Acoes secundarias de leitura (ex.: "Voltar à resposta", "Avisar quando
    // tiver fonte") mantem a cena; a de undo reexecuta o fluxo do Desfazer.
    // O1-05: "Voltar a resposta" reabre a resposta Pronta que originou o
    // salvamento, com o foco no titulo desfeito (ou no 1o poster); sem ela
    // (um pedido novo a substituiu), o overlay fecha e o foco volta a origem.
    if (!strcmp(t->id, "desfazer-voltar")) {
      char ancora[64] = "";
      for (int b = 0; b < S.resp.nBlocos && !ancora[0]; b++)
        if (S.resp.blocos[b].nTitulos > 0) copiarTxtUi(ancora, sizeof ancora, S.resp.blocos[b].titulos[0].imdb);
      if (!senseacao_voltar_resposta()) { senseui_fechar(); return; }
      S.est = senseacao_overlay_estado(&S.resp);
      construirTargets(0.0f);
      S.foco = -1;
      for (int i = 0; i < S.nTargs && ancora[0]; i++)
        if (S.targs[i].tipo == TARG_TITULO) {
          int bb = S.targs[i].idx >> 4, ti = S.targs[i].idx & 0xF;
          if (bb < S.resp.nBlocos && ti < S.resp.blocos[bb].nTitulos &&
              !strcmp(S.resp.blocos[bb].titulos[ti].imdb, ancora)) { S.foco = i; break; }
        }
      if (S.foco < 0)
        for (int i = 0; i < S.nTargs; i++) if (S.targs[i].tipo == TARG_TITULO) { S.foco = i; break; }
      if (S.foco < 0) S.foco = 0;
      garantirFocoValido();
      return;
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
  if (cenaTempo() && (t->tipo == TARG_DIAL || t->tipo == TARG_DIAL_OK || t->tipo == TARG_PERGUNTA_PULAR || t->tipo == TARG_DIAL_NOITE)) {
    // OK no mostrador = Continuar; Editar tempo devolve ao mostrador.
    if ((t->tipo == TARG_DIAL_OK || t->tipo == TARG_DIAL) && dialResp > 0 && t->tipo == TARG_DIAL_OK) {
      dialResp = 0;
      for (int i = 0; i < S.nTargs; i++) if (S.targs[i].tipo == TARG_DIAL) S.foco = i;
      return;
    }
    dialResp = (t->tipo == TARG_DIAL || t->tipo == TARG_DIAL_OK) ? dialMin : t->tipo == TARG_DIAL_NOITE ? -1 : -2;
    { char prox[96];
      if (dialResp == -2) snprintf(prox, sizeof prox, "escolha guiada|pular");
      else snprintf(prox, sizeof prox, "escolha guiada|m=%d", dialResp > 0 ? dialResp : 0);
      pedirGuiada(prox); }
    return;
  }
  if (t->tipo == TARG_PERGUNTA || t->tipo == TARG_PERGUNTA_PULAR) {
    { const SenseBloco *bq = (t->bloco >= 0 && t->bloco < S.resp.nBlocos) ? &S.resp.blocos[t->bloco] : NULL;
      if (bq && !strncmp(bq->acaoAlvo, "escolha guiada|", 15)) {
        char prox[160];
        if (t->tipo == TARG_PERGUNTA_PULAR) snprintf(prox, sizeof prox, "escolha guiada|pular");
        else snprintf(prox, sizeof prox, "escolha guiada|r=%d", t->idx);
        pedirGuiada(prox);
        return;
      } }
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
    /* O7-07: o exemplo vira a frase editavel; so o envio explicito pede */
    if (t->frase[0]) {
      copiarTxtUi(S.frase, sizeof S.frase, t->frase);
      for (int i = 0; i < S.nTargs; i++) if (S.targs[i].tipo == TARG_INPUT) { S.foco = i; break; }
    }
    return;
  }
  if (t->tipo == TARG_SUG_RESP) {
    if (t->frase[0] && t->idx >= 0 && t->idx < S.resp.nSugestoes)
      submeterPedido(t->frase, S.resp.sugestoes[t->idx]);
    return;
  }
}

static void registrarAlvoRecorte(int idx, GfxRect r) {
  float vx0 = SUI_X + SUI_PAD_X;
  float vx1 = SUI_X + SUI_W - SUI_PAD_BASE;
  float vy0 = SUI_VIEW_Y;
  float vy1 = SUI_VIEW_Y + SUI_VIEW_H;
  float x0 = r.x < vx0 ? vx0 : r.x;
  float y0 = r.y < vy0 ? vy0 : r.y;
  float x1 = r.x + r.w > vx1 ? vx1 : r.x + r.w;
  float y1 = r.y + r.h > vy1 ? vy1 : r.y + r.h;
  if (x1 <= x0 || y1 <= y0) return;
  ponteiro_alvo(x0, y0, x1 - x0, y1 - y0, focarPonteiro, ativarPonteiro, idx, 0);
}

/* D8-09: duas colunas — Cima/Baixo ficam na coluna; Esq/Dir andam na linha e
 * atravessam para a outra coluna pela altura mais proxima. Cima no topo da
 * coluna volta ao campo. */
static void sauMover(int dx, int dy) {
  const SuiTarg *c = &S.targs[S.foco];
  float meio = SUI_X + 740.0f;
  float cx = c->r.x + c->r.w * 0.5f, cy = c->r.y + c->r.h * 0.5f;
  int colC = cx >= meio, best = -1;
  float bestD = 1e9f;
  if (c->tipo == TARG_INPUT) {
    if (dy > 0) for (int i = 0; i < S.nTargs; i++) if (!strcmp(S.targs[i].id, "saude-diag")) { S.foco = i; return; }
    return;
  }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    float tx = t->r.x + t->r.w * 0.5f, ty = t->r.y + t->r.h * 0.5f, d;
    if (i == S.foco || t->tipo == TARG_INPUT) continue;
    if (dy) {
      if ((tx >= meio) != colC) continue;
      if (dy > 0 ? ty <= cy + 1.0f : ty >= cy - 1.0f) continue;
      d = fabsf(ty - cy) * 4.0f + fabsf(tx - cx);
    } else {
      if (dx > 0 ? tx <= cx + 1.0f : tx >= cx - 1.0f) continue;
      d = fabsf(ty - cy) * 3.0f + fabsf(tx - cx);
    }
    if (d < bestD) { bestD = d; best = i; }
  }
  if (best >= 0) S.foco = best;
  else if (dy < 0) for (int i = 0; i < S.nTargs; i++) if (S.targs[i].tipo == TARG_INPUT) { S.foco = i; return; }
}

static void moverFocoVertical(int dir) {
  if (S.nTargs < 2) return;
  garantirFocoValido();
  if (cenaSaude()) { sauMover(0, dir); return; }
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
  if (cenaSaude()) { sauMover(dir, 0); return; }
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
  verificarTrocaPerfilSessao(1);
  if (!e || !S.aberta) return;
  if (st_evento && st_evento(e)) return;

  if ((S.est == SENSE_EST_PENSANDO || S.overlay) && e->type == SDL_TEXTINPUT) return;
  if (daDock && e->type == SDL_KEYDOWN && e->key.repeat &&
      (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER)) return;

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

  // O7: pergunta local nao e uma resposta para reabrir pela ilha.
  // Backspace continua editando quando o campo tem foco.
  if (nv_tecla_voltar(e) && S.est == SENSE_EST_PRONTO && cenaGuiada() &&
      !(k == SDLK_BACKSPACE && S.frase[0] && S.foco >= 0 &&
        S.foco < S.nTargs && S.targs[S.foco].tipo == TARG_INPUT)) {
    if (e->key.repeat) return;
    if (senseacao_guiada_pode_voltar()) {
      pedirGuiada("escolha guiada|voltar");
      return;
    }
    voltarDock = daDock;
    recolhida = 0;
    duracaoA = .24f;
    senseui_fechar();
    senseacao_limpar();
    if (voltarDock) S.alpha = 0;
    return;
  }

  if (k == SDLK_BACKSPACE && S.frase[0]) {
    if (S.est != SENSE_EST_PENSANDO && !S.overlay) apagarUltimoCharUtf8(S.frase);
    return;
  }

  if (nv_tecla_voltar(e)) {
    if (S.overlay == OVERLAY_CONFIRMA) {
      acionarTarget(0);
    } else {
      /* D8-08 (G175v): o pedido que nasceu na Dock volta a Dock com a frase;
         a resposta continua reabrivel pela ilha */
      voltarDock = daDock && S.aberta;
      recolhida = S.est == SENSE_EST_PENSANDO || S.est == SENSE_EST_PRONTO || S.est == SENSE_EST_ERRO;
      duracaoA = recolhida ? .36f : .24f;
      senseui_fechar();
      if (voltarDock) S.alpha = 0;
    }
    return;
  }

  // O7-01: no mostrador <- / -> mexem no rascunho (sem dar a volta), Baixo
  // vai a Pular; dos botoes Cima volta ao mostrador.
  { SuiTargTipo ft = (S.foco >= 0 && S.foco < S.nTargs) ? S.targs[S.foco].tipo : TARG_NENHUM;
    if (cenaTempo() && ft == TARG_DIAL) {
      if (k == SDLK_LEFT || k == SDLK_RIGHT) { dialDefinir(dialMin + (k == SDLK_RIGHT ? 15 : -15)); return; }
      if (k == SDLK_DOWN) { for (int i = 0; i < S.nTargs; i++) if (S.targs[i].tipo == TARG_PERGUNTA_PULAR) S.foco = i; return; }
      if (k == SDLK_UP) return;
    }
    if (cenaTempo() && k == SDLK_UP && (ft == TARG_DIAL_OK || ft == TARG_PERGUNTA_PULAR || ft == TARG_DIAL_NOITE)) {
      for (int i = 0; i < S.nTargs; i++) if (S.targs[i].tipo == TARG_DIAL) S.foco = i;
      return;
    } }
  if (k == SDLK_UP) { moverFocoVertical(-1); return; }
  if (k == SDLK_DOWN) { moverFocoVertical(1); return; }
  if (k == SDLK_LEFT) { moverFocoHorizontal(-1); return; }
  if (k == SDLK_RIGHT) { moverFocoHorizontal(1); return; }

  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT || k == SDLK_SPACE) && !e->key.repeat) {
    SuiTargTipo fTipo = (S.foco >= 0 && S.foco < S.nTargs) ? S.targs[S.foco].tipo : TARG_NENHUM;
    if (fTipo == TARG_SUG_IDLE || fTipo == TARG_SUG_RESP) {
      acionarTarget(S.foco);
    } else if (S.frase[0] && fTipo == TARG_INPUT) {
      submeterFrase(S.frase);
    } else if (S.frase[0] && S.est == SENSE_EST_LIVRE && fTipo == TARG_NENHUM) {
      submeterFrase(S.frase);
    } else {
      acionarTarget(S.foco);
    }
    return;
  }

  if (S.est == SENSE_EST_PENSANDO || S.overlay) return;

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
  verificarTrocaPerfilSessao(1);
  int red = ajustes_animacoes_reduzidas();
  float alvoA = S.aberta ? 1.0f : 0.0f;
  // Progresso linear no tempo (relogio do quadro); a curva entra no desenho.
  // Interromper parte do valor atual, sem enfileirar.
  /* atualizacao 15/12 §3: no reduzido, I1/I2 (recolher na ilha 360 /
     reabrir dela 480) dissolvem em 120 ms; o resto segue nos 200 ms. */
  { float step = dt / (red ? (duracaoA > .25f ? .12f : .20f) : duracaoA);
    (void)alvoA;
    if (S.aberta) { S.alpha += step; if (S.alpha > 1.0f) S.alpha = 1.0f; }
    else { S.alpha -= step; if (S.alpha < 0.0f) S.alpha = 0.0f; } }
  if (S.aberta && S.alpha > 0.999f) S.alpha = 1.0f;
  if (!S.aberta && S.alpha < 0.01f) {
    S.alpha = 0.0f;
    S.dotAlpha = 0.0f;
    liberarMinis();
    return;
  }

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
  S.est = senseacao_overlay_estado(&S.resp);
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

}

// ------------------------------------------------------------ desenho --------
// Estado semantico da lavagem/orbe: 0 = neutro/prismatico, 1 = verde (feito/aplicado),
// 2 = vermelho (erro/bloqueado), 3 = ambar (desfeito)
static int senseWashEstado(void) {
  if (S.est == SENSE_EST_ERRO) return 2;
  if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
    const SenseBloco *bl = &S.resp.blocos[0];
    if (bl->tipo == SENSE_B_ACAO) {
      if (bl->acaoBloqueada) return 2;
      if (bl->acaoDesfeita || S.resp.undoDesfeito) return 3;
      if (bl->acaoExecutada) return 1;
    } else if (bl->tipo == SENSE_B_TV) {
      if (S.resp.undoDesfeito) return 3;
      if (senseacao_tv_aplicado()) return 1;
    } else if (bl->tipo == SENSE_B_MIX && senseacao_mix_fixado()) {
      return 1;
    }
  }
  return 0;
}

// Lavagem O1-M1: assada em 320x180 (passes <= 2), recortada dentro do palco sem vazar 1 px.
static void desenharAuroraTopo(GfxRect stage, float a, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  int passo = red ? 0 : (int)((agora / 66u) % 180u);
  int washModo = senseWashEstado();
  float washH = stage.h - 2.0f;
  if (washH > 340.0f) washH = 340.0f;
  if (washH < 8.0f) washH = 8.0f;
  GfxRecorteAnt ant = gfx_recorte_dentro(stage.x + 1.0f, stage.y + 1.0f, stage.w - 2.0f, washH);
  S.washPasses = 0;

  if (!gfx_mini_ativo() && gfx_mini_alvo(&lavagem, 320, 180)) {
    if (!lavagem.tex || lavagemRed != red || lavagemPasso != passo || lavagemModo != washModo) {
      float t = red ? 0.0f : ((float)passo / 180.0f) * 6.2831853f;
      float cx1 = 320.0f * (0.26f + 0.10f * sinf(t));
      float cx2 = 320.0f * (0.56f + 0.08f * cosf(t * 0.8f));
      float cx3 = 320.0f * (0.82f + 0.08f * sinf(t * 1.1f));
      GfxRect alvo = { 0.0f, 0.0f, 320.0f, 180.0f };
      gfx_mini_comecar(&lavagem, 0.0f, 0.0f, 1.0f);
      if (washModo == 1) {
        gfx_luz_canto(alvo, 0.0f, cx1, 14.0f, 185.0f, GFX_TOK_RGB(NV_C_MINT), 0.28f);
        gfx_luz_canto(alvo, 0.0f, cx2, 18.0f, 195.0f, GFX_TOK_RGB(NV_C_GREEN), 0.28f);
        gfx_luz_canto(alvo, 0.0f, cx3, 22.0f, 175.0f, GFX_TOK_RGB(NV_C_SENSE_BLUE), 0.14f);
      } else if (washModo == 2) {
        gfx_luz_canto(alvo, 0.0f, cx1, 14.0f, 185.0f, GFX_TOK_RGB(NV_C_STATUS_RED), 0.30f);
        gfx_luz_canto(alvo, 0.0f, cx2, 18.0f, 195.0f, GFX_TOK_RGB(NV_C_ROSE), 0.26f);
        gfx_luz_canto(alvo, 0.0f, cx3, 22.0f, 175.0f, GFX_TOK_RGB(NV_C_SENSE_VIOLET), 0.16f);
      } else if (washModo == 3) {
        gfx_luz_canto(alvo, 0.0f, cx1, 14.0f, 185.0f, GFX_TOK_RGB(NV_C_AMBER), 0.30f);
        gfx_luz_canto(alvo, 0.0f, cx2, 18.0f, 195.0f, GFX_TOK_RGB(NV_C_SENSE_BLUE), 0.16f);
        gfx_luz_canto(alvo, 0.0f, cx3, 20.0f, 185.0f, GFX_TOK_RGB(NV_C_GOLD), 0.28f);
      } else {
        gfx_luz_canto(alvo, 0.0f, cx1, 14.0f, 175.0f, GFX_TOK_RGB(NV_C_SENSE_CYAN), 0.30f);
        gfx_luz_canto(alvo, 0.0f, cx2, 18.0f, 195.0f, GFX_TOK_RGB(NV_C_SENSE_BLUE), 0.28f);
        gfx_luz_canto(alvo, 0.0f, cx3, 24.0f, 185.0f, GFX_TOK_RGB(NV_C_SENSE_VIOLET), 0.34f);
        gfx_luz_canto(alvo, 0.0f, 224.0f, 10.0f, 140.0f, GFX_TOK_RGB(NV_C_SENSE_MAGENTA), 0.18f);
      }
      gfx_mini_terminar();
      lavagemRed = red;
      lavagemPasso = passo;
      lavagemModo = washModo;
    }
    gfx_mini_desenhar(&lavagem, (GfxRect){ stage.x, stage.y, stage.w, washH }, (float)NV_R_PANEL_LG, 0.88f * a);
    S.washPasses = 1;
  } else {
    unsigned c1 = (washModo == 1) ? NV_C_GREEN
                : (washModo == 2) ? NV_C_STATUS_RED
                : (washModo == 3) ? NV_C_AMBER : NV_C_SENSE_CYAN;
    unsigned c2 = (washModo == 1) ? NV_C_MINT
                : (washModo == 2) ? NV_C_ROSE
                : (washModo == 3) ? NV_C_GOLD : NV_C_SENSE_VIOLET;
    gfx_luz_canto(stage, normR((float)NV_R_PANEL_LG, stage.h), stage.w * 0.30f, -18.0f, 480.0f,
                  GFX_TOK_RGB(c1), 0.22f * a);
    gfx_luz_canto(stage, normR((float)NV_R_PANEL_LG, stage.h), stage.w * 0.72f, -18.0f, 480.0f,
                  GFX_TOK_RGB(c2), 0.22f * a);
    S.washPasses = 2;
  }

  gfx_recorte_voltar(ant);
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
static const char *posterSense(const SenseTitulo *st, char *url, size_t cap) {
#ifdef NV_SHOT_HOOKS
  if (getenv("NV_SENSE_POSTER_LOCAL")) return st->poster;
#endif
  if (ajustes_idioma() != IDIOMA_EN) return st->poster;
  size_t n = strlen(st->imdb);
  if (n <= 2 || strncmp(st->imdb, "tt", 2) || strspn(st->imdb + 2, "0123456789") != n - 2)
    return "";
  snprintf(url, cap, "https://images.metahub.space/poster/medium/%s/img", st->imdb);
  return url;
}

static GLuint texturaPosterSense(const SenseTitulo *st, float largura) {
  char url[160];
  const char *poster = posterSense(st, url, sizeof url);
  return poster[0] ? tex_obter_larg(poster, largura) : 0;
}


// A MARCA DO SENSE (o simbolo das pranchas, sense-o1-mark parado): disco no
// azul fixo do Sense com a estrela branca. Usada no campo e em Cancelar.
static void marcaSense(GfxRect r, float a) {
  /* X5: estrela branca de 4 pontas num anel lilas */
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_1B223A), a);
  gfx_anel(r, 0.5f, r.w * 0.09f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), a);
  { float k = r.w * 0.52f;
    gfx_icone((GfxRect){ r.x + (r.w - k) * 0.5f, r.y + (r.h - k) * 0.5f, k, k }, "aj_sparkle", 1, 1, 1, a); }
}
// Foco sem aro (Contorno do vidro desligado): o preenchimento #30456F do Sense.
static void focoSense(GfxRect r, float raio, float f, float a) {
  if (f <= 0.05f) return;
  if (ajustes_vidro_contorno()) gfx_anel(r, raio, 2.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.92f * f * a);
  else gfx_cor(r, raio, GFX_TOK_RGB(NV_C_HOME21_C_30456F), f * a);
}
static int posterGradeDuas = 0;
static int acaoTemPartSessao(const SenseBloco *bl);
static int sofaSessaoCena(void) {
  return S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 1 && S.resp.blocos[0].tipo == SENSE_B_ACAO &&
         S.resp.blocos[0].acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(&S.resp.blocos[0]);
}
static void desenharPosterGrade(const SenseTitulo *st, GfxRect r, float foco, float a) {
  GfxRect imgR = { r.x, r.y, r.w, r.h - 76.0f };   /* o cartaz e a altura menos titulo + meta */
  GLuint tex = st->poster[0] ? texturaPosterSense(st, imgR.w) : 0;
  float ar = 0.0f, ag = 0.0f, ab = 0.0f;
  ajustes_acento(&ar, &ag, &ab);

  if (tex) {
    gfx_rect(imgR, tex, GFX_CARD, foco, 0.0f, 0.0f, normR(16.0f, imgR.h), 1.0f, 1, 1, a);
  } else {
    gfx_cor(imgR, normR(16.0f, imgR.h), GFX_TOK_RGB(NV_C_SOLID_INFO), 0.94f * a);
    gfx_luz_canto(imgR, normR(16.0f, imgR.h), 30.0f, 30.0f, 140.0f,
                  GFX_TOK_RGB(NV_C_SENSE_BLUE), 0.18f * a);
  }
  if (foco > 0.05f && ajustes_vidro_contorno()) {
    gfx_anel(imgR, normR(16.0f, imgR.h), 3.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.95f * foco * a);
  }

  // Ltnmh/Z01Irc/D8S0lj/xL4PF: o slot do titulo e SEMPRE de 2 linhas (como no
  // ref) — assim a linha de meta nasce na mesma coordenada em todos os cards
  // e nunca e empurrada para dentro da borda superior dos botoes do rodape
  // quando um titulo quebra em 2 linhas.
  // RTtYK: titulo 21/500 22 abaixo do cartaz (uma linha) e a meta 33 abaixo.
  /* Ltnmh: no Mix o titulo longo quebra em 2 linhas e a meta desce junto */
  float desce = 0.0f;
  if (posterGradeDuas && (float)txt_largura(TXT_PAPEL_BODY, st->titulo) > r.w - 4.0f) {
    txt_bloco_corta_bruto(TXT_PAPEL_BODY, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY),
                          r.x, r.y + imgR.h + 22.0f - 4.0f - 2.0f, r.w - 4.0f, 22.0f, a, 2);
    desce = 22.0f;
  } else
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_PAPEL_BODY, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, r.w - 4.0f),
                       r.x, r.y + imgR.h + 22.0f - 4.0f, a);
  {
    const char *sub = st->motivo[0] ? st->motivo : (st->ano[0] ? st->ano : "");
    if (sub[0]) {
      float sy = r.y + imgR.h + 55.0f - 2.0f + desce;
      txt_bloco_corta_bruto(TXT_PAPEL_CAPTION, sub, GFX_TOK_BYTES(NV_C_GLASS_MUT),
                            r.x + 2.0f, sy, r.w - 4.0f, 18.0f, a * 0.92f, 1);
    }
  }
}

// Pilula de vidro com [icone] + rotulo centralizado; primaria usa peso 700 (Decisao #9).
// X13: o icone pelo sentido do rotulo (as pranchas trazem um em cada acao).
// "@sense" = o anel do Sense.
static const char *iconeDoRotulo(const char *rot) {
  char l[96];
  size_t i;
  if (!rot) return NULL;
  for (i = 0; rot[i] && i + 1 < sizeof l; i++) l[i] = (char)tolower((unsigned char)rot[i]);
  l[i] = 0;
  if (strstr(l, "saved") || strstr(l, "salvos") || strstr(l, "save") || strstr(l, "salvar")) return "aj_bookmark";
  if (strstr(l, "resume") || strstr(l, "retomar") || strstr(l, "open") || strstr(l, "abrir") || strstr(l, "watch") || strstr(l, "assistir")) return "aj_play";
  if (strstr(l, "start") || strstr(l, "inicio")) return "aj_rotate-ccw";
  if (strstr(l, "alert") || strstr(l, "avis") || strstr(l, "lembr")) return "aj_bell";
  if (strstr(l, "similar") || strstr(l, "parecid")) return "@sense";
  if (strstr(l, "undo") || strstr(l, "desfazer")) return "aj_rotate-ccw";
  if (strstr(l, "end session") || strstr(l, "encerrar")) return "aj_log-out";
  if (strstr(l, "couch") || strstr(l, "sof")) return "aj_users";
  if (strstr(l, "close") || strstr(l, "fechar")) return "aj_x";
  if (strstr(l, "try again") || strstr(l, "tentar")) return "aj_rotate-cw";
  return NULL;
}
static void desenharPilhaVidroIco(GfxRect r, const char *rotulo, int ehChaveI18n,
                                  float foco, float a, int primaria, int brilho,
                                  const char *icone) {
  float ar = 0.0f, ag = 0.0f, ab = 0.0f;
  float tintaAcento = ajustes_acento_tinta(&ar, &ag, &ab);
  int usarAcento = primaria;
  float rp = 0.5f;

  // VdQGs (X10-X12): foco = pilula clara #F2F6FF com tinta #101827; primaria
  // em repouso = azul do Sense #A4BBFF com tinta #101934 (nunca a cor do
  // perfil); secundaria = #1E2130 sem borda. O aro so com Contorno do vidro.
  (void)ar; (void)ag; (void)ab; (void)tintaAcento;
  float fo = foco > 1.0f ? 1.0f : (foco < 0.0f ? 0.0f : foco);
  float br0, bg0, bb0;
  if (usarAcento) { br0 = GFX_HEXBYTE_F(0xA4); bg0 = GFX_HEXBYTE_F(0xBB); bb0 = 1.0f; }
  else { br0 = GFX_HEXBYTE_F(0x1E); bg0 = GFX_HEXBYTE_F(0x21); bb0 = GFX_HEXBYTE_F(0x30); }
  gfx_cor(r, rp, br0 + (GFX_HEXBYTE_F(0xF2) - br0) * fo, bg0 + (GFX_HEXBYTE_F(0xF6) - bg0) * fo, bb0 + (1.0f - bb0) * fo, a);
  if (fo > 0.05f && ajustes_vidro_contorno()) gfx_anel_fora(r, rp, 3.0f, 2.0f, 1, 1, 1, 0.92f * fo * a);

  int tr, tg, tb;
  { int r0 = usarAcento ? 0x10 : 0xF3, g0 = usarAcento ? 0x19 : 0xF2, b0 = usarAcento ? 0x34 : 0xEF;
    tr = r0 + (int)((0x10 - r0) * fo); tg = g0 + (int)((0x18 - g0) * fo); tb = b0 + (int)((0x27 - b0) * fo); }

  if (brilho) {
    // RTtYK: o icone ✦ (sparkles) branco de 20 antes do rotulo.
    float gx = r.x + 24.0f;
    /* X13: o anel do Sense (estrela em anel lilas), nao a faisca */
    { GfxRect ic = { gx, r.y + r.h * 0.5f - 10.0f, 20.0f, 20.0f };
      gfx_anel(ic, 0.5f, 2.0f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), a);
      gfx_icone((GfxRect){ ic.x + 4.0f, ic.y + 4.0f, 12.0f, 12.0f }, "aj_sparkle",
                (float)tr / 255.0f, (float)tg / 255.0f, (float)tb / 255.0f, a); }
    if (rotulo && rotulo[0]) {
      float tx = gx + 30.0f;
      float maxW = r.x + r.w - tx - 20.0f;
      if (maxW < 16.0f) maxW = 16.0f;
      TxtEstilo est = usarAcento ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L;
      TxtLinha tl = ehChaveI18n
        ? txt_linha_corta(est, rotulo, tr, tg, tb, 255, maxW)
        : txt_linha_corta_bruta(est, rotulo, tr, tg, tb, 255, maxW);
      txt_desenhar_alpha(tl, tx, r.y + (r.h - tl.h) * 0.5f, a);
    }
    return;
  }

  if (rotulo && rotulo[0]) {
    float icoS = (icone && icone[0]) ? 18.0f : 0.0f;
    float gap = (icoS > 0.0f) ? 8.0f : 0.0f;
    float maxW = r.w - 32.0f - icoS - gap;
    if (maxW < 16.0f) maxW = 16.0f;
    TxtEstilo est = usarAcento ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L;
    TxtLinha tl = ehChaveI18n
      ? txt_linha_corta(est, rotulo, tr, tg, tb, 255, maxW)
      : txt_linha_corta_bruta(est, rotulo, tr, tg, tb, 255, maxW);
    float totalW = icoS + gap + (float)tl.w;
    float sx = r.x + (r.w - totalW) * 0.5f;
    if (icoS > 0.0f) {
      GfxRect ir = { sx, r.y + (r.h - icoS) * 0.5f, icoS, icoS };
      if (!strcmp(icone, "@sense")) {
        gfx_anel(ir, 0.5f, 2.0f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), a);
        gfx_icone((GfxRect){ ir.x + 4.0f, ir.y + 4.0f, ir.w - 8.0f, ir.h - 8.0f }, "aj_sparkle",
                  (float)tr / 255.0f, (float)tg / 255.0f, (float)tb / 255.0f, a);
      } else gfx_icone(ir, icone, (float)tr / 255.0f, (float)tg / 255.0f, (float)tb / 255.0f, a);
      sx += icoS + gap;
    }
    txt_desenhar_alpha(tl, sx, r.y + (r.h - tl.h) * 0.5f, a);
  }
}

static void desenharPilhaVidro(GfxRect r, const char *rotulo, int ehChaveI18n,
                               float foco, float a, int primaria, int brilho) {
  desenharPilhaVidroIco(r, rotulo, ehChaveI18n, foco, a, primaria, brilho, NULL);
}

// Chrome da direita: ajustes do Sense, relogio e avatar (seta de recolher fica
// integrada na propria pilula da frase, como nos refs).
static void desenharChromeDireita(float a) {
  float cy = SUI_BAR_PILL_Y + SUI_BAR_H * 0.5f;
  float x = SUI_X + SUI_W - 32.0f;
  {
    const char *nome = NULL;
    const ContaPerfil *cp = perfis_item_ativo();
    if (cp && cp->nome[0]) nome = cp->nome;
    char ini[8];
    primeiraInicialUtf8(nome, ini, "M");
    float d = 36.0f;   /* X7: 36, #3C3075 com fio #514987 */
    x -= d;
    gfx_cor((GfxRect){ x, cy - d * 0.5f, d, d }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_3C3075), a);
    gfx_anel((GfxRect){ x, cy - d * 0.5f, d, d }, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_HOME21_C_514987), a);
    TxtLinha ti = txt_linha_bruta(TXT_PAPEL_CAPTION, ini, 0xF3, 0xF2, 0xEF, 255);
    txt_desenhar_alpha(ti, x + (d - ti.w) * 0.5f, cy - ti.h * 0.5f, a);
    x -= 14.0f;
    gfx_cor((GfxRect){ x, cy - 10.0f, 1.0f, 20.0f }, 0.0f, GFX_TOK_RGB(NV_C_HOME21_C_283345), a);
    x -= 14.0f;
  }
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
    TxtLinha th = txt_linha_bruta(TXT_PAPEL_BODY_L, hora, 0xF3, 0xF2, 0xEF, 255);
    x -= th.w;
    txt_desenhar_alpha(th, x, cy - th.h * 0.5f, a);
    x -= 14.0f;
  }
  {
    float d = 48.0f;   /* X6: 48, #2C3649 */
    x -= d;
    gfx_cor((GfxRect){ x, cy - d * 0.5f, d, d }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2C3649), a);
    gfx_icone((GfxRect){ x + 15.0f, cy - 9.0f, 18.0f, 18.0f }, "aj_sliders-horizontal",
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.9f * a);
  }
}

// A pilula da frase com o glifo vivo, ondas de voz / seta integrada e badge no orbe.
static void desenharPilhaFrase(float a, Uint32 agora) {
  float wIn = S.inputW > 10.0f ? S.inputW : larguraPilhaFrase();
  GfxRect r = { SUI_X + 32.0f, SUI_BAR_PILL_Y, wIn, SUI_BAR_H };
  float rp = 0.5f;

  /* O1..O7 (VdQGs, Sense-tempo): a pilula da frase e azul-marinho #12192A,
     nao o cinza dos chips. */
  /* X4: base #111D32 com a luz do Sense (degrade navy -> magenta -> azul e o
     fio de luz), sem borda. */
  gfx_cor(r, rp, GFX_TOK_RGB(NV_C_HOME21_C_111D32), 0.96f * a);
  /* atualizacao 15/12 §2: Pensando = fluido; nos alvos de voz o voice-rim
     (mode 0 repouso, 1 escuta, 2 processamento). still=1 no reduzido. */
  { float stl = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f;
    if (S.est == SENSE_EST_PENSANDO) gfx_sense_material(r, r.h * 0.5f, GFX_SM_FLUIDO, stl, 0, 0, a);
    else gfx_sense_material(r, r.h * 0.5f, GFX_SM_RIM, stl, S.ouvindo ? 1.0f : 0.0f, 0, a); }
  (void)agora;
  if (SUI_W == 1480)
    anelTok(r, rp, 1.0f, tokBorda(), mulSup(1.7f) * a);
  /* rfEqe: o campo em foco acende a propria luz do Sense (nao vira chapa
     azul); o aro claro so com Contorno do vidro. */
  if (!S.ouvindo && S.est != SENSE_EST_PENSANDO && S.foco >= 0 && S.foco < S.nTargs &&
      S.targs[S.foco].tipo == TARG_INPUT) {
    if (ajustes_vidro_contorno()) gfx_anel_fora(r, rp, 3.0f, 2.0f, 1, 1, 1, 0.92f * a);
  }

  int washEst = senseWashEstado();
  unsigned corGlifo = farolilha_sense_rgb(
    S.est == SENSE_EST_PENSANDO ? FAROLILHA_SENSE_PENSANDO
    : S.est == SENSE_EST_PRONTO ? FAROLILHA_SENSE_PRONTO
    : FAROLILHA_SENSE_OUVINDO);
  float gx = r.x + 16.0f, gy = r.y + r.h * 0.5f;
  (void)corGlifo;
  marcaSense((GfxRect){ gx, gy - 16.0f, 32.0f, 32.0f }, a);
  if (washEst == 1 || washEst == 2 || washEst == 3) {
    unsigned bTok = (washEst == 1) ? NV_C_GREEN
                  : (washEst == 2) ? NV_C_STATUS_RED : NV_C_AMBER;
    const char *bIco = (washEst == 1) ? "aj_check"
                     : (washEst == 2) ? "aj_x" : "aj_corner-up-left";
    GfxRect br = { gx + 15.0f, gy + 1.0f, 12.0f, 12.0f };
    gfx_cor(br, 0.5f, GFX_TOK_RGB(bTok), 0.98f * a);
    gfx_icone((GfxRect){ br.x + 2.0f, br.y + 2.0f, 8.0f, 8.0f },
              bIco, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
  }
  (void)agora;

  const char *visTexto = S.frase[0] ? S.frase : (S.parcial[0] ? S.parcial : NULL);
  float textX = gx + 40.0f;
  float textMaxW = r.x + r.w - textX - 66.0f;
  if (visTexto) {
    TxtLinha tv = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, visTexto,
                                        GFX_TOK_BYTES(NV_C_GLASS_FG), 255, textMaxW);
    txt_desenhar_alpha(tv, textX, r.y + (r.h - tv.h) * 0.5f, a);
  } else {
    const char *ph = S.ouvindo ? FT_SENSE_OV_OUVINDO : FT_SENSE_OV_PRONTO;
    TxtLinha tp = txt_linha_corta(TXT_PAPEL_BODY_L, ph,
                                  GFX_TOK_BYTES(NV_C_GLASS_MUT), 255, textMaxW);
    txt_desenhar_alpha(tp, textX, r.y + (r.h - tp.h) * 0.5f, a * 0.9f);
  }

  if (S.ouvindo) {
    float d = 44.0f;
    float mx = r.x + r.w - d - 10.0f;
    gfx_cor((GfxRect){ mx, r.y + (r.h - d) * 0.5f, d, d }, 0.5f,
            GFX_TOK_RGB(NV_C_GLASS_BG), 0.9f * a);
    gfx_icone((GfxRect){ mx + 13.0f, r.y + (r.h - 18.0f) * 0.5f, 18.0f, 18.0f },
              "aj_mic", GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.95f * a);
  } else {
    float d = 38.0f;
    float mx = r.x + r.w - d - 11.0f;
    corTok((GfxRect){ mx, r.y + (r.h - d) * 0.5f, d, d }, 0.5f, tokChipBg(), mulSup(1.4f) * a);
    gfx_icone((GfxRect){ mx + 11.0f, r.y + (r.h - 16.0f) * 0.5f, 16.0f, 16.0f },
              "aj_arrow-up", GFX_TOK_RGB(NV_C_GLASS_FG), 0.9f * a);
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
  if (!titulo || !titulo[0] || cenaTempo() || cenaGuiada()) return;
  // Diagnostico usa a manchete Display das pranchas (V0kx8c/wQKcx).
  /* X8: manchete media #E7E9F1 — 34/500 nas respostas, 46/500 no diagnostico;
     15 px acima de onde ficava. */
  float dz = S.resp.nBlocos > 0 ? acaoDesloc(&S.resp.blocos[0]) : 0.0f;
  TxtEstilo papel = (S.resp.nBlocos > 0 && (S.resp.blocos[0].tipo == SENSE_B_DIAG || dz > 0.0f || (cenaGuiadaResultado() && S.resp.blocos[0].nTitulos > 2)))
                    ? TXT_SENSE_HEROI : TXT_SENSE_TIT;
  float dy = dz > 0.0f ? 8.0f : dz < 0.0f ? -12.0f : 0.0f;
  TxtLinha tt = txt_linha_corta_bruta(papel, titulo, 0xE7, 0xE9, 0xF1, 255, SUI_CONT_W - 130.0f);
  txt_desenhar_alpha(tt, SUI_X + SUI_PAD_X, SUI_CONT_Y - 14.0f + dy + (cenaPergunta() ? 40.0f : 0.0f), a);
}

static void desenharPaginaAoLadoTitulo(float a) {
  int pagTot = senseacao_pagina_total();
  if (pagTot <= 1) return;
  char pagBuf[64];
  snprintf(pagBuf, sizeof pagBuf, i18n("%d de %d"),
           senseacao_pagina_atual() + 1, pagTot);
  TxtLinha pt = txt_linha_bruta(TXT_PAPEL_CAPTION, pagBuf, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255);
  if (senseacao_escolha5_ativo()) {   /* QktOE: "2 de 3" encostado a direita na linha do titulo */
    txt_desenhar_alpha(pt, SUI_X + SUI_W - SUI_PAD_BASE - (float)pt.w, SUI_CONT_Y + 0.0f, a);
    return;
  }
  if (senseacao_mix_ativo()) {
    for (int i = 0; i < S.nTargs; i++)
      if (S.targs[i].tipo == TARG_PAG_PROX) {
        const GfxRect *r = &S.targs[i].r;
        txt_desenhar_alpha(pt, r->x + r->w + 12.0f, r->y + (r->h - (float)pt.h) * 0.5f, a);
      }
    return;
  }
  const char *tit = tituloCena();
  float titW = (tit && tit[0]) ? (float)txt_largura(TXT_SENSE_TIT, tit) : 0.0f;
  if (titW > SUI_CONT_W - 130.0f) titW = SUI_CONT_W - 130.0f;
  txt_desenhar_alpha(pt, SUI_X + SUI_PAD_X + titW + 20.0f, SUI_CONT_Y - 14.0f + 14.0f, a);
}

// Foco circular de avatar (anel de acento fora, como nos trilhos).
static void anelFocoRedondo(GfxRect r, float f, float a) {
  float ar = 0.0f, ag = 0.0f, ab = 0.0f;
  ajustes_acento(&ar, &ag, &ab);
  // Foco do Sense (SENSE.md 9): aro claro de 2 px com o Contorno; sem ele, o
  // halo #30456F por fora. Nunca a cor do perfil.
  (void)ar; (void)ag; (void)ab;
  if (f <= 0.05f) return;
  if (ajustes_vidro_contorno()) gfx_anel_fora(r, 0.5f, 3.0f, 2.0f, GFX_HEXBYTE_F(0xEA), GFX_HEXBYTE_F(0xF0), 1.0f, f * a);
  else gfx_anel_fora(r, 0.5f, 2.0f, 6.0f, GFX_HEXBYTE_F(0x30), GFX_HEXBYTE_F(0x45), GFX_HEXBYTE_F(0x6F), f * a);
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
      char ini[8];
      primeiraInicialUtf8(txt, ini, "?");
      float d = 48.0f;   /* W9f8qA: 48 com aro branco de 2 */
      unsigned corAv = PART_CORES[nPart % 6];
      GfxRect av = { px, py - d * 0.5f, d, d };
      gfx_cor(av, 0.5f, GFX_TOK_RGB(corAv), 0.9f * a);
      gfx_anel(av, 0.5f, 2.0f, 1, 1, 1, 0.95f * a);
      TxtLinha ti = txt_linha_bruta(TXT_PAPEL_BODY_L, ini, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      txt_desenhar_alpha(ti, av.x + (av.w - ti.w) * 0.5f, av.y + (av.h - ti.h) * 0.5f, a);
      px += d + 12.0f;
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
      TxtLinha tm = txt_linha_corta_bruta(TXT_SENSE_TIT, S.resp.fala, 0xE7, 0xE9, 0xF1, 255, SUI_CONT_W - 40.0f);
      txt_desenhar_alpha(tm, SUI_X + SUI_PAD_X, curY + 50.0f, a);
    }
  }
  if (hero) {
    // WKvNe: nome do titulo em Display, linha de apoio, barra de progresso
    // e as pilulas de acao.
    TxtLinha th = txt_linha_corta_bruta(TXT_SENSE_HEROI, bl->cabecalho, 0xF6, 0xF8, 0xFF, 255, SUI_CONT_W - 40.0f);
    txt_desenhar_alpha(th, SUI_X + SUI_PAD_X, curY - 8.0f, a);
    if (bl->acaoResumo[0]) {
      TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_BODY, bl->acaoResumo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, SUI_CONT_W - 40.0f);
      txt_desenhar_alpha(ts, SUI_X + SUI_PAD_X, curY + 69.0f, a);
    }
    // progresso: fatos[0][1] = "0..100" (so na variante retomar)
    if (acaoTemProgresso(bl)) {
      int pct = atoi(bl->fatos[0][1]);
      if (pct < 0) pct = 0;
      if (pct > 100) pct = 100;
      /* WKvNe: trilho #3A4056 de 6 na largura do conteudo, lilas -> azul */
      float bw = SUI_CONT_W;
      GfxRect trilha = { SUI_X + SUI_PAD_X, curY + 120.0f, bw, 6.0f };
      gfx_cor(trilha, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_3A4056), a);
      if (pct > 0) {
        GfxRect fill = { trilha.x, trilha.y, bw * (float)pct / 100.0f, 6.0f };
        float pos[2] = { 0.0f, 1.0f };
        unsigned al = (unsigned)(255.0f * a);
        unsigned cor[2] = { 0xB8A6FF00u | al, 0x6FA8FF00u | al };
        gfx_degrade(fill, 3.0f, 1, 2, pos, cor);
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
        /* b4bJ5z: o feito compacto nao repete manchete (ela colidia com o resumo) */
        if (strcmp(bl->cabecalho, S.resp.fala) && !(bl->acaoExecutada && !bl->acaoDesfeita))
          txt_desenhar_alpha(th, SUI_X + SUI_PAD_X, curY + 8.0f, a);
      }
      if (bl->acaoResumo[0]) {
        txt_bloco_corta_bruto(TXT_PAPEL_BODY, bl->acaoResumo, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                              SUI_X + SUI_PAD_X, curY + 46.0f + (acaoDesloc(bl) < 0.0f ? -20.0f : acaoDesloc(bl)), SUI_CONT_W,
                              26.0f, a, 2);
      }
      // G6MdXo: a nota de validade do desfazer fecha a cena de encerramento.
      if (bl->corpo[0]) {
        TxtLinha tn = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bl->corpo, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255,
                                            SUI_CONT_W - 80.0f);
        float cyCap = curY + 174.0f;   /* G6MdXo */
        if (alturaAcaoResumo(bl) > 40.0f) cyCap += 30.0f;
        txt_desenhar_alpha(tn, SUI_X + SUI_PAD_X, cyCap, a * 0.95f);
      }
    }
  }
  // Pilulas desta acao
  int bAtual = (int)(bl - S.resp.blocos);
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    float f = S.animTarg[i];
    if (t->tipo == TARG_DESFAZER && bAtual == 0) {
      desenharPilhaVidroIco(t->r, FT_SENSE_OV_DESFAZER, 1, f, a, 0, 0, "aj_rotate-ccw");
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_RETOMAR_ADDON && t->idx == bAtual) {
      desenharPilhaVidroIco(t->r, FT_SENSE_SAUDE_RETOMAR, 1, f, a, 1, 0, "aj_external-link");
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_ACAO_NAV && t->bloco == bAtual) {
      const char *navLbl = NULL;
      for (int k = 0; k < bl->nFatos; k++)
        if (!strcmp(bl->fatos[k][0], "pill:nav")) { navLbl = bl->fatos[k][1]; break; }
      int primNav = hero;
      if (navLbl && navLbl[0])
        desenharPilhaVidroIco(t->r, navLbl, 0, f, a, primNav, 0, iconeDoRotulo(navLbl) ? iconeDoRotulo(navLbl) : "aj_play");
      else
        desenharPilhaVidroIco(t->r, FT_SENSE_OV_ABRIR, 1, f, a, primNav, 0, "aj_play");
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_ACAO_SEC && t->bloco == bAtual && t->idx >= 0 && t->idx < bl->nFatos) {
      int inerte = bl->acaoBloqueada && t->idx == primeiroPillIdx(bl);
      int prim = hero && t->idx == primeiroPillIdx(bl) && !bl->acaoBloqueada;
      float aPill = inerte ? a * 0.42f : a;
      float fPill = inerte ? 0.0f : f;
      const char *ico = !strcmp(t->id, "encerrar") ? "aj_log-out"
                      : !strcmp(t->id, "desfazer-voltar") ? "aj_corner-up-left"
                      : iconeDoRotulo(bl->fatos[t->idx][1]);
      desenharPilhaVidroIco(t->r, bl->fatos[t->idx][1], 0, fPill, aPill, prim, 0, ico);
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
    // QktOE: capa 192x236 (raio 16, aro branco 13 %); marcada, aro #A4BBFF
    // de 2; com o foco, aro branco de 3 (Contorno) ou o preenchimento do foco
    // por baixo. Titulo 21/500 8 abaixo, ate duas linhas.
    GfxRect post = { t->r.x, t->r.y, 192.0f, 236.0f };
    GLuint tex = st->poster[0] ? texturaPosterSense(st, post.w) : 0;
    if (f > 0.05f && !ajustes_vidro_contorno())
      gfx_cor((GfxRect){ post.x - 6.0f, post.y - 6.0f, post.w + 12.0f, post.h + 12.0f }, normR(20.0f, post.h + 12.0f),
              GFX_TOK_RGB(NV_C_HOME21_C_30456F), f * a);
    if (tex) gfx_rect(post, tex, GFX_CARD, f, 0.0f, 0.0f, normR(16.0f, post.h), 1.0f, 1, 1, a);
    else gfx_cor(post, normR(16.0f, post.h), GFX_TOK_RGB(NV_C_SOLID_INFO), 0.92f * a);
    /* O3-04..06 (SENSE.md 8): a marca e o ✓ branco de 24 no canto da capa;
       o aro claro e so o foco (com Contorno do vidro). */
    if (f > 0.05f && ajustes_vidro_contorno()) gfx_anel_fora(post, normR(16.0f, post.h), 3.0f, 4.0f, 1, 1, 1, f * a);
    else gfx_anel(post, normR(16.0f, post.h), 1.0f, 1, 1, 1, 0.133f * a);
    if (sel) {
      GfxRect ck = { post.x + post.w - 32.0f, post.y + 8.0f, 24.0f, 24.0f };
      gfx_cor(ck, 0.5f, 1, 1, 1, a);
      gfx_icone((GfxRect){ ck.x + 5.0f, ck.y + 5.0f, 14.0f, 14.0f }, "aj_check", GFX_HEXBYTE_F(0x10), GFX_HEXBYTE_F(0x18), GFX_HEXBYTE_F(0x27), a);
    }
    txt_bloco_corta_bruto(TXT_PAPEL_BODY, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY),
                          t->r.x, t->r.y + 244.0f, t->r.w, 25.0f, a, 2);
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
    txt_desenhar_alpha(ts, SUI_X + SUI_PAD_X, curY + 14.0f, a);
  }
  gfx_recorte(SUI_X + SUI_PAD_X - 8.0f, curY + 50.0f, SUI_CONT_W + 16.0f, 230.0f);
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_SOFA_PERFIL) continue;
    int idxSlot = t->idx;
    int estSlot = 0, selSlot = 0, idx2 = 0;
    char nomeSlot[64], iniStr[8];
    int encontrou = 0;
    int ns = senseacao_sofa_slot_n();
    for (int s = 0; s < ns; s++) {
      if (senseacao_sofa_slot(s, &idx2, nomeSlot, sizeof nomeSlot, &estSlot, &selSlot) && idx2 == idxSlot) {
        encontrou = 1;
        break;
      }
    }
    if (!encontrou) continue;
    primeiraInicialUtf8(nomeSlot, iniStr, "?");
    int bloqueado = (estSlot == 2 || estSlot == 3 || estSlot == 5);
    /* swGsx: a paleta dos rostos da prancha (roxo, azul, verde, marrom, petroleo, rosa) */
    static const unsigned PAL[6] = { 0x5A3393u, 0x2F4F8Cu, 0x2F7A57u, 0x7A5C3Bu, 0x1F7D84u, 0x8C3E62u };
    unsigned pv = PAL[(idxSlot > 0 ? (idxSlot - 1) : 0) % 6];
    unsigned corAv = SOFA_CORES[0]; (void)corAv;
    float f = S.animTarg[i];
    GfxRect av = { t->r.x, t->r.y, t->r.w, t->r.w };
    // o9z2A: disco tingido (cor do perfil sob #0E0F12 a 42 %); marcado, aro
    // branco de 2.
    gfx_cor(av, 0.5f, ((pv >> 16) & 255) / 255.0f, ((pv >> 8) & 255) / 255.0f, (pv & 255) / 255.0f, (bloqueado ? 0.40f : 1.0f) * a);
    if (selSlot) gfx_anel(av, 0.5f, 2.0f, 1, 1, 1, 0.95f * a);
    anelFocoRedondo(av, f, a);
    {
      float aNome = (bloqueado ? 0.52f : 1.0f) * a;
      TxtLinha ti = txt_linha_bruta(TXT_PAPEL_T34, iniStr, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      txt_desenhar_alpha(ti, av.x + (av.w - ti.w) * 0.5f, av.y + (av.h - ti.h) * 0.5f, aNome);
      TxtLinha tn = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, nomeSlot, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY),
                                          255, t->r.w + 30.0f);
      txt_desenhar_alpha(tn, av.x + av.w * 0.5f - tn.w * 0.5f, av.y + av.h + 10.0f, aNome);
      const char *subTxt = estSlot == 2 ? i18n(FT_SENSE_SOFA_PROTEGIDO)
                         : estSlot == 3 ? i18n("Perfil infantil")
                         : estSlot == 5 ? i18n("Sem acesso no momento")
                         : estSlot == 4 ? i18n(FT_SENSE_SOFA_SEM_GOSTO)
                         : selSlot ? i18n(FT_SENSE_SELECIONADO) : "";
      if (subTxt[0]) {
        /* swGsx/pKO1L: "✓ Selecionado" #8FC4FF com o icone; impedimento ambar 14/600 */
        int cr = 0xA9, cg = 0xB2, cb = 0xC4;
        TxtEstilo es = TXT_PAPEL_CAPTION;
        if (selSlot && !bloqueado) { cr = 0x8F; cg = 0xC4; cb = 0xFF; }
        else if (bloqueado) { cr = 0xE8; cg = 0xB8; cb = 0x4A; es = TXT_PAPEL_CAPTION_STRONG; }
        TxtLinha ts = txt_linha_corta_bruta(es, subTxt, cr, cg, cb, 255, t->r.w + 30.0f);
        float sx = av.x + av.w * 0.5f - ts.w * 0.5f - (selSlot && !bloqueado ? 10.0f : 0.0f);
        if (selSlot && !bloqueado) {
          gfx_icone((GfxRect){ sx, av.y + av.h + 44.0f, 14.0f, 14.0f }, "aj_check", cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
          sx += 20.0f;
        }
        txt_desenhar_alpha(ts, sx, av.y + av.h + 42.0f, a);
      }
    }
    registrarAlvoRecorte(i, t->r);
  }
  gfx_sem_recorte();
}

static void desenharCenaTv(float curY, float a) {
  int nLin = senseacao_tv_linha_n();
  float ry = curY + 34.0f;
  /* kMHPu: cada leitura num cartao de 60 (degrade #202A3D -> #18202E, raio
     10, passo 70); recurso 20/600 em +24, valor 20/400 em +238 e a
     procedencia numa coluna fixa em +824 com o icone e texto de 16. */
  for (int rIdx = 0; rIdx < nLin && rIdx < 8; rIdx++) {
    char nome[64], res[64], val[128], just[160];
    int est = 0;
    if (!senseacao_tv_linha(rIdx, nome, sizeof nome, res, sizeof res, val, sizeof val, just, sizeof just, &est))
      continue;
    GfxRect rc = { SUI_X + SUI_PAD_X, ry, SUI_CONT_W, 60.0f };
    { float pos[2] = { 0.0f, 1.0f };
      unsigned al = (unsigned)(255.0f * a);
      unsigned cor[2] = { 0x202A3D00u | al, 0x18202E00u | al };
      gfx_degrade(rc, 10.0f, 1, 2, pos, cor); }
    TxtLinha tn = txt_linha_corta_bruta(TXT_PAPEL_BODY_L_STRONG, nome, 0xF3, 0xF2, 0xEF, 255, 206.0f);
    txt_desenhar_alpha(tn, rc.x + 24.0f, rc.y + (60.0f - tn.h) * 0.5f, a);
    TxtLinha tv = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, val, 0xD8, 0xD7, 0xD7, 255, 560.0f);
    txt_desenhar_alpha(tv, rc.x + 238.0f, rc.y + (60.0f - tv.h) * 0.5f, a);
    { float ex = rc.x + 824.0f, yc = rc.y + 30.0f;
      const char *ic = est == 1 ? "aj_circle-check" : est == 2 ? "aj_circle-slash" : "aj_circle";
      char stLine[300];
      if (ex > rc.x + rc.w - 220.0f) ex = rc.x + rc.w - 220.0f;
      gfx_icone((GfxRect){ ex, yc - 9.0f, 18.0f, 18.0f }, ic, 0.78f, 0.80f, 0.84f, a);
      if (just[0]) snprintf(stLine, sizeof stLine, "%s · %s", res, just);
      else copiarTxtUi(stLine, sizeof stLine, res);
      TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, stLine, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255,
                                          rc.x + rc.w - 24.0f - (ex + 26.0f));
      txt_desenhar_alpha(ts, ex + 26.0f, yc - (float)ts.h * 0.5f, a); }
    ry += 70.0f;
  }
  // pacote de propostas
  {
    int nProp = senseacao_tv_proposta_n();
    if (nProp > 0) {
      int aplicadoTvBox = senseacao_tv_aplicado();
      float bh = aplicadoTvBox
        ? (40.0f + (float)nProp * 28.0f + 16.0f)
        : (42.0f + (float)nProp * 28.0f + 12.0f + SUIP_PILL_H + 18.0f);
      GfxRect box = { SUI_X + SUI_PAD_X, ry + 8.0f, SUI_CONT_W, bh };
      /* kMHPu: cartao #1C263B com luz azul no canto, raio 16 */
      gfx_cor(box, normR(16.0f, box.h), GFX_TOK_RGB(NV_C_HOME21_C_1C263B), a);
      gfx_luz_canto(box, normR(16.0f, box.h), box.w, 0.0f, box.w * 0.6f, 0.24f, 0.34f, 0.62f, 0.25f * a);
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
        txt_desenhar_alpha(th, box.x + 24.0f, box.y + 14.0f, a);
      }
      for (int pIdx = 0; pIdx < nProp; pIdx++) {
        char propLinha[220];
        if (senseacao_tv_proposta_linha(pIdx, propLinha, sizeof propLinha)) {
          TxtLinha pl = txt_linha_corta_bruta(TXT_PAPEL_BODY, propLinha, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, box.w - 32.0f);
          txt_desenhar_alpha(pl, box.x + 24.0f, box.y + 44.0f + (float)pIdx * 28.0f, a);
        }
      }
      const SenseBloco *btv = NULL;
      for (int b = 0; b < S.resp.nBlocos; b++) if (S.resp.blocos[b].tipo == SENSE_B_TV) btv = &S.resp.blocos[b];
      if (tvTemStatusCorpo(btv)) {
        /* ULSpU/lNeHX/TX63f/z2rMRb: a linha de estado 20/600 na cor do
           resultado (aplicado verde, conflito ambar, falha vermelha, desfeito azul) */
        int cr = 0x4C, cg = 0xC3, cb = 0x8A;
        if (strstr(btv->corpo, i18n(FT_SENSE_TV_CONFLITO))) { cr = 0xE8; cg = 0xB8; cb = 0x4A; }
        else if (strstr(btv->corpo, i18n(FT_SENSE_FALHA_GRAVAR))) { cr = 0xE5; cg = 0x53; cb = 0x4B; }
        else if (S.resp.undoDesfeito) { cr = 0x8F; cg = 0xC4; cb = 0xFF; }
        TxtLinha ts2 = txt_linha_corta_bruta(TXT_PAPEL_BODY_L_STRONG, btv->corpo, cr, cg, cb, 255, SUI_CONT_W - 40.0f);
        txt_desenhar_alpha(ts2, box.x, box.y + box.h + 14.0f, a);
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
      if (ativo) {
        /* Ltnmh: o tipo ativo e o chip preenchido do azul-marinho do Sense */
        gfx_cor(t->r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2F3C61), a);
        focoSense(t->r, 0.5f, f, a);
        TxtLinha tm = txt_linha_corta(TXT_PAPEL_BODY_L, MIX_CHIP_ROTS[m],
                                      GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, t->r.w - 28.0f);
        txt_desenhar_alpha(tm, t->r.x + (t->r.w - tm.w) * 0.5f, t->r.y + (t->r.h - tm.h) * 0.5f, a);
      } else {
        desenharPilhaVidroIco(t->r, MIX_CHIP_ROTS[m], 1, f, a, 0, 0, NULL);
      }
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_MIX_CARD && (t->idx >> 4) == (int)(bl - S.resp.blocos)) {
      int ti = t->idx & 0xF;
      if (ti < bl->nTitulos) {
        posterGradeDuas = 1;
        desenharPosterGrade(&bl->titulos[ti], t->r, S.animTarg[i], a);
        posterGradeDuas = 0;
      }
      registrarAlvoRecorte(i, t->r);
    }
  }
}

// O7 (xenpq): icone pelo sentido da opcao (o bloco nao traz icone).
static const char *iconePergunta(const char *rot) {
  char low[96];
  size_t i;
  if (!rot) return NULL;
  for (i = 0; rot[i] && i + 1 < sizeof low; i++) low[i] = (char)tolower((unsigned char)rot[i]);
  low[i] = 0;
  /* JJRj8: companhia — pessoa, pessoas, carinha, embaralhar */
  if (strstr(low, "just me") || strstr(low, "alone") || strstr(low, "sozinh") || strstr(low, "s\xc3\xb3 eu")) return "aj_user";
  if (strstr(low, "someone") || strstr(low, "algu") || strstr(low, "a dois") || strstr(low, "casal")) return "aj_users";
  if (strstr(low, "family") || strstr(low, "kids") || strstr(low, "fam") || strstr(low, "crian")) return "aj_smile";
  if (strstr(low, "1 h") || strstr(low, "1h") || strstr(low, "curto") || strstr(low, "short")) return "aj_timer";
  if (strstr(low, "noite") || strstr(low, "night")) return "aj_moon";
  if (strstr(low, "tanto faz") || strstr(low, "matter") || strstr(low, "qualquer") || strstr(low, "surpre")) return "aj_shuffle";
  if (strstr(low, "2 h") || strstr(low, "2h") || strstr(low, "filme") || strstr(low, "movie")) return "aj_circle-help";
  return NULL;
}
// O7-01 · mostrador de tempo (Sense-tempo.html). Disco #1C263B de 400, trilho
// #27334A de 16 no raio 195, 60 marcas, arco ciano -> azul -> lilas do topo no
// sentido horario (12 intervalos de 15 min = 180 min) e o ponto branco na ponta.
static void dialHora(int somaMin, char *dst, size_t cap) {
  time_t t = time(NULL);
  struct tm tmv;
  localtime_r(&t, &tmv);
  int m = (tmv.tm_hour * 60 + tmv.tm_min + somaMin) % 1440;
  snprintf(dst, cap, "%d:%02d", m / 60, m % 60);
}
static void dialCor(float u, float *r, float *g, float *b) {
  static const float C[3][3] = { { .329f, .961f, 1.0f }, { .439f, .714f, 1.0f }, { .718f, .604f, 1.0f } };
  int i = u < .55f ? 0 : 1;
  float k = i == 0 ? u / .55f : (u - .55f) / .45f;
  if (k < 0) k = 0;
  if (k > 1) k = 1;
  *r = C[i][0] + (C[i + 1][0] - C[i][0]) * k;
  *g = C[i][1] + (C[i + 1][1] - C[i][1]) * k;
  *b = C[i][2] + (C[i + 1][2] - C[i][2]) * k;
}
// O6-05/06 (SENSE.md 11): "Cabe na sua noite" — a janela explicita da sessao
// num mostrador de 12 h (arco do agora ate o fim, ponteiros na hora local) e
// uma barra por titulo com duracao / janela. Sem duracao, sem barra.
static int cenaJanela(void) {
  const char *f = S.resp.fala;
  if (senseacao_janela_segundos() <= 0 || S.est != SENSE_EST_PRONTO || S.resp.nBlocos < 1) return 0;
  for (; f && *f; f++)
    if (isdigit((unsigned char)f[0]) && f[1] && (f[1] == ':' || (isdigit((unsigned char)f[1]) && f[2] == ':'))) return 1;
  return 0;
}
static int minutosDe(const SenseTitulo *st) {
  const char *p = st->motivo;
  if (p && isdigit((unsigned char)p[0]) && strstr(p, "min")) return atoi(p);
  if (st->catIndice >= 0) {
    const CatItem *ci = cat_item(st->catIndice);
    const char *m = ci ? strstr(ci->meta, " min") : NULL;
    if (m) {
      const char *b = m;
      while (b > ci->meta && isdigit((unsigned char)b[-1])) b--;
      if (b < m) return atoi(b);
    }
  }
  return 0;
}
static void desenharRelogioJanela(GfxRect r, int rotulo, float a) {
  time_t t = time(NULL);
  struct tm tmv;
  float ox = r.x + r.w * 0.5f, oy = r.y + r.w * 0.5f, R = r.w * 0.5f;
  int jan = senseacao_janela_segundos() / 60, h = 21, m = 40;
  if (localtime_r(&t, &tmv)) { h = tmv.tm_hour; m = tmv.tm_min; }
  gfx_cor((GfxRect){ ox - R, oy - R, 2 * R, 2 * R }, .5f, GFX_TOK_RGB(NV_C_HOME21_C_1C263B), a);
  gfx_arco((GfxRect){ ox - R, oy - R, 2 * R, 2 * R }, 8.0f, 0.0f, 1.0f, GFX_HEXBYTE_F(0x27), GFX_HEXBYTE_F(0x33), GFX_HEXBYTE_F(0x4A), a);
  for (int i = 0; i < 12; i++) {
    gfx_girar((float)i * 6.2831853f / 12.0f, ox, oy);
    gfx_cor((GfxRect){ ox - 1.0f, oy - R + 14.0f, 2.0f, i % 3 ? 6.0f : 10.0f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_CCD9F2), a * (i % 3 ? 0.5f : 0.9f));
    gfx_sem_girar();
  }
  { float ini = ((float)(h % 12) + (float)m / 60.0f) / 12.0f, frac = (float)jan / 720.0f;
    const int N = 16;
    if (frac > 1.0f) frac = 1.0f;
    for (int k = N; k >= 1; k--) {
      float cr, cg, cb;
      dialCor((float)(k - 1) / (N - 1), &cr, &cg, &cb);
      gfx_arco((GfxRect){ ox - R, oy - R, 2 * R, 2 * R }, 8.0f, ini, frac * (float)k / N, cr, cg, cb, a);
    } }
  { float ah = ((float)(h % 12) + (float)m / 60.0f) / 12.0f * 6.2831853f, am = (float)m / 60.0f * 6.2831853f;
    gfx_girar(ah, ox, oy); gfx_cor((GfxRect){ ox - 2.0f, oy - R * 0.45f, 4.0f, R * 0.45f }, .5f, 1, 1, 1, a); gfx_sem_girar();
    gfx_girar(am, ox, oy); gfx_cor((GfxRect){ ox - 1.5f, oy - R * 0.68f, 3.0f, R * 0.68f }, .5f, 1, 1, 1, a); gfx_sem_girar();
    gfx_cor((GfxRect){ ox - 5.0f, oy - 5.0f, 10.0f, 10.0f }, .5f, 1, 1, 1, a); }
  if (rotulo) { char b[32];
    if (jan >= 60) snprintf(b, sizeof b, i18n("%d h %02d min"), jan / 60, jan % 60);
    else snprintf(b, sizeof b, i18n("%d min"), jan);
    TxtLinha tl = txt_linha_bruta(TXT_PAPEL_T28M, b, 0xF3, 0xF2, 0xEF, 255);
    txt_desenhar_alpha(tl, ox - tl.w * 0.5f, r.y + r.w + 22.0f, a); }
}
static void dialPilula(GfxRect r, const char *rot, const char *tecla, int claro, float a) {
  float rr = .5f;
  if (claro) gfx_cor(r, rr, GFX_TOK_RGB(NV_C_HOME21_C_F0F5FF), a);
  else gfx_cor(r, rr, 1, 1, 1, 0.094f * a);
  int ti = claro ? 0x10 : 0xF2;
  TxtLinha tl = txt_linha_bruta(TXT_M6_LABEL, rot, ti, claro ? 0x16 : 0xF6, claro ? 0x24 : 0xFF, 255);
  float w = (float)tl.w;
  TxtLinha tk = { 0 };
  if (tecla) { tk = txt_linha_bruta(TXT_M6_LABEL, tecla, ti, claro ? 0x16 : 0xF6, claro ? 0x24 : 0xFF, 255); w += (float)tk.w + 18.0f; }
  float x = r.x + (r.w - w) * 0.5f;
  if (tecla) { txt_desenhar_alpha(tk, x, r.y + (r.h - tk.h) * 0.5f, a); x += (float)tk.w + 18.0f; }
  txt_desenhar_alpha(tl, x, r.y + (r.h - tl.h) * 0.5f, a);
}
static void dialLarguras(float w[3]) {
  const char *r[3] = { "Continuar", "Pular", "A noite toda" };
  float minw[3] = { 202.0f, 120.0f, 138.0f };
  for (int i = 0; i < 3; i++) {
    float t = (float)txt_largura(TXT_M6_LABEL, i18n(r[i])) + 48.0f + (i == 0 ? (float)txt_largura(TXT_M6_LABEL, "OK") + 18.0f : 0.0f);
    w[i] = t > minw[i] ? t : minw[i];
  }
}
static void desenharCenaTempo(const SenseBloco *bl, float curY, float a) {
  int passo = 1, total = 3;
  float cx = SUI_X + 62.0f, base = curY + 34.0f;
  const SuiTarg *td = NULL;
  int fDial = 0, fOk = 0, fPular = 0, fNoite = 0;
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    int f = i == S.foco;
    if (t->tipo == TARG_DIAL) { td = t; fDial = f; }
    else if (t->tipo == TARG_DIAL_OK) fOk = f;
    else if (t->tipo == TARG_PERGUNTA_PULAR) fPular = f;
    else if (t->tipo == TARG_DIAL_NOITE) fNoite = f;
    if (t->tipo == TARG_DIAL || t->tipo == TARG_DIAL_OK || t->tipo == TARG_PERGUNTA_PULAR || t->tipo == TARG_DIAL_NOITE)
      registrarAlvoRecorte(i, t->r);
  }
  (void)passo; (void)total;
  desenharPassosGuia(bl, cx, base, a);
  txt_bloco_corta_bruto(TXT_SENSE_GUIA, bl->cabecalho, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY),
                        cx, base + 50.0f, 420.0f, 62.0f, a, 2);
  if (!dialResp)
    txt_bloco_corta_bruto(TXT_PAPEL_BODY_L, i18n("Use as setas esquerda e direita para ajustar de 15 em 15 minutos."),
                          0xC3, 0xCF, 0xE9, cx, base + 228.0f, 470.0f, 30.0f, a * .92f, 2);
  if (dialResp) {
    char d[120], h[16];
    if (dialResp > 0) { dialHora(dialResp, h, sizeof h); snprintf(d, sizeof d, i18n("✓ %d minutos · até %s"), dialResp, h); }
    else if (dialResp == -1) snprintf(d, sizeof d, "%s", i18n("✓ A noite toda, sem limite"));
    else snprintf(d, sizeof d, "%s", i18n("✓ Pergunta de tempo pulada"));
    TxtLinha td2 = txt_linha_bruta(TXT_PAPEL_BODY_L, d, 0x99, 0xE7, 0xFF, 255);
    txt_desenhar_alpha(td2, cx, base + 228.0f, a);
  }
  { float w[3]; dialLarguras(w);
    dialPilula((GfxRect){ cx, base + 310.0f, w[0], 58.0f }, i18n(dialResp > 0 ? "Editar tempo" : "Continuar"),
               dialResp > 0 ? NULL : "OK", fOk || fDial, a);
    dialPilula((GfxRect){ cx + w[0] + 14.0f, base + 310.0f, w[1], 58.0f }, i18n("Pular"), NULL, fPular, a);
    dialPilula((GfxRect){ cx + w[0] + w[1] + 30.0f, base + 310.0f, w[2], 58.0f }, i18n("A noite toda"), NULL, fNoite, a); }
  if (!td) return;
  { /* rascunho animado: 240 ms cubico desde a posicao visivel */
    float u = (ajustes_animacoes_reduzidas() || !dialT0) ? 1.0f : (float)(SDL_GetTicks() - dialT0) / 240.0f;
    if (u > 1.0f) u = 1.0f;
    dialMostra = dialDe + ((float)dialMin - dialDe) * (1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u)); }
  GfxRect D = td->r;
  float ox = D.x + 224.0f, oy = D.y + 224.0f;
  gfx_cor((GfxRect){ ox - 200.0f, oy - 200.0f, 400.0f, 400.0f }, .5f, GFX_TOK_RGB(NV_C_HOME21_C_1C263B), a);
  gfx_arco((GfxRect){ ox - 203.0f, oy - 203.0f, 406.0f, 406.0f }, 16.0f, 0.0f, 1.0f, GFX_HEXBYTE_F(0x27), GFX_HEXBYTE_F(0x33), GFX_HEXBYTE_F(0x4A), a);
  for (int i = 0; i < 60; i++) {
    int maior = i % 5 == 0;
    float w = maior ? 3.0f : 2.0f, h = maior ? 14.0f : 6.0f;
    gfx_girar((float)i * 6.2831853f / 60.0f, ox, oy);
    if (maior) gfx_cor((GfxRect){ ox - w * .5f, oy - 179.0f, w, h }, 0, GFX_TOK_RGB(NV_C_HOME21_C_D0DDF8), a);
    else gfx_cor((GfxRect){ ox - w * .5f, oy - 179.0f, w, h }, 0, GFX_TOK_RGB(NV_C_HOME21_C_65718C), a);
    gfx_sem_girar();
  }
  { float frac = dialMostra / 180.0f;
    const int N = 24;
    GfxRect ar = { ox - 203.0f, oy - 203.0f, 406.0f, 406.0f };
    gfx_arco((GfxRect){ ar.x - 6, ar.y - 6, ar.w + 12, ar.h + 12 }, 28.0f, 0.0f, frac, .41f, .61f, 1.0f, .12f * a);
    /* gradiente sem emenda: camadas que nascem todas no topo, da mais longa
       (cor do fim) para a mais curta (cor do comeco) */
    for (int k = N; k >= 1; k--) {
      float cr, cg, cb;
      dialCor((float)(k - 1) / (N - 1), &cr, &cg, &cb);
      gfx_arco(ar, 16.0f, 0.0f, frac * (float)k / N, cr, cg, cb, a);
    }
    float ang = frac * 6.2831853f;
    float px = ox + sinf(ang) * 195.0f, py = oy - cosf(ang) * 195.0f;
    gfx_cor((GfxRect){ px - 14.0f, py - 14.0f, 28.0f, 28.0f }, .5f, 1, 1, 1, a);
    gfx_cor((GfxRect){ px - 6.0f, py - 6.0f, 12.0f, 12.0f }, .5f, GFX_TOK_RGB(NV_C_HOME21_C_738AFF), a); }
  { char hb[16], ab[48], hm[16];
    snprintf(hb, sizeof hb, "%d:%02d", dialMin / 60, dialMin % 60);
    dialHora(dialMin, hm, sizeof hm);
    snprintf(ab, sizeof ab, i18n("Até %s"), hm);
    TxtLinha th = txt_linha_bruta(TXT_SENSE_DIAL, hb, 255, 255, 255, 255);
    TxtLinha ta = txt_linha_bruta(TXT_PAPEL_BODY_L, ab, 0xC3, 0xCF, 0xE9, 255);
    txt_desenhar_alpha(th, ox - th.w * .5f, oy - th.h * .5f - 22.0f, a);
    txt_desenhar_alpha(ta, ox - ta.w * .5f, oy + th.h * .5f - 14.0f, a); }
  if (fDial && ajustes_vidro_contorno()) gfx_anel_fora((GfxRect){ ox - 211.0f, oy - 211.0f, 422.0f, 422.0f }, .5f, 4.0f, 2.0f, 1, 1, 1, .92f * a);
  /* - e + (58) aos lados; apagados no limite */
  { GfxRect m = { D.x - 78.0f, oy - 29.0f, 58.0f, 58.0f }, p = { D.x + 466.0f, oy - 29.0f, 58.0f, 58.0f };
    float am = dialMin <= 15 ? .32f : 1.0f, ap = dialMin >= 180 ? .32f : 1.0f;
    gfx_cor(m, .5f, 1, 1, 1, .094f * a * am);
    gfx_cor(p, .5f, 1, 1, 1, .094f * a * ap);
    gfx_cor((GfxRect){ m.x + 21.0f, m.y + 28.0f, 16.0f, 2.0f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_F2F5FF), a * am);
    gfx_cor((GfxRect){ p.x + 21.0f, p.y + 28.0f, 16.0f, 2.0f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_F2F5FF), a * ap);
    gfx_cor((GfxRect){ p.x + 28.0f, p.y + 21.0f, 2.0f, 16.0f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_F2F5FF), a * ap); }
}

static void desenharPassosGuia(const SenseBloco *bl, float cx, float base, float a) {
  int passo = 1, total = 3;
  if (bl->acaoValor[0]) sscanf(bl->acaoValor, "%d,%d", &passo, &total);
  if (total < 1) total = 3;
  /* xenpq/JJRj8: tracos 40 x 4 (vao 8): feitos lilas, o atual branco, futuros apagados; rotulo 22/500 */
  float x = cx;
  for (int i = 0; i < total; i++) {
    if (i + 1 < passo) gfx_cor((GfxRect){ x, base, 40.0f, 4.0f }, .5f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), a);
    else if (i + 1 == passo) gfx_cor((GfxRect){ x, base, 40.0f, 4.0f }, .5f, 1, 1, 1, a);
    else gfx_cor((GfxRect){ x, base, 40.0f, 4.0f }, .5f, 1, 1, 1, .22f * a);
    x += 48.0f;
  }
  char pb[64];
  snprintf(pb, sizeof pb, i18n("Passo %d de %d"), passo, total);
  TxtLinha tp = txt_linha_bruta(TXT_HERO_META, pb, 0xC3, 0xCF, 0xE9, 255);
  txt_desenhar_alpha(tp, x + 14.0f, base + 2.0f - tp.h * 0.5f, a);
}
static void desenharCenaGuiada(const SenseBloco *bl, float curY, float a) {
  float cx = SUI_X + 62.0f, base = curY + 34.0f;
  desenharPassosGuia(bl, cx, base, a);
  int novC = perguntaNovidade(bl);   /* Ywqy5: manchete quebra em ~400, apoio mais perto */
  txt_bloco_corta_bruto(TXT_SENSE_GUIA, bl->cabecalho, 0xF6, 0xF8, 0xFF, cx, base + 50.0f, novC ? 330.0f : 450.0f, 62.0f, a, 2);
  if (bl->corpo[0])
    txt_bloco_corta_bruto(TXT_PAPEL_BODY_L, bl->corpo, 0xC3, 0xCF, 0xE9, cx, base + (novC ? 194.0f : 214.0f), novC ? 400.0f : 450.0f, 30.0f, a * .92f, 2);
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    int k = t->idx;
    float f = S.animTarg[i];
    if (t->tipo == TARG_PERGUNTA && k >= 0 && k < bl->nFatos) {
      float rp = normR(16.0f, t->r.h);
      int ti = f > 0.5f ? 0x10 : 0xF3;
      { float r0 = GFX_HEXBYTE_F(0x1B), g0 = GFX_HEXBYTE_F(0x20), b0 = GFX_HEXBYTE_F(0x2B);
        if (perguntaNovidade(bl)) { r0 = GFX_HEXBYTE_F(0x2A); g0 = GFX_HEXBYTE_F(0x2E); b0 = GFX_HEXBYTE_F(0x3E); }   /* Ywqy5 */
        gfx_cor(t->r, rp, r0 + (GFX_HEXBYTE_F(0xF2) - r0) * f, g0 + (GFX_HEXBYTE_F(0xF6) - g0) * f, b0 + (1.0f - b0) * f, a); }
      if (f > 0.05f && ajustes_vidro_contorno()) gfx_anel_fora(t->r, rp, 3.0f, 2.0f, 1, 1, 1, f * a);
      int nov = perguntaNovidade(bl);
      int largo = nov && t->r.w > 400.0f;   /* Tanto faz: icone a esquerda, texto ao lado */
      { const char *ic = iconePergunta(bl->fatos[k][0]);
        float icr = 1, icg = 1, icb = 1;
        if (nov) {   /* Ywqy5: bussola azul, relogio ambar, embaralhar lilas */
          ic = k == 0 ? "aj_compass" : k == 1 ? "aj_rotate-ccw-clock" : "aj_shuffle";
          if (k == 0) { icr = GFX_HEXBYTE_F(0x8F); icg = GFX_HEXBYTE_F(0xA8); icb = 1.0f; }
          else if (k == 1) { icr = GFX_HEXBYTE_F(0xF0); icg = GFX_HEXBYTE_F(0xB8); icb = GFX_HEXBYTE_F(0x60); }
          else { icr = GFX_HEXBYTE_F(0xB7); icg = GFX_HEXBYTE_F(0x9A); icb = 1.0f; }
        }
        float d = nov ? 44.0f : 40.0f;
        GfxRect cc = largo ? (GfxRect){ t->r.x + 22.0f, t->r.y + (t->r.h - d) * 0.5f, d, d }
                           : (GfxRect){ t->r.x + (nov ? 22.0f : 24.0f), t->r.y + (nov ? 22.0f : 24.0f), d, d };
        gfx_cor(cc, 0.5f, f > 0.5f ? 0.86f : 1.0f, f > 0.5f ? 0.89f : 1.0f, f > 0.5f ? 0.96f : 1.0f, (f > 0.5f ? 1.0f : (nov ? 0.12f : 0.08f)) * a);
        if (nov && f > 0.5f) { icr = GFX_HEXBYTE_F(0x2A); icg = GFX_HEXBYTE_F(0x3A); icb = GFX_HEXBYTE_F(0x70); }
        if (!nov) { icr = ti / 255.0f; icg = ti / 255.0f; icb = (ti + (f > 0.5f ? 0x17 : 0)) / 255.0f; }
        gfx_icone((GfxRect){ cc.x + (d - 22.0f) * 0.5f, cc.y + (d - 22.0f) * 0.5f, 22.0f, 22.0f }, ic ? ic : "aj_sparkle", icr, icg, icb, a); }
      { float tx = largo ? t->r.x + 100.0f : t->r.x + 24.0f;
        float ty = largo ? t->r.y + 48.0f - 16.0f : t->r.y + (nov ? 98.0f : 92.0f);
        float sy = largo ? t->r.y + 75.0f - 10.0f : t->r.y + (nov ? 130.0f : 134.0f);
        txt_desenhar_alpha(txt_linha_corta_bruta(TXT_PAPEL_T28M, bl->fatos[k][0], ti, ti, ti + (f > 0.5f ? 0x17 : 0), 255, t->r.x + t->r.w - 24.0f - tx),
                           tx, ty, a);
        txt_desenhar_alpha(txt_linha_corta_bruta(TXT_HERO_META, bl->fatos[k][1], f > 0.5f ? 0x3A : 0xA9, f > 0.5f ? 0x43 : 0xB2, f > 0.5f ? 0x55 : 0xC4, 255, t->r.x + t->r.w - 24.0f - tx),
                           tx, sy, a); }
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_PERGUNTA_PULAR) {
      desenharPilhaVidroIco(t->r, "Pular", 1, f, a, 0, 0, NULL);   /* JJRj8: Pular sem icone */
      registrarAlvoRecorte(i, t->r);
      /* Ywqy5: na primeira pergunta, Voltar sai do fluxo — a dica fica ao lado */
      if (guiaPasso(bl) == 1) {
        TxtLinha tv = txt_linha(TXT_HERO_META, i18n("Voltar para sair"), 0xC3, 0xCF, 0xE9, 255);
        float vx = t->r.x + t->r.w + 22.0f, vy = t->r.y + t->r.h * 0.5f;
        gfx_icone((GfxRect){ vx, vy - 9.0f, 18.0f, 18.0f }, "aj_corner-up-left", GFX_HEXBYTE_F(0xC3), GFX_HEXBYTE_F(0xCF), GFX_HEXBYTE_F(0xE9), a);
        txt_desenhar_alpha(tv, vx + 26.0f, vy - (float)tv.h * 0.5f, a);
      }
    }
  }
}


static void desenharCenaPergunta(const SenseBloco *bl, float curY, float a) {
  /* F-22M (x1tW71/uv2vG): cada etapa troca em 240 ms — indicador, texto e
     cartoes juntos, subindo 8 px; reduzido troca direto. O ancoradouro do
     painel (topo direito) nao se mexe. */
  { static uint64_t genVista; static Uint32 tEtapa;
    Uint32 agora = SDL_GetTicks();
    if (S.resp.geracao != genVista) { genVista = S.resp.geracao; tEtapa = agora; }
    if (!ajustes_animacoes_reduzidas() && agora - tEtapa < 240u) {
      float u = (float)(agora - tEtapa) / 240.0f, ec = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);
      a *= ec;
      curY += 8.0f * (1.0f - ec);
    } }
  if (perguntaTempo(bl)) { desenharCenaTempo(bl, curY, a); return; }
  if (perguntaGuiada(bl)) { desenharCenaGuiada(bl, curY, a); return; }
  // trilha de passos: acaoValor = "passo,total" (xenpq: 24/40/24 x 6, vao 8;
  // o passo atual mais longo, o futuro no azul apagado do Sense).
  int passo = 1, total = 3;
  if (bl->acaoValor[0]) sscanf(bl->acaoValor, "%d,%d", &passo, &total);
  if (total < 1) total = 3;
  {
    float dx = SUI_X + SUI_PAD_X;
    float dashY = curY - 76.0f;
    for (int i = 0; i < total; i++) {
      float w = (i + 1 == passo) ? 40.0f : 24.0f;
      if (i < passo) gfx_cor((GfxRect){ dx, dashY, w, 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.95f * a);
      else gfx_cor((GfxRect){ dx, dashY, w, 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2D3853), a);
      dx += w + 8.0f;
    }
    char passoBuf[64];
    snprintf(passoBuf, sizeof passoBuf, i18n("Passo %d de %d"), passo, total);
    TxtLinha tp = txt_linha_bruta(TXT_PAPEL_CAPTION, passoBuf, GFX_TOK_BYTES(NV_C_GLASS_MUT), 255);
    txt_desenhar_alpha(tp, dx + 4.0f, dashY + 3.0f - tp.h * 0.5f, a);
  }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_PERGUNTA) continue;
    int k = t->idx;
    float f = S.animTarg[i];
    float rp = normR(24.0f, t->r.h);
    corTok(t->r, rp, tokChipBg(), mulSup(1.6f) * a);
    if (f > 0.05f) {
      gfx_cor(t->r, rp, GFX_TOK_RGB(NV_C_HOME21_C_2D3853), f * a);
      if (ajustes_vidro_contorno()) gfx_anel(t->r, rp, 2.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.92f * f * a);
    }
    if (k >= 0 && k < bl->nFatos) {
      const char *ic = iconePergunta(bl->fatos[k][0]);
      float tx = t->r.x + 24.0f;
      if (ic) {
        gfx_icone((GfxRect){ t->r.x + 24.0f, t->r.y + 35.0f, 22.0f, 22.0f }, ic, 0.96f, 0.96f, 0.98f, a);
        tx = t->r.x + 60.0f;
      }
      TxtLinha tt = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, bl->fatos[k][0], GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, t->r.x + t->r.w - 24.0f - tx);
      txt_desenhar_alpha(tt, tx, t->r.y + 46.0f - tt.h * 0.5f, a);
      if (bl->fatos[k][1][0]) {
        TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bl->fatos[k][1], GFX_TOK_BYTES(NV_C_GLASS_MUT), 255, t->r.w - 48.0f);
        txt_desenhar_alpha(ts, t->r.x + 24.0f, t->r.y + 77.0f - ts.h * 0.5f, a * 0.92f);
      }
    }
    registrarAlvoRecorte(i, t->r);
  }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_PERGUNTA_PULAR) continue;
    desenharPilhaVidroIco(t->r, "Pular", 1, S.animTarg[i], a, 0, 0, "aj_step-forward");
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
  /* padeP: o grafico mora no cartao do historico, sem fundo proprio */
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
    corTok((GfxRect){ gx0, ty, gx1 - gx0, 1.0f }, 0.0f, tokBorda(), 2.0f * a);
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
        { float pos[2] = { 0.0f, 1.0f };   /* barra arredondada, ciano no alto -> violeta */
          unsigned al = (unsigned)(242.0f * a);
          unsigned cor[2] = { 0x54F5FF00u | al, 0x8A6BFF00u | al };
          gfx_degrade((GfxRect){ bx, gy1 - bh, bw, bh }, bw * 0.5f, 0, 2, pos, cor); }
      }
      // Marca de pausa somente em slot vazio: nunca uma fita ambar colada sob
      // uma barra azul cheia. A marca ocupa os 4 px imediatamente acima da
      // linha de base (base comum em gy1), como nas pranchas.
      if (pauses[i] && vals[i] == 0) {
        { float d = bw + 6.0f;   /* pausa real: circulo laranja com II */
          GfxRect pc = { bx + bw * 0.5f - d * 0.5f, gy1 - d - 2.0f, d, d };
          gfx_cor(pc, 0.5f, GFX_TOK_RGB(NV_C_AMBER), 0.95f * a);
          gfx_cor((GfxRect){ pc.x + d * 0.32f, pc.y + d * 0.28f, 2.0f, d * 0.44f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_1A1A1F), a);
          gfx_cor((GfxRect){ pc.x + d * 0.58f, pc.y + d * 0.28f, 2.0f, d * 0.44f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_1A1A1F), a); }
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

static int strContemCI(const char *hay, const char *needle) {
  size_t nl;
  if (!hay || !needle || !needle[0]) return 0;
  nl = strlen(needle);
  for (const char *p = hay; *p; p++) {
    size_t i = 0;
    while (i < nl && p[i]) {
      unsigned char a = (unsigned char)p[i];
      unsigned char b = (unsigned char)needle[i];
      if (a >= 'A' && a <= 'Z') a = (unsigned char)(a + ('a' - 'A'));
      if (b >= 'A' && b <= 'Z') b = (unsigned char)(b + ('a' - 'A'));
      if (a != b) break;
      i++;
    }
    if (i == nl) return 1;
  }
  return 0;
}

static unsigned diagCorNo(const SenseBloco *bl, int n, int *estadoOut) {
  const char *det = (bl && bl->nFatos > 1 + n) ? bl->fatos[1 + n][1] : "";
  int temSessaoEstrutural = 0;
  if (bl) {
    if (diagTemEvBuffer(bl, NULL)) temSessaoEstrutural = 1;
    for (int f = 0; f < bl->nFatos && !temSessaoEstrutural; f++) {
      if (strncmp(bl->fatos[f][0], "chart:", 6) == 0 ||
          strncmp(bl->fatos[f][0], "pill:", 5) == 0)
        temSessaoEstrutural = 1;
    }
  }
  int semSessao = (!bl || bl->nFatos <= 0 || !temSessaoEstrutural ||
                   strContemCI(bl->fatos[0][0], "no session") ||
                   strContemCI(bl->cabecalho, "nothing playing") ||
                   strContemCI(bl->cabecalho, "nada tocando"));
  if (semSessao) {
    if (n == 0 && (strContemCI(det, "online") || strContemCI(det, "conectad") ||
                   strContemCI(det, "mb/s"))) {
      if (estadoOut) *estadoOut = 1;
      return NV_C_GREEN;
    }
    if (estadoOut) *estadoOut = 0;
    return NV_C_GLASS_MUT;
  }
  if (strContemCI(det, "no request") || strContemCI(det, "no session")) {
    if (estadoOut) *estadoOut = 0;
    return NV_C_GLASS_MUT;
  }
  if (strContemCI(det, "didn't start") || strContemCI(det, "interruption") ||
      strContemCI(det, "falh") || strContemCI(det, "erro") ||
      strContemCI(det, "timeout") || strContemCI(det, "offline") || n == 2) {
    if (estadoOut) *estadoOut = 2;
    return NV_C_AMBER;
  }
  if (estadoOut) *estadoOut = 1;
  return NV_C_GREEN;
}

// V0kx8c/padeP/wQKcx: cadeia rede → resposta da fonte → reproducao, com o
// quadro da amostra na esquerda e, na direita, o grafico EV_BUFFER quando
// ha leitura — ou o aviso "sem grafico" quando nao ha sessao/amostra.
static void desenharCenaDiag(const SenseBloco *bl, float curY, float a) {
  static const char *const NO_ICONES[3] = { "aj_wifi", "aj_server", "aj_play" };
  float left = SUI_X + SUI_PAD_X, top = curY + 46.0f;   /* a manchete de 46 mora acima */
  int evPct = 0, temEv = diagTemEvBuffer(bl, &evPct);
  int vals[30], pauses[30], nBars = diagChartBarras(bl, vals, pauses);
  float cardBg[3] = { GFX_HEXBYTE_F(0x1B), GFX_HEXBYTE_F(0x20), GFX_HEXBYTE_F(0x2B) };
  if (nBars > 0) {
    /* padeP: medidor 322 x 276 e o grafico ao lado, no mesmo cartao */
    GfxRect g = { left, top, 322.0f, 276.0f };
    GfxRect c = { left + 348.0f, top, SUI_CONT_W - 348.0f, 276.0f };
    float nivel = temEv ? (float)evPct / 100.0f : 0.3f;
    int baixa = nivel < 0.5f;
    gfx_cor(g, normR(16.0f, g.h), cardBg[0], cardBg[1], cardBg[2], a);
    gfx_cor(c, normR(16.0f, c.h), cardBg[0], cardBg[1], cardBg[2], a);
    { GfxRect arc = { g.x + 46.0f, g.y + 28.0f, 230.0f, 230.0f };
      gfx_arco(arc, 14.0f, 0.75f, 0.5f, GFX_HEXBYTE_F(0x3A), GFX_HEXBYTE_F(0x40), GFX_HEXBYTE_F(0x56), a);
      gfx_arco(arc, 14.0f, 0.75f, 0.5f * nivel, baixa ? 0.98f : 0.33f, baixa ? 0.62f : 0.86f, baixa ? 0.25f : 0.62f, a); }
    { TxtLinha tn = txt_linha(TXT_SENSE_HEROI, i18n(baixa ? "Baixa" : "Folgada"), baixa ? 0xFA : 0x4C, baixa ? 0x9E : 0xC3, baixa ? 0x40 : 0x8A, 255);
      txt_desenhar_alpha(tn, g.x + (g.w - (float)tn.w) * 0.5f, g.y + 150.0f, a);
      TxtLinha tc = txt_linha(TXT_PAPEL_CAPTION, i18n("Nível atual da reserva"), GFX_TOK_BYTES(NV_C_GLASS_MUT), 255);
      txt_desenhar_alpha(tc, g.x + (g.w - (float)tc.w) * 0.5f, g.y + 214.0f, a); }
    txt_desenhar_alpha(txt_linha(TXT_PAPEL_BODY_L_STRONG, i18n("Histórico da reserva"), 0xF3, 0xF2, 0xEF, 255), c.x + 24.0f, c.y + 20.0f, a);
    desenharGraficoBuffer((GfxRect){ c.x + 24.0f, c.y + 64.0f, c.w - 48.0f, c.h - 88.0f }, vals, pauses, nBars, a);
  } else if (diagTemPilula(bl)) {
    /* V0kx8c: so a linha de apoio sob a manchete */
    const char *ap = bl->nFatos > 0 && bl->fatos[0][1][0] ? bl->fatos[0][1] : bl->corpo;
    TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, ap, 0xA9, 0xB2, 0xC4, 255, SUI_CONT_W);
    txt_desenhar_alpha(ts, left, top, a);
  } else {
    /* wQKcx: quadro de estado (sem sessao) */
    GfxRect q = { left, top, SUI_CONT_W, 114.0f };
    gfx_cor(q, normR(16.0f, q.h), GFX_TOK_RGB(NV_C_HOME21_C_222B3D), a);
    gfx_cor((GfxRect){ q.x + 24.0f, q.y + 37.0f, 40.0f, 40.0f }, 0.5f, 1, 1, 1, 0.08f * a);
    gfx_icone((GfxRect){ q.x + 34.0f, q.y + 47.0f, 20.0f, 20.0f }, "aj_monitor", 1, 1, 1, a);
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_PAPEL_SECTION, bl->nFatos > 0 && bl->fatos[0][0][0] ? bl->fatos[0][0] : i18n("Nenhum vídeo tocando"),
                                             0xF3, 0xF2, 0xEF, 255, q.w - 110.0f), q.x + 84.0f, q.y + 26.0f, a);
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bl->nFatos > 0 && bl->fatos[0][1][0] ? bl->fatos[0][1] : bl->corpo,
                                             0xA9, 0xB2, 0xC4, 255, q.w - 110.0f), q.x + 84.0f, q.y + 66.0f, a);
  }
  /* os 3 cartoes de etapa: icone em circulo de 40 com selo, titulo 24/600 e 2 linhas de 18 */
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_ACAO_SEC || strcmp(t->id, "no")) continue;
    int n = t->idx - 100, estNo = 0;
    float f = S.animTarg[i];
    unsigned tok;
    if (n < 0 || n > 2) continue;
    tok = diagCorNo(bl, n, &estNo);
    { GfxRect r = t->r;
      float rr = normR(16.0f, r.h);
      gfx_cor(r, rr, cardBg[0] + (GFX_HEXBYTE_F(0xF2) - cardBg[0]) * f, cardBg[1] + (GFX_HEXBYTE_F(0xF6) - cardBg[1]) * f,
              cardBg[2] + (1.0f - cardBg[2]) * f, a);
      if (f > 0.05f && ajustes_vidro_contorno()) gfx_anel_fora(r, rr, 3.0f, 2.0f, 1, 1, 1, f * a);
      { int ti = f > 0.5f ? 0x10 : 0xF3, ts = f > 0.5f ? 0x3A : 0xA9;
        GfxRect ic = { r.x + 24.0f, r.y + 24.0f, 40.0f, 40.0f };
        gfx_cor(ic, 0.5f, f > 0.5f ? 0.85f : 1.0f, f > 0.5f ? 0.88f : 1.0f, f > 0.5f ? 0.95f : 1.0f, (f > 0.5f ? 1.0f : 0.08f) * a);
        gfx_icone((GfxRect){ ic.x + 10.0f, ic.y + 10.0f, 20.0f, 20.0f }, NO_ICONES[n], ti / 255.0f, ti / 255.0f, ti / 255.0f, a);
        if (estNo == 1 || estNo == 2) {
          GfxRect bdg = { ic.x + 26.0f, ic.y + 26.0f, 18.0f, 18.0f };
          gfx_cor(bdg, 0.5f, GFX_TOK_RGB(tok), a);
          gfx_icone((GfxRect){ bdg.x + 4.0f, bdg.y + 4.0f, 10.0f, 10.0f }, estNo == 1 ? "aj_check" : "aj_triangle-alert",
                    GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
        }
        if (bl->nFatos > 1 + n) {
          txt_desenhar_alpha(txt_linha_corta_bruta(TXT_PAPEL_SECTION, bl->fatos[1 + n][0], ti, ti, ti + (f > 0.5f ? 0x17 : 0), 255, r.w - 48.0f),
                             r.x + 24.0f, r.y + 84.0f, a);
          txt_bloco_bruto(TXT_PAPEL_BODY, bl->fatos[1 + n][1], ts, ts + 9, ts + 27, r.x + 24.0f, r.y + 124.0f, r.w - 48.0f, 26.0f, a, 2);
        } }
    }
    registrarAlvoRecorte(i, t->r);
  }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo == TARG_TENTAR) {
      desenharPilhaVidroIco(t->r, "Tentar de novo", 1, S.animTarg[i], a, 0, 0, "aj_rotate-cw");
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_ACAO_SEC && t->id[0] && strcmp(t->id, "no") && t->idx >= 0 && t->idx < bl->nFatos) {
      desenharPilhaVidroIco(t->r, bl->fatos[t->idx][1], 0, S.animTarg[i], a, 0, 0, "aj_list");
      registrarAlvoRecorte(i, t->r);
    }
  }
}

// Saude no palco (D8-09/10): acoes, undo direcionado e servicos por pagina.
static void sauBotao(int ti, const char *ico, int primaria, int icoDepois, float a) {
  const SuiTarg *t = &S.targs[ti];
  GfxRect r = t->r;
  float f = S.animTarg[ti]; if (f < 0.0f) f = 0.0f; if (f > 1.0f) f = 1.0f;
  float r0 = primaria ? GFX_HEXBYTE_F(0xA4) : 1.0f, g0 = primaria ? GFX_HEXBYTE_F(0xBB) : 1.0f, b0 = 1.0f, a0 = primaria ? 1.0f : 0.051f;
  /* yBL1F: repouso branco 5 % (primaria #A4BBFF, tinta #101934); foco #2D3853,
     aro #E5EDFF so com Contorno do vidro */
  gfx_cor(r, 0.5f, r0, g0, b0, a0 * a * (1.0f - f));
  if (f > 0.01f) {
    gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2D3853), f * a);
    if (ajustes_vidro_contorno()) gfx_anel(r, 0.5f, 2.0f, GFX_TOK_RGB(NV_C_HOME21_C_E5EDFF), f * a);
  }
  { int ink = primaria && f < 0.5f;
    int cr = ink ? 0x10 : 255, cg = ink ? 0x19 : 255, cb = ink ? 0x34 : 255;
    TxtLinha tl = txt_linha_corta_bruta(primaria ? TXT_G21B : TXT_HERO_META, t->frase, cr, cg, cb, 255, r.w - 40.0f);
    float ix = icoDepois ? r.x + 24.0f + (float)tl.w + 10.0f : r.x + 22.0f;
    float tx = icoDepois ? r.x + 24.0f : r.x + 56.0f;
    float is = icoDepois ? 20.0f : 22.0f;
    if (ico) gfx_icone((GfxRect){ ix, r.y + (r.h - is) * 0.5f, is, is }, ico, cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
    txt_desenhar_alpha(tl, tx, r.y + (r.h - (float)tl.h) * 0.5f, a); }
  registrarAlvoRecorte(ti, r);
}

static void desenharCenaSaude(float a) {
  float L = SUI_X + 64.0f, R = SUI_X + 776.0f, top = SUI_Y + 108.0f, hh;
  int pag = senseacao_pagina_atual(), pagTot = senseacao_pagina_total();
  int ini = pag * SAU_POR_PAG, fim = ini + SAU_POR_PAG;
  char head[200], sub[160], corpo[240];
  if (fim > sauN) fim = sauN;
  /* esquerda: manchete, apoio, acoes */
  sauManchete(head, sizeof head, sub, sizeof sub);
  hh = txt_bloco_bruto(TXT_SENSE_HEROI, head, 255, 255, 255, L, top, 640.0f, 50.0f, a, 2);
  if (sub[0]) txt_bloco_bruto(TXT_ILHA_SUB, sub, 0xF3, 0xF2, 0xEF, L, top + hh + 16.0f, 640.0f, 23.0f, 0.878f * a, 2);
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (!strcmp(t->id, "saude-diag")) sauBotao(i, "aj_activity", 1, 0, a);
    else if (!strcmp(t->id, "saude-tv")) sauBotao(i, "aj_monitor", 0, 0, a);
    else if (!strcmp(t->id, "saude-gosto")) sauBotao(i, "aj_sparkles", 0, 0, a);
    else if (!strcmp(t->id, "saude-desfazer") || !strncmp(t->id, "saude-df", 8)) {
      /* "O que o Sense mudou": marca 18 + 21/500 88 %, corpo 19/400 branco */
      float ym = t->r.y - 20.0f;
      float hb = txt_bloco_bruto(TXT_ILHA_SUB, sauMudou(corpo, sizeof corpo, NULL, 0) ? corpo : "", 255, 255, 255, 0, 0, 640.0f, 23.0f, 0.0f, 3);
      ym -= hb + 37.0f;
      { GfxRect mk = { L, ym + 3.5f, 18.0f, 18.0f };
        if (!gfx_sense_fluxo(mk, 9.0f, 0.0f, 5, a)) marcaSense(mk, a); }
      txt_desenhar_alpha(txt_linha_bruta(TXT_HERO_META, i18n("O que o Sense mudou"), 0xF3, 0xF2, 0xEF, 255), L + 28.0f, ym, 0.878f * a);
      txt_bloco_bruto(TXT_ILHA_SUB, corpo, 255, 255, 255, L, ym + 37.0f, 640.0f, 23.0f, a, 3);
      sauBotao(i, "aj_rotate-ccw", 0, 0, a);
    } else if (t->tipo == TARG_RETOMAR_ADDON) sauBotao(i, "aj_rotate-ccw", 0, 0, a);
    else if (t->tipo == TARG_PAG_PROX || t->tipo == TARG_PAG_ANT) {
      char pl[32];
      int prox = t->tipo == TARG_PAG_PROX;
      if (prox) sauBotao(i, "aj_chevron-right", 0, 1, a);
      else sauBotao(i, "aj_chevron-left", 0, 0, a);
      snprintf(pl, sizeof pl, i18n("%d de %d"), pag + 1, pagTot);
      { TxtLinha tp = txt_linha_bruta(TXT_PAPEL_CAPTION, pl, 0xF3, 0xF2, 0xEF, 255);
        txt_desenhar_alpha(tp, t->r.x + t->r.w + 16.0f, t->r.y + (t->r.h - (float)tp.h) * 0.5f, 0.878f * a); }
    }
  }
  /* direita: Servicos agora */
  txt_desenhar_alpha(txt_linha_bruta(TXT_HERO_META, i18n("Serviços agora"), 0xF3, 0xF2, 0xEF, 255), R, top, 0.878f * a);
  { float y = top + 25.0f;
    for (int i = ini; i < fim; i++, y += 85.0f) {
      const SenseSaudeLinha *l = &sauLin[i];
      int fora = l->estado == SENSE_SAUDE_FORA || l->quarentena, lento = l->estado == SENSE_SAUDE_LENTO;
      unsigned c = fora ? 0xEE4D4Du : lento ? 0xE8A84Bu : l->estado == SENSE_SAUDE_OK ? 0x3DDC84u : 0x5A6476u;
      gfx_cor((GfxRect){ R, y + 35.0f, 14.0f, 14.0f }, 0.5f, (float)(c >> 16) / 255.0f, (float)((c >> 8) & 255u) / 255.0f, (float)(c & 255u) / 255.0f, a);
      txt_desenhar_alpha(txt_linha_corta_bruta(TXT_HERO_META, l->nome, 255, 255, 255, 255, fora ? 400.0f : 600.0f), R + 30.0f, y + 15.0f, a);
      if (fora) {
        char st[96];
        if (l->quarentena) {
          time_t fimQ = time(NULL) + (time_t)l->restamS; struct tm tq; char hf[16] = "";
          if (localtime_r(&fimQ, &tq)) strftime(hf, sizeof hf, "%H:%M", &tq);
          snprintf(st, sizeof st, i18n("Fora · em quarentena até %s"), hf);
        } else snprintf(st, sizeof st, "%s", i18n("Fora do ar"));
        txt_desenhar_alpha(txt_linha_bruta(TXT_PAPEL_CAPTION, st, 0xF3, 0xF2, 0xEF, 255), R + 30.0f, y + 47.0f, 0.878f * a);
      } else {
        char ms[32] = "", stL[96];
        /* o limite e o mesmo de sensesaude_prazo_ref_ms (SENSE.md, Saude) */
        unsigned pz = sensesaude_prazo_ref_ms ? sensesaude_prazo_ref_ms() : 5000u;
        snprintf(stL, sizeof stL, i18n("Lento · mais de %u s para responder"), (pz + 999u) / 1000u);
        const char *st = lento ? stL
                       : l->estado == SENSE_SAUDE_OK ? "OK"
                       : l->estado == SENSE_SAUDE_DESLIGADO ? i18n("Desligado") : i18n("Sem medida");
        float sx = R + 30.0f;
        if (l->respostas > 0) {
          snprintf(ms, sizeof ms, i18n("%u ms"), l->medianaMs);
          TxtLinha tm = txt_linha_bruta(TXT_HERO_META, ms, lento ? 0xE8 : 255, lento ? 0xA8 : 255, lento ? 0x4B : 255, 255);
          txt_desenhar_alpha(tm, sx, y + 44.0f, a);
          sx += (float)tm.w + 10.0f;
        }
        txt_desenhar_alpha(txt_linha_bruta(TXT_PAPEL_CAPTION, st, 0xF3, 0xF2, 0xEF, 255), sx, y + 47.0f, 0.878f * a);
      }
      gfx_cor((GfxRect){ R, y + 84.0f, 640.0f, 1.0f }, 0.0f, 1, 1, 1, 0.078f * a);
    } }
}


static void desenharOverlay(float a) {
  const SenseBloco *lista = blocoLista();
  int confirma = S.overlay == OVERLAY_CONFIRMA;
  int erro = S.overlay == OVERLAY_ERRO;
  const char *hora = NULL, *inicial = NULL;
#ifdef NV_SHOT_HOOKS
  if (S.shotHoraFixa[0]) hora = S.shotHoraFixa;
  if (S.shotInicialFixa[0]) inicial = S.shotInicialFixa;
#endif
  overlayPalco(S.overlayPalco, S.frase, hora, inicial, erro, S.overlay == OVERLAY_DESFEITO, a);
  char tituloLista[256];
  const char *titulo = erro ? (S.resp.fala[0] ? S.resp.fala : i18n(SENSE_OVERLAY_ERRO))
                            : i18n(SENSE_LISTA_DESFEITA);
  if (confirma) {
    snprintf(tituloLista, sizeof tituloLista, i18n(SENSE_LISTA_PERGUNTA),
             lista->acaoAlvo[0] ? lista->acaoAlvo : "Sense");
    titulo = tituloLista;
  }
  const float x = 264.0f, largura = 1392.0f;
  TxtLinha t = txt_linha_corta_bruta(TXT_LOG_N44, titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, largura);
  txt_desenhar_alpha(t, x, S.overlayPalco.y + 116.0f, a);
  unsigned tinta = confirma ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG_88;
  txt_bloco_bruto(overlayFonteCorpo(S.overlay), S.overlayDescricao, GFX_TOK_BYTES(tinta),
                  x, S.overlayCorpoY, overlayLarguraCorpo(S.overlay),
                  confirma ? 28.0f : 32.0f, GFX_TOK_A(tinta) * a, 4);
  if (confirma && lista->nTitulos > 0) {
    const float w = (largura - 5.0f * 20.0f) / 6.0f;
    const float y = S.overlayPostersY;
    for (int i = 0; i < lista->nTitulos; i++) {
      const SenseTitulo *st = &lista->titulos[i];
      GfxRect r = { x + i * (w + 20.0f), y, w, 304.0f };
      GLuint tex = texturaPosterSense(st, r.w);
      sense_cor(r, NV_R_CARD / r.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
      if (tex && SENSE_TEM(gfx_arte_cover)) gfx_arte_cover(r, tex, 2.0f / 3.0f, NV_R_CARD, 0, a);
      else if (tex) gfx_rect(r, tex, GFX_CARD, 0, 0, 0, NV_R_CARD / r.h, 1, 1, 1, a);
      anelTok(r, NV_R_CARD / r.h, 1, NV_C_GLASS_DIVIDER, a);
      TxtLinha nome = txt_linha_corta_bruta(TXT_PAPEL_CAPTION_STRONG, st->titulo,
                                            GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w);
      txt_desenhar_alpha(nome, r.x, y + 314.0f, a);
      sense_texto(TXT_PAPEL_CAPTION, st->ano, r.x, y + 356.0f, w, NV_C_GLASS_FG_45, a);
    }
    float by = S.targs[0].r.y;
    sense_cor((GfxRect){x, by - 29.0f, largura, 1.0f}, 0, NV_C_GLASS_DIVIDER, a);
    char n[40], nota[160];
    if (lista->nTitulos == 1) copiarTxtUi(n, sizeof n, i18n("1 título"));
    else snprintf(n, sizeof n, i18n("%d títulos"), lista->nTitulos);
    snprintf(nota, sizeof nota, i18n(SENSE_LISTA_NOTA), n);
    TxtLinha l = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, nota, GFX_TOK_BYTES(NV_C_GLASS_FG_45),
                                       255, largura - (S.targs[1].r.x + S.targs[1].r.w - x) - 24.0f);
    txt_desenhar_alpha(l, x + largura - l.w, by + (56.0f - l.h) * 0.5f,
                       GFX_TOK_A(NV_C_GLASS_FG_45) * a);
  }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *alvo = &S.targs[i];
    int fundo = alvo->tipo == TARG_LISTA_CRIAR;
    overlayPilha(alvo->r, alvo->frase, overlayIcone(alvo->tipo), fundo, i == S.foco, a);
    ponteiro_alvo(alvo->r.x, alvo->r.y, alvo->r.w, alvo->r.h,
                  focarPonteiro, ativarPonteiro, i, 0);
  }
}

static void desenharCenaRepouso(float a) {
  if (S.ouvindo) return;   // unHGa: ilha com veu
  // O7-07 (rfEqe): manchete e cartoes de exemplo em degrade #262B3A -> #1E2230
  // com a luz da cor do icone no canto; foco = cartao claro (aro so com Contorno).
  { TxtLinha th = txt_linha(TXT_SENSE_TIT, i18n("Como posso ajudar?"), 0xF6, 0xF8, 0xFF, 255);
    txt_desenhar_alpha(th, SUI_X + SUI_PAD_X, SUI_Y + 133.0f - (float)th.h * 0.5f, a); }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_SUG_IDLE || t->idx < 0 || t->idx > 3) continue;
    int k = t->idx;
    float f = S.animTarg[i] > 1.0f ? 1.0f : S.animTarg[i];
    float cr = (float)((O77_COR[k] >> 16) & 0xFF) / 255.0f, cg = (float)((O77_COR[k] >> 8) & 0xFF) / 255.0f, cb = (float)(O77_COR[k] & 0xFF) / 255.0f;
    { float pos[2] = { 0.0f, 1.0f };
      unsigned al = (unsigned)(255.0f * a);
      unsigned cor[2] = { 0x262B3A00u | al, 0x1E223000u | al };
      gfx_degrade(t->r, 18.0f, 1, 2, pos, cor); }
    gfx_luz_canto(t->r, 18.0f / t->r.h, t->r.w, t->r.h, t->r.w * 0.5f, cr, cg, cb, 0.10f * a);
    if (f > 0.01f) {
      gfx_cor(t->r, 18.0f / t->r.h, GFX_TOK_RGB(NV_C_HOME21_C_F2F6FF), f * a);
      if (ajustes_vidro_contorno()) gfx_anel_fora(t->r, 18.0f / t->r.h, 3.0f, 2.0f, 1, 1, 1, f * a);
    }
    GfxRect cc = { t->r.x + 22.0f, t->r.y + (t->r.h - 44.0f) * 0.5f, 44.0f, 44.0f };
    gfx_cor(cc, 0.5f, 1, 1, 1, 0.12f * a);
    gfx_icone((GfxRect){ cc.x + 10.0f, cc.y + 10.0f, 24.0f, 24.0f }, O77_ICO[k], cr, cg, cb, a);
    int ti = f > 0.5f ? 0x10 : 0xF6;
    TxtLinha tt = txt_linha_corta(TXT_PAPEL_T28M, O77_TIT[k], ti, ti + (f > 0.5f ? 0x08 : 0x02), ti + (f > 0.5f ? 0x17 : 0x09), 255, t->r.w - 124.0f);
    txt_desenhar_alpha(tt, t->r.x + 100.0f, t->r.y + 39.0f - (float)tt.h * 0.5f, a);
    TxtLinha ts = txt_linha_corta_bruta(TXT_HERO_META, t->frase, f > 0.5f ? 0x3A : 0xC3, f > 0.5f ? 0x43 : 0xCF, f > 0.5f ? 0x55 : 0xE9, 255, t->r.w - 124.0f);
    txt_desenhar_alpha(ts, t->r.x + 100.0f, t->r.y + 75.0f - (float)ts.h * 0.5f, a);
    registrarAlvoRecorte(i, t->r);
  }
}

void senseui_desenhar(Uint32 agora) {
  float a = S.alpha * S.alpha * (3.0f - 2.0f * S.alpha);   /* desaceleracao suave */
  a *= daDock ? revelarDock : 1;
  if (daDock && a < .001f) return;
  if (!S.aberta && a < 0.01f) return;

  ponteiro_camada();

  // Escuta compacta: a luz que reage a voz nos 12 px de baixo da pilula do
  // relogio (16 % em silencio ate 38 % com voz, nivel suavizado em 120 ms);
  // a ilha desenha a hora por cima/por fora, sem segunda capsula nem veu.
  if (escutaCompacta()) {
    static float nivelSuave;
    static Uint32 antes;
    int red = ajustes_animacoes_reduzidas();
    float dt = antes ? (float)(agora - antes) / 1000.0f : 0.016f;
    float alvoN = (!red && st_nivel) ? anim_clamp(st_nivel(), 0, 1) : 0.0f;
    GfxRect c = ilha_relogio_repouso();
    antes = agora;
    nivelSuave += (alvoN - nivelSuave) * (1.0f - expf(-dt / 0.12f));
    /* unHGa: a luz do Sense corre forte na base da pilula (ciano -> lilas),
     * sem apagar o relogio. */
    /* atualizacao 15/12: O1-01 = fluido, sem reagir a voz (nivel fica so
       no medidor); still=1 no reduzido. */
    (void)nivelSuave;
    if (!gfx_sense_material(c, c.h * 0.5f, GFX_SM_FLUIDO, red ? 1.0f : 0.0f, 0, 0, a))
      gfx_cor((GfxRect){ c.x + c.h * 0.5f, c.y + c.h - 9.0f, c.w - c.h, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_8C73FF), 0.3f * a);
    return;
  }

  int vidro = ajustes_vidro();
  GfxRect tela = {0, 0, NV_TELA_W, NV_TELA_H};
  if (S.overlay) {
    float veu = vidro ? GFX_TOK_A(NV_C_VEU_PERGUNTA_VIDRO) : 0.60f;
    gfx_cor(tela, 0, GFX_TOK_RGB(NV_C_VEU_TELA_SOLIDO), veu * a);
  } else {
    corTok(tela, 0, vidro ? NV_C_VEU_TELA_VIDRO : NV_C_FLOW00_HERO_SCRIM_65,
           (vidro ? 1.55f : 1.0f) * a);
  }
  gfx_vidro_cobrir();
  if (S.overlay) {
    desenharOverlay(a);
    return;
  }

  float stageH = S.stageH > 8.0f ? S.stageH : 220.0f;
  GfxRect stage = { SUI_X, SUI_Y, SUI_W, stageH };
  float sr = normR(40, stage.h);   /* X2: raio 40 */
  // B10: o modal de TV deixa passar o video. No Sense solido so a transicao varia a opacidade.
  if (vidro) gfx_vidro_material(stage, sr, GFX_VIDRO_DENS_MODAL, a);
  else corTok(stage, sr, NV_C_GLASS_SOLID, a);
  /* X1 (VdQGs, todas as cenas): degrade azul-marinho, #1B2637 no alto a
     direita -> #181A2C embaixo a esquerda -> #0C111C embaixo a direita. */
  { float pos[3] = { 0.0f, 0.55f, 1.0f };
    unsigned al = (unsigned)(0xF0 * (a < 0 ? 0 : a > 1 ? 1 : a));
    unsigned cor[3] = { 0x1B263700u | al, 0x161A2A00u | al, 0x0E121D00u | al };
    gfx_degrade(stage, sr * stage.h, 0, 3, pos, cor);
    gfx_luz_canto(stage, sr, stage.w, 0.0f, stage.w * .55f, GFX_HEXBYTE_F(0x1F), GFX_HEXBYTE_F(0x2C), GFX_HEXBYTE_F(0x44), 0.35f * a); }
  // A luz do Sense e da escuta e do Pensando (SENSE.md 18); resposta pronta
  // e vidro liso como nas pranchas O1-03/O3 (RTtYK, tNHPB).
  if (stage.w < 1480 && (S.ouvindo || S.est == SENSE_EST_PENSANDO)) {
    int red = ajustes_animacoes_reduzidas();
    float ritmo = S.ouvindo ? 1.65f : S.est == SENSE_EST_PENSANDO ? .85f : .45f;
    float nivel = !red && S.ouvindo && st_nivel ? anim_clamp(st_nivel(),0,1) : 0;
    GfxRect faixa = stage;
    /* atualizacao 15/12: "Luz do Sense" 696x228 = seda field 0, sem ritmo
       nem reacao a voz. */
    if (faixa.h > 228) faixa.h = 228;
    (void)ritmo; (void)nivel;
    int ok = gfx_sense_material(faixa,sr*stage.h,GFX_SM_SEDA,red ? 1.0f : 0.0f,0,0,a);
    S.dotDrawCalls = ok && (S.ouvindo || S.est == SENSE_EST_PENSANDO);
    if (!ok)
      gfx_cor(faixa,sr*stage.h/faixa.h,GFX_TOK_RGB(NV_C_HOME21_C_1A2647),.75f*a);
  } else if (stage.w < 1480) {
    S.dotDrawCalls = 0;
    if (ajustes_vidro()) gfx_vidro_borda(stage,sr,a);
    else anelTok(stage,sr,1.0f,NV_C_ISLAND_SOLID_STROKE,a);
  } else {
    (void)desenharAuroraTopo;   /* O1..O7 (VdQGs): vidro liso, sem aurora no topo */
    if (ajustes_vidro()) gfx_vidro_borda(stage,sr,a);
    else anelTok(stage,sr,1.0f,NV_C_ISLAND_SOLID_STROKE,a);
  }

  // Barra superior: pilula da frase + chrome da direita
  desenharPilhaFrase(a, agora);
  desenharChromeDireita(a);

  // Conteudo dentro de area recortada
  if (stageH > 84.0f)
    gfx_recorte(SUI_X + 4.0f, SUI_VIEW_Y - 2.0f, SUI_W - 8.0f, stageH - 82.0f);
  else
    gfx_recorte(SUI_X + 4.0f, SUI_VIEW_Y - 2.0f, 1.0f, 1.0f);

  if (S.est == SENSE_EST_PENSANDO) {
    // nX81D: titulo do pedido em andamento (fala, quando veio no job; senao
    // "Pensando…"), subtitulo, 5 esqueletos de poster e a pilula Cancelar.
    const char *titPen = (S.resp.fala[0]) ? S.resp.fala : i18n(FT_SENSE_OV_PENSANDO);
    TxtLinha tp = txt_linha_corta_bruta(TXT_PAPEL_TITLE, titPen, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, SUI_CONT_W);
    txt_desenhar_alpha(tp, SUI_X + SUI_PAD_X, SUI_CONT_Y - 18.0f, a);
    if (S.resp.nBlocos > 0 && S.resp.blocos[0].corpo[0]) {
      TxtLinha ts = txt_linha_corta_bruta(TXT_PAPEL_BODY, S.resp.blocos[0].corpo,
                                          GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, SUI_CONT_W);
      txt_desenhar_alpha(ts, SUI_X + SUI_PAD_X, SUI_CONT_Y + 38.0f, a);
    }
    {
      // esqueletos: 5 posters de vidro vazio em tons alternados
      float pw = 200.0f, ph = 300.0f, pgap = 32.0f;
      /* nX81D: degrade azul #25344A -> #172032, raio 16 */
      float skelY = SUI_CONT_Y + 89.0f;
      float pos[2] = { 0.0f, 1.0f };
      unsigned al = (unsigned)(255.0f * a);
      unsigned cor[2] = { 0x25344A00u | al, 0x17203200u | al };
      for (int sk = 0; sk < 5; sk++) {
        GfxRect sr2 = { SUI_X + SUI_PAD_X + (float)sk * (pw + pgap), skelY, pw, ph };
        gfx_degrade(sr2, 16.0f, 1, 2, pos, cor);
      }
    }
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      if (t->tipo != TARG_CANCELAR) continue;
      float f = S.animTarg[i];
      desenharPilhaVidro(t->r, NULL, 0, f, a, 0, 0);
      marcaSense((GfxRect){ t->r.x + 14.0f, t->r.y + (t->r.h - 30.0f) * 0.5f, 30.0f, 30.0f }, a);
      /* nX81D: pilula clara no foco = tinta escura #101827 */
      float fo = f > 1.0f ? 1.0f : (f < 0.0f ? 0.0f : f);
      int tci = 0xF3 + (int)((0x10 - 0xF3) * fo);
      TxtLinha tc = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, t->frase, tci, 0xF2 + (int)((0x18 - 0xF2) * fo), 0xEF + (int)((0x27 - 0xEF) * fo), 255, t->r.w - 78.0f);
      txt_desenhar_alpha(tc, t->r.x + 62.0f, t->r.y + (t->r.h - tc.h) * 0.5f, a);
      registrarAlvoRecorte(i, t->r);
    }
  } else if (cenaSaude()) {
    desenharCenaSaude(a);
  } else if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
    { float cw = capaLargura();
      if (cw > 0.0f) {
        const SenseTitulo *st = &S.resp.blocos[0].titulos[0];
        GfxRect cr = { SUI_X + SUI_PAD_BASE, SUI_CONT_Y - 9.0f + (acaoDesloc(&S.resp.blocos[0]) < 0.0f ? -14.0f : 0.0f), cw, cw * 1.5f };   /* WKvNe: capa em y138 */
        GLuint tex = tex_obter_larg(st->poster, cr.w);
        if (tex) gfx_rect(cr, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, normR(10.0f, cr.h), 1.0f, 1, 1, a);
        else gfx_cor(cr, normR(10.0f, cr.h), GFX_TOK_RGB(NV_C_HOME21_C_1B223A), a);
      } }
    desenharTituloCena(tituloCena(), a);
    desenharPaginaAoLadoTitulo(a);

    float curY = conteudoInicioY() - S.scrollY;
    for (int b = 0; b < S.resp.nBlocos; b++) {
      const SenseBloco *bl = &S.resp.blocos[b];
      float ch = alturaBlocoNovo(bl);

      if (bl->tipo == SENSE_B_TEXTO) {
        /* ECIpi: corpo 18-21 px em ate ~800 de largura, 29 entre linhas, 30 abaixo do titulo */
        float tw = SUI_CONT_W < 800.0f ? SUI_CONT_W : 800.0f;
        txt_bloco_bruto(TXT_PAPEL_BODY, bl->corpo, 0xD8, 0xD7, 0xD7,
                        SUI_X + SUI_PAD_X, curY + 30.0f, tw, 29.0f, a, 5);
        if (cenaJanela())   /* B4nOkh: o relogio de 164 a direita */
          desenharRelogioJanela((GfxRect){ SUI_X + SUI_W - SUI_PAD_BASE - 164.0f, SUI_CONT_Y - 22.0f, 164.0f, 164.0f }, 0, a);
      } else if (bl->tipo == SENSE_B_FICHA) {
        txt_bloco_bruto(TXT_PAPEL_BODY, bl->corpo, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                        SUI_X + SUI_PAD_X, curY + 6.0f, SUI_CONT_W - 40.0f, 28.0f, a, 3);
        float fy = curY + 46.0f + (bl->corpo[0] ? 66.0f : 0.0f);
        float cellW = (SUI_CONT_W - 60.0f) * 0.5f;
        for (int f = 0; f < bl->nFatos; f++) {
          int col = f % 2;
          int row = f / 2;
          GfxRect cell = { SUI_X + SUI_PAD_X + (float)col * (cellW + 20.0f), fy + (float)row * 52.0f, cellW, 46.0f };
          corTok(cell, normR((float)NV_R_COMPACT, cell.h), tokInfoBg(), mulSup(2.2f) * a);
          TxtLinha fk = txt_linha_corta_bruta(TXT_PAPEL_MIN, bl->fatos[f][0], GFX_TOK_BYTES(NV_C_GLASS_MUT), 255, cell.w - 24.0f);
          TxtLinha fv = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bl->fatos[f][1], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cell.w - 24.0f);
          txt_desenhar_alpha(fk, cell.x + 12.0f, cell.y + 4.0f, a);
          txt_desenhar_alpha(fv, cell.x + 12.0f, cell.y + 21.0f, a);
        }
      } else if (bl->tipo == SENSE_B_TITULOS) {
        // HIAFt: a legenda do bloco ("I counted 1 h 50 free ...") sai entre
        // o titulo da cena e a grade de posters.
        if (bl->corpo[0]) {
          /* F-27/F-28: as respostas e o vazio do guiado em 22/500 */
          TxtLinha tsb = txt_linha_corta_bruta(cenaGuiadaResultado() && guiadaPoucos() ? TXT_HERO_META : TXT_PAPEL_BODY, bl->corpo,
                                               GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, SUI_CONT_W - 40.0f);
          txt_desenhar_alpha(tsb, SUI_X + SUI_PAD_X, curY + 22.0f + (cenaGuiadaResultado() ? 20.0f : 0.0f), a);
        }
        for (int i = 0; i < S.nTargs; i++) {
          const SuiTarg *t = &S.targs[i];
          if (t->tipo != TARG_TITULO || (t->idx >> 4) != b) continue;
          int ti = t->idx & 0xF;
          if (ti < bl->nTitulos) {
            posterGradeDuas = sofaSessaoCena() || cenaGuiadaResultado();   /* W9f8qA/SfyXN: legenda em 2 linhas */
            desenharPosterGrade(&bl->titulos[ti], t->r, S.animTarg[i], a);
            posterGradeDuas = 0;
            if (cenaJanela()) {   /* HIAFt: barra de 4 com duracao / janela */
              int mins = minutosDe(&bl->titulos[ti]), jan = senseacao_janela_segundos() / 60;
              if (mins > 0 && jan > 0) {
                GfxRect tr = { t->r.x, t->r.y + t->r.h - 6.0f, t->r.w, 4.0f };
                float fr = (float)mins / (float)jan;
                gfx_cor(tr, .5f, GFX_TOK_RGB(NV_C_HOME21_C_3A4056), a);
                if (fr > 1.0f) fr = 1.0f;
                { float pos[2] = { 0, 1 }; unsigned al = (unsigned)(255.0f * a);
                  unsigned cor[2] = { 0x54F5FF00u | al, 0xB79AFF00u | al };
                  gfx_degrade((GfxRect){ tr.x, tr.y, tr.w * fr, 4.0f }, 2.0f, 1, 2, pos, cor); }
              }
            }
          }
          registrarAlvoRecorte(i, t->r);
        }
        if (cenaJanela())
          { /* HIAFt: o relogio encosta no ultimo poster, centrado nele */
            float dx = 0.0f, dy = curY + 44.0f, ph = 196.0f;
            for (int i = 0; i < S.nTargs; i++) {
              const SuiTarg *t = &S.targs[i];
              if (t->tipo != TARG_TITULO || (t->idx >> 4) != b) continue;
              if (t->r.x + t->r.w > dx) { dx = t->r.x + t->r.w; dy = t->r.y; ph = t->r.w * 1.5f; }
            }
            if (dx <= 0.0f) dx = SUI_X + SUI_W - SUI_PAD_BASE - 228.0f;
            desenharRelogioJanela((GfxRect){ dx + 32.0f, dy + ph * 0.5f - 98.0f, 196.0f, 196.0f }, 1, a); }
      } else if (bl->tipo == SENSE_B_COMPARAR) {
        int cols = bl->nTitulos > 3 ? 3 : bl->nTitulos;
        for (int i = 0; i < S.nTargs; i++) {
          const SuiTarg *t = &S.targs[i];
          if (t->tipo != TARG_TITULO || (t->idx >> 4) != b) continue;
          int c = t->idx & 0xF;
          if (c >= cols) continue;
          const SenseTitulo *st = &bl->titulos[c];
          float f = S.animTarg[i];
          /* UWCYc/nS9qV: coluna em degrade escuro #222B3C->#161A25; a focada
           * acende para o azul #2E4264->#24314B. Aro so com Contorno do vidro. */
          float rp = 24.0f;
          { float pos[2] = { 0.0f, 1.0f };
            unsigned al = (unsigned)(255.0f * a), alf = (unsigned)(255.0f * a * (f > 1.0f ? 1.0f : f));
            unsigned c0[2] = { 0x222B3C00u | al, 0x161A2500u | al };
            unsigned c1[2] = { 0x2E426400u | alf, 0x24314B00u | alf };
            gfx_degrade(t->r, rp, 1, 2, pos, c0);
            if (f > 0.01f) gfx_degrade(t->r, rp, 1, 2, pos, c1); }
          if (f > 0.05f && ajustes_vidro_contorno()) gfx_anel_fora(t->r, rp, 3.0f, 2.0f, 1, 1, 1, 0.92f * f * a);
          if (cols >= 3) {
            GfxRect pr = { t->r.x + 24.0f, t->r.y + 24.0f, 96.0f, 144.0f };
            GLuint tex = st->poster[0] ? texturaPosterSense(st, pr.w) : 0;
            if (tex) gfx_rect(pr, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, normR(16.0f, pr.h), 1.0f, 1, 1, a);
            else gfx_cor(pr, normR(16.0f, pr.h), GFX_TOK_RGB(NV_C_SOLID_INFO), 0.9f * a);
            float txCol = t->r.x + 136.0f;
            TxtLinha ct = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, t->r.x + t->r.w - 24.0f - txCol);
            txt_desenhar_alpha(ct, txCol, t->r.y + 36.0f - ct.h * 0.5f, a);
            char metaBuf[64];
            { int mins = minutosDe(st);
              if (mins > 0) snprintf(metaBuf, sizeof metaBuf, "%s%s%d min", st->ano, st->ano[0] ? " · " : "", mins);
              else snprintf(metaBuf, sizeof metaBuf, "%s%s%s", st->ano, (st->ano[0] && st->nota[0]) ? " · " : "", st->nota); }
            if (metaBuf[0]) {
              TxtLinha cm = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, metaBuf, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, t->r.x + t->r.w - 24.0f - txCol);
              txt_desenhar_alpha(cm, txCol, t->r.y + 66.0f - cm.h * 0.5f, a);
            }
            /* fatos rotulo/valor: rotulo 110 em fg-88, valor a +122; a nota em
             * #8FC4FF forte. Linhas de 49 a partir de 198 do topo. */
            float fy = t->r.y + 198.0f;
            float colW = 122.0f;
            float vmax = t->r.w - colW - 48.0f;
            for (int ff = 0; ff < 4; ff++) {
              const char *k = NULL, *v = NULL;
              int fidx = ff * cols + c;
              if (fidx < bl->nFatos) { k = bl->fatos[fidx][0]; v = bl->fatos[fidx][1]; }
              if ((!k || !v || !v[0]) && ff == 0 && st->motivo[0]) { k = i18n("Por quê"); v = st->motivo; }
              if (!k || !v || !v[0]) continue;
              TxtLinha fk = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, k, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, colW - 12.0f);
              txt_desenhar_alpha(fk, t->r.x + 24.0f, fy - fk.h * 0.5f, a);
              if (ff == 0) {
                TxtLinha fv = txt_linha_corta_bruta(TXT_PAPEL_BODY_L_STRONG, v, 0x8F, 0xC4, 0xFF, 255, vmax);
                txt_desenhar_alpha(fv, t->r.x + 24.0f + colW, fy - fv.h * 0.5f, a);
                fy += 49.0f;
              } else if ((float)txt_largura(TXT_PAPEL_BODY_L, v) > vmax) {
                float bh = txt_bloco_bruto(TXT_PAPEL_BODY_L, v, 0xF3, 0xF2, 0xEF,
                                           t->r.x + 24.0f + colW, fy - 13.0f, vmax, 24.0f, a, 2);
                (void)bh;
                fy += 73.0f;
              } else {
                TxtLinha fv = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, v, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, vmax);
                txt_desenhar_alpha(fv, t->r.x + 24.0f + colW, fy - fv.h * 0.5f, a);
                fy += 49.0f;
              }
            }
            /* Abrir da coluna: 138x56 com play; clara quando a coluna tem foco */
            { GfxRect open = { t->r.x + 24.0f, t->r.y + t->r.h - 80.0f, 138.0f, 56.0f };
              desenharPilhaVidroIco(open, FT_SENSE_OV_ABRIR, 1, f, a, 0, 0, "aj_play"); }
          } else {
            /* Referencia da ilha: poster vertical grande a esquerda e os fatos
             * empilhados em rotulo/valor na coluna estreita a direita. */
            float posterH = t->r.h - 51.0f;
            float posterW = fminf(t->r.w * 0.457f, posterH * 0.664f);
            GfxRect pr = { t->r.x + 23.0f, t->r.y + 28.0f, posterW, posterH };
            GLuint tex = st->poster[0] ? texturaPosterSense(st, pr.w) : 0;
            if (tex) gfx_rect(pr, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, normR(18.0f, pr.h), 1.0f, 1, 1, a);
            else gfx_cor(pr, normR(18.0f, pr.h), GFX_TOK_RGB(NV_C_SOLID_INFO), 0.9f * a);

            float txCol = pr.x + pr.w + 28.0f;
            float txW = t->r.x + t->r.w - txCol - 20.0f;
            TxtLinha ct = txt_linha_corta_bruta(TXT_PAPEL_TITLE, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, txW);
            txt_desenhar_alpha(ct, txCol, t->r.y + 28.0f, a);
            char metaBuf[64];
            { int mins = minutosDe(st);
              if (mins > 0) snprintf(metaBuf, sizeof metaBuf, "%s%s%d min", st->ano, st->ano[0] ? " · " : "", mins);
              else snprintf(metaBuf, sizeof metaBuf, "%s%s%s", st->ano, (st->ano[0] && st->nota[0]) ? " · " : "", st->nota); }
            if (metaBuf[0]) {
              TxtLinha cm = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, metaBuf, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, txW);
              txt_desenhar_alpha(cm, txCol, t->r.y + 68.0f, a);
            }

            float openY = t->r.y + t->r.h - 80.0f;
            float ry = t->r.y + 106.0f;
            for (int ff = 0; ff < 4; ff++) {
              const char *k = NULL, *v = NULL;
              int fidx = ff * cols + c;
              if (fidx < bl->nFatos) { k = bl->fatos[fidx][0]; v = bl->fatos[fidx][1]; }
              if ((!k || !v || !v[0]) && ff == 0 && st->motivo[0]) { k = i18n("Por quê"); v = st->motivo; }
              if (!k || !v || !v[0]) continue;
              if (ry + 46.0f > openY - 8.0f) break;
              TxtLinha fk = txt_linha_corta_bruta(TXT_PAPEL_MIN, k, GFX_TOK_BYTES(NV_C_GLASS_FG_45), 255, txW);
              txt_desenhar_alpha(fk, txCol, ry, a);
              if (ff == 0) {
                TxtLinha fv = txt_linha_corta_bruta(TXT_PAPEL_BODY_L_STRONG, v, 0x8F, 0xC4, 0xFF, 255, txW);
                txt_desenhar_alpha(fv, txCol, ry + 20.0f, a);
              } else {
                TxtLinha fv = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, v, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, txW);
                txt_desenhar_alpha(fv, txCol, ry + 20.0f, a);
              }
              ry += 64.0f;
            }
            { GfxRect open = { txCol, openY, 138.0f, 56.0f };
              desenharPilhaVidroIco(open, FT_SENSE_OV_ABRIR, 1, f, a, 0, 0, "aj_play"); }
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
      if (t->tipo == TARG_TV_APLICAR || t->tipo == TARG_TV_DESFAZER) {
        desenharPilhaVidroIco(t->r, t->tipo == TARG_TV_APLICAR ? FT_SENSE_TV_APLICAR : FT_SENSE_TV_DESFAZER_TUDO,
                              1, f, a, 1, 0, t->tipo == TARG_TV_APLICAR ? "aj_check" : "aj_rotate-ccw");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_PAG_ANT) {
        int disp = (senseacao_pagina_atual() > 0);
        desenharPilhaVidroIco(t->r, FT_SENSE_PAG_ANTERIOR, 1, f, disp ? a : a * 0.45f, 0, 0, "aj_chevron-left");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_PAG_PROX) {
        int disp = (senseacao_pagina_atual() + 1 < senseacao_pagina_total());
        desenharPilhaVidroIco(t->r, FT_SENSE_PAG_SEGUINTE, 1, f, disp ? a : a * 0.45f, 0, 0, "aj_chevron-right");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_E5_CONCLUIR) {
        int cnt5 = senseacao_escolha5_contagem();
        int pronto5 = (cnt5 == 5);
        char finBuf[64];
        if (pronto5) snprintf(finBuf, sizeof finBuf, "%s", i18n("Concluir escolha"));
        else snprintf(finBuf, sizeof finBuf, i18n("Concluir · %d de 5"), cnt5);
        if (!pronto5 && f <= 0.05f) {
          desenharPilhaVidroIco(t->r, finBuf, 0, 0.0f, a * 0.45f, 0, 0, "aj_check");
        } else {
          desenharPilhaVidroIco(t->r, finBuf, 0, f, a, pronto5, 0, "aj_check");
        }
        {
          /* fE6E9/lPgMf: cinco segmentos (36 x 6, vao 8; completos, 88), um
             por ID marcado, lilas #A4BBFF; o resto #3A4056. */
          float bw = pronto5 ? 460.0f : 208.0f;
          float bx = SUI_X + SUI_PAD_X;
          float by = t->r.y + SUIP_PILL_H * 0.5f - 3.0f;
          float sw = (bw - 4.0f * 8.0f) / 5.0f;
          for (int sg = 0; sg < 5; sg++) {
            GfxRect seg = { bx + (float)sg * (sw + 8.0f), by, sw, 6.0f };
            if (sg < cnt5) gfx_cor(seg, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), a);
            else gfx_cor(seg, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_3A4056), a);
          }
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
          desenharPilhaVidroIco(t->r, FT_SENSE_SOFA_COMBINAR, 1, f, a, 1, 0, "aj_users");
        } else {
          char combBuf[80];
          int faltam = 2 - nSel;
          snprintf(combBuf, sizeof combBuf,
                   i18n(faltam == 1 ? "Combinar · marque mais %d" : "Combinar · marque %d"),
                   faltam);
          desenharPilhaVidroIco(t->r, combBuf, 0, f, a * 0.75f, 0, 0, "aj_users");
        }
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_SOFA_ENCERRAR) {
        desenharPilhaVidroIco(t->r, FT_SENSE_SOFA_ENCERRAR, 1, f, a, 0, 0, "aj_x");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_SORTEAR) {
        desenharPilhaVidroIco(t->r, FT_SENSE_MIX_SORTEAR_OUTRO, 1, f, a, 0, 0, "aj_shuffle");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_FIXAR) {
        desenharPilhaVidroIco(t->r, FT_SENSE_MIX_FIXAR_HOME, 1, f, a, 0, 0, "aj_pin");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_DESFAZER) {
        desenharPilhaVidroIco(t->r, FT_SENSE_OV_DESFAZER, 1, f, a, 0, 0, "aj_rotate-ccw");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_SUG_RESP) {
        /* UWCYc: "Abrir no Comparar" leva o icone de colunas, nao o anel */
        if (strstr(t->frase, "ompar")) desenharPilhaVidroIco(t->r, t->frase, 0, f, a, 0, 0, "aj_columns-2");
        /* lsUsf/Fc5Pp: "Me ajuda a escolher de novo" sem icone */
        else if (cenaGuiadaResultado() && guiadaPoucos()) desenharPilhaVidroIco(t->r, t->frase, 0, f, a, 0, 0, NULL);
        else desenharPilhaVidro(t->r, t->frase, 0, f, a, 0, 1);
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
    if (senseacao_mix_ativo() && S.resp.nBlocos > 0) {
      const SenseBloco *bs = &S.resp.blocos[0];
      int statusProprio = bs->corpo[0] && strcmp(bs->corpo, i18n(FT_SENSE_TV_PROPOSTA)) != 0 &&
                          strcmp(bs->corpo, i18n(FT_SENSE_MIX_SEM_CANDIDATOS)) != 0;
      if (statusProprio) {
        float sy = 0.0f;
        for (int i = 0; i < S.nTargs; i++)
          if (S.targs[i].tipo == TARG_PAG_ANT || S.targs[i].tipo == TARG_PAG_PROX ||
              S.targs[i].tipo == TARG_MIX_SORTEAR || S.targs[i].tipo == TARG_MIX_FIXAR ||
              S.targs[i].tipo == TARG_MIX_DESFAZER || S.targs[i].tipo == TARG_E5_CONCLUIR ||
              S.targs[i].tipo == TARG_TV_APLICAR || S.targs[i].tipo == TARG_TV_DESFAZER) {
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
  S.ultimoPedido[0] = 0;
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
void senseui_shot_inicial(const char *inicial) {
  copiarTxtUi(S.shotInicialFixa, sizeof S.shotInicialFixa, inicial);
}
const char *senseui_shot_titulo_cena(void) { return tituloCena(); }
const char *senseui_shot_rotulo_focado(void) {
  return (S.nTargs > 0 && S.foco >= 0 && S.foco < S.nTargs) ? S.targs[S.foco].frase : "";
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
int senseui_shot_dot_draw_calls(void) { return S.dotDrawCalls; }
int senseui_shot_mini_alocado(void) { return (lavagem.tex != 0) ? 1 : 0; }
unsigned senseui_shot_diag_no_tok(int n) {
  for (int b = 0; b < S.resp.nBlocos; b++) {
    if (S.resp.blocos[b].tipo == SENSE_B_DIAG)
      return diagCorNo(&S.resp.blocos[b], n, NULL);
  }
  return 0u;
}
int senseui_shot_targ_row(int tipo, int idx) {
  for (int i = 0; i < S.nTargs; i++) {
    if ((int)S.targs[i].tipo == tipo && (idx < 0 || S.targs[i].idx == idx))
      return S.targs[i].row;
  }
  return -1;
}
int senseui_shot_primaria_estilo(void) { return (int)TXT_PAPEL_BODY_L_STRONG; }
void senseui_shot_sync_targets(void) { construirTargets(0.0f); }
int senseui_shot_targ_bloco(int tipo, int idx) {
  for (int i = 0; i < S.nTargs; i++) {
    if ((int)S.targs[i].tipo == tipo && (idx < 0 || S.targs[i].idx == idx))
      return S.targs[i].bloco;
  }
  return -2;
}
int senseui_shot_sofa_pills_visiveis(void) {
  if (S.est != SENSE_EST_PRONTO || S.resp.nBlocos <= 0) return 0;
  const SenseBloco *bl0 = &S.resp.blocos[0];
  int vis = 0;
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->bloco != 0 || t->r.w <= 0.0f || t->r.h <= 0.0f) continue;
    if (t->tipo == TARG_ACAO_NAV) {
      vis++;
    } else if (t->tipo == TARG_ACAO_SEC && t->idx >= 0 && t->idx < bl0->nFatos &&
               !strncmp(bl0->fatos[t->idx][0], "pill:", 5)) {
      vis++;
    }
  }
  return vis;
}
int senseui_shot_wash_modo(void) { return senseWashEstado(); }
int senseui_shot_targ_rect(int tipo, int idx, float *x, float *y, float *w, float *h) {
  for (int i = 0; i < S.nTargs; i++) {
    if ((int)S.targs[i].tipo == tipo && (idx < 0 || S.targs[i].idx == idx)) {
      if (x) *x = S.targs[i].r.x;
      if (y) *y = S.targs[i].r.y;
      if (w) *w = S.targs[i].r.w;
      if (h) *h = S.targs[i].r.h;
      return 1;
    }
  }
  return 0;
}
#endif

void senseui_frase_atual(char *dst, size_t cap) {
  verificarTrocaPerfilSessao(1);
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
