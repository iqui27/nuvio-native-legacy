/* Nuvio Companion — Nuvio 2.1 TV UI (Celulares S-15..S-23, S-38 + T8 do Fluxo 07).
 *
 * Páginas sobre o fundo do Perfil. S-23 e S-38 compartilham a folha sobre a
 * lista sem foco. A camada de foco sobrevive ao dip, inclusive em M. */

#include "companionui.h"
#define NV_ESCALA_TELA_ATIVA   // antes dos headers f07_*: eles tambem medem a tela
#include "escala.h"
#include "f07_motion.h"
#include "f07_social.h"
#include <time.h>
#include "padrao_nuvio.h"
#include "ajustes.h"
#include "modal21.h"
#include "anim.h"
#include "celbotao.h"
#include "gfx.h"
#include "idioma.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "okgesto.h"
#include "text.h"
#include "tex_cache.h"
#include "relogiocap.h"
#ifndef TESTE_UI
#include "celular.h"
#include "faroltexto.h"
#include "farolvozui.h"
#include "modal21_topo.h"
#include "conviteui.h"
#endif

#define NV_TXT_TELA
#include "tela21.h"
#include "plrcurva.h"
#include "motion_nuvio.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef enum CompUiModo {
  COMP_UI_FECHADA = 0,
  COMP_UI_GERENCIAR,
  COMP_UI_CONVITE,
  COMP_UI_PAREAR,
  COMP_UI_CONFIRMACAO,
  COMP_UI_BLOQUEIO
} CompUiModo;

/* T8: o que esta em movimento. */
enum { T8_NADA = 0, T8_CONECTAR, T8_ESTADO, T8_FOLHA, T8_REVERTER, T8_VOLTAR };
enum { SAIDA_PEDIDO, SAIDA_LIGADO, SAIDA_AVULSA };

/* Celulares: um aparelho por coluna, o escolhido maior (prancha h4Z9if). */
#define NV_CP_SAFE_X      (2.0f * NV_SP_TV_SAFE)
#define NV_CP_LISTA_W   1300.0f
#define NV_CP_COL        914.0f     // passo entre aparelhos
#define NV_CP_COL_VIS      2
#define NV_CP_FONE_Y     290.0f
#define NV_CP_FONE_W     216.0f
#define NV_CP_FONE_H     440.0f
#define NV_CP_ACOES_Y    800.0f
// Sobra da tela virtual (0 em 100%): a 90% o que encosta embaixo ou a direita acompanha.
#define NV_CP_DX         (NV_TELA_W - NV_LAYOUT_REAL_W)
#define NV_CP_DY         (NV_TELA_H - NV_LAYOUT_REAL_H)
#define NV_CP_QR_X       NV_CP_SAFE_X
#define NV_CP_QR_Y       176.0f
#define NV_CP_QR_L       560.0f
#define NV_CP_TXT_X      (NV_CP_QR_X + NV_CP_QR_L + NV_SP_FLOW00_IME)
#define NV_CP_TXT_Y      NV_CP_QR_Y
#define NV_CP_TXT_W     1000.0f
#define NV_CP_RODAPE_Y   (944.0f + NV_CP_DY)
#define NV_CP_VAZIO_W       900.0f
#define NV_CP_LINHA          29.0f
#define NV_CP_ESC_Y         474.0f
#define NV_CP_TENTAR_Y      372.0f
#define NV_CP_VALIDADE_Y    400.0f
#define NV_CP_PRIVACIDADE_Y (NV_CP_QR_Y + NV_CP_QR_L + NV_SP_COLUMNS)
#define NV_CP_TOAST_Y       (880.0f + NV_CP_DY)
#define NV_CP_QR_VENCIDO    .18f
#define NV_CP_TITULO_Y       86.0f

static struct {
  CompUiModo         modo;
  int                aberta;
  float              entrada;
  float              conviteMs;
  NvMola             conviteFoco[2];

  /* Gerenciar celulares state */
  CompDispositivo    disps[COMP_MAX_DISPOSITIVOS];
  int                nDisps;
  int                gerRow;
  int                gerCol;
  int                gerListaValida, gerPerdeuAlvo;
  float              gerScroll;
  float              gerScrollV;      /* velocidade da mola de 2a ordem */
  float              gerScrollAlvo;

  /* Parear celular state */
  CompPareamentoInfo parInfo;
  CompPareamentoInfo parAnt;          /* o estado que esta saindo (T8, no lugar) */
  int                parEscopo;
  int                parRow;     /* 0 = scope pill (when CRIANDO/PRONTO), 1 = footer buttons */
  int                parCol;
  F07Seg             parSeg;

  /* Confirmacao state (standalone dialog OR inline pending confirm) */
  CompConfirmacao    conf;
  int                confCol;    /* 0 = Agora não, 1 = Permitir */

  /* T8: relogio proprio em ms, marco M e fila de 1 pre-M. */
  int                t8Kind;
  float              t8T, t8M, t8Tot;
  int                t8Mfeito;
  int                t8Fila;
  SDL_Keycode        t8Tecla;
  CompUiModo         modoAnt;
  float              t8Alfa, t8Dx, t8Qr;
  F07Folha           folha;

  /* Folha "Digitar pelo celular" (companionui_digitar.inc) */
  int                digitar, digConectou, digVisita;
  Uint32             digDesde;
  char               digOnde[64];
  NvMola             digForma, digFoco[3], digToque;

  int                folhaSaindo;
  int                tipoSaida, listaSaindo, perfilP5;

  /* Avisos */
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
  U.t8Alfa = 1.0f;
  U.t8Dx = 0.0f;
  U.t8Qr = 1.0f;
  U.t8M = red ? COMPUI_T8_RED_M_MS : mMs;
  U.t8Tot = red ? COMPUI_T8_RED_MS : totMs;
  U.t8Mfeito = 0;
  U.t8Fila = 0;
}

static int t8_ativo(void) { return U.t8Kind != T8_NADA; }
static int t8_antes_de_m(void) { return U.t8Kind != T8_NADA && !U.t8Mfeito; }

/* O ponteiro pode entregar o callback do quadro anterior. O selo muda
 * quando muda a correspondência entre linhas e aparelhos ou a própria tela. */
static int versaoAlvos;

static void invalidar_alvos(void) {
  versaoAlvos = versaoAlvos == INT_MAX ? 1 : versaoAlvos + 1;
}

static void ajustar_scroll_gerenciar(void);

static void sincronizar_dispositivos_local(void) {
  CompDispositivo lista[COMP_MAX_DISPOSITIVOS];
  int n = companion_dispositivos(lista, COMP_MAX_DISPOSITIVOS);
  int mudou = n != U.nDisps;
  for (int i = 0; i < n && !mudou; i++)
    mudou = strcmp(lista[i].celId, U.disps[i].celId) != 0;

  if (mudou) {
    invalidar_alvos();
    if (U.gerListaValida) {
      /* O rodapé é uma chave estável, não o índice que a última lista
       * tinha. Uma linha só conserva a ação se o celId ainda existe. */
      int destino = n;
      if (U.gerRow < U.nDisps) {
        const char *id = U.disps[U.gerRow].celId;
        for (int i = 0; i < n; i++)
          if (id[0] && !strcmp(id, lista[i].celId)) { destino = i; break; }
        if (destino == n) U.gerPerdeuAlvo = 1;
      }
      U.gerRow = destino;
      if (destino == n) U.gerCol = 0;
    }
  }
  U.nDisps = n;
  memcpy(U.disps, lista, n * sizeof *lista);
  U.gerListaValida = n > 0 || !companion_carregando_dispositivos();
  if (mudou) {
    float max = fmaxf(0, (float)(n - NV_CP_COL_VIS) * NV_CP_COL);
    U.gerScrollAlvo = fminf(U.gerScrollAlvo, max);
    ajustar_scroll_gerenciar();
    U.gerScroll = U.gerScrollAlvo;
    U.gerScrollV = 0;
  }
}

static int gerUltimo;               /* o aparelho de onde se desceu ao rodapé */

static void ajustar_scroll_gerenciar(void) {
  if (U.gerRow >= U.nDisps) return;
  gerUltimo = U.gerRow;
  if ((float)U.gerRow * NV_CP_COL < U.gerScrollAlvo) U.gerScrollAlvo = (float)U.gerRow * NV_CP_COL;
  if ((float)(U.gerRow - NV_CP_COL_VIS + 1) * NV_CP_COL > U.gerScrollAlvo)
    U.gerScrollAlvo = (float)(U.gerRow - NV_CP_COL_VIS + 1) * NV_CP_COL;
}

static int tecla_ok(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}

static void tok_cor(GfxRect r, float raio, unsigned tok, float a) {
  gfx_cor(r, raio, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}

static int verificando(void) {
  return !U.nDisps && companion_carregando_dispositivos();
}

static int tem_escopo(CompParEstado estado) {
  return estado == COMP_PAR_CRIANDO || estado == COMP_PAR_PRONTO;
}

static int mesmo_pedido(const CompPareamentoInfo *a, const CompPareamentoInfo *b) {
  return a->estado == COMP_PAR_PENDENTE && b->estado == COMP_PAR_PENDENTE &&
         a->celEscopoCasa == b->celEscopoCasa && a->celPerfilDono == b->celPerfilDono &&
         a->expiraEpochS == b->expiraEpochS && !strcmp(a->codigo, b->codigo) &&
         !strcmp(a->celId, b->celId) && !strcmp(a->celNome, b->celNome);
}

static void abrir_pedido(void) {
  invalidar_alvos();
  sincronizar_dispositivos_local();
  U.t8Kind = T8_NADA;
  U.t8Fila = 0; /* Uma tecla enviada ao QR nunca autoriza uma solicitação. */
  U.entrada = 1;
  U.parCol = 0;
  U.parRow = 1;
  U.folha = (F07Folha){0};
  f07_folha_ir(&U.folha, 1, ajustes_animacoes_reduzidas_usuario());
  gfx_modal_blur_invalidar();
}

static void t8_transferir(void) {
  invalidar_alvos();
  U.t8Mfeito = 1;
  if (U.t8Kind == T8_VOLTAR) {
    U.modo = COMP_UI_GERENCIAR;
    sincronizar_dispositivos_local();
    U.gerRow = U.nDisps;
    U.gerCol = 0;
  } else if (U.parInfo.estado == COMP_PAR_PENDENTE) {
    abrir_pedido();
  } else {
    U.parRow = !tem_escopo(U.parInfo.estado);
    U.parCol = U.parInfo.estado == COMP_PAR_CONFIRMADO && U.modoAnt == COMP_UI_CONVITE;
  }
}

static float t8_entrada(void) {
  if (t8_antes_de_m()) return 0;
  if (ajustes_animacoes_reduzidas_usuario()) return f07_jan(U.t8T, U.t8M, U.t8Tot);
  /* Em Conectar, o texto leva 120 ms e o deslocamento 200 ms, como T7. */
  float fim = U.t8Kind == T8_CONECTAR || U.t8Kind == T8_VOLTAR ?
              U.t8M + COMPUI_T8_CONECTAR_M_MS : U.t8Tot;
  return companionui_t8_entra(U.t8T, U.t8M, fim, 0);
}

static float t8_saida(void) {
  if (!t8_antes_de_m()) return 0;
  if (ajustes_animacoes_reduzidas_usuario()) return U.t8Alfa * (1 - f07_jan(U.t8T, 0, U.t8M));
  return U.t8Alfa * companionui_t8_sai(U.t8T, U.t8M, 0);
}

/* O QR acompanha o texto na entrada, mas só chega a 1 quando o cartão
 * termina de se mover. A fase de B desacelera até o pouso aos 320 ms. */
static float t8_qr(void) {
  float t = f07_jan(U.t8T, U.t8M, U.t8Tot);
  return ajustes_animacoes_reduzidas_usuario() ? t : f07_curva_B(t * (2 - t));
}

/* Eventos antes de M substituem o destino, nunca o que ainda está saindo.
 * Depois de M a camada visível parte do alfa corrente em M × alfa ms. */
static void t8_estado(CompPareamentoInfo anterior) {
  if (t8_antes_de_m()) return;
  /* Ao trocar o escopo, CRIANDO e PRONTO pertencem ao mesmo segmento.
   * Só muda a imagem do QR. A seleção e o foco ficam onde o usuário os deixou. */
  if (tem_escopo(anterior.estado) && tem_escopo(U.parInfo.estado)) return;
  U.parAnt = anterior;
  if (U.parInfo.estado == COMP_PAR_PENDENTE) {
    abrir_pedido();
  } else if (U.parInfo.estado == COMP_PAR_CONFIRMANDO) {
    invalidar_alvos();
    U.t8Fila = 0;
  } else if ((anterior.estado == COMP_PAR_PENDENTE || anterior.estado == COMP_PAR_CONFIRMANDO) &&
             U.parInfo.estado == COMP_PAR_CONFIRMADO) {
    t8_iniciar(T8_FOLHA, COMPUI_T8_ESTADO_M_MS, COMPUI_T8_FOLHA_MS);
  } else {
    float alfa = U.t8Kind == T8_ESTADO ? t8_entrada() : 1.0f;
    t8_iniciar(T8_ESTADO, COMPUI_T8_ESTADO_M_MS, COMPUI_T8_ESTADO_MS);
    U.t8Alfa = alfa;
    U.t8Tot -= U.t8M * (1 - alfa);
    U.t8M *= alfa;
    if (U.t8M == 0) t8_transferir();
  }
}

static void voltar_antes_de_m(void) {
  float decorrido = U.t8T, alfa = t8_saida();
  companion_cancelar_pareamento();
  U.modo = COMP_UI_GERENCIAR;
  U.t8Kind = decorrido > 0 ? T8_REVERTER : T8_NADA;
  U.t8Alfa = alfa;
  U.t8T = 0;
  U.t8Tot = decorrido;
  U.t8Mfeito = 1;
  U.t8Fila = 0;
}

static void voltar_lista(void) {
  int abrindo = U.t8Kind == T8_CONECTAR;
  float alfa = abrindo ? t8_entrada() : 1;
  float qr = abrindo ? t8_qr() : 1;
  float dx = abrindo ? NV_MOTION_ENTER_DY * (1 - f07_curva_expo(f07_jan(U.t8T, U.t8M, U.t8Tot))) : 0;
  companion_cancelar_pareamento();
  t8_iniciar(T8_VOLTAR, COMPUI_T8_CONECTAR_M_MS, COMPUI_T8_CONECTAR_MS);
  U.t8Alfa = alfa;
  U.t8Dx = dx;
  U.t8Qr = qr;
  U.t8Tot -= U.t8M * (1 - alfa);
  U.t8M *= alfa;
  if (U.t8M == 0) t8_transferir();
}

static int  digitarSemEscopo(void);
static int  digitar_estado(CompParEstado antes);
static int  digitar_evento(SDL_Keycode k);
static void digitar_passo(float dt, Uint32 agora);

/* --- Pointer callbacks --------------------------------------------------- */

static void voltar_folha(void);

static int alvo_atual(int versao) {
  return versao == versaoAlvos && U.aberta && !t8_antes_de_m();
}

static void ptr_fechar(int a, int versao) {
  (void)a;
  if (alvo_atual(versao)) voltar_folha();
}

enum { GER_CHAMAR = 0, GER_QUEM, GER_SAIR, GER_N };   // os botoes de um aparelho

static void ger_ativar(void) {
  /* O serviço pode publicar uma lista nova entre o desenho e o OK. */
  sincronizar_dispositivos_local();
  if (!U.gerListaValida || U.gerPerdeuAlvo) return;
  if (U.gerRow == U.nDisps) {
    companionui_abrir_parear();
    return;
  }
  if (U.gerRow < 0 || U.gerRow >= U.nDisps) return;
  const char *id = U.disps[U.gerRow].celId;
  if (!id[0]) return;
  if (!U.gerCol) {
    if (companion_chamar_celular(id, COMP_MOTIVO_CENTRAL))
      mostrar_toast(i18n("Chamando celular..."), SDL_GetTicks());
  } else if (U.gerCol == GER_QUEM) {
    if (companion_definir_escopo(id, !U.disps[U.gerRow].escopoCasa))
      mostrar_toast(i18n("Mudando quem usa este celular..."), SDL_GetTicks());
  } else if (!companion_revogar(id))
    mostrar_toast(i18n("Não foi possível agora. Tente novamente."), SDL_GetTicks());
}

static int ger_selecionar(int indice, int versao) {
  if (!alvo_atual(versao) || U.modo != COMP_UI_GERENCIAR) return 0;
  sincronizar_dispositivos_local();
  if (versao != versaoAlvos || !U.gerListaValida || indice < 0 || indice > GER_N * U.nDisps)
    return 0;
  U.gerRow = indice / GER_N;
  U.gerCol = indice % GER_N;
  U.gerPerdeuAlvo = 0;
  ajustar_scroll_gerenciar();
  return 1;
}

static void ptr_ger_focar(int indice, int versao) {
  ger_selecionar(indice, versao);
}

static void ptr_ger_ativar(int indice, int versao) {
  if (ger_selecionar(indice, versao)) ger_ativar();
}

static void ptr_par_escopo(int escopo, int b) {
  if (!alvo_atual(b)) return;
  U.parRow = 0;
  U.parCol = !!escopo;
  if (U.parEscopo != (escopo ? 1 : 0)) {
    U.parEscopo = escopo ? 1 : 0;
    f07_seg_ir(&U.parSeg, (float)U.parEscopo, ajustes_animacoes_reduzidas_usuario());
    companion_iniciar_pareamento(U.parEscopo);
  }
}

static void ptr_par_escopo_focar(int escopo, int b) {
  if (!alvo_atual(b)) return;
  U.parRow = 0;
  U.parCol = !!escopo;
}

static void ptr_par_rodape_focar(int col, int b) {
  if (!alvo_atual(b)) return;
  U.parRow = 1;
  U.parCol = col;
}

static void ptr_par_rodape_ativar(int col, int b) {
  CompParEstado est = U.parInfo.estado;
  if (!alvo_atual(b)) return;
  U.parRow = 1;
  U.parCol = col;

  if (est == COMP_PAR_PENDENTE) {
    /* O toque pode chegar entre a troca do pedido e o próximo quadro. */
    CompPareamentoInfo atual = {0};
    companion_estado_pareamento(&atual);
    if (!mesmo_pedido(&U.parInfo, &atual)) return;
    invalidar_alvos();
    companion_confirmar_pareamento(U.parInfo.celId, col == 1);
    return;
  }
  if (est == COMP_PAR_CONFIRMANDO) return;
  if (est == COMP_PAR_CONFIRMADO) {
    if (col == 0) companionui_abrir_gerenciar();
    else companionui_fechar();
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
  if (!alvo_atual(b)) return;
  U.confCol = col ? 1 : 0;
}

static int confirmacao_vigente(void) {
  CompPareamentoInfo atual = {0};
  if (!U.conf.parReqId) return 1; /* confirmação avulsa de cliente antigo */
  companion_estado_pareamento(&atual);
  return mesmo_pedido(&U.parInfo, &atual);
}

static void ptr_conf_ativar(int col, int b) {
  if (!alvo_atual(b)) return;
  if (confirmacao_vigente()) companion_confirmar_pareamento(U.conf.celId, col == 1);
  companionui_fechar();
}

static void ptr_convite_focar(int col, int b) {
  if (U.modo == COMP_UI_CONVITE && alvo_atual(b)) U.parCol = !!col;
}

static void ptr_convite_ativar(int col, int b) {
  if (U.modo != COMP_UI_CONVITE || !alvo_atual(b)) return;
  if (col) companionui_fechar();
  else companionui_abrir_parear();
}

/* --- Public lifecycle ---------------------------------------------------- */

void companionui_abrir_convite(void) {
  if (companionui_aberta()) return;
  invalidar_alvos();
  memset(&U, 0, sizeof U);
  U.modo = COMP_UI_CONVITE;
  U.aberta = 1;
  U.conviteFoco[0] = nv_mola(1, NV_MV_FOCO);
  U.conviteFoco[1] = nv_mola(0, NV_MV_FOCO);
  ponteiro_ocultar();
}

void companionui_abrir_bloqueio(void) {
  invalidar_alvos();
  if (U.modo == COMP_UI_PAREAR && U.aberta) companion_cancelar_pareamento();
  memset(&U, 0, sizeof U);
  U.modo = COMP_UI_BLOQUEIO;
  U.aberta = 1;
  U.entrada = 1;
  U.parInfo.estado = COMP_PAR_BLOQUEADO;
  ponteiro_ocultar();
}

int companionui_bloqueio(void) { return U.modo == COMP_UI_BLOQUEIO; }

int companionui_mostra_relogio(void) {
  if (U.modoAnt == COMP_UI_CONVITE && U.t8Kind == T8_CONECTAR && t8_antes_de_m()) return 0;
  if (U.digitar && U.modo == COMP_UI_PAREAR) return 0;   /* folha sobre a Busca: o relogio e o dela */
  return companionui_aberta() && (U.modo == COMP_UI_GERENCIAR ||
                                  U.modo == COMP_UI_PAREAR || companionui_bloqueio());
}

static void recolher_folha(int tipo) {
  U.tipoSaida = tipo;
  U.folhaSaindo = 1;
  /* Em S-23 invertemos a própria T1, inclusive no meio da abertura.
   * S-38, depois do dip, já tem material à opacidade final. */
  if (tipo == SAIDA_LIGADO) U.folha = (F07Folha){ .v = 1 };
  f07_folha_ir(&U.folha, 0, ajustes_animacoes_reduzidas_usuario());
}

int companionui_folha_fechando(void) {
  return !U.aberta && U.folhaSaindo;
}

void companionui_abrir_gerenciar(void) {
  invalidar_alvos();
  int pareando = U.modo == COMP_UI_PAREAR && U.aberta;
  if (pareando) companion_cancelar_pareamento();
  else U.parEscopo = 0;
  if (pareando && U.parInfo.estado == COMP_PAR_CONFIRMADO) recolher_folha(SAIDA_LIGADO);
  else U.folhaSaindo = 0;
  U.listaSaindo = 0;
  U.modo = COMP_UI_GERENCIAR;
  U.aberta = 1;
  U.gerRow = 0;
  U.gerCol = 0;
  U.gerListaValida = U.gerPerdeuAlvo = 0;
  U.gerScroll = 0.0f;
  U.gerScrollV = 0.0f;
  U.gerScrollAlvo = 0.0f;
  U.toast[0] = '\0';
  U.t8Kind = T8_NADA;
  U.t8Fila = 0;
  U.ultRefreshMs = SDL_GetTicks();
  companion_recarregar_dispositivos();
  sincronizar_dispositivos_local();
  ponteiro_ocultar();
}

void companionui_abrir_parear(void) {
  U.digitar = 0;
  invalidar_alvos();
  int vinhaDeGerenciar = U.aberta && U.modo == COMP_UI_GERENCIAR;
  int vinhaDeConvite = U.aberta && U.modo == COMP_UI_CONVITE;
  U.modoAnt = vinhaDeGerenciar ? COMP_UI_GERENCIAR : vinhaDeConvite ? COMP_UI_CONVITE : COMP_UI_FECHADA;
  U.modo = COMP_UI_PAREAR;
  U.aberta = 1;
  U.parEscopo = 0; /* Ampliar para a casa vale apenas para aquele pareamento. */
  if (!vinhaDeGerenciar) {
    U.nDisps = 0;
  }
  U.parRow = 0;
  U.parCol = 0;
  U.parSeg = (F07Seg){ .atual = (float)U.parEscopo };
  U.listaSaindo = U.folhaSaindo = 0;
  U.toast[0] = '\0';
  U.parInfo = (CompPareamentoInfo){0};
  companion_iniciar_pareamento(U.parEscopo);
  companion_estado_pareamento(&U.parInfo);
  U.parAnt = U.parInfo;
  /* T8 Conectar: a lista sai 0-120, M = 120 (foco e input passam ao QR), o QR
   * so e desenhado a partir de M e chega a alfa 1 aos 320 ms. */
  if (vinhaDeGerenciar || vinhaDeConvite)
    t8_iniciar(T8_CONECTAR, COMPUI_T8_CONECTAR_M_MS, COMPUI_T8_CONECTAR_MS);
  else U.t8Kind = T8_NADA;
  ponteiro_ocultar();
}

void companionui_abrir_confirmacao(const CompConfirmacao *c) {
  if (!c || !c->celId[0]) return;
  if (U.aberta && U.modo == COMP_UI_PAREAR &&
      U.parInfo.estado == COMP_PAR_PENDENTE &&
      strcmp(U.parInfo.celId, c->celId) == 0)
    return;
  if (c->parReqId) {
    CompPareamentoInfo atual = {0};
    companion_estado_pareamento(&atual);
    if (atual.estado != COMP_PAR_PENDENTE || strcmp(atual.celId, c->celId) ||
        strcmp(atual.celNome, c->celNome) || atual.celEscopoCasa != c->escopoCasa ||
        atual.celPerfilDono != c->perfilDono) return;
    U.parInfo = atual;
  }
  invalidar_alvos();
  U.modo = COMP_UI_CONFIRMACAO;
  U.aberta = 1;
  U.conf = *c;
  U.confCol = 0;
  U.entrada = 1;
  U.listaSaindo = U.folhaSaindo = 0;
  U.folha = (F07Folha){0};
  f07_folha_ir(&U.folha, 1, ajustes_animacoes_reduzidas_usuario());
  gfx_modal_blur_invalidar();
  U.toast[0] = '\0';
  U.t8Kind = T8_NADA;
  U.t8Fila = 0;
  ponteiro_ocultar();
}

void companionui_fechar(void) {
  if (!U.aberta && U.modo == COMP_UI_FECHADA) return;
  if (U.modo == COMP_UI_PAREAR && U.aberta && U.t8Kind != T8_VOLTAR)
    companion_cancelar_pareamento();
  /* Fechar em S-38 devolve o foco ao Perfil no mesmo quadro. O roteador
   * termina T1 sobre o P5 inverso, sem reter o input nem a página antiga. */
  if (U.modo == COMP_UI_PAREAR && U.parInfo.estado == COMP_PAR_CONFIRMADO &&
      !t8_antes_de_m()) recolher_folha(SAIDA_LIGADO);
  if (U.modo == COMP_UI_CONFIRMACAO) recolher_folha(SAIDA_AVULSA);
  U.listaSaindo = U.modo == COMP_UI_GERENCIAR ||
                  (U.modo == COMP_UI_PAREAR && U.modoAnt == COMP_UI_GERENCIAR && U.folhaSaindo);
  U.aberta = 0;
  U.t8Kind = T8_NADA;
  U.t8Fila = 0;
  if (U.folhaSaindo || (U.perfilP5 && U.listaSaindo)) {
    U.entrada = 0.0f;
    U.modo = COMP_UI_FECHADA;
  }
  U.perfilP5 = 0;
}

/* Back e clique no véu rejeitam o pedido. Só a entrada pelo Gerenciar
 * tem a ação Conectar como origem. Um cartão externo devolve sua tela. */
static void voltar_folha(void) {
  if (U.modo == COMP_UI_CONFIRMACAO) {
    ptr_conf_ativar(0, versaoAlvos);
    return;
  }
  if (U.modo == COMP_UI_PAREAR && U.parInfo.estado == COMP_PAR_PENDENTE) {
    companion_confirmar_pareamento(U.parInfo.celId, 0);
    if (U.modoAnt == COMP_UI_GERENCIAR) {
      companionui_abrir_gerenciar();
      U.gerRow = U.nDisps;
      U.gerCol = 0;
      recolher_folha(SAIDA_PEDIDO);
      return;
    }
    recolher_folha(SAIDA_PEDIDO);
  }
  companionui_fechar();
}

void companionui_fechar_imediato(void) {
  int pareando = U.modo == COMP_UI_PAREAR || U.folhaSaindo;
  companionui_fechar();
  if (pareando) celb_qr_soltar();
  memset(&U, 0, sizeof U);
}

int companionui_aberta(void) {
  return U.aberta || U.entrada > 0.01f;
}

static int evento_real(const SDL_Event *e);

/* Um OK pode ter começado em outra tela, inclusive no controle que estava
 * ativo antes de o telefone solicitar confirmação. No TPK e no webOS os
 * KEYDOWN seguintes podem vir com repeat=0. O roteador observa todos os
 * inícios. A UI também filtra a entrega direta pelo Perfil. Os dois pontos
 * veem o mesmo evento, por isso não podem compartilhar o mesmo filtro. */
static OkGesto okApp, okCelulares;

int companionui_gesto(const SDL_Event *e) {
  if (!e) return 0;
  int repetido = okgesto_filtrar(&okApp, e, 0, 0);
  if (e->type != SDL_KEYDOWN) {
    okgesto_filtrar(&okCelulares, e, -1, 0);
    if (okgesto_perdeu_foco(e)) U.t8Fila = 0;
    return 0;
  }
  return U.aberta && repetido;
}

int companionui_evento(const SDL_Event *e) {
  if (!e) return 0;
  if (e->type != SDL_KEYDOWN) return companionui_gesto(e);
  if (!U.aberta) return 0;
  if (okgesto_filtrar(&okCelulares, e, 0, 0)) return 1;
  if (e->key.repeat && (tecla_ok(e->key.keysym.sym) || nv_tecla_voltar(e))) return 1;
  if (companionui_bloqueio()) {
    if (nv_tecla_voltar(e) || tecla_ok(e->key.keysym.sym)) companionui_fechar();
    return 1;
  }
  /* Marco M: ate M-1 o alvo de origem e a camada opaca. Back reverte (so o
   * Conectar tem origem a voltar); o resto fica na fila de 1 (a ultima vence)
   * e roda em M+1. */
  if (t8_antes_de_m()) {
    if (nv_tecla_voltar(e)) {
      if (U.t8Kind == T8_CONECTAR && U.modoAnt == COMP_UI_GERENCIAR) voltar_antes_de_m();
      else companionui_fechar();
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
    if (U.modo == COMP_UI_PAREAR && U.modoAnt == COMP_UI_GERENCIAR &&
        U.parInfo.estado != COMP_PAR_CONFIRMADO && U.parInfo.estado != COMP_PAR_PENDENTE)
      voltar_lista();
    else voltar_folha();
    return 1;
  }

  k = e->key.keysym.sym;

  if (U.modo == COMP_UI_CONVITE) {
    if (k == SDLK_LEFT || k == SDLK_UP) U.parCol = 0;
    else if (k == SDLK_RIGHT || k == SDLK_DOWN) U.parCol = 1;
    else if (tecla_ok(k)) ptr_convite_ativar(U.parCol, versaoAlvos);
    return 1;
  }

  if (U.modo == COMP_UI_GERENCIAR) {
    if (U.nDisps == 0) {
      if (verificando()) return 1;
      if (tecla_ok(k)) { ger_ativar(); return 1; }
      return 1;
    }

    /* Lados trocam de aparelho; subir e descer andam pelos botões dele. */
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      int novo = U.gerRow + (k == SDLK_RIGHT ? 1 : -1);
      if (U.gerRow < U.nDisps && novo >= 0 && novo < U.nDisps) { U.gerPerdeuAlvo = 0; U.gerRow = novo; ajustar_scroll_gerenciar(); }
      else pn_bater(k == SDLK_RIGHT ? 1 : -1, 0);
      return 1;
    }
    if (k == SDLK_UP) {
      U.gerPerdeuAlvo = 0;
      if (U.gerRow == U.nDisps) { U.gerRow = gerUltimo < U.nDisps ? gerUltimo : U.nDisps - 1; U.gerCol = GER_SAIR; }
      else if (U.gerCol) U.gerCol--;
      else pn_bater(0, -1);
      return 1;
    }
    if (k == SDLK_DOWN) {
      if (U.gerRow < U.nDisps && U.gerCol == GER_SAIR) { U.gerRow = U.nDisps; U.gerCol = 0; }
      else if (U.gerRow < U.nDisps) U.gerCol++;
      else pn_bater(0, 1);
      return 1;
    }
    if (tecla_ok(k)) {
      ger_ativar();
      return 1;
    }
    return 1;
  }

  if (U.modo == COMP_UI_PAREAR) {
    CompParEstado est = U.parInfo.estado;
    if (est == COMP_PAR_CONFIRMANDO) return 1;
    if (U.digitar && est != COMP_PAR_PENDENTE) return digitar_evento(k);
    if (est == COMP_PAR_CRIANDO || est == COMP_PAR_PRONTO) {
      if (k == SDLK_UP) { U.parRow = 0; U.parCol = U.parEscopo; return 1; }
      if (k == SDLK_DOWN) { U.parRow = 1; U.parCol = 0; return 1; }
      if (U.parRow == 0) {
        if ((k == SDLK_LEFT && !U.parCol) || (k == SDLK_RIGHT && U.parCol)) pn_bater(k == SDLK_RIGHT ? 1 : -1, 0);
        if (k == SDLK_LEFT) {
          ptr_par_escopo(0, versaoAlvos);
          return 1;
        }
        if (k == SDLK_RIGHT) {
          ptr_par_escopo(1, versaoAlvos);
          return 1;
        }
        if (tecla_ok(k)) {
          ptr_par_escopo(U.parCol, versaoAlvos);
          return 1;
        }
      } else {
        if (tecla_ok(k)) {
          ptr_par_rodape_ativar(0, versaoAlvos);
          return 1;
        }
      }
      return 1;
    }

    if (est == COMP_PAR_BLOQUEADO) {
      if (tecla_ok(k)) { companionui_fechar(); return 1; }
      return 1;
    }

    if (est == COMP_PAR_PENDENTE || est == COMP_PAR_CONFIRMADO) {
      if (k == SDLK_LEFT) { U.parCol = 0; return 1; }
      if (k == SDLK_RIGHT) { U.parCol = 1; return 1; }
    } else {
      U.parCol = 0;
    }
    if (tecla_ok(k)) {
      ptr_par_rodape_ativar(U.parCol, versaoAlvos);
      return 1;
    }
    return 1;
  }

  if (U.modo == COMP_UI_CONFIRMACAO) {
    if (k == SDLK_LEFT) { U.confCol = 0; return 1; }
    if (k == SDLK_RIGHT) { U.confCol = 1; return 1; }
    if (tecla_ok(k)) {
      ptr_conf_ativar(U.confCol, versaoAlvos);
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
  if (U.folha.dir) {
    f07_folha_passo(&U.folha, dt);
    if (!U.folha.dir) U.folhaSaindo = 0;
  }
  if (U.modo == COMP_UI_FECHADA && !U.aberta) return;
  digitar_passo(dt, agora);

  if (red) {
    U.entrada = passoFadeReduzido(U.entrada, U.aberta ? 1.0f : 0.0f, dt);
  } else {
    U.entrada = t21_entrada(U.entrada, dt, U.aberta);
  }
  if (!U.aberta && U.entrada <= 0.005f) {
    U.entrada = 0.0f;
    U.modo = COMP_UI_FECHADA;
    U.t8Kind = T8_NADA;
    return;
  }

  if (companionui_bloqueio() || !U.aberta) return;
  if (U.modo == COMP_UI_CONFIRMACAO && !confirmacao_vigente()) {
    companionui_fechar();
    return;
  }
  if (U.modo == COMP_UI_CONVITE) {
    U.conviteMs += dt * 1000.0f;
    for (int i = 0; i < 2; ++i) {
      nv_mola_vai(&U.conviteFoco[i], U.parCol == i, U.parCol == i ? NV_MV_FOCO : NV_MV_DESFOCO);
      nv_mola_anda(&U.conviteFoco[i], dt, red);
    }
    return;
  }

  /* Somente o último comando recebido antes de M passa ao destino em M+1. */
  if (U.t8Fila && U.t8Mfeito) {
    SDL_Event ev = {0};
    ev.type = SDL_KEYDOWN;
    ev.key.keysym.sym = U.t8Tecla;
    U.t8Fila = 0;
    evento_real(&ev);
    if (!U.aberta) return;
  }

  if (t8_ativo()) {
    U.t8T += dt * 1000.0f;
    if (t8_antes_de_m() && U.t8T >= U.t8M) t8_transferir();
    if (U.t8T >= U.t8Tot) U.t8Kind = T8_NADA;
  }
  char av[COMP_AVISO_MAX];
  while (companion_pegar_aviso(av, sizeof av)) mostrar_toast(av, agora);

  if (U.modo == COMP_UI_GERENCIAR) {
    sincronizar_dispositivos_local();
    ajustar_scroll_gerenciar();
    U.gerScroll = companionui_scroll_passo(&U.gerScrollV, U.gerScroll, U.gerScrollAlvo, dt, red);
    if ((Uint32)(agora - U.ultRefreshMs) >= 5000u) {
      U.ultRefreshMs = agora;
      companion_recarregar_dispositivos();
    }
  } else if (U.modo == COMP_UI_PAREAR && U.t8Kind != T8_VOLTAR) {
    CompPareamentoInfo anterior = U.parInfo;
    companion_estado_pareamento(&U.parInfo);
    if (anterior.estado == COMP_PAR_PENDENTE && U.parInfo.estado == COMP_PAR_PENDENTE &&
        !mesmo_pedido(&anterior, &U.parInfo)) abrir_pedido();
    else if (anterior.estado != U.parInfo.estado && !digitar_estado(anterior.estado)) t8_estado(anterior);
    if (!U.aberta) return;
    f07_seg_passo(&U.parSeg, dt);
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
  float direita = box.x + box.w - REL_PAD, cy = rel_linha(box.y);
  if (q->inicial && q->inicial[0]) {
    GfxRect avatar = { direita - REL_AV, cy - REL_AV * 0.5f, REL_AV, REL_AV };
    unsigned cor = q->corBadge ? q->corBadge : NV_C_PROFILE_1;
    gfx_cor(avatar, 0.5f, GFX_TOK_RGB(cor), a);
    gfx_cor(avatar, 0.5f, GFX_TOK_RGB(NV_C_GLASS_ISLAND), 0.58f * a);
    TxtLinha ini = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, q->inicial,
                                         GFX_TOK_BYTES(NV_C_GLASS_FG), 255, REL_AV - 4.0f);
    txt_desenhar_alpha(ini, avatar.x + (avatar.w - ini.w) * 0.5f, cy - ini.h * 0.5f, a);
    direita = avatar.x - REL_GAP - 1.0f;
    rel_fio(direita, cy, a);
    direita -= REL_GAP;
  }
  if (q->hora && q->hora[0]) {
    rel_so_hora(direita, cy, q->hora, a);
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


static void linha(TxtEstilo estilo, const char *s, float x, float cy, float w, unsigned cor, float a) {
  if (a <= 0) return;
  TxtLinha l = txt_linha_corta_bruta(estilo, s, GFX_TOK_BYTES(cor), 255, w);
  txt_desenhar_alpha(l, x, cy - l.h * .5f, a * GFX_TOK_A(cor));
}

static void icone(const char *nome, float cx, float cy, float d, unsigned cor, float a) {
  gfx_icone((GfxRect){cx - d * .5f, cy - d * .5f, d, d}, nome, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

static void privacidade(float x, float y, float w, float a) {
  linha(TXT_VOD_18M, i18n("PINs só podem ser digitados na TV."), x,
        y + NV_SP_FLOW00_CAPTION, w, NV_C_GLASS_FG_66, a);
}

static float corpo(const char *s, float x, float y, float w, float a, int linhas) {
  return txt_bloco_bruto(TXT_VOD_22R, s, GFX_TOK_BYTES(NV_C_GLASS_FG),
                         x, y, w, NV_CP_LINHA, a * GFX_TOK_A(NV_C_GLASS_FG_66), linhas);
}

static void cabecalho(const char *s, float dx, float a) {
  linha(TXT_VOD_40B, s, NV_CP_SAFE_X + dx, NV_CP_TITULO_Y, NV_CP_LISTA_W, NV_C_GLASS_FG, a);
}

/* O alvo focado é uma camada própria. Até M-1 pertence à origem e desde M
 * pertence ao destino, inclusive quando o resto da página está em alfa 0. */
typedef struct { float a, foco, dx; int ptr; } Camada;

static float largura_botao(const char *rotulo, const char *ico) { return pn_botao_w(rotulo, ico); }

static void pilula(GfxRect r, const char *texto, const char *ico, float f, float a) {
  if (a <= 0) return;
  if (r.h == NV_CTRL_H) { pn_botao(r, texto, ico, f, a); return; }
  unsigned t = pn_tinta(NV_C_GLASS_FG, f);   // dentro do segmentado: a trilha ja e o fundo
  TxtLinha l = txt_linha_corta_bruta(TXT_VOD_22S, texto, 255, 255, 255, 255, r.w - NV_SP_ITEMS);
  pn_foco(r, r.h, a * pn_luz(f));
  txt_desenhar_tom(l, r.x + (r.w - l.w) * .5f, r.y + (r.h - l.h) * .5f, GFX_TOK_RGB(t), a);
}
static float camadaFoco(Camada c, float f) { return anim_mistura(c.a, c.foco, f); }

static void botao(Camada c, float x, float y, float w, const char *rotulo, const char *ico,
                  float f, PonteiroFn focar, PonteiroFn ativar, int p, int q) {
  GfxRect r = { x + c.dx, y, w, NV_CTRL_H };
  pilula(r, rotulo, ico, f, camadaFoco(c, f));
  if (c.ptr && (f > 0.5f || c.a > 0)) ponteiro_alvo(r.x, r.y, r.w, r.h, focar, ativar, p, q);
}

static void metadados(const CompDispositivo *d, char *dst, size_t n) {
  const char *estado = d->online ? i18n("Online agora") : i18n("Desconectado");
  char visto[128];
  if (!d->online && d->vistoEm) {
    int dias = (int)(difftime(time(NULL), (time_t)d->vistoEm) / 86400);
    if (dias >= 2) {
      snprintf(visto, sizeof visto, i18n("Visto há %d dias"), dias);
      estado = visto;
    }
  }
  snprintf(dst, n, "%s · %s", estado, d->escopoCasa ? i18n("Perfis desta TV") : i18n("Só este perfil"));
}

/* O aparelho desenhado: aceso quando está ligado, apagado quando não. */
static void desenhar_fone(GfxRect r, int ligado, float a) {
  float raio = 38.0f * r.w / NV_CP_FONE_W / r.h;
  GfxRect t = { r.x + 8, r.y + 8, r.w - 16, r.h - 16 };
  float rt = (38.0f * r.w / NV_CP_FONE_W - 8) / t.h;
  gfx_sombra_caixa_sob(r, raio * r.h, 0, 16, 38, NV_C_FLOW00_SHADOW, a);
  tok_cor(r, raio, NV_C_SOLID_ROW_FOCUS, a);
  tok_cor(t, rt, NV_C_GLASS_SOLID, a);
  if (ligado) {
    float rr, gg, bb;
    ajustes_acento(&rr, &gg, &bb);
    gfx_rect(t, 0, GFX_BRILHO_TOPO, 0, 1, 0, rt, rr, gg, bb, .55f * a);
  }
  icone("aj_smartphone", t.x + t.w * .5f, t.y + t.h * .5f, r.w * .24f, NV_C_GLASS_FG, a * (ligado ? .9f : .28f));
}

static void desenhar_lista(Camada c, int comFoco) {
  char meta[384];
  for (int i = 0; i < U.nDisps; i++) {
    const CompDispositivo *d = &U.disps[i];
    int sel = U.gerRow == i || (U.gerRow == U.nDisps && gerUltimo == i);
    float g = pn_vivo(&U.gerScroll, i, sel), k = .78f + .22f * g;
    float x = NV_CP_SAFE_X + (float)i * NV_CP_COL - U.gerScroll + c.dx;
    if (x > NV_TELA_W || x + NV_CP_COL < 0) continue;
    GfxRect fone = { x, NV_CP_FONE_Y + NV_CP_FONE_H * (1 - k) * .5f, NV_CP_FONE_W * k, NV_CP_FONE_H * k };
    float tx = fone.x + fone.w + 38, ty = fone.y + 34, tw = NV_CP_COL - fone.w - 90;
    desenhar_fone(fone, d->online, c.a);
    linha(g > .5f ? TXT_VOD_40B : TXT_VOD_26B, d->nome[0] ? d->nome : i18n("Celular"), tx, ty, tw, NV_C_GLASS_FG, c.a);
    metadados(d, meta, sizeof meta);
    float mx = tx;
    if (d->online) { tok_cor((GfxRect){ tx, ty + 42, 12, 12 }, NV_RAIO_PILL, NV_C_PRESSURE_OK, c.a); mx += 24; }
    linha(TXT_VOD_22M, meta, mx, ty + 48, tw - (mx - tx), NV_C_GLASS_FG_66, c.a);
    int linhaFoco = comFoco && U.gerRow == i;
    static const char *const ICO[GER_N] = { "aj_bell-ring", "aj_users", "aj_unlink" };
    const char *rot[GER_N] = { i18n("Fazer tocar"), i18n(d->escopoCasa ? "Usar só neste perfil" : "Usar em todos os perfis"), i18n("Desconectar") };
    for (int b = 0; b < GER_N; b++) {
      float f = pn_vivo(&U.gerRow, GER_N * i + b, linhaFoco && U.gerCol == b);
      // Em pe, os vizinhos abrem na vertical.
      float abre = 0;
      if (b) abre += 3 * pn_vivo(&U.gerRow, GER_N * i + b - 1, linhaFoco && U.gerCol == b - 1);
      if (b + 1 < GER_N) abre -= 3 * pn_vivo(&U.gerRow, GER_N * i + b + 1, linhaFoco && U.gerCol == b + 1);
      if (linhaFoco) abre += pn_limY;
      botao(c, tx - c.dx + (linhaFoco ? pn_limX : 0), ty + 92 + 76.0f * (float)b + abre, largura_botao(rot[b], ICO[b]), rot[b], ICO[b], f,
            ptr_ger_focar, ptr_ger_ativar, GER_N * i + b, versaoAlvos);
    }
  }
}

/* Página e frase: pequeno em cima, a notícia da vez grande embaixo. */
static void desenhar_topo(Camada c) {
  const CompDispositivo *on = NULL;
  char frase[256];
  for (int i = 0; i < U.nDisps && !on; i++) if (U.disps[i].online) on = &U.disps[i];
  linha(TXT_VOD_40B, i18n("Celulares"), NV_CP_SAFE_X + c.dx, NV_CP_TITULO_Y, NV_CP_LISTA_W, NV_C_GLASS_FG_66, c.a);
  if (on) snprintf(frase, sizeof frase, i18n("%s está conectado"), on->nome[0] ? on->nome : i18n("Celular"));
  else if (U.nDisps == 1) snprintf(frase, sizeof frase, "%s", i18n("1 pareado"));
  else if (U.nDisps) snprintf(frase, sizeof frase, i18n("%d pareados"), U.nDisps);
  else snprintf(frase, sizeof frase, "%s", verificando() ? i18n("Verificando celulares...") : i18n("Seu celular pode ser o controle"));
  linha(TXT_VOD_52B, frase, NV_CP_SAFE_X + c.dx, 156, 1500, NV_C_GLASS_FG, c.a);
}

static void desenhar_gerenciar(Camada c, Uint32 agora, int comFoco, int titulo) {
  float x = NV_CP_SAFE_X + c.dx, yAcao = NV_CP_ACOES_Y;
  float xAcao = NV_CP_SAFE_X;
  (void)titulo;
  desenhar_topo(c);
  if (U.nDisps) {
    desenhar_lista(c, comFoco);
    privacidade(x, yAcao + NV_CTRL_H + NV_SP_BLOCKS, NV_CP_TXT_W, c.a);
  } else {
    int carga = verificando();
    desenhar_fone((GfxRect){ x, NV_CP_FONE_Y, NV_CP_FONE_W, NV_CP_FONE_H }, 0, c.a * (carga ? .5f : 1));
    if (carga) return;
    corpo(i18n("Busque digitando, vote sem ninguém ver, escreva resenhas longas e importe do Letterboxd."),
          x + NV_CP_FONE_W + 64, NV_CP_FONE_Y + 40, NV_CP_VAZIO_W, c.a, 4);
    xAcao = NV_CP_SAFE_X + NV_CP_FONE_W + 64;
    yAcao = NV_CP_FONE_Y + 220;
  }
  const char *texto = i18n("Conectar celular");
  int sel = comFoco && U.gerRow == U.nDisps;
  /* Se o aparelho saiu, uma tecla anterior ao redesenho não pode
   * acionar o rodapé que ainda não foi apresentado ao usuário. */
  if (sel && c.ptr && c.foco > 0) U.gerPerdeuAlvo = 0;
  float fs = pn_vivo(&U.gerRow, -1, sel);
  botao(c, xAcao + (sel ? pn_limX : 0), yAcao + (sel ? pn_limY : 0), largura_botao(texto, "aj_plus"), texto, "aj_plus",
        fs, ptr_ger_focar, ptr_ger_ativar, GER_N * U.nDisps, versaoAlvos);
  if (U.toast[0] && (Sint32)(U.toastAteMs - agora) > 0)
    desenhar_pill_aviso(NV_TELA_W * .5f + c.dx, NV_CP_TOAST_Y, U.toast, c.a);
}

/* A textura conserva os quatro módulos da zona de silêncio. A borda branca
 * fica fora da textura e o alfa de entrada atua uma só vez. */
static void desenhar_qr(const CompPareamentoInfo *pi, float dx, float a, float tinta, Uint32 agora) {
  if (a <= 0) return;
  /* A amostragem NEAREST e o recorte interno do anel devem concordar
   * no mesmo pixel também durante o deslocamento horizontal. */
  GfxRect r = { roundf(NV_CP_QR_X + dx), NV_CP_QR_Y, NV_CP_QR_L, NV_CP_QR_L };
  float raio = NV_R_PANEL / r.h, cx = r.x + r.w * .5f, cy = r.y + r.h * .5f;
  if ((pi->estado == COMP_PAR_PRONTO || pi->estado == COMP_PAR_EXPIRADO) && pi->url[0]) {
    if (tinta == 1) gfx_anel(r, raio, NV_R_PANEL, GFX_TOK_RGB(NV_C_QR_PAPER), a);
    else tok_cor(r, raio, NV_C_QR_PAPER, a);
    if (tinta > 0)
      celb_qr_desenhar_textura(pi->url, r.x + NV_R_PANEL, r.y + NV_R_PANEL,
                               r.w - 2 * NV_R_PANEL, tinta * a);
    /* Os mesmos seis numeros, para quem digita em vez de ler o QR. */
    if (pi->estado == COMP_PAR_PRONTO && strlen(pi->codigo) == 6) {
      char cod[16];
      snprintf(cod, sizeof cod, "%.3s %.3s", pi->codigo, pi->codigo + 3);
      TxtLinha l = txt_linha_bruta(TXT_VOD_40B, cod, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      txt_desenhar_alpha(l, cx - l.w * .5f, r.y + r.h + NV_SP_BLOCKS, tinta * a);
    }
    return;
  }
  unsigned material = ajustes_vidro() ? NV_C_GLASS_INFO : NV_C_SOLID_INFO;
  tok_cor(r, raio, material, a);
  if (ajustes_vidro() && U.t8Kind == T8_ESTADO && !t8_antes_de_m())
    tok_cor(r, raio, NV_C_GLASS_CHIP, a * (1 - t8_entrada()));
  if (pi->estado == COMP_PAR_CRIANDO) {
    plrui_anel_solto(cx, cy, NV_SP_TV_SAFE, agora, a);
    const char *prep = i18n("Preparando código...");
    float pw = (float)txt_linha_bruta(TXT_VOD_22M, prep, 255, 255, 255, 255).w;
    linha(TXT_VOD_22M, prep, cx - pw * .5f, cy + NV_SP_TV_SAFE, r.w, NV_C_GLASS_FG_66, a);
    return;
  }
  int recusado = pi->estado == COMP_PAR_RECUSADO;
  const char *nome = pi->estado == COMP_PAR_BLOQUEADO ? "aj_baby" : recusado ? "aj_circle" : "aj_wifi-off";
  float iconeA = U.t8Kind == T8_ESTADO ? (t8_antes_de_m() ? t8_saida() : t8_entrada()) * a : a;
  icone(nome, cx, cy, 2 * NV_R_ISLAND, NV_C_GLASS_FG_45, iconeA);
  if (recusado) icone("aj_x", cx, cy, NV_R_PANEL_LG, NV_C_GLASS_FG_45, iconeA);
}

static void escopo(Camada c, float y) {
  const char *rot[2] = { i18n("Só este perfil"), i18n("Perfis desta TV") };
  float x = NV_CP_TXT_X + c.dx, pos = U.parSeg.red ? (float)U.parEscopo : U.parSeg.atual;
  int focado = U.parRow ? -1 : U.parCol;
  y += (NV_CTRL_H - PN_FINO_H) * .5f;
  for (int i = 0; i < 2; i++) {
    float on = anim_clamp(1.0f - fabsf(pos - (float)i), 0.0f, 1.0f), f = pn_vivo(&U.parCol, i, focado == i);
    GfxRect r = { x, y, fminf(pn_aba_w(rot[i], NULL), NV_CP_TXT_W * .5f - 8), PN_FINO_H };
    if (focado == i) r.x += pn_limX;
    pn_aba(r, rot[i], NULL, on, f, camadaFoco(c, fminf(f, 1)));
    if (c.ptr && (f > 0.5f || c.a > 0)) ponteiro_alvo(r.x, r.y, r.w, r.h, ptr_par_escopo_focar, ptr_par_escopo, i, versaoAlvos);
    x += r.w + 8;
  }
}

static const char *permissoes(void) {
  return i18n("Este celular poderá buscar, controlar a TV, votar em grupo, escrever resenhas e importar do Letterboxd. Também poderá digitar, editar canais e fontes e ver o registro da TV.");
}

static void desenhar_texto_parear(const CompPareamentoInfo *pi, Camada c) {
  CompParEstado e = pi->estado;
  float x = NV_CP_TXT_X + c.dx;
  const char *tit, *sub;
  if (tem_escopo(e)) {
    tit = i18n("Aponte a câmera do celular para cá");
    sub = permissoes();
  } else if (e == COMP_PAR_EXPIRADO) {
    tit = i18n("O código venceu");
    sub = i18n("Cada código dura 5 minutos, para ninguém usar uma foto antiga da sua tela.");
  } else if (e == COMP_PAR_RECUSADO) {
    tit = i18n("Conexão recusada");
    sub = i18n("Alguém recusou nesta TV. Se foi engano, gere um código novo.");
  } else if (e == COMP_PAR_BLOQUEADO) {
    tit = i18n("Disponível apenas em perfis adultos.");
    sub = i18n("Mude para um perfil adulto para conectar um celular.");
  } else {
    tit = i18n("Não foi possível conectar");
    sub = pi->erro[0] ? pi->erro : i18n("Confira a conexão da TV e tente novamente.");
  }
  linha(TXT_VOD_40B, tit, x, NV_CP_TXT_Y + NV_SP_BLOCKS, NV_CP_TXT_W, NV_C_GLASS_FG, c.a);
  float y = NV_CP_TXT_Y + NV_SP_TV_SAFE + NV_SP_BLOCKS;
  float h = corpo(sub, x, y, tem_escopo(e) ? NV_CP_TXT_W - NV_CP_SAFE_X * 2 : NV_CP_TXT_W, c.a, 4);
  if (tem_escopo(e)) {
    float dy = fmaxf(0, h - 2 * NV_CP_LINHA);
    if (e == COMP_PAR_PRONTO) {
      char tempo[128];
      int segundos = pi->restanteS > 0 ? pi->restanteS : 0;
      snprintf(tempo, sizeof tempo, i18n("Válido por %d:%02d"), segundos / 60, segundos % 60);
      icone("aj_timer", x + NV_TXT_BODY_L_SIZE * .5f, NV_CP_VALIDADE_Y + dy, NV_TXT_BODY_L_SIZE, NV_C_GLASS_FG_66, c.a);
      linha(TXT_VOD_22M, tempo, x + NV_SP_FLOW00_INSET, NV_CP_VALIDADE_Y + dy, NV_CP_TXT_W, NV_C_GLASS_FG, c.a);
    }
    linha(TXT_VOD_18M, i18n("Usar com"), x, NV_CP_ESC_Y - NV_SP_BLOCKS + dy,
          NV_CP_TXT_W, NV_C_GLASS_FG_66, c.a);
    escopo(c, NV_CP_ESC_Y + dy);
    if (U.parRow) {
      const char *ger = i18n("Gerenciar celulares");
      botao(c, NV_CP_SAFE_X, NV_CP_RODAPE_Y, largura_botao(ger, "aj_smartphone"), ger,
            "aj_smartphone", 1, ptr_par_rodape_focar, ptr_par_rodape_ativar, 0, versaoAlvos);
    }
  } else if (e != COMP_PAR_BLOQUEADO) {
    const char *rot = e == COMP_PAR_ERRO ? i18n("Tentar novamente") : i18n("Gerar um novo código");
    botao(c, NV_CP_TXT_X, NV_CP_TENTAR_Y + fmaxf(0, h - NV_CP_LINHA), largura_botao(rot, "aj_rotate-cw"),
          rot, "aj_rotate-cw", 1, ptr_par_rodape_focar, ptr_par_rodape_ativar, 0, versaoAlvos);
  }
}

static void desenhar_conexao(Camada c, Uint32 agora) {
  int mudando = U.t8Kind == T8_ESTADO;
  const CompPareamentoInfo *pi = mudando && t8_antes_de_m() ? &U.parAnt : &U.parInfo;
  int bloqueio = pi->estado == COMP_PAR_BLOQUEADO;
  cabecalho(bloqueio ? i18n("Celulares") : i18n("Conectar celular"), c.dx, c.a);
  float tinta = pi->estado == COMP_PAR_EXPIRADO ? NV_CP_QR_VENCIDO : 1;
  float placa = c.a;
  if (mudando) {
    c.a *= t8_antes_de_m() ? t8_saida() : t8_entrada();
    if (pi->estado == COMP_PAR_PRONTO) {
      if (t8_antes_de_m() && U.parInfo.estado == COMP_PAR_EXPIRADO)
        tinta = NV_CP_QR_VENCIDO + (1 - NV_CP_QR_VENCIDO) * c.a;
      else tinta = c.a;
    }
  }
  float alfaQr = placa;
  if (U.t8Kind == T8_CONECTAR) alfaQr = U.entrada * t8_qr();
  if (U.t8Kind == T8_VOLTAR && t8_antes_de_m() && U.t8Alfa > 0)
    alfaQr *= U.t8Qr / U.t8Alfa;
  desenhar_qr(pi, c.dx, alfaQr, tinta, agora);
  desenhar_texto_parear(pi, c);
  if (!bloqueio) privacidade(NV_CP_TXT_X + c.dx, NV_CP_PRIVACIDADE_Y, NV_CP_TXT_W, placa);
}

/* Convite opcional de primeira abertura e do player. A arte vem do pacote,
 * sem bloquear a UI no carregamento da textura ou na ausência do arquivo. */
static GLuint arte_convite(const char *rel, float largura) {
  char caminho[1100];
  gfx_arte_caminho(rel, caminho, sizeof caminho);
  return tex_obter_larg(caminho, largura);
}

static void desenhar_convite(Camada c) {
  const int red = ajustes_animacoes_reduzidas_usuario();
  const float a = c.a, x = 120 + c.dx;
  const float chega = red ? 1 : f07_curva_expo(f07_jan(U.conviteMs, 0, 430));
  const float pulso = red ? 0 : sinf(U.conviteMs * .0015f);
  const float cx = 1448 + NV_CP_DX + c.dx, cy = 576 + NV_CP_DY * .5f + (1 - chega) * NV_MOTION_ENTER_DY + 5 * pulso;
  GfxRect tela = {0, 0, NV_TELA_W, NV_TELA_H};
  GLuint fundo = arte_convite("marcas/companion-noite.jpg", 1440);
  GLuint marca = arte_convite("marcas/companion-512.png", 384);
  if (fundo) gfx_rect(tela, fundo, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, a);
  const float pos[] = { 0, .39f, .78f, 1 };
  const unsigned veu[] = { fluxo00_alfa(NV_C_GLASS_BG, a * .85f), fluxo00_alfa(NV_C_GLASS_BG, a * .70f),
                           fluxo00_alfa(NV_C_GLASS_BG, a * .24f), fluxo00_alfa(NV_C_GLASS_BG, a * .42f) };
  gfx_degrade(tela, 0, 1, 4, pos, veu);
  const float radial[] = {0, 1};
  const unsigned halo[] = { fluxo00_alfa(NV_C_BLUE, .42f * a), fluxo00_alfa(NV_C_BLUE, 0) };
  gfx_degrade_radial((GfxRect){cx - 400, cy - 400, 800, 800}, cx, cy, 400, 400, 2, radial, halo);
  for (int i = 0; i < 3; ++i) {
    float r = 226 + i * (48 + 3 * pulso) - (1 - chega) * (14 * i);
    gfx_anel((GfxRect){cx - r, cy - r, 2 * r, 2 * r}, .5f, 1.5f, GFX_TOK_RGB(NV_C_GLASS_FG), .21f * a);
  }
  if (marca) {
    const float d = 368 * (.94f + .06f * chega);
    GfxRect ic = {cx - d * .5f, cy - d * .5f, d, d};
    gfx_girar(.095f + .012f * pulso, cx, cy);
    gfx_sombra_caixa_sob(ic, d * .24f, 0, 22, 52, NV_C_PN_SOMBRA_LARGA, a);
    gfx_rect(ic, marca, GFX_ARTE, 0, 0, 0, .24f, 1, 1, 1, a);
    gfx_anel(ic, .24f, 2, GFX_TOK_RGB(NV_C_GLASS_FG), .16f * a);
    gfx_sem_girar();
  } else icone("aj_smartphone", cx, cy, 174, NV_C_GLASS_FG, a);

  icone("aj_tv", x, 110, 36, NV_C_GLASS_FG, a);
  linha(TXT_VOD_30M, "Nuvio TV", x + 38, 110, 500, NV_C_GLASS_FG, a);
  char nome[COMP_NOME_MAX] = {0};
  if (companion_perfil_atual_nome(nome, sizeof nome) && nome[0]) {
    float w = fminf(500, txt_largura(TXT_VOD_30M, nome) + 4);
    linha(TXT_VOD_30M, nome, 1732 + NV_CP_DX - w + c.dx, 110, w, NV_C_GLASS_FG, a);
    menu_avatar_d21(1752 + NV_CP_DX + c.dx, 78, 64, a);
  }
  float y = 278 + (1 - chega) * NV_MOTION_ENTER_DY;
  linha(TXT_VOD_22B, "NUVIO COMPANION", x, y + 8, 700, NV_C_P8_HALO_CYAN, a);
  const char *tit = i18n("Controle a TV pelo celular.");
  const char *sub = i18n("Pause, avance e troque as legendas. Basta abrir o Companion no navegador.");
  /* A largura total não prevê onde cada idioma vai quebrar uma palavra.
   * Medir com a mesma fonte e o mesmo algoritmo usados no desenho. */
  TxtEstilo estilo = TXT_VOD_88B;
  if (txt_bloco_bruto(estilo, tit, GFX_TOK_BYTES(NV_C_GLASS_FG), 0, 0, 785, 100, 0, 3) > 200)
    estilo = TXT_VOD_68B;
  if (estilo == TXT_VOD_68B &&
      txt_bloco_bruto(estilo, tit, GFX_TOK_BYTES(NV_C_GLASS_FG), 0, 0, 785, 100, 0, 3) > 200)
    estilo = TXT_VOD_56B;
  float altura = txt_bloco_bruto(TXT_VOD_32M, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 0, 0, 838, 45, 0, 4);
  txt_bloco_bruto(estilo, tit, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y + 38, 785, 100, a, 2);
  txt_bloco_bruto(altura > 135 ? TXT_VOD_26M : TXT_VOD_32M, sub,
                  GFX_TOK_BYTES(NV_C_GLASS_FG), x, y + 276, 838, 45, .92f * a, 3);
  const char *rot[] = { i18n("Parear agora"), i18n("Agora não") };
  float bx = 120;
  for (int i = 0; i < 2; ++i) {
    const char *ico = i ? NULL : "aj_smartphone";
    float w = fmaxf(i ? 200 : 268, largura_botao(rot[i], ico));
    botao(c, bx, 718, w, rot[i], ico, anim_clamp(U.conviteFoco[i].x, 0, 1),
          ptr_convite_focar, ptr_convite_ativar, i, versaoAlvos);
    bx += w + 22;
  }
  icone("aj_clock", x + 15, 850, 30, NV_C_GLASS_FG_88, a);
  linha(TXT_VOD_26M, i18n("Você também pode parear depois."), x + 48, 850, 950, NV_C_GLASS_FG_88, a);
}

// Um pedido por vez (pranchas l84svY e krCzt): o aparelho grande, o nome dele
// e o que vai poder fazer. Pronto: o mesmo aparelho, com o certo verde.
static void desenhar_folha(Camada c, float a, const char *nome, int casa, int ligado, int avulsa) {
  int col = avulsa ? U.confCol : U.parCol;
  PonteiroFn focar = avulsa ? ptr_conf_focar : ptr_par_rodape_focar;
  PonteiroFn ativar = avulsa ? ptr_conf_ativar : ptr_par_rodape_ativar;
  const char *quem = nome[0] ? nome : i18n("Celular");
  const char *rot[2] = { ligado ? i18n("Ver celulares") : i18n("Agora não"), ligado ? i18n("Fechar") : i18n("Permitir") };
  const char *ico[2] = { ligado ? "aj_smartphone" : NULL, ligado ? NULL : "aj_check" };
  int aguardando = !avulsa && !ligado && U.parInfo.estado == COMP_PAR_CONFIRMANDO;
  const float ox = NV_CP_DX * .5f, oy = NV_CP_DY * .5f;
  const float x = 800 + ox, w = 960;
  char tit[384], texto[1024];
  if (ligado) {
    snprintf(tit, sizeof tit, i18n("%s está pronto"), quem);
    snprintf(texto, sizeof texto, "%s", U.modoAnt == COMP_UI_CONVITE
             ? i18n("Controle a TV pelo celular.") : i18n("Abra a busca nesta TV e digite no celular."));
  } else {
    snprintf(tit, sizeof tit, i18n("Deixar %s se conectar?"), quem);
    snprintf(texto, sizeof texto, "%s %s", i18n(casa ? "Vale para todos os perfis desta TV." : "Vale só para este perfil."), permissoes());
  }
  f07_social_fundo(a);
  if (c.ptr) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
  float k = U.folha.red ? 1 : .94f + .06f * fminf(1, a), fw = 255 * k, fh = 520 * k;
  GfxRect fone = { 470 + ox + (255 - fw) * .5f, 250 + oy + (520 - fh) * .5f, fw, fh };
  desenhar_fone(fone, 1, a);
  if (ligado) {
    GfxRect ck = { fone.x + fone.w - 48, fone.y + fone.h - 70, 72, 72 };
    tok_cor(ck, .5f, NV_C_PRESSURE_OK, c.a);
    icone("aj_check", ck.x + 36, ck.y + 36, 34, NV_C_BG, c.a);
  }
  TxtEstilo est = txt_largura(TXT_VOD_60B, tit) <= w ? TXT_VOD_60B : TXT_VOD_40B;
  float h = txt_bloco_bruto(TXT_VOD_26M, texto, GFX_TOK_BYTES(NV_C_GLASS_FG), x, 0, w, 36, 0, 5);
  float y = 510 + oy - (100 + h + (ligado ? 40 : 106) + NV_CTRL_H) * .5f;
  linha(est, tit, x, y + 34, w, NV_C_GLASS_FG, c.a);
  txt_bloco_bruto(TXT_VOD_26M, texto, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y + 86, w, 36, c.a * GFX_TOK_A(NV_C_GLASS_FG_88), 5);
  y += 100 + h + 26;
  if (!ligado) {
    icone("aj_shield-check", x + 16, y + 6, 32, NV_C_P8_HALO_CYAN, c.a);
    linha(TXT_VOD_26M, i18n("Permita só se reconhecer o aparelho."), x + 48, y + 6, w - 48, NV_C_GLASS_FG, c.a);
    y += 66;
  }
  if (aguardando) {
    linha(TXT_VOD_26M, i18n("Conectando…"), x, y + NV_CTRL_H / 2, w, NV_C_GLASS_FG, c.a);
    return;
  }
  float bx = x;
  for (int i = 0; i < 2; i++) {
    int f0 = !U.folhaSaindo && (col != 0) == i;
    float f = U.folhaSaindo ? (float)((col != 0) == i) : pn_vivo(&U.folha, i, f0), bw = largura_botao(rot[i], ico[i]);
    GfxRect r = { bx, y, bw, NV_CTRL_H };
    pilula(r, rot[i], ico[i], f, camadaFoco(c, f));
    if (c.ptr && (f0 || c.a > 0)) ponteiro_alvo(r.x, r.y, r.w, r.h, focar, ativar, i, versaoAlvos);
    bx += bw + 14;
  }
  if (!ligado) privacidade(x, y + NV_CTRL_H + 30, w, c.a);
}

static void folha_saindo(float a) {
  float v = U.folha.v * a;
  int ligada = U.tipoSaida == SAIDA_LIGADO, avulsa = U.tipoSaida == SAIDA_AVULSA;
  desenhar_folha((Camada){v, 0, 0, 0}, v,
                 avulsa ? U.conf.celNome : U.parInfo.celNome,
                 avulsa ? U.conf.escopoCasa : U.parInfo.celEscopoCasa, ligada, avulsa);
}

void companionui_desenhar_folha_saida(void) {
  if (!companionui_folha_fechando()) return;
  ESCALA_SE_COUBER_INI(NV_TELA_W, NV_TELA_H);
  folha_saindo(1);
  ESCALA_SE_COUBER_FIM();
}

static void folha_pareamento(Camada c) {
  int dip = U.t8Kind == T8_FOLHA;
  int recusa = U.t8Kind == T8_ESTADO && t8_antes_de_m();
  int ligado = !t8_antes_de_m() && U.parInfo.estado == COMP_PAR_CONFIRMADO;
  const CompPareamentoInfo *pi = t8_antes_de_m() ? &U.parAnt : &U.parInfo;
  desenhar_gerenciar((Camada){c.a, 0, 0, 0}, 0, 0, 1);
  float a = c.a;
  if (recusa) {
    c.a *= t8_saida();
    a = c.a;
  } else if (dip) c.a *= t8_antes_de_m() ? t8_saida() : t8_entrada();
  else if (!ligado) {
    a *= U.folha.v;
    c.a = a; /* O alvo da folha já é opaco no primeiro quadro de T1. */
  }
  desenhar_folha(c, a, pi->celNome, pi->celEscopoCasa, ligado, 0);
}

#include "companionui_digitar.inc"

static Camada camada_pagina(float a) {
  int red = ajustes_animacoes_reduzidas_usuario();
  Camada c = {a, a, 0, U.aberta && !t8_antes_de_m()};
  if (U.t8Kind == T8_REVERTER) {
    float volta = f07_curva_rev(f07_jan(U.t8T, 0, U.t8Tot));
    c.a *= U.t8Alfa + (1 - U.t8Alfa) * volta;
    if (!red) c.dx = -NV_MOTION_ENTER_DY * (1 - U.t8Alfa) * (1 - volta);
  } else if (U.t8Kind == T8_CONECTAR || U.t8Kind == T8_VOLTAR) {
    int dir = U.t8Kind == T8_CONECTAR ? 1 : -1;
    if (t8_antes_de_m()) {
      c.a *= t8_saida();
      if (!red) {
        float p = f07_curva_saida(f07_jan(U.t8T, 0, U.t8M));
        c.dx = U.t8Dx * (1 - p) - dir * NV_MOTION_ENTER_DY * p;
      }
    } else {
      c.a *= t8_entrada();
      if (!red) c.dx = dir * NV_MOTION_ENTER_DY * (1 - f07_curva_expo(f07_jan(U.t8T, U.t8M, U.t8Tot)));
    }
  }
  return c;
}

void companionui_desenhar(Uint32 agora) {
  if (U.modo == COMP_UI_FECHADA || U.entrada <= 0.005f) return;
  float a = anim_clamp(U.entrada, 0, 1);
  ESCALA_SE_COUBER_INI(NV_TELA_W, NV_TELA_H);
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptr_fechar, 0, versaoAlvos);
  Camada c = camada_pagina(a);
  if (U.modo == COMP_UI_CONFIRMACAO) {
    c.a = U.folha.v;
    desenhar_folha(c, U.folha.v, U.conf.celNome, U.conf.escopoCasa, 0, 1);
  } else if (digitarSemEscopo()) {   /* por cima da Busca: sem o fundo de pagina */
    if (U.parInfo.estado == COMP_PAR_PENDENTE || U.parInfo.estado == COMP_PAR_CONFIRMANDO) {
      c.a = a * U.folha.v;
      desenhar_folha(c, c.a, U.parInfo.celNome, U.parInfo.celEscopoCasa, 0, 0);
    } else digitar_desenhar(a, agora);
  } else {
    f07_social_fundo(a);
    if (ajustes_vidro()) gfx_vidro_cobrir();
    if (U.modo == COMP_UI_CONVITE || (U.modoAnt == COMP_UI_CONVITE && U.t8Kind == T8_CONECTAR && t8_antes_de_m())) {
      desenhar_convite(c);
    } else if (U.modo == COMP_UI_GERENCIAR || (U.t8Kind == T8_CONECTAR && t8_antes_de_m())) {
      desenhar_gerenciar(c, agora, 1, 1);
      if (U.folhaSaindo) folha_saindo(a);
    } else {
      CompParEstado estado = t8_antes_de_m() && U.t8Kind != T8_VOLTAR ? U.parAnt.estado : U.parInfo.estado;
      if (estado == COMP_PAR_PENDENTE || estado == COMP_PAR_CONFIRMANDO || estado == COMP_PAR_CONFIRMADO)
        folha_pareamento(c);
      else desenhar_conexao(c, agora);
    }
  }
  ESCALA_SE_COUBER_FIM();
}
