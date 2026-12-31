// Watch Together: a cola com o app — ver juntos.h.
#include "juntos.h"
#include "juntos_regras.h"
#include "nv_ticks.h"
#include "atividade.h"
#include "diario.h"
#include "discordws.h"
#include "idioma.h"
#include "ilha.h"
#include "js.h"
#include "juntosfonte.h"
#include "juntosui.h"
#include "avisodisp.h"
#include "perfilinfantil.h"
#include "player.h"
#include "recomenda.h"
#include "rede.h"
#include "trakt.h"
#include "video.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nvbackend.h"
#ifndef NV_REC_URL
#define NV_REC_URL ""
#endif

#if defined(NV_ANDROID)
#define PLAT "android"
#elif defined(NV_TPK)
#define PLAT "tpk"
#elif defined(__EMSCRIPTEN__)
#define PLAT "wgt"
#elif defined(__APPLE__)
#define PLAT "mac"
#elif defined(_WIN32)
#define PLAT "windows"
#elif defined(NV_LINUX_DESKTOP)
#define PLAT "linux"
#else
#define PLAT "lg"
#endif

#define PRAZO_S          12
#define CONVITES_MS      20000u   // fora do player (plano 7.2)
#define CONVITES_PLR_MS  60000u   // dentro do player
#define CONVITES_ESPERA  15000u   // o app assenta antes da primeira consulta
#define FONTE_ESPERA_MS  JUNTOS_FONTE_ESPERA_MS    // sem a mesma fonte, a mais parecida depois disto
#define RECONECTA_MAX_MS 30000u
#define RECONECTA_TETO   60000u   // depois de 60 s fora, a sala ja seguiu: sai

// ---- o fio de rede ---------------------------------------------------------------------
typedef enum { OP_CRIAR = 1, OP_ENTRAR, OP_CONVITES, OP_RECUSAR, OP_FIM, OP_SILENCIAR, OP_CONVIDAR } OpTipo;
typedef struct { OpTipo tipo; unsigned gen, pedido; char rota[48]; char *corpo; int get; } Op;
typedef struct { OpTipo tipo; unsigned gen, pedido; int status; char *txt; } Resp;
#define FILA 8
static SDL_mutex *mtx;
static SDL_cond *cond;
static Op fila[FILA]; static int nFila;
static Resp caixa[FILA]; static int nCaixa;
static int fioVivo;
// Uma fila de saida, uma de respostas e uma operacao no fio. Os destinatarios
// ficam no fio principal, sem copiar lotes de IDs para a pilha da TV.
#define LOTES_CONVITES (2 * FILA + 2)
typedef struct {
  unsigned pedido, geracao;
  char sala[40], ids[JUNTOS_CONVIDADOS_MAX][JSP_ID];
  int n;
} LoteConvites;
static LoteConvites convites[LOTES_CONVITES];
static unsigned pedidoConvite;
static unsigned gen;   // sobe na troca de perfil e ao sair: resposta velha nao vale

static int fioLaco(void *u) {
  (void)u;
  for (;;) {
    Op op;
    Resp r;
    const char *cab[4];
    char aut[NV_AUT_TAM], via[40], pf[40], url[400];
    SDL_LockMutex(mtx);
    while (!nFila) SDL_CondWait(cond, mtx);
    op = fila[0];
    memmove(&fila[0], &fila[1], sizeof fila[0] * (size_t)(--nFila));
    SDL_UnlockMutex(mtx);
    memset(&r, 0, sizeof r);
    r.tipo = op.tipo; r.gen = op.gen; r.pedido = op.pedido;
    printf("[juntos] http: op=%d requesting auth\n", op.tipo);
    if (recomenda_cabecalhos(cab, aut, sizeof aut, via, sizeof via, pf, sizeof pf)) {
      printf("[juntos] http: op=%d auth ready, request started\n", op.tipo);
      nv_rec_url_copiar(url, sizeof url);
        { size_t n_ = strlen(url); snprintf(url + n_, sizeof url - n_, "%s", op.rota); }
      r.txt = op.get ? rede_baixar_st(url, PRAZO_S, cab, &r.status)
                     : rede_postar_st(url, PRAZO_S, cab, op.corpo ? op.corpo : "{}", &r.status);
      if (r.status == 401 && !strcmp(via, "X-Nuvio-Auth: trakt"))
        trakt_http_recusada();
    } else {
      r.status = -1; // Local auth failure, not an HTTP response.
      printf("[juntos] http: op=%d auth unavailable (request not sent)\n", op.tipo);
    }
    printf("[juntos] http: op=%d status=%d transport=%s\n", op.tipo, r.status,
           r.status < 0 ? "auth unavailable" : r.status ? "ok" : "failed");
    free(op.corpo);
    SDL_LockMutex(mtx);
    if (nCaixa < FILA) caixa[nCaixa++] = r;
    else free(r.txt);
    SDL_UnlockMutex(mtx);
  }
  return 0;
}

static int pedir(OpTipo tipo, const char *rota, const char *corpo, int get) {
  Op op;
  if (!nv_rec_url_ativo()) { printf("[juntos] http: service not configured\n"); return 0; }
  if (!mtx) { mtx = SDL_CreateMutex(); cond = SDL_CreateCond(); }
  if (!mtx || !cond) { printf("[juntos] http: queue initialization failed\n"); return 0; }
  memset(&op, 0, sizeof op);
  op.tipo = tipo; op.gen = gen; op.get = get;
  snprintf(op.rota, sizeof op.rota, "%s", rota);
  op.corpo = corpo ? strdup(corpo) : NULL;
  if (corpo && !op.corpo) return 0;
  // Perfil infantil: o servidor aplica as regras quando recebe `infantil:1`
  // (corpo no POST, ?infantil=1 no GET). Marca por perfil: perfilinfantil.h.
  if (perfil_infantil_ativo()) {
    if (get) {
      size_t n = strlen(op.rota);
      snprintf(op.rota + n, sizeof op.rota - n, "%s", strchr(op.rota, '?') ? "&infantil=1" : "?infantil=1");
    } else {
      const char *c = corpo && corpo[0] == '{' ? corpo : "{}";
      size_t n = strlen(c) + 24;
      char *novo = (char *)malloc(n);
      if (!novo) { free(op.corpo); return 0; }
      snprintf(novo, n, "{\"infantil\":1%s%s", c[1] == '}' ? "" : ",", c + 1);
      free(op.corpo);
      op.corpo = novo;
    }
  }
  SDL_LockMutex(mtx);
  if (nFila == FILA) { SDL_UnlockMutex(mtx); free(op.corpo); printf("[juntos] http: queue full\n"); return 0; }
  if (tipo == OP_CONVIDAR) {
    if (++pedidoConvite == 0) pedidoConvite++;
    op.pedido = pedidoConvite;
  }
  fila[nFila++] = op;
  if (!fioVivo) {
    SDL_Thread *t = SDL_CreateThread(fioLaco, "nv-juntos", NULL);
    if (t) { SDL_DetachThread(t); fioVivo = 1; }
    else {
      printf("[juntos] http: worker creation failed\n");
      free(fila[--nFila].corpo);
      SDL_UnlockMutex(mtx);
      return 0;
    }
  }
  SDL_CondSignal(cond);
  SDL_UnlockMutex(mtx);
  printf("[juntos] room: request queued op=%d\n", tipo);
  return 1;
}

// ---- estado do fio principal ----------------------------------------------------------
static JuntosFase fase;
static JsMotor motor;
static int temMotor, salaFalhou;
static Uint32 repetirSalaEm, agoraPasso;
static DiscordWs *ws;
static char salaId[40], codigo[12], wsBase[256], webBase[256], bilhete[1600], tituloSala[160];
static Uint32 caiuEm, proxConexao, atrasoConexao;
static int pedindoBilhete;
// anfitriao preparado
static struct {
  char imdb[24], ep[64], titulo[160], poster[512];
  int t, e, soAnf, n, enviados;   // enviados: already in the POST /v1/sala body
  char conv[JUNTOS_CONVIDADOS_MAX][96];
} prep;
// abrir o titulo (convidado / proximo episodio)
static int abrirPedido, escolhendo, foraDoPlayer;
static char abrirImdb[24], abrirTitulo[160], abrirPoster[512];
static int abrirT, abrirE;
static JsImpressao impSala;
static JsVeredito veredito;
static int fonteEscolhida = -1, salaDurConferida, fonteVista = -1, pediuTrocarFonte;
static int avisoFontes[32], nAvisoFontes;
static int fonteSolicitada, semFonte;
// convites
static Uint32 iniciouEm, proxConvites;
static int buscandoConvites;
static char vistos[16][40]; static int nVistos;
// celular
static char urlCelular[200];
static char bilheteCelular[32];
static char compAlvoCelId[64], compAlvoCelNome[64], compAlvoSalaId[40], compConfirmadoNome[64];
static unsigned compAlvoSessGen;
static int compEnvioConfirmado;
// Convites adicionados depois do POST /v1/sala so saem quando o primeiro
// retrato autoritativo do websocket confirmar esta TV como anfitria.
static int convitesAguardamRetrato;
static Uint32 urlCelularEm, ultimoPedidoQr;
static int pedidoQrPendente, pedidoQrEmVoo, jaPediuQr, tentativasQr;
enum { JUNTOS_QR_INTERVALO_MS = 3200, JUNTOS_QR_RESPOSTA_MS = 6000, JUNTOS_QR_TENTATIVAS = 2 };
static unsigned qrGen = 1u;
static int lobbyCaiu;
static int reconectouAviso;
// Trava T41 (P-22/P-23): mantida apos sair da sala ate resposta de licenca ou limpar
static int travaBloqueado, travaT, travaE, travaLicencaPedida, travaLicencaAprovada;
static char travaImdb[24], travaDonoNome[64];
static Uint32 entrouEm;   // primeiro "conectado" desta sala (para o feed)
static int juntoMandado, maxMembros;

#ifdef NV_PLAYER_DEBUG
// Sala de mentira para as capturas: nada vai para a rede. `estado` = JSE_*.
static int testeSala;
void juntos_teste_sala(int estado) {
  testeSala = 1;
  static const char *const N[4] = { "Ana", "Bruno", "Rafa", "Lia" }, *const S[4] = { "tocando", "pronto", "carregando", "procurando" };
  memset(&motor, 0, sizeof motor); temMotor = 1; fase = JF_DENTRO; foraDoPlayer = 0;
  snprintf(motor.eu, sizeof motor.eu, "nuvio:1"); snprintf(codigo, sizeof codigo, "K7M2QX");
  motor.temSala = 1; motor.sala.rel.estado = estado; motor.sala.n = 4; motor.sala.espera = 20;
  for (int i = 0; i < 4; i++) { JsMembro *m = &motor.sala.m[i]; snprintf(m->id, sizeof m->id, "nuvio:%d", i + 1); snprintf(m->nome, sizeof m->nome, "%s", N[i]); snprintf(m->st, sizeof m->st, "%s", S[i]); m->on = 1; m->anf = !i; m->altura = i == 1 ? 1080 : 0; m->pct = i == 2 ? 40 : 0; }
  if (estado == JSE_ESPERANDO) { motor.sala.nEsperando = 1; snprintf(motor.sala.esperando[0], JSP_ID, "nuvio:3"); motor.sala.m[2].on = 0; }
}
#endif
int juntos_disponivel(void) { return nv_rec_url_ativo() && recomenda_ativo() && recomenda_meu_id()[0]; }
int juntos_ativo(void) { return fase != JF_OCIOSO; }
int juntos_no_player(void) { return juntos_ativo() && !foraDoPlayer; }
JuntosFase juntos_fase(void) { return fase; }
const JsMotor *juntos_motor(void) { return temMotor ? &motor : NULL; }
const char *juntos_titulo(void) { return tituloSala; }
const char *juntos_id(void) { return salaId; }
int juntos_banner(void) {
  char chave[80];
  if (!juntos_ativo() || !salaId[0]) return 0;
  snprintf(chave, sizeof chave, "juntos:banner:%s", salaId);
  return !avisodisp_tem(chave);
}
void juntos_banner_dispensar(void) {
  char chave[80];
  if (!salaId[0]) return;
  snprintf(chave, sizeof chave, "juntos:banner:%s", salaId);
  avisodisp_por(chave);
}
int juntos_aguarda_fonte(void) {
  return juntos_no_player() && !fonteSolicitada && (fase == JF_PREPARADO || !temMotor || !motor.temSala ||
    motor.sala.rel.estado == JSE_LOBBY);
}
void juntos_fonte_escolhida(void) {
  if (!juntos_no_player()) return;
  fonteSolicitada = 1;
  semFonte = 0;
  escolhendo = 0;
  if (temMotor) {
    jsm_estado_app(&motor, "carregando", 0);
    for (int i = 0; i < motor.sala.n; i++) if (!strcmp(motor.sala.m[i].id, motor.eu)) {
      snprintf(motor.sala.m[i].st, sizeof motor.sala.m[i].st, "carregando");
      motor.sala.m[i].pct = 0;
    }
  }
}
const char *juntos_codigo(void) { return codigo; }
int juntos_precisa_auth(void) { return salaFalhou == 2; }
const char *juntos_url_celular(void) { return urlCelular; }
const char *juntos_bilhete_celular(void) { return bilheteCelular; }
unsigned juntos_qr_gen(void) { return qrGen; }
Uint32 juntos_url_celular_em(void) { return urlCelular[0] ? urlCelularEm : 0u; }
unsigned juntos_sessao_gen(void) { return gen; }
const char *juntos_alvo_celular_nome(void) {
  if (!juntos_ativo() || !compAlvoCelNome[0]) return "";
  if (compAlvoSessGen != gen) return "";
  if (compAlvoSalaId[0] && salaId[0] && strcmp(compAlvoSalaId, salaId) != 0) return "";
  return compAlvoCelNome;
}
static void limparAlvoCelular(void) {
  compAlvoCelId[0] = compAlvoCelNome[0] = compAlvoSalaId[0] = 0;
  compAlvoSessGen = 0u;
}

void juntos_invalidar_qr(void) {
  limparAlvoCelular();
  pedidoQrPendente = pedidoQrEmVoo = tentativasQr = 0;
  qrGen++;
  if (qrGen == 0u) qrGen = 1u;
  urlCelular[0] = 0;
  bilheteCelular[0] = 0;
  urlCelularEm = 0;
  if (temMotor) motor.qrGen = qrGen;
}
void juntos_confirmar_envio_celular(const char *celNome, int ok) {
  if (ok && celNome && celNome[0]) {
    compEnvioConfirmado = 1;
    snprintf(compConfirmadoNome, sizeof compConfirmadoNome, "%s", celNome);
  } else {
    compEnvioConfirmado = 0;
    compConfirmadoNome[0] = 0;
  }
}
int juntos_confirmar_envio_celular_sessao(const char *sid, unsigned sessGen,
                                          const char *celNome, int ok) {
  const char *dest = (celNome && celNome[0]) ? celNome : juntos_alvo_celular_nome();
  if (!ok || !juntos_ativo() || !salaId[0] || !sid || !sid[0]) return 0;
  if (sessGen != gen || strcmp(sid, salaId) != 0) return 0;
  if (compAlvoSalaId[0] && strcmp(compAlvoSalaId, sid) != 0) return 0;
  if (compAlvoCelNome[0] && compAlvoSessGen != gen) return 0;
  if (!dest || !dest[0]) return 0;
  juntos_confirmar_envio_celular(dest, 1);
  limparAlvoCelular();
  return 1;
}
int juntos_entregar_bilhete_celular(const char *sid, unsigned sessGen, const char *cod,
                                    const char *destFallback,
                                    int (*enviarFn)(const char *salaId, const char *codigoCel, const char *celId)) {
  char sidSnap[40], destSnap[64];
  const char *alvo;
  int ok;
  if (!enviarFn || !juntos_ativo() || !salaId[0] || !sid || !sid[0] || !cod || !cod[0]) return 0;
  if (sessGen != gen || strcmp(sid, salaId) != 0) return 0;
  snprintf(sidSnap, sizeof sidSnap, "%s", sid);
  alvo = juntos_alvo_celular_nome();
  snprintf(destSnap, sizeof destSnap, "%s",
           (alvo && alvo[0]) ? alvo : (destFallback ? destFallback : ""));
  // Um QR manual não autoriza o envio automático para outros aparelhos da TV.
  if (!compAlvoCelId[0] || compAlvoSessGen != sessGen ||
      (compAlvoSalaId[0] && strcmp(compAlvoSalaId, sidSnap))) return 0;
  ok = enviarFn(sidSnap, cod, compAlvoCelId);
  if (!ok) return 0;
  if (destSnap[0]) {
    (void)juntos_confirmar_envio_celular_sessao(sidSnap, sessGen, destSnap, 1);
  }
  return 1;
}
int juntos_celular_enviado_confirmado(char *celNomeDst, size_t cap) {
  if (celNomeDst && cap > 0u) celNomeDst[0] = 0;
  if (!f10_companion_can_show_p16(compEnvioConfirmado, compConfirmadoNome)) return 0;
  if (celNomeDst && cap > 0u) snprintf(celNomeDst, cap, "%s", compConfirmadoNome);
  return 1;
}
void juntos_limpar_envio_celular(void) {
  compEnvioConfirmado = 0;
  compConfirmadoNome[0] = 0;
}
int juntos_conexao_caiu(void) { return lobbyCaiu; }
int juntos_reconectando(void) { return fase == JF_RECONECTANDO && !lobbyCaiu; }
int juntos_reconectar_em_voo(void) {
  return juntos_ativo() && !lobbyCaiu &&
         (pedindoBilhete || fase == JF_RECONECTANDO || fase == JF_CONECTANDO);
}
int juntos_consumir_reconectado(void) {
  int r = reconectouAviso;
  reconectouAviso = 0;
  return r;
}
static int trocandoTitulo, ultimoPedidoTitulo, tituloConfirmado;
static struct {
  int pedido, seq, cancelada;
  int enviado;  // sobrevive a queda para permitir Voltar antes da reconexao
  unsigned geracao;
  Uint32 inicio;
  char sala[sizeof salaId], alvo[64], autor[JSP_ID];
} troca;

static void fecharWs(void);
static void agendarReconexao(Uint32 agora) {
  if (!caiuEm) caiuEm = agora ? agora : 1u;
  atrasoConexao = atrasoConexao
      ? (atrasoConexao * 2u > RECONECTA_MAX_MS ? RECONECTA_MAX_MS : atrasoConexao * 2u)
      : 1000u;
  proxConexao = agora + atrasoConexao;
  fase = JF_RECONECTANDO;
}
void juntos_tentar_reconectar(void) {
  if (!juntos_ativo()) return;
  /* Anti-repeticao (L-10 / P-11): bloqueia disparo duplicado enquanto ja reconecta. */
  if (!lobbyCaiu && (pedindoBilhete || ws != NULL || fase == JF_RECONECTANDO ||
                     fase == JF_CONECTANDO || fase == JF_ENTRANDO || fase == JF_DENTRO))
    return;
  fecharWs();
  gen++;
  // Nova conexao da mesma sala. Preserva apenas a identidade para cancelar.
  if (troca.enviado) troca.geracao = gen;
  juntosui_convites_limpar();
  bilhete[0] = 0;
  lobbyCaiu = 0;
  reconectouAviso = 0;
  caiuEm = agoraPasso;
  atrasoConexao = 0;
  proxConexao = agoraPasso;
  pedindoBilhete = 0;
  fase = JF_RECONECTANDO;
}
int juntos_sou_anfitriao(void) { return temMotor && jsm_sou_anfitriao(&motor); }
int juntos_pode_controlar(void) { return !temMotor || jsm_pode_controlar(&motor); }

static double agoraLocal(void) { return (double)nv_ticks64(); }

static void separarEpJ(const char *ep, char *imdb, size_t n, int *t, int *e) {
  const char *p = strchr(ep, ':');
  *t = *e = 0;
  if (!p) { snprintf(imdb, n, "%s", ep); return; }
  snprintf(imdb, n, "%.*s", (int)(p - ep), ep);
  sscanf(p + 1, "%d:%d", t, e);
}

// ---- o player de verdade, para o motor -------------------------------------------------
static double pPos(void *u, double *t) {
  Uint64 stamp;
  if (!juntos_no_player()) { *t = agoraLocal(); return 0; }
  double p = video_pos_amostra(&stamp);
  (void)u;
  *t = (double)stamp;
  return p;
}
static int pTocando(void *u) { (void)u; return juntos_no_player() && player_aberto() && video_tocando() && !player_pausado(); }
static int pPronto(void *u) { (void)u; return juntos_no_player() && player_aberto() && player_juntos_preparado() && video_duracao() > 0; }
static unsigned pBuffer(void *u) { (void)u; return !juntos_no_player() ? 0 : video_bufferando_ms(); }
static double pDur(void *u) { (void)u; return !juntos_no_player() ? 0 : video_duracao(); }
static void pPausar(void *u, int p) { (void)u; if (juntos_no_player()) player_juntos_pausar(p); }
static void pBuscar(void *u, double s) { (void)u; if (juntos_no_player()) player_juntos_buscar(s); }
static void pVel(void *u, int c) { (void)u; if (juntos_no_player()) video_taxa_sync(c * 10); }

static int enviarWs(void *u, const char *j) { (void)u; return ws ? dws_enviar(ws, j) : -1; }

static char nivelDaTv(void) {
#ifdef NV_ANDROID
  // Room rate corrections would restart ExoPlayer when switching PCM policy.
  return 'B';
#else
  // Level A requires speed support; VelMedidor verifies the actual clock.
  return video_velocidade_suportada() && !video_velocidade_bloqueada() ? 'A' : 'B';
#endif
}

static void iniciarMotor(void) {
  JsPlayer jp = { pPos, pTocando, pPronto, pBuffer, pDur, pPausar, pBuscar, pVel, NULL };
  jsm_iniciar(&motor, recomenda_meu_id(), PLAT, "", nivelDaTv(), &jp, enviarWs, NULL);
  jsm_definir_infantil(&motor, perfil_infantil_ativo());
  motor.qrGen = qrGen;
  temMotor = 1;
  if (fonteEscolhida >= 0) jsm_fonte(&motor, jsf_nome(veredito));
}

static int podeTrocarTitulo(void) {
  const JsMembro *eu = jsm_membro(&motor, motor.eu);
  const char *id = recomenda_meu_id();
  return fase == JF_DENTRO && temMotor && motor.temSala && motor.conectado &&
         ws && dws_estado(ws) == DWS_ABERTO && salaId[0] && motor.sala.ep[0] &&
         motor.sala.trocaManual && motor.sala.rel.estado != JSE_FIM &&
         eu && eu->on && id && *id && !strcmp(id, motor.eu) && jsm_pode_controlar(&motor);
}

static void falharTroca(const char *motivo) {
  if (!troca.pedido) return;
  troca.pedido = 0;
  juntosui_erro(motivo);
}

static void fecharWs(void) {
  troca.pedido = tituloConfirmado = motor.sala.trocaManual = 0;
  if (ws) {
    printf("[juntos] websocket: close code=%d\n", dws_codigo_fechamento(ws));
    dws_fechar(ws); ws = NULL;
  }
  if (temMotor) jsm_caiu(&motor);
}

// "Assistiram juntos" no feed (decisao 8): so sessao de verdade (10 min com
// alguem mais), uma vez por sala. atividade.c respeita o alcance da pessoa.
static void mandarJunto(void) {
  char imdb[24]; int t = 0, e = 0, seg;
  if (!temMotor || juntoMandado || !entrouEm || !motor.temSala || maxMembros < 2) return;
  seg = (int)((SDL_GetTicks() - entrouEm) / 1000u);
  if (seg < 600) return;
  juntoMandado = 1;
  separarEpJ(motor.sala.ep, imdb, sizeof imdb, &t, &e);
  atividade_junto(imdb, t > 0 ? "series" : "movie", motor.sala.titulo, motor.sala.poster, t, e, 0);
  printf("[juntos] assistiram juntos: evento para o feed\n");
}

static void zerar(void) {
  mandarJunto();
  entrouEm = 0; juntoMandado = 0; maxMembros = 0;
  fecharWs();
  if (juntos_no_player()) video_taxa_sync(1000);
  gen++;
  juntosui_convites_limpar();
  fase = JF_OCIOSO;
  temMotor = salaFalhou = 0;
  trocandoTitulo = troca.cancelada = troca.enviado = 0;
  repetirSalaEm = 0;
  salaId[0] = codigo[0] = bilhete[0] = tituloSala[0] = urlCelular[0] = bilheteCelular[0] = 0;
  compAlvoCelId[0] = compAlvoCelNome[0] = compAlvoSalaId[0] = compConfirmadoNome[0] = 0;
  compAlvoSessGen = 0u;
  compEnvioConfirmado = 0;
  convitesAguardamRetrato = 0;
  pedidoQrPendente = pedidoQrEmVoo = jaPediuQr = tentativasQr = 0;
  urlCelularEm = 0;
  qrGen++;
  if (qrGen == 0u) qrGen = 1u;
  caiuEm = 0;
  proxConexao = 0;
  atrasoConexao = 0;
  lobbyCaiu = 0;
  reconectouAviso = 0;
  pedindoBilhete = 0;
  fonteSolicitada = 0;
  semFonte = 0;
  foraDoPlayer = 0;
  escolhendo = 0; abrirPedido = 0; fonteEscolhida = -1; salaDurConferida = 0; fonteVista = -1;
  pediuTrocarFonte = 0; nAvisoFontes = 0;
  veredito = JSF_NENHUMA;
  memset(&prep, 0, sizeof prep);
  juntosui_sala_fechou();
}

// ---- rotas ---------------------------------------------------------------------------------
static void conectar(void) {
  char url[2048];
  printf("[juntos] websocket: endpoint=%d ticket=%d\n", !!wsBase[0], !!bilhete[0]);
  if (!wsBase[0] || !bilhete[0]) return;
  snprintf(url, sizeof url, "%s?b=%s", wsBase, bilhete);
  bilhete[0] = 0;   // uso unico
  ws = dws_abrir(url);
  printf("[juntos] websocket: handshake %s\n", ws ? "pending" : "allocation failed");
  if (fase != JF_AGUARDANDO) fase = fase == JF_DENTRO || fase == JF_RECONECTANDO ? JF_RECONECTANDO : JF_CONECTANDO;
}

static void pedirBilhete(void) {
  char corpo[96];
  if (pedindoBilhete || !salaId[0]) return;
  snprintf(corpo, sizeof corpo, "{\"id\":\"%s\"}", salaId);
  if (pedir(OP_ENTRAR, "/v1/sala/entrar", corpo, 0)) pedindoBilhete = 1;
  else agendarReconexao(agoraPasso);
}

static void lerEnderecos(const char *t) {
  js_texto(t, NULL, "ws", wsBase, sizeof wsBase);
  js_texto(t, NULL, "web", webBase, sizeof webBase);
}

static void criarSala(void) {
  // Each input byte can expand to six JSON bytes (\\u00xx), plus delimiters.
  char imp[2048], tit[sizeof prep.titulo * 6 + 8], pos[sizeof prep.poster * 6 + 8];
  char conv[sizeof prep.conv * 6 + JUNTOS_CONVIDADOS_MAX * 3 + 8];
  char corpo[sizeof imp + sizeof tit + sizeof pos + sizeof conv + 256];
  int i, k = 0;
  const Stream *s = stream_item(stream_atual());
  JsImpressao ii;
  // Saved links and saved parts can play without an item in the current list.
  // Duration is still useful; unknown release metadata must not block a room.
  Stream desconhecida = {0};
  if (!s) { desconhecida.fileIdx = -1; s = &desconhecida; }
  jsf_impressao(s, video_duracao(), &ii);
  impSala = ii;
  if (jsp_impressao(imp, sizeof imp, &ii) < 0) {
    juntosui_erro("json invalido");
    return;
  }
  conv[0] = 0;
  for (i = 0; i < prep.n; i++) {
    char e[sizeof prep.conv[0] * 6 + 8];
    k += snprintf(conv + k, sizeof conv - (size_t)k, "%s\"%s\"", i ? "," : "", jsp_esc(e, sizeof e, prep.conv[i]));
    if (k < 0 || (size_t)k >= sizeof conv) {
      juntosui_erro("json invalido");
      return;
    }
  }
  jsp_esc(tit, sizeof tit, prep.titulo);
  jsp_esc(pos, sizeof pos, prep.poster);
  double p = video_pos();
  int len = snprintf(corpo, sizeof corpo,
           "{\"ep\":\"%s\",\"titulo\":\"%s\",\"poster\":\"%s\",\"imp\":%s,\"controle\":\"%s\",\"pos\":%.1f,\"convidados\":[%s]}",
           prep.ep, tit, pos, imp, prep.soAnf ? "anfitriao" : "todos",
           isfinite(p) ? fmax(0, fmin(86400, p)) : 0, conv);
  if (len < 0 || (size_t)len >= sizeof corpo) {
    juntosui_erro("json invalido");
    return;
  }
  snprintf(tituloSala, sizeof tituloSala, "%s", prep.titulo);
  fase = JF_CRIANDO;
  prep.enviados = prep.n;
  if (!pedir(OP_CRIAR, "/v1/sala", corpo, 0)) {
    prep.enviados = 0;
    fase = JF_PREPARADO;
    salaFalhou = 1;
    repetirSalaEm = agoraPasso + 10000u;
    juntosui_erro("rede");
    return;
  }
  printf("[juntos] criando sala (%d convidado(s), fonte %s)\n", prep.n, ii.rotulo);
}

static int identidadeTitulo(const char *imdb, int *temporada, int *episodio, char base[24], char alvo[64]) {
  int t = *temporada, e = *episodio;
  // Validate before copying: never turn a truncated or foreign ID into an IMDb ID.
  const char *id = imdb ? imdb : "";
  size_t digits = !strncmp(id, "tt", 2) ? strspn(id + 2, "0123456789") : 0;
  const char *suffix = digits ? id + 2 + digits : id;
  int st = 0, se = 0;
  if (*suffix == ':') {
    size_t nt = strspn(suffix + 1, "0123456789");
    const char *next = suffix + 1 + nt;
    size_t ne = *next == ':' ? strspn(next + 1, "0123456789") : 0;
    if (!nt || nt > 4 || !ne || ne > 5 || next[1 + ne]) digits = 0;
    else sscanf(suffix + 1, "%d:%d", &st, &se);
  } else if (*suffix) digits = 0;
  if (!digits || digits > 10 || t < 0 || t > 9999 || e < 0 || e > 99999 || (t > 0 && !e)) return 0;
  if (!t && !e && *suffix) { t = st; e = se; }
  snprintf(base, 24, "%.*s", (int)(digits + 2), id);
  if (e > 0 || *suffix) snprintf(alvo, 64, "%s:%d:%d", base, t, e);
  else snprintf(alvo, 64, "%s", base);
  *temporada = t;
  *episodio = e;
  return 1;
}

void juntos_preparar(const char *imdb, int t, int e, const char *titulo, const char *poster,
                     const char *const *conv, int n, int soAnf) {
  int i;
  if (!juntos_disponivel() || juntos_ativo()) return;
  memset(&prep, 0, sizeof prep);
  if (!identidadeTitulo(imdb, &t, &e, prep.imdb, prep.ep)) {
    juntosui_erro("ep invalido");
    return;
  }
  snprintf(prep.titulo, sizeof prep.titulo, "%s", titulo ? titulo : "");
  snprintf(prep.poster, sizeof prep.poster, "%s", poster ? poster : "");
  prep.t = t; prep.e = e; prep.soAnf = soAnf;
  for (i = 0; i < n && i < JUNTOS_CONVIDADOS_MAX; i++) snprintf(prep.conv[prep.n++], sizeof prep.conv[0], "%s", conv[i]);
  fonteSolicitada = 0;
  semFonte = 0;
  fase = JF_PREPARADO;
  snprintf(abrirImdb, sizeof abrirImdb, "%s", prep.imdb);
  snprintf(abrirTitulo, sizeof abrirTitulo, "%s", prep.titulo);
  snprintf(abrirPoster, sizeof abrirPoster, "%s", prep.poster);
  abrirT = t; abrirE = e; abrirPedido = 1;
  snprintf(tituloSala, sizeof tituloSala, "%s", prep.titulo);
  iniciarMotor();
  snprintf(motor.sala.ep, sizeof motor.sala.ep, "%s", prep.ep);
  snprintf(motor.sala.titulo, sizeof motor.sala.titulo, "%s", prep.titulo);
  snprintf(motor.sala.poster, sizeof motor.sala.poster, "%s", prep.poster);
  motor.sala.n = 1;
  snprintf(motor.sala.m[0].id, sizeof motor.sala.m[0].id, "%s", motor.eu);
  snprintf(motor.sala.m[0].nome, sizeof motor.sala.m[0].nome, "%s", recomenda_vinculo_nome());
  snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "carregando");
  motor.sala.m[0].anf = motor.sala.m[0].on = 1;
  printf("[juntos] lobby open: preparing paused source\n");
}

int juntos_convidar(const char *const *conv, int n) {
  char e[sizeof prep.conv[0] * 6 + 8];
  char corpo[sizeof salaId + JUNTOS_CONVIDADOS_MAX * (sizeof e + 3) + 64];
  int i, k;
  if (!conv || n <= 0 || n > JUNTOS_CONVIDADOS_MAX) return 0;
  for (i = 0; i < n; i++)
    if (!conv[i] || !conv[i][0] || strlen(conv[i]) >= sizeof prep.conv[0]) return 0;
  // No server room yet (preparing, POST /v1/sala in flight, or websocket
  // snapshot still pending): queue locally. The server rightly treats the
  // Durable Object as authoritative, so sending before that first snapshot can
  // be rejected as a room without a host.
  if ((!salaId[0] && (fase == JF_PREPARADO || fase == JF_CRIANDO)) || convitesAguardamRetrato) {
    int total = prep.n;
    for (i = 0; i < n; i++) {
      int j = salaId[0] ? prep.enviados : 0;
      while (j < total && strcmp(prep.conv[j], conv[i])) j++;
      if (j < total) continue;
      if (total == JUNTOS_CONVIDADOS_MAX) { juntosui_erro("convite"); return 0; }
      snprintf(prep.conv[total++], sizeof prep.conv[0], "%s", conv[i]);
    }
    prep.n = total;
    printf("[juntos] lobby: %d invite(s) queued until host confirmation\n", n);
    return 1;
  }
  if (!salaId[0] || !juntos_sou_anfitriao()) { juntosui_erro("convite"); return 0; }
  printf("[juntos] lobby: inviting %d friend(s)\n", n);
  k = snprintf(corpo, sizeof corpo, "{\"id\":\"%s\",\"convidados\":[", salaId);
  for (i = 0; i < n; i++)
    k += snprintf(corpo + k, sizeof corpo - (size_t)k, "%s\"%s\"", i ? "," : "", jsp_esc(e, sizeof e, conv[i]));
  snprintf(corpo + k, sizeof corpo - (size_t)k, "]}");
  if (!pedir(OP_CONVIDAR, "/v1/sala/convidar", corpo, 0)) {
    juntosui_erro("convite");
    return 0;
  }
  LoteConvites *lote = &convites[pedidoConvite % LOTES_CONVITES];
  lote->pedido = pedidoConvite;
  lote->geracao = gen;
  snprintf(lote->sala, sizeof lote->sala, "%s", salaId);
  lote->n = n;
  for (i = 0; i < n; i++) {
    // Uma nova tentativa substitui apenas este amigo nos pedidos em voo.
    for (int j = 0; j < LOTES_CONVITES; j++) {
      LoteConvites *ant = &convites[j];
      if (ant == lote || !ant->pedido || ant->geracao != gen || strcmp(ant->sala, salaId)) continue;
      for (int k = 0; k < ant->n; k++)
        if (!strcmp(ant->ids[k], conv[i])) ant->ids[k][0] = 0;
    }
    snprintf(lote->ids[i], sizeof lote->ids[i], "%s", conv[i]);
  }
  return 1;
}

static void despacharConvitesConfirmados(void) {
  const char *mais[JUNTOS_CONVIDADOS_MAX];
  int n;
  if (!convitesAguardamRetrato || !motor.temSala || !jsm_sou_anfitriao(&motor)) return;
  convitesAguardamRetrato = 0;
  n = prep.n - prep.enviados;
  if (n <= 0) return;
  if (n > JUNTOS_CONVIDADOS_MAX) n = JUNTOS_CONVIDADOS_MAX;
  for (int i = 0; i < n; i++) mais[i] = prep.conv[prep.enviados + i];
  if (!juntos_convidar(mais, n)) {
    for (int i = 0; i < n; i++) juntosui_convite_falhou(mais[i]);
    return;
  }
  prep.enviados += n;
  printf("[juntos] lobby: host snapshot confirmed; %d queued invite(s) sent\n", n);
}

void juntos_entrar_id(const char *id) {
  char corpo[96];
  if (!juntos_disponivel() || !id || strlen(id) != 32) return;
  if (juntos_ativo()) juntos_sair();
  snprintf(salaId, sizeof salaId, "%s", id);
  snprintf(corpo, sizeof corpo, "{\"id\":\"%s\"}", id);
  fase = JF_ENTRANDO;
  pedindoBilhete = 1;
  pedir(OP_ENTRAR, "/v1/sala/entrar", corpo, 0);
}

void juntos_entrar_codigo(const char *cod) {
  char corpo[64], e[32];
  if (!juntos_disponivel() || !cod) return;
  if (juntos_ativo()) juntos_sair();
  snprintf(corpo, sizeof corpo, "{\"codigo\":\"%s\"}", jsp_esc(e, sizeof e, cod));
  fase = JF_ENTRANDO;
  pedindoBilhete = 1;
  pedir(OP_ENTRAR, "/v1/sala/entrar", corpo, 0);
}

void juntos_sair(void) {
  char corpo[96];
  if (!juntos_ativo()) return;
  if (temMotor && ws && dws_estado(ws) == DWS_ABERTO) jsm_sair(&motor);
  // O anfitriao que sai leva a sala junto no D1 (melhor esforco; a expiracao cobre).
  if (salaId[0] && temMotor && jsm_sou_anfitriao(&motor) && motor.sala.n <= 1) {
    snprintf(corpo, sizeof corpo, "{\"id\":\"%s\"}", salaId);
    pedir(OP_FIM, "/v1/sala/fim", corpo, 0);
  }
  printf("[juntos] saiu da sala\n");
  zerar();
}

int juntos_precarregando(void) {
  return juntos_no_player() && (!temMotor || !motor.temSala ||
    motor.sala.rel.estado == JSE_LOBBY ||
    (motor.playArmado && motor.sala.rel.estado == JSE_TOCANDO &&
     agoraLocal() < jsr_local(&motor.rel, motor.sala.rel.t0)));
}

int juntos_comecar(void) {
  if (!juntos_no_player() || !temMotor || !jsm_sou_anfitriao(&motor) ||
      motor.sala.rel.estado != JSE_LOBBY) return -1;
  if (!pPronto(NULL)) {
    printf("[juntos] start: waiting for paused source readiness\n");
    return -1;
  }
  if (salaFalhou || !motor.temSala || !motor.conectado) {
    printf("[juntos] start: room unavailable, starting alone\n");
    if (!salaFalhou) juntosui_erro("rede");
    juntos_sair(); // invalidates in-flight room replies before releasing playback
    player_juntos_pausar(0);
    return 1;
  }
  printf("[juntos] start: source ready, sending cinema countdown\n");
  return jsm_cmd(&motor, "comecar", -1, NULL, agoraLocal());
}
int juntos_encerrar(void) {
  char corpo[96];
  if (!temMotor || !jsm_sou_anfitriao(&motor)) return 0;
  jsm_cmd(&motor, "encerrar", -1, NULL, agoraLocal());
  snprintf(corpo, sizeof corpo, "{\"id\":\"%s\"}", salaId);
  pedir(OP_FIM, "/v1/sala/fim", corpo, 0);
  return 1;
}
int juntos_controle_anfitriao(int so) { return temMotor ? jsm_controle(&motor, so) : -1; }

int juntos_definir_espera(int seg) {
  if (seg != 10 && seg != 20 && seg != 60) return -1;
  if (!temMotor || !motor.temSala || !motor.conectado || !jsm_sou_anfitriao(&motor)) return 0;
  // A espera exibida vem do retrato da sala, inclusive depois de uma recusa.
  return jsm_espera(&motor, seg);
}

int juntos_pedir_pausa(void) { return temMotor ? jsm_pedir_pausa(&motor) : -1; }

// O Worker aceita um pedido por TV a cada 3 s. Trocar de Companion para QR
// dentro da janela deve enfileirar o último pedido, mesmo durante a abertura.
static void despacharPedidoQr(Uint32 agora) {
  if (!temMotor || !motor.conectado || !motor.temSala || !salaId[0]) return;
  if (pedidoQrEmVoo && (Uint32)(agora - ultimoPedidoQr) >= JUNTOS_QR_RESPOSTA_MS) {
    pedidoQrEmVoo = 0;
    pedidoQrPendente = 1;
  }
  if (!pedidoQrPendente ||
      (jaPediuQr && (Uint32)(agora - ultimoPedidoQr) < JUNTOS_QR_INTERVALO_MS)) return;
  if (tentativasQr >= JUNTOS_QR_TENTATIVAS) {
    juntos_invalidar_qr();
    juntosui_erro("qr");
    return;
  }
  tentativasQr++;
  ultimoPedidoQr = agora;
  jaPediuQr = 1;
  // Perfil infantil: chat livre desligado (o responsavel liga em outro lugar).
  pedidoQrEmVoo = jsm_pedir_celular(&motor, perfil_infantil_ativo() ? 0 : 1) > 0;
  pedidoQrPendente = !pedidoQrEmVoo;
  qrGen = motor.qrGen;
}

void juntos_pedir_celular(void) {
  juntos_invalidar_qr();
  juntos_limpar_envio_celular();
  if (!juntos_ativo()) return;
  pedidoQrPendente = 1;
  despacharPedidoQr(agoraPasso);
}

int juntos_pedir_celular_para(const char *celId, const char *celNome) {
  if (!juntos_ativo() || !celId || !celId[0] || perfil_infantil_ativo()) return 0;
  juntos_pedir_celular();
  snprintf(compAlvoCelId, sizeof compAlvoCelId, "%s", celId);
  snprintf(compAlvoCelNome, sizeof compAlvoCelNome, "%s", celNome && *celNome ? celNome : i18n("Celular"));
  snprintf(compAlvoSalaId, sizeof compAlvoSalaId, "%s", salaId);
  compAlvoSessGen = gen;
  return 1;
}

int juntos_remover_membro(const char *quem) {
  return temMotor ? jsm_moderar(&motor, JSP_MOD_REMOVER, quem) : -1;
}

int juntos_passar_controle(const char *quem) {
  return temMotor ? jsm_moderar(&motor, JSP_MOD_ANFITRIAO, quem) : -1;
}

int juntos_sucessor_confirmado(char *nomeDst, size_t nomeCap) {
  return temMotor ? jsm_sucessor_confirmado(&motor, nomeDst, nomeCap) : 0;
}

int juntos_n05_estado(uint64_t agoraMs, uint64_t *restanteSeg, char *quemId, size_t idCap,
                      char *nome, size_t nomeCap) {
  return temMotor ? jsm_n05_ativo(&motor, agoraMs, restanteSeg, quemId, idCap, nome, nomeCap) : 0;
}

int juntos_n02_estado(uint64_t agoraMs, uint64_t *restanteSeg, char *antigoHost, size_t hostCap,
                      int *paraMim) {
  return temMotor ? jsm_n02_ativo(&motor, agoraMs, restanteSeg, antigoHost, hostCap, paraMim) : 0;
}

int juntos_n02_posse_confirmada(void) {
  return temMotor ? jsm_n02_posse_confirmada(&motor) : 0;
}

int juntos_comecar_sem_esperar(void) {
  if (!juntos_no_player() || !temMotor || !motor.temSala) return -1;
  if (motor.sala.rel.estado != JSE_ESPERANDO) return 0;
  return jsm_cmd(&motor, "play", -1, NULL, agoraLocal());
}

int juntos_perfil_infantil(void) {
  return perfil_infantil_ativo() || (temMotor && jsm_sou_infantil(&motor));
}

void juntos_sair_por_trava(const char *imdb, int t, int e, const char *donoNome) {
  char im[24], dn[64];
  snprintf(im, sizeof im, "%s", imdb ? imdb : "");
  snprintf(dn, sizeof dn, "%s", donoNome ? donoNome : "");
  if (juntos_ativo()) juntos_sair();
  travaBloqueado = 1;
  travaT = t;
  travaE = e;
  travaLicencaPedida = 0;
  travaLicencaAprovada = 0;
  snprintf(travaImdb, sizeof travaImdb, "%s", im);
  snprintf(travaDonoNome, sizeof travaDonoNome, "%s", dn);
}

int juntos_trava_bloqueado(char *imdb, size_t ni, int *t, int *e, char *donoNome, size_t nd) {
  if (imdb && ni > 0u) imdb[0] = 0;
  if (t) *t = 0;
  if (e) *e = 0;
  if (donoNome && nd > 0u) donoNome[0] = 0;
  if (!travaBloqueado) return 0;
  if (imdb && ni > 0u) snprintf(imdb, ni, "%s", travaImdb);
  if (t) *t = travaT;
  if (e) *e = travaE;
  if (donoNome && nd > 0u) snprintf(donoNome, nd, "%s", travaDonoNome);
  return 1;
}

void juntos_trava_pedir_licenca(void) {
  if (!travaBloqueado) return;
  travaLicencaPedida = 1;
  travaLicencaAprovada = 0;
}

void juntos_trava_resposta_licenca(int aprovada) {
  if (!travaBloqueado) return;
  travaLicencaAprovada = aprovada ? 1 : 0;
  if (travaLicencaAprovada) travaBloqueado = 0;
}

int juntos_trava_pode_reproduzir(void) {
  if (!travaBloqueado) return 1;
  return f10_trava_license_allows_play(travaLicencaPedida, travaLicencaAprovada);
}

void juntos_trava_limpar(void) {
  travaBloqueado = travaT = travaE = travaLicencaPedida = travaLicencaAprovada = 0;
  travaImdb[0] = travaDonoNome[0] = 0;
}

void juntos_perfil_trocado(void) {
  // A pessoa e o perfil: trocar de perfil e sair da sala (plano 9).
  juntos_trava_limpar();
  if (juntos_ativo()) juntos_sair();
  else juntosui_sala_fechou();
  gen++;
  nVistos = 0;
  proxConvites = 0;
}

// ---- convites ---------------------------------------------------------------------------
static int visto(const char *id) {
  int i;
  for (i = 0; i < nVistos; i++) if (!strcmp(vistos[i], id)) return 1;
  if (nVistos == 16) { memmove(vistos[0], vistos[1], sizeof vistos[0] * 15); nVistos--; }
  snprintf(vistos[nVistos++], sizeof vistos[0], "%s", id);
  return 0;
}

static void lerConvites(const char *t) {
  const char *a = js_array(t, NULL, "convites");
  while (a && *a == '{') {
    const char *f = js_fim(a), *de;
    JuntosConvite c;
    memset(&c, 0, sizeof c);
    js_texto_raiz_em(a, f, "id", c.id, sizeof c.id);
    js_texto_raiz_em(a, f, "ep", c.ep, sizeof c.ep);
    js_texto_raiz_em(a, f, "titulo", c.titulo, sizeof c.titulo);
    js_texto_raiz_em(a, f, "poster", c.poster, sizeof c.poster);
    jsp_ler_impressao(a, f, &c.imp);
    de = strstr(a, "\"de\":{");
    if (de && de < f) {
      const char *df = js_fim(de + 5);
      js_texto(de, df, "id", c.deId, sizeof c.deId);
      js_texto(de, df, "nome", c.deNome, sizeof c.deNome);
      js_texto(de, df, "av", c.deAv, sizeof c.deAv);
    }
    if (c.id[0] && !visto(c.id)) juntosui_convite(&c);
    a = js_prox(f);
  }
}

void juntos_recusar(const char *id) {
  char corpo[96];
  snprintf(corpo, sizeof corpo, "{\"id\":\"%s\"}", id);
  pedir(OP_RECUSAR, "/v1/sala/recusar", corpo, 0);
}

void juntos_silenciar(const char *de) {
  char corpo[256], e[200];
  snprintf(corpo, sizeof corpo, "{\"de\":\"%s\"}", jsp_esc(e, sizeof e, de));
  pedir(OP_SILENCIAR, "/v1/sala/silenciar", corpo, 0);
}

// ---- respostas do fio ----------------------------------------------------------------------

static void pedirAbrir(const char *ep, const char *titulo, const char *poster) {
  if (!juntos_no_player()) return;
  separarEpJ(ep, abrirImdb, sizeof abrirImdb, &abrirT, &abrirE);
  snprintf(abrirTitulo, sizeof abrirTitulo, "%s", titulo ? titulo : "");
  snprintf(abrirPoster, sizeof abrirPoster, "%s", poster ? poster : "");
  abrirPedido = 1;
  fonteSolicitada = 0;
  semFonte = 0;
  escolhendo = 1;
  veredito = JSF_NENHUMA;
  fonteEscolhida = fonteVista = -1;
  pediuTrocarFonte = 0; nAvisoFontes = 0;
  salaDurConferida = 0;
}

static const char *fimCadeiaJson(const char *p) {
  if (!p || *p != '"') return p;
  for (p++; *p; p++) {
    if (*p == '\\' && p[1]) p++;
    else if (*p == '"') return p + 1;
  }
  return p;
}

static void concluirConvites(const char *txt, const char ids[][JSP_ID], int n) {
  int falhou = 0;
  for (int i = 0; i < n; i++) {
    if (!ids[i][0]) continue;
    const char *p = txt ? js_array(txt, NULL, "convidados") : NULL;
    int aceito = 0;
    while (p && *p == '"') {
      char id[JSP_ID + 1] = "";
      js_cadeia(p, id, sizeof id);
      if (!strcmp(id, ids[i])) { aceito = 1; break; }
      p = js_prox(fimCadeiaJson(p));
    }
    if (aceito) juntosui_convite_confirmado(ids[i]);
    else {
      juntosui_convite_falhou(ids[i]);
      falhou = 1;
    }
  }
  if (falhou) juntosui_erro("convite");
}

static void resposta(Resp *r) {
  int ok = r->txt && r->status >= 200 && r->status < 300;
  switch (r->tipo) {
    case OP_CRIAR:
      if (!ok) {
        char erro[64] = "";
        if (r->txt) js_texto(r->txt, NULL, "erro", erro, sizeof erro);
        // Only server-defined reasons: never echo arbitrary response text or credentials.
        const char *motivo = NULL;
        const char *seguros[] = {"ep invalido", "json invalido", "limite", "infantil",
          "juntos indisponivel", "tente de novo"};
        for (size_t i = 0; i < sizeof seguros / sizeof *seguros; i++)
          if (!strcmp(erro, seguros[i])) motivo = seguros[i];
        printf("[juntos] criar sala falhou (%d%s%s)\n", r->status, motivo ? ": " : "", motivo ? motivo : "");
        salaFalhou = r->status == -1 || r->status == 401 || r->status == 403 ? 2 : 1;
        juntosui_erro(motivo ? motivo : salaFalhou == 2 ? "auth" : r->status == 429 ? "limite" : "rede");
        repetirSalaEm = agoraPasso + 10000u; // Retain solo Start while auth/network recovers.
        fase = JF_PREPARADO;
        break;
      }
      js_texto(r->txt, NULL, "id", salaId, sizeof salaId);
      salaFalhou = 0;
      js_texto(r->txt, NULL, "codigo", codigo, sizeof codigo);
      js_texto(r->txt, NULL, "bilhete", bilhete, sizeof bilhete);
      lerEnderecos(r->txt);
      // A marcacao na folha so passa a significar "convidado" depois da
      // resposta do servidor; a criacao devolve os amigos realmente aceitos.
      concluirConvites(r->txt, prep.conv, prep.enviados);
      // Additional invites stay queued until the first authoritative websocket
      // snapshot confirms this TV as host in the Durable Object.
      convitesAguardamRetrato = 1;
      // Keep the prepared host until the first WebSocket room snapshot.
      jsm_fonte(&motor, "mesma");
      jsm_estado_app(&motor, "carregando", 0);
      conectar();
      juntosui_sala_abriu();
      printf("[juntos] room: created, invite code ready\n");
      break;
    case OP_ENTRAR: {
      pedindoBilhete = 0;
      if (!ok) {
        printf("[juntos] entrar falhou (%d)\n", r->status);
        if (fase == JF_ENTRANDO) {
          juntosui_erro(r->status == -1 || r->status == 401 ? "auth" : r->status == 404 ? "sem_sala" : r->status == 403 ? "recusado" : r->status == 429 ? "limite" : "rede");
          zerar();
        } else if (fase == JF_RECONECTANDO || fase == JF_CONECTANDO) {
          if (r->status == 404 || r->status == 403) {
            juntosui_erro(r->status == 404 ? "sem_sala" : "recusado");
            zerar();
          } else {
            agendarReconexao(agoraPasso);
          }
        }
        break;
      }
      js_texto(r->txt, NULL, "bilhete", bilhete, sizeof bilhete);
      lerEnderecos(r->txt);
      if (fase == JF_ENTRANDO) {
        const char *res = strstr(r->txt, "\"resumo\":{");
        char ep[64] = "", tit[160] = "", pos[512] = "";
        js_texto(r->txt, NULL, "id", salaId, sizeof salaId);
        if (res) {
          const char *rf = js_fim(res + 9);
          js_texto_raiz_em(res + 9, rf, "ep", ep, sizeof ep);
          js_texto_raiz_em(res + 9, rf, "titulo", tit, sizeof tit);
          js_texto_raiz_em(res + 9, rf, "poster", pos, sizeof pos);
          jsp_ler_impressao(res + 9, rf, &impSala);
        }
        snprintf(tituloSala, sizeof tituloSala, "%s", tit);
        iniciarMotor();
        // The REST summary is usable before the first websocket snapshot.
        snprintf(motor.sala.ep, sizeof motor.sala.ep, "%s", ep);
        snprintf(motor.sala.titulo, sizeof motor.sala.titulo, "%s", tit);
        snprintf(motor.sala.poster, sizeof motor.sala.poster, "%s", pos);
        jsm_estado_app(&motor, "procurando", 0);
        if (js_int(r->txt, NULL, "pend", 0)) fase = JF_AGUARDANDO;
        else if (ep[0]) pedirAbrir(ep, tit, pos);
        juntosui_sala_abriu();
      }
      conectar();
      break;
    }
    case OP_CONVIDAR: {
      LoteConvites *lote = &convites[r->pedido % LOTES_CONVITES];
      if (!r->pedido || r->pedido != lote->pedido || r->gen != gen ||
          lote->geracao != gen || strcmp(lote->sala, salaId)) break;
      lote->pedido = 0;
      concluirConvites(ok ? r->txt : NULL, lote->ids, lote->n);
      break;
    }
    case OP_CONVITES:
      buscandoConvites = 0;
      if (ok && !juntos_ativo()) lerConvites(r->txt);
      break;
    default: break;
  }
}

// ---- eventos do motor -----------------------------------------------------------------
static void eventos(void) {
  JsEvento e;
  while (jsm_evento(&motor, &e)) {
    switch (e.tipo) {
      case JSV_RECUSADO:
        if (e.n && e.n == troca.enviado) {
          troca.cancelada = troca.enviado = 0;
          falharTroca("recusado");
        }
        break;
      case JSV_EPISODIO: {
        if (strcmp(e.txt, motor.sala.ep)) continue; // outro retrato ja substituiu este
        // O mesmo titulo pode ter sido escolhido novamente no mesmo ciclo.
        if (motor.sala.seqTroca > e.seqTroca && e.seqTroca > 0) continue;
        tituloConfirmado = 0;
        // O pedido e local a cada autor. O retrato de reconexao pode omiti-lo
        // para descartar uma navegacao cancelada, nunca para confirmar sucesso.
        int mesmaTroca = troca.geracao == gen && !strcmp(troca.sala, salaId) &&
            !strcmp(troca.autor, motor.eu) && !strcmp(troca.autor, e.quem) &&
            !strcmp(troca.alvo, e.txt) && (long long)e.seqTroca == (long long)troca.seq + 1;
        int cancelada = troca.cancelada && mesmaTroca && (!e.idTroca || e.idTroca == troca.enviado);
        troca.cancelada = troca.enviado = 0;
        if (cancelada) continue;
        if ((e.n || troca.pedido) && !strcmp(e.quem, motor.eu)) {
          if (!troca.pedido || e.n != troca.pedido || !mesmaTroca || !podeTrocarTitulo()) {
            falharTroca("recusado");
            continue;
          }
          tituloConfirmado = troca.pedido;
          troca.pedido = trocandoTitulo = foraDoPlayer = 0;
        } else {
          falharTroca("recusado");
          trocandoTitulo = 0;
        }
        snprintf(tituloSala, sizeof tituloSala, "%s", motor.sala.titulo);
        impSala = motor.sala.imp;
        // Back retains room updates, but only explicit Rejoin may reopen playback.
        if (!juntos_no_player()) break;
        juntosui_sala_abriu();
        // A different movie can also have episode 0/0: compare room identity,
        // already checked by the motor, rather than just season/episode.
        pedirAbrir(e.txt, tituloSala, motor.sala.poster);
        break;
      }
      case JSV_ACEITO:
        // O anfitriao aceitou: o socket pendente foi fechado de proposito;
        // um bilhete novo entra direto.
        fase = JF_ENTRANDO;
        fecharWs();
        pedirBilhete();
        break;
      case JSV_CELULAR:
        if (e.n != 0 && (unsigned)e.n != qrGen) break; /* descarta resposta de geracao QR anterior */
        if (!pedidoQrEmVoo || pedidoQrPendente) break;
        pedidoQrEmVoo = 0;
        if (webBase[0] && salaId[0]) {
          Uint32 ts = agoraPasso ? agoraPasso : SDL_GetTicks();
          snprintf(bilheteCelular, sizeof bilheteCelular, "%s", e.k);
          snprintf(urlCelular, sizeof urlCelular, "%s%s%s", webBase, salaId, e.k);
          urlCelularEm = ts ? ts : 1u;
        }
        break;
      case JSV_FIM:
        juntosui_evento(&e);
        zerar();
        return;
      case JSV_ERRO:
        if (!strcmp(e.k, "fim") || !strcmp(e.k, "cheia") || !strcmp(e.k, "sala_fechada")) {
          juntosui_erro(e.k);
          zerar();
          return;
        }
        break;
      default: break;
    }
    juntosui_evento(&e);
  }
}

static void websocket(Uint32 agora) {
  char *m;
  agoraPasso = agora;
  if (!ws) {
    if (lobbyCaiu) return;
    if ((fase == JF_RECONECTANDO || fase == JF_CONECTANDO) && !pedindoBilhete && (int)(agora - proxConexao) >= 0) {
      if (!caiuEm) caiuEm = agora ? agora : 1u;
      if ((Uint32)(agora - caiuEm) > RECONECTA_TETO) {
        if (temMotor && (!motor.temSala || motor.sala.rel.estado == JSE_LOBBY || juntos_no_player())) {
          lobbyCaiu = 1;
          printf("[juntos] %s sem conexao ha 60 s: congelado (%s)\n",
                 (!motor.temSala || motor.sala.rel.estado == JSE_LOBBY) ? "lobby" : "player",
                 (!motor.temSala || motor.sala.rel.estado == JSE_LOBBY) ? "T28b" : "P-10/P-11");
          return;
        }
        printf("[juntos] fora da sala ha mais de 60 s: saindo\n");
        juntosui_erro("caiu");
        zerar();
        return;
      }
      if (bilhete[0]) conectar(); else pedirBilhete();
    }
    return;
  }
  if (dws_estado(ws) == DWS_ABERTO) lobbyCaiu = 0;
  if (dws_estado(ws) == DWS_ABERTO && !motor.conectado) {
    int estavaRecon = (fase == JF_RECONECTANDO);
    jsm_conectou(&motor, agoraLocal());
    if (fase != JF_AGUARDANDO) fase = JF_DENTRO;
    if (estavaRecon) reconectouAviso = 1;
    if (!entrouEm) entrouEm = agora ? agora : 1;
    caiuEm = 0;
    atrasoConexao = 0;
    printf("[juntos] websocket: open\n");
  }
  if (troca.pedido && agora - troca.inicio >= 10000u) falharTroca("rede");
  while ((m = dws_receber(ws))) {
    jsm_receber(&motor, m, agoraLocal());
    if (troca.pedido && (!podeTrocarTitulo() ||
        (motor.sala.seq != troca.seq && strcmp(motor.sala.ep, troca.alvo))))
      falharTroca("recusado");
    free(m);
  }
  despacharConvitesConfirmados();
  despacharPedidoQr(agora);
  if (dws_estado(ws) == DWS_CAIU) {
    int cod = dws_codigo_fechamento(ws);
    fecharWs();
    if (cod == 4100) return;   // aceito: JSV_ACEITO ja pediu bilhete novo
    if (cod == 4403 || cod == 4409 || cod == 4410 || cod == 4404) {
      juntosui_erro(cod == 4409 ? "cheia" : cod == 4410 ? "fim" : cod == 4404 ? "sem_sala" : "recusado");
      zerar();
      return;
    }
    // Reconexao exponencial (1, 2, 4... 30 s). O video segue pelo relogio
    // conhecido enquanto isso (plano 6.7).
    agendarReconexao(agora);
    printf("[juntos] caiu (codigo %d); de novo em %u ms\n", cod, atrasoConexao);
  }
}

void juntos_passo(Uint32 agora) {
#ifdef NV_PLAYER_DEBUG
  if (testeSala) return;
#endif
  if (!nv_rec_url_ativo()) return;
  agoraPasso = agora;
  if (!iniciouEm) iniciouEm = agora ? agora : 1;
  if (mtx) {
    Resp lote[FILA];
    int n, i;
    SDL_LockMutex(mtx);
    n = nCaixa;
    memcpy(lote, caixa, sizeof lote[0] * (size_t)n);
    nCaixa = 0;
    SDL_UnlockMutex(mtx);
    for (i = 0; i < n; i++) {
      if (lote[i].gen == gen) resposta(&lote[i]);
      else if (lote[i].tipo == OP_CONVITES) buscandoConvites = 0;
      free(lote[i].txt);
    }
  }
  if (fase == JF_PREPARADO) {
    static Uint32 ultimoPreparo;
    if (agora - ultimoPreparo >= 5000u) {
      ultimoPreparo = agora;
      printf("[juntos] source: waiting open=%d player=%d source=%d ready=%d duration=%d error=%d\n",
             abrirPedido, player_aberto(), player_tem_video(), player_juntos_preparado(),
             video_duracao() > 0, video_falhou());
    }
  }
  // Retry through the worker: Nuvio refresh can block; Trakt refresh is
  // applied by traktauth_passo on the main loop, as for the social worker.
  // Host creates the room once the paused preparation has a duration.
  if (fase == JF_PREPARADO && (!salaFalhou || (int)(agora - repetirSalaEm) >= 0) &&
      !abrirPedido && pPronto(NULL))
    criarSala();
  // Convites: so fora de sala, depois de o app assentar.
  if (!juntos_ativo() && juntos_disponivel() && !buscandoConvites && agora - iniciouEm > CONVITES_ESPERA &&
      (int)(agora - proxConvites) >= 0) {
    buscandoConvites = 1;
    proxConvites = agora + (player_aberto() ? CONVITES_PLR_MS : CONVITES_MS);
    if (!pedir(OP_CONVITES, "/v1/sala/convites", NULL, 1)) buscandoConvites = 0;
  }
  if (!temMotor) return;
  websocket(agora);
  if (!temMotor) return;
  if (!juntos_no_player()) {
    jsm_estado_app(&motor, "procurando", 0);
    motor.altura = 0;
    jsm_passo(&motor, agoraLocal());
    if (motor.sala.n > maxMembros) maxMembros = motor.sala.n;
    eventos();
    return;
  }
  // The room owns time; personal speed stays at 1x. Sync uses its own rate.
  if (video_velocidade_atual() != 100) video_velocidade(100);
  // A retry or manual source change needs a fresh duration verdict.
  if (video_pronto() && stream_atual() != fonteVista) {
    fonteVista = stream_atual();
    fonteEscolhida = fonteVista;
    semFonte = 0;
    pediuTrocarFonte = 0;
    salaDurConferida = 0;
  }
  // Duracao conferida depois do load: a fonte do convidado pode ser outra versao.
  if (!salaDurConferida && fonteEscolhida >= 0 && video_pronto() && video_duracao() > 0) {
    int pal = 0;
    JsVeredito v = jsf_duracao(veredito, impSala.durMs, video_duracao(), &pal);
    salaDurConferida = 1;
    if (v != veredito && v == JSF_NENHUMA && impSala.durMs > 0) {
      if (nAvisoFontes < (int)(sizeof avisoFontes / sizeof avisoFontes[0]))
        avisoFontes[nAvisoFontes++] = fonteEscolhida;
      pediuTrocarFonte = 1;
      veredito = v;
      jsm_fonte(&motor, jsf_nome(v));
      juntosui_fonte_diferente(v, 1);
    } else if (v != veredito) {
      veredito = v;
      jsm_fonte(&motor, jsf_nome(v));
      juntosui_fonte_diferente(v, pal);
    }
  }
  if (salaFalhou) {
    jsm_estado_app(&motor, "erro", 0);
    if (!motor.temSala && motor.sala.n) {
      motor.sala.m[0].pct = 0;
      snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "erro");
    }
  } else if (semFonte) {
    jsm_estado_app(&motor, "semfonte", 0);
    if (!motor.temSala && motor.sala.n) {
      motor.sala.m[0].pct = 0;
      snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "semfonte");
    }
  } else if (!player_aberto() || juntos_aguarda_fonte()) jsm_estado_app(&motor, "procurando", 0);
  else if (player_aberto()) {
    VideoStats stats;
    const Stream *s = stream_item(stream_atual());
    motor.altura = s ? s->altura : 0;
    video_estatisticas(&stats);
    int pct = stats.bufferPct;
    if (pct < 0 && stats.bufferSeg >= 0 && stats.bufferAlvoSeg > 0)
      pct = (int)fmin(100, 100 * stats.bufferSeg / stats.bufferAlvoSeg);
    if (salaFalhou) pct = 0;
    jsm_estado_app(&motor, salaFalhou || video_falhou() ? "erro" : "carregando", pct > 0 ? pct : 0);
    if (!motor.temSala && motor.sala.n) {
      motor.sala.m[0].pct = pct > 0 ? pct : 0;
      snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "%s", salaFalhou ? "erro" : "carregando");
    }
  }
  // The backend retains the previous playback error until a new source loads.
  // Island updates run before app.c consumes abrirPedido: that error is not ours.
  if (fase == JF_PREPARADO && !abrirPedido && player_tem_video() && video_falhou()) {
    printf("[juntos] source: paused preparation failed\n");
    juntosui_erro("rede");
    zerar();
    return;
  }
  jsm_passo(&motor, agoraLocal());
  if (motor.sala.n > maxMembros) maxMembros = motor.sala.n;
  eventos();
}

// ---- app.c -----------------------------------------------------------------------------------
int juntos_pediu_abrir(char *imdb, size_t ni, int *t, int *e, char *titulo, size_t nt, char *poster, size_t np) {
  if (!juntos_no_player() || !abrirPedido) return 0;
  abrirPedido = 0;
  printf("[juntos] source: open request handed to player\n");
  snprintf(imdb, ni, "%s", abrirImdb);
  *t = abrirT; *e = abrirE;
  snprintf(titulo, nt, "%s", abrirTitulo);
  snprintf(poster, np, "%s", abrirPoster);
  return 1;
}

int juntos_escolhendo_fonte(void) { return juntos_no_player() && escolhendo && temMotor; }

int juntos_escolher_fonte(const Stream *lista, int n, Uint32 agora, Uint32 desde) {
  int i = -1;
  JsVeredito v;
  if (!juntos_no_player() || !escolhendo || !temMotor) return -1;
  v = jsf_casar(&impSala, lista, n, NULL, &i);
  // A mesma fonte decide na hora; sem ela, espera os outros addons um pouco.
  if (v != JSF_MESMA && agora - desde < FONTE_ESPERA_MS) return -1;
  escolhendo = 0;
  veredito = v;
  fonteEscolhida = i;
  if (i < 0) {
    semFonte = 1;
    fonteSolicitada = 1;
    fonteVista = video_pronto() ? stream_atual() : -1;
    jsm_estado_app(&motor, "semfonte", 0);
    juntosui_fonte_diferente(JSF_NENHUMA, 0);
    return -1;
  }
  jsm_estado_app(&motor, "carregando", 0);
  jsm_fonte(&motor, jsf_nome(v));
  printf("[juntos] fonte da sala: %s (indice %d)\n", jsf_nome(v), i);
  return i;
}

void juntos_preferir_reserva(void) {
  int best = -1, n = stream_n();
  const Stream *base = stream_item(0);
  unsigned char *excluded;
  if (!juntos_no_player() || !temMotor || !motor.temSala || n <= 0 || !base || stream_item(n - 1) != base + n - 1) return;
  excluded = malloc((size_t)n);
  if (!excluded) return;
  for (int i = 0; i < n; i++) excluded[i] = (unsigned char)stream_automatico_excluida(i);
  for (int j = 0; j < nAvisoFontes; j++)
    if (avisoFontes[j] >= 0 && avisoFontes[j] < n) excluded[avisoFontes[j]] = 1;
  jsf_casar(&impSala, base, n, excluded, &best);
  free(excluded);
  stream_preferir(best);
  salaDurConferida = 0;
}

int juntos_pediu_trocar_fonte(void) {
  int p = pediuTrocarFonte && juntos_no_player();
  pediuTrocarFonte = 0;
  if (p) juntos_preferir_reserva();
  return p;
}

void juntos_marcar_sem_fonte(void) {
  if (!juntos_no_player()) return;
  semFonte = 1;
  escolhendo = 0;
  fonteSolicitada = 1;
  fonteVista = video_pronto() ? stream_atual() : -1;
  if (temMotor) {
    jsm_estado_app(&motor, "semfonte", 0);
    for (int i = 0; i < motor.sala.n; i++) if (!strcmp(motor.sala.m[i].id, motor.eu)) {
      snprintf(motor.sala.m[i].st, sizeof motor.sala.m[i].st, "semfonte");
      motor.sala.m[i].pct = 0;
    }
  }
  juntosui_fonte_diferente(JSF_NENHUMA, 0);
}

void juntos_cancelar_preparo(void) {
  if (fase != JF_PREPARADO && !(fase == JF_CRIANDO && !salaId[0])) return;
  printf("[juntos] preparo cancelado pelo anfitriao\n");
  zerar();
  juntosui_sala_descartada();
}

void juntos_registrar_diario(void) {
  char imdb[24];
  int t = 0, e = 0;
  if (!juntos_ativo() || !temMotor || !motor.temSala || !motor.sala.ep[0]) return;
  if (maxMembros < 2 && motor.sala.n < 2) return;
  separarEpJ(motor.sala.ep, imdb, sizeof imdb, &t, &e);
  if (!imdb[0]) return;
  diario_definir_flags(0, imdb, t, e, 0, DIARIO_F_JUNTOS, 0);
}

// ---- player.c -------------------------------------------------------------------------------
static void travado(void) {
  const JsMembro *a = NULL;
  int i;
  char t[200];
  for (i = 0; i < motor.sala.n; i++) if (motor.sala.m[i].anf) a = &motor.sala.m[i];
  snprintf(t, sizeof t, i18n("Só %s controla nesta sala"), a ? a->nome : "");
  player_toast_ex(t, 3500, "aj_users", PLR_TOM_LIMITE);
}

int juntos_ao_alternar(int tocandoAgora) {
  int r;
  if (!juntos_no_player()) return 0;
  if (juntos_precarregando() && (!temMotor || !motor.temSala)) return 1;
  if (!temMotor || !motor.temSala) return 0;
  if (motor.sala.rel.estado == JSE_LOBBY) { juntosui_sala_abriu(); return 1; }
  else r = jsm_cmd(&motor, tocandoAgora ? "pausa" : "play", -1, NULL, agoraLocal());
  if (r == 0) travado();
  return 1;
}

int juntos_ao_buscar(double seg) {
  int r;
  if (!juntos_no_player()) return 0;
  if (!temMotor || !motor.temSala) return 0;
  if (juntos_precarregando()) return 1;
  r = jsm_cmd(&motor, "seek", seg, NULL, agoraLocal());
  if (r == 0) travado();
  return 1;
}

int juntos_ao_proximo(const char *alvo) {
  if (!juntos_no_player() || !temMotor || !motor.temSala) return 0;
  if (!alvo || !*alvo) { travado(); return 1; }
  if (!strcmp(motor.sala.ep, alvo)) return 1;
  if (jsm_cmd(&motor, "proximo", -1, alvo, agoraLocal()) == 0) travado();
  return 1;   // Wait for the authoritative room update, including after send failure.
}

int juntos_titulo_confirmado(void) { return tituloConfirmado; }

int juntos_escolher_titulo(const char *imdb, int t, int e, const char *titulo, const char *poster) {
  char base[24], alvo[64], j[2048], tit[400], art[1100];
  if (troca.pedido) return 0;
  if ((!juntos_no_player() && !juntos_trocando_titulo()) || !podeTrocarTitulo() ||
      !identidadeTitulo(imdb, &t, &e, base, alvo) || (!e && strchr(alvo, ':')) ||
      !strcmp(alvo, motor.sala.ep)) {
    juntosui_erro("recusado");
    return 0;
  }
  ultimoPedidoTitulo = ultimoPedidoTitulo == 2147483647 ? 1 : ultimoPedidoTitulo + 1;
  snprintf(j, sizeof j, "{\"t\":\"cmd\",\"op\":\"trocarTitulo\",\"pedido\":%d,\"seqBase\":%d,\"ep\":\"%s\",\"titulo\":\"%s\",\"poster\":\"%s\"}",
           ultimoPedidoTitulo, motor.sala.seq, alvo, jsp_esc(tit, sizeof tit, titulo), jsp_esc(art, sizeof art, poster));
  if (enviarWs(NULL, j) != 0) {
    juntosui_erro("rede");
    return 0;
  }
  troca.cancelada = 0;
  troca.inicio = agoraPasso;
  troca.geracao = gen;
  troca.seq = motor.sala.seq;
  snprintf(troca.alvo, sizeof troca.alvo, "%s", alvo);
  snprintf(troca.sala, sizeof troca.sala, "%s", salaId);
  snprintf(troca.autor, sizeof troca.autor, "%s", motor.eu);
  tituloConfirmado = 0;
  troca.enviado = troca.pedido = ultimoPedidoTitulo;
  return troca.pedido;
}

void juntos_trocar_titulo(void) { trocandoTitulo = 1; }
void juntos_desistir_titulo(void) {
  if (troca.enviado) troca.cancelada = 1;
  trocandoTitulo = troca.pedido = 0;
}
int juntos_trocando_titulo(void) { return trocandoTitulo && juntos_ativo(); }
int juntos_confirmar_titulo(const char *imdb, int t, int e, const char *titulo, const char *poster) {
  if (!juntos_trocando_titulo()) return 0;
  return juntos_escolher_titulo(imdb, t, e, titulo, poster);
}

void juntos_retomar_player(int escolherFonte) {
  trocandoTitulo = 0;
  foraDoPlayer = 0;
  escolhendo = escolherFonte;
  pediuTrocarFonte = 0;
  nAvisoFontes = 0;
}

int juntos_reentrar(void) {
  if (!juntos_ativo() || !temMotor || !motor.sala.ep[0]) return 0;
  trocandoTitulo = 0;
  foraDoPlayer = 0;
  pedirAbrir(motor.sala.ep, motor.sala.titulo, motor.sala.poster);
  if (fase == JF_PREPARADO) escolhendo = 0;
  if (juntos_precarregando()) juntosui_sala_abriu();
  return 1;
}

int juntos_ao_voltar(void) {
  // Back leaves playback; membership ends only through Leave session.
  if (juntos_ativo()) {
    juntos_desistir_titulo();
    foraDoPlayer = 1;
    abrirPedido = escolhendo = 0;
    motor.rajadaSeek = motor.prontoAnterior = 0;
    juntosui_sala_fechou();
  }
  return 0;
}

void juntos_acao(const char *chave, int botao) {
  if (!chave) return;
  if (!strcmp(chave, "juntos:pedir-pausa")) {
    if (botao == 1 && juntos_sou_anfitriao() && temMotor && motor.temSala &&
        motor.sala.rel.estado != JSE_PAUSADO) {
      jsm_cmd(&motor, "pausa", -1, NULL, agoraLocal());
    }
    return;
  }
  juntosui_acao(chave, botao);
}
