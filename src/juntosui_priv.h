/* Fluxo 10 (Assistir Juntos): contrato privado compartilhado entre
 * src/juntosui.c, src/juntosui_sala.inc (Trilha A) e src/juntosui_player.inc (Trilha B).
 *
 * Onda 0.5 define tipos, constantes, contexto F10UiCtx, helpers puros de foco/cor
 * e assinaturas das duas trilhas para implementacao paralela sem conflito.
 * Nao edita src/juntosui.c na Onda 0.5; a costura ocorre na Onda 2.
 */
#ifndef NV_JUNTOSUI_PRIV_H
#define NV_JUNTOSUI_PRIV_H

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
#define F10_UI_FRIENDS_MAX 8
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
  int marcado;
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
  void (*abrir_trava)(void *u, const char *imdb, int t, int e, const char *donoNome);
  void (*encaminhar_ok_curto)(void *u, const SDL_Event *okEv);
} F10UiHost;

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
  F10SwapAnim statusSwap;
  int statusFrozenS;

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
  char ilhaTextoAnt[200];
  char ilhaRostoUrl[256];
  char ilhaRostoNome[64];
  char ilhaIcone[32];
  F10Spinner reconSpin;
  F10ChatLine chat[F10_UI_CHAT_MAX];
  F10ChatLine chatHist[F10_UI_CHAT_MAX];
  int chatHistN;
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

/* Foco de linha oficial (implementacao-c.md): bg, ink, detail e aro interno branco 2 px. */
static inline F10FocusPalette f10_ui_focus_palette(void) {
  return (F10FocusPalette){
    NV_C_FOCUS_ROW_BG,
    NV_C_FOCUS_ROW_INK,
    NV_C_FOCUS_ROW_DETAIL,
    2.0f
  };
}

/* Copia exatamente 1 codepoint UTF-8 valido (1..4 bytes, RFC 3629) sem truncar nem
 * corromper sequencias multibyte quando o buffer destino for curto. */
static inline void f10_utf8_inicial(const char *s, char *out, size_t n) {
  unsigned char b0, b1Min = 0x80u, b1Max = 0xBFu;
  size_t len = 1u, k;
  if (!out || n == 0u) return;
  if (n == 1u) { out[0] = '\0'; return; }
  if (!s || !s[0]) { out[0] = '?'; out[1] = '\0'; return; }
  b0 = (unsigned char)s[0];
  if (b0 <= 0x7Fu) {
    len = 1u;
  } else if (b0 >= 0xC2u && b0 <= 0xDFu) {
    len = 2u;
  } else if (b0 >= 0xE0u && b0 <= 0xEFu) {
    len = 3u;
    if (b0 == 0xE0u) b1Min = 0xA0u;
    else if (b0 == 0xEDu) b1Max = 0x9Fu;
  } else if (b0 >= 0xF0u && b0 <= 0xF4u) {
    len = 4u;
    if (b0 == 0xF0u) b1Min = 0x90u;
    else if (b0 == 0xF4u) b1Max = 0x8Fu;
  } else {
    out[0] = '?';
    out[1] = '\0';
    return;
  }
  for (k = 1u; k < len; k++) {
    unsigned char bk = (unsigned char)s[k];
    if (bk == 0u || (bk & 0xC0u) != 0x80u ||
        (k == 1u && (bk < b1Min || bk > b1Max))) {
      out[0] = '?';
      out[1] = '\0';
      return;
    }
  }
  if (len + 1u > n) {
    out[0] = '?';
    out[1] = '\0';
    return;
  }
  memcpy(out, s, len);
  out[len] = '\0';
  if (len == 1u && out[0] >= 'a' && out[0] <= 'z') {
    out[0] = (char)(out[0] - 32);
  }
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
