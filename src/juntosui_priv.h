/* Fluxo 10 (Assistir Juntos): contrato privado compartilhado entre
 * src/juntosui.c, src/juntosui_sala.inc (Trilha A) e src/juntosui_player.inc (Trilha B).
 *
 * Onda 0.5 define tipos, constantes, contexto F10UiCtx, helpers puros de foco/cor
 * e assinaturas das duas trilhas para implementacao paralela sem conflito.
 * Nao edita src/juntosui.c na Onda 0.5; a costura ocorre na Onda 2.
 */
#ifndef NV_JUNTOSUI_PRIV_H
#define NV_JUNTOSUI_PRIV_H

#include "focovivo.h"
#include "gfx.h"
#include "juntos.h"
#include "juntos_mov.h"
#include "juntos_regras.h"
#include "juntosmotor.h"
#include "juntosui.h"
#include "nv_tokens.h"
#include "ponteiro.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <stdint.h>
#include <string.h>

#define F10_UI_SEATS_MAX   5
#define F10_UI_FRIENDS_MAX 56
#define F10_UI_CHAT_MAX    3
#define F10_UI_REACOES_N   5
#define F10_UI_FRASES_N    3

/* Camadas unificadas do Fluxo 10 (compativeis com CAMADA_* de juntosui.c). */
typedef enum {
  F10_CAM_NADA = 0,
  F10_CAM_FOLHA,
  F10_CAM_CODIGO,
  F10_CAM_SALA,
  F10_CAM_SAIR,
  F10_CAM_PEDIDO,
  F10_CAM_REACOES,
  F10_CAM_FONTES,
  F10_CAM_PAINEL,
  F10_CAM_AJUSTES,
  F10_CAM_SAIR_ENTRAR,
  F10_CAM_PAUSA_PEDIDA,  /* P-06 T33: "<Nome> pediu uma pausa" (foco Continuar) */
  F10_CAM_CONTAGEM,      /* C-01..C-03: 3-2-1 monotono com Back nao pausando */
  F10_CAM_TRAVA,         /* P-23 T41b: Trava de serie (540,276 . 840x529) */
  F10_CAM_ESCREVER,
  F10_CAM_VOLTAR,
  F10_CAM_RESUMO,
  F10_CAM_N
} F10Camada;

/* Tipos de aviso unificado da Ilha (M9 / M11 / M15). */
typedef enum {
  F10_AVISO_NENHUM = 0,
  F10_AVISO_RECONECTANDO,   /* L-09 / P-08 */
  F10_AVISO_RECONECTADO,    /* P-09 */
  F10_AVISO_CAIU,           /* L-10 / P-10 (OK -> P-11) */
  F10_AVISO_SEM_FONTE,      /* L-12 */
  F10_AVISO_N05_ESPERA,     /* P-12 (453x64 em x1419, prazo vivo) */
  F10_AVISO_N02_CONTROLE,   /* P-14 (contagem regressiva de controle) */
  F10_AVISO_N02_POSSE,      /* P-15 (posse confirmada) */
  F10_AVISO_COMPANION,      /* P-16 (envio confirmado ao celular) */
  F10_AVISO_MSG,            /* P-04 (mensagem com rosto na Ilha) */
  F10_AVISO_TRAVA_SAIU,     /* P-22 (membro barrado saiu) */
  F10_AVISO_T39_DESCARTADA  /* D-01 (M15 no Detalhe) */
} F10IlhaAvisoTipo;

/* Linha de chat / reacao / frase exibida a direita do player (P-01 / M7). */
typedef struct {
  char quem[JSP_ID];
  char nome[JSP_NOME];
  char av[256];
  char icone[32];
  char txt[220];
  F10MsgKind kind;
  int viaCelular;
  uint64_t desdeMs;
  uint64_t ateMs;
  double yCur;
  int yInit;
} F10ChatLine;

/* Amigo listavel na folha Convidar (L-06..L-08) e no Painel (P-03). */
typedef struct {
  char id[JSP_ID];
  char nome[64];
  char av[512];
  int marcado, online;
} F10AmigoItem;

/* Tabela de callbacks da camada hospedeira (juntosui.c na Onda 2, mocks nos testes da Onda 1). */
typedef struct {
  void *u;
  int  (*vidro)(void *u);
  int  (*reduzido)(void *u);
  int  (*osd_visivel)(void *u);
  int  (*no_player)(void *u);
  void (*desenhar_relogio)(void *u, float rightEdge, float y, float a);
  void (*desenhar_fundo_lobby)(void *u, GfxRect tela, float a, double pushScale, double artAlpha);
  void (*desenhar_foco_linha)(void *u, GfxRect r, float raio, float alpha);
  void (*desenhar_ilha_aviso)(void *u, F10IlhaAvisoTipo tipo, const char *icone,
                              const char *rostoUrl, const char *rostoNome,
                              const char *texto, double wAtual, float g, float bodyA);
  void (*abrir_fontes)(void *u);
  void (*congelar_cena)(void *u);   /* antes de a sala sumir */
  void (*abrir_trava)(void *u, const char *imdb, int t, int e, const char *donoNome);
  void (*encaminhar_ok_curto)(void *u, const SDL_Event *okEv);
} F10UiHost;

/* Linha de status da ilha ja montada. A troca (M4) desenha a que saiu ate ela
 * apagar: sem a copia, a frase nova aparecia inteira, piscava e voltava. */
typedef struct {
  char txt[200], prontos[96], seg[24];
  uint32_t tok;
  int spin, aviso, falta;
} F10StatusLinha;

/* Contexto compartilhado entre juntosui.c, juntosui_sala.inc e juntosui_player.inc. */
typedef struct {
  F10UiHost host;

  /* Camadas e tempo */
  F10Camada camada;
  F10Camada camadaVisual;
  uint64_t agoraMs;
  Uint32 agoraTick32;
  float dt;
  int vidro;
  int reduzido;
  float origemX;
  float origemY;
  /* Tamanho da interface: tudo 0 em 100%. As pranchas de 1920x1080 ficam no meio
   * da tela virtual; `sobra` e o que ela tem a mais de cada lado, `margem` quanto
   * cada px de margem cresce para seguir no mesmo px real, e `canto` leva do meio
   * ao canto da hora. */
  float margem;
  float sobraX, sobraY;
  float cantoX, cantoY;

  /* Superficies M1..M15 com reversao continua em q4 */
  F10Surface surfSala;
  F10Surface surfAjustes;
  F10Surface surfConvite;
  F10Surface surfPergunta;
  F10Surface surfPainel;
  F10Surface surfRegua;
  F10Surface surfIlha;
  F10Surface surfFontes;
  F10Surface surfT39;
  F10Surface surfTrava;

  /* Guarda de abertura (<=1 direcao, descarta OK, Back reverte) */
  F10OpenGuard navGuard;

  /* Foco estavel por ID/membro (nunca reusar indice destrutivo) */
  F10FocusAnchor focoSala;
  F10FocusAnchor focoAjustes;
  F10FocusAnchor focoConvite;
  F10FocusAnchor focoPainel;
  F10FocusAnchor focoOpcoes;
  int focoRegua;       /* 0..4 reacoes, 5..7 frases (0..4 no infantil) */
  int focoPergunta;    /* 0 = acao segura (Ficar/Continuar), 1 = secundaria */
  int focoTrava;       /* 0 = Pedir licenca (segura), 1 = Usar PIN, 2 = Voltar */

  /* Sala / Lobby (Trilha A) */
  int plateia;  /* layout de TV */
  int lobbyAberto;
  int escolhendoFilme;
  int mostrarConvite;
  int forcarQr;
  int convCelAtivo;
  uint64_t convCelDesde;
  char convCelNome[F10_NAME_MAX];
  int conviteSobrePlayer;
  int arteFundoSolido;
  F10ArtFade artFade;
  double pushInSec;
  int retornarFocoEscolherFonte; /* L-13 -> Back devolve foco a Escolher fonte em L-12 */
  int t38SemFonteLocal;
  int t38NenhumaFonte;
  char seatMemberId[F10_UI_SEATS_MAX][JSP_ID];
  F10SeatAnim seatAnim[F10_UI_SEATS_MAX];
  double seatFocus[F10_UI_SEATS_MAX];
  F10Spinner seatSpin[F10_UI_SEATS_MAX];
  /* Cada lugar acompanha a PESSOA, nao o indice: quem fica desliza para o novo
   * lugar e quem saiu apaga onde estava (seatSaiu). x relativo ao centro. */
  float seatX[F10_UI_SEATS_MAX], seatVx[F10_UI_SEATS_MAX];
  JsMembro seatCopia[F10_UI_SEATS_MAX];
  JsMembro seatSaiu;
  int seatSaiuVazio, seatVis, seatPend;
  float seatFunde;     /* reduzido: a fileira inteira apaga e acende quando alguem entra ou sai */
  float rotuloJuntos;  /* 0 «Comecar agora», 1 «Comecar juntos»; no meio o rotulo esta apagado */
  float seatSaiuX, seatSaiuA;
  F10StatusLinha statusLinha;
  F10SwapAnim statusSwap;
  int statusFrozenS;
  int discosVoando;    /* contagem: os rostos ja sairam dos lugares */

  /* Contagem C-01..C-04 e Cinema M5/M6 (Trilha A) */
  F10Countdown countdown;
  uint64_t cdEnterMs;
  uint64_t cdSwapMs;
  int cdOldDigit;
  uint64_t cdExitMs;
  int cinemaAtivo;
  uint64_t cinemaStartMs;
  F10M6Queue cinemaQueue;

  /* D-01 T39 (Trilha A) */
  int t39Ativo;
  uint64_t t39DesdeMs;

  /* Player, Regua, Painel, N05/N02, Avisos e Chat (Trilha B) */
  F10Press okPress;
  SDL_Event okDownEv;
  double ringRecoilFill;
  uint64_t ringRecoilStartMs;
  int ringRecoiling;
  int painelModoQueda; /* 1 = P-11 (760x879), 0 = P-03 (760x842) */
  int painelAcaoMembroIdx; /* 0 = linha membro, 1 = Passar controle, 2 = Remover */
  F10IslandState island;
  F10IlhaAvisoTipo ilhaAvisoAtual;
  double ilhaLarguraAtual;
  double ilhaLarguraAlvo;
  char ilhaTexto[200];
  char ilhaTextoAnt[200];       /* o aviso que saiu, inteiro, ate apagar */
  F10IlhaAvisoTipo ilhaTipoAnt;
  char ilhaRostoUrlAnt[256];
  char ilhaRostoNomeAnt[64];
  char ilhaIconeAnt[32];
  char ilhaRostoUrl[256];
  char ilhaRostoNome[64];
  char ilhaIcone[32];
  F10Spinner reconSpin;
  F10ChatLine chat[F10_UI_CHAT_MAX];
  F10ChatLine chatHist[F10_UI_CHAT_MAX];
  int chatHistN;
  F10ChatLine chatHistSaiu;     /* a linha que a ultima chegada empurrou para fora */
  char pausaPedidaId[JSP_ID];
  char pausaPedidaNome[JSP_NOME];
  char pausaPedidaAv[256];

  /* Geracao QR / sessao e amigos */
  F10GenGuard genGuard;
  F10Spinner qrSpin;
  F10AmigoItem amigos[F10_UI_FRIENDS_MAX];
  int nAmigos;

  /* Flags de retorno para app.c */
  int pediuReproduzir;
  int pediuFecharPlayer;
  int pediuEscolherFilme;
  int pediuFontes;
  int pediuGrupo;

  /* Overrides de captura/teste e metadados preenchidos por juntosui.c. */
  char shotHora[16];
  char shotInicial[8];
  char shotCelNome[64];
  char shotMeta[256];
  char euAvatarNome[64];
  char euAvatarUrl[256];
  char travaTitulo[160];
  char travaThumb[512];
} F10UiCtx;

/* ---- Helpers puros de geometria, foco e paleta (zero hex literal) -------- */
static inline GfxRect f10_ui_rect(F10Rect r) {
  return (GfxRect){ (float)r.x, (float)r.y, (float)r.w, (float)r.h };
}

typedef struct {
  uint32_t bg;
  uint32_t ink;
  uint32_t detail;
  float inner_stroke_px;
} F10FocusPalette;

/* Foco vivo (focovivo.h): a cor do meio entre o repouso e o foco, e o rotulo
 * nos dois pesos cedendo um ao outro no lugar. As linhas sao brancas e a cor
 * entra no desenho: interpolar em txt_linha criaria textura por quadro. */
static inline uint32_t f10_meio(uint32_t repouso, uint32_t foco, float f) {
  uint32_t r = 0u;
  int k;
  if (f <= 0.0f) return repouso;
  if (f >= 1.0f) return foco;
  for (k = 0; k < 32; k += 8) {
    float a = (float)((repouso >> k) & 255u), b = (float)((foco >> k) & 255u);
    r |= (uint32_t)(a + (b - a) * f + 0.5f) << k;
  }
  return r;
}

/* Movimento reduzido: a caixa nao cresce, entra em fusao ja no tamanho final. */
static inline float f10_caixa_alfa(F10Frame fr, int reduzido) { return reduzido ? (float)f10_unit(fr.g) : 1.0f; }
/* Caixa que atravessa a tela (perguntas): o conteudo so aparece com ela perto
 * do lugar, para nao vir arrastado. */
static inline float f10_corpo_longe(F10Frame fr, int reduzido) {
  return (float)(reduzido ? fr.body : f10_unit((fr.g - 0.78) / 0.22));
}

typedef struct { TxtLinha l[2]; float w; } F10Rotulo;   /* w ja no meio do caminho */

static inline F10Rotulo f10_rotulo(TxtEstilo repouso, TxtEstilo foco, const char *s, float maxW, float f) {
  F10Rotulo r;
  r.l[0] = txt_linha_corta(repouso, s, 255, 255, 255, 255, maxW > 0.0f ? maxW : 4096.0f);
  r.l[1] = txt_linha_corta(foco, s, 255, 255, 255, 255, maxW > 0.0f ? maxW : 4096.0f);
  r.w = anim_mistura((float)r.l[0].w, (float)r.l[1].w, f);
  return r;
}

/* cy: centro vertical da linha. */
static inline void f10_rotulo_desenhar(const F10Rotulo *r, float x, float cy, uint32_t cor, float f, float a) {
  int i;
  for (i = 0; i < 2; i++) {
    float peso = i ? f : 1.0f - f;
    if (peso > 0.004f)
      txt_desenhar_tom(r->l[i], x, cy - (float)r->l[i].h * 0.5f, GFX_TOK_RGB(cor), a * peso * GFX_TOK_A(cor));
  }
}

/* Item estavel de foco para acoes nomeadas pelo icone, unico em cada superficie. */
static inline int f10_foco_id(const char *s) {
  uint32_t h = 2166136261u;
  for (; s && *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
  return (int)(h & 0x7fffffffu);
}

/* Foco de linha oficial (implementacao-c.md): bg, ink, detail e aro interno branco 2 px. */
static inline F10FocusPalette f10_ui_focus_palette(void) {
  return (F10FocusPalette){
    NV_C_FOCUS_ROW_BG,
    NV_C_FOCUS_ROW_INK,
    NV_C_FOCUS_ROW_DETAIL,
    2.0f
  };
}

#include "avatar_inicial.h"

static inline void f10_utf8_inicial(const char *s, char *out, size_t n) {
  avatar_inicial_utf8(s, out, n);
}

static inline uint32_t f10_ui_cor_perfil(const char *chave, int idx) {
  static const uint32_t PAL[6] = {
    NV_C_PROFILE_1, NV_C_PROFILE_2, NV_C_PROFILE_3,
    NV_C_PROFILE_4, NV_C_PROFILE_5, NV_C_PROFILE_6
  };
  if (chave && (!strcmp(chave, "Ana") || !strcmp(chave, "Você") ||
                !strcmp(chave, "nuvio:eu") || !strcmp(chave, "nuvio:0"))) return NV_C_PROFILE_1;
  if (chave && (!strcmp(chave, "Bia") || !strcmp(chave, "nuvio:b") || !strcmp(chave, "nuvio:2"))) return NV_C_PROFILE_2;
  if (chave && (!strcmp(chave, "Rafa") || !strcmp(chave, "nuvio:r") || !strcmp(chave, "nuvio:1"))) return NV_C_PROFILE_3;
  if (chave && (!strcmp(chave, "Caio") || !strcmp(chave, "nuvio:c") || !strcmp(chave, "nuvio:3"))) return NV_C_PROFILE_4;
  if (chave && (!strcmp(chave, "Dani") || !strcmp(chave, "Fabi"))) return NV_C_PROFILE_5;
  if (chave && (!strcmp(chave, "Gustavo"))) return NV_C_PROFILE_4;
  if (idx >= 0 && idx < 6) return PAL[idx % 6];
  {
    unsigned h = 2166136261u;
    if (chave) {
      const unsigned char *p;
      for (p = (const unsigned char *)chave; *p; p++) h = (h ^ *p) * 16777619u;
    }
    return PAL[h % 6u];
  }
}

/* Mapeamento canonico das 5 reacoes de P-02/P-21 (ordem: coracao, risada, fogo, festa, curtir). */
static inline const char *f10_ui_reacao_chave(int idx) {
  static const char *const K[F10_UI_REACOES_N] = {
    "coracao", "risada", "fogo", "festa", "curtir"
  };
  return (idx >= 0 && idx < F10_UI_REACOES_N) ? K[idx] : "";
}

static inline const char *f10_ui_reacao_icone(int idx) {
  static const char *const IC[F10_UI_REACOES_N] = {
    "jt_coracao", "jt_risada", "jt_fogo", "jt_festa", "jt_curtir"
  };
  return (idx >= 0 && idx < F10_UI_REACOES_N) ? IC[idx] : "";
}

static inline const char *f10_ui_frase_chave(int idx) {
  static const char *const FK[F10_UI_FRASES_N] = {
    "que_cena", "volta_10s", "ja_volto"
  };
  return (idx >= 0 && idx < F10_UI_FRASES_N) ? FK[idx] : "";
}

/* ---- Interface da Trilha A (src/juntosui_sala.inc) ----------------------- */
/* Implementada exclusivamente na Onda 1 - Trilha A (L-01..L-13, C-01..C-04, D-01). */
void  f10_sala_init(F10UiCtx *ctx);
void  f10_sala_abrir(F10UiCtx *ctx, uint64_t agoraMs);
void  f10_sala_fechar(F10UiCtx *ctx);
void  f10_sala_atualizar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs, float dt);
int   f10_sala_evento(F10UiCtx *ctx, const JsMotor *m, const SDL_Event *e, uint64_t agoraMs);
void  f10_sala_desenhar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs);
void  f10_sala_desenhar_contagem(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs);
void  f10_sala_desenhar_cinema(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs);
void  f10_sala_desenhar_t39(F10UiCtx *ctx, uint64_t agoraMs);
void  f10_sala_retorno_fontes(F10UiCtx *ctx, uint64_t agoraMs);
float f10_sala_bloco_fontes_h(const F10UiCtx *ctx, const JsMotor *m);
void  f10_sala_bloco_fontes_desenhar(F10UiCtx *ctx, const JsMotor *m,
                                     float x, float y, float w, float a);

/* ---- Interface da Trilha B (src/juntosui_player.inc) --------------------- */
/* Implementada exclusivamente na Onda 1 - Trilha B (P-01..P-23). */
void   f10_player_init(F10UiCtx *ctx);
void   f10_player_fechar(F10UiCtx *ctx);
void   f10_player_on_evento(F10UiCtx *ctx, const JsMotor *m, const JsEvento *ev, uint64_t agoraMs);
void   f10_player_atualizar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs, float dt);
int    f10_player_evento(F10UiCtx *ctx, const JsMotor *m, const SDL_Event *e, uint64_t agoraMs);
void   f10_player_desenhar(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs);
int    f10_player_abrir_regua(F10UiCtx *ctx, uint64_t agoraMs);
int    f10_player_abrir_painel(F10UiCtx *ctx, uint64_t agoraMs, int modoQueda);
void   f10_player_perguntar_sair(F10UiCtx *ctx, const JsMotor *m, uint64_t agoraMs);
void   f10_player_perguntar_pausa(F10UiCtx *ctx, const char *quemId, const char *quemNome,
                                  const char *rostoUrl, uint64_t agoraMs);
void   f10_player_cancelar_pressao_foco(F10UiCtx *ctx);
double f10_player_anel_carga(const F10UiCtx *ctx, uint64_t agoraMs, double *alphaOut);
int    f10_player_suprime_plrilha(const F10UiCtx *ctx);

#endif /* NV_JUNTOSUI_PRIV_H */
