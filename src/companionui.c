/* Nuvio Companion — Nuvio 2.1 TV UI (Celulares S-15..S-23, S-38 + T8 do Fluxo 07).
 *
 * Celulares e Conectar sao PAGINAS (moldura 1824x984 em (48,48), raio 28): lista
 * 1300 em (72,184) gap 4, acoes em (96,440); Conectar com QR 400x400 branco raio
 * 28 em (96,200) + bloco de texto 1000 em (560,200). Permitir conexao (S-23) e
 * Celular conectado (S-38) sao a mesma FOLHA 760 em (580,260), raio 36, padding 48.
 * Veu de folha 30% Vidro / 42% Solido; blur de captura fixa (0 por quadro). */

#include "companionui.h"
#include "ajustes.h"
#include "anim.h"
#include "celbotao.h"
#include "gfx.h"
#include "idioma.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "text.h"
#ifndef TESTE_UI
#include "celular.h"
#include "faroltexto.h"
#include "farolvozui.h"
#include "modal21_topo.h"
#include "conviteui.h"
#include "okgesto.h"
#endif

#define NV_ESCALA_TELA_ATIVA
#define NV_TXT_TELA
#include "tela21.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef enum CompUiModo {
  COMP_UI_FECHADA = 0,
  COMP_UI_GERENCIAR,
  COMP_UI_PAREAR,
  COMP_UI_CONFIRMACAO
} CompUiModo;

/* T8: o que esta em movimento. */
enum { T8_NADA = 0, T8_CONECTAR, T8_ESTADO, T8_FOLHA };

/* Geometria do spec (1920x1080). */
#define CP_PAG_X       48.0f
#define CP_PAG_Y       48.0f
#define CP_PAG_W     1824.0f
#define CP_PAG_H      984.0f
#define CP_PAG_R       28.0f
#define CP_SAFE_X      96.0f
#define CP_LISTA_X     72.0f
#define CP_LISTA_Y    196.0f
#define CP_LISTA_W   1300.0f
#define CP_LINHA_H     68.0f
#define CP_LINHA_GAP   24.0f
#define CP_LISTA_VIS    3          /* linhas visiveis antes de rolar */
#define CP_ACOES_Y    440.0f
#define CP_QR_X        96.0f
#define CP_QR_Y       200.0f
#define CP_QR_L       400.0f
#define CP_TXT_X      560.0f
#define CP_TXT_Y      200.0f
#define CP_TXT_W     1000.0f
#define CP_FOLHA_X    580.0f
#define CP_FOLHA_Y    260.0f
#define CP_FOLHA_W    760.0f
#define CP_FOLHA_R     36.0f
#define CP_FOLHA_PAD   48.0f
#define CP_RODAPE_Y   944.0f       /* acao do rodape: 944 + 56 = 1000 <= 1032 */

static struct {
  CompUiModo         modo;
  int                aberta;
  float              entrada;

  /* Gerenciar celulares state */
  CompDispositivo    disps[COMP_MAX_DISPOSITIVOS];
  int                nDisps;
  int                gerRow;
  int                gerCol;
  float              gerScroll;
  float              gerScrollV;      /* velocidade da mola de 2a ordem */
  float              gerScrollAlvo;

  /* Parear celular state */
  CompPareamentoInfo parInfo;
  CompPareamentoInfo parAnt;          /* o estado que esta saindo (T8, no lugar) */
  int                parEscopo;
  int                parRow;     /* 0 = scope pill (when CRIANDO/PRONTO), 1 = footer buttons */
  int                parCol;
  float              parSegPos;
  float              parSegFoco;

  /* Confirmacao state (standalone dialog OR inline pending confirm) */
  CompConfirmacao    conf;
  int                confCol;    /* 0 = Permitir conexao, 1 = Recusar */

  /* T8: relogio proprio em ms, marco M e fila de 1 pre-M. */
  int                t8Kind;
  float              t8T, t8M, t8Tot;
  int                t8Mfeito;
  int                t8Fila;
  SDL_Keycode        t8Tecla;
  CompUiModo         modoAnt;
  int                folhaSaiConectado;   /* a folha vinha do S-23 e vai ao S-38 */

  /* Visual focus & toast */
  float              parBtnAnim[2];
  float              confBtnAnim[2];
  char               toast[COMP_AVISO_MAX];
  Uint32             toastAteMs;
  Uint32             ultRefreshMs;
} U;

static void copiar_ui_str(char *dst, size_t n, const char *src) {
  if (!dst || n == 0) return;
  if (!src) { dst[0] = '\0'; return; }
  snprintf(dst, n, "%s", src);
}

static void mostrar_toast(const char *msg, Uint32 agora) {
  if (!msg || !msg[0]) return;
  copiar_ui_str(U.toast, sizeof U.toast, msg);
  U.toastAteMs = agora + 3200u;
}

/* --- T8: um relogio so -------------------------------------------------- */

static void t8_iniciar(int kind, float mMs, float totMs) {
  int red = ajustes_animacoes_reduzidas_usuario();
  U.t8Kind = kind;
  U.t8T = 0.0f;
  U.t8M = red ? COMPUI_T8_RED_M_MS : mMs;
  U.t8Tot = red ? COMPUI_T8_RED_MS : totMs;
  U.t8Mfeito = 0;
  U.t8Fila = 0;
}

static int t8_ativo(void) { return U.t8Kind != T8_NADA; }
static int t8_antes_de_m(void) { return U.t8Kind != T8_NADA && !U.t8Mfeito; }

static void sincronizar_dispositivos_local(void) {
  U.nDisps = companion_dispositivos(U.disps, COMP_MAX_DISPOSITIVOS);
  if (U.nDisps <= 0) {
    U.gerRow = 0;
    if (U.gerCol > 1) U.gerCol = 0;
    U.gerScrollAlvo = 0.0f;
  } else {
    if (U.gerRow > U.nDisps) U.gerRow = U.nDisps;
    if (U.gerCol < 0 || U.gerCol > 1) U.gerCol = 0;
  }
}

static void ajustar_scroll_gerenciar(void) {
  const float rowPasso = CP_LINHA_H + CP_LINHA_GAP;
  const float visAlt = (float)CP_LISTA_VIS * CP_LINHA_H + (float)(CP_LISTA_VIS - 1) * CP_LINHA_GAP;
  float top = (U.gerRow < U.nDisps) ? (float)U.gerRow * rowPasso : 0.0f;
  if (U.gerRow >= U.nDisps) return;
  if (top < U.gerScrollAlvo) U.gerScrollAlvo = top;
  if (top + CP_LINHA_H > U.gerScrollAlvo + visAlt)
    U.gerScrollAlvo = top + CP_LINHA_H - visAlt;
  if (U.gerScrollAlvo < 0.0f) U.gerScrollAlvo = 0.0f;
}

static int tecla_ok(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}

static void tok_cor(GfxRect r, float raio, unsigned tok, float a) {
  gfx_cor(r, raio, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}

static void desenhar_icone_disco(float cx, float cy, float d, const char *icone,
                                 int acento, float a) {
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  float ir = 1.0f, ig = 1.0f, ib = 1.0f, alpha = 0.10f;
  if (acento) {
    ajustes_acento(&ir, &ig, &ib);
    alpha = 0.22f;
  }
  gfx_cor(r, 0.5f, ir, ig, ib, alpha * a);
  if (icone && icone[0]) {
    float s = d * 0.48f;
    float tr = 0.96f, tg = 0.96f, tb = 0.97f;
    if (acento) ajustes_acento_marca(&tr, &tg, &tb);
    gfx_icone((GfxRect){ cx - s * 0.5f, cy - s * 0.5f, s, s }, icone, tr, tg, tb, 0.95f * a);
  }
}

/* --- Pointer callbacks --------------------------------------------------- */

static void ptr_fechar(int a, int b) {
  (void)a; (void)b;
  if (t8_antes_de_m()) return;
  companionui_fechar();
}

static void ptr_ger_focar(int row, int col) {
  U.gerRow = row;
  U.gerCol = col;
  ajustar_scroll_gerenciar();
}

static void ptr_ger_ativar(int row, int col) {
  U.gerRow = row;
  U.gerCol = col;
  if (U.nDisps == 0) {
    companionui_abrir_parear();
    return;
  }
  if (row >= 0 && row < U.nDisps) {
    if (col == 0) {
      companion_chamar_celular(U.disps[row].celId, COMP_MOTIVO_CENTRAL);
      mostrar_toast(i18n("Chamando celular..."), SDL_GetTicks());
    } else {
      companion_revogar(U.disps[row].celId);
      sincronizar_dispositivos_local();
      mostrar_toast(i18n("Celular desconectado."), SDL_GetTicks());
    }
  } else {
    companionui_abrir_parear();
  }
}

static void ptr_par_escopo(int escopo, int b) {
  (void)b;
  U.parRow = 0;
  U.parCol = 0;
  if (U.parEscopo != (escopo ? 1 : 0)) {
    U.parEscopo = escopo ? 1 : 0;
    companion_iniciar_pareamento(U.parEscopo);
  }
}

static void ptr_par_escopo_focar(int escopo, int b) {
  (void)escopo; (void)b;
  U.parRow = 0;
}

static void ptr_par_rodape_focar(int col, int b) {
  (void)b;
  U.parRow = 1;
  U.parCol = col;
}

static void ptr_par_rodape_ativar(int col, int b) {
  CompParEstado est = U.parInfo.estado;
  (void)b;
  U.parRow = 1;
  U.parCol = col;

  if (est == COMP_PAR_PENDENTE) {
    if (col == 0) companion_confirmar_pareamento(U.parInfo.celId, 1);
    else companion_confirmar_pareamento(U.parInfo.celId, 0);
    return;
  }
  if (est == COMP_PAR_CONFIRMADO) {
    companionui_abrir_gerenciar();
    return;
  }
  if (est == COMP_PAR_EXPIRADO || est == COMP_PAR_RECUSADO || est == COMP_PAR_ERRO) {
    companion_iniciar_pareamento(U.parEscopo);
    return;
  }
  if (est == COMP_PAR_BLOQUEADO) {
    companionui_fechar();
    return;
  }
  companionui_abrir_gerenciar();
}

static void ptr_conf_focar(int col, int b) {
  (void)b;
  U.confCol = col ? 1 : 0;
}

static void ptr_conf_ativar(int col, int b) {
  (void)b;
  companion_confirmar_pareamento(U.conf.celId, col == 0 ? 1 : 0);
  companionui_fechar();
}

/* --- Public lifecycle ---------------------------------------------------- */

void companionui_abrir_gerenciar(void) {
  if (U.modo == COMP_UI_PAREAR && U.aberta)
    companion_cancelar_pareamento();
  U.modo = COMP_UI_GERENCIAR;
  U.aberta = 1;
  U.gerRow = 0;
  U.gerCol = 0;
  U.gerScroll = 0.0f;
  U.gerScrollV = 0.0f;
  U.gerScrollAlvo = 0.0f;
  U.parBtnAnim[0] = 1.0f;
  U.parBtnAnim[1] = 0.0f;
  U.toast[0] = '\0';
  U.t8Kind = T8_NADA;
  U.ultRefreshMs = SDL_GetTicks();
  if (ajustes_animacoes_reduzidas_usuario()) U.entrada = 1.0f;
  companion_recarregar_dispositivos();
  sincronizar_dispositivos_local();
  ponteiro_ocultar();
}

void companionui_abrir_parear(void) {
  int vinhaDeGerenciar = U.aberta && U.modo == COMP_UI_GERENCIAR;
  U.modoAnt = U.modo;
  U.modo = COMP_UI_PAREAR;
  U.aberta = 1;
  U.parEscopo = 0;
  U.parRow = 0;
  U.parCol = 0;
  U.parSegPos = 0.0f;
  U.parSegFoco = 1.0f;
  U.parBtnAnim[0] = 0.0f;
  U.parBtnAnim[1] = 0.0f;
  U.toast[0] = '\0';
  if (ajustes_animacoes_reduzidas_usuario()) U.entrada = 1.0f;
  companion_iniciar_pareamento(0);
  companion_estado_pareamento(&U.parInfo);
  U.parAnt = U.parInfo;
  /* T8 Conectar: a lista sai 0-120, M = 120 (foco e input passam ao QR), o QR
   * so e desenhado a partir de M e chega a alfa 1 aos 320 ms. */
  if (vinhaDeGerenciar) t8_iniciar(T8_CONECTAR, COMPUI_T8_CONECTAR_M_MS, COMPUI_T8_CONECTAR_MS);
  else U.t8Kind = T8_NADA;
  ponteiro_ocultar();
}

void companionui_abrir_confirmacao(const CompConfirmacao *c) {
  if (!c || !c->celId[0]) return;
  if (U.aberta && U.modo == COMP_UI_PAREAR &&
      U.parInfo.estado == COMP_PAR_PENDENTE &&
      strcmp(U.parInfo.celId, c->celId) == 0)
    return;
  U.modo = COMP_UI_CONFIRMACAO;
  U.aberta = 1;
  U.conf = *c;
  U.confCol = 0;
  U.confBtnAnim[0] = 1.0f;
  U.confBtnAnim[1] = 0.0f;
  U.toast[0] = '\0';
  U.t8Kind = T8_NADA;
  if (ajustes_animacoes_reduzidas_usuario()) U.entrada = 1.0f;
  ponteiro_ocultar();
}

void companionui_fechar(void) {
  if (!U.aberta && U.modo == COMP_UI_FECHADA) return;
  if (U.modo == COMP_UI_PAREAR)
    companion_cancelar_pareamento();
  U.aberta = 0;
  U.t8Kind = T8_NADA;
  if (ajustes_animacoes_reduzidas_usuario()) {
    U.entrada = 0.0f;
    U.modo = COMP_UI_FECHADA;
  }
}

int companionui_aberta(void) {
  return U.aberta || U.entrada > 0.01f;
}

static int evento_real(const SDL_Event *e);

int companionui_evento(const SDL_Event *e) {
  if (!U.aberta || !e) return 0;
  if (e->type != SDL_KEYDOWN) return 0;
  /* Marco M: ate M-1 o alvo de origem e a camada opaca. Back reverte (so o
   * Conectar tem origem a voltar); o resto fica na fila de 1 (a ultima vence)
   * e roda em M+1. */
  if (t8_antes_de_m()) {
    if (nv_tecla_voltar(e)) {
      if (U.t8Kind == T8_CONECTAR) {
        companion_cancelar_pareamento();
        U.modo = U.modoAnt == COMP_UI_FECHADA ? COMP_UI_GERENCIAR : U.modoAnt;
        U.t8Kind = T8_NADA;
      }
      return 1;
    }
    U.t8Tecla = e->key.keysym.sym;
    U.t8Fila = 1;
    return 1;
  }
  return evento_real(e);
}

static int evento_real(const SDL_Event *e) {
  SDL_Keycode k;
  if (nv_tecla_voltar(e)) {
    companionui_fechar();
    return 1;
  }

  k = e->key.keysym.sym;

  if (U.modo == COMP_UI_GERENCIAR) {
    if (U.nDisps == 0) {
      if (tecla_ok(k)) { companionui_abrir_parear(); return 1; }
      return 1;
    }

    if (k == SDLK_UP) {
      if (U.gerRow > 0) { U.gerRow--; ajustar_scroll_gerenciar(); }
      if (U.gerRow == U.nDisps) U.gerCol = 0;
      return 1;
    }
    if (k == SDLK_DOWN) {
      if (U.gerRow < U.nDisps) { U.gerRow++; ajustar_scroll_gerenciar(); }
      if (U.gerRow == U.nDisps) U.gerCol = 0;
      return 1;
    }
    /* A acao do rodape e uma so: sem coluna 1 desenhada, sem foco nela. */
    if (k == SDLK_LEFT) { U.gerCol = 0; return 1; }
    if (k == SDLK_RIGHT) { if (U.gerRow < U.nDisps) U.gerCol = 1; return 1; }
    if (tecla_ok(k)) {
      ptr_ger_ativar(U.gerRow, U.gerCol);
      return 1;
    }
    return 1;
  }

  if (U.modo == COMP_UI_PAREAR) {
    CompParEstado est = U.parInfo.estado;
    if (est == COMP_PAR_CRIANDO || est == COMP_PAR_PRONTO) {
      if (k == SDLK_UP) { U.parRow = 0; return 1; }
      if (k == SDLK_DOWN) { U.parRow = 1; U.parCol = 0; return 1; }
      if (U.parRow == 0) {
        if (k == SDLK_LEFT && U.parEscopo != 0) {
          ptr_par_escopo(0, 0);
          return 1;
        }
        if (k == SDLK_RIGHT && U.parEscopo != 1) {
          ptr_par_escopo(1, 0);
          return 1;
        }
        if (tecla_ok(k)) {
          ptr_par_escopo(U.parEscopo ? 0 : 1, 0);
          return 1;
        }
      } else {
        if (tecla_ok(k)) {
          ptr_par_rodape_ativar(0, 0);
          return 1;
        }
      }
      return 1;
    }

    if (est == COMP_PAR_BLOQUEADO) {
      if (tecla_ok(k)) { companionui_fechar(); return 1; }
      return 1;
    }

    /* PENDENTE tem 2 botoes (Permitir | Recusar); os demais, uma acao so. */
    if (est == COMP_PAR_PENDENTE) {
      if (k == SDLK_LEFT) { U.parCol = 0; return 1; }
      if (k == SDLK_RIGHT) { U.parCol = 1; return 1; }
    } else {
      U.parCol = 0;
    }
    if (tecla_ok(k)) {
      ptr_par_rodape_ativar(U.parCol, 0);
      return 1;
    }
    return 1;
  }

  if (U.modo == COMP_UI_CONFIRMACAO) {
    if (k == SDLK_LEFT) { U.confCol = 0; return 1; }
    if (k == SDLK_RIGHT) { U.confCol = 1; return 1; }
    if (tecla_ok(k)) {
      ptr_conf_ativar(U.confCol, 0);
      return 1;
    }
    return 1;
  }

  return 0;
}

#ifndef TESTE_UI
/* E03/E03a. O Farol continua dono da sessão local, da revisão e da volta.
 * A folha só intercepta FV_QR. Não disputa a fila com a Busca comum. */
static struct {
  Modal21P5 folha;
  char nome[COMP_NOME_MAX];
  char texto[COMP_CONSULTA_MAX];
  int foco, qr, saindo, teclado;
  float trocaMs;
} buscaVoz;
static OkGesto gestoBusca;

int companionui_busca_folha(void) {
  return farolvozui_estado() == FV_QR;
}

int companionui_busca_ativa(void) {
  return companionui_busca_folha() && buscaVoz.nome[0] && !buscaVoz.qr && !buscaVoz.saindo;
}

const char *companionui_busca_consulta(void) {
  return companionui_busca_ativa() ? buscaVoz.texto : "";
}

void companionui_busca_reset(void) {
  if (buscaVoz.qr) celb_qr_soltar();
  memset(&buscaVoz, 0, sizeof buscaVoz);
  memset(&gestoBusca, 0, sizeof gestoBusca);
}

static GfxRect buscaDestino(int qr) {
  return modal21_p5_destino_folha(MODAL21_FOLHA_W, qr ? 455.0f : 329.0f);
}

static void buscaIniciar(void) {
  if (buscaVoz.folha.estado != M21_FECHADO || buscaVoz.saindo) return;
  buscaVoz.qr = !companion_convidar_perfil(COMP_MOTIVO_BUSCA, buscaVoz.nome, sizeof buscaVoz.nome);
  /* No TPK, o QR também pode ter sido aberto pelo teclado da TV. */
  buscaVoz.teclado = !strcmp(farolvozui_rotulo_botao(), FT_ACAO_TECLADO_TV);
  buscaVoz.trocaMs = 160.0f;
  modal21_p5_abrir(&buscaVoz.folha, MODAL21_FORMA_FOLHA, modal21_p5_origem_padrao(),
                   0, buscaDestino(buscaVoz.qr), NV_R_ISLAND, 1, 0, ajustes_animacoes_reduzidas());
}

static void buscaLerEdicao(void) {
  char valor[COMP_CONSULTA_MAX];
  if (companionui_busca_ativa() && companion_pegar_busca(valor, sizeof valor))
    copiar_ui_str(buscaVoz.texto, sizeof buscaVoz.texto, valor);
}

static int buscaTemFrase(void) {
  return buscaVoz.texto[strspn(buscaVoz.texto, " \r\n\t")] != 0;
}

int companionui_busca_comando(const char *texto) {
  if (!companionui_busca_ativa()) return 0;
  if (texto && texto[0])
    copiar_ui_str(buscaVoz.texto, sizeof buscaVoz.texto, texto);
  return 1;
}

static void buscaSair(void) {
  buscaVoz.saindo = 1;
  modal21_p5_fechar(&buscaVoz.folha);
}

static const char *buscaAlternativa(void) {
  if (!buscaVoz.qr) return i18n("Usar código QR");
  return buscaVoz.teclado && !buscaVoz.nome[0] ? i18n(FT_ACAO_TECLADO_TV) : NULL;
}

static void buscaAtivar(int foco, int ignorado) {
  (void)ignorado;
  if (!companionui_busca_folha() || !modal21_p5_pode_ativar(&buscaVoz.folha)) return;
  if (foco && buscaVoz.qr) {
    if (buscaAlternativa() && farolvozui_abrir(farolvozui_volta_fase()))
      companionui_busca_reset();
    return;
  }
  if (foco) {
    buscaVoz.qr = 1;
    buscaVoz.foco = 0;
    buscaVoz.texto[0] = 0;
    buscaVoz.nome[0] = 0;
    buscaVoz.folha.destino = buscaDestino(1);
    buscaVoz.folha.curRect = buscaVoz.folha.destino;
    buscaVoz.trocaMs = (buscaVoz.folha.reduzida || ajustes_animacoes_reduzidas()) ? 160.0f : 0.0f;
    return;
  }
  buscaLerEdicao();
  if (companionui_busca_ativa() && buscaTemFrase()) {
    if (farolvozui_abrir_texto(buscaVoz.texto, farolvozui_volta_fase()))
      memset(&buscaVoz, 0, sizeof buscaVoz);
    return;
  }
  buscaSair();
}

int companionui_busca_evento(const SDL_Event *e) {
  if (!e) return 0;
  int folha = companionui_busca_folha();
  /* Um OK que abriu a revisão não pode também confirmar a busca. */
  if (okgesto_filtrar(&gestoBusca, e, folha ? 1 : -1, folha)) return 1;
  if (!folha) return 0;
  buscaIniciar();
  if (buscaVoz.saindo) return 1;
  int ativar = 0;
  if (modal21_p5_evento(&buscaVoz.folha, e, &ativar, NULL)) {
    if (buscaVoz.folha.estado == M21_FECHANDO || buscaVoz.folha.estado == M21_FECHADO)
      buscaVoz.saindo = 1;
    else if (ativar) buscaAtivar(buscaVoz.foco, 0);
  } else if (e->type == SDL_KEYDOWN) {
    SDL_Keycode k = e->key.keysym.sym;
    if (k == SDLK_DELETE && !e->key.repeat) buscaSair();
    if (k == SDLK_LEFT || k == SDLK_UP) buscaVoz.foco = 0;
    if (k == SDLK_RIGHT || k == SDLK_DOWN) buscaVoz.foco = buscaAlternativa() != NULL;
  }
  return 1;
}

int companionui_busca_atualizar(float dt, Uint32 agora, int *abriu, int *voltar) {
  if (!companionui_busca_folha()) return 0;
  buscaIniciar();
  Modal21P5 *folha = &buscaVoz.folha;
  modal21_p5_atualizar(folha, dt);
  if (buscaVoz.saindo) {
    if (folha->estado == M21_FECHADO) {
      farolvozui_fechar();
      companionui_busca_reset();
      if (voltar) *voltar = 1;
    }
    return 1;
  }
  buscaLerEdicao();
  if (buscaVoz.trocaMs < 160.0f) {
    if (folha->reduzida || ajustes_animacoes_reduzidas()) {
      buscaVoz.trocaMs = 160.0f;
    } else if (dt > 0.0f) {
      buscaVoz.trocaMs += dt * 1000.0f;
      if (buscaVoz.trocaMs > 160.0f) buscaVoz.trocaMs = 160.0f;
    }
  }
  farolvozui_atualizar(dt, agora, abriu, voltar);
  if (!companionui_busca_folha()) companionui_busca_reset();
  return 1;
}
#endif

void companionui_atualizar(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas_usuario();
#ifndef TESTE_UI
  /* O app publica o estado e atualiza a Busca de fundo antes do Resolver. */
  buscaLerEdicao();
#endif
  if (U.modo == COMP_UI_FECHADA && !U.aberta) return;

  if (red) {
    U.entrada = U.aberta ? 1.0f : 0.0f;
  } else {
    U.entrada = t21_entrada(U.entrada, dt, U.aberta);
  }
  if (!U.aberta && U.entrada <= 0.005f) {
    U.entrada = 0.0f;
    U.modo = COMP_UI_FECHADA;
    U.t8Kind = T8_NADA;
    return;
  }

  /* T8: fila de 1 roda em M+1; o relogio anda depois. */
  if (t8_ativo()) {
    if (U.t8Mfeito && U.t8Fila) {
      SDL_Event ev;
      memset(&ev, 0, sizeof ev);
      ev.type = SDL_KEYDOWN;
      ev.key.keysym.sym = U.t8Tecla;
      U.t8Fila = 0;
      if (U.aberta) evento_real(&ev);
    }
    if (t8_ativo()) {
      U.t8T += dt * 1000.0f;
      if (!U.t8Mfeito && U.t8T >= U.t8M) U.t8Mfeito = 1;
      if (U.t8T >= U.t8Tot) U.t8Kind = T8_NADA;
    }
  }

  /* Drain user-facing toast notifications while modal is visible. */
  if (U.aberta) {
    char av[COMP_AVISO_MAX];
    while (companion_pegar_aviso(av, sizeof av))
      mostrar_toast(av, agora);
  }

  if (U.modo == COMP_UI_GERENCIAR) {
    sincronizar_dispositivos_local();
    /* Mola de 2a ordem (NV_MOLA2_SCROLL), nao a de 1a ordem com a constante errada. */
    U.gerScroll = companionui_scroll_passo(&U.gerScrollV, U.gerScroll, U.gerScrollAlvo, dt, red);
    {
      float t0 = (U.nDisps == 0 && U.gerCol == 0) || (U.nDisps > 0 && U.gerRow == U.nDisps && U.gerCol == 0) ? 1.0f : 0.0f;
      U.parBtnAnim[0] = red ? t0 : anim_mola(U.parBtnAnim[0], t0, dt, NV_MOLA_FOCO);
      U.parBtnAnim[1] = 0.0f;
    }
    if (U.aberta && (Uint32)(agora - U.ultRefreshMs) >= 5000u) {
      U.ultRefreshMs = agora;
      companion_recarregar_dispositivos();
    }
  } else if (U.modo == COMP_UI_PAREAR) {
    CompPareamentoInfo prev = U.parInfo;
    CompParEstado antes = prev.estado;
    companion_estado_pareamento(&U.parInfo);
    if (antes != U.parInfo.estado) {
      /* T8 no lugar: QR e titulo parados; o texto sai 0-80, M = 80, entra 80-160.
       * PENDENTE -> CONFIRMADO e a folha parada que encolhe 364 -> 263 em 160 ms. */
      U.parAnt = prev;
      if (antes == COMP_PAR_PENDENTE && U.parInfo.estado == COMP_PAR_CONFIRMADO)
        t8_iniciar(T8_FOLHA, COMPUI_T8_ESTADO_M_MS, COMPUI_T8_FOLHA_MS);
      else
        t8_iniciar(T8_ESTADO, COMPUI_T8_ESTADO_M_MS, COMPUI_T8_ESTADO_MS);
      U.t8T = dt * 1000.0f;
      if (U.t8T >= U.t8M) U.t8Mfeito = 1;
    }
    if (antes != COMP_PAR_PENDENTE && U.parInfo.estado == COMP_PAR_PENDENTE) {
      U.parCol = 0;
      U.parRow = 1;
    } else if (antes != U.parInfo.estado &&
               (U.parInfo.estado == COMP_PAR_CONFIRMADO ||
                U.parInfo.estado == COMP_PAR_EXPIRADO ||
                U.parInfo.estado == COMP_PAR_RECUSADO ||
                U.parInfo.estado == COMP_PAR_ERRO)) {
      U.parCol = 0;
    }
    U.parSegPos = red ? (float)U.parEscopo
                      : anim_mola(U.parSegPos, (float)U.parEscopo, dt, NV_MOLA_FOCO);
    U.parSegFoco = red ? (U.parRow == 0 ? 1.0f : 0.0f)
                       : anim_mola(U.parSegFoco, U.parRow == 0 ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
    {
      int footerAtivo = (U.parInfo.estado != COMP_PAR_CRIANDO && U.parInfo.estado != COMP_PAR_PRONTO) || (U.parRow == 1);
      float t0 = (footerAtivo && U.parCol == 0) ? 1.0f : 0.0f;
      float t1 = (footerAtivo && U.parCol == 1 && U.parInfo.estado == COMP_PAR_PENDENTE) ? 1.0f : 0.0f;
      U.parBtnAnim[0] = red ? t0 : anim_mola(U.parBtnAnim[0], t0, dt, NV_MOLA_FOCO);
      U.parBtnAnim[1] = red ? t1 : anim_mola(U.parBtnAnim[1], t1, dt, NV_MOLA_FOCO);
    }
  } else if (U.modo == COMP_UI_CONFIRMACAO) {
    float t0 = (U.confCol == 0) ? 1.0f : 0.0f;
    float t1 = (U.confCol == 1) ? 1.0f : 0.0f;
    U.confBtnAnim[0] = red ? t0 : anim_mola(U.confBtnAnim[0], t0, dt, NV_MOLA_FOCO);
    U.confBtnAnim[1] = red ? t1 : anim_mola(U.confBtnAnim[1], t1, dt, NV_MOLA_FOCO);
  }
}

/* --- Rendering helpers --------------------------------------------------- */

#ifndef TESTE_UI
typedef struct {
  const char *nome, *url, *hora, *inicial, *texto, *alternativa;
  unsigned corBadge;
  int foco, qr;
  float trocaA;
} BuscaQuadro;

static void buscaLinha(TxtEstilo estilo, const char *texto, float x, float cy,
                       float largura, unsigned cor, float a) {
  TxtLinha l = txt_linha_corta_bruta(estilo, texto, GFX_TOK_BYTES(cor), 255, largura);
  txt_desenhar_alpha(l, x, cy - l.h * 0.5f, a * GFX_TOK_A(cor));
}

static void buscaRelogio(const BuscaQuadro *q, GfxRect box, float a) {
  float direita = box.x + box.w - 22.0f, cy = box.y + 32.0f;
  if (q->inicial && q->inicial[0]) {
    GfxRect avatar = { direita - 36.0f, cy - 18.0f, 36.0f, 36.0f };
    unsigned cor = q->corBadge ? q->corBadge : NV_C_PROFILE_1;
    gfx_cor(avatar, 0.5f, GFX_TOK_RGB(cor), a);
    gfx_cor(avatar, 0.5f, GFX_TOK_RGB(NV_C_GLASS_ISLAND), 0.58f * a);
    TxtLinha ini = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, q->inicial,
                                         GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 32.0f);
    txt_desenhar_alpha(ini, avatar.x + (avatar.w - ini.w) * 0.5f, cy - ini.h * 0.5f, a);
    direita = avatar.x - 15.0f;
    gfx_cor((GfxRect){ direita, cy - 10.0f, 1.0f, 20.0f }, 0,
            GFX_TOK_RGB(NV_C_GLASS_DIVIDER), a * GFX_TOK_A(NV_C_GLASS_DIVIDER));
    direita -= 14.0f;
  }
  if (q->hora && q->hora[0]) {
    TxtLinha hora = txt_linha(TXT_PAPEL_BODY, q->hora, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(hora, direita - hora.w, cy - hora.h * 0.5f, a);
  }
}

static void buscaEstado(const char *texto, float x, float cy, float largura, float pulso, float a) {
  gfx_cor((GfxRect){ x, cy - 5.0f, 10.0f, 10.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a * pulso);
  buscaLinha(TXT_PAPEL_BODY, texto, x + 22.0f, cy, largura - 22.0f, NV_C_GLASS_FG_66, a);
}

static GfxRect buscaBotao(GfxRect box, const char *alternativa) {
  float x = box.x + 32.0f, y = box.y + box.h - 32.0f - MODAL21_BOTAO_H;
  float largura = 282.0f;
  if (alternativa) {
    x += largura + MODAL21_BOTAO_GAP;
    largura = fminf(largura, modal21_botao_largura(alternativa, NULL));
  }
  return (GfxRect){ x, y, largura, MODAL21_BOTAO_H };
}

static void buscaDesenharQuadro(const Modal21P5 *folha, const BuscaQuadro *q, Uint32 agora, float alpha) {
  modal21_p5_desenhar_fundo(folha, alpha);
  GfxRecorteAnt recorte = modal21_p5_recorte_iniciar(folha);
  if (ajustes_vidro())
    gfx_cor(folha->curRect, folha->curRaio / folha->curRect.h, GFX_TOK_RGB(NV_C_GLASS_MODAL),
            GFX_TOK_A(NV_C_GLASS_MODAL) * 0.58f * alpha * folha->formaA);
  buscaRelogio(q, folha->curRect, alpha * folha->formaA);
  float a = folha->alfaConteudo * alpha;
  if (a > 0.002f) {
    GfxRect box = folha->destino;
    float x = box.x + 32.0f, y = box.y + 129.0f;
    float pulso = modal21_pulso(agora, folha->reduzida);
    float ta = a * q->trocaA;
    buscaLinha(TXT_PAPEL_TITLE, i18n("Digite ou fale"), x, box.y + 32.0f, 384.0f, NV_C_GLASS_FG, a);
    buscaLinha(TXT_PAPEL_BODY, i18n("Seu celular digita a frase para esta TV."),
               x, box.y + 90.5f, 576.0f, NV_C_GLASS_FG_66, a);
    if (!q->qr) {
      char titulo[COMP_NOME_MAX + 192];
      snprintf(titulo, sizeof titulo, i18n("Enviado para o celular de %s"), q->nome);
      gfx_icone((GfxRect){ x + 20.0f, y + 20.0f, 32.0f, 32.0f },
                "aj_smartphone", GFX_TOK_RGB(NV_C_GLASS_FG), ta);
      buscaLinha(TXT_PAPEL_TITLE, titulo, x + 96.0f, y + 19.5f, 480.0f, NV_C_GLASS_FG, ta);
      buscaEstado(q->texto ? q->texto : i18n("Aguardando a frase"),
                  x + 96.0f, y + 57.0f, 480.0f, pulso, ta);
    } else {
      celb_qr_desenhar_placa(q->url, x, y, 198.0f, NV_R_BADGE, ta);
      buscaEstado(i18n("Aguardando seu celular"), x + 230.0f, y + 99.0f, 346.0f, pulso, ta);
    }
    convite_botao(buscaBotao(box, NULL), q->texto ? i18n("Revisar") : i18n("Cancelar"),
                  NULL, !q->foco, ta);
    if (q->alternativa)
      convite_botao(buscaBotao(box, q->alternativa), q->alternativa, NULL, q->foco, ta);
  }
  modal21_p5_recorte_encerrar(recorte);
}

void companionui_busca_previa(const char *nome, const char *url, const char *hora,
                              const char *inicial, unsigned corBadge, int foco, Uint32 agora) {
  int qr = !nome || !nome[0];
  Modal21P5 folha = {0};
  BuscaQuadro q = { nome, url, hora, inicial, NULL, qr ? NULL : i18n("Usar código QR"),
                    corBadge, !qr && foco, qr, 1.0f };
  modal21_p5_abrir(&folha, MODAL21_FORMA_FOLHA, modal21_p5_origem_padrao(), 0,
                   buscaDestino(qr), NV_R_ISLAND, 1, 0, ajustes_animacoes_reduzidas());
  modal21_p5_atualizar(&folha, 1.0f);
  buscaDesenharQuadro(&folha, &q, agora, 1.0f);
}

static void buscaFocar(int foco, int ignorado) {
  (void)ignorado;
  if (companionui_busca_folha()) buscaVoz.foco = foco && buscaAlternativa();
}

void companionui_busca_desenhar(Uint32 agora, float alpha) {
  if (!companionui_busca_folha()) return;
  const Modal21P5 *folha = &buscaVoz.folha;
  char hora[16], inicial[8];
  unsigned cor;
  hora_tela_t(hora, sizeof hora, time(NULL));
  modal21_perfil_badge_(inicial, sizeof inicial, &cor);
  int red = folha->reduzida || ajustes_animacoes_reduzidas();
  BuscaQuadro q = { buscaVoz.nome, celular_url(), hora, inicial,
                    buscaTemFrase() ? buscaVoz.texto : NULL, buscaAlternativa(),
                    cor, buscaVoz.foco, buscaVoz.qr,
                    modal21_crossfade(buscaVoz.trocaMs, 160.0f, red) };
  buscaDesenharQuadro(folha, &q, agora, alpha);
  ponteiro_camada();
  if (modal21_p5_pode_ativar(folha)) {
    for (int i = 0; i < (q.alternativa ? 2 : 1); i++) {
      GfxRect r = buscaBotao(folha->curRect, i ? q.alternativa : NULL);
      ponteiro_alvo(r.x, r.y, r.w, r.h, buscaFocar, buscaAtivar, i, 0);
    }
  }
}
#endif

/* Blur de CAPTURA FIXA: uma captura antes do veu, 0 por quadro enquanto a folha
 * anima. 0 = Solido ou efeitosMinimos/leves (sem blur). */
static GLuint blurQuadro;

static GLuint blur_fixo(void) {
  if (!ajustes_vidro() || gfx_efeitos_leves() || gfx_efeitos_minimos()) return 0;
  return gfx_modal_blur_obter();
}

static void folha_material(GfxRect r, float raioPx, float a) {
  float raio;
  if (a <= 0.002f || r.w <= 0.0f || r.h <= 0.0f) return;
  raio = raioPx / r.h;
  if (raio > 0.5f) raio = 0.5f;
  gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f },
                 1, 0, .5f, 0, 0, 0, .36f * a, r, raioPx, a);
  if (blurQuadro) {
    int camAnt = gfx_vidro_camada;
    GLuint ant = gfx_vidro_fonte_fixa(blurQuadro);
    gfx_vidro_camada = 1;
    gfx_material_tv(r, raio, GFX_MAT_MODAL, a);
    gfx_vidro_fonte_fixa(ant);
    gfx_vidro_camada = camAnt;
  } else {
    gfx_material_tv(r, raio, GFX_MAT_MODAL, a);
  }
}

static void desenhar_pagina_base(float a, const char *titulo, float aTit) {
  (void)a;
  ponteiro_alvo(0.0f, 0.0f, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
  txt_desenhar_alpha(txt_linha_corta_bruta(TXT_ILHA_TITULO, titulo,
                                           T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, 1000.0f),
                     CP_SAFE_X, 62.0f, aTit);
}


static void desenhar_pill_aviso(float cx, float y, const char *msg, float a) {
  TxtLinha tl;
  GfxRect r;
  float padX = 18.0f;
  if (!msg || !msg[0]) return;
  tl = txt_linha_bruta(TXT_G18M, msg, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
  r = (GfxRect){ cx - (tl.w + padX * 2.0f) * 0.5f, y, (float)tl.w + padX * 2.0f, 38.0f };
  tok_cor(r, 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  txt_desenhar_alpha(tl, r.x + padX, r.y + (r.h - tl.h) * 0.5f, 0.92f * a);
}

/* S-15..S-22 Celulares (Aukin): full-bleed sobre o fundo ambiente, subtitulo
 * limpo sob Phones, linhas sem placa nem disco atras do icone, foco so no botao
 * ativo, Revoke sem lixeira e linha discreta de privacidade abaixo de + Conectar. */
static void desenhar_gerenciar_conteudo(float a, Uint32 agora, int ptr) {
  const char *rotAdd = i18n("Conectar celular");
  float wAdd = plrui_botao_largura(rotAdd, "aj_plus");
  float bx = CP_SAFE_X;
  float yAdd = U.nDisps >= 3 ? 472.0f : CP_ACOES_Y;

  if (U.nDisps > 0) {
    int con = companion_conectado_n();
    char sub[80];
    TxtLinha ts;
    if (con > 0) snprintf(sub, sizeof sub, i18n("%d online agora · %d pareados"), con, U.nDisps);
    else if (U.nDisps == 1) snprintf(sub, sizeof sub, "%s", i18n("1 pareado"));
    else snprintf(sub, sizeof sub, i18n("%d pareados"), U.nDisps);
    ts = txt_linha_corta_bruta(TXT_G18M, sub, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, 1000.0f);
    txt_desenhar_alpha(ts, CP_SAFE_X, 114.0f, T21_TEXT_SECONDARY * a);
  }

  if (U.nDisps == 0) {
    float tx = CP_SAFE_X + 80.0f;
    if (companion_carregando_dispositivos()) {
      TxtLinha tc = txt_linha_corta_bruta(TXT_G20M, i18n("Verificando celulares..."),
                                          T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, 900.0f);
      plrui_anel_solto(CP_SAFE_X + 32.0f, CP_LISTA_Y + 32.0f, 44.0f, agora, a);
      txt_desenhar_alpha(tc, tx, CP_LISTA_Y + 20.0f, T21_TEXT_SECONDARY * a);
    } else {
      TxtLinha tVazio = txt_linha_corta_bruta(TXT_G26B, i18n("Nenhum celular conectado."),
                                              T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, 1000.0f);
      desenhar_icone_disco(CP_SAFE_X + 32.0f, CP_LISTA_Y + 32.0f, 64.0f, "aj_smartphone", 0, a);
      txt_desenhar_alpha(tVazio, tx, CP_LISTA_Y + 2.0f, a);
      txt_bloco_bruto(TXT_G20M,
                      i18n("Conecte um celular para buscar, controlar a TV, votar em grupo, escrever resenhas longas e importar do Letterboxd."),
                      T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                      tx, CP_LISTA_Y + 44.0f, 1000.0f, 26.0f, T21_TEXT_SECONDARY * a, 2);
    }
  } else {
    const float passo = CP_LINHA_H + CP_LINHA_GAP;
    const float listAlt = (float)CP_LISTA_VIS * CP_LINHA_H + (float)(CP_LISTA_VIS - 1) * CP_LINHA_GAP;
    int i;
    gfx_recorte(0.0f, CP_LISTA_Y - 12.0f, NV_TELA_W, listAlt + 24.0f);
    for (i = 0; i < U.nDisps; i++) {
      const CompDispositivo *d = &U.disps[i];
      float ry = CP_LISTA_Y + (float)i * passo - U.gerScroll;
      GfxRect rowR = { CP_LISTA_X, ry, CP_LISTA_W, CP_LINHA_H };
      int selRow = (U.gerRow == i);
      char meta[160];
      const char *stTxt = d->online ? i18n("Online agora") : i18n("Desconectado");
      const char *escTxt = d->escopoCasa ? i18n("Perfis desta TV") : i18n("Só este perfil");
      const char *nomeD = d->nome[0] ? d->nome : i18n("Celular");
      TxtLinha tNome, tMeta;
      float wChamar = plrui_botao_largura(i18n("Chamar"), "aj_bell");
      float wRev = plrui_botao_largura(i18n("Revogar"), NULL);
      float xRev = rowR.x + rowR.w - 16.0f - wRev;
      float xChamar = xRev - 14.0f - wChamar;
      float yAct = rowR.y + (rowR.h - T21_CTRL_H) * 0.5f;
      float tx = CP_SAFE_X + 64.0f;
      float tw = xChamar - tx - 24.0f;

      if (ry + CP_LINHA_H < CP_LISTA_Y - 12.0f || ry > CP_LISTA_Y + listAlt + 12.0f) continue;

      /* Icone outline limpo + ponto de status (sem circulo nem placa de linha). */
      gfx_icone((GfxRect){ CP_SAFE_X, rowR.y + (rowR.h - 26.0f) * 0.5f, 26.0f, 26.0f },
                "aj_smartphone", 0.92f, 0.92f, 0.95f, 0.85f * a);
      if (d->online)
        tok_cor((GfxRect){ CP_SAFE_X + 38.0f, rowR.y + rowR.h * 0.5f - 4.0f, 8.0f, 8.0f },
                0.5f, NV_C_STATUS_GREEN, a);

      tNome = txt_linha_corta_bruta(TXT_G23B, nomeD, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, (int)tw);
      txt_desenhar_alpha(tNome, tx, rowR.y + 8.0f, a);

      snprintf(meta, sizeof meta, "%s  ·  %s", stTxt, escTxt);
      tMeta = txt_linha_corta_bruta(TXT_G18R, meta, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, (int)tw);
      txt_desenhar_alpha(tMeta, tx, rowR.y + 38.0f, T21_TEXT_SECONDARY * a);

      plrui_botao(xChamar, yAct, i18n("Chamar"), "aj_bell",
                  (selRow && U.gerCol == 0) ? 1.0f : 0.0f, a);
      if (ptr) ponteiro_alvo(xChamar, yAct, wChamar, T21_CTRL_H, ptr_ger_focar, ptr_ger_ativar, i, 0);

      plrui_botao(xRev, yAct, i18n("Revogar"), NULL,
                  (selRow && U.gerCol == 1) ? 1.0f : 0.0f, a);
      if (ptr) ponteiro_alvo(xRev, yAct, wRev, T21_CTRL_H, ptr_ger_focar, ptr_ger_ativar, i, 1);
    }
    gfx_sem_recorte();
  }

  plrui_botao(bx, yAdd, rotAdd, "aj_plus", U.parBtnAnim[0], a);
  if (ptr) ponteiro_alvo(bx, yAdd, wAdd, T21_CTRL_H, ptr_ger_focar, ptr_ger_ativar, U.nDisps, 0);

  { TxtLinha tPriv = txt_linha_corta_bruta(TXT_G18R, i18n("PINs e senhas continuam só na TV."),
                                           T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, 1000.0f);
    txt_desenhar_alpha(tPriv, CP_SAFE_X, yAdd + T21_CTRL_H + 28.0f, T21_TEXT_SECONDARY * a); }

  if (U.toast[0] && (Sint32)(U.toastAteMs - agora) > 0)
    desenhar_pill_aviso(CP_PAG_X + CP_PAG_W * 0.5f, 880.0f, U.toast, a);
}

/* QR 400x400 branco raio 28 em (96,200). `qa` = alfa do cartao (vencido: 0,18). */
static void desenhar_qr(const CompPareamentoInfo *pi, float a, Uint32 agora) {
  CompParEstado est = pi->estado;
  GfxRect card = { CP_QR_X, CP_QR_Y, CP_QR_L, CP_QR_L };
  float cx = card.x + card.w * 0.5f;
  if (est == COMP_PAR_PRONTO && pi->url[0]) {
    char codFmt[24], tmp[64];
    TxtLinha tCod, tUrl, tTmp;
    celb_qr_desenhar_lado(pi->url, card.x, card.y, card.w, a);
    if (strlen(pi->codigo) == 6) snprintf(codFmt, sizeof codFmt, "%.3s %.3s", pi->codigo, pi->codigo + 3);
    else copiar_ui_str(codFmt, sizeof codFmt, pi->codigo);
    tCod = txt_linha_bruta(TXT_ILHA_TITULO, codFmt, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
    txt_desenhar_alpha(tCod, cx - tCod.w * 0.5f, card.y + card.h + 20.0f, a);
    tUrl = txt_linha_corta_bruta(TXT_G18R, pi->url, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, (int)(card.w - 24.0f));
    txt_desenhar_alpha(tUrl, cx - tUrl.w * 0.5f, card.y + card.h + 76.0f, 0.72f * a);
    { int rest = pi->restanteS > 0 ? pi->restanteS : 0;
      snprintf(tmp, sizeof tmp, i18n("Válido por %d:%02d"), rest / 60, rest % 60); }
    tTmp = txt_linha_bruta(TXT_G18M, tmp, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
    txt_desenhar_alpha(tTmp, cx - tTmp.w * 0.5f, card.y + card.h + 110.0f, T21_TEXT_SUPPORT * a);
    return;
  }
  if (est == COMP_PAR_CRIANDO) {
    TxtLinha tG = txt_linha_bruta(TXT_G20M, i18n("Preparando código..."), T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
    tok_cor(card, CP_PAG_R / card.h, 0xFFFFFFFFu, 0.18f * a);
    plrui_anel_solto(cx, card.y + 168.0f, 48.0f, agora, a);
    txt_desenhar_alpha(tG, cx - tG.w * 0.5f, card.y + 218.0f, T21_TEXT_SECONDARY * a);
    return;
  }
  /* Vencido / recusado / erro / bloqueado / folha por cima: o cartao fica, apagado. */
  if (pi->url[0] && est != COMP_PAR_BLOQUEADO) celb_qr_desenhar_lado(pi->url, card.x, card.y, card.w, 0.18f * a);
  else tok_cor(card, CP_PAG_R / card.h, 0xFFFFFFFFu, 0.18f * a);
}

/* O bloco de texto da direita (1000 em (560,200)) + a acao unica do rodape. */
static void desenhar_texto_parear(const CompPareamentoInfo *pi, float a, int ptr, Uint32 agora) {
  CompParEstado est = pi->estado;
  (void)agora;
  if (est == COMP_PAR_CRIANDO || est == COMP_PAR_PRONTO) {
    const char *rotSeg[2] = { i18n("Só este perfil"), i18n("Perfis desta TV") };
    const char *rotGer = i18n("Gerenciar celulares");
    float wGer = plrui_botao_largura(rotGer, "aj_smartphone");
    float dirX = CP_TXT_X, dirW = CP_TXT_W;
    TxtLinha tN1 = txt_linha_bruta(TXT_G18M, "1", T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
    TxtLinha tN2 = txt_linha_bruta(TXT_G18M, "2", T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
    TxtLinha tUsar = txt_linha_corta_bruta(TXT_G18M, i18n("Usar com"),
                                           T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, dirW);
    TxtLinha tLock = txt_linha_corta_bruta(TXT_G18M, i18n("PINs e senhas continuam só na TV."),
                                           T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, dirW - 68.0f);
    unsigned chip = ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
    float yS1 = CP_TXT_Y + 12.0f, yS2 = yS1 + 78.0f, yEsc = yS2 + 86.0f, wSegTot, wSeg0, yLock;
    GfxRect lockCard;

    tok_cor((GfxRect){ dirX, yS1, 34.0f, 34.0f }, 0.5f, chip, a);
    txt_desenhar_alpha(tN1, dirX + (34.0f - tN1.w) * 0.5f, yS1 + (34.0f - tN1.h) * 0.5f, a);
    txt_bloco_bruto(TXT_G22M, i18n("Aponte a câmera do celular para o código ao lado."),
                    T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                    dirX + 48.0f, yS1 + 2.0f, dirW - 52.0f, 28.0f, a, 2);

    tok_cor((GfxRect){ dirX, yS2, 34.0f, 34.0f }, 0.5f, chip, a);
    txt_desenhar_alpha(tN2, dirX + (34.0f - tN2.w) * 0.5f, yS2 + (34.0f - tN2.h) * 0.5f, a);
    txt_bloco_bruto(TXT_G22M, i18n("Confirme aqui na TV quando o aviso do celular aparecer."),
                    T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                    dirX + 48.0f, yS2 + 2.0f, dirW - 52.0f, 28.0f, a, 2);

    txt_desenhar_alpha(tUsar, dirX, yEsc, T21_TEXT_SECONDARY * a);
    wSegTot = plrui_seg_ex(rotSeg, NULL, 2, U.parEscopo, U.parSegPos, U.parSegFoco,
                           dirX, yEsc + 32.0f, a, 1);
    wSeg0 = plrui_seg_ex(rotSeg, NULL, 1, 0, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 1);
    if (ptr) {
      ponteiro_alvo(dirX, yEsc + 32.0f, wSeg0, 56.0f, ptr_par_escopo_focar, ptr_par_escopo, 0, 0);
      ponteiro_alvo(dirX + wSeg0, yEsc + 32.0f, wSegTot - wSeg0, 56.0f,
                    ptr_par_escopo_focar, ptr_par_escopo, 1, 0);
    }

    yLock = yEsc + 114.0f;
    lockCard = (GfxRect){ dirX, yLock, dirW, 56.0f };
    plrui_material_plano(lockCard, T21_R_ROW, a);
    gfx_icone((GfxRect){ lockCard.x + 18.0f, lockCard.y + 18.0f, 20.0f, 20.0f },
              "aj_lock", 0.90f, 0.90f, 0.94f, 0.72f * a);
    txt_desenhar_alpha(tLock, lockCard.x + 50.0f, lockCard.y + (lockCard.h - tLock.h) * 0.5f, 0.78f * a);
    txt_bloco_bruto(TXT_G18R,
                    i18n("Ajuda também a votar em grupo, escrever resenhas longas e importar do Letterboxd."),
                    T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                    dirX, yLock + 66.0f, dirW, 22.0f, T21_TEXT_SECONDARY * a, 2);

    plrui_botao(CP_SAFE_X, CP_RODAPE_Y, rotGer, "aj_smartphone", U.parBtnAnim[0], a);
    if (ptr) ponteiro_alvo(CP_SAFE_X, CP_RODAPE_Y, wGer, T21_CTRL_H,
                           ptr_par_rodape_focar, ptr_par_rodape_ativar, 0, 0);
    return;
  }

  /* VENCEU / RECUSADA / ERRO / BLOQUEADO: o estado fala no lugar do texto. */
  {
    const char *ico = "aj_smartphone", *tit = i18n("Conectar um celular"), *sub = "", *b0 = NULL;
    char corpoDyn[256] = {0};
    int acentoIco = 0;
    if (est == COMP_PAR_EXPIRADO) {
      tit = i18n("O código venceu");
      sub = i18n("Gere um novo código para conectar o celular.");
      b0 = i18n("Gerar novo código");
    } else if (est == COMP_PAR_RECUSADO) {
      ico = "aj_x";
      tit = i18n("Conexão recusada");
      sub = i18n("Nenhum celular foi conectado.");
      b0 = i18n("Abrir pareamento");
    } else if (est == COMP_PAR_BLOQUEADO) {
      ico = "aj_lock";
      tit = i18n("Disponível apenas em perfis adultos.");
      if (pi->erro[0] && strcmp(pi->erro, tit) != 0) copiar_ui_str(corpoDyn, sizeof corpoDyn, pi->erro);
    } else {
      ico = "aj_wifi-off";
      tit = i18n("Não foi possível conectar");
      copiar_ui_str(corpoDyn, sizeof corpoDyn,
                    pi->erro[0] ? pi->erro : i18n("Confira a conexão da TV e tente novamente."));
      b0 = i18n("Tentar novamente");
    }
    desenhar_icone_disco(CP_TXT_X + 34.0f, CP_TXT_Y + 34.0f, 68.0f, ico, acentoIco, a);
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_ILHA_TITULO, tit, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255,
                                             CP_TXT_W - 100.0f),
                       CP_TXT_X + 96.0f, CP_TXT_Y + 6.0f, a);
    if (sub[0])
      txt_bloco_bruto(TXT_G22M, sub, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                      CP_TXT_X, CP_TXT_Y + 100.0f, CP_TXT_W, 30.0f, T21_TEXT_SECONDARY * a, 2);
    if (corpoDyn[0])
      txt_bloco_bruto(TXT_G22M, corpoDyn, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                      CP_TXT_X, CP_TXT_Y + 100.0f, CP_TXT_W, 30.0f, 0.85f * a, 3);
    if (b0) {
      float w0 = plrui_botao_largura(b0, NULL);
      plrui_botao(CP_SAFE_X, CP_RODAPE_Y, b0, NULL, U.parBtnAnim[0], a);
      if (ptr) ponteiro_alvo(CP_SAFE_X, CP_RODAPE_Y, w0, T21_CTRL_H,
                             ptr_par_rodape_focar, ptr_par_rodape_ativar, 0, 0);
    }
  }
}

/* Folha 760 em (580,260), raio 36, padding 48: S-23 Permitir (364) / S-38 Conectado (263).
 * `conectado` escolhe o conteudo; `ac` e o alfa do conteudo (dip), `af` o da folha. */
static void desenhar_folha_conteudo(const GfxRect *fr, int conectado, float ac, const char *nomeC,
                                    int escopoCasa, const float *btnAnim,
                                    PonteiroFn focar, PonteiroFn ativar, int ptr) {
  float x0 = fr->x + CP_FOLHA_PAD, w0 = fr->w - 2.0f * CP_FOLHA_PAD, y0 = fr->y + CP_FOLHA_PAD;
  float yBtn = fr->y + fr->h - CP_FOLHA_PAD - T21_CTRL_H;
  if (ac <= 0.002f) return;
  if (!conectado) {
    const char *esc = escopoCasa ? i18n("Perfis desta TV") : i18n("Só este perfil");
    const char *rotAceitar = i18n("Permitir conexão"), *rotRecusar = i18n("Recusar");
    float wA = plrui_botao_largura(rotAceitar, "aj_check"), wR = plrui_botao_largura(rotRecusar, "aj_x");
    float xb = fr->x + (fr->w - (wA + T21_CTRL_GAP + wR)) * 0.5f;
    float cx = fr->x + fr->w * 0.5f;
    TxtLinha tTit = txt_linha_corta_bruta(TXT_G28B, i18n("Permitir esta conexão?"),
                                          T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w0);
    TxtLinha tNome = txt_linha_corta_bruta(TXT_G23B, nomeC, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w0);
    TxtLinha tEsc = txt_linha_corta_bruta(TXT_G18M, esc, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w0 - 24.0f);
    TxtLinha tLock = txt_linha_corta_bruta(TXT_G18M, i18n("PINs e senhas continuam só na TV."),
                                           T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w0);
    desenhar_icone_disco(cx, y0 + 28.0f, 56.0f, "aj_smartphone", 1, ac);
    txt_desenhar_alpha(tTit, cx - tTit.w * 0.5f, y0 + 64.0f, ac);
    txt_desenhar_alpha(tNome, cx - tNome.w * 0.5f, y0 + 106.0f, 0.92f * ac);
    tok_cor((GfxRect){ cx - ((float)tEsc.w + 24.0f) * 0.5f, y0 + 142.0f, (float)tEsc.w + 24.0f, 30.0f },
            0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, ac);
    txt_desenhar_alpha(tEsc, cx - tEsc.w * 0.5f, y0 + 142.0f + (30.0f - tEsc.h) * 0.5f, 0.85f * ac);
    txt_desenhar_alpha(tLock, cx - tLock.w * 0.5f, y0 + 182.0f, T21_TEXT_SUPPORT * ac);
    plrui_botao(xb, yBtn, rotAceitar, "aj_check", btnAnim[0], ac);
    plrui_botao(xb + wA + T21_CTRL_GAP, yBtn, rotRecusar, "aj_x", btnAnim[1], ac);
    if (ptr) {
      ponteiro_alvo(xb, yBtn, wA, T21_CTRL_H, focar, ativar, 0, 0);
      ponteiro_alvo(xb + wA + T21_CTRL_GAP, yBtn, wR, T21_CTRL_H, focar, ativar, 1, 0);
    }
  } else {
    const char *rot = i18n("Ver celulares");
    float w = plrui_botao_largura(rot, "aj_smartphone");
    TxtLinha tTit = txt_linha_corta_bruta(TXT_G28B, i18n("Celular conectado"),
                                          T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w0 - 80.0f);
    TxtLinha tNome = txt_linha_corta_bruta(TXT_G20M,
                                           nomeC[0] ? nomeC : i18n("Tudo pronto para usar o celular com a TV."),
                                           T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w0 - 80.0f);
    desenhar_icone_disco(x0 + 28.0f, y0 + 28.0f, 56.0f, "aj_circle-check", 1, ac);
    txt_desenhar_alpha(tTit, x0 + 76.0f, y0 + 2.0f, ac);
    txt_desenhar_alpha(tNome, x0 + 76.0f, y0 + 44.0f, T21_TEXT_SECONDARY * ac);
    plrui_botao(x0, yBtn, rot, "aj_smartphone", btnAnim[0], ac);
    if (ptr) ponteiro_alvo(x0, yBtn, w, T21_CTRL_H, focar, ativar, 0, 0);
  }
}

static void desenhar_folha(float a, float h, int conectado, float ac, const CompPareamentoInfo *pi,
                           int ptr) {
  GfxRect fr = { CP_FOLHA_X, CP_FOLHA_Y, CP_FOLHA_W, h };
  const char *nomeC = pi->celNome[0] ? pi->celNome : (conectado ? "" : i18n("Celular"));
  folha_material(fr, CP_FOLHA_R, a);
  ponteiro_alvo(fr.x, fr.y, fr.w, fr.h, NULL, NULL, 0, 0);
  desenhar_folha_conteudo(&fr, conectado, ac * a, nomeC, pi->celEscopoCasa, U.parBtnAnim,
                          ptr_par_rodape_focar, ptr_par_rodape_ativar, ptr);
}

static void desenhar_parear(float a, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas_usuario();
  const CompPareamentoInfo *pi = &U.parInfo;
  float aTxt = 1.0f, aGer = 0.0f, aPar = 1.0f, aTit = 1.0f, tT = U.t8T;
  int ptr = U.aberta && !t8_ativo();
  const char *titulo = "Conectar um celular";

  if (U.t8Kind == T8_CONECTAR) {
    /* A lista sai 0-120 (M); o QR so existe a partir de M e chega a 1 aos 320. */
    float sai = companionui_t8_sai(tT, U.t8M, red);
    float entra = companionui_t8_entra(tT, U.t8M, U.t8Tot, red);
    if (!U.t8Mfeito) { aGer = sai; aPar = 0.0f; aTit = sai; titulo = "Celulares"; }
    else { aPar = entra; aTit = entra; }
  } else if (U.t8Kind == T8_ESTADO) {
    if (!U.t8Mfeito) { pi = &U.parAnt; aTxt = companionui_t8_sai(tT, U.t8M, red); }
    else aTxt = companionui_t8_entra(tT, U.t8M, U.t8Tot, red);
  }

  desenhar_pagina_base(a, i18n(titulo), a * aTit);
  if (aGer > 0.002f) desenhar_gerenciar_conteudo(a * aGer, agora, 0);
  if (aPar <= 0.002f) return;

  /* QR e titulo ficam PARADOS nas trocas no lugar: o QR olha o estado de agora. */
  desenhar_qr(&U.parInfo, a * aPar, agora);

  if (U.t8Kind == T8_FOLHA) {
    float h = companionui_t8_altura(tT, red);
    if (!U.t8Mfeito) desenhar_folha(a, h, 0, companionui_t8_sai(tT, U.t8M, red), &U.parInfo, 0);
    else desenhar_folha(a, h, 1, companionui_t8_entra(tT, U.t8M, U.t8Tot, red), &U.parInfo, 0);
    return;
  }
  if (pi->estado == COMP_PAR_PENDENTE)
    desenhar_folha(a * aTxt, COMPUI_FOLHA_H_PERMITIR, 0, 1.0f, pi, ptr);
  else if (pi->estado == COMP_PAR_CONFIRMADO)
    desenhar_folha(a * aTxt, COMPUI_FOLHA_H_CONECTADO, 1, 1.0f, pi, ptr);
  else if (aTxt > 0.002f)
    desenhar_texto_parear(pi, a * aPar * aTxt, ptr, agora);
}

/* S-23 avulsa (pedido de conexao vindo do celular): a mesma folha 760 em (580,260). */
static void desenhar_confirmacao(float a) {
  CompPareamentoInfo pi;
  GfxRect fr = { CP_FOLHA_X, CP_FOLHA_Y, CP_FOLHA_W, COMPUI_FOLHA_H_PERMITIR };
  const char *nomeC = U.conf.celNome[0] ? U.conf.celNome : i18n("Celular");
  memset(&pi, 0, sizeof pi);
  folha_material(fr, CP_FOLHA_R, a);
  ponteiro_alvo(fr.x, fr.y, fr.w, fr.h, NULL, NULL, 0, 0);
  desenhar_folha_conteudo(&fr, 0, a, nomeC, U.conf.escopoCasa, U.confBtnAnim,
                          ptr_conf_focar, ptr_conf_ativar, U.aberta);
}

void companionui_desenhar(Uint32 agora) {
  float a;
  int vidro = ajustes_vidro();
  if (U.modo == COMP_UI_FECHADA || U.entrada <= 0.005f) return;
  a = anim_clamp(U.entrada, 0.0f, 1.0f);

  blurQuadro = blur_fixo();   /* 1 captura fixa, antes do veu */
  ESCALA_SE_COUBER_INI(NV_TELA_W, NV_TELA_H);
  /* Veu de folha: 30% Vidro / 42% Solido (nada de 72% preto cheio). */
  tok_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f,
          vidro ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO, a);
  if (vidro) gfx_vidro_cobrir();
  ponteiro_camada();
  ponteiro_alvo(0.0f, 0.0f, NV_TELA_W, NV_TELA_H, NULL, ptr_fechar, 0, 0);

  if (U.modo == COMP_UI_GERENCIAR) {
    desenhar_pagina_base(a, i18n("Celulares"), a);
    desenhar_gerenciar_conteudo(a, agora, U.aberta);
  } else if (U.modo == COMP_UI_PAREAR) {
    desenhar_parear(a, agora);
  } else if (U.modo == COMP_UI_CONFIRMACAO) {
    desenhar_confirmacao(a);
  }

  ESCALA_SE_COUBER_FIM();
}
