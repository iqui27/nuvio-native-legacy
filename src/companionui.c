/* Nuvio Companion — Nuvio 2.1 TV UI modals (devices, QR pairing, explicit confirmation). */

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
  float              gerScrollAlvo;

  /* Parear celular state */
  CompPareamentoInfo parInfo;
  int                parEscopo;
  int                parRow;     /* 0 = scope pill (when CRIANDO/PRONTO), 1 = footer buttons */
  int                parCol;
  float              parSegPos;
  float              parSegFoco;

  /* Confirmacao state (standalone dialog OR inline pending confirm) */
  CompConfirmacao    conf;
  int                confCol;    /* 0 = Permitir conexao, 1 = Recusar */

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
  const float rowPasso = 104.0f;
  const float visAlt = 396.0f;
  float top = (U.gerRow < U.nDisps) ? (float)U.gerRow * rowPasso : 0.0f;
  if (U.gerRow >= U.nDisps) return;
  if (top < U.gerScrollAlvo) U.gerScrollAlvo = top;
  if (top + 92.0f > U.gerScrollAlvo + visAlt)
    U.gerScrollAlvo = top + 92.0f - visAlt;
  if (U.gerScrollAlvo < 0.0f) U.gerScrollAlvo = 0.0f;
}

static int tecla_ok(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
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
    if (col == 0) companionui_abrir_parear();
    else companionui_fechar();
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
    if (col == 0) companionui_abrir_parear();
    else companionui_fechar();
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
    if (col == 0) companionui_abrir_gerenciar();
    else companionui_fechar();
    return;
  }
  if (est == COMP_PAR_EXPIRADO || est == COMP_PAR_RECUSADO || est == COMP_PAR_ERRO) {
    if (col == 0) companion_iniciar_pareamento(U.parEscopo);
    else companionui_fechar();
    return;
  }
  if (est == COMP_PAR_BLOQUEADO) {
    companionui_fechar();
    return;
  }
  if (col == 0) companionui_abrir_gerenciar();
  else companionui_fechar();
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
  U.gerScrollAlvo = 0.0f;
  U.parBtnAnim[0] = 1.0f;
  U.parBtnAnim[1] = 0.0f;
  U.toast[0] = '\0';
  U.ultRefreshMs = SDL_GetTicks();
  if (ajustes_animacoes_reduzidas_usuario()) U.entrada = 1.0f;
  companion_recarregar_dispositivos();
  sincronizar_dispositivos_local();
  ponteiro_ocultar();
}

void companionui_abrir_parear(void) {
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
  if (ajustes_animacoes_reduzidas_usuario()) U.entrada = 1.0f;
  ponteiro_ocultar();
}

void companionui_fechar(void) {
  if (!U.aberta && U.modo == COMP_UI_FECHADA) return;
  if (U.modo == COMP_UI_PAREAR)
    companion_cancelar_pareamento();
  U.aberta = 0;
  if (ajustes_animacoes_reduzidas_usuario()) {
    U.entrada = 0.0f;
    U.modo = COMP_UI_FECHADA;
  }
}

int companionui_aberta(void) {
  return U.aberta || U.entrada > 0.01f;
}

int companionui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!U.aberta || !e) return 0;
  if (e->type != SDL_KEYDOWN) return 0;

  if (nv_tecla_voltar(e)) {
    companionui_fechar();
    return 1;
  }

  k = e->key.keysym.sym;

  if (U.modo == COMP_UI_GERENCIAR) {
    if (U.nDisps == 0) {
      if (k == SDLK_LEFT || k == SDLK_UP) { U.gerCol = 0; return 1; }
      if (k == SDLK_RIGHT || k == SDLK_DOWN) { U.gerCol = 1; return 1; }
      if (tecla_ok(k)) {
        if (U.gerCol == 0) companionui_abrir_parear();
        else companionui_fechar();
        return 1;
      }
      return 1;
    }

    if (k == SDLK_UP) {
      if (U.gerRow > 0) { U.gerRow--; ajustar_scroll_gerenciar(); }
      return 1;
    }
    if (k == SDLK_DOWN) {
      if (U.gerRow < U.nDisps) { U.gerRow++; ajustar_scroll_gerenciar(); }
      return 1;
    }
    if (k == SDLK_LEFT) { U.gerCol = 0; return 1; }
    if (k == SDLK_RIGHT) { U.gerCol = 1; return 1; }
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
      if (k == SDLK_DOWN) { U.parRow = 1; return 1; }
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
        if (k == SDLK_LEFT) { U.parCol = 0; return 1; }
        if (k == SDLK_RIGHT) { U.parCol = 1; return 1; }
        if (tecla_ok(k)) {
          ptr_par_rodape_ativar(U.parCol, 0);
          return 1;
        }
      }
      return 1;
    }

    if (est == COMP_PAR_BLOQUEADO) {
      if (tecla_ok(k)) { companionui_fechar(); return 1; }
      return 1;
    }

    /* PENDENTE, CONFIRMADO, EXPIRADO, RECUSADO, ERRO -> 2 buttons (0 / 1) */
    if (k == SDLK_LEFT) { U.parCol = 0; return 1; }
    if (k == SDLK_RIGHT) { U.parCol = 1; return 1; }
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
  modal21_p5_abrir(&buscaVoz.folha, MODAL21_FORMA_FOLHA, modal21_p5_origem_padrao(),
                   0, buscaDestino(buscaVoz.qr), NV_R_ISLAND, 1, 0, ajustes_animacoes_reduzidas());
  if (buscaVoz.folha.reduzida) modal21_p5_atualizar(&buscaVoz.folha, 1.0f);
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
  if (!companionui_busca_folha()) return 0;
  if (companionui_busca_ativa() && texto && texto[0])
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
    buscaVoz.folha.destino = buscaDestino(1);
    if (buscaVoz.folha.reduzida) {
      buscaVoz.folha.curRect = buscaVoz.folha.destino;
      buscaVoz.nome[0] = 0;
    }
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
  modal21_p5_atualizar(folha, folha->reduzida ? 1.0f : dt);
  if (buscaVoz.saindo) {
    if (folha->estado == M21_FECHADO) {
      farolvozui_fechar();
      companionui_busca_reset();
      if (voltar) *voltar = 1;
    }
    return 1;
  }
  buscaLerEdicao();
  if (buscaVoz.qr && buscaVoz.nome[0]) {
    buscaVoz.trocaMs += dt * 1000.0f;
    float p = modal21_crossfade(buscaVoz.trocaMs, 160.0f, folha->reduzida);
    folha->curRect.h = anim_mistura(buscaDestino(0).h, folha->destino.h, p);
    if (p >= 1.0f) buscaVoz.nome[0] = 0;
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
    return;
  }

  /* Drain user-facing toast notifications while modal is visible. */
  if (U.aberta) {
    char av[COMP_AVISO_MAX];
    while (companion_pegar_aviso(av, sizeof av))
      mostrar_toast(av, agora);
  }

  if (U.modo == COMP_UI_GERENCIAR) {
    sincronizar_dispositivos_local();
    U.gerScroll = red ? U.gerScrollAlvo : anim_mola(U.gerScroll, U.gerScrollAlvo, dt, T21_SCROLL);
    {
      float t0 = (U.nDisps == 0 && U.gerCol == 0) || (U.nDisps > 0 && U.gerRow == U.nDisps && U.gerCol == 0) ? 1.0f : 0.0f;
      float t1 = (U.nDisps == 0 && U.gerCol == 1) || (U.nDisps > 0 && U.gerRow == U.nDisps && U.gerCol == 1) ? 1.0f : 0.0f;
      U.parBtnAnim[0] = red ? t0 : anim_mola(U.parBtnAnim[0], t0, dt, NV_MOLA_FOCO);
      U.parBtnAnim[1] = red ? t1 : anim_mola(U.parBtnAnim[1], t1, dt, NV_MOLA_FOCO);
    }
    if (U.aberta && (Uint32)(agora - U.ultRefreshMs) >= 5000u) {
      U.ultRefreshMs = agora;
      companion_recarregar_dispositivos();
    }
  } else if (U.modo == COMP_UI_PAREAR) {
    CompParEstado antes = U.parInfo.estado;
    companion_estado_pareamento(&U.parInfo);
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
      float t1 = (footerAtivo && U.parCol == 1) ? 1.0f : 0.0f;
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
  int foco;
  float qr;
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
    buscaLinha(TXT_PAPEL_TITLE, i18n("Digite ou fale"), x, box.y + 32.0f, 384.0f, NV_C_GLASS_FG, a);
    buscaLinha(TXT_PAPEL_BODY, i18n("Seu celular digita a frase para esta TV."),
               x, box.y + 90.5f, 576.0f, NV_C_GLASS_FG_66, a);
    if (q->qr < 1.0f) {
      float enviado = a * (1.0f - q->qr);
      char titulo[COMP_NOME_MAX + 192];
      snprintf(titulo, sizeof titulo, i18n("Enviado para o celular de %s"), q->nome);
      gfx_icone((GfxRect){ x + 20.0f, y + 20.0f, 32.0f, 32.0f },
                "aj_smartphone", GFX_TOK_RGB(NV_C_GLASS_FG), enviado);
      buscaLinha(TXT_PAPEL_TITLE, titulo, x + 96.0f, y + 19.5f, 480.0f, NV_C_GLASS_FG, enviado);
      buscaEstado(q->texto ? q->texto : i18n("Aguardando a frase"),
                  x + 96.0f, y + 57.0f, 480.0f, pulso, enviado);
    }
    if (q->qr > 0.0f) {
      celb_qr_desenhar_placa(q->url, x, y, 198.0f, NV_R_BADGE, a * q->qr);
      buscaEstado(i18n("Aguardando seu celular"), x + 230.0f, y + 99.0f, 346.0f, pulso, a * q->qr);
    }
    box.h = anim_mistura(buscaDestino(0).h, buscaDestino(1).h, q->qr);
    convite_botao(buscaBotao(box, NULL), q->texto ? i18n("Revisar") : i18n("Cancelar"),
                  NULL, !q->foco, a);
    if (q->alternativa)
      convite_botao(buscaBotao(box, q->alternativa), q->alternativa, NULL, q->foco, a);
  }
  modal21_p5_recorte_encerrar(recorte);
}

void companionui_busca_previa(const char *nome, const char *url, const char *hora,
                              const char *inicial, unsigned corBadge, int foco, Uint32 agora) {
  int qr = !nome || !nome[0];
  Modal21P5 folha = {0};
  BuscaQuadro q = { nome, url, hora, inicial, NULL, qr ? NULL : i18n("Usar código QR"),
                    corBadge, !qr && foco, (float)qr };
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
  BuscaQuadro q = { buscaVoz.nome, celular_url(), hora, inicial,
                    buscaTemFrase() ? buscaVoz.texto : NULL, buscaAlternativa(),
                    cor, buscaVoz.foco, (float)buscaVoz.qr };
  if (buscaVoz.qr && buscaVoz.nome[0])
    q.qr = modal21_crossfade(buscaVoz.trocaMs, 160.0f, folha->reduzida);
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

static void desenhar_cabecalho_modal(GfxRect painel, float a, const char *icone,
                                     const char *titulo, const char *subtitulo) {
  float pad = T21_SHEET_PAD;
  float ix = painel.x + pad;
  float iy = painel.y + 34.0f;
  float maxW = painel.w - pad * 2.0f - 68.0f;
  TxtLinha tt = txt_linha_corta_bruta(TXT_ILHA_TITULO, titulo,
                                      T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, maxW);
  TxtLinha ts = txt_linha_corta_bruta(TXT_G20M, subtitulo,
                                      T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, maxW);

  desenhar_icone_disco(ix + 24.0f, iy + 26.0f, 48.0f, icone, 1, a);
  txt_desenhar_alpha(tt, ix + 64.0f, iy + 2.0f, a);
  if (subtitulo && subtitulo[0])
    txt_desenhar_alpha(ts, ix + 64.0f, iy + 48.0f, T21_TEXT_SECONDARY * a);
}

static float desenhar_bloco_centralizado(TxtEstilo est, const char *s, float cx, float y,
                                         float maxW, float lineH, float a, int maxLin) {
  char linha[320];
  const char *p = s;
  int lin = 0;
  if (!s || !s[0] || maxLin <= 0) return 0.0f;
  {
    TxtLinha tudo = txt_linha_bruta(est, s, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
    if ((float)tudo.w <= maxW) {
      txt_desenhar_alpha(tudo, cx - (float)tudo.w * 0.5f, y, a);
      return lineH;
    }
  }
  while (*p && lin < maxLin) {
    size_t len = 0;
    while (*p == ' ' || *p == '\t' || *p == '\n') p++;
    if (!*p) break;
    while (p[len]) {
      size_t ws = len;
      size_t tok, end;
      while (p[ws] == ' ' || p[ws] == '\t') ws++;
      if (p[ws] == '\n' || !p[ws]) {
        if (len == 0 && p[ws] == '\n') len = ws + 1;
        break;
      }
      tok = txt_token_tam(p + ws);
      if (tok == 0) break;
      end = ws + tok;
      if (end >= sizeof linha) break;
      memcpy(linha, p, end);
      linha[end] = '\0';
      if (len > 0 &&
          (float)txt_linha_bruta(est, linha, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255).w > maxW)
        break;
      len = end;
    }
    if (len == 0) break;
    {
      size_t vis = len;
      while (vis > 0 && (p[vis - 1] == ' ' || p[vis - 1] == '\t' || p[vis - 1] == '\n')) vis--;
      if (vis >= sizeof linha) vis = sizeof linha - 1;
      memcpy(linha, p, vis);
      linha[vis] = '\0';
    }
    {
      const char *resto = p + len;
      TxtLinha tl;
      while (*resto == ' ' || *resto == '\t' || *resto == '\n') resto++;
      if (lin == maxLin - 1 && *resto) {
        tl = txt_linha_corta_bruta(est, p, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, maxW);
      } else {
        tl = txt_linha_corta_bruta(est, linha, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, maxW);
      }
      txt_desenhar_alpha(tl, cx - (float)tl.w * 0.5f, y + (float)lin * lineH, a);
    }
    p += len;
    lin++;
  }
  return (float)lin * lineH;
}

static void desenhar_pill_aviso(float cx, float y, const char *msg, float a) {
  TxtLinha tl;
  GfxRect r;
  float padX = 18.0f;
  if (!msg || !msg[0]) return;
  tl = txt_linha_bruta(TXT_G18M, msg, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
  r = (GfxRect){ cx - (tl.w + padX * 2.0f) * 0.5f, y, (float)tl.w + padX * 2.0f, 38.0f };
  gfx_cor(r, 0.5f, 1.0f, 1.0f, 1.0f, 0.12f * a);
  txt_desenhar_alpha(tl, r.x + padX, r.y + (r.h - tl.h) * 0.5f, 0.92f * a);
}

static void desenhar_rodape_dicas(GfxRect painel, float yc, int arrows, float a) {
  if (arrows >= 2) {
    const char *teclas[] = { "← → ↑ ↓", "OK", "Voltar" };
    const char *rot[] = { "Navegar", "Escolher", "Fechar" };
    plrui_dicas(teclas, rot, 3, painel.x + painel.w - T21_SHEET_PAD, yc, 1, 0.90f * a);
  } else if (arrows == 1) {
    const char *teclas[] = { "← →", "OK", "Voltar" };
    const char *rot[] = { "Navegar", "Escolher", "Fechar" };
    plrui_dicas(teclas, rot, 3, painel.x + painel.w - T21_SHEET_PAD, yc, 1, 0.90f * a);
  } else {
    const char *teclas[] = { "OK", "Voltar" };
    const char *rot[] = { "Escolher", "Fechar" };
    plrui_dicas(teclas, rot, 2, painel.x + painel.w - T21_SHEET_PAD, yc, 1, 0.90f * a);
  }
}

static void desenhar_gerenciar(float a, Uint32 agora) {
  GfxRect painel = { (NV_TELA_W - 1040.0f) * 0.5f, (NV_TELA_H - 640.0f) * 0.5f, 1040.0f, 640.0f };
  float pad = T21_SHEET_PAD;
  float bx = painel.x + pad;
  float bw = painel.w - pad * 2.0f;
  float by = painel.y + 136.0f;

  t21_ilha_folha(painel, T21_R_MODAL, a);
  ponteiro_alvo(painel.x, painel.y, painel.w, painel.h, NULL, NULL, 0, 0);

  desenhar_cabecalho_modal(painel, a, "aj_smartphone",
                           i18n("Celulares"),
                           i18n("Busque, controle a TV, vote em grupo, escreva resenhas longas e importe do Letterboxd."));

  if (U.nDisps > 0) {
    int con = companion_conectado_n();
    if (con > 0) {
      char buf[48];
      TxtLinha tc;
      float px;
      snprintf(buf, sizeof buf, i18n("%d online agora"), con);
      tc = txt_linha_bruta(TXT_G18M, buf, 130, 238, 175, 255);
      px = painel.x + painel.w - pad - ((float)tc.w + 28.0f);
      gfx_cor((GfxRect){ px, painel.y + 42.0f, (float)tc.w + 28.0f, 34.0f },
              0.5f, 0.25f, 0.78f, 0.48f, 0.20f * a);
      txt_desenhar_alpha(tc, px + 14.0f, painel.y + 42.0f + (34.0f - tc.h) * 0.5f, a);
    }
  }

  if (U.nDisps == 0) {
    GfxRect card = { bx, by, bw, 408.0f };
    float cx = card.x + card.w * 0.5f;
    plrui_material_plano(card, T21_R_ROW, a);

    if (companion_carregando_dispositivos()) {
      TxtLinha tc = txt_linha_corta_bruta(TXT_G20M, i18n("Verificando celulares..."),
                                          T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, card.w - 48.0f);
      plrui_anel_solto(cx, card.y + 158.0f, 44.0f, agora, a);
      txt_desenhar_alpha(tc, cx - tc.w * 0.5f, card.y + 202.0f, T21_TEXT_SECONDARY * a);
      desenhar_rodape_dicas(painel, painel.y + painel.h - 34.0f, 0, a);
    } else {
      const char *rotCta = i18n("Conectar celular");
      const char *rotVoltar = i18n("Voltar");
      float wCta = plrui_botao_largura(rotCta, "aj_plus");
      float wVol = plrui_botao_largura(rotVoltar, NULL);
      float totW = wCta + T21_CTRL_GAP + wVol;
      float xBtn = cx - totW * 0.5f;
      float yBtn = card.y + 252.0f;
      TxtLinha tVazio = txt_linha_corta_bruta(TXT_G26B, i18n("Nenhum celular conectado."),
                                              T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, card.w - 48.0f);

      desenhar_icone_disco(cx, card.y + 94.0f, 64.0f, "aj_smartphone", 0, a);
      txt_desenhar_alpha(tVazio, cx - tVazio.w * 0.5f, card.y + 150.0f, a);
      desenhar_bloco_centralizado(
          TXT_G20M,
          i18n("Conecte um celular para buscar, controlar a TV, votar em grupo, escrever resenhas longas e importar do Letterboxd."),
          cx, card.y + 186.0f, card.w - 96.0f, 26.0f, T21_TEXT_SECONDARY * a, 2);

      plrui_botao(xBtn, yBtn, rotCta, "aj_plus", U.parBtnAnim[0], a);
      ponteiro_alvo(xBtn, yBtn, wCta, T21_CTRL_H, ptr_ger_focar, ptr_ger_ativar, 0, 0);

      plrui_botao(xBtn + wCta + T21_CTRL_GAP, yBtn, rotVoltar, NULL,
                  U.parBtnAnim[1], a);
      ponteiro_alvo(xBtn + wCta + T21_CTRL_GAP, yBtn, wVol, T21_CTRL_H,
                    ptr_ger_focar, ptr_ger_ativar, 0, 1);
      desenhar_rodape_dicas(painel, painel.y + painel.h - 34.0f, 1, a);
    }
  } else {
    const float rowH = 90.0f;
    const float rowGap = 12.0f;
    const float listAlt = 396.0f;
    int i;
    const char *rotAdd = i18n("Conectar celular");
    const char *rotVol = i18n("Voltar");
    float wAdd = plrui_botao_largura(rotAdd, "aj_plus");
    float wVol = plrui_botao_largura(rotVol, NULL);
    float yFoot = painel.y + painel.h - pad - T21_CTRL_H;

    for (i = 0; i < U.nDisps; i++) {
      const CompDispositivo *d = &U.disps[i];
      float ry = by + (float)i * (rowH + rowGap) - U.gerScroll;
      GfxRect rowR = { bx, ry, bw, rowH };
      int selRow = (U.gerRow == i);
      char meta[160];
      const char *stTxt = d->online ? i18n("Online agora") : i18n("Desconectado");
      const char *escTxt = d->escopoCasa ? i18n("Perfis desta TV") : i18n("Só este perfil");
      const char *nomeD = d->nome[0] ? d->nome : i18n("Celular");
      TxtLinha tNome, tMeta;
      float wChamar = plrui_botao_largura(i18n("Chamar"), "aj_bell");
      float wRev = plrui_botao_largura(i18n("Revogar"), "aj_trash-2");
      float xRev = rowR.x + rowR.w - 18.0f - wRev;
      float xChamar = xRev - 12.0f - wChamar;
      float yAct = rowR.y + (rowR.h - T21_CTRL_H) * 0.5f;

      if (ry + rowH < by - 4.0f || ry > by + listAlt + 4.0f) continue;

      gfx_cor(rowR, T21_R_ROW / rowR.h, 1.0f, 1.0f, 1.0f, (selRow ? 0.09f : 0.045f) * a);
      if (selRow) plrui_linha_foco(rowR, T21_R_ROW, a);

      desenhar_icone_disco(rowR.x + 42.0f, rowR.y + rowR.h * 0.5f, 46.0f,
                           "aj_smartphone", d->online, a);
      gfx_cor((GfxRect){ rowR.x + 58.0f, rowR.y + rowR.h * 0.5f + 10.0f, 10.0f, 10.0f },
              0.5f,
              d->online ? 0.25f : 0.55f,
              d->online ? 0.85f : 0.57f,
              d->online ? 0.55f : 0.62f,
              a);

      tNome = txt_linha_corta_bruta(TXT_G23B, nomeD, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                                    255, (int)(xChamar - (rowR.x + 84.0f) - 16.0f));
      txt_desenhar_alpha(tNome, rowR.x + 84.0f, rowR.y + 18.0f, a);

      snprintf(meta, sizeof meta, "%s  ·  %s", stTxt, escTxt);
      tMeta = txt_linha_corta_bruta(TXT_G18R, meta, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                                    255, (int)(xChamar - (rowR.x + 84.0f) - 16.0f));
      txt_desenhar_alpha(tMeta, rowR.x + 84.0f, rowR.y + 50.0f, T21_TEXT_SECONDARY * a);

      plrui_botao(xChamar, yAct, i18n("Chamar"), "aj_bell",
                  (selRow && U.gerCol == 0) ? 1.0f : 0.0f, a);
      ponteiro_alvo(xChamar, yAct, wChamar, T21_CTRL_H, ptr_ger_focar, ptr_ger_ativar, i, 0);

      plrui_botao(xRev, yAct, i18n("Revogar"), "aj_trash-2",
                  (selRow && U.gerCol == 1) ? 1.0f : 0.0f, a);
      ponteiro_alvo(xRev, yAct, wRev, T21_CTRL_H, ptr_ger_focar, ptr_ger_ativar, i, 1);
    }

    plrui_botao(bx, yFoot, rotAdd, "aj_plus", U.parBtnAnim[0], a);
    ponteiro_alvo(bx, yFoot, wAdd, T21_CTRL_H, ptr_ger_focar, ptr_ger_ativar, U.nDisps, 0);

    plrui_botao(bx + wAdd + T21_CTRL_GAP, yFoot, rotVol, NULL, U.parBtnAnim[1], a);
    ponteiro_alvo(bx + wAdd + T21_CTRL_GAP, yFoot, wVol, T21_CTRL_H,
                  ptr_ger_focar, ptr_ger_ativar, U.nDisps, 1);

    desenhar_rodape_dicas(painel, yFoot + T21_CTRL_H * 0.5f, 2, a);
  }

  if (U.toast[0] && (Sint32)(U.toastAteMs - agora) > 0)
    desenhar_pill_aviso(painel.x + painel.w * 0.5f, painel.y + painel.h - 102.0f, U.toast, a);
}

static void desenhar_parear(float a, Uint32 agora) {
  GfxRect painel = { (NV_TELA_W - 1140.0f) * 0.5f, (NV_TELA_H - 650.0f) * 0.5f, 1140.0f, 650.0f };
  float pad = T21_SHEET_PAD;
  CompParEstado est = U.parInfo.estado;

  t21_ilha_folha(painel, T21_R_MODAL, a);
  ponteiro_alvo(painel.x, painel.y, painel.w, painel.h, NULL, NULL, 0, 0);

  if (est == COMP_PAR_CRIANDO || est == COMP_PAR_PRONTO) {
    GfxRect cardEsq = { painel.x + pad, painel.y + 136.0f, 420.0f, 404.0f };
    float dirX = cardEsq.x + cardEsq.w + 36.0f;
    float dirW = (painel.x + painel.w - pad) - dirX;
    float dirY = cardEsq.y;
    const char *rotSeg[2] = { i18n("Só este perfil"), i18n("Perfis desta TV") };
    const char *rotGer = i18n("Gerenciar celulares");
    const char *rotFec = i18n("Fechar");
    float wGer = plrui_botao_largura(rotGer, "aj_smartphone");
    float wFec = plrui_botao_largura(rotFec, NULL);
    float yFoot = painel.y + painel.h - pad - T21_CTRL_H;

    desenhar_cabecalho_modal(painel, a, "aj_smartphone",
                             i18n("Conectar um celular"),
                             i18n("Abra a câmera do celular e aponte para o código."));

    plrui_material_plano(cardEsq, T21_R_ROW, a);

    if (est == COMP_PAR_PRONTO && U.parInfo.url[0]) {
      float qrLado = 224.0f;
      float qrX = cardEsq.x + (cardEsq.w - qrLado) * 0.5f;
      float qrY = cardEsq.y + 22.0f;
      char codFmt[24], tmp[64];
      TxtLinha tCod, tUrl, tTmp;

      celb_qr_desenhar_lado(U.parInfo.url, qrX, qrY, qrLado, a);

      if (strlen(U.parInfo.codigo) == 6) {
        snprintf(codFmt, sizeof codFmt, "%.3s %.3s",
                 U.parInfo.codigo, U.parInfo.codigo + 3);
      } else {
        copiar_ui_str(codFmt, sizeof codFmt, U.parInfo.codigo);
      }
      tCod = txt_linha_bruta(TXT_ILHA_TITULO, codFmt, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
      txt_desenhar_alpha(tCod, cardEsq.x + (cardEsq.w - tCod.w) * 0.5f, qrY + qrLado + 18.0f, a);

      tUrl = txt_linha_corta_bruta(TXT_G18R, U.parInfo.url,
                                   T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, (int)(cardEsq.w - 36.0f));
      txt_desenhar_alpha(tUrl, cardEsq.x + (cardEsq.w - tUrl.w) * 0.5f,
                         qrY + qrLado + 72.0f, 0.72f * a);

      {
        int rest = U.parInfo.restanteS > 0 ? U.parInfo.restanteS : 0;
        snprintf(tmp, sizeof tmp, i18n("Válido por %d:%02d"), rest / 60, rest % 60);
      }
      tTmp = txt_linha_bruta(TXT_G18M, tmp, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
      txt_desenhar_alpha(tTmp, cardEsq.x + (cardEsq.w - tTmp.w) * 0.5f,
                         qrY + qrLado + 108.0f, T21_TEXT_SUPPORT * a);
    } else {
      TxtLinha tGerando = txt_linha_bruta(TXT_G20M, i18n("Preparando código..."),
                                          T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
      plrui_anel_solto(cardEsq.x + cardEsq.w * 0.5f, cardEsq.y + 168.0f, 48.0f, agora, a);
      txt_desenhar_alpha(tGerando, cardEsq.x + (cardEsq.w - tGerando.w) * 0.5f,
                         cardEsq.y + 218.0f, T21_TEXT_SECONDARY * a);
    }

    /* Right column: 2 calm steps, scope selector, privacy note. */
    {
      TxtLinha tN1 = txt_linha_bruta(TXT_G18M, "1", T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
      TxtLinha tN2 = txt_linha_bruta(TXT_G18M, "2", T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255);
      TxtLinha tUsar = txt_linha_corta_bruta(TXT_G18M, i18n("Usar com"),
                                             T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, dirW);
      TxtLinha tLock = txt_linha_corta_bruta(TXT_G18M, i18n("PINs e senhas continuam só na TV."),
                                             T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, dirW - 68.0f);
      float yS1 = dirY + 12.0f;
      float yS2 = yS1 + 78.0f;
      float yEsc = yS2 + 86.0f;
      float wSegTot, wSeg0, yLock;
      GfxRect lockCard;

      gfx_cor((GfxRect){ dirX, yS1, 34.0f, 34.0f }, 0.5f, 1.0f, 1.0f, 1.0f, 0.12f * a);
      txt_desenhar_alpha(tN1, dirX + (34.0f - tN1.w) * 0.5f, yS1 + (34.0f - tN1.h) * 0.5f, a);
      txt_bloco_bruto(TXT_G22M, i18n("Aponte a câmera do celular para o código ao lado."),
                      T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                      dirX + 48.0f, yS1 + 2.0f, dirW - 52.0f, 28.0f, a, 2);

      gfx_cor((GfxRect){ dirX, yS2, 34.0f, 34.0f }, 0.5f, 1.0f, 1.0f, 1.0f, 0.12f * a);
      txt_desenhar_alpha(tN2, dirX + (34.0f - tN2.w) * 0.5f, yS2 + (34.0f - tN2.h) * 0.5f, a);
      txt_bloco_bruto(TXT_G22M, i18n("Confirme aqui na TV quando o aviso do celular aparecer."),
                      T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                      dirX + 48.0f, yS2 + 2.0f, dirW - 52.0f, 28.0f, a, 2);

      txt_desenhar_alpha(tUsar, dirX, yEsc, T21_TEXT_SECONDARY * a);
      wSegTot = plrui_seg_ex(rotSeg, NULL, 2, U.parEscopo, U.parSegPos, U.parSegFoco,
                             dirX, yEsc + 32.0f, a, 1);
      wSeg0 = plrui_seg_ex(rotSeg, NULL, 1, 0, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 1);
      ponteiro_alvo(dirX, yEsc + 32.0f, wSeg0, 56.0f,
                    ptr_par_escopo_focar, ptr_par_escopo, 0, 0);
      ponteiro_alvo(dirX + wSeg0, yEsc + 32.0f, wSegTot - wSeg0, 56.0f,
                    ptr_par_escopo_focar, ptr_par_escopo, 1, 0);

      yLock = yEsc + 114.0f;
      lockCard = (GfxRect){ dirX, yLock, dirW, 56.0f };
      plrui_material_plano(lockCard, 16.0f, a);
      gfx_icone((GfxRect){ lockCard.x + 18.0f, lockCard.y + 18.0f, 20.0f, 20.0f },
                "aj_lock", 0.90f, 0.90f, 0.94f, 0.72f * a);
      txt_desenhar_alpha(tLock, lockCard.x + 50.0f, lockCard.y + (lockCard.h - tLock.h) * 0.5f,
                         0.78f * a);
      txt_bloco_bruto(TXT_G18R,
                      i18n("Ajuda também a votar em grupo, escrever resenhas longas e importar do Letterboxd."),
                      T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                      dirX, yLock + 66.0f, dirW, 22.0f, T21_TEXT_SECONDARY * a, 2);
    }

    plrui_botao(painel.x + pad, yFoot, rotGer, "aj_smartphone", U.parBtnAnim[0], a);
    ponteiro_alvo(painel.x + pad, yFoot, wGer, T21_CTRL_H,
                  ptr_par_rodape_focar, ptr_par_rodape_ativar, 0, 0);

    plrui_botao(painel.x + pad + wGer + T21_CTRL_GAP, yFoot, rotFec, NULL,
                U.parBtnAnim[1], a);
    ponteiro_alvo(painel.x + pad + wGer + T21_CTRL_GAP, yFoot, wFec, T21_CTRL_H,
                  ptr_par_rodape_focar, ptr_par_rodape_ativar, 1, 0);

    desenhar_rodape_dicas(painel, yFoot + T21_CTRL_H * 0.5f, 2, a);
    return;
  }

  /* Centered sub-views inside the pairing sheet (PENDENTE / result states). */
  {
    float cx = painel.x + painel.w * 0.5f;
    float cyTop = painel.y + 72.0f;
    float yBtn = painel.y + painel.h - 134.0f;
    const char *ico = "aj_smartphone";
    const char *tit = i18n("Conectar um celular");
    const char *sub = "";
    const char *b0 = NULL, *b1 = i18n("Fechar");
    const char *b0Ico = NULL;
    char corpoDyn[256] = {0};
    int acentoIco = 1;

    if (est == COMP_PAR_PENDENTE) {
      const char *esc = U.parInfo.celEscopoCasa ? i18n("Perfis desta TV") : i18n("Só este perfil");
      const char *nomeC = U.parInfo.celNome[0] ? U.parInfo.celNome : i18n("Celular");
      TxtLinha tNome = txt_linha_corta_bruta(TXT_G28B, nomeC,
                                             T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, 620);
      TxtLinha tEsc = txt_linha_corta_bruta(TXT_G18M, esc, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, 580);
      TxtLinha tLock = txt_linha_corta_bruta(TXT_G18M, i18n("PINs e senhas continuam só na TV."),
                                             T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, painel.w - 120.0f);
      GfxRect infoCard = { cx - 320.0f, cyTop + 206.0f, 640.0f, 118.0f };
      tit = i18n("Permitir esta conexão?");
      sub = i18n("Este celular poderá buscar, controlar a TV, votar em grupo, escrever resenhas longas e importar do Letterboxd.");
      b0 = i18n("Permitir conexão");
      b0Ico = "aj_check";
      b1 = i18n("Recusar");

      plrui_material_plano(infoCard, T21_R_ROW, a);
      txt_desenhar_alpha(tNome, cx - tNome.w * 0.5f, infoCard.y + 18.0f, a);
      gfx_cor((GfxRect){ cx - ((float)tEsc.w + 28.0f) * 0.5f, infoCard.y + 66.0f,
                         (float)tEsc.w + 28.0f, 34.0f },
              0.5f, 1.0f, 1.0f, 1.0f, 0.10f * a);
      txt_desenhar_alpha(tEsc, cx - tEsc.w * 0.5f, infoCard.y + 66.0f + (34.0f - tEsc.h) * 0.5f,
                         0.85f * a);
      txt_desenhar_alpha(tLock, cx - tLock.w * 0.5f, infoCard.y + infoCard.h + 18.0f,
                         T21_TEXT_SUPPORT * a);
    } else if (est == COMP_PAR_CONFIRMADO) {
      ico = "aj_circle-check";
      tit = i18n("Celular conectado");
      copiar_ui_str(corpoDyn, sizeof corpoDyn,
                    U.parInfo.celNome[0] ? U.parInfo.celNome
                                         : i18n("Tudo pronto para usar o celular com a TV."));
      b0 = i18n("Ver celulares");
      b0Ico = "aj_smartphone";
    } else if (est == COMP_PAR_EXPIRADO) {
      ico = "aj_smartphone";
      tit = i18n("O código venceu");
      sub = i18n("Gere um novo código para conectar o celular.");
      b0 = i18n("Gerar novo código");
      acentoIco = 0;
    } else if (est == COMP_PAR_RECUSADO) {
      ico = "aj_x";
      tit = i18n("Conexão recusada");
      sub = i18n("Nenhum celular foi conectado.");
      b0 = i18n("Abrir pareamento");
      acentoIco = 0;
    } else if (est == COMP_PAR_BLOQUEADO) {
      ico = "aj_lock";
      tit = i18n("Disponível apenas em perfis adultos.");
      if (U.parInfo.erro[0] && strcmp(U.parInfo.erro, tit) != 0)
        copiar_ui_str(corpoDyn, sizeof corpoDyn, U.parInfo.erro);
      b0 = NULL;
      acentoIco = 0;
    } else {
      ico = "aj_wifi-off";
      tit = i18n("Não foi possível conectar");
      copiar_ui_str(corpoDyn, sizeof corpoDyn,
                    U.parInfo.erro[0] ? U.parInfo.erro
                                      : i18n("Confira a conexão da TV e tente novamente."));
      b0 = i18n("Tentar novamente");
      acentoIco = 0;
    }

    desenhar_icone_disco(cx, cyTop + 28.0f, 68.0f, ico, acentoIco, a);
    {
      TxtLinha tTit = txt_linha_corta_bruta(TXT_ILHA_TITULO, tit,
                                            T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, painel.w - 96.0f);
      txt_desenhar_alpha(tTit, cx - tTit.w * 0.5f, cyTop + 80.0f, a);
    }
    if (sub && sub[0]) {
      desenhar_bloco_centralizado(TXT_G22M, sub, cx, cyTop + 138.0f,
                                  painel.w - 220.0f, 28.0f, T21_TEXT_SECONDARY * a, 2);
    }
    if (corpoDyn[0]) {
      desenhar_bloco_centralizado(TXT_G22M, corpoDyn, cx, cyTop + 148.0f,
                                  painel.w - 220.0f, 30.0f, 0.85f * a, 3);
    }

    if (b0) {
      float w0 = plrui_botao_largura(b0, b0Ico);
      float w1 = plrui_botao_largura(b1, (est == COMP_PAR_PENDENTE) ? "aj_x" : NULL);
      float tot = w0 + T21_CTRL_GAP + w1;
      float xb = cx - tot * 0.5f;
      plrui_botao(xb, yBtn, b0, b0Ico, U.parBtnAnim[0], a);
      ponteiro_alvo(xb, yBtn, w0, T21_CTRL_H, ptr_par_rodape_focar, ptr_par_rodape_ativar, 0, 0);

      plrui_botao(xb + w0 + T21_CTRL_GAP, yBtn, b1,
                  (est == COMP_PAR_PENDENTE) ? "aj_x" : NULL,
                  U.parBtnAnim[1], a);
      ponteiro_alvo(xb + w0 + T21_CTRL_GAP, yBtn, w1, T21_CTRL_H,
                    ptr_par_rodape_focar, ptr_par_rodape_ativar, 1, 0);
    } else {
      float w1 = plrui_botao_largura(b1, NULL);
      float xb = cx - w1 * 0.5f;
      plrui_botao(xb, yBtn, b1, NULL, 1.0f, a);
      ponteiro_alvo(xb, yBtn, w1, T21_CTRL_H, ptr_par_rodape_focar, ptr_par_rodape_ativar, 0, 0);
    }
    desenhar_rodape_dicas(painel, painel.y + painel.h - 32.0f, b0 ? 1 : 0, a);
  }
}

static void desenhar_confirmacao(float a) {
  GfxRect painel = { (NV_TELA_W - 780.0f) * 0.5f, (NV_TELA_H - 446.0f) * 0.5f, 780.0f, 446.0f };
  float cx = painel.x + painel.w * 0.5f;
  const char *nomeC = U.conf.celNome[0] ? U.conf.celNome : i18n("Celular");
  const char *esc = U.conf.escopoCasa ? i18n("Perfis desta TV") : i18n("Só este perfil");
  const char *rotAceitar = i18n("Permitir conexão");
  const char *rotRecusar = i18n("Recusar");
  float w0 = plrui_botao_largura(rotAceitar, "aj_check");
  float w1 = plrui_botao_largura(rotRecusar, "aj_x");
  float xb = cx - (w0 + T21_CTRL_GAP + w1) * 0.5f;
  float yb = painel.y + painel.h - 128.0f;
  float bodyH;
  TxtLinha tTit = txt_linha_corta_bruta(TXT_G28B, i18n("Permitir esta conexão?"),
                                        T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, painel.w - 88.0f);
  TxtLinha tNome = txt_linha_corta_bruta(TXT_G23B, nomeC,
                                         T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, 560);
  TxtLinha tEsc = txt_linha_corta_bruta(TXT_G18M, esc, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, 540);
  TxtLinha tLock = txt_linha_corta_bruta(TXT_G18M, i18n("PINs e senhas continuam só na TV."),
                                         T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, painel.w - 88.0f);

  t21_ilha_folha(painel, T21_R_MODAL, a);
  ponteiro_alvo(painel.x, painel.y, painel.w, painel.h, NULL, NULL, 0, 0);

  desenhar_icone_disco(cx, painel.y + 62.0f, 56.0f, "aj_smartphone", 1, a);
  txt_desenhar_alpha(tTit, cx - tTit.w * 0.5f, painel.y + 106.0f, a);
  txt_desenhar_alpha(tNome, cx - tNome.w * 0.5f, painel.y + 150.0f, 0.92f * a);

  gfx_cor((GfxRect){ cx - ((float)tEsc.w + 24.0f) * 0.5f, painel.y + 188.0f,
                     (float)tEsc.w + 24.0f, 30.0f },
          0.5f, 1.0f, 1.0f, 1.0f, 0.10f * a);
  txt_desenhar_alpha(tEsc, cx - tEsc.w * 0.5f, painel.y + 188.0f + (30.0f - tEsc.h) * 0.5f,
                     0.85f * a);

  bodyH = desenhar_bloco_centralizado(
      TXT_G18R,
      i18n("Este celular poderá buscar, controlar a TV, votar em grupo, escrever resenhas longas e importar do Letterboxd."),
      cx, painel.y + 226.0f, painel.w - 120.0f, 23.0f, T21_TEXT_SECONDARY * a, 2);
  txt_desenhar_alpha(tLock, cx - tLock.w * 0.5f, painel.y + 226.0f + bodyH + 8.0f,
                     T21_TEXT_SUPPORT * a);

  plrui_botao(xb, yb, rotAceitar, "aj_check", U.confBtnAnim[0], a);
  ponteiro_alvo(xb, yb, w0, T21_CTRL_H, ptr_conf_focar, ptr_conf_ativar, 0, 0);

  plrui_botao(xb + w0 + T21_CTRL_GAP, yb, rotRecusar, "aj_x",
              U.confBtnAnim[1], a);
  ponteiro_alvo(xb + w0 + T21_CTRL_GAP, yb, w1, T21_CTRL_H, ptr_conf_focar, ptr_conf_ativar, 1, 0);

  desenhar_rodape_dicas(painel, painel.y + painel.h - 32.0f, 1, a);
}

void companionui_desenhar(Uint32 agora) {
  float a;
  if (U.modo == COMP_UI_FECHADA || U.entrada <= 0.005f) return;
  a = anim_clamp(U.entrada, 0.0f, 1.0f);

  ESCALA_SE_COUBER_INI(NV_TELA_W, NV_TELA_H);
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 0.0f, 0.0f, 0.0f, 0.72f * a);
  ponteiro_camada();
  ponteiro_alvo(0.0f, 0.0f, NV_TELA_W, NV_TELA_H, NULL, ptr_fechar, 0, 0);

  if (U.modo == COMP_UI_GERENCIAR)
    desenhar_gerenciar(a, agora);
  else if (U.modo == COMP_UI_PAREAR)
    desenhar_parear(a, agora);
  else if (U.modo == COMP_UI_CONFIRMACAO)
    desenhar_confirmacao(a);

  ESCALA_SE_COUBER_FIM();
}
