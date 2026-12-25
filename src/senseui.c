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
#include "sense_movimento.h"
#include "idioma.h"
#include "layout.h"
#include "relogiocap.h"
#include "nv_tokens.h"
#include "perfis.h"
#include "perfisessao.h"
#include "ponteiro.h"
#include "sistexto.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"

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
#include "senseluz.h"
#include "sensesaude.h"
extern __attribute__((weak)) GLuint avatar_store_textura(int indice);
extern __attribute__((weak)) void menu_avatar_d21(float x, float y, float size, float alpha);
extern unsigned sensesaude_prazo_ref_ms(void) __attribute__((weak));
extern __attribute__((weak)) int senseacao_saude_linhas(SenseSaudeLinha *out, int max);
extern __attribute__((weak)) void senseacao_saude_atualizar(void);
extern __attribute__((weak)) int rede_saude_offline(void);
extern __attribute__((weak)) unsigned rede_saude_seq(void);
extern __attribute__((weak)) int farolacao_rede_hdr_desligado_ativo(void);
extern __attribute__((weak)) int player_aberto(void);
extern __attribute__((weak)) int player_ultimo_titulo(CatItem *out, int *temporada, int *episodio);
extern __attribute__((weak)) int ilhasalvar_perguntar(const CatItem *ci, int entrar);
extern __attribute__((weak)) void ilhasalvar_executar(const CatItem *ci, int entrar);

// O Sense aberto do Painel de Pausa (sensepausaui.h). Fracos: os testes montam
// senseui.c sem o player, o diagnostico nem os avisos.
#pragma weak pausao_segurar_ambiente
#pragma weak ajustes_foco_acento
#pragma weak gfx_foco_placa
#pragma weak sensepausa_ler
#pragma weak sensepausa_trocar
#pragma weak sensepausa_tocando
#pragma weak diagnostico_objetivo
#pragma weak diagnostico_definir_objetivo
#pragma weak diagnostico_vazao_pausa_iniciar
#pragma weak diagnostico_vazao_pausa_ler
#pragma weak diagnostico_vazao_pausa_encerrar
#pragma weak avisos_enviar_registro_atual
#pragma weak avisos_envio_info
#pragma weak resolverregra_codigo_exibir
#pragma weak gfx_modal_blur_obter
#pragma weak gfx_modal_blur_w
#pragma weak gfx_modal_blur_h
#include "avisos.h"
#include "diagnostico.h"
#include "resolverregra.h"
#include "pausao.h"
#include "sensepausa.h"
enum { SP_NADA = 0, SP_RESUMO, SP_OBJETIVO, SP_VELOC, SP_RELAT };

static float barraRecuo(void);
#define SUI_W          larguraSense()
#define SUI_H_MAX       980.0f
#define SUI_X          (1872.0f - SUI_W)
#define SUI_Y            31.0f
#define SUI_PAD_BASE   padBaseSense()
// SENSE.md 7/8: respostas sobre UMA obra reservam a coluna da capa a esquerda
// (Retomar 144, Abrir 134, Indisponivel 160, Feito 112, Texto 172; vao 28).
#define SUI_PAD_X      (SUI_PAD_BASE + capaColuna())
#define SUI_CONT_W     (SUI_W - SUI_PAD_BASE * 2.0f - capaColuna())
#define SUI_BAR_PILL_Y (SUI_Y + 16.0f)
#define SUI_BAR_H        48.0f
#define SUI_BAR_DIR (REL_PAD + REL_COLA + REL_VAGA + 66.0f)   /* do fim do campo a borda do palco: ajustes, hora e rosto */
#define SUI_PAD_BOT      28.0f
#define SUI_HERO_Y     (SUI_Y + 102.0f)
#define SUI_VIEW_Y     (SUI_Y + 82.0f)
#define SUI_VIEW_H     (SUI_H_MAX - 82.0f - 6.0f)
#define SUI_TARG_MAX    32
#define SUIP_POST_W    200.0f
#define SUIP_POST_GAP   32.0f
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
  OVERLAY_DESFEITO
} SuiOverlay;

typedef struct {
  int           aberta;
  int           pausa;            // SP_*: a cena do Painel de Pausa no palco
  int           daPausa;          // aberto da pausa: Voltar da resposta cai nela
  SuiOverlay    overlay;
  uint64_t      overlayGen;
  float         overlayCorpoY;
  char          overlayDescricao[640];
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
  int           pedTocar;       /* PED_RETOMAR / PED_INICIO junto do titulo */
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
  float         scrollAlvo, scrollV;
  float         inputW;
  float         stageH;
  float         palcoW, palcoH, palcoVW, palcoVH;   /* palco na tela: segue a cena por mola */
  float         veu;                              /* veu atual (0..1) */
  float         cenaT;                            /* 0..1 entrada do conteudo novo */
  uint32_t      cenaId;
  float         conteudoFim;
  GfxRect       pagLabelRect;
  int           temPagLabel;
  float         animTarg[SUI_TARG_MAX];           /* a luz do foco, 0..1 */
  float         alvoForma[SUI_TARG_MAX], alvoVel[SUI_TARG_MAX];   /* o tamanho: passa de 1 na chegada */
  float         alvoLado, alvoLadoV;              /* px, a pilula em foco chega do lado da seta */
  int           focoAntes;
  unsigned      focoDesde, alvoToque;             /* quadro em que o foco chegou; o OK que o apertou */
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
// TROCA DE CENA: o estado como foi desenhado no quadro anterior e o da cena que
// esta saindo. Sem ele a resposta nova apagava a velha em um quadro.
static SenseUi cenaAntes, cenaVelha;
static int     cenaAntesPs[2], cenaVelhaPs[2], cenaSemAlvos;
/* Reduzido: o palco nao anda. Mudou de tamanho, o velho apaga por baixo do novo. */
static float   palcoTroca = 1.0f;
static GfxRect palcoDe;
static int     palcoComCena;             /* mudou junto com a cena: a barra velha e a de cenaVelha */
static float   cenaSaiA;                 /* alfa da cena que sai; 0 = nenhuma */
static float   cenaSegura;               /* s restantes com a pergunta anterior no ar enquanto a proxima nao chega */
#define SUI_FOCO_K     ((float)NV_MOTION_FOCUS_K)
// A seta alem da ponta: o conteudo do palco cede e volta (a fileira de pilulas, so ela).
static AnimBorda bordaX, bordaY;
#define CENA_SAI_MS    80.0f
#define CENA_ENTRA_MS  160.0f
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
static int diagChartBarras(const SenseBloco *bl, int vals[30], int pauses[30]);
static int strContemCI(const char *hay, const char *needle);
// O7-04..06 (V0kx8c/padeP/wQKcx): faixa de cima = medidor + grafico (com
// amostras), quadro de estado (sem sessao) ou so a linha de apoio (falha
// recuperavel); depois os 3 cartoes de etapa e as acoes numa fileira.
static int diagTemPilula(const SenseBloco *bl) {
  for (int k = 0; bl && k < bl->nFatos; k++) if (!strncmp(bl->fatos[k][0], "pill:", 5)) return 1;
  return 0;
}
static int cenaTempo(void);
static int cenaGuiada(void);
static int cenaPergunta(void);
static int cenaGuiadaResultado(void);
enum { PALCO_RESPOSTA = 0, PALCO_PACOTE, PALCO_GUIA, PALCO_SAUDE };
static int palcoTipo(void);
static float palcoRaio(void);
static int perguntaGuiada(const SenseBloco *bl);
static int perguntaNovidade(const SenseBloco *bl);
static void dialLarguras(float w[3]);
static int cenaJanela(void);
static int minutosDe(const SenseTitulo *st);
static int tintaMix(int de, int para, float f);
static void desenharPassosGuia(const SenseBloco *bl, float cx, float yc, float a);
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
  if (cenaSaude() || S.overlay) return 0.0f;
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
static void psConstruir(void);
static void psAcionar(const SuiTarg *t);
static int psEvento(const SDL_Event *e);
static void psPasso(float dt, Uint32 agora);
static uint32_t psCenaId(void);
static void psEstados(int *veloc, int *relatorio);
static void psPorEstados(int veloc, int relatorio);
static void psDesenhar(float a);
static const char *psCampo(void);
static void psAbrir(void);
static void psFundo(GfxRect tela, float a);
static void psIr(int cena);
/* Margem interna medida nas refs do pacote: 56 na maioria das cenas; a acao
 * heroi (SENSE.md 8: "margens internas de 32"), a Escolha 5 e a guiada
 * ficam com a margem propria. */
static float padBaseSense(void) {
  float w = larguraSense();
  if (S.pausa) return 32.0f;
  if (S.overlay) return 56.0f;
  if (S.est == SENSE_EST_PRONTO && senseacao_escolha5_ativo()) return 32.0f;
  if (cenaSaude()) return 64.0f;   /* yBL1F: colunas em x+64 e x+776 */
  if (cenaGuiadaResultado() && S.resp.blocos[0].nTitulos > 2) return 64.0f;   /* SfyXN */
  if (S.est == SENSE_EST_PRONTO && (cenaTempo() || cenaGuiada())) return w < 1480.0f ? 32.0f : 64.0f;
  if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos >= 1) {
    const SenseBloco *b = S.resp.blocos;
    int v[30], pz[30];
    if (b->tipo == SENSE_B_DIAG && diagChartBarras(b, v, pz) > 0) return 48.0f;   /* padeP */
    if (b->tipo == SENSE_B_ACAO && (acaoEHero(b) || b->acaoBloqueada) && !b->acaoExecutada) return 32.0f;
  }
  if (S.est == SENSE_EST_LIVRE && !S.ouvindo) return 48.0f;   /* rfEqe */
  if (S.est == SENSE_EST_LIVRE) return w < 1480.0f ? 32.0f : 64.0f;
  return 56.0f;
}
static int acaoTemPartSessao(const SenseBloco *bl);
static int sofaSessaoCena(void);
static float larguraSense(void) {
  if (S.pausa) return 1480;   /* D5g54z */
  if (S.overlay) return 1120.0f;
  // O3-04..06 (QktOE): Escolha 5 em painel de 688 a direita, grade 3x2.
  if (S.est == SENSE_EST_PRONTO && senseacao_escolha5_ativo()) return 688;
  if (cenaSaude()) return 1480;   /* yBL1F: palco 1480 */
  if (S.est == SENSE_EST_PENSANDO) return 1256;   /* a largura da grade PHXXT */
  if (S.est == SENSE_EST_PRONTO && (cenaTempo() || cenaGuiada())) return 1200;   /* O7 · F-24..F-26: 1200 */
  // X3 (refs do pacote): o painel tem a largura do conteudo, ancorado em 1872.
  if (S.est == SENSE_EST_LIVRE && !S.ouvindo) return 1200;          /* O7-07 rfEqe: (672, 31) x 1200 */
  if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos >= 1) {
    const SenseBloco *b = S.resp.blocos;
    if (b->tipo == SENSE_B_TITULOS && cenaJanela()) return 1300;   /* HIAFt */
    /* F-27 (lsUsf): ate dois resultados guiados em 730; F-28 vazio em 1200 */
    /* SfyXN: quatro cartazes de 230 em 1120; o quinto alarga o palco */
    if (b->tipo == SENSE_B_TITULOS && cenaGuiadaResultado())
      return b->nTitulos <= 0 ? 1200 : b->nTitulos <= 2 ? 730 : b->nTitulos <= 4 ? 1120 : 1374;
    if (b->tipo == SENSE_B_TITULOS) return (b->nTitulos == 4 || cenaPergunta()) ? 1120 : 1256;   /* PHXXT */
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
      return senseacao_sofa_slot_n() > 5 ? 1480 : 944;            /* O4-01 / 02 */
    }
    if (b->tipo == SENSE_B_MIX) return 1480;   /* Ltnmh, xL4PF: a largura nao muda ao paginar */
    if (b->tipo == SENSE_B_TEXTO && cenaJanela()) return 1180;   /* B4nOkh */
    if (b->tipo == SENSE_B_TEXTO || b->tipo == SENSE_B_FICHA)
      return S.resp.nSugestoes > 0 && !b->nTitulos ? 1160 : 1120; /* O1-07 / O2-01 */
  }
  return 1480;
}

// Qual das quatro superficies do palco a cena usa (ver desenharPalco).
static int palcoTipo(void) {
  const SenseBloco *b = S.resp.blocos;
  if (S.pausa) return PALCO_GUIA;
  if (S.overlay) return PALCO_PACOTE;   /* erro, lista a confirmar e lista desfeita */
  if (cenaSaude()) return PALCO_SAUDE;
  if (S.est == SENSE_EST_LIVRE) return PALCO_GUIA;
  if (S.est != SENSE_EST_PRONTO || S.resp.nBlocos < 1) return PALCO_RESPOSTA;
  if (cenaGuiadaResultado() || b->tipo == SENSE_B_PERGUNTA || b->tipo == SENSE_B_DIAG) return PALCO_GUIA;
  if (b->tipo == SENSE_B_SOFA || b->tipo == SENSE_B_TV || b->tipo == SENSE_B_MIX) return PALCO_PACOTE;
  if (b->tipo == SENSE_B_ACAO && b->acaoTipo == SENSE_AC_SOFA) return PALCO_PACOTE;
  if (cenaJanela()) return PALCO_PACOTE;
  return PALCO_RESPOSTA;
}
static float palcoRaio(void) { return palcoTipo() == PALCO_SAUDE ? 34.0f : 36.0f; }
// Onde o campo do pedido comeca: na coluna do conteudo de cada cena.
static float barraRecuo(void) {
  if (S.pausa) return 32.0f;
  if (S.est == SENSE_EST_LIVRE && !S.overlay) return 46.0f;                        /* rfEqe */
  if (S.est == SENSE_EST_PRONTO && !S.overlay && (cenaTempo() || cenaGuiada())) return 56.0f;   /* Ywqy5 */
  return SUI_PAD_BASE;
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
static const char *const O77_ICO[4] = { "aj_list-plus", "aj_bell", "aj_panels-top-left", "aj_captions" };

static const char *const MIX_CHIP_ROTS[SENSE_MIX_N] = {
  "Comédia",
  "Anos 90",
  "Séries"
};

static float normR(float px, float h) {
  float v = h > 1.0f ? (px / h) : 0.1f;
  return v > 0.5f ? 0.5f : (v < 0.0f ? 0.0f : v);
}

// Preenchimento com token RGBA (os vidros NV_C_GLASS_* carregam alfa no byte
// baixo; usar o alpha embutido evita o "branco lavado" de um alfa arbitrario).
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

#define SUIP_POST_H    300.0f
#define SUI_MIX_POST_H 285.0f   /* Ltnmh: 190 x 285, passo 214 */
/* SfyXN: o resultado das perguntas guiadas mostra cartazes maiores (230x345,
 * passo 254) sob a manchete de 44. */
static int cenaGuiadaResultado(void) {
  return S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0 && S.resp.blocos[0].tipo == SENSE_B_TITULOS &&
         !strcmp(S.resp.intencao, "escolha_guiada");
}
static int guiadaPoucos(void) { return S.resp.nBlocos > 0 && S.resp.blocos[0].nTitulos <= 2; }
#define SUIP_PW  (cenaGuiadaResultado() ? (guiadaPoucos() ? 212.0f : 230.0f) : SUIP_POST_W)
#define SUIP_PH  (cenaGuiadaResultado() ? (guiadaPoucos() ? 318.0f : 345.0f) : SUIP_POST_H)
#define SUIP_PG  (cenaGuiadaResultado() ? 24.0f : SUIP_POST_GAP)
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

// ------------------------------------------------------------ geometria -----
// Cada cena e medida a partir do ALTO DO PALCO (y 31), como nas pranchas. Um
// bloco tem `topo` (onde o conteudo dele comeca, sob a manchete) e `fim` (onde
// nasce a proxima fileira de pilulas). O primeiro bloco usa os numeros da
// prancha direto; os seguintes sao deslocados para o topo deles cair no fim do
// anterior.
#define SUI_LH_CORPO 29.0f
#define SUI_LH_ACAO  27.0f
// A quebra e medida uma vez por texto (a chave e o conteudo, a largura e o
// estilo): o layout e refeito por quadro e nao pode medir de novo.
static int linhasDe(TxtEstilo est, const char *s, float larg, float leading, int maxL) {
  static struct { uint32_t h; int est, larg, max, n; } memo[8];
  static int vez;
  uint32_t h = 2166136261u;
  if (!s || !s[0]) return 0;
  for (const char *p = s; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
  for (int i = 0; i < 8; i++)
    if (memo[i].n && memo[i].h == h && memo[i].est == (int)est && memo[i].larg == (int)larg && memo[i].max == maxL) return memo[i].n;
  { float alt = txt_bloco_corta_bruto(est, s, 255, 255, 255, 0.0f, -9999.0f, larg, leading, 0.0f, maxL);
    int n = (int)(alt / leading + 0.5f), k = vez++ & 7;
    if (n < 1) n = 1;
    if (alt > 0.0f) { memo[k].h = h; memo[k].est = (int)est; memo[k].larg = (int)larg; memo[k].max = maxL; memo[k].n = n; }
    return n; }
}
static float larguraCorpo(void) { return SUI_CONT_W < 776.0f ? SUI_CONT_W : 776.0f; }   /* ECIpi: a fonte do app e 2 % mais estreita */
static int linhasTexto(const SenseBloco *bl) {
  return linhasDe(TXT_PAPEL_BODY, bl->corpo, larguraCorpo(), SUI_LH_CORPO, 5);
}
static int acaoTemPartSessao(const SenseBloco *bl);
static int linhasAcao(const SenseBloco *bl) {
  return linhasDe(TXT_PAPEL_BODY, bl->acaoResumo, SUI_CONT_W, SUI_LH_ACAO, 2);
}
// Hero sem progresso: a primeira linha e a meta; o resto vem na segunda.
static float acaoPilulasY(const SenseBloco *bl) {
  int n;
  if (acaoTemProgresso(bl)) return 266.0f;                 /* WKvNe */
  n = linhasAcao(bl) + (acaoEHero(bl) && bl->corpo[0] ? 1 : 0);
  if (n < 1) n = 1;
  if (acaoEHero(bl)) return 196.0f + (float)(n - 1) * SUI_LH_ACAO + 36.0f;       /* tNHPB */
  if (bl->acaoBloqueada && !bl->acaoExecutada) return 213.0f + (float)(n - 1) * SUI_LH_ACAO + 36.0f;   /* z0ztCB */
  if (palcoTipo() == PALCO_PACOTE) return 202.0f + (float)(n - 1) * SUI_LH_ACAO + 38.0f;   /* G6MdXo */
  return 187.0f + (float)(n - 1) * SUI_LH_ACAO + 38.0f;
}
static int tvTemStatusCorpo(const SenseBloco *bl) {
  return bl && bl->corpo[0] && strcmp(bl->corpo, i18n(FT_SENSE_TV_PROPOSTA)) != 0;
}
// O que aconteceu com o pacote, lido da mensagem curta do motor.
enum { TV_ST_NADA = 0, TV_ST_APLICADO, TV_ST_CONFLITO, TV_ST_FALHA, TV_ST_DESFEITO, TV_ST_OUTRO };
static int tvStatus(const SenseBloco *bl) {
  if (!bl || bl->tipo != SENSE_B_TV) return TV_ST_NADA;
  if (S.resp.undoDesfeito || !strcmp(bl->corpo, i18n(FT_SENSE_OV_DESFEITO))) return TV_ST_DESFEITO;
  if (!tvTemStatusCorpo(bl)) return TV_ST_NADA;
  if (strstr(bl->corpo, i18n(FT_SENSE_TV_CONFLITO))) return TV_ST_CONFLITO;
  if (strstr(bl->corpo, i18n(FT_SENSE_FALHA_GRAVAR))) return TV_ST_FALHA;
  if (!strcmp(bl->corpo, i18n(FT_SENSE_OV_CONCLUIDO))) return TV_ST_APLICADO;
  return TV_ST_OUTRO;
}
// ULSpU/lNeHX/TX63f/z2rMRb: a frase inteira sob o cartao.
static void tvStatusFrase(const SenseBloco *bl, char *dst, size_t cap) {
  int st = tvStatus(bl), n = senseacao_tv_proposta_n();
  const char *k = NULL;
  if (st == TV_ST_CONFLITO && senseacao_tv_aplicado())
    k = n == 1 ? "O ajuste mudou em outro lugar. Mantivemos sua escolha mais recente."
               : "Os ajustes mudaram em outro lugar. Mantivemos suas escolhas mais recentes.";
  else if (st == TV_ST_FALHA && senseacao_tv_aplicado()) {
    if (n != 1 && n != 2) { snprintf(dst, cap, i18n("Não foi possível desfazer. Os %d ajustes continuam ativos."), n); return; }
    k = n == 1 ? "Não foi possível desfazer. O ajuste continua ativo."
               : "Não foi possível desfazer. Os dois ajustes continuam ativos.";
  } else if (st == TV_ST_APLICADO) {
    if (n != 1 && n != 2) { snprintf(dst, cap, i18n("Os %d ajustes foram aplicados"), n); return; }
    k = n == 1 ? "O ajuste foi aplicado" : "Os dois ajustes foram aplicados";
  } else if (st == TV_ST_DESFEITO) {
    if (n != 1 && n != 2) { snprintf(dst, cap, i18n("Os %d ajustes foram desfeitos"), n); return; }
    k = n == 1 ? "O ajuste foi desfeito" : "Os dois ajustes foram desfeitos";
  }
  copiarTxtUi(dst, cap, k ? i18n(k) : bl ? bl->corpo : "");
}
#define TV_LINHAS_Y 186.0f
#define TV_PASSO     70.0f
static int tvLinhasVisiveis(void) { int n = senseacao_tv_linha_n(); return n > 8 ? 8 : n > 0 ? n : 0; }
static float tvCartaoY(void) { return TV_LINHAS_Y + (float)tvLinhasVisiveis() * TV_PASSO + 12.0f; }   /* 478 com 4 */
static float tvCartaoH(void) {
  float h = 61.0f + (float)senseacao_tv_proposta_n() * 36.0f;                     /* 133 com 2 */
  return senseacao_tv_aplicado() ? h : h + 72.0f;                                  /* 205 com Aplicar */
}
static float sofaPilulaY(void) {
  int ns = senseacao_sofa_slot_n(), impedido = 0;
  for (int i = 0; i < ns; i++) {
    int ix = 0, es = 0, sl = 0; char nm[64];
    if (senseacao_sofa_slot(i, &ix, nm, sizeof nm, &es, &sl) && (es == 2 || es == 3 || es == 5)) impedido = 1;
  }
  return impedido ? 480.0f : 452.0f;   /* pKO1L · swGsx/o9z2A */
}
static float titulosPosterY(const SenseBloco *bl) {
  if (cenaGuiadaResultado()) return bl->corpo[0] ? 227.0f : 171.0f;   /* SfyXN */
  if (cenaJanela()) return 240.0f;                                    /* HIAFt */
  if (sofaSessaoCena()) return 260.0f;                                /* W9f8qA */
  return bl->corpo[0] ? 219.0f : 176.0f;                              /* PHXXT */
}
static float blocoTopo(const SenseBloco *bl) {
  switch (bl->tipo) {
    case SENSE_B_TITULOS: return titulosPosterY(bl);
    case SENSE_B_COMPARAR: return 173.0f;
    case SENSE_B_ACAO: return palcoTipo() == PALCO_PACOTE ? 188.0f : 173.0f;
    default: return 172.0f;
  }
}
static float diagCartaoH(const SenseBloco *bl) {
  int v[30], pz[30];
  return diagChartBarras(bl, v, pz) > 0 ? 96.0f : 208.0f;   /* padeP: icone e texto na mesma linha */
}
static float diagCartoesY(const SenseBloco *bl) {
  int v[30], pz[30];
  if (diagChartBarras(bl, v, pz) > 0) return 578.0f;   /* padeP */
  return diagTemPilula(bl) ? 248.0f : 322.0f;          /* V0kx8c · wQKcx */
}
#define E5_LINHA_H 314.0f   /* QktOE, fE6E9: a grade nao anda ao paginar */
static float blocoFim(const SenseBloco *bl) {
  if (!bl) return 172.0f;
  switch (bl->tipo) {
    case SENSE_B_TEXTO: {
      int n = linhasTexto(bl);
      if (cenaJanela()) return 240.0f;                 /* B4nOkh */
      return 186.0f + (float)((n < 1 ? 1 : n) - 1) * SUI_LH_CORPO + 38.0f;
    }
    case SENSE_B_FICHA:
      return 172.0f + (bl->corpo[0] ? 66.0f : 0.0f) + (float)((bl->nFatos + 1) / 2) * 52.0f + 18.0f;
    case SENSE_B_TITULOS:
      if (bl->nTitulos <= 0) return bl->corpo[0] ? 240.0f : 188.0f;                /* Fc5Pp */
      return titulosPosterY(bl) + SUIP_PH + (cenaGuiadaResultado() ? 104.0f : cenaJanela() ? 129.0f
                                             : sofaSessaoCena() ? 138.0f : 88.0f);
    case SENSE_B_COMPARAR:
      return 173.0f + (bl->nTitulos >= 3 ? 468.0f : 436.0f) + 24.0f;
    case SENSE_B_ACAO:
      if (!acaoEHero(bl) && bl->acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(bl)) return 260.0f;
      return acaoPilulasY(bl) + SUIP_PILL_H + (!acaoEHero(bl) && bl->corpo[0] ? 46.0f : 0.0f);
    case SENSE_B_ESCOLHA5:
      return 160.0f + E5_LINHA_H * (bl->nTitulos > 3 ? 2.0f : 1.0f);
    case SENSE_B_SOFA:
      return sofaPilulaY() + (senseacao_sofa_slot_n() > 8 ? 208.0f : 0.0f);
    case SENSE_B_TV: {
      float y = tvCartaoY();
      if (senseacao_tv_proposta_n() > 0) return y + tvCartaoH() + (tvTemStatusCorpo(bl) ? 65.0f : 20.0f);
      return y + 56.0f;
    }
    case SENSE_B_MIX:
      return bl->nTitulos > 0 ? 260.0f + SUI_MIX_POST_H + 116.0f : 260.0f;   /* as pilulas nao andam ao paginar */
    case SENSE_B_PERGUNTA:
      return perguntaNovidade(bl) ? 484.0f : 527.0f;
    case SENSE_B_DIAG:
      return diagCartoesY(bl) + diagCartaoH(bl) + (diagTemPilula(bl) ? 24.0f + 7.0f * (diagCartaoH(bl) > 100.0f) + 58.0f : 0.0f);
  }
  return 172.0f;
}
// Respiro entre o fim do conteudo e a borda do palco, por cena.
static float folgaPe(void) {
  const SenseBloco *b = S.resp.blocos;
  if (cenaGuiadaResultado()) return 37.0f;
  if (cenaJanela()) return b->tipo == SENSE_B_TITULOS ? 42.0f : 57.0f;
  switch (b->tipo) {
    case SENSE_B_ACAO:
      if (b->acaoTipo == SENSE_AC_SOFA) return acaoTemPartSessao(b) ? 45.0f : 42.0f;
      return 32.0f;
    case SENSE_B_ESCOLHA5: return 32.0f;
    case SENSE_B_COMPARAR: return b->nTitulos >= 3 ? 55.0f : 39.0f;
    case SENSE_B_TV: return senseacao_tv_aplicado() || tvStatus(b) == TV_ST_DESFEITO ? 78.0f : tvLinhasVisiveis() >= 4 ? 46.0f : 52.0f;
    case SENSE_B_MIX: return 45.0f;
    case SENSE_B_PERGUNTA: return perguntaNovidade(b) ? 48.0f : 49.0f;
    case SENSE_B_DIAG: return diagTemPilula(b) ? 28.0f : 26.0f;
    default: return 46.0f;
  }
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
  // swGsx/o9z2A/pKO1L e kMHPu..z2rMRb: a manchete e da cena, nao do pedido.
  if (S.resp.nBlocos > 0 && S.resp.blocos[0].tipo == SENSE_B_SOFA) return i18n("Quem vai assistir?");
  if (S.resp.nBlocos > 0 && S.resp.blocos[0].tipo == SENSE_B_TV) return i18n("Diagnóstico da TV");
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
// Toda pergunta usa a mesma cena: texto a esquerda, resposta a direita.
static int perguntaGuiada(const SenseBloco *bl) {
  return bl && bl->tipo == SENSE_B_PERGUNTA;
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
// O "alto do palco" do primeiro bloco: todas as medidas de cena partem dele.
// Com a barra de 48 a 16 do topo (V8v4O), as cenas O4..O8 sobem 12.
#define SUI_SOBE 12.0f
static float conteudoInicioY(void) {
  int t = palcoTipo();
  return SUI_Y - (t == PALCO_PACOTE || t == PALCO_GUIA ? SUI_SOBE : 0.0f);
}
// Alto virtual do bloco seguinte, dado o do bloco `b`.
static float proximoBlocoY(int b, float curY) {
  const SenseBloco *bl = &S.resp.blocos[b];
  if (b + 1 >= S.resp.nBlocos) return curY + blocoFim(bl);
  if (b == 0 && sofaSessaoCena()) return curY;   /* W9f8qA: a fileira mora na mesma grade */
  return curY + blocoFim(bl) + 24.0f - blocoTopo(&S.resp.blocos[b + 1]);
}

// A pilula da frase na barra superior: largura pelo texto em todos os
// estados; no Ouvindo ela estica ate perto do botao de microfone.
static float larguraPilhaFrase(void) {
  return SUI_W - barraRecuo() - SUI_BAR_DIR;   /* V8v4O */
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
  S.pedTocar = 0;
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
    if (S.pausa && diagnostico_vazao_pausa_encerrar) diagnostico_vazao_pausa_encerrar();
    S.pausa = S.daPausa = SP_NADA;
    daDock = voltarDock = 0;
    S.aberta = 0;
    S.alpha = 0.0f;
    S.dotAlpha = 0.0f;
    S.palcoW = S.veu = 0.0f;
    S.cenaId = 0;
  }
}

static const SenseBloco *blocoLista(void);
// Le o motor. Uma lista pedida e criada na hora, sem perguntar (23/12): Desfazer
// a remove por 10 s. A que nao pode ser gravada vira o estado de erro.
static void lerMotor(void) {
  const SenseBloco *l;
  S.est = senseacao_overlay_estado(&S.resp);
  l = blocoLista();
  if (!l || l->acaoExecutada || l->acaoDesfeita) return;
  (void)senseacao_overlay_lista(S.resp.geracao, 1);
  S.est = senseacao_overlay_estado(&S.resp);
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
  cenaSegura = 0.6f;
  senseacao_pedir(estado);
  lerMotor();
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
  lerMotor();
  construirTargets(0.0f);
  garantirFocoValido();
}

static void submeterFrase(const char *txt) { submeterPedido(txt, txt); }
static void pedirTitulo(const SenseTitulo *st, int tocar) {
  if (!st->imdb[0]) return;
  copiarTxtUi(S.pedTituloImdb, sizeof S.pedTituloImdb, st->imdb);
  S.pedTituloCatIdx = st->catIndice;
  S.pedTocar = tocar;
  S.temPedTitulo = 1;
}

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
static int feitoFora;   /* o Desfazer deste Feito esta em ilhaacao.c (a fileira embaralhada pela Home) */
static int feitoVivo(void);
extern __attribute__((weak)) int paraagora_ilha_estado(char *txt, size_t tam);
extern __attribute__((weak)) int paraagora_ilha_desfazer(void);
int senseui_ilha_estado(char *txt, size_t tam) {
  SenseResposta r;
  SenseEstado e;
  if (txt && tam) txt[0] = 0;
  // 4 = escuta compacta: a ilha nao muda (a faixa e daqui); com o relogio
  // desligado ela mostra so o glifo, na medida virtual de repouso.
  if (S.aberta && escutaCompacta() && S.alpha > 0.01f) return 4;
  /* O Explorar fala no mesmo lugar: Buscando conexoes e o Feito dele. */
  if (!S.aberta && paraagora_ilha_estado) { int px = paraagora_ilha_estado(txt, tam); if (px) return px; }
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
}
void senseui_revelar_dock(float alfa) { revelarDock = alfa; }
int senseui_voltou_dock(void) {
  int pediu = voltarDock;
  voltarDock = 0;
  return pediu;
}
// O1 <-> I1 (SENSE.md 18): quanto dura a transicao corrente do overlay.
// Com a forma andando, a opacidade a segue (senseui_atualizar); vindo da Dock, onde
// nada cresce, dura isto. Reduzido dissolve em 200 ms (I1/I2: 120 ms, 15/12).
static float duracaoA = .24f;
// ABRIR A RESPOSTA (SENSE.md 18): a superficie cresce da pilula ate o palco na mola das
// folhas (MOV_FOLHA), o campo entra aos 80 ms, o conteudo aos 130 com as pecas em cascata
// e um fio cruza a borda de cima de 140 a 900 ms. Fechar (MOV_SAIR) faz a forma voltar a
// pilula. Trocar de sentido no meio parte de onde ela esta, com a velocidade que tem.
static float formaP, formaV, formaT, abreT = 9.0f, respT0 = 9.0f;
static int   formaAbre;
static uint64_t respGer;
static float suaveU(float u) { u = anim_clamp(u, 0.0f, 1.0f); return u * u * (3.0f - 2.0f * u); }
static void formaPasso(float dt, int red) {
  if (S.aberta != formaAbre) {
    formaAbre = S.aberta; formaT = 0.0f;
    if (S.aberta && formaP < 0.02f) { abreT = respT0 = 0.0f; respGer = S.resp.geracao; }
  }
  formaT += dt; abreT += dt; respT0 += dt;
  if (red || daDock) { formaP = S.aberta ? 1.0f : 0.0f; formaV = 0.0f; if (red) abreT = respT0 = 9.0f; return; }
  if (S.aberta) formaP = mov_mola_assenta(&formaV, formaP, 1.0f, dt, MOV_FOLHA);
  else formaP = mov_mola_assenta(&formaV, formaP, 0.0f, dt, MOV_SAIR);
}
static int abertaDaIlha;   /* I1-04: reaberto pela pilula (pedido recolhido) */
void senseui_abrir(int iniciarOuvindo) {
  /* reaberto por dentro (limpar, tentar, outra pergunta): segue sendo da pausa */
  int daPausa = S.aberta && S.daPausa;
  if (S.pausa && diagnostico_vazao_pausa_encerrar) diagnostico_vazao_pausa_encerrar();
  daDock = voltarDock = 0;
  abertaDaIlha = recolhida && !iniciarOuvindo;
  duracaoA = .48f;
  recolhida = 0;
  revelarDock = 1;
  verificarTrocaPerfilSessao(0);
  S.aberta = 1;
  S.pausa = SP_NADA;
  S.daPausa = daPausa;
  S.pediuCentral = 0;
  S.temPedTitulo = 0;
  S.pedTocar = 0;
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
    lerMotor();
  }
  S.ultimaGenFoco = 0;
  construirTargets(0.0f);
  if (S.est != SENSE_EST_PRONTO || S.foco < 0 || S.foco >= S.nTargs)
    S.foco = alvoInicialCena();
  garantirFocoValido();
}

// OK na linha "Nuvio Sense" do Painel de Pausa (S-26 -> S-27). Um pedido que
// ficou recolhido na ilha continua valendo: ele abre primeiro e o Voltar dele
// cai no resumo da pausa.
void senseui_abrir_pausa(void) {
  int pendente = recolhida && senseacao_estado(NULL) != SENSE_EST_LIVRE;
  senseui_abrir(0);
  if (!sensepausa_ler) return;
  S.daPausa = 1;
  psAbrir();
  if (pendente) return;   /* a pilula segue com a frase do pedido */
  S.frase[0] = S.parcial[0] = 0;
  psIr(SP_RESUMO);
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
  if (!ajustes_animacoes_reduzidas()) S.alpha = 0;
}
void senseui_perguntas_dock(void) {
  senseui_abrir_frase("Me ajuda a escolher?");
  daDock = 1;
}
const SenseResposta *senseui_guiada_resultado(void) {
  const SenseBloco *b = &S.resp.blocos[0];
  return S.resp.nBlocos > 0 && b->tipo == SENSE_B_TITULOS && b->nTitulos > 0 &&
         !strcmp(S.resp.intencao, "escolha_guiada") ? &S.resp : NULL;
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
  lerMotor();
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
              i18n(b->acaoTipo == SENSE_AC_MIX ? "Mix sorteado" : "Fileira criada"));
  feitoAte = SDL_GetTicks() + 10000u;
  if (!feitoAte) feitoAte = 1;
  feitoFora = 0;
}
void senseui_ilha_feito(const char *txt) {
  copiarTxtUi(feitoTxt, sizeof feitoTxt, txt);
  feitoFora = 1;
  feitoAte = SDL_GetTicks() + 10000u;
  if (!feitoAte) feitoAte = 1;
}
static int feitoVivo(void) {
  if (!feitoAte) return 0;
  if ((Sint32)(SDL_GetTicks() - feitoAte) >= 0) { feitoAte = 0; return 0; }
  return 1;
}
int senseui_ilha_desfazer(void) {
  if (!S.aberta && paraagora_ilha_desfazer && paraagora_ilha_desfazer()) return 1;
  if (S.aberta || !feitoVivo()) return 0;
  feitoAte = 0;
  if (feitoFora) { feitoFora = 0; ilhaacao_botao(1); return 1; }
  senseacao_desfazer();
  /* A resposta recolhida falava da fileira que acabou de sair: o relogio
     volta neutro em vez de oferecer "fileira publicada · OK". */
  recolhida = 0;
  return 1;
}

void senseui_fechar(void) {
  verificarTrocaPerfilSessao(1);
  if (S.pausa && diagnostico_vazao_pausa_encerrar) diagnostico_vazao_pausa_encerrar();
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

// Pilulas soltas andam 9 px da seta e abrem espaco; retrato, cartaz, chip colado e cartao
// so crescem ou acendem no lugar (docs/ui-direto/MOVIMENTO.md).
static int alvoSolto(const SuiTarg *t) {
  return t->tipo > TARG_INPUT && t->tipo != TARG_TITULO && t->tipo != TARG_E5_CARD && t->tipo != TARG_SOFA_PERFIL &&
         t->tipo != TARG_MIX_TIPO && t->tipo != TARG_MIX_CARD && t->tipo != TARG_PERGUNTA && t->tipo != TARG_SUG_IDLE &&
         t->tipo != TARG_DIAL && !(t->tipo == TARG_ACAO_SEC && !strcmp(t->id, "no"));
}
static int alvosJuntos(const SuiTarg *a, const SuiTarg *b) {
  return alvoSolto(a) && alvoSolto(b) && fabsf(a->r.y - b->r.y) < a->r.h * 0.5f;
}
// O foco assenta por mola; com dt zero (cena nova) entra ja no lugar.
static void animarFocoAlvos(float dt) {
  int foi = S.focoAntes;
  if (S.foco != foi || dt <= 0.0f) {
    if (dt > 0.0f && !anim_politica_reduzida && foi >= 0 && foi < S.nTargs && S.foco >= 0 && S.foco < S.nTargs &&
        alvosJuntos(&S.targs[foi], &S.targs[S.foco])) {
      S.alvoLado = S.targs[S.foco].r.x > S.targs[foi].r.x ? -MOVF_LADO_PX : MOVF_LADO_PX;
      S.alvoLadoV = 0.0f;
    }
    S.focoAntes = S.foco; S.focoDesde = anim_quadro_id; S.alvoToque = 0;
  } else if (foco_toque_g.id && anim_quadro_id - foco_toque_g.q <= 2u && (int)(foco_toque_g.q - S.focoDesde) > 0)
    S.alvoToque = foco_toque_g.id;
  S.alvoLado = dt > 0.0f ? mov_mola_assenta(&S.alvoLadoV, S.alvoLado, 0.0f, dt, MOVF_LADO_W, MOVF_LADO_Z) : 0.0f;
  for (int i = 0; i < SUI_TARG_MAX; i++) {
    float alvo = (i == S.foco && i < S.nTargs) ? 1.0f : 0.0f;
    if (dt > 0.0f) {
      S.animTarg[i] = anim_mola(S.animTarg[i], alvo, dt, SUI_FOCO_K);
      S.alvoForma[i] = anim_foco_forma(&S.alvoVel[i], S.alvoForma[i], alvo > 0.5f, dt);
    } else { S.animTarg[i] = S.alvoForma[i] = alvo; S.alvoVel[i] = 0.0f; }
  }
}
// A pose do alvo `i`, em volta do centro de `em`; quem desenha devolve a transformacao
// com gfx_transforma_por. O ponteiro continua no retangulo parado.
static GfxTransforma alvoPose(int i, GfxRect em, float max) {
  GfxTransforma ant = gfx_transforma_ler();
  const SuiTarg *t;
  float s, dx = 0.0f, dy = 0.0f;
  if (i < 0 || i >= S.nTargs || anim_politica_reduzida || ajustes_animacoes_reduzidas()) return ant;
  t = &S.targs[i];
  s = 1.0f + (max - 1.0f) * S.alvoForma[i];
  if (i == S.foco && S.alvoToque && S.alvoToque == foco_toque_g.id) s *= foco_toque_g.esc;
  if (alvoSolto(t)) {
    dy = -MOVF_SOBE_PX * S.alvoForma[i];
    if (i == S.foco) dx = S.alvoLado;
    for (int j = 0; j < S.nTargs; j++)
      if (j != i && S.alvoForma[j] != 0.0f && alvosJuntos(t, &S.targs[j]))
        dx += (t->r.x > S.targs[j].r.x ? MOVF_VIZ_PX : -MOVF_VIZ_PX) * S.alvoForma[j];
  }
  if (s != 1.0f || dx != 0.0f || dy != 0.0f) gfx_transformar_sobre(em.x + em.w * 0.5f, em.y + em.h * 0.5f, s, dx, dy);
  return ant;
}
// As pecas de desenho so recebem o retangulo: o alvo e o que mora nele.
static GfxTransforma alvoIni(GfxRect r) {
  for (int i = 0; i < S.nTargs; i++) {
    const GfxRect *q = &S.targs[i].r;
    if (q->x == r.x && q->y == r.y && q->w == r.w && q->h == r.h) return alvoPose(i, r, NV_FOCUS_SCALE);
  }
  return gfx_transforma_ler();
}
// Cartao: o largo e linha, e so afunda no OK.
static GfxTransforma cartaoIni(int i) {
  return alvoPose(i, S.targs[i].r, S.targs[i].r.w > 400.0f ? 1.0f : NV_FOCUS_SCALE);
}
static void senseLimite(int dx, int dy) {
  if (dy) { anim_borda_bater(&bordaY, (float)dy); return; }
  if (S.foco >= 0 && S.foco < S.nTargs && alvoSolto(&S.targs[S.foco])) {
    if (!anim_politica_reduzida && S.alvoLado * (float)dx <= 2.0f) S.alvoLadoV = (float)dx * MOVF_BORDA_V;
  } else anim_borda_bater(&bordaX, (float)dx);
}
// gfx_girar pede o centro ja na tela; aqui ele e o do desenho, dentro da pose.
static void girarEm(float ang, float x, float y) {
  GfxTransforma t = gfx_transforma_ler();
  if (t.on) { x = t.ox + (x - t.ox) * t.s + t.dx; y = t.oy + (y - t.oy) * t.s + t.dy; }
  gfx_girar(ang, x, y);
}

// -------------------------------------------- layout & tabela de foco --------
static const char *iconeDoRotulo(const char *rot);
enum { PILL_ACAO = 1, PILL_PAG = 2, PILL_CHIP = 3 };
static float pillLarguraTxt(const char *rotulo, int ehChave, int primaria, int comIcone,
                            float minW, float maxW) {
  const char *lbl = (ehChave && rotulo) ? i18n(rotulo) : (rotulo ? rotulo : "");
  TxtEstilo est = primaria ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L;
  float t = (float)txt_largura(est, lbl), w;
  (void)minW; (void)maxW;
  /* o icone pelo sentido (iconeDoRotulo) tambem ocupa lugar; o texto nunca corta.
     Pranchas: acao = 22 + icone 22 + 12 + texto + 28; paginas (PILL_PAG) 24 + 20
     + 12 + texto + 24; sugestao e mix (PILL_CHIP) 24 + 20 + 10 + texto + 24. */
  if (!comIcone && iconeDoRotulo(lbl)) comIcone = 1;
  w = t + (comIcone == PILL_PAG ? 80.0f : comIcone == PILL_CHIP ? 78.0f : comIcone ? 84.0f : 48.0f);
  return w > SUI_CONT_W ? SUI_CONT_W : w;
}

static int targetsBlocoAtual = -1;

// Capa da obra na coluna esquerda (O2-01, O3-01..03).
static GfxRect capaRect(void) {
  float w = capaLargura(), y = 108.0f;
  if (w <= 0.0f) return (GfxRect){ 0 };
  if (w > 133.0f && w < 135.0f) y = 111.0f;   /* tNHPB */
  return (GfxRect){ SUI_X + SUI_PAD_BASE, SUI_Y + y - S.scrollY, w, w * 1.5f };
}
// O6-03: a confirmacao ("Mix fixado na Home.") mora sob as pilulas.
static const char *mixStatusCorpo(const SenseBloco *b) {
  if (!senseacao_mix_ativo() || !b || !b->corpo[0] || !strcmp(b->corpo, i18n(FT_SENSE_TV_PROPOSTA)) ||
      !strcmp(b->corpo, i18n(FT_SENSE_MIX_SEM_CANDIDATOS))) return NULL;
  return !strcmp(b->corpo, i18n(FT_SENSE_MIX_FIXADO)) ? i18n("Mix fixado na Home.") : b->corpo;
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
  (void)lista;
  if (tela == OVERLAY_DESFEITO) texto = i18n(SENSE_LISTA_DESFEITA_CORPO);
  else if (S.resp.nBlocos > 0 && S.resp.blocos[0].corpo[0]) texto = S.resp.blocos[0].corpo;
  else texto = i18n(SENSE_OVERLAY_FALHOU);
  copiarTxtUi(S.overlayDescricao, sizeof S.overlayDescricao, texto);
}

static const char *overlayIcone(SuiTargTipo tipo) {
  switch (tipo) {
    case TARG_TENTAR: return "aj_rotate-cw";
    case TARG_VER_SAUDE: return "aj_activity";
    case TARG_OVERLAY_RESULTADOS: return "aj_arrow-left";
    case TARG_OVERLAY_FECHAR: return "aj_x";
    default: return NULL;
  }
}

static void overlayAlvo(SuiTargTipo tipo, const char *id, const char *chave, float *x, float y) {
  float w = pillLarguraTxt(chave, 1, 0, overlayIcone(tipo) != NULL, 0.0f, 0.0f);
  addTargetId(tipo, 1, S.nTargs, (GfxRect){ *x, y, w, SUIP_PILL_H }, i18n(chave), id);
  *x += w + 12.0f;
}

/* Os dois estados que tomam o palco (o pedido falhou, a lista foi desfeita) usam o palco de pacote das outras cenas: manchete 40/600
 * em y+143, apoio 21/400 a partir de y+193, cartazes de 200x300 e pilulas. */
static void construirOverlay(SuiOverlay tela, const SenseBloco *lista) {
  float x = SUI_X + SUI_PAD_X, corpoH, acoesY;
  S.inputW = larguraPilhaFrase();
  S.overlayCorpoY = SUI_Y + 193.0f - SUI_SOBE;
  prepararOverlayDescricao(tela, lista);
  /* o bloco comeca 0,605 do corpo acima do centro da primeira linha (blocoC) */
  corpoH = txt_bloco_corta_bruto(TXT_PAPEL_BODY, S.overlayDescricao, 255, 255, 255, x, S.overlayCorpoY,
                                 SUI_CONT_W, SUI_LH_CORPO, 0.0f, 3);
  acoesY = S.overlayCorpoY + corpoH + 21.0f;
  if (tela == OVERLAY_ERRO) {
    if (S.frase[0]) overlayAlvo(TARG_TENTAR, "tentar", "Tentar de novo", &x, acoesY);
    overlayAlvo(TARG_VER_SAUDE, "saude", "Ver saúde da TV", &x, acoesY);
  }
  overlayAlvo(TARG_OVERLAY_FECHAR, "fechar", "Fechar", &x, acoesY);
  if (tela == OVERLAY_DESFEITO && overlayTemResultados(lista))
    overlayAlvo(TARG_OVERLAY_RESULTADOS, "resultados", SENSE_LISTA_RESULTADOS, &x, acoesY);
  S.stageH = acoesY + SUIP_PILL_H + 32.0f - SUI_Y;
}


/* ---- D8-09/10/19/20 · Saude no palco (yBL1F, xXvSU, g2J7x, lMHVt) ----
 * Esquerda (x+64, 620): manchete 46/600, os servicos em tracos, as duas acoes e,
 * quando o Sense mexeu, o cartao "O que o Sense mudou" com Desfazer. Direita
 * (x+756, 660): um cartao por servico com problema e as tabelas da Dock, com os
 * mesmos dados e cores. Ate oito sem paginar. */
#define SAU_POR_PAG 8
/* rotulos das pranchas de 22/12 (O5, O6, D8) */
#define SENSE_ROT_PROXIMA      "Próxima"
#define SENSE_ROT_SORTEAR      "Sortear de novo"
#define SENSE_ROT_VERIFICAR_TV "Verificar TV"
static SenseSaudeLinha sauLin[132];
static int sauN, sauPagMudou;
static SenseSaudeSituacao sauSituacao(SenseSaudeConta *c) {
  return sensesaude_situacao(sauLin, sauN, rede_saude_offline ? rede_saude_offline() : 0, c);
}
static int sauMudou(char *corpo, size_t cap, char *alvo, size_t alvoCap);
static void sauManchete(char *head, size_t cap, char *sub, size_t capS) {
  SenseSaudeConta c;
  SenseSaudeSituacao sit = sauSituacao(&c);
  int p = c.fora + c.lento;
  sub[0] = 0;
  switch (sit) {
    case SENSE_SAUDE_SIT_OFFLINE:       /* D8-19 (g2J7x) */
      snprintf(head, cap, "%s", i18n("A TV está sem internet"));
      snprintf(sub, capS, "%s", i18n("Não dá para medir os serviços agora. As leituras voltam junto com a conexão."));
      return;
    case SENSE_SAUDE_SIT_SEM_MEDIDAS:   /* D8-20 (lMHVt) */
      snprintf(head, cap, "%s", i18n("Ainda não há medidas"));
      snprintf(sub, capS, "%s", i18n("O tempo de resposta aparece depois da primeira busca por um filme ou episódio."));
      return;
    case SENSE_SAUDE_SIT_VAZIO:
      snprintf(head, cap, "%s", i18n("Nenhum serviço configurado"));
      return;
    case SENSE_SAUDE_SIT_PROBLEMAS:
      if (p == 2) snprintf(head, cap, "%s", i18n("Dois serviços precisam de atenção"));   /* yBL1F, como na Dock */
      else if (p == 1) snprintf(head, cap, i18n(c.fora ? "%s está fora do ar" : "%s está lento"), sauLin[c.fora ? c.iFora : c.iLento].nome);
      else snprintf(head, cap, i18n("%d serviços precisam de atenção"), p);
      break;
    case SENSE_SAUDE_SIT_TUDO_CERTO:    /* D8-10 (xXvSU) */
      snprintf(head, cap, "%s", i18n("Tudo em dia"));
      { char m[240], x[64];
        if (!sauMudou(m, sizeof m, x, sizeof x)) snprintf(sub, capS, "%s", i18n("Os serviços respondem bem e o Sense não precisou mudar nada.")); }
      break;
    case SENSE_SAUDE_SIT_PARCIAL:    snprintf(head, cap, "%s", i18n("Sem problemas no que foi medido")); break;
  }
}
static int sauMudou(char *corpo, size_t cap, char *alvo, size_t alvoCap) {
  corpo[0] = 0;
  if (alvo && alvoCap) alvo[0] = 0;
  for (int i = 0; i < sauN && !corpo[0]; i++)
    if (sauLin[i].quarentena && sauLin[i].estado != SENSE_SAUDE_OFFLINE) {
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
static int blocoTit(TxtEstilo est, const char *s, float x, float yc, float larg, float leading, float a, int maxL);
static float tituloLarg(TxtEstilo est, const char *s);
/* A primeira acao (a principal) muda com a situacao: so ela tem idx 0. */
static int sauEhPrimeira(const SuiTarg *t) {
  return t->tipo == TARG_ACAO_SEC && t->idx == 0 && !strncmp(t->id, "saude-", 6);
}
static float sauBotaoW(const char *rot) { return 84.0f + (float)txt_largura(TXT_PAPEL_BODY_L_STRONG, rot); }
#define SAU_L     (SUI_X + 64.0f)
#define SAU_LW     620.0f
#define SAU_R     (SUI_X + 756.0f)
#define SAU_RW     660.0f
#define SAU_TOPO  (SUI_Y + 128.0f)
#define SAU_TIT_LH  52.0f
#define SAU_SUB_LH  34.0f
#define SAU_CARTAO  82.0f   /* servico com problema; 8 entre eles */
#define SAU_CAB     52.0f   /* cabecalho da tabela */
#define SAU_LINHA   64.0f
enum { SAU_PROB = 0, SAU_OK, SAU_OUTRO };
static int sauClasse(const SenseSaudeLinha *l) {
  return sensesaude_linha_fora(l) || l->estado == SENSE_SAUDE_LENTO ? SAU_PROB : l->estado == SENSE_SAUDE_OK ? SAU_OK : SAU_OUTRO;
}
// Onde cada linha da pagina comeca. A lista ja vem agrupada: problemas, em dia e
// o resto (senseacao.c, saudeGravidade). `cab` recebe o alto da tabela da linha,
// ou -1 quando ela nao abre tabela. Devolve o fim da coluna.
static float sauLinhasY(int ini, int fim, float y[SAU_POR_PAG], float cab[SAU_POR_PAG]) {
  float yy = SAU_TOPO;
  for (int i = ini; i < fim; i++) {
    int c = sauClasse(&sauLin[i]), k = i - ini, abre = c != SAU_PROB && (i == ini || sauClasse(&sauLin[i - 1]) != c);
    cab[k] = -1.0f;
    if (abre) { if (i > ini) yy += sauClasse(&sauLin[i - 1]) == SAU_PROB ? 8.0f : 16.0f; cab[k] = yy; yy += SAU_CAB; }
    y[k] = yy;
    yy += c == SAU_PROB ? SAU_CARTAO + 8.0f : SAU_LINHA;
  }
  if (fim > ini && sauClasse(&sauLin[fim - 1]) == SAU_PROB) yy -= 8.0f;
  return yy;
}
typedef struct { int nTit, nSub, tracos; float ySub, yAcoes; } SauEsq;
// Duas linhas de tamanho parecido, em vez de uma palavra sozinha na segunda.
static float sauTitLarg(const char *head) {
  float w = tituloLarg(TXT_SENSE_48, head), melhor = SAU_LW;
  char l[200];
  if (w <= SAU_LW || strchr(head, '\n')) return SAU_LW;
  for (const char *p = strchr(head, ' '); p; p = strchr(p + 1, ' ')) {
    float a, b;
    copiarTxtUi(l, sizeof l, head);
    if ((size_t)(p - head) >= sizeof l) break;
    l[p - head] = 0;
    a = tituloLarg(TXT_SENSE_48, l); b = tituloLarg(TXT_SENSE_48, p + 1);
    if (b > a) a = b;
    if (a + 2.0f < melhor) melhor = a + 2.0f;
  }
  return melhor;
}
static SauEsq sauEsquerda(void) {
  char head[200], sub[320];
  SauEsq e;
  SenseSaudeSituacao sit = sauSituacao(NULL);
  float y;
  sauManchete(head, sizeof head, sub, sizeof sub);
  e.nTit = blocoTit(TXT_SENSE_48, head, 0.0f, 0.0f, sauTitLarg(head), SAU_TIT_LH, 0.0f, 2);
  if (e.nTit < 1) e.nTit = 1;
  e.tracos = sit == SENSE_SAUDE_SIT_PROBLEMAS || sit == SENSE_SAUDE_SIT_TUDO_CERTO || sit == SENSE_SAUDE_SIT_PARCIAL;
  e.nSub = sub[0] ? linhasDe(TXT_V2_24, sub, SAU_LW, SAU_SUB_LH, 3) : 0;
  y = SAU_TOPO + (float)e.nTit * SAU_TIT_LH;
  e.ySub = y + (e.tracos ? 78.0f : 32.0f);
  if (e.nSub) e.yAcoes = e.ySub - 17.0f + (float)e.nSub * SAU_SUB_LH + 32.0f;
  else e.yAcoes = y + (e.tracos ? 79.0f : 32.0f);
  return e;
}
static float sauMudouH(const char *corpo) { return 152.0f + 28.0f * (float)linhasDe(TXT_PAPEL_BODY, corpo, SAU_LW - 52.0f, 28.0f, 3); }
static void construirTargetsSaude(void) {
  int pag = senseacao_pagina_atual(), pagTot = senseacao_pagina_total(), ini, fim, rowR = 1;
  float ys[SAU_POR_PAG], cab[SAU_POR_PAG], fimE, fimD;
  char corpo[240], alvoDesfazer[64];
  SauEsq e;
  sauN = senseacao_saude_linhas ? senseacao_saude_linhas(sauLin, 132) : 0;
  ini = pag * SAU_POR_PAG; fim = ini + SAU_POR_PAG;
  if (fim > sauN) fim = sauN;
  if (ini > fim) ini = fim;
  e = sauEsquerda();
  { SenseSaudeSituacao sit = sauSituacao(NULL);
    int semRede = sit == SENSE_SAUDE_SIT_OFFLINE;
    int tvAntes = sit == SENSE_SAUDE_SIT_SEM_MEDIDAS || sit == SENSE_SAUDE_SIT_TUDO_CERTO;   /* xXvSU, lMHVt */
    const char *p = i18n(semRede ? "Tentar de novo" : tvAntes ? SENSE_ROT_VERIFICAR_TV : FT_SENSE_DIAGNOSTICAR);
    const char *q = i18n(semRede || tvAntes ? FT_SENSE_DIAGNOSTICAR : SENSE_ROT_VERIFICAR_TV);
    float wp = sauBotaoW(p), wq = sauBotaoW(q);
    addTargetId(TARG_ACAO_SEC, 1, 0, (GfxRect){ SAU_L, e.yAcoes, wp, SUIP_PILL_H }, p,
                semRede ? "saude-tentar" : tvAntes ? "saude-tv" : "saude-diag");
    addTargetId(TARG_ACAO_SEC, 1, 1, (GfxRect){ SAU_L + wp + 14.0f, e.yAcoes, wq, SUIP_PILL_H }, q,
                semRede || tvAntes ? "saude-diag" : "saude-tv"); }
  fimE = e.yAcoes + SUIP_PILL_H;
  fimD = sauLinhasY(ini, fim, ys, cab);
  if (sauMudou(corpo, sizeof corpo, alvoDesfazer, sizeof alvoDesfazer)) {   /* encosta na base da coluna da direita */
    float h = sauMudouH(corpo), y = fimD - 4.0f - h;
    const char *u = i18n(FT_ACAO_DESFAZER);
    if (y < fimE + 32.0f) y = fimE + 32.0f;
    addTargetId(TARG_ACAO_SEC, 2, 2, (GfxRect){ SAU_L + 26.0f, y + h - 75.0f, sauBotaoW(u) - 6.0f, 50.0f }, u,
                alvoDesfazer[0] ? alvoDesfazer : "saude-desfazer");
    fimE = y + h;
  }
  for (int i = ini; i < fim; i++) {
    const SenseSaudeLinha *l = &sauLin[i];
    if (l->origem == SENSE_SAUDE_ADDON && l->quarentena && l->estado != SENSE_SAUDE_OFFLINE && l->chave[0]) {
      const char *rt = i18n(FT_SENSE_SAUDE_RETOMAR);
      float w = sauBotaoW(rt) - 12.0f;
      addTargetId(TARG_RETOMAR_ADDON, 10 + rowR++, i,
                  (GfxRect){ SAU_R + SAU_RW - 20.0f - w, ys[i - ini] + 16.0f, w, 50.0f }, rt, l->chave);
    }
  }
  if (pagTot > 1) {
    const char *r = i18n(pag > 0 ? "Anterior" : SENSE_ROT_PROXIMA);
    addTarget(pag > 0 ? TARG_PAG_ANT : TARG_PAG_PROX, 30, pag > 0 ? 0 : 1, (GfxRect){ SAU_R, fimD + 16.0f, sauBotaoW(r), SUIP_PILL_H }, r);
    fimD += 16.0f + SUIP_PILL_H;
  }
  S.conteudoFim = fimE > fimD ? fimE : fimD;
  S.stageH = (S.conteudoFim - SUI_Y) + 38.0f;
  if (S.stageH > SUI_H_MAX) S.stageH = SUI_H_MAX;
}

// O4: com dois ou mais, combina; antes disso a pilula diz quantos faltam.
static void sofaRotuloCombinar(char *dst, size_t cap) {
  int n = senseacao_sofa_contagem();
  if (n >= 2) snprintf(dst, cap, "%s", i18n("Combinar gostos"));
  else if (n == 1) snprintf(dst, cap, i18n("Combinar · escolha mais %d"), 1);
  else snprintf(dst, cap, i18n("Combinar · escolha %d perfis"), 2);
}
// O7-04/05: pilulas sem icone, 21/600, folga de 38.
static float diagPilulaW(const char *rot) {
  return (float)txt_largura(TXT_PAPEL_BODY_L_STRONG, rot) + 76.0f;
}
static void construirTargets(float dt) {
  static unsigned montagens = 1u;
  montagens++;
  int prevCount = S.nTargs;
  SuiTargTipo oldFocusedTipo = (S.foco >= 0 && S.foco < prevCount) ? S.targs[S.foco].tipo : TARG_NENHUM;
  int oldFocusedIdx = (S.foco >= 0 && S.foco < prevCount) ? S.targs[S.foco].idx : 0;
  char oldFocusedId[64];
  if (S.foco >= 0 && S.foco < prevCount) copiarTxtUi(oldFocusedId, sizeof oldFocusedId, S.targs[S.foco].id);
  else oldFocusedId[0] = 0;

  if (S.pausa) {
    S.temPagLabel = 0;
    S.overlay = OVERLAY_NENHUM;
    psConstruir();
    animarFocoAlvos(dt);
    return;
  }

  S.nTargs = 0;
  S.temPagLabel = 0;

  const SenseBloco *lista = blocoLista();
  SuiOverlay tela = OVERLAY_NENHUM;
  if (S.est == SENSE_EST_ERRO) tela = OVERLAY_ERRO;
  else if (lista && lista->acaoDesfeita) tela = OVERLAY_DESFEITO;
  int mudouOverlay = tela != S.overlay || S.resp.geracao != S.overlayGen;
  S.overlay = tela;
  S.overlayGen = S.resp.geracao;
  if (tela != OVERLAY_NENHUM) {
    construirOverlay(tela, lista);
    if (mudouOverlay) S.foco = 0;
    garantirFocoValido();
    animarFocoAlvos(mudouOverlay ? 0.0f : dt);
    return;
  }

  // A pilula da frase e o alvo de voz/teclado em todos os estados — fora do
  // Pensando, que congela a entrada e da foco unico ao Cancelar (contrato).
  if (S.est != SENSE_EST_PENSANDO) {
    float wIn = larguraPilhaFrase();
    S.inputW = wIn;
    addTarget(TARG_INPUT, 0, 0,
              (GfxRect){ SUI_X + barraRecuo(), SUI_BAR_PILL_Y, wIn, SUI_BAR_H }, NULL);
  } else {
    S.inputW = larguraPilhaFrase();
  }

  if (S.est == SENSE_EST_PENSANDO) {
    // Pensando no palco: a mesma grade da resposta (PHXXT), para a troca nao
    // deslocar nada, e "Cancelar pedido" como foco unico do estado.
    const char *rotCanc = i18n("Cancelar pedido");
    GfxRect r = { SUI_X + SUI_PAD_X, SUI_Y + 176.0f + SUIP_PH + 32.0f,
                  (float)txt_largura(TXT_PAPEL_BODY_L_STRONG, rotCanc) + 48.0f, SUIP_PILL_H };
    addTarget(TARG_CANCELAR, 1, 0, r, rotCanc);
    S.foco = S.nTargs - 1;
    S.conteudoFim = r.y + r.h;
    S.stageH = (S.conteudoFim - SUI_Y) + 46.0f;
    animarFocoAlvos(dt);
    for (int i = 0; i < SUI_TARG_MAX; i++)
      S.animTarg[i] = S.alvoForma[i] = (i == S.foco) ? 1.0f : 0.0f;
    return;
  }

  if (cenaSaude()) {
    construirTargetsSaude();
  } else if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
    float curY = conteudoInicioY() - S.scrollY;
    int nextRow = 1;

    for (int b = 0; b < S.resp.nBlocos; b++) {
      const SenseBloco *bl = &S.resp.blocos[b];
      targetsBlocoAtual = b;

      if (bl->tipo == SENSE_B_TITULOS && bl->nTitulos > 0) {
        int show = bl->nTitulos > 5 ? 5 : bl->nTitulos;
        float bx = SUI_X + SUI_PAD_X;
        int rowTit = nextRow++;
        float yTit = curY + titulosPosterY(bl);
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
                    (GfxRect){ SUI_X + SUI_PAD_X + (float)c * (cw + gap), curY + 173.0f, cw, chh }, NULL);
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
        float py = curY + acaoPilulasY(bl);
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
            px += w + 12.0f;
          }
          nextRow++;
        }
      } else if (bl->tipo == SENSE_B_ESCOLHA5 && bl->nTitulos > 0) {
        // QktOE: celulas de 192 (capa 192x236 + titulo em ate 2 linhas), 24
        // entre colunas; a fileira cresce quando um titulo dela quebra.
        int show = bl->nTitulos > 6 ? 6 : bl->nTitulos;
        float cellW = 192.0f, gapX = 24.0f;
        float bx = SUI_X + SUI_PAD_X;
        for (int i = 0; i < show; i++) {
          int col = i % 3;
          int rowOff = i / 3;
          addTargetId(TARG_E5_CARD, nextRow + rowOff, (b << 4) | i,
                      (GfxRect){ bx + (float)col * (cellW + gapX),
                                 curY + 160.0f + (rowOff ? E5_LINHA_H : 0.0f),
                                 cellW, 289.0f },
                      bl->titulos[i].tipo, bl->titulos[i].imdb);
        }
        nextRow += (show + 2) / 3;
      } else if (bl->tipo == SENSE_B_SOFA) {
        int ns = senseacao_sofa_slot_n();
        /* swGsx: passo 168; com 6+ perfis (o9z2A) passo 196 com 7 visiveis */
        float diam = 120.0f, gapX = ns > 5 ? 76.0f : 48.0f;
        int perRow = 8;
        float bx = SUI_X + 62.0f, passoS = diam + gapX;   /* centros em +122 */
        int sIdx = 0, colFoco = -1;
        static float sofaRol, sofaAlvo, sofaVel;
        static unsigned sofaVisto;   /* cena nova = o trilho nao estava na montagem anterior */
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
          /* com o foco fora dos retratos o trilho fica onde estava */
          if (colFoco >= 0) {
            if ((float)colFoco * passoS - sofaAlvo > (float)(vis - 1) * passoS) sofaAlvo = (float)(colFoco - vis + 1) * passoS;
            if ((float)colFoco * passoS < sofaAlvo) sofaAlvo = (float)colFoco * passoS;
          }
          if (sofaAlvo > (float)(nCol - vis) * passoS) sofaAlvo = (float)(nCol - vis) * passoS;
          if (sofaAlvo < 0.0f) sofaAlvo = 0.0f;
          /* desliza na mesma mola da rolagem da cena; reduzido e cena nova, direto */
          if (sofaVisto + 1u != montagens || S.alpha <= 0.01f) { if (colFoco < 0) sofaAlvo = 0.0f; sofaRol = sofaAlvo; sofaVel = 0.0f; }
          else if (ajustes_animacoes_reduzidas()) sofaRol = sofaAlvo;
          else if (dt > 0.0f) {
            sofaRol = anim_mola2(&sofaVel, sofaRol, sofaAlvo, dt, NV_MOLA2_SCROLL);
            if (fabsf(sofaRol - sofaAlvo) < 0.3f && fabsf(sofaVel) < 4.0f) { sofaRol = sofaAlvo; sofaVel = 0.0f; }
          }
          sofaVisto = montagens; }
        for (int i = 0; i < ns && i < 14; i++) {
          int idxSlot = 0, estSlot = 0, selSlot = 0;
          char nomeSlot[64];
          if (!senseacao_sofa_slot(i, &idxSlot, nomeSlot, sizeof nomeSlot, &estSlot, &selSlot))
            continue;
          int col = sIdx % perRow;
          int rowOff = sIdx / perRow;
          addTargetId(TARG_SOFA_PERFIL, nextRow + rowOff, idxSlot,
                      (GfxRect){ bx + (float)col * passoS - sofaRol,
                                 curY + 241.0f + (float)rowOff * 208.0f,
                                 diam, 184.0f },
                      nomeSlot, NULL);
          sIdx++;
        }
        nextRow += (ns + perRow - 1) / perRow;
        if (sIdx == 0) nextRow++;
      } else if (bl->tipo == SENSE_B_TV) {
        int nProp = senseacao_tv_proposta_n();
        if (nProp > 0 && !senseacao_tv_aplicado()) {
          float btnY = curY + tvCartaoY() + 57.0f + (float)nProp * 36.0f;   /* kMHPu */
          float w = pillLarguraTxt(FT_SENSE_TV_APLICAR, 1, 1, 1, 150.0f, 380.0f);
          addTarget(TARG_TV_APLICAR, nextRow++, 0,
                    (GfxRect){ SUI_X + SUI_PAD_X + 24.0f, btnY, w, SUIP_PILL_H }, NULL);
        }
      } else if (bl->tipo == SENSE_B_MIX) {
        // Os chips de tipo ficam acima da grade (curY + 56 vs curY + 116):
        // registrar TARG_MIX_TIPO antes de TARG_MIX_CARD alinha o foco com Y.
        {
          float cx = SUI_X + SUI_PAD_X;
          float cy = curY + 188.0f;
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
          float cardY = curY + 260.0f;
          for (int i = 0; i < show; i++) {
            addTargetId(TARG_MIX_CARD, nextRow, (b << 4) | i,
                        (GfxRect){ bx + (float)i * (cw + gap), cardY, cw, SUI_MIX_POST_H + 76.0f },
                        bl->titulos[i].tipo, bl->titulos[i].imdb);
          }
          nextRow++;
        }
      } else if (bl->tipo == SENSE_B_PERGUNTA) {
        if (perguntaTempo(bl)) {
          /* xenpq: coluna de texto em x+62, mostrador de 396 centrado em
             (859, 328), botoes de 58 a 469 do alto. */
          float cx = SUI_X + 62.0f, dx = SUI_X + 859.0f - 224.0f, dy = curY + 328.0f - 224.0f;
          float by = curY + 469.0f;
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
          /* JJRj8: coluna de texto a esquerda (x+62) e a grade 2x2 de 278 x 184
             a direita (x+578, passo 294 x 200), Pular na coluna. */
          int nov = perguntaNovidade(bl);
          float cx = SUI_X + 62.0f, gx = SUI_X + 578.0f, gy = curY + (nov ? 131.0f : 136.0f);
          int nOpt = bl->nFatos > 4 ? 4 : bl->nFatos;
          if (nov && nOpt == 3) {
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
            addTarget(TARG_PERGUNTA_PULAR, nextRow, 0,
                      nov ? (GfxRect){ cx, curY + 430.0f, w[1] + 15.0f, 54.0f }
                          : (GfxRect){ cx, curY + 469.0f, w[1], 58.0f }, NULL); }
          nextRow++;
        }
      } else if (bl->tipo == SENSE_B_DIAG) {
        /* 3 cartoes de etapa focaveis e a fileira de acoes embaixo */
        int v[30], pz[30], comGrafico = diagChartBarras(bl, v, pz) > 0;
        float cy = curY + diagCartoesY(bl), bx = SUI_X + (comGrafico ? 48.0f : 56.0f);
        float cw = comGrafico ? 435.0f : 349.0f;   /* padeP passo 455 · V0kx8c passo 369 */
        for (int nn = 0; nn < 3; nn++)
          addTargetId(TARG_ACAO_SEC, nextRow, 100 + nn,
                      (GfxRect){ bx + (float)nn * (cw + 20.0f), cy, cw, diagCartaoH(bl) }, NULL, "no");
        nextRow++;
        { float px2 = bx, py2 = cy + diagCartaoH(bl) + (comGrafico ? 24.0f : 31.0f);
          for (int k = 0; k < bl->nFatos; k++) {
            if (strncmp(bl->fatos[k][0], "pill:", 5)) continue;
            const char *tipo = bl->fatos[k][0] + 5;
            float w = diagPilulaW(!strcmp(tipo, "tentar") ? i18n("Tentar de novo") : bl->fatos[k][1]);
            if (!strcmp(tipo, "tentar"))
              addTarget(TARG_TENTAR, nextRow, 0, (GfxRect){ px2, py2, w, 58.0f }, NULL);
            else
              addTargetId(TARG_ACAO_SEC, nextRow, k, (GfxRect){ px2, py2, w, 58.0f }, NULL, tipo);
            px2 += w + 14.0f;
          }
          nextRow++; }
      }
      curY = proximoBlocoY(b, curY);
    }
    targetsBlocoAtual = -1;

    // ------- pilulas da sessao do sofa, depois da grade (W9f8qA) -------
    if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0 &&
        S.resp.blocos[0].tipo == SENSE_B_ACAO &&
        S.resp.blocos[0].acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(&S.resp.blocos[0])) {
      const SenseBloco *bl0 = &S.resp.blocos[0];
      float px = SUI_X + SUI_PAD_X;
      float py = curY;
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
        px += w + 12.0f;
        nCriadas++;
      }
      targetsBlocoAtual = -1;
      if (nCriadas > 0) { nextRow++; curY = py + SUIP_PILL_H; }
    }

    // ------- barra de acoes e paginacao do fundo (interativos) -------
    {
      float py = curY;
      float px = SUI_X + SUI_PAD_X;
      int rowBar = nextRow++;
      int pagTot = senseacao_pagina_total();
      int temBarra = 0;
      if (senseacao_escolha5_ativo() || senseacao_tv_ativo() || senseacao_mix_ativo()) {
        if (pagTot > 1) {
          /* SENSE.md 8: na Escolha 5 a direcao indisponivel some; na TV e no
             Mix ela fica apagada, para a fileira nao andar. */
          int pag = senseacao_pagina_atual(), some = senseacao_escolha5_ativo();
          if (!some || pag > 0) {
            float w = pillLarguraTxt("Anterior", 1, 0, PILL_PAG, 120.0f, 240.0f);
            addTarget(TARG_PAG_ANT, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
            px += w + 12.0f;
          }
          if (!some || pag + 1 < pagTot) {
            float w2 = pillLarguraTxt(SENSE_ROT_PROXIMA, 1, 0, PILL_PAG, 110.0f, 240.0f);
            addTarget(TARG_PAG_PROX, rowBar, 1, (GfxRect){ px, py, w2, SUIP_PILL_H }, NULL);
            px += w2 + 12.0f;
          }
          /* Ltnmh: no Mix o "1 de 2" mora depois da Proxima, com 74 ate o Sortear */
          if (senseacao_mix_ativo()) {
            char pb[32];
            snprintf(pb, sizeof pb, i18n("%d de %d"), pag + 1, pagTot);
            px += (float)txt_largura(TXT_G18M, pb) + 74.0f;
          }
          temBarra = 1;
        }
        if (senseacao_tv_ativo() && senseacao_tv_proposta_n() > 0 && senseacao_tv_aplicado()) {
          if (pagTot > 1) px += 60.0f;   /* ULSpU: Desfazer tudo a 72 da Proxima */
          float w = pillLarguraTxt(FT_SENSE_TV_DESFAZER_TUDO, 1, 1, 1, 150.0f, 380.0f);
          addTarget(TARG_TV_DESFAZER, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          px += w + 12.0f;
          temBarra = 1;
        }
        if (senseacao_escolha5_ativo()) {
          S.pagLabelRect = (GfxRect){ px + (pagTot > 1 ? 2.0f : 0.0f), py, 300.0f, SUIP_PILL_H };
          S.temPagLabel = 2;
        }
        // A Escolha 5 ocupa duas fileiras: o Concluir desce para a do progresso
        if (senseacao_escolha5_ativo()) {
          px = SUI_X + SUI_PAD_X;
          py += 76.0f;   /* QktOE: a fileira do progresso 76 abaixo */
          rowBar = nextRow++;
        }
      }
      if (senseacao_escolha5_ativo()) {
        char finBuf[64];
        int cnt0 = senseacao_escolha5_contagem();
        if (cnt0 == 5) snprintf(finBuf, sizeof finBuf, "%s", i18n(FT_SENSE_ESCOLHA5_CONCLUIR));
        else snprintf(finBuf, sizeof finBuf, i18n("Concluir · %d de 5"), cnt0);
        float w = pillLarguraTxt(finBuf, 0, cnt0 == 5, 1, 130.0f, 340.0f);
        px = SUI_X + SUI_W - SUI_PAD_BASE - w;   /* QktOE, lPgMf: sempre a direita */
        addTarget(TARG_E5_CONCLUIR, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
        px += w + 12.0f;
        temBarra = 1;
      } else if (senseacao_sofa_ativo()) {
        int ativo = (sensesofa_ativo && sensesofa_ativo());
        if (ativo) {
          float w = pillLarguraTxt(FT_SENSE_SOFA_ENCERRAR, 1, 0, 1, 140.0f, 340.0f);
          addTarget(TARG_SOFA_ENCERRAR, rowBar, 9, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          px += w + 12.0f;
        }
        float w;
        {
          char combBuf[80];
          int nSelC = senseacao_sofa_contagem();
          sofaRotuloCombinar(combBuf, sizeof combBuf);
          w = pillLarguraTxt(combBuf, 0, nSelC >= 2, 1, 120.0f, 420.0f);
        }
        addTarget(TARG_SOFA_COMBINAR, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
        px += w + 16.0f;
        temBarra = 1;
      } else if (senseacao_mix_ativo()) {
        int temTit = (S.resp.nBlocos > 0 && S.resp.blocos[0].nTitulos > 0);
        int fixado = senseacao_mix_fixado();
        if (temTit) {
          float w = pillLarguraTxt(SENSE_ROT_SORTEAR, 1, 0, PILL_CHIP, 150.0f, 340.0f);
          addTarget(TARG_MIX_SORTEAR, rowBar, 0, (GfxRect){ px, py, w, SUIP_PILL_H }, NULL);
          px += w + 12.0f;
          float w2 = pillLarguraTxt(fixado ? FT_SENSE_OV_DESFAZER : FT_SENSE_MIX_FIXAR_HOME,
                                    1, 0, PILL_CHIP, 130.0f, 340.0f);
          addTarget(fixado ? TARG_MIX_DESFAZER : TARG_MIX_FIXAR, rowBar, 1,
                    (GfxRect){ px, py, w2, SUIP_PILL_H }, NULL);
          px += w2 + 16.0f;
          temBarra = 1;
        }
      }
      if (temBarra) curY = py + SUIP_PILL_H;
    }

    // Sugestoes de acompanhamento (chips de vidro na linha final)
    if (S.resp.nSugestoes > 0) {
      float cx = SUI_X + SUI_PAD_X;
      float cy = curY;
      int rowS = nextRow++;
      for (int i = 0; i < S.resp.nSugestoes; i++) {
        const char *rotulo = i18n(S.resp.sugestoes[i]);
        float w = pillLarguraTxt(rotulo, 0, 0, PILL_CHIP, 0.0f, 0.0f);
        if (cx + w > SUI_X + SUI_W - SUI_PAD_BASE && cx > SUI_X + SUI_PAD_X + 1.0f) {
          cx = SUI_X + SUI_PAD_X;
          cy += SUIP_PILL_H + 12.0f;
          rowS++;
        }
        addTarget(TARG_SUG_RESP, rowS, i, (GfxRect){ cx, cy, w, SUIP_PILL_H }, rotulo);
        cx += w + 12.0f;
      }
      curY = cy + SUIP_PILL_H;
    }

    S.conteudoFim = curY + S.scrollY;
    { const SenseBloco *b0 = &S.resp.blocos[0];
      GfxRect capa = capaRect();
      float h, pe = folgaPe();
      if (capa.w > 0.0f && capa.y + capa.h + S.scrollY > S.conteudoFim) S.conteudoFim = capa.y + capa.h + S.scrollY;
      if (mixStatusCorpo(b0)) { S.conteudoFim += 47.0f; pe = 46.0f; }   /* D8S0lj */
      h = S.conteudoFim + pe - SUI_Y;
      if (b0->tipo == SENSE_B_SOFA && senseacao_sofa_slot_n() <= 8) h = 539.0f;
      S.stageH = h > SUI_H_MAX ? SUI_H_MAX : h; }
  } else {
    // -------- estado de repouso (vazio / voz) --------
    if (S.est != SENSE_EST_ERRO) {
      if (S.ouvindo) {
        // Ouvindo (unHGa): apenas a ilha de 82 px.
        S.conteudoFim = SUI_BAR_PILL_Y + SUI_BAR_H + 16.0f - SUI_PAD_BOT;
      } else {
        // O7-07 (rfEqe): "Como posso ajudar?" e a grade 2 x 2 de exemplos
        // (546 x 114, passo 561 x 129). OK copia a frase para o campo; enviar
        // e outro OK.
        float cy = SUI_Y + 190.0f - SUI_SOBE;
        for (int i = 0; i < 4; i++)
          addTarget(TARG_SUG_IDLE, 1 + i / 2, i,
                    (GfxRect){ SUI_X + 46.0f + (float)(i % 2) * 561.0f, cy + (float)(i / 2) * 129.0f, 546.0f, 114.0f },
                    i18n(O77_FRASE[i]));
        S.conteudoFim = cy + 129.0f + 114.0f + 8.0f;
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
      /* D8-09: a acao principal; D8-10 (pagina nova): 1a acao de servico ou o paginador */
      for (int i = 0; i < S.nTargs && picked < 0; i++)
        if (sauPagMudou ? S.targs[i].tipo == TARG_RETOMAR_ADDON : sauEhPrimeira(&S.targs[i])) picked = i;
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
    if (picked < 0) {   /* wQKcx: sem acoes, a leitura comeca na Conexao da TV */
      for (int i = 0; i < S.nTargs; i++)
        if (S.targs[i].tipo == TARG_ACAO_SEC && S.targs[i].idx == 100 && !strcmp(S.targs[i].id, "no")) { picked = i; break; }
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

  animarFocoAlvos(dt);
}

static void encerrarSofa(void) {
  if (!senseacao_sofa_encerrar()) return;
  lerMotor();
  S.scrollY = 0.0f;
  S.scrollAlvo = 0.0f;
  S.ultimaGenFoco = 0;
  construirTargets(0.0f);
  garantirFocoValido();
}
static void acionarTarget(int tIdx) {
  if (tIdx < 0 || tIdx >= S.nTargs) return;
  const SuiTarg *t = &S.targs[tIdx];

  if (S.pausa) { SuiTarg alvo = *t; psAcionar(&alvo); return; }
  if (t->tipo == TARG_OVERLAY_RESULTADOS) {
    senseacao_overlay_resultados(S.resp.geracao);
    S.ultimaGenFoco = 0;
    lerMotor();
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
    if (S.daPausa) { S.frase[0] = S.parcial[0] = 0; psIr(SP_RESUMO); return; }
    lerMotor();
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
      lerMotor();
      construirTargets(0.0f);
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_RETOMAR_ADDON) {
    if (t->id[0] && senseacao_retomar_addon(t->id)) {
      lerMotor();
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
        lerMotor();
        S.scrollY = S.scrollAlvo = 0.0f;
        construirTargets(0.0f);
        garantirFocoValido();
        return;
      }
      lerMotor();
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
      } else if (acaoEHero(bl) && bl->nTitulos > 0) {   /* tNHPB: a ficha da obra */
        pedirTitulo(&bl->titulos[0], PED_ABRIR);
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
      lerMotor();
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
      lerMotor();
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
      lerMotor();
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
      lerMotor();
      S.scrollY = 0.0f;
      S.scrollAlvo = 0.0f;
      S.ultimaGenFoco = 0;
      construirTargets(0.0f);
      garantirFocoValido();
    }
    return;
  }
  if (t->tipo == TARG_SOFA_ENCERRAR) { encerrarSofa(); return; }
  if (t->tipo == TARG_TV_APLICAR) {
    senseacao_tv_aplicar();
    lerMotor();
    S.ultimaGenFoco = 0;
    construirTargets(0.0f);
    garantirFocoValido();
    return;
  }
  if (t->tipo == TARG_TV_DESFAZER) {
    senseacao_tv_desfazer_tudo();
    lerMotor();
    S.ultimaGenFoco = 0;
    construirTargets(0.0f);
    garantirFocoValido();
    return;
  }
  if (t->tipo == TARG_MIX_TIPO) {
    int m = t->idx & 0xF;
    if (senseacao_mix_trocar_tipo(m)) {
      lerMotor();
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
        lerMotor();
        S.ultimaGenFoco = S.resp.geracao;
        construirTargets(0.0f);
        garantirFocoValido();
      }
    }
    return;
  }
  if (t->tipo == TARG_MIX_SORTEAR) {
    if (senseacao_mix_sortear_outro()) {
      lerMotor();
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
    lerMotor();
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
    lerMotor();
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
    /* no diagnostico (V0kx8c/padeP) o que se tenta de novo e a reproducao; no
       erro da resposta (xC9fh), a pergunta */
    int diag = 0;
    for (int b = 0; b < S.resp.nBlocos; b++)
      if (S.resp.blocos[b].tipo == SENSE_B_DIAG) { diag = 1; break; }
    if (diag && ((player_aberto && player_aberto()) ||
                 (player_ultimo_titulo && player_ultimo_titulo(NULL, NULL, NULL)))) {
      copiarTxtUi(S.pedTela, sizeof S.pedTela, "tentar");
      senseui_fechar();
      return;
    }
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
    else if (!strcmp(t->id, "saude-tentar") || !strcmp(t->id, "saude-desfazer") || !strncmp(t->id, "saude-df", 8))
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
      lerMotor();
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
          /* com o player aberto a pilula abre a lista de fontes dele */
          if (player_aberto && player_aberto()) {
            copiarTxtUi(S.pedTela, sizeof S.pedTela, "fontes");
            senseui_fechar();
            return;
          }
          submeterFrase(i18n("mostrar outras fontes"));
        }
      }
    }
    /* WKvNe/tNHPB/z0ztCB: as acoes sobre a obra em cena */
    { const SenseBloco *b0 = S.resp.nBlocos > 0 ? &S.resp.blocos[0] : NULL;
      if (b0 && b0->tipo == SENSE_B_ACAO && b0->nTitulos > 0) {
        SenseTitulo st = b0->titulos[0];
        if (!strcmp(t->id, "retomar") || !strcmp(t->id, "inicio")) {
          pedirTitulo(&st, !strcmp(t->id, "inicio") ? PED_INICIO : PED_RETOMAR);
          senseui_fechar();
          return;
        }
        if (!strcmp(t->id, "salvar")) {   /* o voo da capa e a pergunta do destino moram na ilha */
          CatItem ci;
          int idx = st.imdb[0] ? cat_indice_por_imdb(st.imdb) : -1;
          if (idx >= 0 && cat_copiar_item(idx, &ci) && ilhasalvar_perguntar && ilhasalvar_executar) {
            senseui_fechar();
            if (!ilhasalvar_perguntar(&ci, 1)) ilhasalvar_executar(&ci, 1);
          }
          return;
        }
        if (!strcmp(t->id, "avisar")) {
          (void)senseacao_avisar_titulo();
          lerMotor();
          construirTargets(0.0f);
          garantirFocoValido();
          return;
        }
        if (!strcmp(t->id, "parecidos")) {
          char fr[SENSE_FRASE_MAX];
          snprintf(fr, sizeof fr, i18n("Algo parecido com %s"), st.titulo);
          submeterFrase(fr);
          return;
        }
      } }
    /* W9f8qA/G6MdXo: as acoes da sessao do sofa */
    if (!strcmp(t->id, "trocar")) { senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_SOFA }); return; }
    if (!strcmp(t->id, "fechar")) { senseui_fechar(); return; }
    if (!strcmp(t->id, "encerrar")) { encerrarSofa(); return; }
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
    /* UWCYc: leva as mesmas opcoes para a tela Comparar */
    if (t->idx >= 0 && t->idx < S.resp.nSugestoes && !strcmp(S.resp.sugestoes[t->idx], "Abrir no Comparar") &&
        S.resp.nBlocos > 0 && S.resp.blocos[0].tipo == SENSE_B_COMPARAR) {
      const SenseBloco *bc = &S.resp.blocos[0];
      S.pedCompararN = 0;
      for (int i = 0; i < bc->nTitulos && S.pedCompararN < 3; i++)
        if (bc->titulos[i].catIndice >= 0) S.pedCompararIdx[S.pedCompararN++] = bc->titulos[i].catIndice;
      if (S.pedCompararN >= 2) { S.temPedComparar = 1; senseui_fechar(); return; }
    }
    if (t->frase[0] && t->idx >= 0 && t->idx < S.resp.nSugestoes)
      submeterPedido(t->frase, S.resp.sugestoes[t->idx]);
    return;
  }
}

static void registrarAlvoRecorte(int idx, GfxRect r) {
  if (cenaSemAlvos) return;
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
    if (dy > 0) for (int i = 0; i < S.nTargs; i++) if (sauEhPrimeira(&S.targs[i])) { S.foco = i; return; }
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
  if (best >= 0) { S.foco = best; return; }
  if (dy < 0) for (int i = 0; i < S.nTargs; i++) if (S.targs[i].tipo == TARG_INPUT) { S.foco = i; return; }
  senseLimite(dx, dy);
}

// z0ztCB: a primeira pilula da acao bloqueada ("Abrir") e desenhada apagada e
// sem foco; as setas e o ponteiro passam direto por ela.
static int alvoInerte(const SuiTarg *t) {
  const SenseBloco *bl = t->bloco >= 0 && t->bloco < S.resp.nBlocos ? &S.resp.blocos[t->bloco] : NULL;
  return bl && t->tipo == TARG_ACAO_SEC && bl->tipo == SENSE_B_ACAO && bl->acaoBloqueada && t->idx == primeiroPillIdx(bl);
}

static void moverFocoVertical(int dir) {
  if (S.nTargs < 2) { senseLimite(0, dir); return; }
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
    if (alvoInerte(&S.targs[i])) continue;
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
  } else senseLimite(0, dir);
}

static void moverFocoHorizontal(int dir) {
  if (S.nTargs < 2) { senseLimite(dir, 0); return; }
  garantirFocoValido();
  if (cenaSaude()) { sauMover(dir, 0); return; }
  for (int i = S.foco + dir; i >= 0 && i < S.nTargs; i += dir)
    if (!alvoInerte(&S.targs[i])) { S.foco = i; return; }
  senseLimite(dir, 0);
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
  if (S.pausa && psEvento(e)) return;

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
    if (voltarDock && !ajustes_animacoes_reduzidas()) S.alpha = 0;   // reduzido: dissolve sobre a Dock
    return;
  }

  if (k == SDLK_BACKSPACE && S.frase[0]) {
    if (S.est != SENSE_EST_PENSANDO && !S.overlay) apagarUltimoCharUtf8(S.frase);
    return;
  }

  if (nv_tecla_voltar(e)) {
    if (S.daPausa && S.est != SENSE_EST_PENSANDO) {
      /* a resposta nasceu do resumo da pausa: Voltar devolve a ele */
      if (e->key.repeat) return;
      pararVozSeAtiva();
      S.frase[0] = S.parcial[0] = 0;
      psIr(SP_RESUMO);
    } else {
      /* D8-08 (G175v): o pedido que nasceu na Dock volta a Dock com a frase;
         a resposta continua reabrivel pela ilha */
      voltarDock = daDock && S.aberta;
      recolhida = S.est == SENSE_EST_PENSANDO || S.est == SENSE_EST_PRONTO || S.est == SENSE_EST_ERRO;
      duracaoA = recolhida ? .36f : .24f;
      senseui_fechar();
      if (voltarDock && !ajustes_animacoes_reduzidas()) S.alpha = 0;   // reduzido: dissolve sobre a Dock
    }
    return;
  }

  // O7-01: no mostrador <- / -> mexem no rascunho (sem dar a volta), Baixo
  // vai a Pular; dos botoes Cima volta ao mostrador.
  { SuiTargTipo ft = (S.foco >= 0 && S.foco < S.nTargs) ? S.targs[S.foco].tipo : TARG_NENHUM;
    if (cenaTempo() && ft == TARG_DIAL) {
      if (k == SDLK_LEFT || k == SDLK_RIGHT) {
        int antes = dialMin;
        dialDefinir(dialMin + (k == SDLK_RIGHT ? 15 : -15));
        if (dialMin == antes) senseLimite(k == SDLK_RIGHT ? 1 : -1, 0);
        return;
      }
      if (k == SDLK_DOWN) { for (int i = 0; i < S.nTargs; i++) if (S.targs[i].tipo == TARG_PERGUNTA_PULAR) S.foco = i; return; }
      if (k == SDLK_UP) { senseLimite(0, -1); return; }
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
  verificarTrocaPerfilSessao(1);
  senseacao_diag_amostrar(agora);   /* O7-05: o historico existe antes da pergunta */
  int red = ajustes_animacoes_reduzidas();
  float alvoA = S.aberta ? 1.0f : 0.0f;
  // Com a forma parada (Dock, reduzido): progresso linear no tempo (relogio do
  // quadro); a curva entra no desenho. Interromper parte do valor atual, sem enfileirar.
  /* atualizacao 15/12 §3: no reduzido, I1/I2 (recolher na ilha 360 /
     reabrir dela 480) dissolvem em 120 ms; o resto segue nos 200 ms. */
  { float step = dt / (red ? (duracaoA > .25f ? .12f : .20f) : duracaoA);
    (void)alvoA;
    formaPasso(dt, red);
    float forma = anim_clamp(formaP, 0.0f, 1.0f);
    int solta = red || daDock || escutaCompacta();   // a escuta e a pilula do relogio: guarda a velocidade dela
    if (S.aberta) S.alpha = solta || forma >= 0.999f ? fminf(1.0f, S.alpha + step) : fmaxf(S.alpha, forma);
    else S.alpha = solta ? fmaxf(0.0f, S.alpha - step) : fminf(S.alpha, forma); }
  if (S.aberta && S.alpha > 0.999f) S.alpha = 1.0f;
  if (!S.aberta && S.alpha < 0.01f) {
    S.alpha = 0.0f;
    S.dotAlpha = 0.0f;
    S.palcoW = S.veu = 0.0f;
    S.cenaId = 0;
    cenaSaiA = cenaSegura = 0.0f;
    formaP = formaV = 0.0f; formaAbre = 0;
    liberarMinis();
    return;
  }

  if (!red)
    S.auroraFase += dt * 1.4f;

  /* A rede caiu ou voltou com a Saude aberta: a lista se refaz sozinha. */
  { static unsigned vista;
    unsigned seq = rede_saude_seq ? rede_saude_seq() : 0u;
    if (seq != vista && S.aberta && cenaSaude() && senseacao_saude_atualizar) senseacao_saude_atualizar();
    vista = seq; }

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
  lerMotor();
  if (S.daPausa && pausao_segurar_ambiente) pausao_segurar_ambiente(agora);
  if (S.pausa) psPasso(dt, agora);
#ifdef NV_SHOT_HOOKS
  if (shotRespFixaAtiva && !S.pausa && S.est != SENSE_EST_PRONTO) {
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

  S.scrollY = anim_mola2_reduzida(&S.scrollV, S.scrollY, S.scrollAlvo, dt, NV_MOLA2_SCROLL, red);
  anim_borda_passo(&bordaX, dt, red);
  anim_borda_passo(&bordaY, dt, red);
  construirTargets(dt);

  // TRANSICAO CONTINUA (o1-anim): o palco e um so e muda de tamanho por mola,
  // ancorado no canto direito; o conteudo novo entra por cima. Reduzido: troca
  // sem deslocamento, so a opacidade.
  { float w = SUI_W, h = S.stageH > 8.0f ? S.stageH : 220.0f;
    uint32_t id = (uint32_t)S.est * 131071u + (uint32_t)S.resp.geracao * 31u + (uint32_t)senseacao_pagina_atual() + (uint32_t)S.overlay * 65537u + (S.ouvindo ? 524287u : 0u);
    if (S.pausa) id = psCenaId();
    if (S.est != SENSE_EST_PENSANDO || !S.cenaId) cenaSegura = 0.0f;
    else if (cenaSegura > 0.0f) {   /* passo da guiada: nada de palco vazio no meio */
      cenaSegura = fmaxf(0.0f, cenaSegura - dt);
      id = S.cenaId;
      w = S.palcoW; h = S.palcoH;
    }
    if (palcoTroca < 1.0f) palcoTroca = fminf(1.0f, palcoTroca + dt * 1000.0f / (float)NV_MOTION_FADE_REDUCED_MS);
    if (red && palcoTroca >= 1.0f && S.palcoW >= 1.0f && S.alpha >= 0.05f &&
        (fabsf(w - S.palcoW) > 1.0f || fabsf(h - S.palcoH) > 1.0f)) {
      palcoDe = (GfxRect){ 1872.0f - S.palcoW, SUI_Y, S.palcoW, S.palcoH };
      palcoTroca = 0.0f; palcoComCena = S.cenaId && id != S.cenaId;
    }
    if (red || S.palcoW < 1.0f || S.alpha < 0.05f) { S.palcoW = w; S.palcoH = h; S.palcoVW = S.palcoVH = 0.0f; }
    else {
      S.palcoW = anim_mola2(&S.palcoVW, S.palcoW, w, dt, NV_MOTION_GLIDE_W);
      S.palcoH = anim_mola2(&S.palcoVH, S.palcoH, h, dt, NV_MOTION_GLIDE_W);
    }
    if (id != S.cenaId) {
      if (!S.cenaId || S.alpha <= 0.05f) { S.cenaT = 1.0f; cenaSaiA = 0.0f; }
      else {
        if (cenaSaiA <= 0.0f && S.cenaT > 0.05f) {   /* trocar no meio parte do alfa de agora */
          float u = S.cenaT;
          cenaVelha = cenaAntes;
          memcpy(cenaVelhaPs, cenaAntesPs, sizeof cenaVelhaPs);
          cenaSaiA = u * u * (3.0f - 2.0f * u);
        }
        S.cenaT = 0.0f;
        /* resposta nova: as pecas sobem em sequencia. Pagina e passo da guiada so trocam. */
        if (!red && S.est == SENSE_EST_PRONTO && S.resp.geracao != respGer && !cenaGuiada()) respT0 = 0.05f;
      }
      if (S.est == SENSE_EST_PRONTO) respGer = S.resp.geracao;
      S.cenaId = id;
    }
    { float sai = red ? NV_MOTION_FADE_REDUCED_MS * 0.5f : CENA_SAI_MS;
      float entra = red ? NV_MOTION_FADE_REDUCED_MS * 0.65f : CENA_ENTRA_MS;
      if (cenaSaiA > 0.0f) cenaSaiA = fmaxf(0.0f, cenaSaiA - dt * 1000.0f / sai);
      if (cenaSaiA <= 0.3f) S.cenaT = fminf(1.0f, S.cenaT + dt * 1000.0f / entra); }
    { float alvo = palcoTipo() == PALCO_RESPOSTA ? 0.94f : 0.854f;
      S.veu = red || S.veu <= 0.0f ? alvo : anim_mola(S.veu, alvo, dt, NV_MOTION_VEIL_K); } }
  // Guardada no fim do passo: a tecla do proximo quadro ja pode mudar a resposta.
  if (S.cenaId && S.alpha > 0.05f && cenaSaiA <= 0.0f && cenaSegura <= 0.0f) {
    cenaAntes = S;
    psEstados(&cenaAntesPs[0], &cenaAntesPs[1]);
  }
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
      int st = tvStatus(bl);
      if (st == TV_ST_DESFEITO) return 3;
      /* lNeHX: conflito fica com a marca simples; TX63f: falha ao gravar, selo vermelho */
      if (st == TV_ST_CONFLITO) return 0;
      if (st == TV_ST_FALHA) return 2;
      if (senseacao_tv_aplicado()) return 1;
    } else if (bl->tipo == SENSE_B_MIX && senseacao_mix_fixado()) {
      return 1;
    }
  }
  return 0;
}

// Lavagem O1-M1: assada num alvo pequeno (passes <= 2), recortada dentro do palco sem vazar 1 px.
// SUPERFICIES DO PALCO (pranchas do Fluxo 04, export de 22/12/2026). Sao
// quatro, medidas ponto a ponto nas pranchas:
//   RESPOSTA  O2/O3   degrade diagonal azul -> quase preto -> violeta
//   PACOTE    O4..O6  degrade vertical + seda violeta nos 300 px de cima
//   GUIA      O7      o mesmo degrade vertical, liso
//   SAUDE     D8      quase preto + fluxo do Sense nos 238 px de cima
// O que e caro (diagonal, seda, fluxo) e assado num alvo pequeno e volta como
// UM quad; a seda viva refaz o alvo a cada 66 ms, a parada uma vez so.
static unsigned corPx(int r, int g, int b, float a) {
  if (a < 0.0f) a = 0.0f;
  if (a > 1.0f) a = 1.0f;
  return ((unsigned)r << 24) | ((unsigned)g << 16) | ((unsigned)b << 8) | (unsigned)(a * 255.0f + 0.5f);
}
// UM SO MATERIAL (SENSE.md 3, 23/12): grafite do alto #1A1B1F a base #0F1012, o
// veu de 300 px com a dobra colorida nos 760 px da direita e o fio de 6 %, em
// Vidro e em Solido. Feito, desfeito e erro nao tingem o palco. O veu e assado
// no miniquadro na largura final: a mola so estica o quad.
static void desenharPalco(GfxRect st, float a) {
  static const float POS[3] = { 0.0f, 0.22f, 1.0f };
  const unsigned cor[3] = { corPx(26, 27, 31, a), corPx(19, 20, 23, a), corPx(15, 16, 18, a) };
  const int mw = 640, mh = 360;
  int red = ajustes_animacoes_reduzidas();
  float raio = palcoRaio(), rn = normR(raio, st.h), faixa = st.h < 300.0f ? st.h : 300.0f, larg = SUI_W;
  int passo = red ? 0 : (int)(S.auroraFase * 11.0f);
  GfxRecorteAnt ant;
  gfx_sombra_caixa(st, raio, 0.0f, 20.0f, 60.0f, corPx(0, 0, 0, 0.40f * a));
  gfx_degrade(st, raio, 0, 3, POS, cor);
  S.washPasses = 1;
  ant = gfx_recorte_dentro(st.x, st.y, st.w, faixa);
  if (!gfx_mini_ativo() && gfx_mini_alvo(&lavagem, mw, mh)) {
    if (lavagemPasso != passo || lavagemModo != (int)larg || lavagemRed != red) {
      gfx_mini_comecar(&lavagem, 0.0f, 0.0f, (float)mw / larg);
      gfx_sense_material((GfxRect){ 0.0f, 0.0f, larg, 300.0f }, 0.0f, GFX_SM_PAINEL, red ? 1.0f : 0.0f, larg, 0.0f, 1.0f);
      gfx_mini_terminar();
      lavagemPasso = passo; lavagemModo = (int)larg; lavagemRed = red;
    }
    /* Palco baixo (Ouvindo): a luz vai ate a base dele e segue os quatro cantos. */
    { float alt = st.w * (float)mh / (float)mw;
      GfxRect r = { st.x, st.y, st.w, st.h < alt ? st.h : alt };
      gfx_mini_desenhar_topo(&lavagem, r, r.h / alt, raio, a); }
  } else gfx_sense_material((GfxRect){ st.x, st.y, st.w, 300.0f }, raio, GFX_SM_PAINEL, red ? 1.0f : 0.0f, st.w, 0.0f, a);
  gfx_recorte_voltar(ant);
  anelTok(st, rn, 1.0f, NV_C_GLASS_SEG, a);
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
  /* a marca das pranchas: estrela de 4 pontas vazada num disco azul-claro */
  if (gfx_sense_fluxo(r, r.h * 0.5f, 0.0f, 5, a)) return;
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), a);
  { float k = r.w * 0.62f;
    gfx_icone((GfxRect){ r.x + (r.w - k) * 0.5f, r.y + (r.h - k) * 0.5f, k, k }, "aj_sparkle",
              GFX_TOK_RGB(NV_C_HOME21_C_1B223A), a); }
}
#define TINTA_FALA  246, 248, 255   /* manchetes #F6F8FF */
#define TINTA_CORPO 216, 216, 215   /* glass-fg a 88 % sobre o palco */
#define TINTA_APOIO 194, 206, 227   /* apoio azulado das cenas O4..O7 */
#define TINTA_CIANO 156, 223, 251   /* selecao e nota (No sofa, Nota) */
// Texto com o centro da caixa-alta em `yc` — a medida lida nas pranchas.
static float txtC(TxtEstilo est, const char *s, int cr, int cg, int cb, float x, float yc, float larg, float a) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  /* linha branca tingida: a tinta que muda com o foco nao gera textura por passo */
  l = txt_linha_corta_bruta(est, s, 255, 255, 255, 255, larg);
  txt_desenhar_tom(l, x, yc - (float)l.h * 0.5f, (float)cr / 255.0f, (float)cg / 255.0f, (float)cb / 255.0f, a);
  return (float)l.w;
}
// Manchete de 40 e 48: as pranchas fecham o entreletra em 2 % do corpo. Uma
// textura so por linha (txt_tracking); sem caber, volta ao corte com reticencias.
#define TRK_TITULO -0.8f
static int temTracking(TxtEstilo est) { return est == TXT_SENSE_40 || est == TXT_SENSE_48 || est == TXT_SENSE_56; }
static float tituloLarg(TxtEstilo est, const char *s) {
  /* medida sincrona: a de txt_tracking vale 0 enquanto a textura nao sai */
  float w = (float)txt_largura(est, s);
  if (temTracking(est)) for (const char *p = s; *p; p++) if ((*p & 0xC0) != 0x80) w += TRK_TITULO;
  return w;
}
static float tituloC(TxtEstilo est, const char *s, float x, float yc, float larg, float a) {
  float w;
  if (!s || !s[0]) return 0.0f;
  if (!temTracking(est) || (w = tituloLarg(est, s)) > larg) return txtC(est, s, TINTA_FALA, x, yc, larg, a);
  { int corpo = 40, peso = 0;
    txt_estilo_medidas(est, &corpo, &peso);
    txt_tracking(est, s, TINTA_FALA, x, yc - (float)corpo * 0.605f, a, TRK_TITULO); }
  return w;
}
// Manchete em bloco com o tracking das pranchas: a quebra e medida uma vez por
// texto e guardada, porque txt_bloco_corta nao conhece tracking. Com alfa zero
// so conta as linhas.
static int blocoTit(TxtEstilo est, const char *s, float x, float yc, float larg, float leading, float a, int maxL) {
  static struct { TxtEstilo est; int maxL, n; float larg; uint64_t uso; char s[200], l[3][200]; } C[4];
  static uint64_t relogio;
  int k = -1, velho = 0;
  if (!s || !s[0]) return 0;
  if (maxL > 3) maxL = 3;
  for (int i = 0; i < 4; i++) {
    if (C[i].n > 0 && C[i].est == est && C[i].maxL == maxL && C[i].larg == larg && !strcmp(C[i].s, s)) { k = i; break; }
    if (C[i].uso < C[velho].uso) velho = i;
  }
  if (k < 0) {
    const char *p = s;
    k = velho;
    memset(&C[k], 0, sizeof C[k]);
    C[k].est = est; C[k].maxL = maxL; C[k].larg = larg;
    copiarTxtUi(C[k].s, sizeof C[k].s, s);
    while (*p && C[k].n < maxL) {
      char *l = C[k].l[C[k].n];
      size_t cabe = 0, i = 0;
      while (*p == ' ') p++;
      if (!*p) break;
      if (C[k].n == maxL - 1 && !strchr(p, '\n')) { copiarTxtUi(l, 200, p); C[k].n++; break; }   /* a ultima corta com reticencias */
      for (;;) {
        while (p[i] && p[i] != ' ' && p[i] != '\n') i++;
        if (i >= 199) break;
        memcpy(l, p, i); l[i] = 0;
        if (cabe && tituloLarg(est, l) > larg) break;
        cabe = i;
        if (p[i] != ' ') break;
        i++;
      }
      if (!cabe) cabe = i < 199 ? i : 199;
      memcpy(l, p, cabe); l[cabe] = 0;
      p += cabe;
      if (*p == '\n') p++;
      C[k].n++;
    }
  }
  C[k].uso = ++relogio;
  if (a > 0.0f)
    for (int i = 0; i < C[k].n; i++) tituloC(est, C[k].l[i], x, yc + (float)i * leading, larg, a);
  return C[k].n;
}
// Bloco: a PRIMEIRA linha centrada em `yc`. Devolve o numero de linhas.
static int blocoC(TxtEstilo est, const char *s, int cr, int cg, int cb, float x, float yc, float larg,
                  float leading, float a, int maxL) {
  int corpo = 20, peso = 0;
  float h;
  if (!s || !s[0]) return 0;
  txt_estilo_medidas(est, &corpo, &peso);
  h = txt_bloco_corta_bruto(est, s, cr, cg, cb, x, yc - (float)corpo * 0.605f, larg, leading, a, maxL);
  return (int)(h / leading + 0.5f);
}
static int acaoTemPartSessao(const SenseBloco *bl);
static int sofaSessaoCena(void) {
  return S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 1 && S.resp.blocos[0].tipo == SENSE_B_ACAO &&
         S.resp.blocos[0].acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(&S.resp.blocos[0]);
}
// Cartaz das pranchas: raio 18, fio claro de 1 em repouso; no foco, tamanho (alvoIni,
// de quem chama) e sombra. O aro branco colado na borda so com "Contorno do vidro".
static void cartaz(const char *poster, GLuint tex, GfxRect r, float raio, float esp, float foco, float a) {
  float rn = normR(raio, r.h), f = foco > 1.0f ? 1.0f : foco < 0.0f ? 0.0f : foco;
  (void)poster;
  if (f > 0.01f) gfx_sombra_caixa(r, raio, 0.0f, 12.0f, 28.0f, corPx(0, 0, 0, 0.42f * f * a));
  /* arte cheia: o GFX_CARD escurece 20 % sem foco e as pranchas nao */
  if (tex) gfx_rect(r, tex, GFX_ARTE_M6, 0.0f, 0.0f, 0.0f, rn, 1.0f, 1, 1, a);
  else corTok(r, rn, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_INFO, a);
  gfx_anel(r, rn, 1.0f, 1, 1, 1, 0.12f * (1.0f - f) * a);
  if (f > 0.01f && ajustes_vidro_contorno()) gfx_anel_fora(r, rn, -2.0f, esp, 1, 1, 1, f * a);
}
enum { LEG_RESPOSTA = 0, LEG_SOFA, LEG_MIX, LEG_JANELA, LEG_GUIADA };
static void desenharPosterGrade(const SenseTitulo *st, GfxRect r, float foco, float a, int leg) {
  /* legenda por cena: corpo do titulo, entrelinha, primeira linha, meta */
  static const struct { TxtEstilo tit, meta; float y, lh, dm, lhm; int nMeta; } LG[5] = {
    { TXT_PAPEL_BODY_L, TXT_SENSE_17M, 22.0f, 25.0f, 33.0f, 22.0f, 1 },   /* PHXXT */
    { TXT_PAPEL_BODY_L, TXT_G18M,      23.0f, 25.0f, 33.0f, 22.0f, 2 },   /* W9f8qA */
    { TXT_PAPEL_BODY_L, TXT_G18M,      22.0f, 25.0f, 34.0f, 22.0f, 1 },   /* Ltnmh */
    { TXT_PAPEL_BODY_L, TXT_G18M,      22.0f, 25.0f, 33.0f, 22.0f, 2 },   /* HIAFt */
    { TXT_PAPEL_BODY,   TXT_G18M,      20.0f, 24.0f, 30.0f, 22.0f, 1 },   /* SfyXN */
  };
  GfxRect img = { r.x, r.y, r.w, r.h - SUIP_LABEL_H };
  GLuint tex = st->poster[0] ? texturaPosterSense(st, img.w) : 0;
  const char *sub = st->motivo[0] ? st->motivo : (st->ano[0] ? st->ano : "");
  int semDuracao = leg == LEG_JANELA && minutosDe(st) <= 0;
  float y = img.y + img.h + LG[leg].y;
  int duas = leg != LEG_RESPOSTA && (float)txt_largura(LG[leg].tit, st->titulo) > r.w - 8.0f;
  { int i = 0;
    while (i < S.nTargs && (S.targs[i].r.x != r.x || S.targs[i].r.y != r.y || S.targs[i].tipo == TARG_INPUT)) i++;
    GfxTransforma tr = alvoPose(i, img, NV_FOCUS_SCALE);
    cartaz(st->poster, tex, img, 18.0f, leg == LEG_GUIADA ? 3.0f : 4.0f, foco, a * (semDuracao && foco < 0.5f ? 0.62f : 1.0f));
    gfx_transforma_por(tr);
    // A legenda desce com a borda do cartaz que cresce.
    if (i < S.nTargs && !anim_politica_reduzida && !ajustes_animacoes_reduzidas()) y += img.h * 0.5f * (NV_FOCUS_SCALE - 1.0f) * S.alvoForma[i]; }
  if (duas) {
    blocoC(LG[leg].tit, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), r.x, y, r.w - 8.0f, LG[leg].lh, a, 2);
    y += LG[leg].lh;
  } else txtC(LG[leg].tit, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), r.x, y, r.w - 4.0f, a);
  if (!sub[0]) return;
  y += LG[leg].dm;
  if (leg == LEG_JANELA && !semDuracao) blocoC(LG[leg].meta, sub, 185, 221, 251, r.x, y, r.w - 4.0f, LG[leg].lhm, a, 2);
  else if (LG[leg].nMeta > 1) blocoC(LG[leg].meta, sub, TINTA_APOIO, r.x, y, r.w - 4.0f, LG[leg].lhm, a, 2);
  else if (leg == LEG_RESPOSTA) txtC(LG[leg].meta, sub, TINTA_CORPO, r.x, y, r.w - 4.0f, a);
  else txtC(LG[leg].meta, sub, TINTA_APOIO, r.x, y, r.w - 4.0f, a);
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
  if (strstr(l, "start") || strstr(l, "inicio") || strstr(l, "in\xc3\xad" "cio")) return "aj_rotate-ccw";
  if (strstr(l, "alert") || strstr(l, "avis") || strstr(l, "lembr")) return "aj_bell";
  if (strstr(l, "similar") || strstr(l, "parecid")) return "@sense";
  if (strstr(l, "undo") || strstr(l, "desfazer")) return "aj_undo-2";
  if (strstr(l, "trocar perfis") || strstr(l, "switch profiles")) return "aj_users";
  if (strstr(l, "end session") || strstr(l, "encerrar")) return "aj_log-out";
  if (strstr(l, "couch") || strstr(l, "sof")) return "aj_users";
  if (strstr(l, "close") || strstr(l, "fechar")) return "aj_x";
  if (strstr(l, "try again") || strstr(l, "tentar")) return "aj_rotate-cw";
  return NULL;
}
// Pilula das pranchas (23/12): repouso em branco 6 % (solido: $solid-chip) com
// fio de 7 %, tambem na acao primaria; foco = papel claro com sombra e tinta
// #101827. Sem azul nem lilas em selecao e foco (SENSE.md 3).
static void pilulaFundo(GfxRect r, float fo, float a) {
  if (fo > 0.01f) gfx_sombra_caixa(r, r.h * 0.5f, 0.0f, 10.0f, 24.0f, corPx(0, 0, 0, 0.34f * fo * a));
  if (ajustes_vidro()) gfx_cor(r, 0.5f, 1, 1, 1, 0.063f * (1.0f - fo) * a);
  else corTok(r, 0.5f, NV_C_SOLID_CHIP, (1.0f - fo) * a);
  gfx_anel(r, 0.5f, 1.0f, 1, 1, 1, 0.07f * (1.0f - fo) * a);
  if (fo > 0.01f) {
    gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F8FAFF), fo * a);
    if (ajustes_vidro_contorno()) gfx_anel_fora(r, 0.5f, 3.0f, 2.0f, 1, 1, 1, 0.92f * fo * a);
  }
}
static int tintaMix(int de, int para, float f);
static void desenharPilhaVidroIco(GfxRect r, const char *rotulo, int ehChaveI18n,
                                  float foco, float a, int primaria, int brilho,
                                  const char *icone) {
  float fo = foco > 1.0f ? 1.0f : (foco < 0.0f ? 0.0f : foco);
  int marca = brilho || (icone && !strcmp(icone, "@sense"));
  int temIco = marca || (icone && icone[0]);
  int tr = tintaMix(255, 16, fo), tg = tintaMix(255, 24, fo), tb = tintaMix(255, 39, fo);
  GfxTransforma pose = alvoIni(r);
  pilulaFundo(r, fo, a);
  if (!rotulo || !rotulo[0]) { gfx_transforma_por(pose); return; }
  { TxtEstilo est = primaria ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L;
    float maxW = r.w - (temIco ? 72.0f : 32.0f), k = 20.0f;
    TxtLinha tl;
    float x;
    if (maxW < 16.0f) maxW = 16.0f;
    tl = ehChaveI18n ? txt_linha_corta(est, rotulo, 255, 255, 255, 255, maxW)
                     : txt_linha_corta_bruta(est, rotulo, 255, 255, 255, 255, maxW);
    x = r.x + (r.w - (float)tl.w) * 0.5f;
    if (temIco) {   /* a sobra diz a familia da pilula (ver pillLarguraTxt) */
      float sobra = r.w - (float)tl.w;
      GfxRect ir;
      if (sobra >= 82.0f) k = 22.0f;
      ir = (GfxRect){ (float)(int)(r.x + (sobra >= 82.0f ? 22.0f : 24.0f)), (float)(int)(r.y + (r.h - k) * 0.5f), k, k };
      if (marca) marcaSense((GfxRect){ ir.x + (k - 20.0f) * 0.5f, ir.y + (k - 20.0f) * 0.5f, 20.0f, 20.0f }, a);
      else gfx_icone(ir, icone, (float)tr / 255.0f, (float)tg / 255.0f, (float)tb / 255.0f, a);
      x = r.x + (sobra < 79.0f ? 54.0f : 56.0f);
    }
    txt_desenhar_tom(tl, x, r.y + (r.h - (float)tl.h) * 0.5f,
                     (float)tr / 255.0f, (float)tg / 255.0f, (float)tb / 255.0f, a); }
  gfx_transforma_por(pose);
}

static void desenharPilhaVidro(GfxRect r, const char *rotulo, int ehChaveI18n,
                               float foco, float a, int primaria, int brilho) {
  desenharPilhaVidroIco(r, rotulo, ehChaveI18n, foco, a, primaria, brilho, NULL);
}

// Chrome da direita: ajustes do Sense, relogio e avatar (seta de recolher fica
// integrada na propria pilula da frase, como nos refs).
static void avatarSense(int indice, const char *nome, GfxRect av, TxtEstilo est, float a);
// O rosto da capsula do relogio: o MESMO disco de todas as telas, para a pilula
// da Home virar a barra do Sense sem trocar de avatar no caminho.
static void avatarRelogio(float dir, float yc, float a) {
  const ContaPerfil *cp;
  if (menu_avatar_d21) { menu_avatar_d21(dir - REL_AV, yc - REL_AV * 0.5f, REL_AV, a); return; }
  cp = perfis_item_ativo();
  avatarSense(cp ? cp->indice : 0, cp && cp->nome[0] ? cp->nome : "M", (GfxRect){ dir - REL_AV, yc - REL_AV * 0.5f, REL_AV, REL_AV },
              TXT_PAPEL_CAPTION_STRONG, a);
}
static void horaBarra(char *hora, size_t cap) {
  time_t agoraSeg = time(NULL);
  struct tm tmv;
  copiarTxtUi(hora, cap, "20:14");
#ifdef NV_SHOT_HOOKS
  if (S.shotHoraFixa[0]) { copiarTxtUi(hora, cap, S.shotHoraFixa); return; }
#endif
#if defined(_WIN32)
  if (localtime_s(&tmv, &agoraSeg) == 0) snprintf(hora, cap, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
#else
  if (localtime_r(&agoraSeg, &tmv)) snprintf(hora, cap, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
#endif
}
static void desenharChromeDireita(float a) {
  /* a capsula do relogio (relogiocap.h) no canto do palco; ajustes antes dela */
  float cy = SUI_BAR_PILL_Y + SUI_BAR_H * 0.5f, dir = SUI_X + SUI_W;
  gfx_icone((GfxRect){ dir - SUI_BAR_DIR + 25.0f, cy - 11.0f, 22.0f, 22.0f }, "aj_sliders-horizontal", GFX_TOK_RGB(NV_C_GLASS_FG), 0.66f * a);
  { char hora[8];
    horaBarra(hora, sizeof hora);
    rel_so_hora(dir - REL_PAD - REL_COLA, cy, hora, a); }
  rel_fio(dir - REL_PAD - REL_AV - REL_GAP - 1.0f, cy, a);
  avatarRelogio(dir - REL_PAD, cy, a);
}

// O campo do pedido (V8v4O): vidro neutro com o azul leve a esquerda. A luz viva
// so entra Ouvindo e Pensando; em foco o campo vira papel (rfEqe).
static void barraFundo(GfxRect r, float f, float a) {
  float raio = r.h * 0.5f, stl = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f;
  if (S.est == SENSE_EST_PENSANDO || S.ouvindo) {
    gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_091020), 0.55f * a);
    if (S.ouvindo) gfx_sense_material(r, raio, GFX_SM_RIM, stl, 1.0f, 0, a);
    else gfx_sense_material(r, raio, GFX_SM_FLUIDO, stl, 0, 0, a);
    return;
  }
  { static const float POS[3] = { 0.0f, 0.22f, 0.50f };
    const unsigned cor[3] = { corPx(127, 155, 255, 0.22f * (1.0f - f) * a), corPx(160, 139, 255, 0.08f * (1.0f - f) * a), corPx(160, 139, 255, 0.0f) };
    gfx_cor(r, 0.5f, 1, 1, 1, 0.04f * (1.0f - f) * a);
    gfx_degrade(r, raio, 1, 3, POS, cor);
    gfx_anel(r, 0.5f, 1.0f, 1, 1, 1, 0.07f * (1.0f - f) * a); }
  if (f > 0.01f) gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F8FAFF), f * a);
}
static int tintaMix(int de, int para, float f);
static void desenharPilhaFrase(float a, Uint32 agora) {
  float pw = S.palcoW > 1.0f ? S.palcoW : SUI_W, rec = barraRecuo(), f = 0.0f;
  GfxRect r = { 1872.0f - pw + rec, SUI_BAR_PILL_Y, pw - rec - SUI_BAR_DIR, SUI_BAR_H };
  float cy = r.y + r.h * 0.5f;
  int washEst = senseWashEstado();
  (void)agora;
  if (!S.ouvindo && S.est != SENSE_EST_PENSANDO)
    for (int i = 0; i < S.nTargs; i++) if (S.targs[i].tipo == TARG_INPUT) { f = S.animTarg[i]; break; }
  f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
  barraFundo(r, f, a);
  if (f > 0.01f && ajustes_vidro_contorno()) gfx_anel_fora(r, 0.5f, 3.0f, 2.0f, 1, 1, 1, 0.92f * f * a);

  /* marca de 28; com estado (feito, erro, desfeito) ela encolhe para 20 dentro
     de um aro de 34 e ganha o selo de 20 no canto (G6MdXo, D8S0lj, s9twd) */
  if (!washEst || palcoTipo() == PALCO_RESPOSTA) marcaSense((GfxRect){ r.x + 10.0f, cy - 14.0f, 28.0f, 28.0f }, a);
  else {
    unsigned tok = washEst == 1 ? NV_C_GREEN : washEst == 2 ? NV_C_STATUS_RED : NV_C_AMBER;
    const char *ico = washEst == 1 ? "aj_check" : washEst == 2 ? "aj_minus" : "aj_undo-2";
    GfxRect aro = { r.x + 8.0f, cy - 17.0f, 34.0f, 34.0f }, selo = { r.x + 26.0f, cy, 20.0f, 20.0f };
    gfx_anel(aro, 0.5f, 2.0f, GFX_TOK_RGB(tok), 0.92f * a);
    marcaSense((GfxRect){ aro.x + 7.0f, aro.y + 7.0f, 20.0f, 20.0f }, a);
    gfx_cor((GfxRect){ selo.x - 2.0f, selo.y - 2.0f, 24.0f, 24.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), a);
    gfx_cor(selo, 0.5f, GFX_TOK_RGB(tok), a);
    gfx_icone((GfxRect){ selo.x + 4.0f, selo.y + 4.0f, 12.0f, 12.0f }, ico, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
  }

  { const char *visTexto = S.frase[0] && S.pausa <= SP_RESUMO ? S.frase : S.pausa ? psCampo() : (S.parcial[0] ? S.parcial : NULL);
    float textX = r.x + (washEst && palcoTipo() != PALCO_RESPOSTA ? 54.0f : 48.0f), textMaxW = r.x + r.w - 52.0f - textX;
    if (visTexto) txtC(TXT_PAPEL_BODY_L, visTexto, tintaMix(246, 16, f), tintaMix(249, 24, f), tintaMix(255, 39, f), textX, cy, textMaxW, a);
    else txtC(TXT_PAPEL_BODY_L, S.ouvindo ? i18n(FT_SENSE_OV_OUVINDO) : i18n("Pergunte ao Sense ou peça uma ação"),
              tintaMix(243, 16, f), tintaMix(242, 24, f), tintaMix(239, 39, f), textX, cy, textMaxW, a);
    /* enviar (icone de 20, centro a 28 da ponta); apagado com o campo vazio. Nas telas de
       dentro da pausa o campo e so o nome da tela (JeojL, kUzPP). */
    if (S.pausa <= SP_RESUMO)
      gfx_icone((GfxRect){ r.x + r.w - 38.0f, cy - 10.0f, 20.0f, 20.0f }, S.ouvindo ? "aj_mic" : "aj_arrow-up",
                tintaMix(243, 16, f) / 255.0f, tintaMix(242, 24, f) / 255.0f, tintaMix(239, 39, f) / 255.0f,
                (S.ouvindo ? 0.88f : 0.45f) * a); }

  // foco de verdade no alvo
  for (int i = 0; i < S.nTargs; i++) {
    if (S.targs[i].tipo == TARG_INPUT) {
      ponteiro_alvo(r.x, r.y, r.w, r.h, focarPonteiro, ativarPonteiro, i, 0);
      break;
    }
  }
}

// Avatar de perfil: o retrato do Studio, a foto da conta ou o disco com a
// inicial (roxo da prancha quando o perfil nao tem cor propria).
static void avatarSense(int indice, const char *nome, GfxRect av, TxtEstilo est, float a) {
  static const unsigned char PAL[6][3] = { { 90, 51, 147 }, { 47, 79, 140 }, { 47, 122, 87 },
                                           { 122, 92, 59 }, { 31, 125, 132 }, { 140, 62, 98 } };
  const unsigned char *c = PAL[(indice > 0 ? indice - 1 : 0) % 6];
  GLuint tex = indice > 0 && avatar_store_textura ? avatar_store_textura(indice) : 0;
  const char *url = NULL;
  if (!tex)
    for (int i = 0; i < perfis_n() && !url; i++) {
      const ContaPerfil *p = perfis_item(i);
      if (p && p->indice == indice && p->avatarUrl[0]) url = p->avatarUrl;
    }
  if (tex) {
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect(av, tex, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f, 1, 1, 1, a);
    return;
  }
  tex = url ? tex_obter_larg(url, av.w) : 0;
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_rect(av, tex, GFX_AVATAR, 0, 0, 0, 0.5f, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
    return;
  }
  { char ini[8];
    if (indice <= 1) gfx_cor(av, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_3C3075), a);
    else gfx_cor(av, 0.5f, c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f, a);
    gfx_anel(av, 0.5f, 1.0f, 1, 1, 1, 0.12f * a);
#ifdef NV_SHOT_HOOKS
    if (av.w < 40.0f && S.shotInicialFixa[0]) copiarTxtUi(ini, sizeof ini, S.shotInicialFixa); else
#endif
    primeiraInicialUtf8(nome, ini, "?");
    TxtLinha ti = txt_linha_bruta(est, ini, 255, 255, 255, 255);
    txt_desenhar_alpha(ti, av.x + (av.w - (float)ti.w) * 0.5f, av.y + (av.h - (float)ti.h) * 0.5f, a); }
}

// ---------------- desenho das cenas de conteudo ----------------

// Manchete da cena: corpo e altura mudam por familia de prancha.
static TxtEstilo tituloEstilo(float *yc) {
  const SenseBloco *b = S.resp.blocos;
  int tipo = palcoTipo();
  if (b->tipo == SENSE_B_ESCOLHA5) { *yc = 124.0f; return TXT_SENSE_28; }                    /* QktOE */
  if (b->tipo == SENSE_B_ACAO && b->acaoBloqueada && !b->acaoExecutada) { *yc = 152.0f; return TXT_SENSE_48; }   /* z0ztCB */
  if (b->tipo == SENSE_B_DIAG) {
    int v[30], pz[30];
    *yc = 136.0f;
    return diagChartBarras(b, v, pz) > 0 ? TXT_SENSE_42 : TXT_EX_TIT;                        /* padeP · V0kx8c */
  }
  if (cenaGuiadaResultado() && !guiadaPoucos()) { *yc = 131.0f; return TXT_EX_TIT; }         /* SfyXN */
  if (tipo == PALCO_PACOTE) { *yc = 143.0f; return TXT_SENSE_40; }                           /* O4..O6 */
  if (b->tipo == SENSE_B_COMPARAR) { *yc = 129.0f; return TXT_SENSE_TIT; }                  /* UWCYc 36 */
  *yc = 131.0f;
  return TXT_SENSE_40;                                                                       /* PHXXT 38 */
}
static float tituloLargMax(void) { return SUI_CONT_W - (senseacao_escolha5_ativo() || senseacao_tv_ativo() ? 130.0f : 0.0f); }
static void desenharTituloCena(const char *titulo, float a) {
  float yc;
  TxtEstilo est;
  if (!titulo || !titulo[0] || cenaTempo() || cenaGuiada()) return;
  est = tituloEstilo(&yc);
  tituloC(est, titulo, SUI_X + SUI_PAD_X, conteudoInicioY() - S.scrollY + yc, tituloLargMax(), a);
}

static void desenharPaginaAoLadoTitulo(float a) {
  int pagTot = senseacao_pagina_total();
  char pagBuf[64];
  float y0 = conteudoInicioY() - S.scrollY;
  if (pagTot <= 1) return;
  snprintf(pagBuf, sizeof pagBuf, i18n("%d de %d"), senseacao_pagina_atual() + 1, pagTot);
  if (senseacao_escolha5_ativo()) {   /* QktOE: "2 de 3" encostado a direita na linha do titulo */
    txtC(TXT_SENSE_17M, pagBuf, TINTA_CORPO, SUI_X + SUI_W - 33.0f - (float)txt_largura(TXT_SENSE_17M, pagBuf), y0 + 124.0f, 200.0f, a);
    return;
  }
  if (senseacao_mix_ativo()) {        /* Ltnmh: depois da Proxima */
    for (int i = 0; i < S.nTargs; i++)
      if (S.targs[i].tipo == TARG_PAG_PROX) {
        const GfxRect *r = &S.targs[i].r;
        txtC(TXT_G18M, pagBuf, TINTA_APOIO, r->x + r->w + 12.0f, r->y + r->h * 0.5f, 200.0f, a);
      }
    return;
  }
  { const char *tit = tituloCena();
    float titW = tit && tit[0] ? tituloLarg(TXT_SENSE_40, tit) : 0.0f, mx = tituloLargMax();
    if (titW > mx) titW = mx;
    txtC(TXT_G18M, pagBuf, TINTA_APOIO, SUI_X + SUI_PAD_X + titW + 24.0f, y0 + 144.0f, 200.0f, a); }
}

// Foco circular de avatar: o rosto cresce (desenharCenaSofa); o anel so com Contorno do vidro.
static void anelFocoRedondo(GfxRect r, float f, float a) {
  // o9z2A: aro branco de 3 so no foco; quem esta no sofa leva o fio claro e o "No sofá".
  if (f <= 0.02f || !ajustes_vidro_contorno()) return;
  gfx_anel_fora(r, 0.5f, -1.5f, 3.0f, 1, 1, 1, f * a);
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

static int indicePorNome(const char *nome) {
  for (int i = 0; i < perfis_n(); i++) {
    const ContaPerfil *p = perfis_item(i);
    if (p && !strcmp(p->nome, nome)) return p->indice;
  }
  return 0;
}
// Manchete de obra (WKvNe, tNHPB): branca que escorre para o lavanda.
static void desenharCenaAcao(const SenseBloco *bl, float curY, float a) {
  int hero = acaoEHero(bl);
  int sessao = !hero && bl->acaoTipo == SENSE_AC_SOFA && acaoTemPartSessao(bl);
  float L = SUI_X + SUI_PAD_X;
  if (sessao) {
    // W9f8qA: retratos de 48 dos participantes, a frase deles e a manchete.
    float px = L;
    int nPart = 0;
    for (int k = 0; k < bl->nFatos && nPart < 6; k++) {
      if (strncmp(bl->fatos[k][0], "part:", 5)) continue;
      int ix = indicePorNome(bl->fatos[k][1]);
      if (!ix) { const ContaPerfil *cp = nPart ? NULL : perfis_item_ativo(); ix = cp ? cp->indice : nPart + 1; }
      avatarSense(ix, bl->fatos[k][1], (GfxRect){ px, curY + 120.0f, 48.0f, 48.0f }, TXT_PAPEL_BODY_L, a);
      px += 60.0f;
      nPart++;
    }
    txtC(TXT_G18M, bl->acaoResumo, TINTA_APOIO, px, curY + 144.0f, L + SUI_CONT_W - px, a);
    tituloC(TXT_SENSE_40, S.resp.fala, L, curY + 215.0f, SUI_CONT_W, a);
  } else if (hero) {
    int prog = acaoTemProgresso(bl);
    tituloC(TXT_SENSE_48, bl->cabecalho, L, curY + (prog ? 137.0f : 135.0f), SUI_CONT_W, a);
    if (prog) {
      int pct = atoi(bl->fatos[0][1]);
      GfxRect tr = { L, curY + 234.0f, SUI_CONT_W, 10.0f };
      txtC(TXT_ILHA_TEXTO, bl->acaoResumo, TINTA_CORPO, L, curY + 198.0f, SUI_CONT_W, a);
      if (pct < 0) pct = 0;
      if (pct > 100) pct = 100;
      gfx_cor(tr, 0.5f, 1, 1, 1, 0.16f * a);
      if (pct > 0) {
        const float pos[3] = { 0.0f, 0.55f, 1.0f };
        const unsigned cor[3] = { corPx(134, 171, 255, a), corPx(176, 150, 255, a), corPx(114, 214, 252, a) };
        gfx_degrade((GfxRect){ tr.x, tr.y, tr.w * (float)pct / 100.0f, 10.0f }, 5.0f, 1, 3, pos, cor);
      }
    } else {
      /* tNHPB: a meta e a disponibilidade em linhas de 27 */
      int n = 0;
      if (bl->corpo[0]) { txtC(TXT_ILHA_TEXTO, bl->corpo, TINTA_CORPO, L, curY + 196.0f, SUI_CONT_W, a); n = 1; }
      blocoC(TXT_ILHA_TEXTO, bl->acaoResumo, TINTA_CORPO, L, curY + 196.0f + (float)n * SUI_LH_ACAO, SUI_CONT_W, SUI_LH_ACAO, a, 2);
    }
  } else {
    (void)rotuloAcao;
    // Feito, desfeito, encerrado ou indisponivel: a fala e a manchete da cena;
    // aqui entram o resumo e, no fim, a validade do desfazer (G6MdXo).
    int pacote = palcoTipo() == PALCO_PACOTE;
    float y = acaoPilulasY(bl) - 38.0f - (float)((linhasAcao(bl) > 0 ? linhasAcao(bl) : 1) - 1) * SUI_LH_ACAO;
    if (bl->acaoBloqueada && !bl->acaoExecutada) y += 2.0f;
    if (pacote) blocoC(TXT_PAPEL_BODY, bl->acaoResumo, TINTA_APOIO, L, curY + y, SUI_CONT_W, SUI_LH_ACAO, a, 2);
    else blocoC(TXT_PAPEL_BODY, bl->acaoResumo, TINTA_CORPO, L, curY + y, SUI_CONT_W, SUI_LH_ACAO, a, 2);
    if (bl->corpo[0])
      txtC(TXT_G18M, bl->corpo, TINTA_APOIO, L, curY + acaoPilulasY(bl) + 91.0f, SUI_CONT_W, a);
  }
  // Pilulas desta acao
  int bAtual = (int)(bl - S.resp.blocos);
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    float f = S.animTarg[i];
    if (t->tipo == TARG_DESFAZER && bAtual == 0) {
      desenharPilhaVidroIco(t->r, FT_SENSE_OV_DESFAZER, 1, f, a, 0, 0, "aj_undo-2");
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
      float aPill = inerte ? a * 0.45f : a;
      float fPill = inerte ? 0.0f : f;
      const char *ico = !strcmp(t->id, "encerrar") ? "aj_log-out"
                      : !strcmp(t->id, "desfazer-voltar") ? "aj_undo-2"
                      : iconeDoRotulo(bl->fatos[t->idx][1]);
      desenharPilhaVidroIco(t->r, bl->fatos[t->idx][1], 0, fPill, aPill, prim, 0, ico);
      if (!inerte) registrarAlvoRecorte(i, t->r);
    }
  }
}

static void desenharCenaEscolha5(const SenseBloco *bl, float curY, float a) {
  (void)curY;
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_E5_CARD) continue;
    int bIdx = t->idx >> 4;
    int ti = t->idx & 0xF;
    if (&S.resp.blocos[bIdx] != bl || ti >= bl->nTitulos) continue;
    const SenseTitulo *st = &bl->titulos[ti];
    GfxRect post = { t->r.x, t->r.y, 192.0f, 236.0f };
    // QktOE: capa 192 x 236; a marca e o disco claro de 36 no canto; o aro
    // branco de 3 e so o foco. Titulo 22/500 em ate duas linhas de 25.
    GfxTransforma tr = alvoPose(i, post, NV_FOCUS_SCALE);
    cartaz(st->poster, st->poster[0] ? texturaPosterSense(st, post.w) : 0, post, 18.0f, 3.0f, S.animTarg[i], a);
    if (senseacao_escolha5_selecionado(st->tipo, st->imdb)) {
      GfxRect ck = { post.x + 144.0f, post.y + 10.0f, 36.0f, 36.0f };
      gfx_cor(ck, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F2F6FF), a);
      gfx_icone((GfxRect){ ck.x + 8.0f, ck.y + 8.0f, 20.0f, 20.0f }, "aj_check", 16.0f / 255.0f, 24.0f / 255.0f, 39.0f / 255.0f, a);
    }
    gfx_transforma_por(tr);
    blocoC(TXT_PAPEL_BODY_L, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), t->r.x, t->r.y + 256.0f, 192.0f, 25.0f, a, 2);
    registrarAlvoRecorte(i, t->r);
  }
}

static int sofaSlot(int idx, char *nome, size_t cap, int *est, int *sel) {
  int ns = senseacao_sofa_slot_n(), ix = 0;
  for (int s = 0; s < ns; s++)
    if (senseacao_sofa_slot(s, &ix, nome, cap, est, sel) && ix == idx) return 1;
  return 0;
}
static void desenharCenaSofa(float curY, float a) {
  float L = SUI_X + SUI_PAD_X, esq = L - 8.0f, dir = L + SUI_CONT_W + 8.0f;
  int n = senseacao_sofa_contagem(), antes = 0, depois = 0;
  char sub[200], nome[64];
  /* a linha de apoio conta o que falta: perfil impedido em foco, uma pessoa, ou
     os nomes de quem ja esta no sofa (swGsx, o9z2A, pKO1L) */
  { int est = 0, sel = 0, foco = S.foco >= 0 && S.foco < S.nTargs && S.targs[S.foco].tipo == TARG_SOFA_PERFIL;
    if (foco && sofaSlot(S.targs[S.foco].idx, nome, sizeof nome, &est, &sel) && est == 5)
      snprintf(sub, sizeof sub, i18n("%s está indisponível agora. Escolha outro perfil."), nome);
    else if (n == 2) {
      char par[2][64] = { "", "" };
      int k = 0;
      for (int i = 0; i < S.nTargs && k < 2; i++)
        if (S.targs[i].tipo == TARG_SOFA_PERFIL && sofaSlot(S.targs[i].idx, nome, sizeof nome, &est, &sel) && sel) copiarTxtUi(par[k++], 64, nome);
      snprintf(sub, sizeof sub, i18n("%s e %s estão no sofá. Combinem seus gostos para escolher um título."), par[0], par[1]);
    } else if (n > 2) copiarTxtUi(sub, sizeof sub, i18n("Combinem seus gostos para escolher um título."));
    else copiarTxtUi(sub, sizeof sub, i18n("Escolha mais uma pessoa para combinar os gostos do grupo.")); }
  txtC(TXT_PAPEL_BODY, sub, TINTA_APOIO, L, curY + 202.0f, SUI_CONT_W, a);
  for (int i = 0; i < S.nTargs; i++)
    if (S.targs[i].tipo == TARG_SOFA_PERFIL) {
      if (S.targs[i].r.x < esq) antes = 1;
      if (S.targs[i].r.x + 120.0f > dir) depois = 1;
    }
  { GfxRecorteAnt ant = gfx_recorte_dentro(esq, curY + 226.0f, dir - esq, 420.0f);
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      int est = 0, sel = 0, bloq;
      float f = S.animTarg[i], k = 1.0f, cx;
      GfxRect av;
      const char *st;
      if (t->tipo != TARG_SOFA_PERFIL || !sofaSlot(t->idx, nome, sizeof nome, &est, &sel)) continue;
      if (t->r.x + t->r.w < esq || t->r.x > dir) continue;
      if (f > 1.0f) f = 1.0f;
      bloq = est == 2 || est == 3 || est == 5;
      av = (GfxRect){ t->r.x, t->r.y, 120.0f, 120.0f };
      cx = av.x + 60.0f;
      /* o9z2A: com gente fora da vista, as pontas esmaecem */
      if (depois) { float s = (dir - cx) / 196.0f; k = s < 0.9f ? 0.45f : s < 1.9f ? 0.60f : 1.0f; }
      if (antes && cx - esq < 160.0f) k = 0.60f;
      k += (1.0f - k) * f;
      GfxTransforma tr = alvoPose(i, av, NV_MOTION_FOCUS_FACE);
      if (f > 0.01f) gfx_sombra_caixa(av, 60.0f, 0.0f, 10.0f, 26.0f, corPx(0, 0, 0, 0.40f * f * a));
      avatarSense(t->idx, nome, av, TXT_PAPEL_T34, k * (bloq ? 0.55f + 0.45f * f : 1.0f) * a);
      if (sel && !bloq) gfx_anel(av, 0.5f, 1.0f, 1, 1, 1, 0.22f * (1.0f - f) * k * a);
      anelFocoRedondo(av, f, k * a);
      gfx_transforma_por(tr);
      { float w = (float)txt_largura(TXT_PAPEL_BODY_L, nome); if (w > 160.0f) w = 160.0f;
        txtC(TXT_PAPEL_BODY_L, nome, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), cx - w * 0.5f, av.y + 142.0f, 160.0f, k * a); }
      st = est == 2 ? i18n(FT_SENSE_SOFA_PROTEGIDO) : est == 3 ? i18n("Perfil infantil") : est == 5 ? i18n("Indisponível")
         : sel ? i18n("No sofá") : est == 4 ? i18n(FT_SENSE_SOFA_SEM_GOSTO) : "";
      if (st[0]) {
        int marcado = sel && !bloq;
        float w = (float)txt_largura(TXT_G18M, st), x;
        if (w > 160.0f) w = 160.0f;
        x = cx - (w + (marcado ? 26.0f : 0.0f)) * 0.5f;
        if (marcado) {
          gfx_icone((GfxRect){ x, av.y + 166.0f, 18.0f, 18.0f }, "aj_check", 156.0f / 255.0f, 223.0f / 255.0f, 251.0f / 255.0f, k * a);
          txtC(TXT_G18M, st, TINTA_CIANO, x + 26.0f, av.y + 175.0f, 160.0f, k * a);
        } else if (bloq) txtC(TXT_G18M, st, 255, 209, 144, x, av.y + 175.0f, 160.0f, k * a);
        else txtC(TXT_G18M, st, TINTA_APOIO, x, av.y + 175.0f, 160.0f, k * a);
      }
      registrarAlvoRecorte(i, t->r);
    }
    gfx_recorte_voltar(ant); }
}

static void desenharCenaTv(float curY, float a) {
  int nLin = tvLinhasVisiveis(), nProp = senseacao_tv_proposta_n(), aplicado = senseacao_tv_aplicado();
  float L = SUI_X + SUI_PAD_X, W = SUI_CONT_W;
  const SenseBloco *btv = NULL;
  for (int b = 0; b < S.resp.nBlocos; b++) if (S.resp.blocos[b].tipo == SENSE_B_TV) btv = &S.resp.blocos[b];
  /* kMHPu: cada leitura numa faixa neutra de 62 (passo 70); recurso em +24,
     valor em +238 e a procedencia em +834 com o icone do estado. */
  for (int k = 0; k < nLin; k++) {
    char nome[64], res[64], val[128], just[160], st[300];
    int est = 0;
    GfxRect r = { L, curY + TV_LINHAS_Y + (float)k * TV_PASSO, W, 62.0f };
    float yc = r.y + 31.0f, ix = r.x + 824.0f, cr = 178.0f, cg = 188.0f, cb = 208.0f;
    const char *ic;
    if (!senseacao_tv_linha(k, nome, sizeof nome, res, sizeof res, val, sizeof val, just, sizeof just, &est)) continue;
    ic = est == 1 ? "aj_circle-check" : est == 2 ? "aj_circle-slash" : "aj_circle";
    if (est == 1) { cr = 127.0f; cg = 224.0f; cb = 202.0f; }
    /* J9lLHH: a rede sem velocidade medida segue em menta e as extensoes lentas
       em ambar, as duas com o disco cortado */
    if (senseacao_pagina_atual() * 4 + k == 5 && est == 0) { ic = "aj_circle-slash"; cr = 127.0f; cg = 224.0f; cb = 202.0f; }
    if (est == 1 && (strContemCI(val, "lent") || !strcmp(just, i18n(FT_SENSE_SAUDE_LENTO)))) { ic = "aj_circle-slash"; cr = 255.0f; cg = 192.0f; cb = 122.0f; }
    corTok(r, normR(10.0f, r.h), tokInfoBg(), 0.72f * a);
    txtC(TXT_PAPEL_BODY_L_STRONG, nome, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), r.x + 24.0f, yc, 200.0f, a);
    txtC(TXT_PAPEL_BODY_L, val, 214, 227, 250, r.x + 238.0f, yc, 570.0f, a);
    gfx_icone((GfxRect){ ix, yc - 10.0f, 20.0f, 20.0f }, ic, cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
    if (just[0] && res[0]) snprintf(st, sizeof st, "%s · %s", res, just);
    else copiarTxtUi(st, sizeof st, just[0] ? just : res);
    txtC(TXT_G18M, st, 187, 201, 224, r.x + 852.0f, yc, W - 876.0f, a);
  }
  if (nProp <= 0) {
    if (btv && btv->corpo[0]) txtC(TXT_PAPEL_BODY, btv->corpo, TINTA_APOIO, L + 24.0f, curY + tvCartaoY() + 16.0f, W - 48.0f, a);
    return;
  }
  /* o pacote: cartao neutro com fio, contagem e as mudancas uma por linha */
  { GfxRect c = { L, curY + tvCartaoY(), W, tvCartaoH() };
    int st = tvStatus(btv), conflito = aplicado && st == TV_ST_CONFLITO;
    char cab[160];
    if (ajustes_vidro()) corTok(c, normR(20.0f, c.h), NV_C_GLASS_SEG, a);
    else corTok(c, normR(20.0f, c.h), NV_C_SOLID_SEG, a);
    gfx_anel(c, normR(20.0f, c.h), 1.0f, 1, 1, 1, 0.10f * a);
    if (conflito) snprintf(cab, sizeof cab, i18n(nProp == 1 ? "Histórico de %d ajuste anterior" : "Histórico de %d ajustes anteriores"), nProp);
    else if (st == TV_ST_DESFEITO) snprintf(cab, sizeof cab, i18n(nProp == 1 ? "Revisão concluída · %d ajuste para aplicar" : "Revisão concluída · %d ajustes para aplicar juntos"), nProp);
    else if (aplicado) snprintf(cab, sizeof cab, i18n(nProp == 1 ? "%d ajuste aplicado" : "%d ajustes aplicados"), nProp);
    else snprintf(cab, sizeof cab, i18n(nProp == 1 ? "%d ajuste sugerido" : "%d ajustes sugeridos para aplicar juntos"), nProp);
    txtC(TXT_VOD_21M, cab, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), c.x + 24.0f, c.y + 33.0f, W - 48.0f, a);
    for (int p = 0; p < nProp; p++) {
      char linha[220];
      if (senseacao_tv_proposta_linha(p, linha, sizeof linha))
        txtC(TXT_ILHA_TEXTO, linha, TINTA_APOIO, c.x + 24.0f, c.y + (aplicado ? 67.0f : 69.0f) + (float)p * (aplicado ? 34.0f : 36.0f), W - 48.0f, a);
    }
    if (tvTemStatusCorpo(btv)) {
      /* ULSpU/lNeHX/TX63f/z2rMRb: aplicado verde, conflito ambar, falha rosa, desfeito azul */
      int cr = 137, cg = 226, cb = 197;
      char frase[200];
      if (st == TV_ST_CONFLITO) { cr = 255; cg = 210; cb = 153; }
      else if (st == TV_ST_FALHA) { cr = 255; cg = 180; cb = 172; }
      else if (st == TV_ST_DESFEITO) { cr = 169; cg = 208; cb = 255; }
      tvStatusFrase(btv, frase, sizeof frase);
      txtC(TXT_PAPEL_BODY_L_STRONG, frase, cr, cg, cb, L, c.y + c.h + 33.0f, W, a);
    } }
}

static void desenharCenaMix(const SenseBloco *bl, float curY, float a) {
  int mAtivo = senseacao_mix_tipo(), b = (int)(bl - S.resp.blocos);
  (void)curY;
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo == TARG_MIX_TIPO && (t->idx >> 4) == b) {
      int m = t->idx & 0xF;
      float f = S.animTarg[i] > 1.0f ? 1.0f : S.animTarg[i];
      if (m == mAtivo) {
        /* Ltnmh: o tipo ativo e o chip mais claro, com fio */
        int k = (int)(255.0f - 239.0f * f), kg = (int)(255.0f - 231.0f * f), kb = (int)(255.0f - 216.0f * f);
        GfxTransforma tr = alvoIni(t->r);
        corTok(t->r, 0.5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, (1.0f - f) * a);
        gfx_anel(t->r, 0.5f, 1.0f, 1, 1, 1, 0.22f * (1.0f - f) * a);
        if (f > 0.01f) pilulaFundo(t->r, f, a * f);
        TxtLinha tm = txt_linha_corta(TXT_PAPEL_BODY_L, MIX_CHIP_ROTS[m], k, kg, kb, 255, t->r.w - 28.0f);
        txt_desenhar_alpha(tm, t->r.x + (t->r.w - tm.w) * 0.5f, t->r.y + (t->r.h - tm.h) * 0.5f, a);
        gfx_transforma_por(tr);
      } else desenharPilhaVidroIco(t->r, MIX_CHIP_ROTS[m], 1, f, a, 0, 0, NULL);
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_MIX_CARD && (t->idx >> 4) == b) {
      int ti = t->idx & 0xF;
      if (ti < bl->nTitulos) desenharPosterGrade(&bl->titulos[ti], t->r, S.animTarg[i], a, LEG_MIX);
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
  if (strstr(low, "just me") || strstr(low, "alone") || strstr(low, "sozinh") || strstr(low, "s\xc3\xb3 eu")) return "aj_user-round";
  if (strstr(low, "someone") || strstr(low, "algu") || strstr(low, "a dois") || strstr(low, "casal")) return "aj_users-round";
  if (strstr(low, "family") || strstr(low, "kids") || strstr(low, "fam") || strstr(low, "crian")) return "aj_baby";
  if (strstr(low, "1 h") || strstr(low, "1h") || strstr(low, "curto") || strstr(low, "short")) return "aj_timer";
  if (strstr(low, "noite") || strstr(low, "night")) return "aj_moon";
  if (strstr(low, "tanto faz") || strstr(low, "matter") || strstr(low, "qualquer") || strstr(low, "surpre")) return "aj_shuffle";
  if (strstr(low, "2 h") || strstr(low, "2h") || strstr(low, "filme") || strstr(low, "movie")) return "aj_circle-help";
  return NULL;
}
// O7-01 · mostrador de tempo (Sense-tempo.html). Disco #1C263B de 400, trilho
// #27334A de 16 no raio 195, 60 marcas, arco ciano -> azul -> lilas do topo no
// sentido horario (12 intervalos de 15 min = 180 min) e o ponto branco na ponta.
static int minutosAgora(void);
static void dialHora(int somaMin, char *dst, size_t cap) {
  int m = (minutosAgora() + somaMin) % 1440;
  snprintf(dst, cap, "%d:%02d", m / 60, m % 60);
}
static void dialCor(float u, float *r, float *g, float *b) {
  /* xenpq/HIAFt: ciano -> azul-claro -> lavanda */
  static const float C[3][3] = { { .39f, .97f, 1.0f }, { .50f, .85f, 1.0f }, { .69f, .72f, 1.0f } };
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
    if (isdigit((unsigned char)f[0]) && f[1]) {   /* "23:30", "23h30", "22h" */
      char c = isdigit((unsigned char)f[1]) ? f[2] : f[1];
      if (c == ':' || (c == 'h' && (!isalpha((unsigned char)f[3])))) return 1;
    }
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
// Hora local em minutos (a captura fixa a hora do chrome e o relogio segue).
static int minutosAgora(void) {
  time_t t = time(NULL);
  struct tm tmv;
  int m = 0;
#ifdef NV_SHOT_HOOKS
  int hh, mm;
  if (S.shotHoraFixa[0] && sscanf(S.shotHoraFixa, "%d:%d", &hh, &mm) == 2) return hh * 60 + mm;
#endif
  if (localtime_r(&t, &tmv)) m = tmv.tm_hour * 60 + tmv.tm_min;
  return m;
}
static void ponteiroRelogio(float ox, float oy, float volta, float comp, float esp, float a) {
  girarEm(volta * 6.2831853f, ox, oy);
  gfx_cor((GfxRect){ ox - esp * 0.5f, oy - comp, esp, comp + esp }, esp * 0.5f / (comp + esp), GFX_TOK_RGB(NV_C_HOME21_C_F5FAFF), a);
  gfx_sem_girar();
}
static void desenharRelogioJanela(float ox, float oy, float R, int rotulo, float a) {
  /* HIAFt (R 100): disco de fora, trilho de 6,4 no raio 89, doze marcas, o arco
     de agora ate o fim com a ponta clara e os ponteiros. */
  float k = R / 100.0f;
  int jan = senseacao_janela_segundos() / 60, agora = minutosAgora();
  float ini = (float)(agora % 720) / 720.0f, frac = (float)jan / 720.0f;
  GfxRect fora = { ox - R, oy - R, 2 * R, 2 * R }, tr = { ox - 92.5f * k, oy - 92.5f * k, 185.0f * k, 185.0f * k };
  if (frac > 1.0f) frac = 1.0f;
  gfx_cor(fora, .5f, GFX_TOK_RGB(NV_C_HOME21_C_1D2840), a);
  gfx_cor((GfxRect){ ox - 86.0f * k, oy - 86.0f * k, 172.0f * k, 172.0f * k }, .5f, GFX_TOK_RGB(NV_C_HOME21_C_1F293D), a);
  gfx_arco(tr, 6.4f * k, 0.0f, 1.0f, 68.0f / 255.0f, 78.0f / 255.0f, 98.0f / 255.0f, a);
  for (int i = 0; i < 12; i++) {
    girarEm((float)i * 6.2831853f / 12.0f, ox, oy);
    gfx_cor((GfxRect){ ox - 1.25f * k, oy - 80.0f * k, 2.5f * k, 8.5f * k }, 0, GFX_TOK_RGB(NV_C_HOME21_C_AEB9CC), a);
    gfx_sem_girar();
  }
  for (int i = 16; i >= 1; i--) {
    float cr, cg, cb;
    dialCor((float)(i - 1) / 15.0f, &cr, &cg, &cb);
    gfx_arco(tr, 6.4f * k, ini, frac * (float)i / 16.0f, cr, cg, cb, a);
  }
  { float ang = (ini + frac) * 6.2831853f, px = ox + sinf(ang) * 89.3f * k, py = oy - cosf(ang) * 89.3f * k;
    gfx_cor((GfxRect){ px - 12.0f * k, py - 12.0f * k, 24.0f * k, 24.0f * k }, .5f, 1, 1, 1, 0.14f * a);
    gfx_cor((GfxRect){ px - 5.3f * k, py - 5.3f * k, 10.6f * k, 10.6f * k }, .5f, 1, 1, 1, a); }
  ponteiroRelogio(ox, oy, ini, 41.0f * k, 6.5f * k, a);
  ponteiroRelogio(ox, oy, (float)(agora % 60) / 60.0f, 61.5f * k, 4.2f * k, a);
  gfx_cor((GfxRect){ ox - 5.5f * k, oy - 5.5f * k, 11.0f * k, 11.0f * k }, .5f, GFX_TOK_RGB(NV_C_HOME21_C_F5FAFF), a);
  if (rotulo) {
    char b[32];
    if (jan >= 60) snprintf(b, sizeof b, i18n("%d h %02d min"), jan / 60, jan % 60);
    else snprintf(b, sizeof b, i18n("%d min"), jan);
    txtC(TXT_SENSE_26M, b, 194, 216, 255, ox - (float)txt_largura(TXT_SENSE_26M, b) * 0.5f, oy + 132.0f, 400.0f, a);
  }
}
// Pilula das cenas guiadas e do diagnostico: 58 de altura, 22/600, sem icone.
static void dialPilula(GfxRect r, const char *rot, const char *tecla, float f, float a) {
  int tr, tg, tb;
  float w = (float)txt_largura(TXT_PAPEL_BODY_L_STRONG, rot), x;
  if (f > 1.0f) f = 1.0f;
  if (f < 0.0f) f = 0.0f;
  tr = 242 + (int)(-226.0f * f); tg = 246 + (int)(-222.0f * f); tb = 255 + (int)(-216.0f * f);
  GfxTransforma pose = alvoIni(r);
  pilulaFundo(r, f, a);
  if (tecla) w += (float)txt_largura(TXT_PAPEL_BODY_L_STRONG, tecla) + 16.0f;
  x = r.x + (r.w - w) * 0.5f;
  if (tecla) x += txtC(TXT_PAPEL_BODY_L_STRONG, tecla, tr, tg, tb, x, r.y + r.h * 0.5f, 80.0f, a) + 16.0f;
  txtC(TXT_PAPEL_BODY_L_STRONG, rot, tr, tg, tb, x, r.y + r.h * 0.5f, r.w, a);
  gfx_transforma_por(pose);
}
static void dialLarguras(float w[3]) {
  const char *r[3] = { "Continuar", "Pular", "A noite toda" };
  float minw[3] = { 202.0f, 120.0f, 138.0f };
  for (int i = 0; i < 3; i++) {
    float t = (float)txt_largura(TXT_PAPEL_BODY_L_STRONG, i18n(r[i])) + 48.0f + (i == 0 ? (float)txt_largura(TXT_PAPEL_BODY_L_STRONG, "OK") + 18.0f : 0.0f);
    w[i] = t > minw[i] ? t : minw[i];
  }
}
static void desenharCenaTempo(const SenseBloco *bl, float curY, float a) {
  float cx = SUI_X + 62.0f;
  const SuiTarg *td = NULL;
  float fDial = 0.0f, fOk = 0.0f, fPular = 0.0f, fNoite = 0.0f;
  GfxRect rOk = { 0 }, rPular = { 0 }, rNoite = { 0 };
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    float f = S.animTarg[i];
    if (t->tipo == TARG_DIAL) { td = t; fDial = f; }
    else if (t->tipo == TARG_DIAL_OK) { fOk = f; rOk = t->r; }
    else if (t->tipo == TARG_PERGUNTA_PULAR) { fPular = f; rPular = t->r; }
    else if (t->tipo == TARG_DIAL_NOITE) { fNoite = f; rNoite = t->r; }
    else continue;
    registrarAlvoRecorte(i, t->r);
  }
  desenharPassosGuia(bl, cx, curY + 161.0f, a);
  blocoTit(TXT_SENSE_56, bl->cabecalho, cx - 2.0f, curY + 241.0f, 450.0f, 66.0f, a, 2);
  if (!dialResp)
    blocoC(TXT_V2_24, i18n("Use as setas para ajustar o tempo de 15 em 15 minutos."), 183, 195, 218, cx, curY + 386.0f, 378.0f, 28.0f, a, 2);
  else {
    char d[120], h[16];
    if (dialResp > 0) { dialHora(dialResp, h, sizeof h); snprintf(d, sizeof d, i18n("✓ %d minutos · até %s"), dialResp, h); }
    else if (dialResp == -1) snprintf(d, sizeof d, "%s", i18n("✓ A noite toda, sem limite"));
    else snprintf(d, sizeof d, "%s", i18n("✓ Pergunta de tempo pulada"));
    txtC(TXT_V2_24, d, TINTA_CIANO, cx, curY + 386.0f, 450.0f, a);
  }
  /* xenpq: o foco no mostrador e o tamanho dele (o aro, so com Contorno do vidro) */
  dialPilula(rOk, i18n(dialResp > 0 ? "Editar tempo" : "Continuar"), dialResp > 0 ? NULL : "OK", fOk, a);
  dialPilula(rPular, i18n("Pular"), NULL, fPular, a);
  dialPilula(rNoite, i18n("A noite toda"), NULL, fNoite, a);
  if (!td) return;
  { /* rascunho animado: 240 ms cubico desde a posicao visivel */
    float u = (ajustes_animacoes_reduzidas() || !dialT0) ? 1.0f : (float)(SDL_GetTicks() - dialT0) / 240.0f;
    if (u > 1.0f) u = 1.0f;
    dialMostra = dialDe + ((float)dialMin - dialDe) * (1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u)); }
  { float ox = td->r.x + 224.0f, oy = td->r.y + 224.0f, frac = dialMostra / 180.0f;
    GfxRect ar = { ox - 198.0f, oy - 198.0f, 396.0f, 396.0f };
    GfxTransforma tr = alvoPose((int)(td - S.targs), ar, NV_FOCUS_SCALE);
    gfx_cor((GfxRect){ ox - 182.0f, oy - 182.0f, 364.0f, 364.0f }, .5f, GFX_TOK_RGB(NV_C_HOME21_C_1E273C), a);
    gfx_arco(ar, 16.0f, 0.0f, 1.0f, 36.0f / 255.0f, 46.0f / 255.0f, 66.0f / 255.0f, a);
    gfx_arco((GfxRect){ ox - 182.0f, oy - 182.0f, 364.0f, 364.0f }, 1.5f, 0.0f, 1.0f, 17.0f / 255.0f, 24.0f / 255.0f, 38.0f / 255.0f, a);
    for (int i = 0; i < 60; i++) {
      int maior = i % 5 == 0;
      float w = maior ? 2.5f : 2.0f;
      girarEm((float)i * 6.2831853f / 60.0f, ox, oy);
      if (maior) gfx_cor((GfxRect){ ox - w * .5f, oy - 170.0f, w, 16.0f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_D0DDF8), a);
      else gfx_cor((GfxRect){ ox - w * .5f, oy - 168.0f, w, 6.0f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_65718C), a);
      gfx_sem_girar();
    }
    /* a luz do arco por fora e o arco em camadas que nascem todas no topo, da
       mais longa (cor do fim) para a mais curta (cor do comeco): sem emenda */
    for (int g = 1; g <= 4; g++)
      gfx_arco((GfxRect){ ar.x - 4.0f * g, ar.y - 4.0f * g, ar.w + 8.0f * g, ar.h + 8.0f * g }, 16.0f + 4.0f * g, 0.0f, frac, .41f, .80f, 1.0f, .035f * a);
    for (int k = 24; k >= 1; k--) {
      float cr, cg, cb;
      dialCor((float)(k - 1) / 23.0f, &cr, &cg, &cb);
      gfx_arco(ar, 16.0f, 0.0f, frac * (float)k / 24.0f, cr, cg, cb, a);
    }
    { float ang = frac * 6.2831853f, px = ox + sinf(ang) * 190.0f, py = oy - cosf(ang) * 190.0f;
      gfx_cor((GfxRect){ px - 14.0f, py - 14.0f, 28.0f, 28.0f }, .5f, 1, 1, 1, a);
      gfx_cor((GfxRect){ px - 6.0f, py - 6.0f, 12.0f, 12.0f }, .5f, GFX_TOK_RGB(NV_C_HOME21_C_738AFF), a); }
    { char hb[16], ab[48], hm[16];
      snprintf(hb, sizeof hb, "%d:%02d", dialMin / 60, dialMin % 60);
      dialHora(dialMin, hm, sizeof hm);
      snprintf(ab, sizeof ab, i18n("Até %s"), hm);
      txtC(TXT_SENSE_DIAL, hb, 255, 255, 255, ox - (float)txt_largura(TXT_SENSE_DIAL, hb) * .5f, oy - 17.0f, 360.0f, a);
      txtC(TXT_PAPEL_BODY_L, ab, 200, 214, 238, ox - (float)txt_largura(TXT_PAPEL_BODY_L, ab) * .5f, oy + 47.0f, 300.0f, a); }
    if (fDial > 0.01f && ajustes_vidro_contorno()) gfx_anel_fora(ar, .5f, 14.0f, 3.0f, 1, 1, 1, fDial * a);
    gfx_transforma_por(tr);
    /* - e + de 58, com centros a 273 e 270; apagados no limite */
    { GfxRect m = { ox - 302.0f, oy - 29.0f, 58.0f, 58.0f }, p = { ox + 241.0f, oy - 29.0f, 58.0f, 58.0f };
      float am = dialMin <= 15 ? .32f : 1.0f, ap = dialMin >= 180 ? .32f : 1.0f;
      corTok(m, .5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * am);
      corTok(p, .5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * ap);
      gfx_cor((GfxRect){ m.x + 20.0f, m.y + 30.0f, 18.0f, 4.0f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_F2F5FF), a * am);
      gfx_cor((GfxRect){ p.x + 20.0f, p.y + 30.0f, 19.0f, 4.0f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_F2F5FF), a * ap);
      gfx_cor((GfxRect){ p.x + 27.5f, p.y + 22.5f, 4.0f, 7.5f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_F2F5FF), a * ap);
      gfx_cor((GfxRect){ p.x + 27.5f, p.y + 34.0f, 4.0f, 7.5f }, 0, GFX_TOK_RGB(NV_C_HOME21_C_F2F5FF), a * ap); } }
}

// Tracos de 40 x 6 (passo 48): feitos no azul do Sense, o atual branco, os que
// faltam a 22 %; ao lado, "Pergunta 2 de 3". `yc` = centro do rotulo.
static void desenharPassosGuia(const SenseBloco *bl, float cx, float yc, float a) {
  int passo = 1, total = 3;
  char pb[64];
  if (bl->acaoValor[0]) sscanf(bl->acaoValor, "%d,%d", &passo, &total);
  if (total < 1) total = 3;
  for (int i = 0; i < total; i++) {
    GfxRect r = { cx + (float)i * 48.0f, yc - 2.0f, 40.0f, 6.0f };
    if (i + 1 < passo) gfx_cor(r, .5f, GFX_TOK_RGB(NV_C_HOME21_C_8FB0FF), a);
    else gfx_cor(r, .5f, 1, 1, 1, (i + 1 == passo ? 1.0f : .22f) * a);
  }
  snprintf(pb, sizeof pb, i18n("Pergunta %d de %d"), passo, total);
  txtC(TXT_V2_24, pb, 184, 201, 233, cx + (float)total * 48.0f + 14.0f, yc, 300.0f, a);
}
// Cartao neutro das cenas guiadas: branco 5 % no palco (solido: $solid-info);
// `tom` acende de leve o canto alto direito na cor do icone; foco = papel claro
// com sombra.
static void cartaoGuia(GfxRect r, float raio, const int tom[3], float f, float a) {
  float rn = normR(raio, r.h);
  if (f > 0.01f) gfx_sombra_caixa(r, raio, 0.0f, 12.0f, 28.0f, corPx(0, 0, 0, 0.34f * f * a));
  corTok(r, rn, tokInfoBg(), (1.0f - f) * a);
  if (tom && f < 0.99f) {   /* rfEqe/Ywqy5: a cor nasce no alto e some na base */
    const float pos[2] = { 0.0f, 1.0f };
    const unsigned cor[2] = { corPx(tom[0], tom[1], tom[2], 0.08f * (1.0f - f) * a), corPx(tom[0], tom[1], tom[2], 0.0f) };
    gfx_degrade(r, raio, 0, 2, pos, cor);
  }
  if (f > 0.01f) {
    gfx_cor(r, rn, GFX_TOK_RGB(NV_C_HOME21_C_F8FAFF), f * a);
    if (ajustes_vidro_contorno()) gfx_anel_fora(r, rn, 3.0f, 2.0f, 1, 1, 1, 0.92f * f * a);
  }
}
// Disco de 58 com o icone de 28 na cor da opcao; no foco escurece sobre o papel.
static void discoGuia(GfxRect d, const char *ico, float tam, const int c[3], float f, float a) {
  float r = (float)c[0] / 255.0f, g = (float)c[1] / 255.0f, b = (float)c[2] / 255.0f, k = 1.0f - 0.45f * f;
  gfx_cor(d, 0.5f, r, g, b, (0.14f + 0.12f * f) * a);
  gfx_icone((GfxRect){ d.x + (d.w - tam) * 0.5f, d.y + (d.h - tam) * 0.5f, tam, tam }, ico, r * k * (1.0f - 0.30f * f), g * k, b * (1.0f - 0.34f * f), a);
}
static int tintaMix(int de, int para, float f) { return de + (int)((float)(para - de) * f); }
static void desenharCenaGuiada(const SenseBloco *bl, float curY, float a) {
  static const int AZUL[3] = { 164, 199, 255 }, VIOLETA[3] = { 185, 172, 255 }, AMBAR[3] = { 255, 206, 146 }, MENTA[3] = { 139, 223, 208 };
  static const int *const COR_CIA[4] = { AZUL, VIOLETA, AMBAR, MENTA }, *const COR_NOV[4] = { AZUL, AMBAR, VIOLETA, MENTA };
  static const char *const ICO_NOV[4] = { "aj_compass", "aj_rotate-ccw-clock", "aj_shuffle", "aj_sparkle" };
  float cx = SUI_X + 62.0f;
  int nov = perguntaNovidade(bl);
  desenharPassosGuia(bl, cx, curY + (nov ? 153.0f : 161.0f), a);
  if (nov) {
    int n = blocoTit(TXT_SENSE_56, bl->cabecalho, cx - 2.0f, curY + 234.0f, 372.0f, 63.0f, a, 2);
    blocoC(TXT_ILHA_SUB_L, bl->corpo, 183, 195, 218, cx, curY + 359.0f - (n < 2 ? 63.0f : 0.0f), 375.0f, 29.0f, a, 2);
  } else {
    int n = blocoTit(TXT_SENSE_56, bl->cabecalho, cx - 2.0f, curY + 241.0f, 480.0f, 66.0f, a, 2);
    blocoC(TXT_V2_24, bl->corpo, 183, 195, 218, cx, curY + 386.0f - (n < 2 ? 66.0f : 0.0f), 470.0f, 28.0f, a, 2);
  }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    int k = t->idx;
    float f = S.animTarg[i] > 1.0f ? 1.0f : S.animTarg[i];
    if (t->tipo == TARG_PERGUNTA && k >= 0 && k < bl->nFatos) {
      const int *cor = nov ? COR_NOV[k & 3] : COR_CIA[k & 3];
      const char *ic = nov ? ICO_NOV[k & 3] : iconePergunta(bl->fatos[k][0]);
      int largo = t->r.w > 400.0f;   /* Ywqy5: Tanto faz com o texto ao lado */
      float tx = t->r.x + (largo ? 100.0f : 24.0f), w = t->r.x + t->r.w - 24.0f - tx;
      float y1 = t->r.y + (largo ? 48.0f : nov ? 112.0f : 113.0f), y2 = y1 + (largo ? 34.0f : nov ? 34.0f : 33.0f);
      GfxTransforma tr = cartaoIni(i);
      cartaoGuia(t->r, 28.0f, nov ? cor : NULL, f, a);
      discoGuia((GfxRect){ t->r.x + (nov ? 22.0f : 24.0f), t->r.y + (largo ? (t->r.h - 58.0f) * 0.5f : 21.0f), 58.0f, 58.0f }, ic ? ic : "aj_sparkle", 33.0f, cor, f, a);
      txtC(nov ? TXT_SENSE_28 : TXT_SENSE_26, bl->fatos[k][0], tintaMix(246, 16, f), tintaMix(248, 24, f), tintaMix(255, 39, f), tx, y1, w, a);
      txtC(TXT_PAPEL_BODY, bl->fatos[k][1], tintaMix(183, 74, f), tintaMix(195, 85, f), tintaMix(218, 112, f), tx, y2, w, a);
      gfx_transforma_por(tr);
      registrarAlvoRecorte(i, t->r);
    } else if (t->tipo == TARG_PERGUNTA_PULAR) {
      dialPilula(t->r, i18n("Pular"), NULL, f, a);
      registrarAlvoRecorte(i, t->r);
      /* Ywqy5: na primeira pergunta, Voltar sai do fluxo; a dica fica ao lado */
      if (guiaPasso(bl) == 1) {
        float vx = t->r.x + t->r.w + 34.0f, vy = t->r.y + t->r.h * 0.5f;
        gfx_icone((GfxRect){ vx, vy - 10.0f, 20.0f, 20.0f }, "aj_corner-up-left", 200.0f / 255.0f, 212.0f / 255.0f, 236.0f / 255.0f, a);
        txtC(TXT_PAPEL_BODY_L, i18n("Voltar para sair"), 200, 212, 236, vx + 31.0f, vy, 260.0f, a);
      }
    }
  }
}


static void desenharCenaPergunta(const SenseBloco *bl, float curY, float a) {
  /* F-22M (x1tW71/uv2vG): cada etapa troca em 240 ms — indicador, texto e
     cartoes juntos, subindo; reduzido troca direto. O ancoradouro do
     painel (topo direito) nao se mexe. A opacidade ja vem da troca de cena
     (80 de saida + 160 de entrada): aqui so a subida, no mesmo relogio. */
  if (!ajustes_animacoes_reduzidas()) {
    float v = 1.0f - anim_clamp(S.cenaT, 0.0f, 1.0f);
    curY += (float)NV_MOTION_TEXT_DY * v * v * v;
  }
  if (perguntaTempo(bl)) desenharCenaTempo(bl, curY, a);
  else desenharCenaGuiada(bl, curY, a);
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

// padeP: o nivel do buffer nos ultimos 30 s, em tres degraus. Um trecho por
// segundo: sem leitura vira tracejado e a pausa e um disco no degrau de baixo.
// So niveis: a TV nao informa segundos de reserva.
enum { BUF_FOLGADO = 0, BUF_ADEQUADO, BUF_BAIXO, BUF_SEM };
static const unsigned char BUF_COR[3][3] = { { 131, 228, 252 }, { 157, 179, 255 }, { 255, 195, 121 } };
static int bufNivel(int v, int pausa) { return pausa ? BUF_BAIXO : v <= 0 ? BUF_SEM : v >= 80 ? BUF_FOLGADO : v >= 45 ? BUF_ADEQUADO : BUF_BAIXO; }
static void bufPonto(float x, float y, int n, float a) {
  const unsigned char *c = BUF_COR[n];
  gfx_cor((GfxRect){ x - 2.5f, y - 2.5f, 5.0f, 5.0f }, 0.5f, c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f, a);
}
static void bufDegrau(float x, const float *Y, int de, int para, float a) {
  const float q = 14.0f, e = 5.0f, R = q + e * 0.5f;
  int desce = para > de, alto = desce ? de : para, baixo = desce ? para : de;
  const unsigned char *c = BUF_COR[de], *p = BUF_COR[para];
  const float pos[2] = { 0.0f, 1.0f };
  const unsigned cor[2] = { corPx(BUF_COR[alto][0], BUF_COR[alto][1], BUF_COR[alto][2], a), corPx(BUF_COR[baixo][0], BUF_COR[baixo][1], BUF_COR[baixo][2], a) };
  float y0 = Y[de] + (desce ? q : -q), y1 = Y[para] + (desce ? -q : q);
  gfx_arco((GfxRect){ x - q - R, y0 - R, 2 * R, 2 * R }, e, desce ? 0.0f : 0.25f, 0.25f, c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f, a);
  gfx_arco((GfxRect){ x + q - R, y1 - R, 2 * R, 2 * R }, e, desce ? 0.50f : 0.75f, 0.25f, p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f, a);
  gfx_degrade((GfxRect){ x - e * 0.5f, (desce ? y0 : y1) - 1.0f, e, fabsf(y1 - y0) + 2.0f }, 0.0f, 0, 2, pos, cor);
}
static void desenharGraficoBuffer(GfxRect c, const int *vals, const int *pauses, int n, float a) {
  const float x0 = c.x + 176.0f, larg = c.w - 204.0f, passo = larg / 30.0f, Y[3] = { c.y + 110.0f, c.y + 170.0f, c.y + 230.0f };
  static const char *const ROT[3] = { "Folgado", "Adequado", "Baixo" };
  int niv[30], ult = -1, nPausa = 0, semLeitura = 0;
  for (int i = 0; i < 30; i++) {
    niv[i] = i < n ? bufNivel(vals[i], pauses[i]) : BUF_SEM;
    if (niv[i] == BUF_SEM) semLeitura = 1; else ult = i;
    if (i < n && pauses[i]) nPausa++;
  }
  cartaoGuia(c, 28.0f, NULL, 0.0f, a);
  gfx_anel(c, normR(28.0f, c.h), 1.0f, 1, 1, 1, 0.06f * a);
  txtC(TXT_SENSE_24, i18n("Buffer"), TINTA_FALA, c.x + 28.0f, c.y + 38.0f, 300.0f, a);
  { float x = c.x + c.w - 28.0f;   /* legenda, da direita para a esquerda: so o que aparece */
    if (semLeitura) {
      const char *s = i18n("Sem leitura");
      float w = (float)txt_largura(TXT_VOD_20M, s);
      txtC(TXT_VOD_20M, s, 213, 220, 234, x - w, c.y + 36.0f, w + 4.0f, a);
      for (int k = 0; k < 3; k++) gfx_cor((GfxRect){ x - w - 41.0f + 12.0f * (float)k, c.y + 34.5f, 7.0f, 3.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_8A96AE), a);
      x -= w + 69.0f;
    }
    if (nPausa) {
      const char *s = i18n("Pausa");
      float w = (float)txt_largura(TXT_VOD_20M, s), dx = x - w - 34.0f;
      txtC(TXT_VOD_20M, s, 213, 220, 234, x - w, c.y + 36.0f, w + 4.0f, a);
      gfx_cor((GfxRect){ dx, c.y + 24.0f, 24.0f, 24.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_FFC379), a);
      for (int k = 0; k < 2; k++) gfx_cor((GfxRect){ dx + 7.5f + 6.0f * (float)k, c.y + 31.0f, 3.0f, 10.0f }, 0.15f, GFX_TOK_RGB(NV_C_HOME21_C_3A2412), a);
    } }
  for (int k = 0; k < 3; k++) {
    /* a chave "Baixo" da tabela e a direcao (Down): as outras linguas usam "Reserva baixa" */
    int id = ajustes_idioma(), pt = id == IDIOMA_PT || id == IDIOMA_PTPT;
    const char *s = k < 2 ? i18n(ROT[k]) : pt ? "Baixo" : i18n("Reserva baixa");
    if (k == 2) txtC(TXT_VOD_20M, s, 255, 195, 121, c.x + 28.0f, Y[k], 144.0f, a);
    else txtC(TXT_VOD_20M, s, 180, 191, 211, c.x + 28.0f, Y[k], 144.0f, a);
    corTok((GfxRect){ x0, Y[k], larg, 1.0f }, 0.0f, tokBorda(), a);
  }
  for (int i = 0; i < 30; i++)   /* a coluna de luz atras de cada pausa */
    if (i < n && pauses[i]) {
      const float pos[2] = { 0.0f, 1.0f };
      const unsigned cor[2] = { corPx(255, 195, 121, 0.0f), corPx(255, 195, 121, 0.20f * a) };
      gfx_degrade((GfxRect){ x0 + passo * (float)i, c.y + 80.0f, passo, 180.0f }, 10.0f, 0, 2, pos, cor);
    }
  for (int i = 0; i <= ult; i++) {
    float xa = x0 + passo * (float)i, xb = xa + passo;
    int k = niv[i], de = i > 0 ? niv[i - 1] : BUF_SEM, para = i < ult ? niv[i + 1] : BUF_SEM, y = k;
    if (k == BUF_SEM) {   /* o tracejado segue na altura da ultima leitura */
      int j = i;
      while (j >= 0 && niv[j] == BUF_SEM) j--;
      y = j >= 0 ? niv[j] : BUF_FOLGADO;
      for (int d = 0; d < 3; d++) gfx_cor((GfxRect){ xa + passo * 0.105f + passo * 0.316f * (float)d, Y[y] - 1.5f, 7.0f, 3.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_8A96AE), a);
      continue;
    }
    if (de != BUF_SEM && de != k) { xa += 14.0f; }
    else if (de == BUF_SEM) bufPonto(xa + 2.5f, Y[k], k, a);
    if (para != BUF_SEM && para != k) { xb -= 14.0f; bufDegrau(xb + 14.0f, Y, k, para, a); }
    else if (para == BUF_SEM) bufPonto(xb - 2.5f, Y[k], k, a);
    xa += de == BUF_SEM ? 2.5f : -1.0f;
    xb += para == BUF_SEM ? -2.5f : 1.0f;
    gfx_cor((GfxRect){ xa, Y[k] - 2.5f, xb - xa, 5.0f }, 0.0f, BUF_COR[k][0] / 255.0f, BUF_COR[k][1] / 255.0f, BUF_COR[k][2] / 255.0f, a);
  }
  for (int i = 0; i < 30; i++)
    if (i < n && pauses[i]) {
      GfxRect p = { x0 + passo * ((float)i + 0.5f) - 17.0f, Y[2] - 17.0f, 34.0f, 34.0f };
      gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_FFC379), a);
      for (int k = 0; k < 2; k++) gfx_cor((GfxRect){ p.x + 11.0f + 8.0f * (float)k, p.y + 10.0f, 4.0f, 14.0f }, 0.14f, GFX_TOK_RGB(NV_C_HOME21_C_3A2412), a);
    }
  if (ult == 29) {   /* a leitura de agora */
    const unsigned char *k = BUF_COR[niv[29]];
    float x = x0 + larg, y = Y[niv[29]];
    gfx_cor((GfxRect){ x - 16.0f, y - 16.0f, 32.0f, 32.0f }, 0.5f, k[0] / 255.0f, k[1] / 255.0f, k[2] / 255.0f, 0.20f * a);
    gfx_cor((GfxRect){ x - 8.0f, y - 8.0f, 16.0f, 16.0f }, 0.5f, (k[0] + 255) / 510.0f, (k[1] + 255) / 510.0f, (k[2] + 255) / 510.0f, a);
  }
  { char b[32];
    const char *fim = i18n("Agora");
    for (int s = 30; s > 0; s -= 10) {
      snprintf(b, sizeof b, i18n("Há %d s"), s);
      txtC(TXT_VOD_20M, b, 154, 166, 188, x0 + larg * (float)(30 - s) / 30.0f, c.y + 290.0f, 200.0f, a);
    }
    txtC(TXT_VOD_20M, fim, TINTA_FALA, x0 + larg - (float)txt_largura(TXT_VOD_20M, fim), c.y + 290.0f, 200.0f, a); }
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
  /* o motor diz o estado de cada etapa; a leitura do texto fica so para uma
     resposta que venha sem ele. */
  for (int f = 0; bl && f < bl->nFatos; f++)
    if (!strcmp(bl->fatos[f][0], "est") && strlen(bl->fatos[f][1]) > (size_t)(2 * n)) {
      int e = bl->fatos[f][1][2 * n] - '0';
      if (estadoOut) *estadoOut = e == 1 || e == 2 ? e : 0;
      return e == 1 ? NV_C_GREEN : e == 2 ? NV_C_AMBER : NV_C_GLASS_MUT;
    }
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
  static const int VERDE[3] = { 112, 222, 168 }, AMBAR[3] = { 255, 192, 122 }, NEUTRO[3] = { 190, 204, 230 };
  float L = SUI_X + 56.0f;
  int evPct = 0, temEv = diagTemEvBuffer(bl, &evPct);
  int vals[30], pauses[30], nBars = diagChartBarras(bl, vals, pauses);
  if (nBars > 0) {
    int nP = 0, baixos = 0, e1 = 0, e2 = 0;
    char ap[200];
    for (int i = 0; i < nBars; i++)
      if (pauses[i]) { nP++; baixos += i > 0 && (bufNivel(vals[i - 1], pauses[i - 1]) == BUF_BAIXO || (i > 1 && vals[i - 1] <= 0 && bufNivel(vals[i - 2], 0) == BUF_BAIXO)); }
    (void)diagCorNo(bl, 0, &e1);
    (void)diagCorNo(bl, 1, &e2);
    ap[0] = 0;
    if (e1 == 1 && e2 == 1) copiarTxtUi(ap, sizeof ap, i18n("A TV e a fonte estão respondendo."));
    if (nP && baixos == nP) {   /* so quando a leitura mostra isso em todas */
      size_t k = strlen(ap);
      snprintf(ap + k, sizeof ap - k, "%s%s", k ? " " : "", i18n("O buffer ficou baixo antes de cada pausa."));
    }
    txtC(TXT_V2_24, ap, 201, 210, 228, SUI_X + 48.0f, curY + 187.0f, SUI_W - 96.0f, a);
    desenharGraficoBuffer((GfxRect){ SUI_X + 48.0f, curY + 228.0f, SUI_W - 96.0f, 330.0f }, vals, pauses, nBars, a);
  } else if (diagTemPilula(bl)) {
    const char *ap = bl->nFatos > 0 && bl->fatos[0][1][0] ? bl->fatos[0][1] : bl->corpo;   /* V0kx8c */
    txtC(TXT_EX_SUB, ap, TINTA_APOIO, L, curY + 194.0f, SUI_W - 112.0f, a);
  } else {
    GfxRect q = { L, curY + 182.0f, SUI_W - 112.0f, 116.0f };                                /* wQKcx */
    gfx_cor(q, normR(26.0f, q.h), GFX_TOK_RGB(NV_C_HOME21_C_9BB8FF), 0.07f * a);
    gfx_anel(q, normR(26.0f, q.h), 1.0f, 1, 1, 1, 0.08f * a);
    gfx_icone((GfxRect){ q.x + 24.0f, q.y + 37.0f, 42.0f, 42.0f }, "aj_monitor-play", 159.0f / 255.0f, 184.0f / 255.0f, 1.0f, a);
    txtC(TXT_SENSE_26, bl->nFatos > 0 && bl->fatos[0][0][0] ? bl->fatos[0][0] : i18n("Nenhum vídeo em reprodução"), TINTA_FALA,
         q.x + 92.0f, q.y + 42.0f, q.w - 116.0f, a);
    txtC(TXT_PAPEL_BODY, bl->nFatos > 0 && bl->fatos[0][1][0] ? bl->fatos[0][1] : bl->corpo, TINTA_APOIO,
         q.x + 92.0f, q.y + 77.0f, q.w - 116.0f, a);
  }
  /* rede -> fonte -> reproducao: tres cartoes ligados por um fio no meio */
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_ACAO_SEC || strcmp(t->id, "no")) continue;
    int n = t->idx - 100, estNo = 0;
    float f = S.animTarg[i] > 1.0f ? 1.0f : S.animTarg[i];
    int curto = t->r.h < 100.0f;   /* padeP: tudo em uma linha */
    GfxRect r = t->r, d = { r.x + 22.0f, r.y + 20.0f, 56.0f, 56.0f };
    const int *cor;
    if (n < 0 || n > 2) continue;
    (void)diagCorNo(bl, n, &estNo);
    cor = estNo == 1 ? VERDE : estNo == 2 ? AMBAR : NEUTRO;
    if (n < 2 && !curto) corTok((GfxRect){ r.x + r.w, r.y + r.h * 0.5f, 20.0f, 1.0f }, 0.0f, tokBorda(), 1.4f * a);
    GfxTransforma tr = cartaoIni(i);
    cartaoGuia(r, 28.0f, NULL, f, a);
    discoGuia(d, NO_ICONES[n], 30.0f, cor, estNo ? 0.0f : f, a);
    gfx_anel(d, 0.5f, 1.0f, (float)cor[0] / 255.0f, (float)cor[1] / 255.0f, (float)cor[2] / 255.0f, 0.28f * a);
    if (estNo) {
      GfxRect bg = { d.x + 38.0f, d.y + 36.0f, 22.0f, 22.0f };
      gfx_cor(bg, 0.5f, (float)cor[0] / 255.0f, (float)cor[1] / 255.0f, (float)cor[2] / 255.0f, a);
      gfx_icone((GfxRect){ bg.x + 4.0f, bg.y + 4.0f, 14.0f, 14.0f }, estNo == 1 ? "aj_check" : "aj_triangle-alert", 16.0f / 255.0f, 24.0f / 255.0f, 39.0f / 255.0f, a);
    }
    if (curto && bl->nFatos > 1 + n) {
      const char *st = estNo == 1 && n == 0 ? i18n("Conectada") : estNo == 1 && n == 1 ? i18n("Respondeu")
                     : n == 2 && estNo == 2 && temEv && evPct < 50 ? i18n("Buffer baixo") : bl->fatos[1 + n][1];
      txtC(TXT_SENSE_24, bl->fatos[1 + n][0], tintaMix(248, 16, f), tintaMix(249, 24, f), tintaMix(255, 39, f), r.x + 96.0f, r.y + 34.0f, r.w - 118.0f, a);
      txtC(TXT_PAPEL_BODY, st, tintaMix(191, 74, f), tintaMix(202, 85, f), tintaMix(222, 112, f), r.x + 96.0f, r.y + 65.0f, r.w - 118.0f, a);
    } else if (bl->nFatos > 1 + n) {
      txtC(TXT_SENSE_24, bl->fatos[1 + n][0], tintaMix(246, 16, f), tintaMix(248, 24, f), tintaMix(255, 39, f), r.x + 22.0f, r.y + 100.0f, r.w - 44.0f, a);
      /* bloco nao tem tom: as duas tintas prontas cruzam no mesmo lugar */
      if (f < 0.99f) blocoC(TXT_PAPEL_BODY, bl->fatos[1 + n][1], 194, 206, 227, r.x + 22.0f, r.y + 137.0f, r.w - 44.0f, 25.0f, a * (1.0f - f), 2);
      if (f > 0.01f) blocoC(TXT_PAPEL_BODY, bl->fatos[1 + n][1], 74, 85, 112, r.x + 22.0f, r.y + 137.0f, r.w - 44.0f, 25.0f, a * (f < 0.99f ? f : 1.0f), 2);
    }
    gfx_transforma_por(tr);
    registrarAlvoRecorte(i, r);
  }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    if (t->tipo == TARG_TENTAR) dialPilula(t->r, i18n("Tentar de novo"), NULL, S.animTarg[i], a);
    else if (t->tipo == TARG_ACAO_SEC && t->id[0] && strcmp(t->id, "no") && t->idx >= 0 && t->idx < bl->nFatos)
      dialPilula(t->r, bl->fatos[t->idx][1], NULL, S.animTarg[i], a);
    else continue;
    registrarAlvoRecorte(i, t->r);
  }
}
// "1.840 ms": milhar com o separador do idioma.
static void sauMs(unsigned v, char *dst, size_t cap) {
  if (v >= 1000u) snprintf(dst, cap, "%u%c%03u ms", v / 1000u, ajustes_idioma() == IDIOMA_EN ? ',' : '.', v % 1000u);
  else snprintf(dst, cap, "%u ms", v);
}
static void sauCartaoNeutro(GfxRect r, float raio, float a) {
  if (ajustes_vidro()) gfx_cor(r, normR(raio, r.h), 1, 1, 1, 0.043f * a);
  else corTok(r, normR(raio, r.h), NV_C_SOLID_INFO, a);
  gfx_anel(r, normR(raio, r.h), 1.0f, 1, 1, 1, 0.07f * a);
}
/* menta em dia, ambar lento, rosa fora (as cores da Dock, D8-05) */
#define SAU_VERDE 120, 223, 188
#define SAU_AMBAR 255, 209, 142
#define SAU_ROSA  255, 170, 169
#define SAU_F(r, g, b) (float)(r) / 255.0f, (float)(g) / 255.0f, (float)(b) / 255.0f
#define SAU_COR3(...) SAU_F(__VA_ARGS__)
static void sauProblema(const SenseSaudeLinha *l, float y, float dir, float a) {
  int fora = sensesaude_linha_fora(l), cr = 255, cg = fora ? 170 : 209, cb = fora ? 169 : 142;
  GfxRect r = { SAU_R, y, SAU_RW, SAU_CARTAO };
  const float pos[2] = { 0.0f, 1.0f };
  const unsigned cor[2] = { fora ? corPx(53, 35, 45, a) : corPx(48, 40, 34, a), corPx(27, 27, 30, a) };
  char st[96];
  gfx_degrade(r, 20.0f, 1, 2, pos, cor);
  gfx_anel(r, normR(20.0f, r.h), 1.0f, SAU_F(cr, cg, cb), 0.14f * a);
  gfx_cor((GfxRect){ r.x + 20.0f, r.y + 20.0f, 42.0f, 42.0f }, 0.5f, SAU_F(cr, cg, cb), 0.10f * a);
  gfx_icone((GfxRect){ r.x + 30.0f, r.y + 30.0f, 22.0f, 22.0f }, fora ? "aj_circle-alert" : "aj_timer", SAU_F(cr, cg, cb), a);
  if (l->quarentena && l->restamS > 0) {
    time_t f = time(NULL) + (time_t)l->restamS; struct tm tq; char hf[16] = "";
    if (localtime_r(&f, &tq)) strftime(hf, sizeof hf, "%H:%M", &tq);
    snprintf(st, sizeof st, i18n("Fora do ar · Isolado até %s"), hf);
  } else copiarTxtUi(st, sizeof st, i18n(fora ? "Fora do ar" : "Resposta lenta"));
  if (!l->quarentena && l->respostas > 0) {
    char ms[32];
    float w;
    sauMs(l->medianaMs, ms, sizeof ms);
    w = (float)txt_largura(TXT_PAPEL_BODY_L_STRONG, ms);
    txtC(TXT_PAPEL_BODY_L_STRONG, ms, cr, cg, cb, r.x + r.w - 20.0f - w, r.y + 41.0f, w + 4.0f, a);
    dir = r.x + r.w - 36.0f - w;
  }
  txtC(TXT_PAPEL_BODY_L_STRONG, l->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), r.x + 78.0f, r.y + 27.0f, dir - r.x - 78.0f, a);
  txtC(TXT_VOD_20M, st, cr, cg, cb, r.x + 78.0f, r.y + 56.0f, dir - r.x - 78.0f, a);
}
static void sauLinhaTabela(const SenseSaudeLinha *l, float y, float a) {
  float x = SAU_R, yc = y + SAU_LINHA * 0.5f, dir = x + SAU_RW - 22.0f;
  char v[64];
  gfx_cor((GfxRect){ x, y, SAU_RW, 1.0f }, 0.0f, 1, 1, 1, 0.055f * a);
  if (l->estado == SENSE_SAUDE_OK) {
    GfxRect tr = { x + 368.0f, yc - 3.0f, 168.0f, 6.0f };   /* a barra inteira vale 1 s */
    float fr = (float)l->medianaMs / 1000.0f;
    gfx_icone((GfxRect){ x + 22.0f, yc - 10.0f, 20.0f, 20.0f }, "aj_check", SAU_COR3(SAU_VERDE), a);
    txtC(TXT_PAPEL_BODY_L, l->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), x + 60.0f, yc, 290.0f, a);
    if (l->respostas <= 0) return;
    if (fr > 1.0f) fr = 1.0f;
    gfx_cor(tr, 0.5f, 1, 1, 1, 0.07f * a);
    gfx_cor((GfxRect){ tr.x, tr.y, tr.w * fr < 6.0f ? 6.0f : tr.w * fr, 6.0f }, 0.5f, SAU_F(131, 214, 198), a);
    sauMs(l->medianaMs, v, sizeof v);
    txtC(TXT_PAPEL_BODY_L, v, TINTA_CORPO, dir - (float)txt_largura(TXT_PAPEL_BODY_L, v), yc, 160.0f, a);
    return;
  }
  gfx_cor((GfxRect){ x + 25.0f, yc - 1.0f, 14.0f, 2.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.45f * a);
  copiarTxtUi(v, sizeof v, l->estado == SENSE_SAUDE_OFFLINE ? i18n("Sem conexão") : l->estado == SENSE_SAUDE_DESLIGADO ? i18n("Desligado") : i18n("Sem medida"));
  { float w = (float)txt_largura(TXT_VOD_20M, v);
    txtC(TXT_PAPEL_BODY_L, l->nome, TINTA_CORPO, x + 60.0f, yc, SAU_RW - 98.0f - w, a);
    txtC(TXT_VOD_20M, v, GFX_TOK_BYTES(NV_C_GLASS_MUT), dir - w, yc, w + 4.0f, a); }
}
static void desenharCenaSaude(float a) {
  int pag = senseacao_pagina_atual(), pagTot = senseacao_pagina_total(), ini = pag * SAU_POR_PAG, fim = ini + SAU_POR_PAG;
  float ys[SAU_POR_PAG], cab[SAU_POR_PAG], fimD;
  char head[200], sub[320], corpo[240];
  SenseSaudeConta ct;
  SenseSaudeSituacao sit = sauSituacao(&ct);
  SauEsq e = sauEsquerda();
  if (fim > sauN) fim = sauN;
  if (ini > fim) ini = fim;
  /* esquerda: manchete, os tracos (em dia, sem medida, lento, fora) e o apoio */
  sauManchete(head, sizeof head, sub, sizeof sub);
  blocoTit(TXT_SENSE_48, head, SAU_L, SAU_TOPO + 27.0f, sauTitLarg(head), SAU_TIT_LH, a, 2);
  if (e.tracos && ct.total > 0) {
    float y = SAU_TOPO + (float)e.nTit * SAU_TIT_LH + 28.0f, passo = 27.0f, x = SAU_L;
    int resto = ct.total - ct.ok - ct.lento - ct.fora;
    char k[64];
    if (passo * (float)ct.total > 432.0f) passo = 432.0f / (float)ct.total;
    for (int i = 0; i < ct.total; i++, x += passo) {
      GfxRect t = { x, y, passo > 9.0f ? passo - 5.0f : passo * 0.6f, 10.0f };
      if (i < ct.ok) gfx_cor(t, 0.5f, SAU_COR3(SAU_VERDE), a);
      else if (i < ct.ok + resto) gfx_cor(t, 0.5f, 1, 1, 1, 0.28f * a);
      else if (i < ct.ok + resto + ct.lento) gfx_cor(t, 0.5f, SAU_COR3(SAU_AMBAR), a);
      else gfx_cor(t, 0.5f, SAU_COR3(SAU_ROSA), a);
    }
    snprintf(k, sizeof k, i18n("%d de %d em dia"), ct.ok, ct.total);
    txtC(TXT_PAPEL_BODY_L, k, 213, 220, 234, x + 11.0f, y + 5.0f, SAU_L + SAU_LW - x - 11.0f, a);
  }
  if (sub[0]) blocoC(TXT_V2_24, sub, 201, 210, 228, SAU_L, e.ySub, SAU_LW, SAU_SUB_LH, a, 3);
  /* direita */
  fimD = sauLinhasY(ini, fim, ys, cab);
  for (int i = ini; i < fim; i++)
    if (cab[i - ini] >= 0.0f) {   /* uma tabela por grupo */
      int c = sauClasse(&sauLin[i]), n = 1, semRede = sauLin[i].estado == SENSE_SAUDE_OFFLINE;
      float y = cab[i - ini];
      const char *dir;
      while (i + n < fim && sauClasse(&sauLin[i + n]) == c) n++;
      sauCartaoNeutro((GfxRect){ SAU_R, y, SAU_RW, SAU_CAB + SAU_LINHA * (float)n }, 22.0f, a);
      if (c == SAU_OK) {
        gfx_icone((GfxRect){ SAU_R + 22.0f, y + 16.0f, 20.0f, 20.0f }, "aj_circle-check", SAU_COR3(SAU_VERDE), a);
        txtC(TXT_VOD_20M, i18n("Serviços em dia"), SAU_VERDE, SAU_R + 52.0f, y + 26.0f, 320.0f, a);
        dir = i18n("Tempo de resposta");
        txtC(TXT_VOD_20M, dir, GFX_TOK_BYTES(NV_C_GLASS_MUT), SAU_R + SAU_RW - 22.0f - (float)txt_largura(TXT_VOD_20M, dir), y + 26.0f, 280.0f, a);
      } else {
        gfx_icone((GfxRect){ SAU_R + 22.0f, y + 16.0f, 20.0f, 20.0f }, semRede ? "aj_wifi-off" : "aj_timer", GFX_TOK_RGB(NV_C_GLASS_FG), 0.78f * a);
        txtC(TXT_VOD_20M, i18n(sit == SENSE_SAUDE_SIT_OFFLINE || sit == SENSE_SAUDE_SIT_SEM_MEDIDAS ? "Serviços" : "Outros serviços"), TINTA_CORPO, SAU_R + 52.0f, y + 26.0f, 400.0f, a);
      }
    }
  for (int i = ini; i < fim; i++) {
    float dir = SAU_R + SAU_RW - 20.0f;
    if (sauClasse(&sauLin[i]) != SAU_PROB) { sauLinhaTabela(&sauLin[i], ys[i - ini], a); continue; }
    for (int k = 0; k < S.nTargs; k++) if (S.targs[k].tipo == TARG_RETOMAR_ADDON && S.targs[k].idx == i) dir = S.targs[k].r.x - 16.0f;
    sauProblema(&sauLin[i], ys[i - ini], dir, a);
  }
  if (sauMudou(corpo, sizeof corpo, NULL, 0))
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      if (t->tipo != TARG_ACAO_SEC || t->idx != 2) continue;
      { float h = sauMudouH(corpo), y = t->r.y + 75.0f - h;
        sauCartaoNeutro((GfxRect){ SAU_L, y, SAU_LW, h }, 24.0f, a);
        txtC(TXT_SENSE_24, i18n("O que o Sense mudou"), GFX_TOK_BYTES(NV_C_GLASS_FG), SAU_L + 26.0f, y + 39.0f, SAU_LW - 52.0f, a);
        blocoC(TXT_PAPEL_BODY, corpo, 213, 220, 234, SAU_L + 26.0f, y + 79.0f, SAU_LW - 52.0f, 28.0f, a, 3); }
    }
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    const char *ico = t->tipo == TARG_RETOMAR_ADDON ? "aj_play" : t->tipo == TARG_PAG_PROX ? "aj_chevron-right" : t->tipo == TARG_PAG_ANT ? "aj_chevron-left"
                    : t->tipo != TARG_ACAO_SEC ? NULL : !strcmp(t->id, "saude-diag") ? "aj_scan-line" : !strcmp(t->id, "saude-tentar") ? "aj_rotate-cw"
                    : !strcmp(t->id, "saude-tv") ? "aj_monitor" : "aj_undo-2";
    if (!ico) continue;
    desenharPilhaVidroIco(t->r, t->frase, 0, S.animTarg[i], a, 1, 0, ico);
    registrarAlvoRecorte(i, t->r);
    if (t->tipo == TARG_PAG_PROX || t->tipo == TARG_PAG_ANT) {
      char pl[32];
      snprintf(pl, sizeof pl, i18n("%d de %d"), pag + 1, pagTot);
      txtC(TXT_G18M, pl, TINTA_APOIO, t->r.x + t->r.w + 16.0f, t->r.y + 28.0f, 200.0f, a);
    }
  }
  (void)fimD;
}


static void desenharOverlay(float a) {
  const float x = SUI_X + SUI_PAD_X, larg = SUI_CONT_W;
  const char *titulo = S.overlay == OVERLAY_ERRO ? (S.resp.fala[0] ? S.resp.fala : i18n(SENSE_OVERLAY_ERRO))
                                                 : i18n(SENSE_LISTA_DESFEITA);
  tituloC(TXT_SENSE_40, titulo, x, SUI_Y + 143.0f - SUI_SOBE, larg, a);
  blocoC(TXT_PAPEL_BODY, S.overlayDescricao, TINTA_APOIO, x, S.overlayCorpoY, larg, SUI_LH_CORPO, a, 3);
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    desenharPilhaVidroIco(t->r, t->frase, 0, S.animTarg[i], a, 0, 0, overlayIcone(t->tipo));
    registrarAlvoRecorte(i, t->r);
  }
}

static void desenharCenaRepouso(float a) {
  if (S.ouvindo) return;   // unHGa: ilha com veu
  // O7-07 (rfEqe): manchete e quatro cartoes, cada um aceso de leve na cor do
  // proprio icone; foco = papel claro.
  txtC(TXT_SENSE_42, i18n("Como posso ajudar?"), TINTA_FALA, SUI_X + 46.0f, SUI_Y + 141.0f - SUI_SOBE, 900.0f, a);
  for (int i = 0; i < S.nTargs; i++) {
    static const int COR[4][3] = { { 164, 199, 255 }, { 255, 206, 146 }, { 185, 172, 255 }, { 139, 223, 208 } };
    const SuiTarg *t = &S.targs[i];
    if (t->tipo != TARG_SUG_IDLE || t->idx < 0 || t->idx > 3) continue;
    int k = t->idx;
    float f = S.animTarg[i] > 1.0f ? 1.0f : S.animTarg[i];
    GfxTransforma tr = cartaoIni(i);
    cartaoGuia(t->r, 26.0f, COR[k], f, a);
    discoGuia((GfxRect){ t->r.x + 22.0f, t->r.y + 28.0f, 58.0f, 58.0f }, O77_ICO[k], 33.0f, COR[k], f, a);
    txtC(TXT_SENSE_26, i18n(O77_TIT[k]), tintaMix(246, 16, f), tintaMix(248, 24, f), tintaMix(255, 39, f), t->r.x + 100.0f, t->r.y + 40.0f, t->r.w - 124.0f, a);
    txtC(TXT_PAPEL_BODY, t->frase, tintaMix(194, 74, f), tintaMix(206, 85, f), tintaMix(227, 112, f), t->r.x + 100.0f, t->r.y + 76.0f, t->r.w - 124.0f, a);
    gfx_transforma_por(tr);
    registrarAlvoRecorte(i, t->r);
  }
}

/* O1-01 (unHGa): sem palco. A pilula do relogio cresce para a esquerda e vira
 * a propria escuta: marca de 28, "Ouvindo…", fio, hora e avatar, sobre #0B1120
 * com o fio de luz na base, que sobe com a voz. A borda direita e a
 * do relogio em repouso, entao a hora e o rosto nao saem do lugar. */
static SenseLuz escutaLuz;
static Uint32 escutaLuzEm;
static void desenharEscutaCompacta(float a) {
  int red = ajustes_animacoes_reduzidas(), rel = ajustes_relogio_ligado();
  GfxRect c = ilha_relogio_repouso(), r;
  const char *rot = S.parcial[0] ? S.parcial : i18n("Ouvindo…");
  char hora[12] = "";
  static float larg; static Uint32 largEm;
  float wr = (float)txt_largura(TXT_VOD_20M, rot), wt = fminf(wr, 176.0f), wh = 0.0f, w, x, yc, u = red ? 1.0f : a, ct;
  if (rel) { horaBarra(hora, sizeof hora); wh = rel_vaga(rel_hora_w(hora)); }
  { Uint32 ag = SDL_GetTicks();   /* a fala entra no lugar e a pilula cresce com ela, ate 176 */
    if (red || !largEm || ag - largEm > 500u) larg = wt;
    else larg = anim_mola(larg, wt, (float)(ag - largEm) / 1000.0f, NV_MOTION_GLIDE_W);
    largEm = ag ? ag : 1u; wt = larg; }
  /* 17 ate o fio, 9 ate a vaga da hora; dai em diante, a capsula em repouso */
  w = 50.0f + wt + (rel ? 26.0f + wh + REL_COLA + REL_PAD : 18.0f);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 0.54f * a);
  r = (GfxRect){ 0, c.y, c.w + (w - c.w) * u, c.h };
  r.x = c.x + c.w - r.w; yc = r.y + r.h * 0.5f;
  gfx_sombra_caixa(r, r.h * 0.5f, 0.0f, 5.0f, 18.0f, corPx(0, 0, 0, 0.25f * a));
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_0B1120), a);
  { Uint32 agora = SDL_GetTicks();   /* a altura do fio segue a voz (MTIq8) */
    float voz = st_nivel ? anim_clamp(st_nivel(), 0.0f, 1.0f) : 0.0f;
    if (!escutaLuzEm || agora - escutaLuzEm > 500u) { sense_luz_zera(&escutaLuz); sense_luz_estado(&escutaLuz, SL_OUVINDO, 0.0f); }
    sense_luz_passo(&escutaLuz, escutaLuzEm ? (float)(agora - escutaLuzEm) / 1000.0f : 0.0f, voz, red);
    escutaLuzEm = agora ? agora : 1u;
    if (!sense_luz_desenhar(&escutaLuz, r, r.h * 0.5f, red, a))
      gfx_cor((GfxRect){ r.x + 28.0f, r.y + r.h - 9.0f, r.w - 56.0f, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_8C73FF), 0.3f * a); }
  gfx_anel(r, 0.5f, 1.0f, 1, 1, 1, 0.10f * a);
  x = r.x + r.w - w;   /* o conteudo fica ancorado a direita enquanto ela abre */
  if (rel) {
    float xh = x + 50.0f + wt + 26.0f;
    rel_so_hora(xh + wh, yc, hora, a);
    rel_fio(xh + wh + REL_GAP, yc, a);
    /* o mesmo rosto da pilula do relogio, na cor do perfil ($profile) */
    avatarRelogio(xh + wh + REL_COLA, yc, a);
  }
  ct = anim_clamp((u - 0.45f) / 0.55f, 0.0f, 1.0f) * a;
  if (ct < 0.01f) return;
  if (!sense_marca_desenhar(&escutaLuz, (GfxRect){ x + 14.0f, yc - 14.0f, 28.0f, 28.0f }, red, ct)) marcaSense((GfxRect){ x + 14.0f, yc - 14.0f, 28.0f, 28.0f }, ct);
  { GfxRecorteAnt ant = gfx_recorte_dentro(x + 50.0f, r.y, wt + 2.0f, r.h);
    TxtLinha l = txt_linha_bruta(TXT_VOD_20M, rot, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    float some = wr > wt + 2.0f ? 1.0f : 0.0f;   /* sobra: ficam as ultimas palavras, com a esquerda esmaecida */
    if (some <= 0.0f) txt_desenhar_alpha(l, x + 50.0f, yc - (float)l.h * 0.5f, ct);
    else for (int k = 0; k <= 8; k++) {   /* oito faixas de 5 px, da apagada a cheia */
      GfxRecorteAnt fx = gfx_recorte_dentro(x + 50.0f + 5.0f * (float)k, r.y, k < 8 ? 5.0f : wt, r.h);
      txt_desenhar_alpha(l, x + 50.0f + wt - (float)l.w, yc - (float)l.h * 0.5f, ct * (float)(k + 1) / 9.0f);
      gfx_recorte_voltar(fx);
    }
    gfx_recorte_voltar(ant); }
  if (rel) corTok((GfxRect){ x + 67.0f + wt, yc - 10.0f, 1.0f, 20.0f }, 0.0f, NV_C_GLASS_SEG_ON, ct);
}

#include "sensepausaui.h"

// O que ha dentro do palco, abaixo da barra.
static void desenharCena(float a) {
  if (S.pausa) {
    psDesenhar(a);
  } else if (S.overlay) {
    desenharOverlay(a);
  } else if (S.est == SENSE_EST_PENSANDO) {
    // Titulo do pedido (a fala, quando ja veio no job), os cinco cartazes
    // vazios no lugar exato da resposta e Cancelar pedido, sem icone (nX81D).
    float L = SUI_X + SUI_PAD_X;
    tituloC(TXT_SENSE_40, S.resp.fala[0] ? S.resp.fala : i18n(FT_SENSE_OV_PENSANDO), L, SUI_Y + 131.0f, SUI_CONT_W, a);
    for (int sk = 0; sk < 5; sk++) {
      GfxRect k = { L + (float)sk * (SUIP_PW + SUIP_PG), SUI_Y + 176.0f, SUIP_PW, SUIP_PH };
      corTok(k, normR(18.0f, k.h), ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_SEG, a);
      gfx_anel(k, normR(18.0f, k.h), 1.0f, 1, 1, 1, 0.07f * a);
    }
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      if (t->tipo != TARG_CANCELAR) continue;
      desenharPilhaVidroIco(t->r, "Cancelar pedido", 1, S.animTarg[i], a, 0, 0, NULL);
      registrarAlvoRecorte(i, t->r);
    }
  } else if (cenaSaude()) {
    desenharCenaSaude(a);
  } else if (S.est == SENSE_EST_PRONTO && S.resp.nBlocos > 0) {
    { GfxRect cr = capaRect();
      if (cr.w > 0.0f) {
        const SenseTitulo *st = &S.resp.blocos[0].titulos[0];
        cartaz(st->poster, tex_obter_larg(st->poster, cr.w), cr, 18.0f, 4.0f, 0.0f, a);
      } }
    desenharTituloCena(tituloCena(), a);
    desenharPaginaAoLadoTitulo(a);

    float curY = conteudoInicioY() - S.scrollY;
    for (int b = 0; b < S.resp.nBlocos; b++) {
      const SenseBloco *bl = &S.resp.blocos[b];
      if (bl->tipo == SENSE_B_TEXTO) {
        if (cenaJanela()) {   /* B4nOkh: apoio na linha da manchete e o relogio a direita */
          blocoC(TXT_PAPEL_BODY, bl->corpo, TINTA_APOIO, SUI_X + SUI_PAD_X, curY + 202.0f, SUI_CONT_W - 230.0f, SUI_LH_CORPO, a, 1);
          desenharRelogioJanela(SUI_X + 998.0f, curY + 210.0f, 85.0f, 0, a);
        } else   /* ECIpi: 21/400 em ate 800 de largura, 29 entre linhas */
          blocoC(TXT_PAPEL_BODY, bl->corpo, TINTA_CORPO, SUI_X + SUI_PAD_X, curY + 186.0f, larguraCorpo(), SUI_LH_CORPO, a, 5);
      } else if (bl->tipo == SENSE_B_FICHA) {
        blocoC(TXT_PAPEL_BODY, bl->corpo, TINTA_CORPO, SUI_X + SUI_PAD_X, curY + 186.0f, SUI_CONT_W, 28.0f, a, 2);
        float fy = curY + 172.0f + (bl->corpo[0] ? 66.0f : 0.0f);
        float cellW = (SUI_CONT_W - 60.0f) * 0.5f;
        for (int f = 0; f < bl->nFatos; f++) {
          int col = f % 2;
          int row = f / 2;
          GfxRect cell = { SUI_X + SUI_PAD_X + (float)col * (cellW + 20.0f), fy + (float)row * 52.0f, cellW, 46.0f };
          corTok(cell, normR((float)NV_R_COMPACT, cell.h), tokInfoBg(), mulSup(2.2f) * a);
          TxtLinha fk = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bl->fatos[f][0], TINTA_CORPO, 255, cell.w - 24.0f);
          TxtLinha fv = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, bl->fatos[f][1], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cell.w - 24.0f);
          txt_desenhar_alpha(fk, cell.x + 12.0f, cell.y + 4.0f, a);
          txt_desenhar_alpha(fv, cell.x + 12.0f, cell.y + 21.0f, a);
        }
      } else if (bl->tipo == SENSE_B_TITULOS) {
        int guia = cenaGuiadaResultado(), jan = cenaJanela(), leg = guia ? LEG_GUIADA : jan ? LEG_JANELA : sofaSessaoCena() ? LEG_SOFA : LEG_RESPOSTA;
        float L = SUI_X + SUI_PAD_X;
        if (guia && !guiadaPoucos()) txtC(TXT_EX_SUB, bl->corpo, TINTA_APOIO, L, curY + 191.0f, SUI_CONT_W, a);        /* SfyXN */
        else if (jan) txtC(TXT_PAPEL_BODY, bl->corpo, TINTA_APOIO, L, curY + 202.0f, SUI_CONT_W, a);                   /* HIAFt */
        else if (guia) txtC(TXT_PAPEL_BODY_L, bl->corpo, TINTA_APOIO, L, curY + 187.0f, SUI_CONT_W, a);                /* lsUsf, Fc5Pp */
        else txtC(TXT_PAPEL_BODY, bl->corpo, TINTA_CORPO, L, curY + 187.0f, SUI_CONT_W, a);
        for (int i = 0; i < S.nTargs; i++) {
          const SuiTarg *t = &S.targs[i];
          int ti = t->idx & 0xF;
          if (t->tipo != TARG_TITULO || (t->idx >> 4) != b || ti >= bl->nTitulos) continue;
          desenharPosterGrade(&bl->titulos[ti], t->r, S.animTarg[i], a, leg);
          if (jan) {   /* HIAFt: a barra diz quanto da janela o titulo ocupa; sem duracao, sem barra */
            int mins = minutosDe(&bl->titulos[ti]), total = senseacao_janela_segundos() / 60;
            if (mins > 0 && total > 0) {
              GfxRect tr = { t->r.x, t->r.y + 399.0f, t->r.w, 6.0f };
              float fr = (float)mins / (float)total;
              const float pos[2] = { 0, 1 };
              const unsigned cor[2] = { corPx(110, 224, 245, a), corPx(176, 158, 252, a) };
              if (fr > 1.0f) fr = 1.0f;
              gfx_cor(tr, .5f, 1, 1, 1, 0.18f * a);
              gfx_degrade((GfxRect){ tr.x, tr.y, tr.w * fr, 6.0f }, 3.0f, 1, 2, pos, cor);
            }
          }
          registrarAlvoRecorte(i, t->r);
        }
        if (jan) desenharRelogioJanela(SUI_X + 1080.0f, curY + 376.0f, 100.0f, 1, a);
      } else if (bl->tipo == SENSE_B_COMPARAR) {
        int cols = bl->nTitulos > 3 ? 3 : bl->nTitulos;
        for (int i = 0; i < S.nTargs; i++) {
          const SuiTarg *t = &S.targs[i];
          int c = t->idx & 0xF, tres = cols >= 3;
          if (t->tipo != TARG_TITULO || (t->idx >> 4) != b || c >= cols) continue;
          const SenseTitulo *st = &bl->titulos[c];
          GfxRect r = t->r, pr = tres ? (GfxRect){ r.x + 24.0f, r.y + 24.0f, 96.0f, 144.0f } : (GfxRect){ r.x + 24.0f, r.y + 26.0f, 256.0f, 384.0f };
          float f = S.animTarg[i] > 1.0f ? 1.0f : S.animTarg[i], rn = normR(26.0f, r.h);
          float tx = tres ? r.x + 136.0f : r.x + 304.0f, tw = r.x + r.w - 24.0f - tx;
          char meta[64];
          int duas = 0, mins = minutosDe(st);
          GfxTransforma tr = cartaoIni(i);
          /* UWCYc/nS9qV: coluna neutra; a focada clareia */
          if (ajustes_vidro()) gfx_cor(r, rn, 1, 1, 1, (0.04f + 0.08f * f) * a);
          else { corTok(r, rn, NV_C_SOLID_INFO, (1.0f - f) * a); corTok(r, rn, NV_C_SOLID_SEG_ON, f * a); }
          if (f > 0.01f) {
            if (ajustes_vidro_contorno()) gfx_anel_fora(r, rn, 3.0f, 2.0f, 1, 1, 1, 0.92f * f * a);
          }
          cartaz(st->poster, st->poster[0] ? texturaPosterSense(st, pr.w) : 0, pr, tres ? 12.0f : 18.0f, 4.0f, 0.0f, a);
          if (tres) {
            duas = (float)txt_largura(TXT_PAPEL_BODY_L, st->titulo) > tw - 10.0f;
            blocoC(TXT_PAPEL_BODY_L, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), tx, r.y + 36.0f, tw - 10.0f, 25.0f, a, 2);
          } else txtC(TXT_SENSE_28, st->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), tx, r.y + 43.0f, tw, a);
          if (mins > 0) snprintf(meta, sizeof meta, "%s%s%d min", st->ano, st->ano[0] ? " · " : "", mins);
          else snprintf(meta, sizeof meta, "%s%s%s", st->ano, (st->ano[0] && st->nota[0]) ? " · " : "", st->nota);
          txtC(TXT_SENSE_17M, meta, TINTA_CORPO, tx, r.y + (tres ? (duas ? 90.0f : 65.0f) : 74.0f), tw, a);
          /* rotulo e valor: empilhados com duas colunas, lado a lado com tres */
          for (int ff = 0, fila = 0; ff < 4; ff++) {
            const char *k = NULL, *v = NULL;
            int fidx = ff * cols + c;
            float yl, yv, vx = tres ? r.x + 146.0f : tx, vw = r.x + r.w - 24.0f - vx, passo = duas ? 44.0f : 49.0f;
            if (fidx < bl->nFatos) { k = bl->fatos[fidx][0]; v = bl->fatos[fidx][1]; }
            if ((!k || !v || !v[0]) && ff == 0 && st->motivo[0]) { k = i18n("Por quê"); v = st->motivo; }
            if (!k || !v || !v[0]) continue;
            if (tres) yl = yv = r.y + (duas ? 199.0f : 205.0f) + (float)fila * passo;
            else { yl = r.y + 111.0f + (float)fila * 63.5f; yv = yl + 23.0f; }
            if (tres && ff > 0 && (float)txt_largura(TXT_PAPEL_BODY_L, v) > vw) {
              yl += 12.5f;
              blocoC(TXT_PAPEL_BODY_L, v, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), vx, yv, vw, 25.0f, a, 2);
            } else if (ff == 0) txtC(TXT_PAPEL_BODY_L_STRONG, v, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), vx, yv, vw, a);
            else txtC(TXT_PAPEL_BODY_L, v, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), vx, yv, vw, a);
            txtC(TXT_SENSE_17M, k, TINTA_CORPO, tres ? r.x + 24.0f : tx, yl, tres ? 112.0f : tw, a);
            fila++;
          }
          desenharPilhaVidroIco((GfxRect){ tres ? r.x + 24.0f : tx, r.y + (tres ? 388.0f : 354.0f), 138.0f, 56.0f }, FT_SENSE_OV_ABRIR, 1, f, a, 0, 0, "aj_play");
          gfx_transforma_por(tr);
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
      curY = proximoBlocoY(b, curY);
    }

    // barra do fundo: paginacao + acoes interativas
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      float f = S.animTarg[i];
      if (t->tipo == TARG_TV_APLICAR || t->tipo == TARG_TV_DESFAZER) {
        desenharPilhaVidroIco(t->r, t->tipo == TARG_TV_APLICAR ? FT_SENSE_TV_APLICAR : FT_SENSE_TV_DESFAZER_TUDO,
                              1, f, a, 1, 0, t->tipo == TARG_TV_APLICAR ? "aj_check" : "aj_undo-2");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_PAG_ANT) {
        int disp = (senseacao_pagina_atual() > 0);
        desenharPilhaVidroIco(t->r, "Anterior", 1, f, disp ? a : a * 0.45f, 0, 0, "aj_chevron-left");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_PAG_PROX) {
        int disp = (senseacao_pagina_atual() + 1 < senseacao_pagina_total());
        desenharPilhaVidroIco(t->r, SENSE_ROT_PROXIMA, 1, f, disp ? a : a * 0.45f, 0, 0, "aj_chevron-right");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_E5_CONCLUIR) {
        int cnt5 = senseacao_escolha5_contagem();
        int pronto5 = (cnt5 == 5);
        char finBuf[64];
        /* QktOE/lPgMf: cinco trechos de 10 de altura com a luz do Sense, um por
           marca; a barra ocupa a largura ate o Concluir. */
        float bw = t->r.x - (pronto5 ? 21.0f : 13.0f) - (SUI_X + SUI_PAD_X), sw = (bw - 4.0f * 6.0f) / 5.0f, yc = t->r.y + 28.0f;
        if (pronto5) snprintf(finBuf, sizeof finBuf, "%s", i18n(FT_SENSE_ESCOLHA5_CONCLUIR));
        else snprintf(finBuf, sizeof finBuf, i18n("Concluir · %d de 5"), cnt5);
        desenharPilhaVidroIco(t->r, finBuf, 0, f, pronto5 || f > 0.05f ? a : a * 0.45f, pronto5, 0, "aj_check");
        for (int sg = 0; sg < 5; sg++) {
          GfxRect seg = { SUI_X + SUI_PAD_X + (float)sg * (sw + 6.0f), yc - 5.0f, sw, 10.0f };
          /* lPgMf: a mesma luz corre de um trecho para o outro */
          static const unsigned char LUZ[5][3][2] = { { { 151, 181 }, { 177, 157 }, { 122, 208 } }, { { 178, 156 }, { 150, 182 }, { 110, 219 } },
                                                      { { 175, 158 }, { 120, 210 }, { 130, 200 } }, { { 146, 185 }, { 113, 217 }, { 165, 168 } },
                                                      { { 115, 215 }, { 136, 195 }, { 177, 151 } } };
          const float pos[3] = { 0.0f, 0.5f, 1.0f };
          const unsigned cor[3] = { corPx(LUZ[sg][0][0], LUZ[sg][0][1], 255, a), corPx(LUZ[sg][1][0], LUZ[sg][1][1], 255, a),
                                    corPx(LUZ[sg][2][0], LUZ[sg][2][1], 255, a) };
          if (sg < cnt5) gfx_degrade(seg, 5.0f, 1, 3, pos, cor);
          else gfx_cor(seg, 0.5f, 1, 1, 1, 0.14f * a);
        }
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_SOFA_COMBINAR) {
        char comb[80];
        sofaRotuloCombinar(comb, sizeof comb);
        desenharPilhaVidroIco(t->r, comb, 0, f, senseacao_sofa_contagem() >= 2 ? a : a * 0.45f, senseacao_sofa_contagem() >= 2, 0, "aj_users");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_SOFA_ENCERRAR) {
        desenharPilhaVidroIco(t->r, FT_SENSE_SOFA_ENCERRAR, 1, f, a, 0, 0, "aj_log-out");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_SORTEAR) {
        desenharPilhaVidroIco(t->r, SENSE_ROT_SORTEAR, 1, f, a, 0, 0, "aj_shuffle");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_FIXAR) {
        desenharPilhaVidroIco(t->r, FT_SENSE_MIX_FIXAR_HOME, 1, f, a, 0, 0, "aj_pin");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_MIX_DESFAZER) {
        desenharPilhaVidroIco(t->r, FT_SENSE_OV_DESFAZER, 1, f, a, 0, 0, "aj_undo-2");
        registrarAlvoRecorte(i, t->r);
      } else if (t->tipo == TARG_SUG_RESP) {
        /* UWCYc: "Abrir no Comparar" leva o icone de colunas, nao o anel */
        if (strstr(t->frase, "ompar") && iconeDoRotulo(t->frase) && !strcmp(iconeDoRotulo(t->frase), "aj_play"))
          desenharPilhaVidroIco(t->r, t->frase, 0, f, a, 0, 0, "aj_columns-3");
        /* lsUsf/Fc5Pp: "Me ajuda a escolher de novo" sem icone */
        else if (cenaGuiadaResultado() && guiadaPoucos()) desenharPilhaVidroIco(t->r, t->frase, 0, f, a, 0, 0, NULL);
        else desenharPilhaVidro(t->r, t->frase, 0, f, a, 0, 1);
        registrarAlvoRecorte(i, t->r);
      }
    }

    if (S.temPagLabel) {   /* fE6E9: logo depois das pilulas de pagina, o que falta */
      int falta = 5 - senseacao_escolha5_contagem();
      char t[96];
      if (falta <= 0) copiarTxtUi(t, sizeof t, i18n("Suas escolhas ficam salvas"));
      else if (falta == 1) copiarTxtUi(t, sizeof t, i18n("Falta 1 para concluir"));
      else snprintf(t, sizeof t, i18n("Faltam %d para concluir"), falta);
      txtC(TXT_G18M, t, TINTA_APOIO, S.pagLabelRect.x, S.pagLabelRect.y + 28.0f, SUI_X + SUI_W - 24.0f - S.pagLabelRect.x, a);
    }
    { const char *st = mixStatusCorpo(&S.resp.blocos[0]);   /* D8S0lj: sob as pilulas */
      if (st)
        for (int i = 0; i < S.nTargs; i++)
          if (S.targs[i].tipo == TARG_MIX_SORTEAR)
            txtC(TXT_ILHA_TEXTO, st, TINTA_APOIO, SUI_X + SUI_PAD_X, S.targs[i].r.y + 92.0f, SUI_CONT_W, a); }
  } else {
    desenharCenaRepouso(a);
  }
}
// A cena anterior, pelo estado guardado quando ela trocou (80 ms de saida).
static void desenharCenaVelha(const SenseUi *cena, const int *ps, float a) {
  static SenseUi atual;
  int v, r;
  atual = S;
  psEstados(&v, &r);
  S = *cena;
  psPorEstados(ps[0], ps[1]);
  cenaSemAlvos = 1;
  desenharCena(a);
  cenaSemAlvos = 0;
  psPorEstados(v, r);
  S = atual;
}

void senseui_desenhar(Uint32 agora) {
  float a = S.alpha * S.alpha * (3.0f - 2.0f * S.alpha);   /* desaceleracao suave */
  a *= daDock ? revelarDock : 1;
  if (daDock && a < .001f) return;
  if (!S.aberta && a < 0.01f) return;

  ponteiro_camada();

  // Escuta compacta (O1-01): a pilula do relogio cresce para a esquerda.
  if (escutaCompacta()) { desenharEscutaCompacta(a); return; }

  GfxRect tela = {0, 0, NV_TELA_W, NV_TELA_H};
  if (S.daPausa) psFundo(tela, a);
  gfx_cor(tela, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), (S.veu > 0.0f ? S.veu : 0.854f) * a);
  gfx_vidro_cobrir();
  float stageH = S.palcoH > 8.0f ? S.palcoH : S.stageH > 8.0f ? S.stageH : 220.0f;
  float stageW = S.palcoW > 1.0f ? S.palcoW : SUI_W;
  GfxRect stage = { 1872.0f - stageW, SUI_Y, stageW, stageH };
  float conteudoA = 1.0f, campoA = 1.0f;
  if (formaP != 1.0f && !daDock) {
    GfxRect il = ilha_relogio_repouso();
    if (il.w > 1.0f) stage = (GfxRect){ anim_mistura(il.x, stage.x, formaP), anim_mistura(il.y, stage.y, formaP),
                                        anim_mistura(il.w, stage.w, formaP), anim_mistura(il.h, stage.h, formaP) };
    stageW = stage.w; stageH = stage.h;
  }
  if (!ajustes_animacoes_reduzidas()) {
    if (S.aberta) { campoA = anim_chegar(abreT - 0.08f); conteudoA = anim_chegar(abreT - 0.13f); }
    else if (!daDock) campoA = conteudoA = 1.0f - anim_sair(formaT);
  }
  S.dotDrawCalls = S.ouvindo || S.est == SENSE_EST_PENSANDO;   /* a luz viva e a da barra */
  float troca = palcoTroca, barraA = a;
  if (troca < 1.0f) desenharPalco(palcoDe, a * (1.0f - troca));
  desenharPalco(stage, (daDock ? a : fminf(1.0f, a * 3.0f)) * troca);
  if (abreT > 0.14f && abreT < 0.90f && S.aberta) {     /* o fio de luz da borda */
    static const float FP[4] = { 0.0f, 0.35f, 0.65f, 1.0f };
    float v = suaveU((abreT - 0.14f) / 0.76f), fa = sinf(3.14159265f * v) * a;
    const unsigned fc[4] = { corPx(87, 224, 255, 0), corPx(97, 184, 255, fa), corPx(125, 128, 255, fa), corPx(163, 108, 255, 0) };
    GfxRecorteAnt fr = gfx_recorte_dentro(stage.x + 30.0f, stage.y, stage.w - 60.0f, 2.0f);
    gfx_degrade((GfxRect){ stage.x - 420.0f + v * (stage.w + 420.0f), stage.y, 420.0f, 2.0f }, 0.0f, 1, 4, FP, fc);
    gfx_recorte_voltar(fr);
  }
  int crescendo = formaP != 1.0f && !daDock;   /* parado, a barra nao passa por recorte nenhum */
  GfxRecorteAnt tudo;
  if (crescendo) tudo = gfx_recorte_dentro(stage.x, stage.y, stage.w, stage.h);

  // Barra superior: pilula da frase + chrome da direita
  if (troca < 1.0f && fabsf(palcoDe.w - stageW) > 1.0f) {
    static SenseUi atual;
    float velhaA = anim_clamp(1.0f - troca * 2.2f, 0.0f, 1.0f);
    barraA = a * anim_clamp((troca - 0.4f) / 0.6f, 0.0f, 1.0f);
    if (velhaA > 0.0f) {
      atual = S;
      if (palcoComCena) S = cenaVelha;
      S.palcoW = palcoDe.w;
      desenharPilhaFrase(a * velhaA, agora);
      S = atual;
    }
  }
  desenharPilhaFrase(barraA * campoA, agora);
  if (crescendo) gfx_recorte_voltar(tudo);
  // A hora da pilula do app esta 20 px acima desta: uma so aparece depois que a
  // outra some, senao as duas ficavam a meio tom, dobradas.
  desenharChromeDireita(anim_clamp(a * 2.0f - 1.0f, 0.0f, 1.0f));

  // Conteudo dentro de area recortada
  if (stageH > 84.0f)
    gfx_recorte(stage.x + 4.0f, SUI_VIEW_Y - 2.0f, stage.w - 8.0f, stageH - 82.0f);
  else
    gfx_recorte(SUI_X + 4.0f, SUI_VIEW_Y - 2.0f, 1.0f, 1.0f);

  if (respT0 < 0.9f && !ajustes_animacoes_reduzidas()) gfx_cascata((float)NV_MOTION_ENTER_DY, respT0 - 0.13f, 7.0f * (float)NV_MOTION_STAGGER_MS / 1000.0f, 0.32f);
  GfxTransforma semBorda = gfx_transforma_ler();
  if (bordaX.x != 0.0f || bordaY.x != 0.0f) gfx_transformar_sobre(0.0f, 0.0f, 1.0f, bordaX.x, bordaY.x);
  // A que sai apaga no lugar e a nova comeca nos ultimos 40 ms dela: nem um quadro
  // de palco vazio, nem duas perguntas legiveis ao mesmo tempo.
  if (cenaSegura > 0.0f) desenharCenaVelha(&cenaAntes, cenaAntesPs, a);
  else {
    float u = anim_clamp(S.cenaT, 0.0f, 1.0f);
    if (cenaSaiA > 0.0f) desenharCenaVelha(&cenaVelha, cenaVelhaPs, a * cenaSaiA);
    if (cenaSaiA <= 0.0f || u > 0.0f) desenharCena(a * conteudoA * u * u * (3.0f - 2.0f * u));
  }
  gfx_transforma_por(semBorda);
  gfx_cascata(0.0f, 0.0f, 0.0f, 1.0f);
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
void senseui_shot_parcial(const char *t) { copiarTxtUi(S.parcial, sizeof S.parcial, t); }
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
  animarFocoAlvos(0.0f);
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

int senseui_pediu_tocar(void) {
  int v = S.pedTocar;
  S.pedTocar = 0;
  return v;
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
