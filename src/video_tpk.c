// Player do .tpk da Samsung. Quem toca e o host .NET (Tizen.Multimedia.Player,
// tizen-tpk/Program.cs), no plano de video da TV, por baixo do GLWindow; aqui
// fica so o estado que o resto do app le (video.h) e as chamadas ao host.
//
// O host registra as funcoes dele uma vez (nv_tpk_video_registrar) e avisa o
// que acontece pelo nv_tpk_video_evento, de qualquer fio. O app le o estado no
// fio dele; por isso os campos sao volatile e nada aqui bloqueia.
//
// Faixas: o host manda a lista depois do prepare (nv_tpk_video_faixa) e o app
// escolhe por hEscolher. Legenda EMBUTIDA: o player entrega o texto por evento
// (SubtitleUpdated, com duracao) e o app desenha, igual ao Tizen web. Legenda
// EXTERNA (OpenSubtitles/addon) nem passa por aqui: legenda.c baixa e desenha.
//
// #269: legenda embutida de TEXTO num MKV (ASS, SRT, WebVTT) nao depende mais
// do SubtitleUpdated: faixas.c entrega a faixa ao overlay do app, que a le do
// MKV por Range (mkvass.c, ligado aqui por mkvass_aceitar_texto), e o player
// fica com a legenda "desligada" (legAtual = -1: o texto dele, se vier, nao e
// desenhado — sem desenho duplo). O caminho nativo continua para fonte que nao
// e MKV, faixa sem par no cabecalho e no-go do mkvass, e agora deixa rastro:
// "[video] tpk: first subtitle cue ..." ou "... no subtitle cue in 60 s ...".
#ifdef NV_TPK
#include "video.h"
#include "nv_ticks.h"
#include "passo.h"
#include "mediaurl.h"
#include "video_reconexao.h"
#include "farolprodutor.h"
#include "idioma.h"
#include "linguas.h"
#include "audioescolha.h"
#include "mkv.h"
#include "capmkv.h"
#include "mkvass.h"
#include "rede.h"
#include "faixasmkv.h"
#include "velocidade.h"
#include "vazao.h"
#include "ajustes.h"
#include "proxyts.h"
#include "dts/dts_hls_tpk.h"
#include "dts/dts_remux.h"
#include "dts/dts_engine.h"
#include "dts/doador_tpk.h"
#include "audioext.h"
#include "doadorleg.h"
#include "dados.h"
#include "memlog.h"
#include "passo.h"
#include "tpk45.h"
#include "cdnlink.h"
#include "debrid.h"
#include "mkvfix.h"
#include "assperf.h"
#include <SDL2/SDL.h>
#include <math.h>
#include "tbburn.h"
#include "dts/tbaudio_tpk.h"
#include "tbrelogio.h"
#include "legref.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

typedef void (*FnAbrir)(const char *url, const char *cabecalhos);
typedef void (*FnSemArg)(void);
typedef void (*FnInt)(int);
typedef void (*FnRet)(int x, int y, int w, int h);
typedef int  (*FnPos)(void);

static FnAbrir  hAbrir;
typedef void (*FnAbrirGer)(const char *, const char *, unsigned);
static FnAbrirGer hAbrirGer;
static FnSemArg hParar;
static pthread_mutex_t hostTrava = PTHREAD_MUTEX_INITIALIZER;
static unsigned hostGer, hostErroGer;
static atomic_uint hostProx;
static int hostErroCod, hostErroPreparo;
// Sessao que o host ja assumiu. EV_FIM nao carrega geracao e o host so troca
// de sessao dentro do hAbrir/hParar (sessao++ no Trocar, sob trocaTrava —
// tizen-tpk/Video.cs): um EOF da sessao velha pode chegar na janela entre o
// reset de abrirSessao e o retorno dessa chamada. Enquanto a troca nao fecha,
// hostSessao != hostProx e o EOF pertence a sessao que terminou — publica-lo
// na reabertura nova apagava a capa e a busca dela antes do primeiro
// bombeamento.
static atomic_uint hostSessao;
// EOF da sessao encerrada segurado ate a confirmacao do hAbrir (0/1).
static atomic_int fimSessaoVelha;
static void hostInvalidar(void) {
  pthread_mutex_lock(&hostTrava); hostGer = hostErroGer = 0; pthread_mutex_unlock(&hostTrava);
}
// A abertura com geracao; hostAbrir (abaixo) poe o ponto da volta (#781).
static void hostAbrirGer(const char *url, const char *cab) {
  unsigned ger = atomic_fetch_add(&hostProx, 1) + 1;
  if (!ger) ger = atomic_fetch_add(&hostProx, 1) + 1;
  pthread_mutex_lock(&hostTrava); hostGer = ger; hostErroGer = 0; pthread_mutex_unlock(&hostTrava);
  atomic_store(&hostSessao, 0);
  if (hAbrirGer) hAbrirGer(url, cab, ger); else hAbrir(url, cab);
  atomic_store(&hostSessao, ger);
}
// Parada que abre uma troca (abertura adiada ou relay): a janela do EOF da
// sessao velha termina na volta do hParar — mesmo sessao++ do Trocar. O que a
// janela segurou em fimSessaoVelha e descartado junto; a sessao nova nao tem
// geracao ainda, entao hostSessao fica 0 ate o hostAbrir dela assumi-la.
static void hostPararTroca(void) {
  atomic_store(&hostSessao, 0);
  if (hParar) hParar();
  atomic_store(&fimSessaoVelha, 0);
}

__attribute__((visibility("default")))
void nv_tpk_video_registrar_geracao(FnAbrirGer abrir) { hAbrirGer = abrir; }

__attribute__((visibility("default")))
void nv_tpk_video_erro_geracao(unsigned ger, int codigo, int preparo) {
  pthread_mutex_lock(&hostTrava);
  if (ger && ger == hostGer && (!hostErroGer || preparo)) {
    hostErroGer = ger; hostErroCod = codigo; hostErroPreparo = preparo;
  }
  pthread_mutex_unlock(&hostTrava);
}
static FnInt    hPausar, hBuscar, hVolume;
// #728 (r4): o seek leva a geracao do pedido e o host a devolve no ack.
typedef void (*FnBuscaGer)(int, unsigned);
static FnBuscaGer hBuscarGer;
static FnRet    hJanela;
typedef void (*FnAspecto)(int, int, int, int, int, int, int, int);
static FnAspecto hAspecto;
static int ultRoiX, ultRoiY, ultRoiW, ultRoiH, temRoi;
static int planoX, planoY, planoW, planoH;
static int ultLegX, ultLegY, ultLegW, ultLegH;
static FnPos    hPos;
// O hPos devolve o cache do host (posMs), que tambem recebe o ALVO do seek no
// ack do SetPlayPositionAsync. O hPosLida so devolve posicao que o host leu
// de verdade do firmware (GetPlayPosition) nesta abertura: <0 enquanto nao
// houve leitura real — e o que a amostra do farol aceita (video_pos_amostra).
static FnPos    hPosLida;
typedef void (*FnEscolher)(int tipo, int idx);
static FnEscolher hEscolher;
/* What the TV player decodes on Nuvio's Passthrough stream (owner 24/11/2026,
 * log 19, Married Couple: a copied AC3 5.1 rendition had sound for a few
 * seconds after each seek, then none). Diagnostic only: the host logs
 * "[audio-tv]" (Video.cs LogAudioDaTv) after prepare, 1.5 s and 6 s after
 * every seek, and every 10 s. Main thread only (tbAudioDiagTick). */
static atomic_int tbAudioDiagPrep;          // 1 = log "after prepare" next tick
static atomic_uint tbAudioDiagBusca;        // SDL ticks of the last seek (0 = none)
static int tbAudioDiagPasso;                // 0, 1 (1.5 s logged), 2 (6 s logged)

// Era 32 (17/11): num remux com 62 legendas de texto o .tpk descartava as do
// player depois da 32a, e nem as escrevia no log. O mesmo teto das outras.
#define MAX_FAIXAS NV_FAIXA_MAX
static VideoFaixa faixaAudio[MAX_FAIXAS], faixaLeg[MAX_FAIXAS];
static volatile int nAudio, nLeg, audioAtual, legAtual = -1;
static SDL_mutex *travaLeg;
static char legTexto[1024];
static Uint32 legAte;
// Host cue callbacks may run on another thread; only access under travaLeg.
static int legCuesBloqueados = 1;
// #269 DIAGNOSTICO DO SubtitleUpdated. Nenhum log de TV jamais mostrou um cue
// nativo chegando, entao nao se sabia se o evento dispara no Tizen 9. Sob
// travaLeg: `legEnvAtivo`/`legEnvEm` = ha escrita de faixa no player, e
// quando; `legEnvFaixa` = qual; `legCueSessao` = ja veio
// algum cue nesta sessao, `legCueEnv` = ja veio cue depois da escrita.
// `legSemCueMs` (fio do app) = tempo TOCANDO desde a escrita, sem cue.
static Uint32 legEnvEm, legAbriuEm;
static int legEnvAtivo;
static int legEnvFaixa = -1, legCueSessao, legCueEnv, legSemCueLogado;
static Uint32 legSemCueMs, legBombeouEm;
#ifndef LEG_SEM_CUE_MS
#define LEG_SEM_CUE_MS 60000u   // o teste encurta
#endif

static char urlAtual[NV_MEDIA_URL_MAX];
static char cabecalhos[2048];
static volatile int ativo, pronto, falhou, tocando, largura, altura;
// Atomico: o fim e publicado no fio "Nuvio video" do host (EV_FIM) e lido pelo
// fio do app no video_bombear, no video_buscar e nas consultas (video_terminou,
// video_tpk_capa, video_busca_em_voo) — volatile aqui corria com a publicacao.
static atomic_int terminou;
// video_parar ate o proximo video_tocar: nada abre o conversor (convIniciar).
static int parado;
static volatile int conflito;   // ver video_tpk_log_host
static volatile int durMs, bufferando;
// VELOCIDADE (#202, video.h). O host aplica por escolher(3, centesimos) —
// Player.SetPlaybackRate — e responde no evento EV_VELOCIDADE (a = centesimos,
// b = 1 aceitou / 0 recusou). A documentacao do Tizen.Multimedia diz que o
// SetPlaybackRate lanca InvalidOperationException em "Streaming playback", e
// toda fonte do app e streaming: a linha aparece, o primeiro pedido e a prova,
// e a recusa a esconde pelo resto da execucao.
static volatile int velPedida = 100, velEnviada = 100, velRecusada;
static volatile Uint32 bufferDesde;
static volatile int bufPct;   // o ultimo evento 7 do host (0..100)
static unsigned sessao;
// The host reports numeric errors from another thread. Preserve that evidence
// for the source failure screen without guessing a codec or network cause.
static atomic_uint erroDetalhe;
static atomic_int temErroDetalhe;
// DEFERRED SELECTION (see escolhasPendentes). The track choice is born too
// soon after open and the write is swallowed: measured on the TV, the subtitle
// write at 0.00 s of the first tick was accepted by the player's bookkeeping
// and NEVER applied to the demuxer. Audio only needed the deferral (measured:
// the Korean audio came up right); the subtitle waits for the player to settle.
// Counted from the first FRAME, not from EV_TOCANDO - see escolhasPendentes.
static volatile int comecou;                 // the FRAME arrived (not EV_TOCANDO)
static Uint32 comecouEm;                     // when the frame arrived (SDL clock)
static volatile int audioComecou;            // audio only needs the first tick
static int audioPend = -1, legPend = -1;     // choice waiting to be written
// A seek landing right after a track write resets demuxer selection to track 0.
// Choices wait while a seek is in flight and re-send if the seek collided.
static int legReescrever = -1;
static int legEscrito = -1;
static int seekNearWrite;
static atomic_int legSeekChegou;
#define LEG_ESPERA_SEEK_MS 10000u
static Uint32 legEsperaSeekEm;

// RECONEXAO (video_reconexao.h). O evento 5 chega de qualquer fio e so ANOTA;
// a decisao e o recarregar sao do video_bombear. A classe do erro sai do
// codigo do evento ou da linha "erro ConnectionFailed" que o host loga logo
// antes dele (Video.cs, ErrorOccurred).
static NvReconexao recon;
static int reconProxima, reconPermitida, reconIniciou;
static volatile int reconErroPend, reconErroCod, reconLinhaRede;
// Escolhas no instante da queda, e o que falta devolver ao recarregar que abriu.
static int reconAudio = -1, reconLeg = -1;
static volatile int reconFaixasPend;
static int reconBuscarMs = -1;
// #728: o alvo da reconexao veio de um seek do USUARIO (video_buscar com a
// queda em curso). Segue o recon.alvo: quem rearma o alvo por outro motivo
// (erro novo, posicao da queda) tambem zera esta marca.
static int reconBuscaUsr;
// #412: relogio congelado com estado Playing, fora de pausa/buffer/seek.
#define TPK_PRESO_MS 15000u
static Uint32 progressoEm;
static double progressoPos;
static int vigiaAtiva, pausaPedida;
static atomic_int vigiaReiniciar;
static atomic_int playerPreso = -2;   // -2 = sem aviso (0 e um relogio valido)
// Ultima consulta de >= 5 s (0 = nenhuma). So vale recente: uma consulta lenta
// isolada nao pode armar o watchdog numa pausa legitima.
#define TPK_LENTA_VALE_MS 11000u   // ~2 consultas de 5 s seguidas
static atomic_uint consultaLentaEm;
static int reconPausa = -1;

// SAIDA E VOLTA DO APP (Home, sono; owner 08/11). O host PARA o player no
// OnPause (#412: nunca um player vivo no fundo) e nada avisava este lado: a
// sessao seguia "tocando" com o relogio congelado, cada comando ia para um
// player que nao existe e a tela voltava preta. Agora o host diz onde o player
// estava (nv_tpk_video_suspenso), esta sessao fica SUSPENSA (sem comandos, sem
// watchdog, sem reconexao) e, quando o app volta a tela (nv_tpk_video_voltou),
// reabre a mesma fonte com as mesmas faixas, MUDA, faz um seek EXATO ao ponto,
// pausa e so entao devolve o som. Sem quadro em RET_PRAZO_MS, ou erro de novo
// depois de uma segunda tentativa: o player fecha (player.c), sem cartao de
// erro. So filme/episodio (reconPermitida); trailer e canal ficam como eram.
#ifndef RET_PRAZO_MS
#define RET_PRAZO_MS 20000u
#endif
#ifndef RET_PAUSA_MS
#define RET_PAUSA_MS 8000u
#endif
#ifndef RET_BUSCA_MS
#define RET_BUSCA_MS 12000u
#endif
static atomic_int fundoPend, fundoMs = -1, voltouPend;
static atomic_uint fundoEm;   // quando o host anotou (o player.c aplica antes, com o alvo dele)
static int suspenso;          // o host parou o player; reabre na volta
static int retomando;         // reabrindo depois da volta
static int retDesistiu;       // reabertura desistiu: o player.c fecha a tela
static atomic_int retEvento;  // para o player.c: 1 = reabrindo, 2 = desistiu, 3 = soltar a retida
static double retAlvo;        // posicao a devolver (s, na fonte)
static const char *retDe = "";
static int retAudio = -1, retLeg = -1, retDurMs;
static int retQuerTocar;      // Play apertado durante a reabertura
static int retBusca;          // 0 = seek nao enviado, 1 = em voo, 2 = pousou (ou nenhum)
static int retPausaEnviada, retTentativas, retCab;
static Uint32 retEm, retBuscaEm, retPousouEm, retSuspensoEm;
// A reabertura pede ao HOST o ponto antes do Start (X-Nuvio-Resume: ms,pausado):
// ele busca exato com o player ainda parado e so entao toca/pausa; responde com
// EV_RETOMADA (ms onde pousou, ou -1 se nao buscou) e este lado nao busca de novo.
static int retHost;
// The reopen of TorBox's burned stream (owner 18/11): an error, or no picture,
// asks TorBox once for a fresh stream at the point (its link may have expired
// over a long sleep); that failing too -> the original file at the point, and
// Nuvio draws the subtitles, instead of closing the player.
// retTb: 0 nothing yet, 1 asked TorBox, 2 the fresh stream is open.
static int retTb;
static Uint32 retTbEm;
static atomic_int retHostFim, retHostMs = -1, retHostPausado;
static void retZerar(void);

// PAUSA CONFIRMADA (Samsung): o host so manda EV_PAUSADO com a=1 depois de ler
// o player em Paused (Pausar, seek pousado pausado, reabertura pausada). Uma
// interrupcao da TV manda a=0. Sem isto o "Manter o video pronto ao sair" nunca
// segurava nada no .tpk (player_suspender exige a confirmacao).
static atomic_int pausaAck;

// A tela do player esta aberta (publicado a cada quadro pelo player.c): uma
// sessao RETIDA (tela fechada) parada pelo host no fundo nao reabre na volta.
static atomic_int telaAberta = 1;
// O app esta indo/esta no fundo (o host avisou a parada);
// apaga quando a tela volta. A Home da Samsung toma o decodificador nesse
// instante (ResourceConflict) ANTES do "principal visivel=False": sem isto, o
// conflito "outro app tomou o video" ligava ate o app reiniciar, desligando os
// trailers e o "Manter o video pronto ao sair" (log 11, 09/11).
static atomic_int foraDaTela;
// O adiantado ja pedido no fio do host (ms; -1 = nenhum): o fio do app so pede
// de novo se o ponto de verdade for outro (seek em voo, scrub).
static atomic_int adiPedidoMs = -1;
// Seek enviado sem confirmacao do host: a recuperacao retoma nele.
// -1 = confirmado (o EV_BUSCOU do CAS so escreve -1); -2 = liberado SEM ack
// (sessao nova, prazo das legendas, saida). Em pausa so -1 vale como pouso.
static atomic_int buscaAlvoMs = -2;
// #728: o alvo do ultimo seek enviado ao host, guardado a parte da marca das
// legendas (que o prazo limpa para -2). O host tem ate 15 s para confirmar
// (tizen-tpk/Video.cs): o ack atrasado do alvo ATUAL ainda vale.
static atomic_int buscaUltimoMs = -2;
// #728 (r4): o alvo em ms sozinho nao nomeia a operacao — dois seeks ao mesmo
// ponto recebem o mesmo EV_BUSCOU. O host serializa as buscas, guarda so o
// ultimo pedido pendente e emite o ack da operacao EM ANDAMENTO antes de o
// assumir (tizen-tpk/Video.cs:699-745): nem o alvo nem a ordem dos pedidos no
// C dizem qual operacao o host executou. Entao a geracao viaja ate o host e
// volta: cada pedido sai com o numero dele (hostBuscar) e o host devolve o
// numero da operacao executada no EV_BUSCOU e no EV_BUSCA_FALHOU. O C confirma
// so o ack da geracao mais recente ENVIADA ao host (buscaGerHost): pedido
// armado mas nao enviado e ack de operacao superada nao confirmam, nem com
// alvo igual. Sem o registro novo (host antigo), vale a classificacao da r3
// por buscaGerFio/buscaFioMs. buscaGer e unsigned com volta explicita que
// pula o 0 (sentinela de "nenhuma operacao"); ++int estourava em INT_MAX.
// Trava curta: so o fio do host (evento) e o do app (pedido) se encontram.
static pthread_mutex_t buscaGerTrava = PTHREAD_MUTEX_INITIALIZER;
static unsigned buscaGer, buscaGerFio, buscaGerHost;
static int buscaFioMs;
// #728: geracao da operacao corrente que o EV_BUSCA_FALHOU aposentou. O fio
// do host a grava na mesma trava do -2; o fio do app a consome no vigia do
// reabrindo (cv.reabGer) — atomico, sem ampliar a secao critica.
static atomic_uint buscaFalhouGer;
// ---- RELOGIO DA LEGENDA (dono 25/10) ------------------------------------------
// Leituras reais da posicao, carimbadas pelo host no MEIO da consulta
// (nv_tpk_video_posicao). Antes: depois de um seek o host guardava o ALVO como
// posicao (a TV pula para o quadro-chave, 6,3 s antes no log de 25/10) e na
// pausa nao relia nada; a legenda corria segundos a frente (letreiros do
// celular no bone da menina, a caixa do INBOX fora do celular).
static pthread_mutex_t amTrava = PTHREAD_MUTEX_INITIALIZER;
static struct { unsigned seq; int valido, ms; double carimbo, incerteza; } am;
/* Measurements for the libass log line (assrender.c, "[ass] 10s tv"): readings
 * since the last video_ass_leituras, under amTrava. */
static struct { int n, fora, maxMs; long somaMs; } amMed;
static double amBusca;                 // monoAgora do ultimo EV_BUSCOU (sob amTrava)
static atomic_int posIncerta;          // 1 = seek feito, ainda sem leitura real
static atomic_uint incertaTick;        // SDL_GetTicks do seek (1,5 s no maximo)
static double monoAgora(void) {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec + ts.tv_nsec / 1e9;
}
static int reconAlvoMs = -1;
// #710: enquanto a sessao reabre ou o host ainda devolve 0, o relogio da legenda
// segue o ponto da queda (como o player trata reconexao parada).
static double posReconLeg = -1.0;

// Pontos de ordem forcada do teste de corridas do ack (tests/tpk728_ack.c,
// compilado com -DNV_TEST_TPK_ACK). Fora do teste nao existem.
#ifdef NV_TEST_TPK_ACK
void tpk_teste_ack_ponto(void);      // fio do host: o ack vai ser classificado
void tpk_teste_pos_ack_ponto(void);  // fio do host: o ack ja foi classificado
void tpk_teste_prazo_ponto(void);    // fio do app: o prazo vai gravar o -2
#endif

// Arma um pedido NOVO de seek: geracao propria e alvo na marca das legendas.
// Devolve a geracao para o pedido ir ao host (hostBuscar). Se nao ha operacao
// em andamento registrada, este pedido passa a ser ela; havendo, fica como o
// pendente que o host assume depois do proximo ack. Fio do app.
// Seek EXATO da volta do fundo (#781, hEscolher 4): o host o confirma com
// b == 0, sem a geracao. Enquanto este alvo for o ultimo armado, esse ack vale
// como o da geracao corrente (EV_BUSCOU). Todo pedido novo o apaga.
static atomic_int retExatoMs = -1;
static unsigned buscaArmar(int ms) {
  atomic_store(&retExatoMs, -1);
  pthread_mutex_lock(&buscaGerTrava);
  unsigned g = buscaGer + 1;
  if (!g) g = 1;          // a volta pula a sentinela 0
  buscaGer = g;
  atomic_store(&buscaUltimoMs, ms);
  atomic_store(&buscaAlvoMs, ms);
  if (!buscaGerFio) { buscaGerFio = g; buscaFioMs = ms; }
  pthread_mutex_unlock(&buscaGerTrava);
  return g;
}

// Manda o seek ao host com a geracao do pedido (0 nos seeks internos do
// convertido, que nao passam por buscaArmar — o ack deles nao nomeia pedido
// nenhum). buscaGerHost sobe ANTES da chamada: um ack sincrono ja o enxerga.
static void tbAncorarBusca(int ms);
static void hostBuscar(int ms, unsigned ger) {
  tbAncorarBusca(ms);   // TorBox's burned stream: the segment it lands in sets the subtitle clock
  if (hBuscarGer) {
    if (ger) {
      pthread_mutex_lock(&buscaGerTrava);
      buscaGerHost = ger;
      pthread_mutex_unlock(&buscaGerTrava);
    }
    hBuscarGer(ms, ger);
  } else if (hBuscar) {
    hBuscar(ms);
  }
}

// O seek exato da volta: geracao nova (o ack velho de outro seek nao confirma
// este) e o alvo marcado para o ack sem geracao do host. Sem o abridor de
// faixas, o seek comum com geracao.
static void retBuscarExato(int ms) {
  unsigned g = buscaArmar(ms);
  if (hEscolher) tbAncorarBusca(ms);
  if (hEscolher) { atomic_store(&retExatoMs, ms); hEscolher(4, ms); }
  else hostBuscar(ms, g);
}

// CABECALHO DO MKV (#206). O player do host so da o idioma de cada faixa; o
// Name ("Forced", "DD 5.1"), a FlagForced e os canais estao nas TrackEntry, e
// o .wgt ja os mostra por isso. Fonte, nesta ordem: o trecho que a pre-busca
// do mkvass ja leu (sem rede, e o caso comum: no log da 1.6.5 da QE65Q80A o
// cabecalho chegou ANTES das faixas), senao um Range proprio num fio, so com o
// video andando ha 5 s (mesmo gatilho do video_tizen.c). A RECONEXAO reabre o
// MESMO arquivo: o que foi lido continua valendo.
// mkvEstado: 0 nada a fazer, 1 procurando, 2 fio na rede, 3 lido (ou desistiu).
static MkvFaixa mkvFx[MKV_MAX_FAIXAS];
// TorBox burn-in state (see the TORBOX BURN-IN block below).
static struct {
  int ativo, pend, desistiu, voltar;
  int decidido;                 // the automatic choice was made for this file
  int leg, sub, audio;          // the burned menu entry, TorBox's subtitle/audio indices
  Uint32 pediuEm, abriuEm, logEm;
  double alvo, durOrig;
  int tocouLog;
  char url[4096];               // what the TV player opens: Nuvio's local stream (tba) or TorBox's
  // Original audio (dts/tbaudio_tpk.h, owner 13/11): tba = Nuvio serves the
  // player (Passthrough); urlTb = TorBox's playlist; hostA = audio tracks the
  // TV player listed for it (-1 none yet).
  int tba, hostA;
  char urlTb[4096];
  Uint32 retentouEm;            // B (owner 14/11): one retry of Nuvio's stream, at most once a minute
  // esperaDesde: when the player was handed a burned stream that has not
  // prepared yet (0 = prepared / nothing pending).
  Uint32 esperaDesde;
  // Re-added file (tbburn.h TBB_ESPERANDO, owner 19/11/2026): registrando =
  // TorBox is registering it; the original plays with Nuvio's subtitles (no
  // pending request for the UI). tardio = its stream became ready mid-episode:
  // a notice asks for OK (until tardioAte) before switching; aviso: 1 = show
  // the notice, 2 = switched (Main leaves the burned ASS track), read once.
  int registrando, tardio, aviso;
  // lento: the switched-to burned stream had no picture after TB_LENTO_MS; the
  // "slow to start" notice is up and OK goes back to the original (24/11/2026).
  int lento;
  int tirarMain;   // the burned picture just opened: Main leaves the burned ASS track (faixas.c, 22/11/2026)
  int origMarcado; // tbburn_original_tocando was called for the original playing now (24/11/2026)
  Uint32 tardioAte;
  char urlTardio[4096];
} tb;
#ifndef TB_TARDIO_MS
#define TB_TARDIO_MS 20000u   // how long OK switches to the late burned stream
#endif
static volatile int mkvN, mkvEstado, faixasNovas;
// The file's own length (MKV Segment > Info > Duration), 0 = unknown. TorBox's
// burned HLS rounds its last segment up to 5 s and the TV reports that length
// (3.9 s and 2.75 s longer on the S95C, 14/11): video_duracao corrects it.
static double mkvDurArq;
static int mkvDurAviso;
// #269: a folha pediu a sonda ja (video_sondar_mkv_agora); `mkvNaoMkv`: a
// sonda pela rede voltou sem TrackEntry nenhuma (nao e MKV).
static volatile int mkvSondarJa, mkvNaoMkv;
// Atomica: lida solta pelo fioMkv e pelo spawn, e so avanca por
// mkv_geracao_avancar — sob a mesma dtsLock da reserva/publicacao da sonda.
static atomic_uint mkvGeracao;
static int legOcultas(void);
static void legendasDoArquivo(void);
static int mkvSondaUrl(char *out, size_t n);
static void guardarMkv(const MkvFaixa *fx, int n);
// AUDIO QUE A TV RECUSA (#313). A Samsung nao toca DTS (2018+) nem TrueHD: o
// player so lista as faixas que decodifica, entao um MKV so com DTS chega com a
// lista de audio vazia e o filme roda mudo, sem erro nenhum. O cabecalho do MKV
// (mkvFx) diz o que o arquivo tem; a lista do player (nAudio) diz o que a TV
// aceitou. audioNaoSup = 1 so quando TODA faixa de audio do arquivo e de um
// codec que a TV nao toca E a TV nao listou nenhuma (lista com ao menos uma
// faixa quer dizer que ha audio saindo: nao se avisa). NAO PROVADO em TV: o que
// o Player devolve exatamente nesse caso; a linha [audio] do log e a prova.
static volatile int audioNaoSup, faixasLidas;
static int audioLogado;
static int fonteMp4;
static Uint32 mkvOlhou;

// CONVERSAO DTS/TrueHD -> DOLBY DIGITAL (docs/features/dts/README.md).
// O player da TV abre o fluxo convertido do servidor local (dts/dts_hls_tpk.c);
// urlAtual SEGUE sendo a fonte original, porque legenda (mkvass), capitulos e a
// sonda do MKV leem dela. Gatilho, sem mudar nada no que ja toca:
//  - TODA faixa de audio do MKV e DTS/TrueHD/MLP e a TV nao listou nenhuma (ou
//    acusou NotSupportedAudioCodec): converte, na posicao em que estava;
//  - o cabecalho ja estava lido antes de abrir (pre-busca do mkvass): ja abre
//    convertido, sem passar pelo original mudo;
//  - a pessoa escolhe, no menu de audio, uma faixa DTS/TrueHD (que a TV nao
//    lista): converte essa faixa.
// Arquivo com faixa que a TV toca segue tocando ela; as DTS/TrueHD aparecem no
// menu com "-> Dolby Digital 5.1". Ajuste de teste "Desligado" = como o master.
// Qualquer falha antes do primeiro quadro volta ao original (mudo) e avisa.
static struct {
  int ativo;            // o host toca o fluxo convertido
  int track;            // TrackNumber do MKV convertido
  int modo, prog;       // DTSTPK_*; prog = progressivo (posicao com deslocamento)
  char url[256];        // o que o host abriu
  double desloc;        // progressivo: posicao = player + desloc
  int deslocOk;
  int tocou;            // o convertido ja mostrou quadro (desde a ultima abertura)
  int jaTocou;          // ... alguma vez nesta fonte: dai em diante erro e reconexao, nao desistencia
  int desistiu;         // falhou nesta fonte: nao tenta de novo
  int buscarMs;         // seek depois de abrir (troca no meio do filme), -1 nada
  Uint32 abriuEm;
  int seekPend; double seekAlvo; Uint32 seekEm;
  int voltar;           // voltando ao original: escolher a faixa `rotuloVolta`
  char rotuloVolta[48];
  int recusadas;        // entradas DTS/TrueHD acrescentadas ao menu (original)
  int offLogado;
  double inicio;        // posicao da fonte em que o convertido abriu
  int refezProg;        // HLS sem indice (MKV sem Cues) ja refeito no TS continuo
  // MP4 / fonte que nao e MKV: a sonda do conversor roda ao lado do original
  // (que segue tocando) e so troca quando acha DTS/TrueHD (convBombear).
  int sondando, naoSup; // naoSup: a TV acusou NotSupportedAudioCodec
  // REABRINDO: o convertido abre outro player (seek do progressivo, reconexao,
  // troca no meio do filme) numa fonte que ja mostrou quadro. Para o app isso e
  // um seek, nao uma fonte abrindo: video_pronto() segue 1 e video_pos() fica
  // no alvo, senao o cartao "Abrindo fonte" e os prazos de abertura do app.c
  // (aberturaVencida, escolha manual) tratam a fonte como morta.
  int reabrindo; double posMantida; Uint32 reabriuEm, reabTocandoEm;
  int reabSeekUsr;    // #728: um seek do usuario redirecionou o alvo do reabrindo
  // #728: a operacao nao tem seek a confirmar (alvo <= 1 s): para a permissao
  // pausada vale como ack. Com seek, quem confirma e buscaAlvoMs == -1 (CAS).
  int reabAck;
  // #728: a geracao cujo ack o pouso pausado espera (0 = nenhuma, ou pedido
  // ainda nao enviado ao host). A falha dela aposenta a reabertura — o -2 da
  // falha nao confirma o pouso e a espera ia ate o teto de 60 s.
  unsigned reabGer;
  int fonteTocou;       // esta fonte (original ou convertida) ja andou > 0,5 s
  double posConhecida;  // ultima posicao real do convertido (nunca 0 por falta de dado)
} cv = { .buscarMs = -1 };
static Uint32 faixasEm;           // quando a ultima lista de faixas do player chegou
static volatile int naoSupPend;   // NotSupportedAudioCodec veio do host (outro fio)
// RESGATE PELO CONVERSOR (dono, 16/10/2026). O player acusa
// AudioCodecNotSupported (0xfe6c002e) num arquivo so com DTS/TrueHD; o erro
// virava `falhou` na hora, e o app punha o cartao de erro e marcava a fonte
// morta 2 s antes de o conversor assumir (TTGA so DTS: o convertido chegou a
// tocar 21 s atras do cartao). Agora, com a conversao possivel, esse erro abre
// uma janela: o conversor tem ate RESGATE_MS para assumir; erros do original
// nessa janela (o Prepare que falha depois) nao contam. Sem conversor ate o
// fim da janela: `falhou`, como antes.
#define TPK_ERRO_AUDIO 0xFE6C002Eu
#define RESGATE_MS 20000u
static Uint32 resgateAte;
int video_faixa_dts(const VideoFaixa *f);
static int convIniciar(int track, double pos, const char *motivo);
static int doadorPossivel(void);
static int doadorFonteServe(void);
static int doadorIniciar(double pos, const char *motivo);
// AUDIO FROM ANOTHER SOURCE (audioext.h, doador_tpk.h): the converter in
// video-only mode is the picture, the donor server serves the master with the
// file's and the donor's audio as renditions. The cv machinery plays it like
// any converted stream (HLS, seeks by the player); `dv` holds what differs.
static struct {
  int ativo;             // the player plays the donor server's master
  int nTv;               // audio tracks the TV listed (= renditions when they match 1:1)
  int menuFeito, avisos; // the menu from the renditions; the donor's failure already said
  unsigned gerVista;     // audioext_offset_geracao applied
  Uint32 mudouEm;        // last CH+/CH- press not applied yet (0 none)
  int chave[MAX_FAIXAS]; // menu entry -> rendition key (DOA_DOADOR(k) or the file's ordinal)
  DoaRendicao r[MAX_FAIXAS];   // the renditions behind the menu entries
  int nR;
  int difFeita;          // audioext_diferenca said for this session
  int autoFeito;         // the sync started for this session (subtitle match, then audio)
  // THE SYNC (owner 17/11): the subtitle match first (doadorleg.c, quick),
  // then the audio match refines inside +-1 s over ~40 s (doa_dopasuj_fino).
  // No subtitle pair: the whole audio match (doa_dopasuj) as before.
  int legEstado;         // 0 not started, 1 running, 2 applied, 3 not possible
  Uint32 finoEm;         // when the refine starts (0 none pending)
  int finoFeito;
  // THE EDIT MAP (owner 18/11, replaces the re-match after every seek): the
  // subtitles scanned once per donor, each stretch where the releases differ
  // with its own offset, applied by the donor server per segment (no seek,
  // no reopen). mapaPode: the subtitle answer is in force in the server (the
  // map is anchored to it); mapaFeito: the map came (or its absence).
  int mapaPode, mapaFeito, mapaN;
  Uint32 trechoProx;     // the next look for a stretch to refine
  int semSeek;           // the offset change pending is an audio refine's: no seek in place (owner 18/11)
  // The offset and speed the player's audio was last asked for with (a seek
  // in place). A change under DOA_SEM_SEEK_MS at the same speed goes into the
  // next segments only (owner 18/11, log 14: applying 5 ms by hand cost a
  // seek in place, a 7.7 s segment and 8.4 s without playback).
  int seekMs, seekPpm;
  // NO AUDIO ASKED (owner 17/11, 4K remux: the TV took video segments and
  // never one audio segment): one retry with the master's form 1, then the
  // audio that played before the pick.
  int variante, semAudioFeito;
  // When the audio server served its first master (doa_pronto): the start
  // checks count from here (owner's log 5: a 17.5 s open made the 15 s check
  // fire with only the master asked for).
  Uint32 prontoEm;
  char conv[256];        // the converter's URL (kept when only the donor changes)
  // TORBOX BURN-IN (owner 26/11/2026): the picture is TorBox's burned stream
  // (tbaudio_tpk.h tba_abrir_video), not the converter's. Its lifecycle is the
  // burned stream's (tb): reopens go through tbUrlPlayer + tbReabrir, and the
  // audio match is off (the subtitle match and the offset work).
  int tb;
} dv;
// The converter's track before the donor took over (a DTS file's converted
// audio): where a failed donor goes back to. -1 = the TV player's own audio.
static int doadorTrackAntes = -1;
// The audio menu's picks (audioext_escolher / _original / _escolher_faixa, a
// backup copy, the placeholder retry): each bumps audioext_pedido_geracao.
static unsigned extPedidoVisto;
static int extReabrirPend;
// Every close of the converter also closes the donor server's session.
static void convFechar(void) {
  dts_tpk_fechar();
  if (dv.ativo) {
    doadorleg_cancelar();
    doa_fechar();
    dv.ativo = 0;
    audioext_tocando_definir(0); audioext_carregando_definir(0);
  }
}
// Audio from another source on TorBox's burned picture (dv.tb): its session
// closes with the burned stream's. The pick stays: `reaplicar` = the next
// picture (the original after burn-in) applies it (extReabrir).
static void tbDoaFechar(int reaplicar) {
  if (!dv.ativo || !dv.tb) return;
  doadorleg_cancelar();
  doa_fechar();
  dv.ativo = 0; dv.tb = 0;
  audioext_tocando_definir(0); audioext_carregando_definir(0);
  if (reaplicar) extReabrirPend = 1;
  printf("[doador] the other source's audio on TorBox's burned picture closed%s\n", reaplicar ? ": applied again on the next picture" : "");
  fflush(stdout);
}
// "It played" for the donor's checks: the converter's flag, or the burned player prepared.
static int dvJaTocou(void) { return dv.tb ? pronto : cv.jaTocou; }
// The file's time for the donor's sync (subtitle match, edit map): on the
// burned picture the player's clock is TorBox's playlist time, behind the
// real picture by tbr_correcao (TorBox's EXTINF are not the real segment
// lengths, tbrelogio.h). The audio itself goes by the real PTS (doador_tpk.c).
double video_pos(void);
static double dvPos(void) { return video_pos() + (dv.tb ? tbr_correcao() : 0.0); }
static void convDesistir(const char *motivo);
static void convVoltar(void);
static int convPossivel(void);
static double posReal(void);
static int faixaRecusada(const MkvFaixa *m);
static const MkvFaixa *mkvTrack(int numero);

__attribute__((visibility("default")))
void nv_tpk_video_registrar(FnAbrir abrir, FnSemArg parar, FnInt pausar, FnInt buscar,
                            FnInt volume, FnRet janela, FnPos pos) {
  hAbrir = abrir; hParar = parar; hPausar = pausar; hBuscar = buscar;
  hVolume = volume; hJanela = janela; hPos = pos;
}

__attribute__((visibility("default")))
void nv_tpk_video_registrar_busca_geracao(FnBuscaGer buscar) { hBuscarGer = buscar; }

__attribute__((visibility("default")))
void nv_tpk_video_registrar_faixas(FnEscolher escolher) { hEscolher = escolher; }

__attribute__((visibility("default")))
void nv_tpk_video_registrar_aspecto(FnAspecto janela) { hAspecto = janela; }

// Opcional como o hAspecto: hosts antigos nao tem o marcador e o getter da
// amostra cai no caminho anterior. O host publica <0 ate a primeira leitura
// real da abertura corrente (zera ao abrir e a cada seek pedido).
__attribute__((visibility("default")))
void nv_tpk_video_registrar_pos_lida(FnPos pos_lida) { hPosLida = pos_lida; }

/* Host (qualquer fio): uma leitura real da posicao. motivo 0 = a consulta de
 * sempre (tocando), 1 = logo depois de um seek, 2 = logo depois da pausa,
 * 3 = a pausa assentou (~300 ms depois). carimboNs = o meio da consulta no
 * Stopwatch do .NET, que no Linux e o CLOCK_MONOTONIC em ns. */
__attribute__((visibility("default")))
void nv_tpk_video_posicao(int ms, int motivo, int consultaMs, long long carimboNs) {
  double agora = monoAgora(), c = (double)carimboNs / 1e9, inc = consultaMs > 0 ? consultaMs / 2000.0 : 0.0;
  if (!ativo || ms < 0) return;
  if (c > agora + 0.05 || c < agora - 10.0) c = agora - inc;   // relogio diferente: o fim menos meia consulta
  pthread_mutex_lock(&amTrava);
  amMed.n++;
  if (consultaMs > 0) { amMed.somaMs += consultaMs; if (consultaMs > amMed.maxMs) amMed.maxMs = consultaMs; }
  /* Consulta que COMECOU antes do ultimo seek (chega depois do EV_BUSCOU, ate
   * 600 ms mais lenta): a posicao e a de antes do salto. Fora — ela tirava o
   * posIncerta com a posicao velha e a legenda da outra cena aparecia. */
  if (c - inc < amBusca) { amMed.fora++; pthread_mutex_unlock(&amTrava); return; }
  am.ms = ms; am.carimbo = c; am.incerteza = inc; am.seq++; am.valido = 1;
  pthread_mutex_unlock(&amTrava);
  if (motivo <= 1) atomic_store(&posIncerta, 0);   // a TV ja disse onde caiu depois do seek
}

/* Position readings since the last call (video.h): how many arrived, how many
 * were dropped as older than the last seek, and the query time. Resets them. */
void video_ass_leituras(int *n, int *fora, long *somaMs, int *maxMs) {
  pthread_mutex_lock(&amTrava);
  *n = amMed.n; *fora = amMed.fora; *somaMs = amMed.somaMs; *maxMs = amMed.maxMs;
  memset(&amMed, 0, sizeof amMed);
  pthread_mutex_unlock(&amTrava);
}

void video_escolher_audio(int i);

static int convPossivel(void);
static int faixasDaTv(void);
static void montarListaQueimada(void);
static int listaDoArquivo(VideoFaixa *a, int *na, VideoFaixa *l, int *nl);
// A ORDEM DO AUDIO (audioescolha.h) sobre a lista do menu: as faixas que a TV
// toca e as DTS/TrueHD do arquivo que o menu acrescenta (acrescentarRecusadas;
// escolhida, converte). Sem escolha da regra, fica a do arquivo.
static void escolherAudioPreferido(void) {
  AudioCand c[MAX_FAIXAS];
  int i, o, k;
  // Convertendo, a lista e a do arquivo e a faixa ja foi escolhida.
  if (cv.ativo || nAudio < 1) return;
  for (i = 0; i < nAudio; i++) {
    const VideoFaixa *f = &faixaAudio[i];
    c[i].idioma = f->idioma; c[i].codec = f->codec; c[i].rotulo = f->rotulo; c[i].canais = f->canais;
    c[i].dts = f->numero < 0 || audioesc_dts_truehd(f->codec, f->rotulo);
    c[i].pode = f->numero >= 0 || convPossivel();
    c[i].numero = video_audio_numero_memoria(f);
  }
  k = audioesc_escolher(c, nAudio, &o);
  if (k >= 0 && k == audioAtual) {
    // A prova de que a ordem rodou mesmo quando nada muda (BD T3: a TV esconde
    // o DTS japones e a faixa 0 dela ja e o FLAC ingles).
    printf("[video] audio pela ordem (%s): fica %s (faixa %d de %d; a TV listou %d)\n", audioesc_origem_nome(o),
           faixaAudio[k].rotulo, k + 1, nAudio, faixasDaTv());
    fflush(stdout);
  }
  if (k < 0 || k == audioAtual) return;
  printf("[video] audio pela ordem (%s): %s (faixa %d de %d)%s\n", audioesc_origem_nome(o), faixaAudio[k].rotulo,
         k + 1, nAudio, faixaAudio[k].numero < 0 ? ", DTS/TrueHD: converte" : "");
  fflush(stdout);
  video_escolher_audio(k);
}

// Host, fio principal, depois do prepare: uma chamada por faixa (tipo 0 =
// audio, 1 = legenda) e no fim nv_tpk_video_faixas_fim. O contador so sobe no
// fim, com a lista inteira escrita: o app nunca le faixa pela metade.
static VideoFaixa novasA[MAX_FAIXAS], novasL[MAX_FAIXAS];
static pthread_mutex_t infoTrava = PTHREAD_MUTEX_INITIALIZER;
static VideoInfo infoTpk;
void video_informacoes(VideoInfo *s) {
  pthread_mutex_lock(&infoTrava); *s = infoTpk; pthread_mutex_unlock(&infoTrava);
}
static int nNovasA, nNovasL;
__attribute__((visibility("default")))
void nv_tpk_video_faixa(int tipo, int idx, const char *lingua) {
  VideoFaixa *f;
  const char *l = lingua ? lingua : "";
  // Extended host metadata shares the existing string bridge, no new ABI entry.
  if (tipo == 2) {
    pthread_mutex_lock(&infoTrava);
    snprintf(infoTpk.codec, sizeof infoTpk.codec, "%s", l);
    pthread_mutex_unlock(&infoTrava);
    return;
  }
  // Lista tardia depois de sair (como nv_tpk_video_evento): as faixas sao do
  // player que ja fechou. O codec (tipo 2) acima fica — e so o informativo do
  // ultimo fluxo e video_tocar o zera na proxima abertura.
  if (!ativo) return;
  if (tipo == 3) {
    for (int i = 0; i < nNovasA; i++) if (novasA[i].numero == idx)
      sscanf(l, "%d|%23s", &novasA[i].canais, novasA[i].codec);
    return;
  }
  if (tipo == 0) { if (nNovasA >= MAX_FAIXAS) return; f = &novasA[nNovasA++]; }
  else           { if (nNovasL >= MAX_FAIXAS) return; f = &novasL[nNovasL++]; }
  memset(f, 0, sizeof *f);
  printf("[video] tpk faixa %s%d idioma=%s\n", tipo ? "L" : "A", idx, l[0] ? l : "-");
  f->numero = idx;
  f->ordinalMkv = tipo ? idx : -1;
  if (strcmp(l, "und") && strcmp(l, "unknown")) snprintf(f->idioma, sizeof f->idioma, "%s", l);
  if (f->idioma[0]) snprintf(f->rotulo, sizeof f->rotulo, "%s", i18n(ling_nome(f->idioma)));
  else snprintf(f->rotulo, sizeof f->rotulo, "%s %d", i18n(tipo ? "Legenda" : "Áudio"),
                tipo ? nNovasL : nNovasA);
}
__attribute__((visibility("default")))
void nv_tpk_video_faixas_fim(int selAudio, int selLeg) {
  // Segunda leitura (o host rele o audio com o video ja tocando, #165): so o
  // audio muda; a legenda que o app ja escolheu fica.
  int releitura = (nAudio || nLeg) && !nNovasL && nLeg;
  // Depois de sair: a lista e do player que ja fechou; nao repovoa o menu nem
  // dispara a ordem do audio (video_parar ja zerou tudo).
  if (!ativo) { nNovasA = nNovasL = 0; return; }
  // TorBox's burned stream: its own list (one audio, no subtitles) is not the
  // menu; the file's tracks stay, with the burned one chosen.
  if (tb.ativo && mkvN > 0) {
    if (dv.ativo && dv.tb) {
      dv.nTv = nNovasA;
      printf("[doador] the TV player lists %d audio track(s) for the other source's master on the burned picture\n", nNovasA);
    } else if (tb.tba) {
      tb.hostA = nNovasA;
      atomic_store(&tbAudioDiagPrep, 1);
      printf("[tbaudio] the TV player lists %d audio track(s) for Nuvio's stream (renditions offered: %d)%s\n", nNovasA,
             tba_n_rendicoes(), nNovasA != tba_n_rendicoes() ?
             ": an audio change reopens the stream" : "");
    }
    printf("[tbburn] TorBox's stream lists %d audio, %d subtitle(s); the menu keeps the file's tracks\n", nNovasA, nNovasL);
    nNovasA = nNovasL = 0; faixasLidas = 1; faixasEm = SDL_GetTicks(); reconFaixasPend = 0; faixasNovas = 0;
    montarListaQueimada();
    return;
  }
  memcpy(faixaAudio, novasA, (size_t)nNovasA * sizeof *novasA);   // so as preenchidas
  audioAtual = selAudio >= 0 ? selAudio : 0;
  if (!releitura) {
    memcpy(faixaLeg, novasL, (size_t)nNovasL * sizeof *novasL);
    legAtual = -1;   // a TV ate pode ter uma escolhida; quem liga e o app (faixas.c)
    nLeg = nNovasL;
  }
  (void)selLeg;
  nAudio = nNovasA;
  nNovasA = nNovasL = 0;
  faixasNovas = 1;   // video_bombear reaplica o cabecalho do MKV, se ja lido
  faixasLidas = 1;
  faixasEm = SDL_GetTicks();
  audioLogado = 0; audioNaoSup = 0;   // o host rele o audio em 2 s (#165): decide de novo
  cv.recusadas = 0;                   // lista nova: as DTS/TrueHD do menu voltam no proximo bombear
  printf("[video] faixas: %d audio, %d legenda%s\n", nAudio, nLeg, cv.ativo ? " (fluxo convertido)" : "");
  fflush(stdout);
  // Convertido: a lista que vale e a do arquivo (sondaMkv a monta); a do player
  // e so a faixa AC3 que ele recebe.
  if (cv.ativo) { if (dv.ativo) dv.nTv = nAudio; reconFaixasPend = 0; return; }
  // Recarregar de reconexao: as faixas que a pessoa tinha, e nao a preferencia.
  // Sem audio ainda (o host rele em 2 s, #165), o audio fica para a releitura.
  if (reconFaixasPend) {
    if (legOcultas() && mkvN > 0) legendasDoArquivo();
    else if (!releitura && reconLeg >= 0 && reconLeg < nLeg) video_escolher_legenda(reconLeg);
    if (nAudio > 0) {
      reconFaixasPend = 0;
      if (reconAudio > 0 && reconAudio < nAudio) video_escolher_audio(reconAudio);
    }
    printf("[video] reconexao: faixas devolvidas (audio %d, legenda %d)\n", reconAudio, reconLeg);
    fflush(stdout);
    return;
  }
  // Com o cabecalho do MKV lido, a ordem roda em sondaMkv, com os rotulos dele e
  // as DTS/TrueHD do arquivo no menu; sem ele, ja, so com o que a TV listou.
  if (mkvN == 0) escolherAudioPreferido();
}

// Host: texto da legenda embutida escolhida, valido por `durMs`.
__attribute__((visibility("default")))
void nv_tpk_video_legenda(const char *texto, int durMs) {
  int primeiroSessao = 0, primeiroEnv = 0, faixa = -1, chars = texto ? (int)strlen(texto) : 0;
  Uint32 agora = SDL_GetTicks(), desdeEnv = 0, desdeAbriu = 0;
  // The player emits an empty cue right after the write; it must not consume
  // the one-shot evidence line, or the log says "0 chars" and nothing more.
  int temTexto = chars > 0;
  if (!travaLeg) return;
  SDL_LockMutex(travaLeg);
    // O cue que chega DURANTE a escrita (bloqueado) e da faixa velha: nao prova
  // a nova.
  if (temTexto && !legCueSessao) { legCueSessao = 1; primeiroSessao = 1; desdeAbriu = agora - legAbriuEm; }
  if (temTexto && legEnvAtivo && !legCueEnv && !legCuesBloqueados) {
    legCueEnv = 1; primeiroEnv = 1; desdeEnv = agora - legEnvEm; faixa = legEnvFaixa;
  }
  SDL_UnlockMutex(travaLeg);
  if (primeiroEnv)
    printf("[video] tpk: first subtitle cue after %u ms, %d chars (track=%d, dur %d ms)\n",
           (unsigned)desdeEnv, chars, faixa, durMs);
  else if (primeiroSessao)
    printf("[video] tpk: first subtitle cue of the session %u ms after open, %d chars (no track written)\n",
           (unsigned)desdeAbriu, chars);
  if (primeiroEnv || primeiroSessao) fflush(stdout);
  SDL_LockMutex(travaLeg);
  if (legCuesBloqueados) { SDL_UnlockMutex(travaLeg); return; }
  snprintf(legTexto, sizeof legTexto, "%s", texto ? texto : "");
  legAte = SDL_GetTicks() + (Uint32)(durMs > 0 ? durMs : 3000);
  SDL_UnlockMutex(travaLeg);
}

enum { EV_PRONTO = 1, EV_TOCANDO = 2, EV_PAUSADO = 3, EV_FIM = 4, EV_ERRO = 5,
       EV_TAMANHO = 6, EV_BUFFER = 7, EV_VELOCIDADE = 8,
       EV_PRESO = 9, EV_CONSULTA_LENTA = 10, EV_BUSCOU = 11, EV_BUSCA_FALHOU = 12,
       EV_RETOMADA = 14, EV_INICIO = 15 };   // 13 = fps/bitrate do StreamInfo

// SEEK QUE A TV RECUSA NUM MKV DE INDICE ESCONDIDO (mkvfix.h). `hostUrl` e o
// que o player recebeu de verdade (link do CDN, do addon ou do TorBox): e ele
// que a sonda le, sem ir ao addon de novo.
static char hostUrl[sizeof urlAtual], hostCab[sizeof cabecalhos];
static struct {
  int sondou;            // a sonda deste arquivo ja saiu
  int ativo;             // o player le pelo servidor local
  int pend; double pendAlvo; Uint32 pendEm;
  unsigned pendGer;   // seek pedido com a sonda em curso
  int avisou;            // "nao da para buscar" ja foi dito nesta fonte
  // Legendas de texto escondidas da TV (mkvfix.h): a abertura espera a sonda
  // quando o cabecalho ja mostrou ASS/SSA; senao, uma reabertura cedo.
  int esperando, esperaFallback; Uint32 esperaDesde;
  int reabriuLeg;
  int relayTentou;
  Uint32 ligouEm;        // ultima reabertura pelo servidor local (mfLigar)
  /* The last seek asked (owner 23/11/2026, log 11): the early reopen for the
   * hidden tracks came right after the resume seek, before it landed, and
   * reopened at posReal() = 0.0 - every resume restarted the episode. */
  double buscaAlvo; Uint32 buscaEm;   // buscaEm 0 = none
} mf;
// A reconexao em curso comecou com a sonda do mkvfix no ar (ou logo depois de
// reabrir pelo servidor local): nao e rede, e o arquivo sendo preparado.
static int reconPreparo;
static char mfEspUrl[sizeof urlAtual], mfEspCab[sizeof cabecalhos];
static int mfEsperarAntes(const char *url, const char *cab);
static int modoAss(void);   // mkvfix.h: Hidden / Void for this TV (below, next to tizenMaior)
static atomic_int mfRecusas;   // EV_BUSCA_FALHOU (fio do host)
static atomic_int mfAviso;     // video_tpk_aviso_busca consome
static atomic_uint buscaFalhas;  // EV_BUSCA_FALHOU, so cresce (player.c: seek em voo)
// OPEN AT THE SAVED POINT (owner 18/11; the host part is #resume's seek in
// Ready). player.c gives the point with the open (video_tocar_retomada). The
// session's first open to the host carries "X-Nuvio-Start: ms": the host seeks
// before Start and answers EV_INICIO, so a resume no longer plays the start
// first (TorBox's burned stream: segment 0, then the target segment). Not for
// the DTS/TrueHD converter, nor a percent with the file's length unknown: the
// app seeks after ready as before. estado: 0 waiting, 1 the host started at the
// point, -1 the app seeks after ready (video_retomada_inicial_estado).
static struct { double seg, pct; int estado, enviado, ms, armado; } ini = { 0, 0, -1, 0, 0, 0 }, iniProx;
static atomic_int iniHostFim, iniHostMs;
static int iniPontoMs(void) {
  double p;
  if (ini.estado != 0 || ini.enviado || retCab || cv.ativo) return 0;
  p = ini.seg > 1.0 ? ini.seg : ini.pct > 0 && mkvDurArq > 0 ? mkvDurArq * ini.pct / 100.0 : 0.0;
  return p > 1.0 ? (int)(p * 1000.0) : 0;
}
// Where the host starts the next open, in ms (0 = the start of the stream).
// O ponto vai junto: o host busca antes do Start. Progressivo convertido ja
// nasce no alvo (?t=), entao 0 = sem seek, so o "nascer pausado".
static int hostPontoMs(void) {
  if (!retCab) return iniPontoMs();
  return cv.ativo && cv.prog ? 0 : retAlvo > 1.0 ? (int)(retAlvo * 1000.0) : 0;
}
// Toda abertura no host passa aqui. Na reabertura da volta (retCab) leva o
// pseudo-cabecalho que o host transforma em Muted antes do Prepare (Video.cs);
// ele nunca vai para a rede. A primeira abertura de uma retomada leva o ponto
// (X-Nuvio-Start, acima).
static void hostAbrir(const char *url, const char *cab) {
  char c[sizeof cabecalhos + 48];
  int ms;
  if (!retCab) {
    if (ini.estado == 0 && !ini.enviado) {
      ms = iniPontoMs();
      if (ms > 0) {
        ini.enviado = 1; ini.ms = ms;
        atomic_store(&iniHostFim, 0); atomic_store(&iniHostMs, -1);
        printf("[video] saved point %.1f s goes with the open (%s): the host seeks before Start\n", ms / 1000.0,
               tb.ativo ? "TorBox's burned stream" : mf.ativo ? "through the local fix" : "the source");
        fflush(stdout);
        snprintf(c, sizeof c, "%s%sX-Nuvio-Start: %d", cab ? cab : "", cab && *cab ? "\n" : "", ms);
        hostAbrirGer(url, c);
        return;
      }
      ini.estado = -1;
      printf("[video] saved point: the app seeks after ready (%s)\n",
             cv.ativo ? "converted DTS/TrueHD stream" : ini.seg <= 1.0 && ini.pct > 0 ? "a percent, the file's length not known yet" : "no point");
      fflush(stdout);
    }
    hostAbrirGer(url, cab);
    return;
  }
  ms = hostPontoMs();
  retHost = 1;
  atomic_store(&retHostFim, 0); atomic_store(&retHostMs, -1);
  snprintf(c, sizeof c, "%s%sX-Nuvio-Resume: %d,%d", cab ? cab : "", cab && *cab ? "\n" : "", ms, !retQuerTocar);
  hostAbrirGer(url, c);
}

static void abrirHost(const char *url, const char *cab) {
  char seguros[sizeof cabecalhos];
  const char *orig = strstr(urlAtual, "://"), *dest = url ? strstr(url, "://") : NULL;
  size_t no = orig ? (size_t)(orig + 3 - urlAtual) + strcspn(orig + 3, "/?#") : 0;
  size_t nd = dest ? (size_t)(dest + 3 - url) + strcspn(dest + 3, "/?#") : 0;
  // Across origins, forward only transport preferences, never source secrets.
  if (cab && *cab && (!no || no != nd || strncasecmp(urlAtual, url, no))) {
    size_t used = 0;
    seguros[0] = 0;
    for (const char *p = cab; *p;) {
      size_t n = strcspn(p, "\r\n");
      if (!strncasecmp(p, "User-Agent:", 11) || !strncasecmp(p, "Accept:", 7) ||
          !strncasecmp(p, "Accept-Language:", 16)) {
        if (n + 1 < sizeof seguros - used) {
          memcpy(seguros + used, p, n); used += n;
          seguros[used++] = '\n'; seguros[used] = 0;
        }
      }
      p += n; while (*p == '\r' || *p == '\n') p++;
    }
    cab = seguros;
  }
  if (!mkvfix_e_url(url)) {
    snprintf(hostUrl, sizeof hostUrl, "%s", url ? url : "");
    snprintf(hostCab, sizeof hostCab, "%s", cab ? cab : "");
  }
  if (mfEsperarAntes(url, cab)) return;   // mfBombear abre quando a sonda responder
  // The burned stream: the subtitle clock is anchored at 0 (opened at 0, then
  // the seek after ready lands it; as on 16/11). The reopen after Home/sleep
  // starts at its point (retCab): anchored there (7f26ac3e9).
  if (tb.ativo && url && !strcmp(url, tb.url)) {
    /* Never at the saved point (owner 24/11/2026, back to 16/11): it opens at
     * 0 and the seek after ready lands it. */
    if (!retCab && ini.estado == 0 && !ini.enviado) {
      ini.estado = -1;
      printf("[video] saved point: the app seeks after ready (TorBox's burned stream opens at 0)\n");
      fflush(stdout);
    }
    tbr_ancorar(retCab ? hostPontoMs() / 1000.0 : 0);
  }
  hostAbrir(nv_media_url(url), cab);
}

__attribute__((visibility("default")))
void nv_tpk_video_evento(int tipo, int a, int b) {
  if (!ativo) return; // evento tardio depois de sair
  // Suspensa: o player desta sessao foi parado pelo host; o que chegar (ate o
  // erro -3 de um Dispose recusado) e dele. A reabertura tenta o Dispose de novo.
  if (suspenso || retDesistiu) {
    printf("[fundo] host event %d (%d, %d) ignored: session %s\n", tipo, a, b, suspenso ? "suspended" : "given up");
    fflush(stdout);
    return;
  }
  if ((tipo == EV_TOCANDO && !tocando) || tipo == EV_PAUSADO ||
      (tipo == EV_BUFFER && bufferando != (a < 100)))
    atomic_store(&vigiaReiniciar, 1);
  // #728: o prazo das legendas limpa a marca para -2, mas o host tem ate 15 s
  // para confirmar — o rearme devolve o ack atrasado DA OPERACAO CORRENTE ao
  // CAS que confirma igual a um ack dentro do prazo. E o alvo em ms nao
  // nomeia a operacao: o host serializa as buscas, guarda so o ultimo pedido
  // pendente e emite o ack da operacao EM ANDAMENTO antes de o assumir
  // (tizen-tpk/Video.cs:699-745). Por isso a geracao vai e volta: o host diz
  // no `b` qual operacao executou, e so o ack da geracao mais recente enviada
  // ao host confirma — superada e ignorada mesmo com alvo igual. Classificacao
  // e transicao (rearme -2->alvo + CAS alvo->-1) na MESMA trava: o prazo das
  // legendas e um seek novo ao mesmo alvo nao entram na janela. Host antigo,
  // sem a geracao no ack, cai na decisao da r3 por buscaGerFio/buscaFioMs.
  if (tipo == EV_BUSCOU && a >= 0) {
#ifdef NV_TEST_TPK_ACK
    tpk_teste_ack_ponto();
#endif
    int corrente = 0;
    pthread_mutex_lock(&buscaGerTrava);
    if (hBuscarGer) {
      corrente = b != 0 && (unsigned)b == buscaGerHost && (unsigned)b == buscaGer &&
                 a == atomic_load(&buscaUltimoMs);
      // O seek exato da volta (#781) chega sem geracao: vale se ainda e o
      // ultimo pedido armado (o mesmo alvo e nenhum buscaArmar depois).
      if (!corrente && b == 0 && a >= 0 && a == atomic_load(&retExatoMs) &&
          a == atomic_load(&buscaUltimoMs))
        corrente = 1;
      if (corrente) { buscaGerHost = 0; atomic_store(&retExatoMs, -1); }
    } else if (buscaGerFio && a == buscaFioMs) {
      corrente = buscaGerFio == buscaGer;
      if (corrente) buscaGerFio = 0;
      else { buscaGerFio = buscaGer; buscaFioMs = atomic_load(&buscaUltimoMs); }
    }
    if (corrente) {
      int liberado = -2, alvo = a;
      atomic_compare_exchange_strong(&buscaAlvoMs, &liberado, a);
      if (atomic_compare_exchange_strong(&buscaAlvoMs, &alvo, -1))
        atomic_store(&legSeekChegou, 1);
    }
    pthread_mutex_unlock(&buscaGerTrava);
#ifdef NV_TEST_TPK_ACK
    tpk_teste_pos_ack_ponto();
#endif
    if (!corrente) { b = a; a = -3; }   // o alvo descartado fica no log, no b vazio
    else { b = a; a = -1; }             // confirmado na trava: o CAS do caso vira no-op
  }
  switch (tipo) {
    case EV_PRESO: { // -1 = ultimo relogio; GetState nao apaga alvo de seek.
      int vazio = -2;
      if (a >= 0) atomic_store(&playerPreso, a);
      else atomic_compare_exchange_strong(&playerPreso, &vazio, -1);
      break;
    }
    case EV_BUSCOU:
      { int alvo = a;   // the CAS writes the current value back into alvo on failure
        if (atomic_compare_exchange_strong(&buscaAlvoMs, &alvo, -1)) {
          atomic_store(&legSeekChegou, 1);
          // #710: o ack confirma o alvo enviado. Um seek do usuario para outro
          // ponto (ex.: 0 s durante a recuperacao em 12 s) invalida a posicao
          // mantida; o relogio passa a seguir o host.
          if (alvo >= 1000 || (posReconLeg >= 0.0 && alvo != (int)(posReconLeg * 1000.0)))
            posReconLeg = -1.0;
        } }
      // O host so sabe o ALVO aqui; onde a TV caiu chega pela proxima leitura.
      pthread_mutex_lock(&amTrava); amBusca = monoAgora(); pthread_mutex_unlock(&amTrava);
      atomic_store(&incertaTick, SDL_GetTicks() | 1u);
      atomic_store(&posIncerta, 1);
      atomic_store(&tbAudioDiagBusca, SDL_GetTicks() | 1u);
      if (tb.ativo && tb.tba) tba_marcar_busca();
      break;
    case EV_CONSULTA_LENTA: atomic_store(&consultaLentaEm, SDL_GetTicks() | 1u); break;
    case EV_PRONTO:  durMs = a; pronto = 1; break;
    case EV_TOCANDO: tocando = 1; bufferando = 0; atomic_store(&pausaAck, 0); break;
    case EV_PAUSADO: tocando = 0; atomic_store(&pausaAck, a == 1); break;
    case EV_INICIO:   // the open at the saved point: where the host seeked before Start (-1 none)
      atomic_store(&iniHostMs, a); atomic_store(&iniHostFim, 1);
      if (a >= 0) {   // like a seek: where the TV landed comes with the next reading
        pthread_mutex_lock(&amTrava); amBusca = monoAgora(); pthread_mutex_unlock(&amTrava);
        atomic_store(&incertaTick, SDL_GetTicks() | 1u);
        atomic_store(&posIncerta, 1);
      }
      break;
    case EV_RETOMADA:
      atomic_store(&retHostMs, a); atomic_store(&retHostPausado, b); atomic_store(&retHostFim, 1);
      break;
    case EV_FIM:     // O evento nao carrega sessao: ate o host trocar no
                     // hAbrir, um EOF publicado e o da sessao que encerrou —
                     // entrega-lo na reabertura nova apagava a capa e a busca
                     // dela antes do primeiro bombeamento.
                     if (atomic_load(&hostSessao) == atomic_load(&hostProx))
                       atomic_store(&terminou, 1);
                     else atomic_store(&fimSessaoVelha, 1);
                     tocando = 0;
                     // O seek/reabertura solta no video_bombear: este callback
                     // roda no fio "Nuvio video" do host e cv./mf./reconBuscarMs
                     // sao do fio do app (video_tpk_capa, video_busca_em_voo).
                     break;
    // Sem `falhou` aqui: o video_bombear decide entre reconectar e desistir.
    case EV_ERRO:    atomic_store(&erroDetalhe, (unsigned)a);
                     atomic_store(&temErroDetalhe, 1);
                     reconErroCod = a; reconErroPend = 1; tocando = 0; atomic_store(&pausaAck, 0);
                     farolprod_erro(FP_TIZEN_TPK, NULL, a, 0);
                     printf("[video] tpk: player error 0x%08x (%d)\n", (unsigned)a, b); break;
    case 13: // output fps / video bitrate from StreamInfo, on the session worker
      pthread_mutex_lock(&infoTrava); infoTpk.fps = a > 0 ? a : 0; infoTpk.kbps = b > 0 ? b / 1000 : 0;
      pthread_mutex_unlock(&infoTrava); break;
    case EV_TAMANHO: largura = a; altura = b; break;
    case EV_BUFFER:
      bufPct = a < 0 ? 0 : a > 100 ? 100 : a;
      if (a < 100 && !bufferando) { bufferando = 1; bufferDesde = SDL_GetTicks(); }
      else if (a >= 100) bufferando = 0;
      break;
    case EV_BUSCA_FALHOU: {
      atomic_fetch_add(&mfRecusas, 1); atomic_fetch_add(&buscaFalhas, 1u);
      // Com a geracao no evento, a falha aposenta a operacao que falhou: a
      // marca do pedido mais recente volta a -2 sem esperar o prazo das
      // legendas, e o proximo pedido nao herda nem e bloqueado pela falha.
      // Falha de operacao superada so conta — quem manda e a mais recente.
      if (hBuscarGer && b != 0) {
        pthread_mutex_lock(&buscaGerTrava);
        if ((unsigned)b == buscaGerHost && (unsigned)b == buscaGer) {
          buscaGerHost = 0;
          int armado = atomic_load(&buscaUltimoMs);
          atomic_compare_exchange_strong(&buscaAlvoMs, &armado, -2);
          // A falha aposenta tambem a reabertura que esperava o ack desta
          // geracao (o vigia consome no fio do app): pausada, ela nunca
          // veria o -1 do pouso e prendia capa e busca ate o teto de 60 s.
          atomic_store(&buscaFalhouGer, (unsigned)b);
        }
        pthread_mutex_unlock(&buscaGerTrava);
      } else {
        // Sem a geracao no evento (host sem o registro): a falha encerra o
        // voo do MESMO alvo (CAS, como no EV_BUSCOU) — um seek mais novo ja
        // armado por cima nao e desarmado pela falha do anterior. O par
        // buscaGerFio/buscaFioMs anda no MESMO criterio do ack acima: so se
        // ainda aponta para o alvo recusado — zerado quando a falha era do
        // ultimo pedido, avancado para o pendente que o host assume em
        // seguida. Sem isto o ack do seek seguinte caia na comparacao com o
        // alvo morto, virava EV_BUSCOU descartado e a amostra do farol ficava
        // presa no voo novo (video_busca_em_voo seguia armado).
        pthread_mutex_lock(&buscaGerTrava);
        if (buscaGerFio && a == buscaFioMs) {
          if (buscaGerFio == buscaGer) buscaGerFio = 0;
          else { buscaGerFio = buscaGer; buscaFioMs = atomic_load(&buscaUltimoMs); }
        }
        atomic_compare_exchange_strong(&buscaAlvoMs, &a, -1);
        pthread_mutex_unlock(&buscaGerTrava);
      }
      break;
    }
    case EV_VELOCIDADE:
      vel_log(a, b ? "plataforma ok" : "plataforma recusou");
      if (!b) { velRecusada = 1; velPedida = 100; }
      break;
    default: break;
  }
  if (tipo != EV_BUFFER) { printf("[video] tpk evento %d (%d, %d)\n", tipo, a, b); fflush(stdout); }
  // While another source's audio starts (until it plays), the TV player's
  // buffering too, in 25 % steps (owner's log 6: 4K donors that never asked
  // for audio; what the player did meanwhile).
  else if (dv.ativo && doa_pedidos_audio() == 0) {
    static int ultimo = -1;
    int passo = (a < 0 ? 0 : a > 100 ? 100 : a) / 25;
    if (passo != ultimo) { ultimo = passo; printf("[doador] TV player buffering %d%% (no audio segment asked yet)\n", a); fflush(stdout); }
  }
}

static void legendaLimpar(int bloquear) {
  if (!travaLeg) return;
  SDL_LockMutex(travaLeg);
  legTexto[0] = 0; legAte = 0; legCuesBloqueados = bloquear;
  SDL_UnlockMutex(travaLeg);
}
// #269: marca a escrita da faixa `i` no player (ou -1 = nenhuma), para o
// diagnostico do primeiro cue / do silencio de 60 s.
static void legendaMarcarEnvio(int i) {
  if (!travaLeg) return;
  SDL_LockMutex(travaLeg);
  legEnvAtivo = i >= 0; legEnvEm = SDL_GetTicks();
  legEnvFaixa = i; legCueEnv = 0;
  SDL_UnlockMutex(travaLeg);
  legSemCueMs = 0; legSemCueLogado = 0;
}
static void legendaEnviar(int i) {
  // Discard the cached old cue and callbacks during the host write. The host
  // callback has no track/session identity; late cues after dispatch cannot
  // be identified here and still require the host's track switch to work.
  legendaLimpar(1);
  legendaMarcarEnvio(i);
  if (hEscolher) hEscolher(1, faixaLeg[i].numero);
  legEscrito = i;
  legendaLimpar(0);
}

// #269: escrita feita, video TOCANDO ha 60 s e nenhum cue do player: o
// SubtitleUpdated nao entrega esta faixa nesta TV. Uma linha por escrita, com
// o codec do cabecalho do MKV (o player nao expoe codec de legenda: a
// SubtitleTrackInfo do Tizen.Multimedia so tem GetCount/GetLanguageCode/
// Selected). Conta tempo de reproducao, nao de relogio: pausa e buffer nao
// valem como silencio.
static void legendaVigiarSilencio(Uint32 agora) {
  int env, cue, faixa, l = legAtual;
  Uint32 dt = legBombeouEm ? agora - legBombeouEm : 0;
  legBombeouEm = agora;
  if (!travaLeg || legSemCueLogado || l < 0) return;
  SDL_LockMutex(travaLeg);
  env = legEnvAtivo; cue = legCueEnv; faixa = legEnvFaixa;
  SDL_UnlockMutex(travaLeg);
  if (!env || cue || faixa != l) return;
  if (tocando && !bufferando && dt < 1000u) legSemCueMs += dt;
  if (legSemCueMs < LEG_SEM_CUE_MS) return;
  legSemCueLogado = 1;
  printf("[video] tpk: no subtitle cue in %u s (track=%d, lang=%s, codec=%s, mkv probe=%d)\n",
         LEG_SEM_CUE_MS / 1000u, faixa, faixaLeg[l].idioma[0] ? faixaLeg[l].idioma : "-",
         faixaLeg[l].codec[0] ? faixaLeg[l].codec : "unknown", mkvEstado);
  fflush(stdout);
}

// The audio menu's track list for another version (hold OK): the donor
// server reads the version's header (blocking; audioext runs it in a thread).
static int extSondaFaixas(const char *url, const char *cab, AudioExtFaixa *out, int max) {
  DoaSonda t[AUDIOEXT_FAIXAS_MAX];
  int n = doa_sondar(url, cab, t, max < AUDIOEXT_FAIXAS_MAX ? max : AUDIOEXT_FAIXAS_MAX), i;
  for (i = 0; i < n; i++) {
    memset(&out[i], 0, sizeof out[i]);
    out[i].stream = t[i].si; out[i].canais = t[i].canais;
    snprintf(out[i].codec, sizeof out[i].codec, "%s", t[i].codec);
    snprintf(out[i].idioma, sizeof out[i].idioma, "%s", t[i].lingua);
    snprintf(out[i].titulo, sizeof out[i].titulo, "%s", t[i].titulo);
  }
  return n;
}
int  video_iniciar(void) {
  if (!travaLeg) travaLeg = SDL_CreateMutex();
  if (doa_disponivel()) audioext_definir_sonda(extSondaFaixas);
  // #269: legenda de texto simples do MKV pelo overlay (ver faixas.c).
  mkvass_aceitar_texto(1);
  mkvass_aceitar_imagem(1);
  return hAbrir != NULL;
}
int  video_iniciar_auto(void) { if (doa_disponivel()) audioext_definir_sonda(extSondaFaixas); return hAbrir != NULL; }
int  video_registro_negado(void) { return 0; }

// LINK DO CDN (cdnlink.h). O player recebe o endereco final no CDN em vez do
// link do addon (o MediaFusion leva 2-4 s no primeiro pedido e o player desiste
// em ~3 s). urlAtual segue sendo o link do addon: conversor, legendas, sonda do
// MKV e o resto leem dele. Sem ganchos (testes) nada disto roda.
static CdnlinkGanchos cdnG;
static struct {
  int pend;          // resolvendo num fio: o hAbrir espera (cdnBombear)
  unsigned ger;      // pedido em curso
  Uint32 pediuEm;
  int usado;         // o player desta sessao recebeu o link do CDN
  Uint32 em;         // quando esse link foi resolvido (relogio SDL)
  int avisouVelho;
  int arquivo, usenet, item, file;
} cdn;
static atomic_uint cdnGer, cdnFeitoGer;
static pthread_mutex_t cdnTrava = PTHREAD_MUTEX_INITIALIZER;
static char cdnFinal[NV_MEDIA_URL_MAX];
static int cdnOk;
typedef struct { char orig[NV_MEDIA_URL_MAX]; char cab[2048]; unsigned ger; int arquivo, usenet, item, file; } CdnPedido;

void video_tpk_cdn_arquivo(const char *url, int usenet, int item, int file) {
  if (!ativo || !url || strcmp(url, urlAtual) || item <= 0 || file < 0) return;
  cdn.arquivo = 1; cdn.usenet = usenet; cdn.item = item; cdn.file = file;
  mkvfix_arquivo_atualizar(hostUrl, usenet, item, file);
  cdn.usado = 1; cdn.em = SDL_GetTicks();
  tbburn_ids(url, usenet, item, file);
}

__attribute__((visibility("default")))
void video_tpk_cdn_ganchos(const CdnlinkGanchos *g) {
  if (g) cdnG = *g; else memset(&cdnG, 0, sizeof cdnG);
}

static void *fioCdn(void *arg) {
  CdnPedido *p = arg;
  char fim[sizeof cdnFinal];
  int ok = p->arquivo ? debrid_tb_link(p->usenet, p->item, p->file, fim, sizeof fim) :
                       cdnG.resolver(p->orig, p->cab, CDNLINK_PRAZO_S, fim, sizeof fim, NULL);
  pthread_mutex_lock(&cdnTrava);
  if (atomic_load(&cdnGer) == p->ger) {
    cdnOk = ok;
    if (ok) memcpy(cdnFinal, fim, strlen(fim) + 1); else cdnFinal[0] = 0;
    atomic_store(&cdnFeitoGer, p->ger);
  }
  pthread_mutex_unlock(&cdnTrava);
  free(p);
  return NULL;
}

// Idade do link do CDN em uso, em ms (0 sem link do CDN).
static Uint32 cdnIdade(void) { return cdn.usado ? SDL_GetTicks() - cdn.em : 0; }
// O link do CDN do player ja passou da validade (cdnlink_validade_ms): toda
// conexao nova dele (seek, retomar) arrisca o link vencido.
static int cdnVelho(void) {
  return cdn.usado && !cv.ativo && !mf.ativo && cdnG.validade_ms && cdnIdade() > cdnG.validade_ms();
}

// Abre urlAtual pelo CDN. 1 = cuidou da abertura (ja abriu com o link da
// verificacao, ou o fio esta resolvendo e cdnBombear abre); 0 = abrir o link
// do addon como sempre.
static int cdnAbrir(void) {
  char fim[sizeof cdnFinal];
  unsigned idade = 0;
  CdnPedido *p;
  pthread_t t;
  cdn.pend = 0; cdn.usado = 0; cdn.avisouVelho = 0;
  atomic_fetch_add(&cdnGer, 1);
  // So filme/episodio (reconPermitida = !canal) e so link http(s) de fora.
  if (!reconPermitida || (!cdn.arquivo &&
      (!cdnG.resolver || !cdnG.origem_ok || !cdnG.origem_ok(urlAtual)))) return 0;
  if (!cdn.arquivo && cdnG.recente && cdnG.recente(urlAtual, cabecalhos, CDNLINK_REUSO_MS, fim, sizeof fim, &idade)) {
    cdn.usado = 1; cdn.em = SDL_GetTicks() - idade;
    printf("[fonte-cdn] the player gets the CDN link the check resolved %u s ago\n", idade / 1000u);
    fflush(stdout);
    abrirHost(fim, cabecalhos);
    return 1;
  }
  p = calloc(1, sizeof *p);
  if (!p) return 0;
  snprintf(p->orig, sizeof p->orig, "%s", urlAtual);
  snprintf(p->cab, sizeof p->cab, "%s", cabecalhos);
  p->ger = atomic_load(&cdnGer);
  p->arquivo = cdn.arquivo; p->usenet = cdn.usenet; p->item = cdn.item; p->file = cdn.file;
  cdn.ger = p->ger; cdn.pend = 1; cdn.pediuEm = SDL_GetTicks();
  if (pthread_create(&t, NULL, fioCdn, p) != 0) { free(p); cdn.pend = 0; return 0; }
  pthread_detach(t);
  // O player anterior (seek com link velho, reconexao, outra fonte) nao segue
  // tocando enquanto o link novo e resolvido.
  hostPararTroca();
  return 1;
}

// Por quadro: a resolucao terminou (ou passou do prazo) -> abre.
static void cdnBombear(void) {
  char fim[sizeof cdnFinal];
  int ok;
  if (!cdn.pend) return;
  if (atomic_load(&cdnFeitoGer) == cdn.ger) {
    pthread_mutex_lock(&cdnTrava);
    ok = cdnOk;
    memcpy(fim, cdnFinal, sizeof fim);
    pthread_mutex_unlock(&cdnTrava);
    cdn.pend = 0;
    if (!ativo || parado || !hAbrir) return;
    if (ok) {
      cdn.usado = 1; cdn.em = SDL_GetTicks();
      abrirHost(fim, cabecalhos);
    } else abrirHost(urlAtual, cabecalhos);
    return;
  }
  if (SDL_GetTicks() - cdn.pediuEm > (CDNLINK_PRAZO_S + 3) * 1000u) {
    printf("[fonte-cdn] no answer in %d s: the player gets the add-on link\n", CDNLINK_PRAZO_S + 3);
    fflush(stdout);
    cdn.pend = 0;
    atomic_fetch_add(&cdnGer, 1);   // o fio atrasado descarta o que achar
    if (ativo && !parado && hAbrir) abrirHost(urlAtual, cabecalhos);
  }
}

static void abrirSessao(void);
// Reabre a fonte original em `alvo` com um link novo do CDN (o velho pode ter
// vencido). Para o app e um seek: video_pronto segue 1, a posicao fica no alvo
// e as faixas escolhidas voltam (o mesmo caminho do recarregar da reconexao).
static void cdnRenovar(double alvo, const char *porque) {
  printf("[fonte-cdn] CDN link is %u min old (limit %u min): %s at %.1f s reopens with a fresh link\n",
         (unsigned)(cdnIdade() / 60000u), cdnG.validade_ms ? cdnG.validade_ms() / 60000u : 0u, porque, alvo);
  fflush(stdout);
  reconAudio = audioAtual; reconLeg = legAtual; reconFaixasPend = 1;
  reconBuscarMs = alvo > 1.0 ? (int)(alvo * 1000.0) : -1;
  // #728: operacao NOVA — a permissao e o ack da reabertura anterior morrem
  // aqui; sem seek a confirmar (alvo <= 1 s) o ack nasce dado. O chamador do
  // seek do usuario rearma reabSeekUsr na volta.
  cv.reabrindo = 1; cv.posMantida = alvo; cv.reabriuEm = SDL_GetTicks(); cv.reabTocandoEm = 0;
  cv.reabSeekUsr = 0; cv.reabAck = reconBuscarMs < 0; cv.reabGer = 0;
  abrirSessao();
}

static int emTrailer = 0;   // ver video_tpk_trailer_marcar
static int emCartao = 0;    // ver video_tpk_cartao_marcar
// #471: o cover do cartao caiu no encaixe nesta sessao (plano maior que o
// painel, ou o host recusou o ROI). O furo da home segue isto.
static volatile int cartaoSemCover = 0;
// Reabre pelo servidor local em `alvo` (mkvfix.h): para o app e um seek, como
// a troca do link do CDN — posicao mantida, faixas devolvidas, capa por cima.
static void mfLigar(double alvo, const char *porque) {
  printf("[mkvfix] %s at %.1f s: reopening through the local fix\n", porque, alvo);
  fflush(stdout);
  mf.ativo = 1; mf.pend = 0; mf.ligouEm = SDL_GetTicks() | 1u;
  if (mkvfix_ocultas() > 0 && mkvN <= 0 && urlAtual[0]) {
    char sondaUrl[sizeof urlAtual];
    unsigned char *cab = NULL; long cabN = 0;
    mkvEstado = 1; mkvOlhou = 0; mkvNaoMkv = 0; faixasNovas = 0;
    if (mkvSondaUrl(sondaUrl, sizeof sondaUrl) && mkvass_cabecalho(sondaUrl, &cab, &cabN)) {
      MkvFaixa *fx = calloc(MKV_MAX_FAIXAS, sizeof *fx);
      int n = fx ? mkv_faixas_do_trecho(cab, cabN, fx, MKV_MAX_FAIXAS, NULL, 0, NULL) : 0;
      if (n > 0) {
        printf("[mkv] sonda antes de reabrir mkvfix (%ld bytes, sem rede): %d faixa(s)\n", cabN, n);
        fflush(stdout);
        guardarMkv(fx, n); mkvEstado = 3;
      }
      free(fx); free(cab);
    }
  }
  reconAudio = audioAtual; reconLeg = legAtual; reconFaixasPend = 1;
  reconBuscarMs = alvo > 1.0 ? (int)(alvo * 1000.0) : -1;
  // #728: operacao NOVA, mesmo ciclo de vida do cdnRenovar (ver la).
  cv.reabrindo = 1; cv.posMantida = alvo; cv.reabriuEm = SDL_GetTicks(); cv.reabTocandoEm = 0;
  cv.reabSeekUsr = 0; cv.reabAck = reconBuscarMs < 0; cv.reabGer = 0;
  abrirSessao();
}
// A sonda: so filme/episodio, so o arquivo original (nao o conversor) e so
// link http(s) de fora. Uma vez por fonte.
static int mfPode(void) {
  return reconPermitida && !cv.ativo && !tb.ativo && !emTrailer && !mf.sondou && hostUrl[0] &&
         (!strncmp(hostUrl, "http://", 7) || !strncmp(hostUrl, "https://", 8)) &&
         !strstr(hostUrl, "://127.0.0.1") && !strstr(hostUrl, "://localhost");
}
static void mfSondar(void) {
  if (!mfPode()) return;
  mf.sondou = 1;
  mkvfix_modo_ass(modoAss());
  if (cdn.arquivo) mkvfix_sondar_arquivo(hostUrl, hostCab, cdn.usenet, cdn.item, cdn.file);
  else mkvfix_sondar(hostUrl, hostCab, strcmp(urlAtual, hostUrl) ? urlAtual : NULL);
}
// Arquivo com ASS/SSA no cabecalho ja lido (a pre-busca da legenda, sem rede):
// a TV nao pode receber o arquivo cru. A abertura espera a sonda (algumas
// centenas de ms) e o player ja nasce no servidor local; sem resposta em
// MF_ESPERA_MS, abre o link como sempre e a reabertura cedo cobre depois.
#define MF_ESPERA_MS 4000u
#define MF_SEGURA_MS 3000u   // um seek espera a sonda no maximo isto (a sonda leva 0,2-0,4 s)
#define MF_RELAY_ESPERA_MS 30000u
static int mkvTemAss(void) {
  for (int i = 0; i < mkvN; i++)
    if (mkvFx[i].tipo == 17 && (!strcmp(mkvFx[i].codec, "S_TEXT/ASS") || !strcmp(mkvFx[i].codec, "S_TEXT/SSA") ||
                                !strcmp(mkvFx[i].codec, "S_ASS") || !strcmp(mkvFx[i].codec, "S_SSA"))) return 1;
  return 0;
}
// TORBOX BURN-IN (tbburn.h). Burned in is its OWN layer next to Main and Second
// (owner 13/11): TorBox burns one embedded ASS track into the picture while
// Nuvio still draws Main/Second (embedded SRT/PGS/ASS or add-ons) from the
// ORIGINAL file. Only the URL given to the TV player changes: urlAtual stays the
// original, so video_url_atual() (mkvass, auto-sync's reference, resume,
// chapters, thumbnails) keeps reading the MKV. The menu lists the FILE's tracks
// (like the converter); nothing is written to the player for subtitles. While
// burned, every burnable (ASS) track is hidden from Main/Second. A player error
// on TorBox's stream goes back to the original at the same position, once per
// source. (state `tb`: declared near mkvFx, above)
static int tbLegAss(int i) {
  const char *c = i >= 0 && i < nLeg ? faixaLeg[i].codec : "";
  return (!strncmp(c, "S_TEXT/ASS", 10) || !strncmp(c, "S_TEXT/SSA", 10) || !strcmp(c, "S_ASS") || !strcmp(c, "S_SSA")) &&
         faixaLeg[i].ordinalMkv >= 0;
}
// The audio's place among the file's audio tracks (TorBox counts the audio
// tracks of the file in order, from 0). Without the track id: its list place.
static int tbIdxAudioDe(const VideoFaixa *f, int porLista) {
  int i, k = 0;
  if (f && f->stream_id > 0)
    for (i = 0; i < mkvN; i++) {
      if (mkvFx[i].tipo != 2) continue;
      if (mkvFx[i].numero == f->stream_id) return k;
      k++;
    }
  return porLista;
}
static int ordinalAudio(int numero);
static int tbIdxAudio(void) {
  // Another source's audio on the converter's picture: the menu is the donor
  // master's renditions (no stream ids), so its position is not a file track.
  // The file's track is the one that session offers (doadorSessaoV).
  if (dv.ativo && !dv.tb) {
    int o = doadorTrackAntes >= 0 ? ordinalAudio(doadorTrackAntes) : 0;
    return o < 0 ? 0 : o;
  }
  return audioAtual >= 0 && audioAtual < nAudio ? tbIdxAudioDe(&faixaAudio[audioAtual], audioAtual) : 0;
}
static void tbFaixaDe(int i, TbFaixa *t) {
  const VideoFaixa *f = &faixaLeg[i];
  memset(t, 0, sizeof *t);
  snprintf(t->idioma, sizeof t->idioma, "%s", f->idioma);
  snprintf(t->nome, sizeof t->nome, "%s", f->nome[0] ? f->nome : f->rotulo);
  t->tipo = f->tipoLeg ? f->tipoLeg : f->letreiro ? LING_LEG_LETREIROS : LING_LEG_COMUM;
  t->letreiro = f->letreiro;
}
// The automatic choice on the menu list: remembered for the show (or Off),
// else Signs & Songs, else the dialogue ASS track. Menu index or -1.
// The file says HDR: PQ/HLG transfer or a Dolby Vision record on a video track.
static int tbArquivoHdr(void) {
  for (int i = 0; i < mkvN; i++)
    if (mkvFx[i].tipo == 1 && (mkvFx[i].transferencia == 16 || mkvFx[i].transferencia == 18 || mkvFx[i].dvPerfil > 0)) return 1;
  return 0;
}
static int tbHdr(void) { return tbburn_hdr_da_fonte() || tbArquivoHdr(); }
static int tbAutoFaixa(int usarMemoria, const char **porque) {
  TbFaixa f[MAX_FAIXAS], m;
  int idx[MAX_FAIXAS], n = 0, i, mem = 0, k;
  for (i = 0; i < nLeg && n < MAX_FAIXAS; i++)
    if (tbLegAss(i)) { tbFaixaDe(i, &f[n]); idx[n++] = i; }
  // HDR (owner 13/11): TorBox's transcode loses HDR, so the automatic choice
  // burns nothing unless burn-in was turned On on an HDR file of this show.
  if (usarMemoria && tbHdr() && !tbburn_hdr_permitido()) {
    if (porque) *porque = tbburn_hdr_da_fonte() && tbArquivoHdr() ? "HDR (source badge and file colour): Off unless turned On for this show" :
                          tbburn_hdr_da_fonte() ? "HDR (source badge): Off unless turned On for this show" :
                                                  "HDR (file colour info): Off unless turned On for this show";
    return -1;
  }
  if (usarMemoria) mem = tbburn_memoria(&m);
  k = tbburn_escolher_auto(f, n, mem, &m, ling_legenda());
  if (porque) *porque = !n ? "no ASS track" : mem == 1 ? "Off remembered for this show" : mem == 2 && k >= 0 ? "remembered for this show" :
                        k >= 0 ? "Signs & Songs, else the dialogue track" : "none";
  return k >= 0 ? idx[k] : -1;
}
static void legendaLimpar(int bloquear);
static void legendaMarcarEnvio(int i);
// Reopens the player at `alvo` (for the app it is a seek, like mfLigar).
// Every seek of the TV player goes through here: on the burned stream the
// segment it lands in sets the subtitle clock (tbrelogio.h).
// (hostBuscar and retBuscarExato, with the seek generations, send them.)
static void tbAncorarBusca(int ms) { if (tb.ativo) tbr_ancorar(ms / 1000.0); }
static void tbReabrir(double alvo) {
  reconAudio = audioAtual; reconLeg = -1; reconFaixasPend = 1;
  reconBuscarMs = alvo > 1.0 ? (int)(alvo * 1000.0) : -1;
  cv.reabrindo = 1; cv.posMantida = alvo; cv.reabriuEm = SDL_GetTicks(); cv.reabTocandoEm = 0;
  abrirSessao();
}
// The audio chosen is a DTS/TrueHD track the TV refuses: the converter again
// (it opens the player). 0 = not needed or not possible.
static int tbConvertidoDeNovo(double alvo) {
  const VideoFaixa *f = audioAtual >= 0 && audioAtual < nAudio ? &faixaAudio[audioAtual] : NULL;
  const MkvFaixa *mf = f && f->stream_id > 0 ? mkvTrack(f->stream_id) : NULL;
  return mf && faixaRecusada(mf) && convPossivel() &&
         convIniciar(f->stream_id, alvo, "burn-in off: the DTS/TrueHD track converts again");
}
#ifndef TB_LENTO_MS
#define TB_LENTO_MS 10000u   // owner 24/11/2026: the "slow to start" notice
#endif
/* The "slow to start" notice ends (the burned stream started, or it went back
 * to the original): faixas.c takes the toast down (aviso 4). */
static void tbLentoFim(const char *porque) {
  if (!tb.lento) return;
  tb.lento = 0; tb.aviso = 4;
  printf("[tbburn] slow start notice down: %s\n", porque);
  fflush(stdout);
}
static void tbDesligar(const char *porque, int desistir) {
  double alvo = video_pos(), corr;
  if (!tb.ativo) return;
  tbLentoFim("back to the original");
  // The player's clock on the burned stream runs behind its picture
  // (tbrelogio.h): the original reopens where the picture was (owner 15/11).
  corr = tbr_correcao();
  alvo += corr;
  if (video_duracao() > 0 && alvo > video_duracao()) alvo = video_duracao();
  if (alvo < 0) alvo = 0;
  tbr_encerrar();
  tb.ativo = 0;
  tbDoaFechar(1);   // another source's audio: the original applies it (on the converter's picture)
  if (tb.tba) {
    Uint32 t0 = SDL_GetTicks();
    NV_PASSO("tbDesligar: tba_fechar");
    tba_fechar(); tb.tba = 0;
    // Owner 16/11: Burn in Off froze the app (195 ms at the key, 2.3 s later).
    printf("[tbburn] Passthrough session closed in %u ms\n", (unsigned)(SDL_GetTicks() - t0));
  }
  if (desistir) { tb.desistiu = 1; tb.voltar = 1; }
  printf("[tbburn] back to the original file at %.1f s (player clock %+.0f ms to the burned picture): %s\n",
         alvo, corr * 1000.0, porque);
  fflush(stdout);
  if (tbConvertidoDeNovo(alvo)) return;
  tbReabrir(alvo);
}

/* TorBox's stream for this file never gave a picture (owner 24/11/2026, logs
 * 19-21: Fate PMR, Married Couple CRUCiBLE). Back to the original; an item
 * still in the account is stuck, so tbburn.c removes it and adds its hash
 * again (once per file per playback), then the usual asks switch by itself.
 * Removing it on the dashboard and re-adding made TorBox's encoder work. */
static void tbSemVideo(const char *porque) {
  int item = tbburn_item_na_conta(urlAtual), sub = tb.sub, aud = tb.audio;
  tb.esperaDesde = 0;
  printf("[tbburn] %s (%u ms after the burned stream opened): back to the original now (item %d%s)\n", porque,
         (unsigned)(SDL_GetTicks() - tb.abriuEm), item,
         item > 0 ? " in your TorBox: removing and re-adding it" : ", not known; pick Burn in to ask again");
  fflush(stdout);
  tbDesligar("TorBox sent no video for this file", 1);
  if (item > 0 && urlAtual[0] && tbburn_pode()) {
    tb.sub = sub; tb.audio = aud;
    tb.registrando = 0; tb.tardio = 0; tb.desistiu = 0;
    tb.voltar = 2;   // no "unavailable" notice: it's on its way
    tb.pend = 1; tb.pediuEm = SDL_GetTicks();
    tbburn_readicionar(urlAtual, sub, aud);
  }
}
/* The switch to the burned stream is in progress: the player was handed it and
 * it hasn't played yet. Its own deadlines go back to the original (log 21: the
 * manual-pick watchdog must not call the source dead meanwhile). The original
 * always plays first (owner 24/11/2026), so a pending request is not this. */
int video_tpk_queimar_abrindo(void) {
  return tb.ativo && tb.esperaDesde;
}
// Asks TorBox to burn menu entry `i` (a burnable track).
static void tbPedir(int i, const char *porque) {
  int sub = faixaLeg[i].ordinalMkv, aud = tbIdxAudio();
  if ((tb.ativo || tb.pend) && tb.sub == sub && tb.audio == aud) { tb.leg = i; return; }
  tb.leg = i; tb.sub = sub; tb.audio = aud; tb.pend = 1; tb.pediuEm = SDL_GetTicks();
  tb.registrando = 0; tb.tardio = 0;   // a new request replaces a re-add still waiting
  if (!tb.ativo) tb.durOrig = durMs / 1000.0;
  printf("[tbburn] burn in subtitle %d (%s, %s) [%s]: asking TorBox (subtitle %d, audio %d; playing %s)\n", i,
         faixaLeg[i].rotulo, faixaLeg[i].codec, porque, sub, aud, tb.ativo ? "TorBox's stream" : "the original file");
  fflush(stdout);
  tbburn_pedir(urlAtual, sub, aud);
}
// The Burn in list (legendasui.c): a burnable track, or -1 = Off. A pick is
// remembered for the show and lasts for the session (tbburn_definir_escolha).
void video_tpk_queimar_faixa(int i) {
  TbFaixa t;
  /* A pick that does nothing says why (owner 14/11: Love Is War, through the
   * local fix, "the row was there, picking a track did nothing"). */
  printf("[tbburn] Burn in pick: menu entry %d of %d (%s, ordinal %d) | player %s, side connections %s, trailer %s, "
         "media URL %s, local fix %s, header %d, TorBox allowed %d\n",
         i, nLeg, i >= 0 && i < nLeg ? faixaLeg[i].codec : "-", i >= 0 && i < nLeg ? faixaLeg[i].ordinalMkv : -1,
         ativo ? "open" : "CLOSED", reconPermitida ? "allowed" : "NOT ALLOWED", emTrailer ? "YES" : "no",
         urlAtual[0] ? "set" : "EMPTY", mf.ativo ? "on" : "off", mkvEstado, tbburn_pode());
  fflush(stdout);
  if (!ativo || !reconPermitida || emTrailer || !urlAtual[0]) return;
  tb.decidido = 1;
  if (i >= 0 && i < nLeg && tbLegAss(i)) {
    tbFaixaDe(i, &t);
    tbburn_definir_escolha(1);
    tbburn_lembrar(&t);
    if (tbHdr()) tbburn_hdr_lembrar(1);
    tb.desistiu = 0;
    if (tbburn_pode()) tbPedir(i, "picked in Burn in");
    else { printf("[tbburn] Burn in pick not sent: TorBox burn-in is not allowed now (plan, key or refused)\n"); fflush(stdout); }
    return;
  }
  { Uint32 t0 = SDL_GetTicks();
    NV_PASSO("Burn in Off: remember");
    tbburn_definir_escolha(0);
    tbburn_lembrar(NULL);
    if (tbHdr()) tbburn_hdr_lembrar(0);
    NV_PASSO("Burn in Off: cancel/release");
    if (tb.pend || tb.registrando) { tb.pend = 0; tb.registrando = 0; tb.tardio = 0; tbburn_cancelar(); printf("[tbburn] request dropped: Burn in Off\n"); fflush(stdout); }
    NV_PASSO("Burn in Off: back to the original");
    if (tb.ativo) tbDesligar("Burn in Off", 0);
    printf("[tbburn] Burn in Off handled in %u ms\n", (unsigned)(SDL_GetTicks() - t0));
    fflush(stdout);
    NV_PASSO("evento (tecla/janela)"); }
  tb.voltar = 2;   // the ASS tracks are back in Main/Second: let the pick run again (no toast)
}
void video_tpk_queimar_ligar(int ligar) {
  const char *porque = "";
  int k;
  if (!ligar) { video_tpk_queimar_faixa(-1); return; }
  k = tbAutoFaixa(0, &porque);
  printf("[tbburn] Burn in On: %s\n", k >= 0 ? "burning the automatic pick" : porque);
  fflush(stdout);
  if (k >= 0) video_tpk_queimar_faixa(k);
}
int video_tpk_leg_queimavel(int i) { return tbLegAss(i); }
int video_tpk_leg_oculta(int i) { return (tb.ativo || tb.pend) && tbLegAss(i); }
int video_tpk_queimada(void) { return tb.ativo || tb.pend ? tb.leg : -1; }
/* Log 13 (23/11/2026): burn-in is wanted for this title (Settings or the
 * playback row, plan, key; not Off for the show; HDR rule) but is not on: the
 * file is not in TorBox, TorBox failed, or a re-add is still registering. The
 * track it would burn (menu index), so faixas.c can draw it with Nuvio when
 * Main's remembered choice is "none" (that "none" was saved because burn-in
 * carries the signs). -1 = burned or being asked for, held, or not wanted. */
int video_tpk_queimar_desejada(void) {
  const char *porque = "";
  if (!ativo || emTrailer || tb.ativo || tb.pend) return -1;
  if (!tbburn_pode()) return -1;
  return tbAutoFaixa(1, &porque);
}
int video_tpk_queimar_voltou(void) { int v = tb.voltar; tb.voltar = 0; return v; }
static void tbUrlPlayer(const char *m);
int video_tpk_queimar_aviso(void) { int v = tb.aviso; tb.aviso = 0; return v; }
int video_tpk_queimar_tirar_main(void) { int v = tb.tirarMain; tb.tirarMain = 0; return v; }
/* OK with the controls hidden while the late notice is up (player.c): opens
 * TorBox's burned stream at the current point. 1 = done (the OK is used). */
static void tbTardioAbrir(const char *m);
int video_tpk_queimar_tardio_ok(void) {
  if (tb.lento) {
    /* "Burn-in is slow to start" (owner 24/11/2026): OK goes back to the
     * original where the burned stream was opened, Nuvio draws the subtitles,
     * burn-in off for this playback (Burn in asks again). */
    tb.lento = 0;
    if (!tb.ativo || !tb.esperaDesde || pronto) return 0;
    printf("[tbburn] slow start: OK pressed %u ms after the switch: back to the original\n",
           (unsigned)(SDL_GetTicks() - tb.esperaDesde));
    fflush(stdout);
    tb.esperaDesde = 0;
    tbDesligar("the viewer chose the original (burned stream slow to start)", 1);
    return 1;
  }
  if (!tb.tardio) return 0;
  if (SDL_GetTicks() - tb.tardioAte < 0x80000000u || !ativo || emTrailer || !tb.urlTardio[0]) {
    if (tb.tardio) { printf("[tbburn] late burn-in: the notice ran out without OK; Nuvio keeps drawing (pick Burn in to ask again)\n"); fflush(stdout); }
    tb.tardio = 0;
    return 0;
  }
  tb.tardio = 0;
  printf("[tbburn] late burn-in: OK pressed\n");
  tbTardioAbrir(tb.urlTardio);
  return 1;
}
/* Opens TorBox's burned stream `m` at the current point (the original was
 * playing meanwhile). */
static void tbTardioAbrir(const char *m) {
  char u[sizeof tb.urlTardio];
  snprintf(u, sizeof u, "%s", m);
  tbUrlPlayer(u);
  tb.ativo = 1; tb.abriuEm = SDL_GetTicks(); tb.alvo = video_pos(); tb.tocouLog = 0; tb.logEm = SDL_GetTicks();
  printf("[tbburn] opening TorBox's burned stream at %.1f s\n", tb.alvo);
  fflush(stdout);
  tb.tirarMain = 1;   // Main leaves the ASS track TorBox now burns (if it is that track)
  tbReabrir(tb.alvo);
}

static const char *const TBA_NOME[TBA_MODOS] = { "Passthrough", "TorBox audio" };
static const char *const TBA_ROTULO[TBA_MODOS] = { "Passthrough", "Áudio do TorBox" };
// TorBox's burned stream is ready (`m`): what the TV player opens. Settings >
// "Original audio with burn-in": Passthrough (default) = Nuvio's local stream,
// ---- the subtitle clock when the TV reads TorBox itself (tbrelogio.h) -----------
// With TorBox's own audio Nuvio does not serve the burned picture, so it reads
// TorBox's playlist once per burned stream and the head of segment 0 and of the
// segment the player lands in (the first 256 KB of each, one at a time). TorBox
// connections then: TV player 1 + subtitle reader 2 + this 1 (owner 13/11:
// 4 is fine). Stops after 3 failures per stream; fMP4 segments are not read.
static pthread_mutex_t tbcTrava = PTHREAD_MUTEX_INITIALIZER;
static int tbcRodando, tbcFalhas;
static unsigned tbcGer, tbcPlGer;   // the stream being read / whose playlist is loaded
static Uint32 tbcUltimo;
static TbaPl tbcPl;
typedef struct { unsigned char *b; size_t n, max; } TbcAcum;
static int tbcAcumular(const void *d, size_t n, void *u) {
  TbcAcum *a = u;
  size_t k = a->n + n > a->max ? a->max - a->n : n;
  if (k) { memcpy(a->b + a->n, d, k); a->n += k; }
  return a->n < a->max;   // 0 stops the transfer at the cap
}
static unsigned char *tbcBaixar(const char *url, size_t max, int cabeca, size_t *n, char *final, size_t fn, int *st) {
  RedePedido p; RedeResposta r; TbcAcum a;
  char faixa[64];
  const char *cabs[2] = { NULL, NULL };
  memset(&p, 0, sizeof p); memset(&r, 0, sizeof r);
  a.b = malloc(max + 1); a.n = 0; a.max = max;
  if (!a.b) return NULL;
  p.url = url; p.prazo_ms = 15000; p.seguir = 1; p.rebaixar_midia = 1;
  p.max_bytes = REDE_CORPO_MAXIMO;   // the cap is tbcAcumular's
  if (cabeca) { snprintf(faixa, sizeof faixa, "Range: bytes=0-%zu", max - 1); cabs[0] = faixa; p.cabecalhos = cabs; }
  p.receber_corpo = tbcAcumular; p.corpo_usuario = &a;
  rede_pedir(&p, &r);
  *st = r.status;
  if (final && fn) snprintf(final, fn, "%s", r.final[0] ? r.final : url);
  rede_resposta_limpar(&r);
  if (*st < 200 || *st >= 300 || !a.n) { free(a.b); return NULL; }
  a.b[a.n] = 0; *n = a.n;
  return a.b;
}
static void tbcFalhou(const char *o, int st, int definitivo) {
  int k;
  pthread_mutex_lock(&tbcTrava);
  k = tbcFalhas = definitivo ? 3 : tbcFalhas + 1;
  pthread_mutex_unlock(&tbcTrava);
  printf("[tbburn] subtitle clock: %s (HTTP %d)%s\n", o, st, k >= 3 ? "; no correction for this stream" : "");
  fflush(stdout);
}
static void *tbcFio(void *u) {
  char *url = u, *final = malloc(4096);
  unsigned g, gg;
  int seg, st = 0;
  size_t n = 0;
  pthread_mutex_lock(&tbcTrava); g = tbcGer; pthread_mutex_unlock(&tbcTrava);
  if (!final) goto fim;
  if (tbcPlGer != g) {
    Uint32 t0 = SDL_GetTicks();
    TbaPl pl;
    unsigned char *b = tbcBaixar(url, 4u * 1024u * 1024u, 0, &n, final, 4096, &st);
    memset(&pl, 0, sizeof pl);
    if (!b || !tba_pl_ler((char *)b, final, &pl)) { free(b); tbcFalhou("TorBox's playlist did not load", st, 0); goto fim; }
    free(b);
    if (pl.master) {
      char var[4096];
      snprintf(var, sizeof var, "%s", pl.variante);
      tba_pl_liberar(&pl); memset(&pl, 0, sizeof pl);
      b = tbcBaixar(var, 4u * 1024u * 1024u, 0, &n, final, 4096, &st);
      if (!b || !tba_pl_ler((char *)b, final, &pl) || pl.master || !pl.nseg) {
        free(b); tba_pl_liberar(&pl); tbcFalhou("TorBox's media playlist did not load", st, 0); goto fim;
      }
      free(b);
    }
    if (pl.mapa[0]) { tba_pl_liberar(&pl); tbcFalhou("TorBox's segments are fMP4, not read", 200, 1); goto fim; }
    { double *d = malloc(sizeof *d * (size_t)(pl.nseg > 0 ? pl.nseg : 1));
      int i;
      if (d) { for (i = 0; i < pl.nseg; i++) d[i] = pl.seg[i].dur; tbr_segmentos(g, d, pl.nseg); free(d); } }
    pthread_mutex_lock(&tbcTrava);
    tba_pl_liberar(&tbcPl); tbcPl = pl; tbcPlGer = g;
    pthread_mutex_unlock(&tbcTrava);
    printf("[tbburn] subtitle clock: TorBox's playlist read for the clock (TorBox audio): %d segments in %u ms\n",
           pl.nseg, (unsigned)(SDL_GetTicks() - t0));
    fflush(stdout);
  }
  while (tbr_falta(&gg, &seg) && gg == g) {
    char *uri = NULL;
    unsigned char *h;
    double pts = 0;
    Uint32 t0 = SDL_GetTicks();
    pthread_mutex_lock(&tbcTrava);
    if (tbcPlGer == g && seg >= 0 && seg < tbcPl.nseg) uri = strdup(tbcPl.seg[seg].uri);
    pthread_mutex_unlock(&tbcTrava);
    if (!uri) break;
    h = tbcBaixar(uri, 256u * 1024u, 1, &n, NULL, 0, &st);
    free(uri);
    if (!h || !tba_ts_primeiro_pts(h, n, &pts)) { free(h); tbcFalhou("a segment head gave no video PTS", st, 0); break; }
    free(h);
    printf("[tbburn] subtitle clock: segment %d head read (TorBox audio): first PTS %.3f s, %zu bytes in %u ms\n",
           seg, pts, n, (unsigned)(SDL_GetTicks() - t0));
    fflush(stdout);
    tbr_pts(g, seg, pts);
  }
fim:
  free(final); free(url);
  rede_fio_fechar();   // no idle socket to TorBox left behind
  pthread_mutex_lock(&tbcTrava); tbcRodando = 0; tbcUltimo = SDL_GetTicks(); pthread_mutex_unlock(&tbcTrava);
  return NULL;
}
static void tbcBombear(void) {
  unsigned g = tbr_geracao(), gg;
  int seg, precisa;
  pthread_t f;
  char *u;
  if (!g || !tb.ativo || tb.tba || !tb.urlTb[0]) return;
  pthread_mutex_lock(&tbcTrava);
  if (g != tbcGer) { tbcGer = g; tbcFalhas = 0; }
  precisa = tbcPlGer != g || tbr_falta(&gg, &seg);
  if (tbcRodando || tbcFalhas >= 3 || !precisa || SDL_GetTicks() - tbcUltimo < 1000u) { pthread_mutex_unlock(&tbcTrava); return; }
  tbcRodando = 1;
  pthread_mutex_unlock(&tbcTrava);
  u = strdup(tb.urlTb);
  if (u && pthread_create(&f, NULL, tbcFio, u) == 0) { pthread_detach(f); return; }
  free(u);
  pthread_mutex_lock(&tbcTrava); tbcRodando = 0; pthread_mutex_unlock(&tbcTrava);
}

// TorBox's video without its audio + the original file's audio (only with the
// converter in this build); TorBox audio = TorBox's URL as it is.
static int tbDoaQuer(void);
static int tbDoaAbrir(const char *m, int aud);
static void tbUrlPlayer(const char *m) {
  char loc[256];
  int modo = ajustes_tb_audio_modo(), aud, sess;
  // Another source's audio on the burned picture before: its session closes
  // and the menu is the file's tracks again (the track below comes from it).
  if (dv.ativo && dv.tb) { tbDoaFechar(0); if (mkvN > 0) montarListaQueimada(); }
  sess = tb.tba ? tba_audio() : -1;
  // The audio track: the session's (a retry keeps what was playing), else the
  // player's list, else what TorBox was asked for. The list is empty right
  // after a reopen (mkvfix, 16/11: English was asked for, Japanese served).
  aud = sess >= 0 ? sess : nAudio > 0 ? tbIdxAudio() : tb.audio;
  tbr_comecar();   // before tba_abrir: the session feeds this generation
  snprintf(tb.urlTb, sizeof tb.urlTb, "%s", m);
  if (tb.tba) { tba_fechar(); tb.tba = 0; }
  tb.hostA = -1;
  // The DTS/TrueHD converter (cv) gives way: its seek watch and its reader
  // stayed on under burn-in (log 14/11). tbDesligar brings it back.
  if (cv.ativo || cv.sondando || dv.ativo) {
    printf("[tbburn] the %s stops: TorBox's stream takes over\n", dv.ativo ? "other source's audio on the converter's picture" : "DTS/TrueHD converter");
    convFechar();   // the donor's session on the converter closes with it (the pick stays: below)
    memset(&cv, 0, sizeof cv); cv.buscarMs = -1;
  }
  tba_sockets_vigiar(m, urlAtual, NULL, NULL);
  tbLentoFim("a new burned stream");
  tb.esperaDesde = SDL_GetTicks();
  // Audio from another source picked (owner 26/11/2026): TorBox's burned
  // video with the donor server's audio (its renditions carry this file's
  // tracks too), whatever the Original audio setting says.
  if (tbDoaQuer() && tbDoaAbrir(m, aud)) {
    tb.tba = 1;
    fflush(stdout);
    return;
  }
  if (modo != TBA_TORBOX && tba_disponivel() &&
      tba_abrir(m, urlAtual, cabecalhos, aud, modo, loc, sizeof loc)) {
    tb.tba = 1;
    snprintf(tb.url, sizeof tb.url, "%s", loc);
    printf("[tbburn] original audio: Nuvio serves the player (%s)\n", TBA_NOME[modo]);
  } else {
    snprintf(tb.url, sizeof tb.url, "%s", m);
    printf("[tbburn] audio: %s\n", modo == TBA_TORBOX ? "TorBox's own (Settings: TorBox audio)" :
           "TorBox's own (this build cannot serve the original audio)");
  }
  fflush(stdout);
}
static void tbBombear(void) {
  static char m[4096];
  char motivo[160];
  int e;
  tbburn_arquivo_tem_ass(mkvN > 0 && mkvTemAss());
  tbburn_cedo_bombear();   // the early TorBox lookup of the source just opened (owner 18/11)
  /* The original's playback (owner 24/11/2026, log 24): the look "7 s into
   * playback" counts from its first frame, or the first after a failed
   * switch. The burned stream playing, or the player leaving, ends it. */
  { int orig = ativo && pronto && tocando && !tb.ativo && !cv.reabrindo && !emTrailer && urlAtual[0];
    if (orig && !tb.origMarcado) { tb.origMarcado = 1; tbburn_original_tocando(urlAtual); }
    else if (tb.origMarcado && (tb.ativo || !ativo)) { tb.origMarcado = 0; tbburn_original_parou(); } }
  tbcBombear();
  // Subtitle reader: 2 connections while burned, 1 while sync's reference is
  // on the network (it closes its own after): never more than 4 on TorBox
  // (TV player 1 + original audio 1 + these). Owner 13/11.
  mkvass_teto_conexoes(tb.ativo || tb.pend ? (legref_em_rede() > 0 ? 1 : 2) : 0);
  // Header known only after the open (no TorBox first): decide once, then.
  // !faixasNovas: only after the header's codecs are on the player's tracks
  // (faixasmkv_aplicar). Deciding on the bare player list found no ASS track,
  // and the file never burned by itself (log_11, owner 14/11).
  // Another source's audio playing (owner 26/11/2026) no longer holds it:
  // the burned stream takes the donor over (tbUrlPlayer). A build without
  // the servers still waits.
  if (!tb.decidido && !tb.ativo && !tb.pend && !tb.desistiu && ativo && pronto && faixasLidas && !faixasNovas && mkvN > 0 &&
      mkvTemAss() && ajustes_leg_queimar() && tbburn_pode() && reconPermitida && !emTrailer &&
      (!dv.ativo || (doa_disponivel() && tba_disponivel()))) {
    const char *porque = "";
    int k = tbAutoFaixa(1, &porque);
    tb.decidido = 1;
    if (k >= 0) tbPedir(k, porque);
    else { printf("[tbburn] nothing to burn (%s)\n", porque); fflush(stdout); }
  }
  if (tb.tardio && SDL_GetTicks() - tb.tardioAte < 0x80000000u) (void)video_tpk_queimar_tardio_ok();   // ran out: logs, drops it
  if (tb.pend || tb.registrando) {
    e = tbburn_resultado(m, sizeof m, motivo, sizeof motivo);
    /* Re-added file (owner 19/11/2026): the original opens / keeps playing
     * with Nuvio drawing the ASS (the tracks come back to Main); the request
     * asks twice more, 2 s and 8 s into playback (owner 23/11/2026). */
    if (e == TBB_ESPERANDO && tb.pend) {
      printf("[tbburn] TorBox is registering the re-added file: %s; Nuvio draws the subtitles meanwhile, "
             "and switches to TorBox's stream by itself when it is ready\n", "the original keeps playing");
      fflush(stdout);
      tb.pend = 0; tb.registrando = 1; tb.voltar = 2;
      tb.aviso = 2;   // log 12 (owner 23/11/2026): say it's on its way, not "not in your TorBox"
      return;
    }
    if (tb.registrando) {
      if (e == TBB_ESPERANDO) return;
      tb.registrando = 0;
      if (e == TBB_PRONTO) {
        // Owner 23/11/2026: TorBox is asked only twice in the first ~30 s
        // after a re-add, so the switch is always near the start: it is
        // automatic (the original played a moment, then TorBox's burned
        // stream reopens at the same point), as before 19/11. No notice.
        if (!ativo || emTrailer || !m[0]) {
          printf("[tbburn] burn-in: TorBox's stream is ready, but playback moved on: not switching\n");
        } else {
          printf("[tbburn] burn-in: TorBox's stream is ready %u ms after the request: switching now (automatic)\n",
                 (unsigned)(SDL_GetTicks() - tb.pediuEm));
          tbTardioAbrir(m);
        }
      } else {
        printf("[tbburn] re-added file: %s; Nuvio keeps drawing the subtitles\n", motivo[0] ? motivo : "TorBox gave no stream");
        tbburn_cancelar();
      }
      fflush(stdout);
      return;
    }
    if (e == TBB_PRONTO) {
      tb.pend = 0;
      tbUrlPlayer(m);
      tb.ativo = 1; tb.abriuEm = SDL_GetTicks(); tb.alvo = video_pos(); tb.tocouLog = 0; tb.logEm = SDL_GetTicks();
      printf("[tbburn] opening TorBox's burned stream at %.1f s (%u ms after the request)\n", tb.alvo,
             (unsigned)(SDL_GetTicks() - tb.pediuEm));
      fflush(stdout);
      tb.tirarMain = 1;   // owner 22/11/2026: Nuvio stops drawing the track TorBox burns
      tbReabrir(tb.alvo);
    } else if (e == TBB_FALHOU || SDL_GetTicks() - tb.pediuEm > 30000u) {
      tb.pend = 0; tb.desistiu = 1; tb.voltar = !tb.ativo;
      tbburn_cancelar();
      printf("[tbburn] not burning in on this source: %s%s\n", e == TBB_FALHOU ? motivo : "no answer in 30 s",
             tb.ativo ? " (TorBox's stream keeps the previous choice)" : "; Nuvio draws the subtitles");
      fflush(stdout);
    }
  }
  if (tb.ativo && !tb.tocouLog && pronto && tocando && !cv.reabrindo) {
    tb.tocouLog = 1;
    printf("[tbburn] burned stream playing %u ms after opening | timeline check: asked %.1f s, player at %.1f s; "
           "duration TorBox %.1f s vs file %.1f s\n", (unsigned)(SDL_GetTicks() - tb.abriuEm), tb.alvo, video_pos(),
           durMs / 1000.0, tb.durOrig);
    fflush(stdout);
  }
  if (tb.ativo && SDL_GetTicks() - tb.logEm >= 10000u) {
    int pico = 0, agora = rede_torbox_em_voo(&pico), meus = -1, por[4], socks = tba_sockets_contar_por(&meus, por);
    char so[160];
    tb.logEm = SDL_GetTicks();
    if (socks < 0) snprintf(so, sizeof so, "open sockets: unreadable");
    else snprintf(so, sizeof so, "open sockets to TorBox %d (Nuvio %d: TorBox stream host %d, file host %d; TV player/others %d)",
                  socks, meus, por[0], por[1], meus >= 0 ? socks - meus : -1);
    printf("[tbburn] 10s: playing %s at %.1f s | Nuvio's requests to TorBox in flight now %d, most %d | %s | "
           "subtitle reader cap %d%s\n", tb.tba ? "Nuvio's stream (TorBox picture + original audio)" : "TorBox's stream",
           video_pos(), agora, pico, so, legref_em_rede() > 0 ? 1 : 2, legref_em_rede() > 0 ? " (sync reading)" : "");
    fflush(stdout);
    /* Who reads the original file besides the audio (owner 24/11/2026, burn-in
     * sound after seeks): the subtitle reader and sync's reference reader, MiB
     * in these 10 s and requests in flight now. The audio reader's own line is
     * tba_log's "10s file reader"; the TV's sockets are above. */
    { static long long mkAnt, lgAnt; static Uint32 tAnt;
      long long mk = 0, lg = legref_rede_bytes();
      int mkVoo = 0, mkPed = 0;
      double dt = tAnt ? (SDL_GetTicks() - tAnt) / 1000.0 : 10.0;
      mkvass_rede_uso(&mk, &mkVoo, &mkPed);
      printf("[tbburn] 10s readers of the original file: subtitle reader %.2f MiB (%.1f Mbit/s), %d request(s) in flight, %d so far | "
             "sync reference %.2f MiB, %d in flight\n",
             (mk - mkAnt) / 1048576.0, dt > 0 ? (mk - mkAnt) * 8.0 / 1e6 / dt : 0.0, mkVoo, mkPed,
             (lg - lgAnt) / 1048576.0, legref_em_rede());
      mkAnt = mk; lgAnt = lg; tAnt = SDL_GetTicks(); }
    if (tb.tba) { tba_log(); if (hEscolher) hEscolher(6, 2); }
  }
  if (tb.ativo && tb.tba && hEscolher) {
    unsigned b = atomic_load(&tbAudioDiagBusca);
    if (atomic_exchange(&tbAudioDiagPrep, 0)) hEscolher(6, 0);
    { static unsigned bAnt; if (b != bAnt) { bAnt = b; tbAudioDiagPasso = 0; } }   // a newer seek starts over
    if (b) {
      Uint32 d = SDL_GetTicks() - b;
      if (tbAudioDiagPasso == 0 && d >= 1500u) { tbAudioDiagPasso = 1; hEscolher(6, 1); }
      else if (tbAudioDiagPasso == 1 && d >= 6000u) {
        tbAudioDiagPasso = 0; atomic_store(&tbAudioDiagBusca, 0); hEscolher(6, 1);
      }
    }
  } else if (!tb.ativo) { tbAudioDiagPasso = 0; atomic_store(&tbAudioDiagBusca, 0); atomic_store(&tbAudioDiagPrep, 0); }
}

static int mfEsperarAntes(const char *url, const char *cab) {
  if (!mfPode() || mf.ativo || mkvfix_e_url(url)) return 0;
  // #648: o Tizen.Multimedia.Player so entrega User-Agent e Cookie na rede
  // (host: "cabecalho ignorado pelo player"). Uma fonte cujo addon exige
  // outro cabecalho (Referer, Origin, Authorization — medido: CDN responde
  // 403/timeout sem ele) nunca abre direto: repassa pelo servidor local do
  // mkvfix, cujo curl manda os cabecalhos em todo Range.
  int relay = cab && mkvfix_cab_fora_da_tv(cab);
  if (!relay && (mkvEstado != 3 || !mkvTemAss())) return 0;
  mkvfix_modo_ass(modoAss());
  mf.sondou = 1; mf.esperando = 1; mf.esperaDesde = SDL_GetTicks();
  snprintf(mfEspUrl, sizeof mfEspUrl, "%s", url ? url : "");
  snprintf(mfEspCab, sizeof mfEspCab, "%s", cab ? cab : "");
  if (cdn.arquivo && relay) mkvfix_sondar_arquivo_relay(hostUrl, hostCab, cdn.usenet, cdn.item, cdn.file);
  else if (cdn.arquivo) mkvfix_sondar_arquivo(hostUrl, hostCab, cdn.usenet, cdn.item, cdn.file);
  else if (relay) mkvfix_sondar_relay(hostUrl, hostCab, strcmp(urlAtual, hostUrl) ? urlAtual : NULL);
  else mkvfix_sondar(hostUrl, hostCab, strcmp(urlAtual, hostUrl) ? urlAtual : NULL);
  printf(relay ? "[mkvfix] a fonte exige cabecalho que o player da TV nao envia: abrindo pelo servidor local\n"
              : "[mkvfix] the file has ASS/SSA subtitles: checking it before the TV opens it\n");
  fflush(stdout);
  // O player anterior nao segue tocando durante a sonda (como no cdnAbrir).
  hostInvalidar();
  hostPararTroca();
  return 1;
}
// A sessao atual toca pelo servidor com as legendas de texto escondidas da TV.
static int legOcultas(void) { return mf.ativo && mkvfix_ocultas() > 0; }

/* Where the local-fix reopen goes (log 24, owner 24/11/2026): after a burn-in
 * switch it came while the switch's own reopen (27.1 s) was still landing, at
 * posReal() 0.0 s, and the switch's seek was lost. The reopen stays (opens at
 * 0, seeks after ready); its point, in order: a reopen still landing, a
 * pending seek, a seek asked in the last 10 s (the resume point), the TV's
 * clock. *de says which (NULL = the clock). Pure. */
double video_tpk_mf_alvo(int reabrindo, double posMantida, int reconMs, unsigned buscaIdadeMs, double buscaAlvo,
                         double agora, const char **de) {
  if (de) *de = NULL;
  if (reabrindo) { if (de) *de = "the reopen in progress was going there"; return posMantida; }
  if (reconMs >= 0) { if (de) *de = "the pending seek"; return reconMs / 1000.0; }
  if (buscaIdadeMs < 10000u) { if (de) *de = "the seek asked just before"; return buscaAlvo; }
  return agora;
}
static void mfBombear(void) {
  int e;
  if (mf.esperando) {
    char u[256];
    int fallback = mf.esperaFallback;
    e = mkvfix_estado();
    if (e == MKVFIX_SONDANDO && SDL_GetTicks() - mf.esperaDesde <
        (fallback ? MF_RELAY_ESPERA_MS : MF_ESPERA_MS)) return;
    mf.esperando = mf.esperaFallback = 0;
    if (!ativo || parado || !hAbrir) return;
    if ((mkvfix_ocultas() > 0 || mkvfix_relay()) && mkvfix_url(u, sizeof u)) {
      mf.ativo = 1;
      printf("[mkvfix] the TV opens the file through the local server (%s), %u ms\n",
             mkvfix_relay() ? "addon headers the TV cannot send" : "subtitle tracks hidden",
             (unsigned)(SDL_GetTicks() - mf.esperaDesde));
      fflush(stdout);
      abrirHost(u, "");
    } else if (fallback) {
      printf("[mkvfix] fallback relay unavailable or timed out\n");
      fflush(stdout);
      mkvfix_parar();
      nv_tpk_video_evento(EV_ERRO, -1, 0);
    } else {
      printf("[mkvfix] %s: opening the file directly\n",
             e == MKVFIX_SONDANDO ? "no answer from the check in time" : "nothing hidden");
      fflush(stdout);
      abrirHost(mfEspUrl, mfEspCab);
    }
    return;
  }
  if (pronto && !mf.sondou) mfSondar();
  if (!mf.sondou) return;
  e = mkvfix_estado();
  // SEEK SEGURADO (video_buscar): a TV nao recebe o seek enquanto a sonda
  // corre — num arquivo de indice escondido ela falha e vira "conexao caiu"
  // (log da TV, 23/10: o seek do Retomar saia ~300 ms antes do fim da sonda).
  // Sonda sem resposta em MF_SEGURA_MS: o seek vai cru, como antes.
  if (e == MKVFIX_SONDANDO) {
    if (mf.pend && SDL_GetTicks() - mf.pendEm >= MF_SEGURA_MS) {
      mf.pend = 0;
      printf("[mkvfix] no answer from the check in %u ms: seek to %.1f s goes to the TV as is\n",
             MF_SEGURA_MS, mf.pendAlvo);
      fflush(stdout);
      if (ativo && !parado) hostBuscar((int)(mf.pendAlvo * 1000.0), mf.pendGer);
    }
    return;
  }
  if (mf.pend) {
    Uint32 esperou = SDL_GetTicks() - mf.pendEm;
    mf.pend = 0;
    if (e == MKVFIX_PRECISA && !mf.ativo && !cv.ativo && ativo && !parado && esperou < 20000u) {
      printf("[mkvfix] seek to %.1f s held %u ms for the check\n", mf.pendAlvo, (unsigned)esperou);
      mfLigar(mf.pendAlvo, "seek asked during the check (the TV can't seek this file as served)");
      cv.reabSeekUsr = 1;
    } else if (mkvfix_ocultas() > 0 && !mf.ativo && !mf.reabriuLeg && !cv.ativo && ativo && !parado && pronto) {
      // A reabertura que esconde as legendas vem logo abaixo e usaria a
      // posicao de AGORA (o seek recem-mandado ainda nao chegou: 0 s). Log da
      // TV, 23/10: o Retomar em 459 s voltava ao inicio. Reabre ja no alvo.
      mf.reabriuLeg = 1;
      printf("[mkvfix] seek to %.1f s held %u ms for the check\n", mf.pendAlvo, (unsigned)esperou);
      mfLigar(mf.pendAlvo, "subtitle tracks hidden from the TV player (it hangs on some ASS drawings)");
      cv.reabSeekUsr = 1;
      return;
    } else if (ativo && !parado) {
      printf("[mkvfix] seek to %.1f s held %u ms for the check: the TV seeks it directly\n",
             mf.pendAlvo, (unsigned)esperou);
      fflush(stdout);
      hostBuscar((int)(mf.pendAlvo * 1000.0), mf.pendGer);
    } else
      atomic_store(&buscaAlvoMs, -1);   // o seek adiado foi descartado: alvo fora de voo
  }
  // Cabecalho sem ASS conhecido antes de abrir: a sonda de depois do pronto
  // achou legenda a esconder. Reabre cedo, uma vez, no ponto atual.
  if (mkvfix_ocultas() > 0 && !mf.ativo && !mf.reabriuLeg && !cv.ativo && ativo && !parado && pronto) {
    double agoraPos = posReal(), alvo;
    const char *de = NULL;
    mf.reabriuLeg = 1;
    alvo = video_tpk_mf_alvo(cv.reabrindo, cv.posMantida, reconBuscarMs,
                             mf.buscaEm ? SDL_GetTicks() - mf.buscaEm : 0xFFFFFFFFu, mf.buscaAlvo, agoraPos, &de);
    if (de && fabs(alvo - agoraPos) > 2.0) {
      printf("[mkvfix] reopening at %.1f s (%s, not the current %.1f s)\n", alvo, de, agoraPos);
      fflush(stdout);
    }
    mfLigar(alvo, "subtitle tracks hidden from the TV player (it hangs on some ASS drawings)");
    return;
  }
  // A TV recusou seek e nao ha o que consertar: diz uma vez, em vez do nada.
  if (atomic_load(&mfRecusas) > 0 && !mf.ativo && !mf.avisou && (e == MKVFIX_SEM_INDICE || e == MKVFIX_NORMAL)) {
    mf.avisou = 1;
    printf("[mkvfix] the TV refused a seek and the header has %s\n",
           e == MKVFIX_SEM_INDICE ? "no index to point to (nothing to fix)" : "its index listed (not the hidden-index case)");
    fflush(stdout);
    if (e == MKVFIX_SEM_INDICE) atomic_store(&mfAviso, 1);
  }
}
__attribute__((visibility("default")))
int video_tpk_aviso_busca(void) { return atomic_exchange(&mfAviso, 0); }

// Abre urlAtual no host. Serve a fonte nova e ao recarregar da reconexao.
static void abrirSessao(void) {
  hostInvalidar();
  // video_iniciar() NAO e chamada no .tpk (so video.c, o ramo da LG, a chama;
  // aqui o trailer usa video_iniciar_auto, que nao a chama), entao a flag do
  // texto simples ficava em 0 e toda faixa S_TEXT/UTF8 saia do mkvass como
  // "no-go: faixa nao e ASS" e voltava para a TV (2.0.1: 13 pessoas, 125 logs,
  // e nenhuma linha "e texto simples"). Ligada a cada sessao, antes de o app
  // escolher qualquer faixa.
  mkvass_aceitar_texto(1);
  mkvass_aceitar_imagem(1);   // PGS: o app decodifica e desenha (imgsub)
  atomic_store(&temErroDetalhe, 0);
  atomic_store(&pausaAck, 0);
  vigiaAtiva = 0;
  pthread_mutex_lock(&buscaGerTrava);
  buscaAlvoMs = buscaUltimoMs = -2;
  buscaGerFio = 0;   // sessao nova: os seeks da anterior morreram com ela
  buscaGerHost = 0;
  atomic_store(&buscaFalhouGer, 0);
  pthread_mutex_unlock(&buscaGerTrava);
  pthread_mutex_lock(&amTrava); am.valido = 0; amBusca = 0; pthread_mutex_unlock(&amTrava);   // seq continua: o player compara
  atomic_store(&posIncerta, 0);
  atomic_store(&vigiaReiniciar, 1);
  // Daqui ate o host assumir a sessao nova (hostAbrir devolve a geracao) um
  // EV_FIM publicado e sempre da sessao que esta saindo — a nova nem tem
  // player para terminar. O callback o segura em fimSessaoVelha. Marca antes
  // de zerar terminou: um EOF entre os dois ainda cairia na sessao nova.
  atomic_store(&hostSessao, 0);
  ativo = 1; pronto = falhou = terminou = tocando = 0;
  largura = altura = durMs = 0; bufferando = 1; bufferDesde = SDL_GetTicks(); bufPct = 0;
  // Convertendo um MKV, as listas sao as do ARQUIVO (montarListaConvertida) e
  // nao mudam com o player: troca, seek do progressivo e reconexao abrem outro
  // player, mas a legenda escolhida (overlay do app) e o menu ficam. As
  // faixas_fim do player novo so trocam o audio (0 legendas = releitura).
  if (!((cv.ativo || tb.ativo) && mkvN > 0)) {
    nAudio = 0; audioAtual = 0;
    // Pelo servidor com as legendas escondidas: a lista e a do arquivo e fica.
    if (!(legOcultas() && mkvN > 0)) { nLeg = 0; legAtual = -1; }
  }
  audioNaoSup = faixasLidas = audioLogado = 0;
  comecou = 0; comecouEm = 0; audioComecou = 0; audioPend = legPend = -1; legReescrever = -1;
  legEscrito = -1; seekNearWrite = 0; legEsperaSeekEm = 0;
  atomic_store(&legSeekChegou, 0);
  if (!travaLeg) travaLeg = SDL_CreateMutex();
  legendaLimpar(1);
  legendaMarcarEnvio(-1);
  if (travaLeg) { SDL_LockMutex(travaLeg); legCueSessao = 0; legAbriuEm = SDL_GetTicks(); SDL_UnlockMutex(travaLeg); }
  emTrailer = emCartao = 0;
  cartaoSemCover = 0;
  planoW = planoH = 0;
  temRoi = 0;
  sessao++;
  velEnviada = 100;   // Player novo no host: nasce em 1x
  if (!hAbrir) { falhou = 1; printf("[video] tpk: host sem player\n"); return; }
  if (tb.ativo) {
    // TorBox burn-in: the player reads TorBox's HLS (its token is in the URL);
    // no add-on headers go there.
    printf("[tbburn] player opens TorBox's stream (the original stays the media URL)\n");
    fflush(stdout);
    abrirHost(tb.url, "");
  } else if (cv.ativo) {
    // O player le do servidor local; os cabecalhos do addon sao da fonte (o
    // servidor ja os usa), nao do 127.0.0.1.
    cv.abriuEm = SDL_GetTicks(); cv.tocou = 0;
    // The prebuffer goes as a pseudo header that the host turns into
    // player_set_streaming_buffering_time (never sent).
    { char pre[48] = ""; int ms = dts_tpk_prebuffer_ms();
      if (ms > 0) snprintf(pre, sizeof pre, "X-Nuvio-Prebuffer: %d", ms);
      hostAbrir(cv.url, pre); }
  } else {
    char u[256];
    if (mf.ativo && mkvfix_url(u, sizeof u)) abrirHost(u, "");
    else {
      if (mf.ativo) {
        mf.ativo = 0;
        printf("[mkvfix] the local fix is gone: opening the file directly\n");
        fflush(stdout);
      }
      if (!cdnAbrir()) abrirHost(urlAtual, cabecalhos);
    }
  }
  // Depois do hAbrir: o host troca de sessao nele, e um aviso da sessao velha
  // emitido antes disso nao pode sobrar para matar a nova.
  atomic_store(&playerPreso, -2); atomic_store(&consultaLentaEm, 0);
  // Um EV_FIM que chegou antes de o host assumir a sessao nova e dessa sessao
  // encerrada: a troca ja aposentou o estado dela — a capa e a busca armadas
  // aqui sao da recarga. Descarta o aviso; fimConsumir derrubaria exatamente
  // o que a sessao nova montou.
  atomic_store(&fimSessaoVelha, 0);
  return;
}

static void guardarMkv(const MkvFaixa *fx, int n);
static int trilhaParaConverter(int tvLista);
static int trilhaPelaOrdem(void);
static int videoConvertivel(void);

// .tpk (owner 18/11): the saved point goes with the open (see "OPEN AT THE
// SAVED POINT" above). player.c calls this one; video_tocar alone = no point.
int video_tocar_retomada(const char *u, double segundos, double pct) {
  iniProx.seg = segundos > 0.0 ? segundos : 0.0;
  iniProx.pct = pct > 0.0 ? pct : 0.0;
  iniProx.estado = iniProx.seg > 1.0 || iniProx.pct > 0.0 ? 0 : -1;
  iniProx.enviado = iniProx.ms = 0;
  iniProx.armado = 1;
  return video_tocar(u);
}
int video_retomada_inicial_estado(void) { return ini.estado; }
// Every frame: the host's answer to the open at the point.
static void iniBombear(void) {
  if (!ini.enviado || ini.estado != 0) return;
  if (atomic_load(&iniHostFim)) {
    int ms = atomic_load(&iniHostMs);
    ini.estado = ms >= 0 ? 1 : -1;
    if (ms >= 0) printf("[video] saved point: the host started at %d ms (asked %d ms)\n", ms, ini.ms);
    else printf("[video] saved point: the host did not seek before Start; the app seeks after ready\n");
    fflush(stdout);
  } else if (pronto && tocando) {
    ini.estado = -1;
    printf("[video] saved point: playing with no answer from the host; the app seeks after ready\n");
    fflush(stdout);
  }
}

int video_tocar(const char *u) {
  pthread_mutex_lock(&infoTrava); memset(&infoTpk, 0, sizeof infoTpk); pthread_mutex_unlock(&infoTrava);
  if (iniProx.armado) ini = iniProx;
  else { memset(&ini, 0, sizeof ini); ini.estado = -1; }
  memset(&iniProx, 0, sizeof iniProx);
  atomic_store(&iniHostFim, 0); atomic_store(&iniHostMs, -1);
  retZerar();
  mkvfix_adiantar_soltar("another video");
  cdn.arquivo = 0;
  parado = 0; resgateAte = 0;
  if (cv.ativo || cv.sondando) convFechar();
  memset(&cv, 0, sizeof cv); cv.buscarMs = -1; naoSupPend = 0;
  if (tb.pend || tb.registrando) tbburn_cancelar();   // a re-add still waiting stops asking too
  tbDoaFechar(0);
  if (tb.tba) tba_fechar();
  tbr_encerrar();
  if (tb.origMarcado) tbburn_original_parou();
  memset(&tb, 0, sizeof tb);
  // As listas do titulo anterior nao passam para o convertido (que as mantem
  // em abrirSessao); no caminho de sempre abrirSessao ja as zerava.
  nAudio = nLeg = 0; audioAtual = 0; legAtual = -1;
  snprintf(urlAtual, sizeof urlAtual, "%s", u ? u : "");
  memset(&mf, 0, sizeof mf); atomic_store(&mfRecusas, 0); atomic_store(&mfAviso, 0);
  hostUrl[0] = hostCab[0] = 0;
  mkvfix_parar();
  // player.c supplies !ehCanal(): live must not open side connections to
  // IPTV providers, which can evict the playing session at the next HLS window.
  reconPermitida = reconProxima; reconProxima = 0;
  if (reconPermitida) capmkv_iniciar(urlAtual);
  else capmkv_zerar();
  mkv_geracao_avancar(&mkvGeracao); mkvN = 0; mkvDurArq = 0; mkvDurAviso = 0; faixasNovas = 0; mkvOlhou = 0; mkvSondarJa = 0; mkvNaoMkv = !reconPermitida;
  // Um fio da fonte anterior ainda na rede ve a geracao mudada e descarta.
  mkvEstado = urlAtual[0] && reconPermitida ? 1 : 0;
  pausaPedida = 0; reconPausa = -1;
  nv_recon_zerar(&recon);
  reconIniciou = 0; reconErroPend = 0; reconLinhaRede = 0;
  reconAudio = reconLeg = -1; reconFaixasPend = 0; reconBuscarMs = -1; reconBuscaUsr = 0;
  // Audio from another source marked for this title: the picture of this one
  // through the converter (video only), the audio from the donor server.
  memset(&dv, 0, sizeof dv);
  doadorTrackAntes = -1;
  doadorleg_cancelar();
  audioext_tocando_definir(0); audioext_carregando_definir(0);
  audioext_inicio_reproducao(urlAtual);
  extPedidoVisto = audioext_pedido_geracao(); extReabrirPend = 0;
  if (doadorPossivel() && doadorIniciar(0.0, "a donor is marked for this title")) return 1;
  // CABECALHO JA LIDO (pre-busca do mkvass, sem rede): um MKV so com DTS/TrueHD
  // ja abre convertido, sem o original mudo antes.
  // Lido sempre que a pre-busca trouxe o cabecalho: as legendas ASS decidem
  // a abertura pelo servidor local (mfEsperarAntes); o conversor, o resto.
  if (urlAtual[0] && reconPermitida) {
    char sondaUrl[sizeof urlAtual];
    unsigned char *cab = NULL; long cabN = 0;
    if (mkvSondaUrl(sondaUrl, sizeof sondaUrl) && mkvass_cabecalho(sondaUrl, &cab, &cabN)) {
      MkvFaixa *fx = calloc(MKV_MAX_FAIXAS, sizeof *fx);
      int n = fx ? mkv_faixas_do_trecho(cab, cabN, fx, MKV_MAX_FAIXAS, NULL, 0, NULL) : 0;
      if (n > 0) {
        printf("[mkv] sonda pelo trecho da pre-busca (%ld bytes, sem rede, antes de abrir): %d faixa(s)\n", cabN, n);
        guardarMkv(fx, n); mkvEstado = 3;
      }
      free(fx); free(cab);
      if (convPossivel()) { int t = mkvEstado == 3 ? trilhaParaConverter(-1) : 0;
        if (t > 0 && convIniciar(t, 0.0, i18n("cabecalho lido antes de abrir: so DTS/TrueHD"))) return 1;
        t = mkvEstado == 3 ? trilhaPelaOrdem() : 0;
        if (t > 0 && convIniciar(t, 0.0, "cabecalho lido antes de abrir: a ordem do audio escolhe uma faixa DTS/TrueHD")) return 1; }
    }
  }
  abrirSessao();
  return 1;
}

void video_definir_reconexao(int sim) { reconProxima = sim ? 1 : 0; }
int  video_recarregar(void) { return 0; }
int  video_reconectando(void) {
  return nv_recon_ativa(&recon) && (recon.pendente || !pronto) ? recon.tentativa : 0;
}
int  video_tpk_reconexao_preparo(void) { return video_reconectando() && reconPreparo; }
unsigned video_tpk_seek_segurado_ms(void) { return mf.pend ? (SDL_GetTicks() - mf.pendEm) | 1u : 0u; }

typedef struct { char url[sizeof urlAtual]; unsigned geracao; } PedidoMkv;

static void guardarMkv(const MkvFaixa *fx, int n) {
  int i;
  memcpy(mkvFx, fx, sizeof mkvFx);
  for (i = 0; i < n; i++)
    printf("[mkv] faixa num=%d tipo=%d codec=%s idioma=%s nome=%s forcada=%d canais=%d\n",
           fx[i].numero, fx[i].tipo, fx[i].codec, fx[i].idioma[0] ? fx[i].idioma : "-",
           fx[i].nome[0] ? fx[i].nome : "-", fx[i].forcado, fx[i].canais);
  fflush(stdout);
  mkvDurArq = mkv_ultima_duracao();
  mkvN = n;
  faixasNovas = 1;
}

static void *fioMkv(void *arg) {
  PedidoMkv *p = arg;
  MkvFaixa *fx = calloc(MKV_MAX_FAIXAS, sizeof *fx);
  int n;
  // #385: a sonda e leitura LATERAL ao video. Host que acabou de recusar
  // conexao (pre-busca da legenda, capitulos) nao recebe outra daqui.
  rede_lateral(1);
  // A geracao viaja ate a publicacao DTS: se este fio ja e de um titulo
  // anterior quando a sonda comeca ou termina, o resultado e descartado em
  // mkv.c sob dtsLock — nao basta conferir aqui, depois da escrita.
  n = fx ? mkv_faixas_geracao(p->url, fx, MKV_MAX_FAIXAS, &mkvGeracao, p->geracao) : 0;
  if (p->geracao == mkvGeracao) {
    printf("[mkv] sonda pela rede: %d faixa(s)\n", n);
    if (n > 0) guardarMkv(fx, n);
    else mkvNaoMkv = 1;
    mkvEstado = 3;
  }
  free(fx); free(p);
  return NULL;
}

// Codec de audio do MKV que a Samsung nao toca (DTS em todas as variantes,
// TrueHD, MLP). Puro: o teste do Mac chama por video_tpk_codec_recusado.
int video_tpk_codec_recusado(const char *codecId) {
  return codecId && (!strncmp(codecId, "A_DTS", 5) || !strncmp(codecId, "A_TRUEHD", 8) ||
                     !strncmp(codecId, "A_MLP", 5));
}

// --- conversao DTS/TrueHD -------------------------------------------------------
// A conversao pode acontecer nesta fonte? So no Tizen 6+ (pacotes NuvioTpk60/65
// e NuvioTpk) com o FFmpeg na .so (dts_tpk_disponivel), ajuste de teste ligado, fonte
// por http(s) e sem desistencia nesta fonte. MKV decide pelo cabecalho; MP4 (e o
// que nao e MKV) pela sonda do conversor, ao lado do original (convSondar).
static int convPossivel(void) {
  if (!reconPermitida || cv.desistiu || emTrailer || !urlAtual[0] || tb.ativo || tb.pend) return 0;
  if (strncmp(urlAtual, "http://", 7) && strncmp(urlAtual, "https://", 8)) return 0;
  if (proxyts_e_url(urlAtual) || dts_tpk_e_url(urlAtual)) return 0;
  if (ajustes_dts_tpk_modo() == DTSTPK_DESLIGADO || !videoConvertivel()) return 0;
  return dts_tpk_disponivel();
}

static int faixaRecusada(const MkvFaixa *m) { return m->tipo == 2 && video_tpk_codec_recusado(m->codec); }

// VIDEO QUE O CONVERSOR ACEITA: so HEVC e H.264 (dts_remux). VC-1 e MPEG-2 nao
// tocam pelo TS/HLS convertido na TV: esses arquivos ficam no original, como no
// master, sem a troca de player que so voltaria. Sem faixa de video lida
// (MP4, cabecalho ainda nao lido) quem decide e o conversor.
static int videoConvertivel(void) {
  for (int i = 0; i < mkvN; i++)
    if (mkvFx[i].tipo == 1)
      return !strcmp(mkvFx[i].codec, "V_MPEGH/ISO/HEVC") || !strcmp(mkvFx[i].codec, "V_MPEG4/ISO/AVC");
  return 1;
}

// A faixa (TrackNumber) a converter sem a pessoa pedir, ou 0. tvLista: quantas
// faixas de audio a TV listou (-1 = ainda nao se sabe). So quando NENHUMA faixa
// do arquivo toca na TV: arquivo misto segue no que ja toca (o menu oferece as
// outras). Entre as recusadas, a da ordem do audio, senao a primeira.
static int trilhaParaConverter(int tvLista) {
  int i, nArq = 0, nRec = 0, prim = 0, pre;
  if (tvLista > 0 || !videoConvertivel()) return 0;
  for (i = 0; i < mkvN; i++) {
    if (mkvFx[i].tipo != 2) continue;
    nArq++;
    if (!faixaRecusada(&mkvFx[i])) continue;
    nRec++;
    if (!prim) prim = mkvFx[i].numero;
  }
  if (!nRec || nRec != nArq) return 0;
  pre = trilhaPelaOrdem();   // a da ordem do audio (audioescolha.h), senao a primeira
  return pre ? pre : prim;
}

// A ORDEM DO AUDIO PELO CABECALHO, antes de a TV listar (abrir ja convertido,
// sem o original mudo antes): a faixa DTS/TrueHD que a ordem escolhe, ou 0
// (a escolhida a TV toca, ou nenhuma regra decide). A TV toca toda faixa de
// codec nao recusado.
static int trilhaPelaOrdem(void) {
  AudioCand c[MKV_MAX_FAIXAS];
  int num[MKV_MAX_FAIXAS], rec[MKV_MAX_FAIXAS];
  int i, n = 0, k, pode = convPossivel();
  if (!videoConvertivel()) return 0;
  for (i = 0; i < mkvN && n < MKV_MAX_FAIXAS; i++) {
    if (mkvFx[i].tipo != 2) continue;
    rec[n] = faixaRecusada(&mkvFx[i]); num[n] = mkvFx[i].numero;
    c[n].idioma = mkvFx[i].idioma; c[n].codec = mkvFx[i].codec; c[n].rotulo = mkvFx[i].nome;
    c[n].canais = mkvFx[i].canais;
    c[n].dts = rec[n] || audioesc_dts_truehd(mkvFx[i].codec, "");
    c[n].pode = !rec[n] || pode;
    c[n].numero = 0x40000000 | mkvFx[i].numero;   // same MKV identity as the converted menu
    n++;
  }
  k = audioesc_escolher(c, n, NULL);
  return k >= 0 && rec[k] ? num[k] : 0;
}

static const MkvFaixa *mkvTrack(int numero) {
  for (int i = 0; i < mkvN; i++) if (mkvFx[i].numero == numero) return &mkvFx[i];
  return NULL;
}

// "Dolby Digital 5.1" / "2.0": o que sai para a TV. "Estereo" tambem e Dolby
// Digital (AC3 2.0) desde 11/2026; antes era AAC 2.0 (dts_remux.h).
static const char *saidaRotulo(int canais) {
  if (!ajustes_dts_ac3()) return "Dolby Digital 2.0";
  return canais == 1 ? "Dolby Digital 1.0" : canais == 2 ? "Dolby Digital 2.0" : "Dolby Digital 5.1";
}

// rotulo + " → " + saida, cortando o rotulo (sem partir UTF-8) para caber.
static void rotuloConvertido(char *rot, size_t n, int canais) {
  char suf[40];
  size_t k, max;
  if (strstr(rot, "\xe2\x86\x92")) return;
  snprintf(suf, sizeof suf, " \xe2\x86\x92 %s", saidaRotulo(canais));
  max = n - 1 - strlen(suf);
  k = strlen(rot);
  if (k > max) {
    k = max;
    while (k > 0 && ((unsigned char)rot[k] & 0xC0) == 0x80) k--;
    rot[k] = 0;
  }
  strncat(rot, suf, n - strlen(rot) - 1);
}

// Legenda de imagem (PGS, VobSub, DVB): o player da TV nao lista. PGS o app
// decodifica e desenha; VobSub e DVB ficam fora da lista convertida, como no
// original.
static int legendaImagemMkv(const MkvFaixa *m) {
  return !strncmp(m->codec, "S_HDMV/", 7) || !strcmp(m->codec, "S_VOBSUB") || !strcmp(m->codec, "S_DVBSUB");
}

// As faixas de audio e as legendas de TEXTO do arquivo, na ordem das TrackEntry,
// com os rotulos (e o codec e o ordinal do mkvass, nas legendas) de faixasmkv.
// Audio: numero = -1, nada disso e faixa do player. Legenda: numero = posicao
// entre as de texto, como o player numera o mesmo arquivo no original: a
// legenda lembrada deste titulo (legmem) e o id da folha (legendasui) casam
// nos dois modos, e cada entrada tem id proprio.
static int listaDoArquivo(VideoFaixa *a, int *na, VideoFaixa *l, int *nl) {
  int i;
  *na = *nl = 0;
  for (i = 0; i < mkvN; i++) {
    VideoFaixa *f = NULL;
    if (mkvFx[i].tipo == 2 && *na < MAX_FAIXAS) f = &a[(*na)++];
    else if (mkvFx[i].tipo == 17 && (!legendaImagemMkv(&mkvFx[i]) || faixasmkv_imagem_overlay(mkvFx[i].codec)) &&
             *nl < MAX_FAIXAS) f = &l[(*nl)++];
    if (!f) continue;
    memset(f, 0, sizeof *f);
    f->numero = mkvFx[i].tipo == 17 ? *nl - 1 : -1;
    f->ordinalMkv = -1; f->stream_index = -1; f->stream_id = mkvFx[i].numero;
    snprintf(f->idioma, sizeof f->idioma, "%s", mkvFx[i].idioma);
  }
  faixasmkv_aplicar(a, *na, l, *nl, mkvFx, mkvN);
  for (i = 0; i < *na; i++) {
    const MkvFaixa *m = mkvTrack(a[i].stream_id);
    if (m && faixaRecusada(m)) rotuloConvertido(a[i].rotulo, sizeof a[i].rotulo, m->canais);
  }
  return *na + *nl;
}

// Convertendo: o menu mostra o arquivo inteiro (a do player e so a AC3). A
// legenda escolhida segue a mesma faixa do arquivo (pelo ordinal do mkvass),
// venha a lista anterior do player ou desta mesma funcao.
static int montarListaDoador(VideoFaixa *a, int *sel);
static void montarListaConvertida(void) {
  static VideoFaixa a[MAX_FAIXAS], l[MAX_FAIXAS];
  int na, nl, i, sel = 0, ordLeg = legAtual >= 0 && legAtual < nLeg ? faixaLeg[legAtual].ordinalMkv : -1;
  listaDoArquivo(a, &na, l, &nl);
  for (i = 0; i < na; i++) if (a[i].stream_id == cv.track) sel = i;
  // Audio from another source: the menu is the master's renditions, in its
  // order (the TV's own list, so a choice switches in place).
  if (dv.ativo) { int nd = montarListaDoador(a, &sel); if (nd > 0) na = nd; }
  memcpy(faixaAudio, a, sizeof faixaAudio); memcpy(faixaLeg, l, sizeof faixaLeg);
  audioAtual = sel; nAudio = na; nLeg = nl;
  if (legAtual >= nLeg) legAtual = -1;
  if (ordLeg >= 0) for (i = 0; i < nl; i++) if (l[i].ordinalMkv == ordLeg) legAtual = i;
  printf("[dts-tpk] menu: %d audio e %d legenda(s) de texto do arquivo; tocando faixa %d (%s)%s\n", na, nl, cv.track,
         na ? faixaAudio[sel].rotulo : "-", legAtual >= 0 ? i18n(", legenda escolhida mantida") : "");
  fflush(stdout);
}

// Legendas escondidas da TV (mkvfix.h): a TV nao lista as de texto, entao o
// menu de legendas e o do ARQUIVO, como no convertido. Os numeros seguem os do
// original (legmem e a folha casam); nada disso e escrito no player
// (video_escolher_legenda). A escolhida fica, pelo ordinal do mkvass.
static void legendasDoArquivo(void) {
  static VideoFaixa a[MAX_FAIXAS], l[MAX_FAIXAS];
  int na, nl, i, ordLeg = legAtual >= 0 && legAtual < nLeg ? faixaLeg[legAtual].ordinalMkv : -1;
  listaDoArquivo(a, &na, l, &nl);
  memcpy(faixaLeg, l, (size_t)nl * sizeof *l);
  nLeg = nl;
  legAtual = -1;
  if (ordLeg >= 0) for (i = 0; i < nl; i++) if (l[i].ordinalMkv == ordLeg) legAtual = i;
  printf("[mkvfix] subtitle menu: %d subtitle(s) from the file (hidden from the TV, drawn by the app)%s\n",
         nl, legAtual >= 0 ? i18n(", legenda escolhida mantida") : "");
  fflush(stdout);
}

// TorBox burn-in: the file's tracks, the burned subtitle and the audio TorBox
// plays chosen (by their places among the file's tracks of their kind).
static void montarListaQueimada(void) {
  static VideoFaixa a[MAX_FAIXAS], l[MAX_FAIXAS];
  int na, nl, i;
  listaDoArquivo(a, &na, l, &nl);
  memcpy(faixaAudio, a, (size_t)na * sizeof *a); memcpy(faixaLeg, l, (size_t)nl * sizeof *l);
  nAudio = na; nLeg = nl; audioAtual = 0; legAtual = -1;   // Main/Second are Nuvio's overlay (faixas.c)
  { int quer = tb.tba && tba_audio() >= 0 ? tba_audio() : tb.audio;   // Nuvio's track, else TorBox's
    for (i = 0; i < na; i++) if (tbIdxAudioDe(&a[i], i) == quer) audioAtual = i; }
  for (i = 0; i < nl; i++) if (l[i].ordinalMkv == tb.sub) tb.leg = i;
  printf("[tbburn] menu: %d audio and %d subtitle(s) from the file; burned subtitle %d, audio %d\n", na, nl, tb.leg, audioAtual);
  fflush(stdout);
  // Another source's audio on the burned picture: the audio menu is the
  // donor master's renditions (the TV's own list), as on the converter.
  if (dv.ativo && dv.tb && doa_pronto()) {
    int sel = 0, nd = montarListaDoador(a, &sel);
    if (nd > 0) { memcpy(faixaAudio, a, (size_t)nd * sizeof *a); nAudio = nd; audioAtual = sel; }
  }
}

// Original tocando: as faixas DTS/TrueHD do arquivo entram no FIM da lista do
// player, para a pessoa poder escolher uma (converte na hora).
static void acrescentarRecusadas(void) {
  static VideoFaixa a[MAX_FAIXAS], l[MAX_FAIXAS];
  int na, nl, i, n = 0;
  if (cv.recusadas) return;
  cv.recusadas = 1;            // uma vez por lista do player (e nao a cada quadro)
  if (!convPossivel()) return;
  listaDoArquivo(a, &na, l, &nl);
  for (i = 0; i < na && nAudio < MAX_FAIXAS; i++) {
    const MkvFaixa *m = mkvTrack(a[i].stream_id);
    if (!m || !faixaRecusada(m)) continue;
    faixaAudio[nAudio++] = a[i];
    n++;
  }
  if (n) {
    printf("[dts-tpk] menu: %d faixa(s) DTS/TrueHD do arquivo acrescentadas ao audio da TV (convertem se escolhidas)\n", n);
    fflush(stdout);
  }
}

static const char *nomeModo(int m) { return dts_tpk_modo_nome(m); }

// Posicao da faixa entre as de AUDIO do arquivo (0, 1, ...): e assim que o
// conversor a acha (o FFmpeg nao expoe o TrackNumber do Matroska).
static int ordinalAudio(int numero) {
  int i, k = 0;
  for (i = 0; i < mkvN; i++) {
    if (mkvFx[i].tipo != 2) continue;
    if (mkvFx[i].numero == numero) return k;
    k++;
  }
  return -1;
}

// Abre a sessao do conversor (a sonda roda num fio). 0: servidor/FFmpeg indisponivel.
static int convAbrirSessao(int ordinal, int modo, double pos, char *url, size_t n) {
  dts_remux_set_audio_offset_ms(ajustes_audio_offset_ms());
  dts_engine_set_normalize(ajustes_audio_normalizar());
  dts_remux_set_hdr10p_strip(ajustes_hdr10p_strip());   // #605
  if (dts_tpk_abrir(urlAtual, cabecalhos, ordinal, !ajustes_dts_ac3(), modo, pos, url, n))
    return 1;
  printf("[dts-tpk] conversao nao comecou (servidor/FFmpeg indisponivel); fica o original\n");
  fflush(stdout);
  cv.desistiu = 1;
  return 0;
}

static int modoProg(int modo) { return modo == DTSTPK_PROG_TS; }

// O video do arquivo (codec do MKV, "?" sem cabecalho): a recusa do HLS e
// lembrada por ele.
static const char *codecVideoMkv(void) {
  for (int i = 0; i < mkvN; i++) if (mkvFx[i].tipo == 1) return mkvFx[i].codec;
  return "?";
}
// Codecs de video cujo HLS o player recusou nesta execucao (Tizen 4/5, entrega
// Auto). POR CODEC desde o log 1 do testador (11/2026): uma recusa de HEVC
// mandava todo H.264 seguinte para o TS continuo (1o quadro 21.8 s, cada seek
// um fluxo novo), e H.264 tocava bem em HLS.
#define HLS_RECUSAS 4
static char hlsRecusou[HLS_RECUSAS][32];
static int hlsRecusadoNeste(void) {
  const char *c = codecVideoMkv();
  for (int i = 0; i < HLS_RECUSAS; i++) if (hlsRecusou[i][0] && !strcmp(hlsRecusou[i], c)) return 1;
  return 0;
}
static void hlsMarcarRecusa(void) {
  const char *c = codecVideoMkv();
  if (hlsRecusadoNeste()) return;
  for (int i = 0; i < HLS_RECUSAS; i++)
    if (!hlsRecusou[i][0]) { snprintf(hlsRecusou[i], sizeof hlsRecusou[i], "%s", c); return; }
  memmove(hlsRecusou[0], hlsRecusou[1], sizeof hlsRecusou[0] * (HLS_RECUSAS - 1));   // cheio: sai o mais velho
  snprintf(hlsRecusou[HLS_RECUSAS - 1], sizeof hlsRecusou[0], "%s", c);
}
// Modo em que uma conversao NOVA abre. Nos hosts 6+ e o do ajuste (HLS). No
// Tizen 4/5 (tpk45.h, entrega Auto): HLS ate o player recusar o HLS para este
// codec de video nesta execucao do app.
static int modoDeAbrir(void) {
  int m = ajustes_dts_tpk_modo();
  // Settings only give HLS or Off; an explicit continuous TS (tests) stays.
  if (m != DTSTPK_HLS || !tpk45_ativo()) return m;
  switch (tpk45_entrega()) {
    case TPK45_ENTREGA_CONTINUO: return DTSTPK_PROG_TS;
    case TPK45_ENTREGA_HLS: return DTSTPK_HLS;
    default: return hlsRecusadoNeste() ? DTSTPK_PROG_TS : DTSTPK_HLS;
  }
}

// Outro player no meio de uma fonte que ja tocou: o app ve um seek ate o
// convertido mostrar quadro de novo (convBombear solta).
static void convReabrir(double alvo, const char *porque) {
  if (!cv.fonteTocou) return;
  // #728: operacao NOVA — reinicia a permissao, o ack e o relogio do pouso
  // (o chamador do seek do usuario rearma reabSeekUsr na volta).
  cv.reabrindo = 1; cv.posMantida = alvo; cv.reabriuEm = SDL_GetTicks();
  cv.reabTocandoEm = 0; cv.reabSeekUsr = 0; cv.reabAck = 0; cv.reabGer = 0;
  printf("[dts-tpk] reabrindo o convertido em %.1f s (%s): para o app e um seek\n", alvo, porque);
  fflush(stdout);
}

// O player passa a ler o fluxo convertido `url`, que comeca em `pos` da fonte.
static void convTrocar(int track, int modo, double pos, const char *url) {
  // Erro ainda nao tratado neste instante e do player que sai (o original que
  // recusou o audio, o Prepare dele que falhou): nao derruba o convertido.
  if (reconErroPend) {
    printf("[dts-tpk] player error 0x%x of the original, pending at the switch: dropped\n", (unsigned)reconErroCod);
    fflush(stdout);
    reconErroPend = 0; reconLinhaRede = 0;
  }
  cv.ativo = 1; cv.sondando = 0; cv.track = track; cv.modo = modo; cv.inicio = pos;
  cv.prog = modoProg(modo);
  snprintf(cv.url, sizeof cv.url, "%s", url);
  cv.desloc = 0; cv.deslocOk = !cv.prog; cv.tocou = cv.jaTocou = 0;
  cv.buscarMs = !cv.prog && pos > 1.0 ? (int)(pos * 1000.0) : -1;
  cv.seekPend = 0; cv.voltar = 0;
  cv.posConhecida = pos;
  convReabrir(pos, i18n("troca para o convertido"));
  // A lista do arquivo ja, antes do player novo responder: a legenda escolhida
  // no original (texto, desenhado pelo overlay do app lendo a fonte) segue na
  // mesma faixa, e abrirSessao nao a zera (ver la).
  if (mkvN > 0) montarListaConvertida();
  faixasNovas = 1;
  abrirSessao();
}

// Menu entries from the donor server's renditions: "Polish · E-AC3 5.1 · <the
// other source>". numero = the TV's track index (the master's order).
static int montarListaDoador(VideoFaixa *a, int *sel) {
  DoaRendicao r[MAX_FAIXAS];
  int n = doa_rendicoes(r, MAX_FAIXAS), i, atual = doa_audio();
  for (i = 0; i < n; i++) {
    VideoFaixa *f = &a[i];
    char cod[24], c[8];
    memset(f, 0, sizeof *f);
    f->numero = i; f->ordinalMkv = -1; f->stream_index = -1; f->stream_id = -1;
    snprintf(f->idioma, sizeof f->idioma, "%s", r[i].lingua);
    snprintf(f->codec, sizeof f->codec, "%s", r[i].codec);
    f->canais = r[i].canais;
    snprintf(cod, sizeof cod, "%s", !strcmp(r[i].codec, "eac3") ? "E-AC3" : !strcmp(r[i].codec, "ac3") ? "AC3" :
             !strcmp(r[i].codec, "aac") ? "AAC" : !strcmp(r[i].codec, "flac") ? "FLAC" : !strcmp(r[i].codec, "opus") ? "Opus" : r[i].codec);
    snprintf(c, sizeof c, "%s", r[i].canais == 6 ? "5.1" : r[i].canais == 8 ? "7.1" : r[i].canais == 2 ? "2.0" : r[i].canais == 1 ? "1.0" : "");
    snprintf(f->rotulo, sizeof f->rotulo, "%s · %s%s%s%s%.40s", r[i].lingua[0] ? i18n(ling_nome(r[i].lingua)) : (r[i].nome[0] ? r[i].nome : i18n("Áudio")),
             cod, c[0] ? " " : "", c, r[i].fonte ? " · " : "", r[i].fonte ? audioext_nome() : "");
    dv.chave[i] = r[i].chave; dv.r[i] = r[i];
    if (r[i].chave == atual) *sel = i;
  }
  dv.nR = n;
  if (n > 0) {
    printf("[doador] menu: %d rendition(s) (the TV listed %d%s); playing %s\n", n, dv.nTv,
           dv.nTv == n ? ", a choice switches in place" : dv.nTv ? ", NOT 1:1: a choice reopens" : "", a[*sel].rotulo);
    fflush(stdout);
  }
  return n;
}

// A donor is marked for this title (BLUE in the source list) and this is
// another source of it: its picture, the donor's audio.
static int doadorPossivel(void) {
  if (!reconPermitida || emTrailer || parado || !urlAtual[0] || !audioext_pedido(urlAtual)) return 0;
  return doadorFonteServe();
}
static int doadorFonteServe(void) {
  if (strncmp(urlAtual, "http://", 7) && strncmp(urlAtual, "https://", 8)) return 0;
  if (strstr(urlAtual, ".m3u8") || proxyts_e_url(urlAtual) || dts_tpk_e_url(urlAtual)) return 0;
  return doa_disponivel() && dts_tpk_disponivel();
}
static int convAbrirSessao(int ordinal, int modo, double pos, char *url, size_t n);
static void convTrocar(int track, int modo, double pos, const char *url);
// The donor's opening options from the pick: its track picked by hand, the
// series memory's track, the languages (the one picked for this title, the
// one remembered by hand, the account's first and second audio languages).
static void doadorOpcoes(DoaAbrir *o, AudioExtFaixa *h, char *langs, size_t nl) {
  const AudioLembrada *lem = audioesc_tem_lembrada() ? audioesc_lembrada() : NULL;
  snprintf(langs, nl, "%s,%s,%s,%s", audioext_idioma(), lem && lem->idioma[0] ? lem->idioma : "", ling_audio(), ling_audio2());
  o->doador = audioext_url(); o->doador_cab = audioext_cabecalhos(); o->doador_nome = audioext_nome();
  o->doador_lingua = langs; o->doador_padrao = 1; o->doador_ms = audioext_offset_ms();
  o->doador_faixa = audioext_faixa() >= 0 ? audioext_faixa() + 1 : 0;
  o->doador_ppm = audioext_velocidade();
  o->seguir = ajustes_audio_externo_seguir();
  if (audioext_faixa_dica(h)) {
    o->dica_lingua = h->idioma; o->dica_codec = h->codec; o->dica_titulo = h->titulo; o->dica_canais = h->canais;
  }
}
// Opens the donor server's session on `conv` (the converter in video-only
// mode, already open) and switches the player to it at `pos`.
// ONLY THE CHOSEN TRACK GOES TO THE TV (owner 18/11, after the 4K test row:
// "Only the chosen one" started where "All" and "At most 6" did not). The
// master carries the picture and the one audio track playing; the file's own
// tracks come back through video_escolher_audio_arquivo (a reopen in place).
#define DOA_REND_LIMITE 1
static VideoFaixa arqSnap[MAX_FAIXAS];
static int arqSnapN;
static int doadorSessaoV(const char *conv, double pos, const char *motivo, int variante) {
  char url[256], langs[64];
  AudioExtFaixa h;
  DoaAbrir o;
  memset(&o, 0, sizeof o); memset(&h, 0, sizeof h);
  // The file's own track to offer first among its renditions: the one that
  // played before (subtitle-rewrite 9c62d57: the session's track is the one
  // asked for, never a blind 0).
  o.video = conv; o.orig = urlAtual; o.cab = cabecalhos;
  o.audio = doadorTrackAntes >= 0 ? ordinalAudio(doadorTrackAntes) : 0;
  if (o.audio < 0) o.audio = 0;
  o.variante = variante;
  o.rend_limite = DOA_REND_LIMITE;
  doadorOpcoes(&o, &h, langs, sizeof langs);
  doa_definir_casa(ling_casa);
  doadorleg_cancelar();
  // The file's own tracks as the menu had them (a non-MKV file has no header
  // list): the language page keeps offering them while the donor plays.
  if (!dv.ativo) { memcpy(arqSnap, faixaAudio, sizeof arqSnap); arqSnapN = nAudio; }
  if (!doa_abrir(&o, url, sizeof url)) return 0;
  memset(&dv, 0, sizeof dv);
  snprintf(dv.conv, sizeof dv.conv, "%s", conv);
  dv.ativo = 1; dv.gerVista = audioext_offset_geracao(); dv.variante = variante;
  dv.seekMs = audioext_offset_ms(); dv.seekPpm = audioext_velocidade();
  audioext_tocando_definir(0);
  audioext_carregando_definir(1);
  printf("[doador] this source's picture with the audio of \"%.80s\" (offset %+d ms, track %d%s, languages %s) from %.1f s; why: %s\n",
         audioext_nome(), audioext_offset_ms(), audioext_faixa(), o.dica_lingua ? ", series hint" : "", langs, pos, motivo);
  fflush(stdout);
  convTrocar(0, DTSTPK_HLS, pos, url);
  return 1;
}
static int doadorSessao(const char *conv, double pos, const char *motivo) { return doadorSessaoV(conv, pos, motivo, 0); }
// AUDIO FROM ANOTHER SOURCE WITH TORBOX BURN-IN (owner 26/11/2026): the same
// connections as Passthrough (TorBox's segments + one audio connection).
// tbDoaGerFalhou: the pick that gave up on the burned picture (not retried).
static unsigned tbDoaGerFalhou = ~0u;
static int tbDoaQuer(void) {
  return urlAtual[0] && !emTrailer && audioext_pedido(urlAtual) && reconPermitida && doadorFonteServe() &&
         doa_disponivel() && tba_disponivel() && audioext_pedido_geracao() != tbDoaGerFalhou;
}
// Opens TorBox's video-only session and the donor server's over it: tb.url
// = the donor's master. 0 = could not (Passthrough or TorBox's audio then).
static int tbDoaAbrir(const char *m, int aud) {
  char v[256], url[256], langs[64];
  AudioExtFaixa h;
  DoaAbrir o;
  if (!tba_abrir_video(m, urlAtual, v, sizeof v)) { printf("[doador] burn-in: TorBox's video-only session did not open\n"); return 0; }
  memset(&o, 0, sizeof o); memset(&h, 0, sizeof h);
  o.video = v; o.orig = urlAtual; o.cab = cabecalhos;
  o.audio = aud >= 0 ? aud : 0;
  o.tb_video = 1;
  o.rend_limite = DOA_REND_LIMITE;
  doadorOpcoes(&o, &h, langs, sizeof langs);
  doa_definir_casa(ling_casa);
  doadorleg_cancelar();
  if (!dv.ativo) { memcpy(arqSnap, faixaAudio, sizeof arqSnap); arqSnapN = nAudio; }
  if (!doa_abrir(&o, url, sizeof url)) {
    printf("[doador] burn-in: the audio server did not start: Passthrough instead\n");
    tba_fechar();
    return 0;
  }
  memset(&dv, 0, sizeof dv);
  dv.ativo = 1; dv.tb = 1; dv.gerVista = audioext_offset_geracao();
  dv.seekMs = audioext_offset_ms(); dv.seekPpm = audioext_velocidade();
  dv.prontoEm = 0;
  audioext_tocando_definir(0);
  audioext_carregando_definir(1);
  extPedidoVisto = audioext_pedido_geracao();
  snprintf(tb.url, sizeof tb.url, "%s", url);
  printf("[doador] burn-in: TorBox's burned picture with the audio of \"%.80s\" (offset %+d ms, track %d%s, languages %s, file audio %d)\n",
         audioext_nome(), audioext_offset_ms(), audioext_faixa(), o.dica_lingua ? ", series hint" : "", langs, o.audio);
  return 1;
}
// The donor gave up on the burned picture: the burned stream with this file's
// audio (Passthrough or TorBox's, as set), where it is. A backup copy queued
// by audioext_falhou is a new pick: it opens instead.
static void tbDoaDesistir(const char *motivo) {
  double p = video_pos();
  char m[sizeof tb.urlTb];
  printf("[doador] gave up on TorBox's burned picture at %.1f s: %s\n", p, motivo);
  fflush(stdout);
  tbDoaGerFalhou = audioext_pedido_geracao();
  audioext_falhou(motivo);
  tbDoaFechar(0);
  if (mkvN > 0) montarListaQueimada();
  if (!tb.ativo || !tb.urlTb[0]) return;
  snprintf(m, sizeof m, "%s", tb.urlTb);
  tbUrlPlayer(m);
  extPedidoVisto = audioext_pedido_geracao(); extReabrirPend = 0;
  tbReabrir(p);
}
// The donor could not play (it did not open, the TV never asked for its
// audio, the player did not prepare): the audio that played before the pick,
// at the same place. A DTS file's converted track converts again (owner's log
// 17/11: the old way reopened the raw file and the TV, refusing DTS, played a
// FLAC commentary). Another copy of the same version comes first when there is
// one (audioext_falhou queues it).
static void doadorDesistir(const char *motivo);
// Before the first frame: one retry with the master's form 1 (subtitle-rewrite
// keeps one retry in the same mode before burn-in turns off), then give up.
static void doadorSemComecar(const char *motivo) {
  double p = cv.seekPend ? cv.seekAlvo : cv.inicio;
  char conv[256];
  if (dv.tb) { tbDoaDesistir(motivo); return; }
  if (!dv.variante && dv.conv[0]) {
    printf("[doador] did not start: %s; retrying once at %.1f s with the master's form 1 (CODECS, BANDWIDTH capped)\n", motivo, p);
    fflush(stdout);
    snprintf(conv, sizeof conv, "%s", dv.conv);
    if (doadorSessaoV(conv, p, "retry: the first form did not start", 1)) return;
  }
  printf("[doador] did not start after the retry: %s\n", motivo);
  fflush(stdout);
  doadorDesistir(i18n("the TV player did not start its audio"));
}
static void tbDoaDesistir(const char *motivo);
static void doadorDesistir(const char *motivo) {
  double p = cv.jaTocou ? video_pos() : cv.seekPend ? cv.seekAlvo : cv.inicio;
  int track = doadorTrackAntes;
  if (dv.tb) { tbDoaDesistir(motivo); return; }
  printf("[doador] gave up at %.1f s: %s; %s\n", p, motivo,
         track >= 0 ? "the file's converted track again (DTS/TrueHD -> AC3)" : "the file's own audio through the TV player");
  fflush(stdout);
  // A copy of the same version, or the placeholder's retry, is queued by
  // audioext_falhou: the menu's generation reopens it once this plays.
  audioext_falhou(motivo);
  convFechar();
  cv.ativo = 0; cv.prog = 0; cv.deslocOk = 1;
  if (track >= 0 && !parado && convIniciar(track, p, "back to the file's own audio (the other source did not play)")) return;
  cv.buscarMs = p > 1.0 ? (int)(p * 1000.0) : -1;
  convReabrir(p, i18n("volta ao audio da TV"));
  abrirSessao();
}
static int doadorIniciar(double pos, const char *motivo) {
  char conv[256];
  if (!convAbrirSessao(DTS_REMUX_NO_AUDIO, DTSTPK_HLS, pos, conv, sizeof conv)) {
    audioext_falhou(i18n("the converter is not available"));
    return 0;
  }
  if (!doadorSessao(conv, pos, motivo)) {
    dts_tpk_fechar(); cv.desistiu = 1;
    audioext_falhou(i18n("the audio server did not start"));
    return 0;
  }
  return 1;
}
// PRE-OPEN, THEN SWITCH (owner 18/11, log 13: each pick reopened the player
// at once and it waited for the donor, 3.6-13.1 s without a picture; a cold
// debrid node took 10.0 s and the 10 s deadline dropped the pick). The picked
// version's header is read first in a thread (doa_preabrir: warms the debrid
// node, DNS and TLS) while the audio in force keeps playing; the player
// switches only once it answered. No answer in DOA_PREABRIR_PRAZO_MS: the
// usual failure (a backup copy, the placeholder's retry, or the file's own
// audio), and nothing playing was touched.
#define DOA_PREABRIR_PRAZO_MS 25000
typedef struct { char *url, *cab; atomic_int estado, refs; char motivo[192]; } PreJob;
static PreJob *preJob;
static unsigned preGer;
static void preJobSoltar(PreJob *j) {
  if (!j || atomic_fetch_sub(&j->refs, 1) != 1) return;
  free(j->url); free(j->cab); free(j);
}
static void *preFio(void *u) {
  PreJob *j = u;
  char m[192];
  int r = doa_preabrir(j->url, j->cab, DOA_PREABRIR_PRAZO_MS, m, sizeof m);
  snprintf(j->motivo, sizeof j->motivo, "%s", m);
  atomic_store(&j->estado, r == 1 ? 1 : r == -3 ? -3 : -1);
  preJobSoltar(j);
  return NULL;
}
static void preAbandonar(const char *porque) {
  if (!preJob) return;
  printf("[doador] pre-open dropped: %s\n", porque);
  fflush(stdout);
  preJobSoltar(preJob);   // the thread frees it when it ends
  preJob = NULL;
}
// 1: switch now; 0: still opening (try again next tick); -1: it did not open
// (already handed to audioext_falhou).
static int prePronto(double p) {
  unsigned g = audioext_pedido_geracao();
  const char *u = audioext_url();
  int e;
  if (preJob && (preGer != g || strcmp(preJob->url, u ? u : ""))) preAbandonar("another pick");
  if (!preJob) {
    PreJob *j = calloc(1, sizeof *j);
    pthread_t t;
    if (!j || !(j->url = strdup(u ? u : "")) || !(j->cab = strdup(audioext_cabecalhos() ? audioext_cabecalhos() : ""))) {
      if (j) { free(j->url); free(j); }
      return 1;   // no memory for the thread: the old way
    }
    atomic_init(&j->estado, 0); atomic_init(&j->refs, 2);
    if (pthread_create(&t, NULL, preFio, j) != 0) { free(j->url); free(j->cab); free(j); return 1; }
    pthread_detach(t);
    preJob = j; preGer = g;
    audioext_carregando_definir(1);
    printf("[doador] pick at %.1f s: \"%.80s\" opens in the background first; the audio in force keeps playing (up to %d s)\n",
           p, audioext_nome(), DOA_PREABRIR_PRAZO_MS / 1000);
    fflush(stdout);
    return 0;
  }
  e = atomic_load(&preJob->estado);
  if (!e) return 0;
  if (e == 1) { preJobSoltar(preJob); preJob = NULL; return 1; }
  { char t[240];
    if (e == -3) snprintf(t, sizeof t, "%s", preJob->motivo);   // the placeholder: audioext retries it
    else snprintf(t, sizeof t, i18n("the other source did not open (%s): this source's own audio"), preJob->motivo);
    preJobSoltar(preJob); preJob = NULL;
    printf("[doador] the pick did not open (%s): nothing playing was touched\n", t);
    fflush(stdout);
    audioext_carregando_definir(0);
    audioext_falhou(t);
    // A donor was playing and the mark is gone (no backup copy): the file's
    // own audio, as the message says.
    if (dv.ativo && !audioext_pedido(urlAtual)) extReabrirPend = 1;
  }
  return -1;
}
// A pick in the audio menu (another version, another track of it, a backup
// copy, the placeholder's retry, or this file's own audio again): applied
// where the picture is. Another donor while one plays: only the donor
// server's session is new, the converter (the picture) stays open.
static void extReabrir(void) {
  int quer;
  double p;
  if (!urlAtual[0] || parado || emTrailer || terminou) { extReabrirPend = 0; preAbandonar("playback ended"); return; }
  if (!dv.ativo && !pronto) return;   // the TV player is still loading this source
  if (cv.reabrindo) return;           // a reopen in flight: next tick
  if (tb.pend) return;                // TorBox is asked for a burned stream: applied once it plays
  // TorBox's burned stream plays (owner 26/11/2026): the pick goes onto it
  // (tbUrlPlayer: the donor server over TorBox's video, or the file's audio
  // again), reopened where it is. A build without the servers: after it stops.
  if (tb.ativo) {
    if (!doa_disponivel() || !tba_disponivel() || !tb.urlTb[0]) return;
    extReabrirPend = 0;
    quer = tbDoaQuer();
    p = video_pos();
    if (!quer) preAbandonar("this file's own audio picked");
    if (quer) {
      int g = prePronto(p);
      if (!g) { extReabrirPend = 1; return; }
      if (g < 0) return;
    }
    if (!quer && !(dv.ativo && dv.tb)) return;   // nothing on the burned picture to change
    { char m[sizeof tb.urlTb];
      snprintf(m, sizeof m, "%s", tb.urlTb);
      printf("[doador] burn-in: %s at %.1f s: the burned stream reopens where it is\n",
             quer ? (dv.ativo ? "another pick" : "audio from another source picked") : "back to this file's own audio", p);
      fflush(stdout);
      tbUrlPlayer(m); }
    tbReabrir(p);
    return;
  }
  extReabrirPend = 0;
  quer = audioext_pedido(urlAtual) && reconPermitida && doadorFonteServe();
  p = video_pos();
  if (!quer) preAbandonar("this file's own audio picked");
  if (quer) {
    int g = prePronto(p);
    if (!g) { extReabrirPend = 1; return; }
    if (g < 0) return;
  }
  if (dv.ativo && quer) {
    char conv[256];
    snprintf(conv, sizeof conv, "%s", dv.conv);
    printf("[doador] another pick at %.1f s: new donor session, the converter stays\n", p);
    fflush(stdout);
    if (doadorSessao(conv, p, "picked in the audio menu")) return;
    audioext_falhou(i18n("the audio server did not start"));
    convDesistir("the audio server did not start");
    return;
  }
  if (dv.ativo) {
    // This file's own audio: the TV player again (a DTS file converts as
    // before, the converter's own logic decides).
    printf("[doador] back to this file's own audio at %.1f s\n", p);
    fflush(stdout);
    convFechar();
    cv.ativo = 0; cv.prog = 0; cv.deslocOk = 1;
    cv.buscarMs = p > 1.0 ? (int)(p * 1000.0) : -1;
    convReabrir(p, i18n("volta ao audio da TV"));
    abrirSessao();
    return;
  }
  if (!quer) return;
  if (cv.ativo || cv.sondando) {
    // The file's DTS was being converted: the donor session replaces it (the
    // file's own tracks are offered there too).
    printf("[doador] the DTS conversion gives way to the donor at %.1f s (track %d kept for a fallback)\n", p, cv.track);
    fflush(stdout);
    doadorTrackAntes = cv.ativo ? cv.track : -1;
    convFechar();
    cv.ativo = cv.sondando = 0;
  }
  doadorIniciar(p, "picked in the audio menu");
}
static void convDesistir(const char *motivo);
#define DOA_SEM_SEEK_MS 40   /* about one AC3 frame; = AUDIOEXT_AUTO_MIN_MS */
// WHICH AUDIO THE MATCH COMPARES (owner 18/11, doa_match_definir): the
// title's original language (TMDB; an anime id without it: Japanese), the
// file track picked in Audio sync > Scan again for this show, and one file
// track only on Tizen 4-5.5 or with little memory left (under 200 MB).
#define DOA_MATCH_LEVE_MB 200
// Tizen 4-5.5, or under DOA_MATCH_LEVE_MB free: the lighter match (one file
// track) and no refine per stretch of the edit map (owner 18/11: the extra
// comparison must not load older TVs).
static int doadorLeve(void) {
#ifdef NV_TPK40
  return 1;
#else
  long mb = memlog_livre_mb();
  return mb >= 0 && mb < DOA_MATCH_LEVE_MB;
#endif
}
static void doadorMatchOpcoes(void) {
  static int ioFeito;
  char l[16], c[24];
  int ch = 0, leve = doadorLeve();
  const char *orig = ling_original(), *alvo = audioext_alvo_atual();
  if (!ioFeito) { ioFeito = 1; audioext_match_io(dados_ler, dados_gravar_leve); }
  if ((!orig || !orig[0]) && alvo && (!strncmp(alvo, "kitsu:", 6) || !strncmp(alvo, "mal:", 4))) orig = "ja";
  audioext_match_faixa(l, sizeof l, c, sizeof c, &ch);
  printf("[doador] match settings: original language %s, %s%s%s, %s\n", orig && orig[0] ? orig : "unknown",
         l[0] ? "match against the file's " : "Auto", l, l[0] ? (c[0] ? " track (picked for this show)" : " track") : "",
         leve ? "one file track (older TV or low memory)" : "two file tracks allowed");
  fflush(stdout);
  doa_match_definir(orig ? orig : "", l, c, ch, leve);
}
// Each tick while the donor plays: the menu, "it plays" for the player screen,
// the donor's failure, and CH+/CH- (applied 700 ms after the last press).
static void doadorBombear(void) {
  Uint32 agora = SDL_GetTicks();
  char m[160];
  if (!dv.ativo) return;
  NV_PASSO("video: doadorBombear");
  if (doa_falhou(m, sizeof m)) {
    char t[220];
    snprintf(t, sizeof t, i18n("the file did not open for the audio server (%s)"), m);
    doadorDesistir(t);
    return;
  }
  // On TorBox's burned picture (convBombear does this on the converter's):
  // 15 s with the audio server ready, the player not prepared and no audio
  // segment asked for = the burned stream with this file's audio.
  if (dv.tb) {
    if (!dv.prontoEm && doa_pronto()) dv.prontoEm = agora ? agora : 1;
    if (!pronto && !dv.semAudioFeito && dv.prontoEm && (int)(agora - dv.prontoEm) > 15000 && doa_pedidos_audio() == 0) {
      dv.semAudioFeito = 1;
      snprintf(m, sizeof m, "the TV player asked for no audio segment in 15 s on the burned picture (%d request(s) to the audio server)",
               doa_pedidos());
      doadorSemComecar(m);
      return;
    }
  }
  if (!dv.avisos && doa_estado(m, sizeof m) < 0) {
    char t[220];
    dv.avisos = 1;
    snprintf(t, sizeof t, i18n("the other source did not open (%s): this source's own audio"), m);
    printf("[doador] the donor did not open (%s): %s\n", m,
           audioext_motivo_placeholder(m) ? "the debrid's placeholder clip, tried again" : "a backup copy, or this file's own audio");
    fflush(stdout);
    audioext_carregando_definir(0);
    audioext_falhou(t);
  }
  if (!dv.menuFeito && faixasLidas && doa_pronto()) { dv.menuFeito = 1; if (dv.tb) montarListaQueimada(); else montarListaConvertida(); }
  // The spike's numbers every 10 s: connections to the files' hosts, reader
  // memory, which source holds a connection, the last reconnection.
  { static Uint32 logEm;
    if ((int)(agora - logEm) >= 10000) { logEm = agora; doa_log(); } }
  // The playhead for the edit map, once a second (the server says when it
  // enters another stretch: event 5 below).
  { static Uint32 posEm;
    if (dv.mapaN >= 2 && pronto && (int)(agora - posEm) >= 1000) { posEm = agora; doa_posicao(dvPos()); } }
  if (dvJaTocou() && !audioext_tocando() && doa_audio() >= DOA_DOADOR(0)) {
    int corte = 0, vel = 0, ppm = 0;
    audioext_tocando_definir(1); audioext_carregando_definir(0);
    // Another cut or another speed: said once, when it plays.
    if (!dv.difFeita && doa_diferenca(&corte, &vel, &ppm)) {
      dv.difFeita = 1;
      audioext_diferenca(corte, vel);
      if (ppm && !audioext_velocidade()) audioext_velocidade_auto(ppm);
    }
    // THE SYNC (owner 17/11): always by itself when the other version's
    // audio starts. First level: the subtitles (quick, from the indexes).
    if (!dv.autoFeito) {
      dv.autoFeito = 1; dv.legEstado = 1;
      doadorleg_iniciar(dvPos());
    }
  }
  if (dv.legEstado == 1) {
    double k = 1, d = 0, conf = 0;
    char mt[160];
    int r = doadorleg_resultado(&k, &d, &conf, mt, sizeof mt);
    if (r > 0) {
      dv.legEstado = 2;
      doa_aplicar_legendas(k, d, conf);   // comes back as a match result (como 6): applied below
    } else if (r < 0) {
      dv.legEstado = 3;
      printf("[doador] subtitle match not possible (%s): %s\n", mt,
             dv.tb ? "no audio match on TorBox's burned picture, the offset stays as set" : "the audio match does it all (~40 s)");
      fflush(stdout);
      if (!dv.tb && !doa_dopasuj_ativo()) { doadorMatchOpcoes(); doa_dopasuj(1); }
    }
  }
  // THE EDIT MAP (owner 18/11): built on the subtitle worker right after the
  // answer; handed to the server once that answer is in force there.
  if (dv.legEstado == 2 && dv.mapaPode && !dv.mapaFeito) {
    DoaMapa mp;
    char mt[160];
    int r = doadorleg_mapa_resultado(&mp, mt, sizeof mt);
    if (r > 0) {
      dv.mapaFeito = 1; dv.mapaN = mp.n;
      if (mp.n >= 2) doa_mapa_definir(&mp, dvPos());
      else printf("[doador] edit map: one stretch, the donor lines up in one piece: nothing more after this scan\n");
      fflush(stdout);
    } else if (r < 0) {
      dv.mapaFeito = 1;
      printf("[doador] no edit map (%s): the playhead's offset for the whole file\n", mt);
      fflush(stdout);
    }
  }
  // Second level: the audio refine, once the subtitle offset is in force
  // (applied 700 ms after the result + the seek in place).
  if (dv.finoEm && (int)(agora - dv.finoEm) >= 0 && !dv.finoFeito && audioext_tocando() && doa_audio() >= DOA_DOADOR(0) &&
      !doa_dopasuj_ativo() && pronto && tocando) {
    dv.finoFeito = 1; dv.finoEm = 0;
    printf("[doador] audio refine starts (+-1 s around %+d ms)\n", audioext_offset_ms());
    fflush(stdout);
    doadorMatchOpcoes();
    doa_dopasuj_fino();
  }
  // The automatic match's outcome, and the follow's corrections (already
  // applied by the server: the live apply below must not seek for them).
  { DoaDopasuj r;
    int au = 0, mr = doa_dopasuj_resultado(&r, &au), ms = 0, ev;
    if (mr) {
      AudioExtDopasuj a;
      int c;
      memset(&a, 0, sizeof a);
      a.ms = r.ms; a.ppm = r.ppm; a.como = r.como; a.dica_ms = r.dica_ms; a.pesado = r.pesado; a.nkand = r.ncand; a.automatico = au;
      for (c = 0; c < r.ncand && c < 3; c++) { a.kand_ms[c] = r.cand_ms[c]; a.kand_pct[c] = r.cand_pct[c]; }
      printf("[doador] match result %d: offset %d ms speed %d ppm how %d%s hint %d ms heavy %d%s\n", mr, r.ms, r.ppm, r.como,
             r.como == 6 ? " (subtitles)" : r.como == 7 ? " (audio refine)" : "", r.dica_ms, r.pesado, au ? " (by itself)" : "");
      fflush(stdout);
      { unsigned g0 = audioext_offset_geracao();
        audioext_dopasuj_resultado(mr > 0, &a);
        // An audio refine's result goes into the next segments only, no seek
        // in place (owner 18/11).
        if (mr > 0 && r.como == 7 && audioext_offset_geracao() != g0) dv.semSeek = 1;
        // The subtitle answer: the edit map may come once it is in force in
        // the server (now, when it changed nothing).
        if (mr > 0 && r.como == 6 && audioext_offset_geracao() == g0) dv.mapaPode = 1; }
      // The subtitles placed it: the audio refines from there.
      if (mr > 0 && r.como == 6 && !dv.finoFeito && !dv.tb) dv.finoEm = (agora + 3000u) ? agora + 3000u : 1u;   // no refine on the burned picture
    }
    { int lento = 0;
      if (doa_doador_saude(&lento) && !extReabrirPend) {
        printf("[doador] the other version does not respond: back to this file's own audio\n"); fflush(stdout);
        audioext_lento_marcar(3);
        audioext_sem_resposta();
      } else if (lento) audioext_lento_marcar(2);
    }
    if ((ev = doa_seguir_evento(&ms)) != 0) {
      audioext_seguir_evento(ev, ms);
      // 4 the follow moved it, 5 the playhead entered another stretch of the
      // edit map: the server applied it already (no doa_desloc, no seek).
      if (ev == 4 || ev == 5) { dv.gerVista = audioext_offset_geracao(); dv.mudouEm = 0; dv.seekMs = audioext_offset_ms(); }
    } }
  // Each stretch's own audio refine, once, the first time playback is in it
  // with ~45 s of it ahead (the capture is ~40 s), after the first refine.
  // Not on Tizen 4-5.5 nor under 200 MB free (owner 18/11).
  // (After the first refine's result is taken and in force: no change pending.)
  if (!dv.tb && dv.mapaN >= 2 && dv.finoFeito && !dv.finoEm && !dv.mudouEm && !dv.semSeek && !doa_dopasuj_ativo() && pronto && tocando &&
      audioext_tocando() && doa_audio() >= DOA_DOADOR(0) && (int)(agora - dv.trechoProx) >= 0) {
    double p = video_pos(), ini = 0, fim = 0;
    int ref = 0, t = doa_mapa_trecho(p, &ini, &fim, &ref);
    dv.trechoProx = agora + 2000u;
    if (t >= 0 && ref == 0 && p - ini >= 2.0 && fim - p >= 45.0) {
      if (doadorLeve()) {
        static int dito;
        if (!dito) { dito = 1; printf("[doador] stretch refines skipped: Tizen 4-5.5 or under %d MB free (the first refine's shift only)\n", DOA_MATCH_LEVE_MB); }
      } else {
        printf("[doador] stretch %d (%.0f-%.0f s): its own audio refine starts at %.1f s\n", t + 1, ini < 0 ? 0.0 : ini, fim, p);
        fflush(stdout);
        doadorMatchOpcoes();
        doa_dopasuj_fino_trecho(t);
      }
    }
  }
  // Playing the file's own track (the donor's failed, or picked in the TV's
  // menu): not loading any more.
  if (dvJaTocou() && audioext_carregando() && doa_audio() >= 0 && doa_audio() < DOA_DOADOR(0) && doa_estado(NULL, 0) != 0)
    audioext_carregando_definir(0);
  { unsigned g = audioext_offset_geracao();
    if (g != dv.gerVista) { dv.gerVista = g; dv.mudouEm = agora ? agora : 1; } }
  if (dv.mudouEm && (int)(agora - dv.mudouEm) >= 700 && pronto) {
    double p = video_pos();
    int ms = audioext_offset_ms();
    dv.mudouEm = 0;
    doa_desloc(ms);
    if (dv.legEstado == 2 && !dv.mapaPode) dv.mapaPode = 1;   // the subtitle answer is in force: the map may come
    if (dv.semSeek && audioext_velocidade() == dv.seekPpm) {
      dv.semSeek = 0;
      printf("[doador] offset %+d ms (%+d ms, the audio refine's): the next segments carry it, no seek\n", ms, ms - dv.seekMs);
      dv.seekMs = ms;
      fflush(stdout);
      return;
    }
    dv.semSeek = 0;
    if (audioext_velocidade() == dv.seekPpm && abs(ms - dv.seekMs) < DOA_SEM_SEEK_MS) {
      printf("[doador] offset %+d ms (%+d ms from the one the player asked with): under %d ms, the next segments carry it, no seek\n",
             ms, ms - dv.seekMs, DOA_SEM_SEEK_MS);
      fflush(stdout);
      return;
    }
    dv.seekMs = ms; dv.seekPpm = audioext_velocidade();
    // The player holds segments with the old offset: a seek where it is makes
    // it drop them and ask again (spike: the TV test says whether it does).
    printf("[doador] offset %+d ms: seek in place at %.1f s so the player asks for the audio again\n", audioext_offset_ms(), p);
    fflush(stdout);
    video_buscar(p);
  }
}

static int convIniciar(int track, double pos, const char *motivo) {
  char url[256];
  int modo = modoDeAbrir();
  const MkvFaixa *m = mkvTrack(track);
  // Parado (Voltar, cartao de erro): a lista de faixas do arquivo que parou
  // nao reabre nada; so video_tocar comeca outra fonte.
  if (parado) return 0;
  if (!convAbrirSessao(ordinalAudio(track), modo, pos, url, sizeof url)) return 0;
  printf("[dts-tpk] convertendo a faixa %d do MKV (audio %d; %s %d canais%s%s) a partir de %.1f s, modo %s, saida %s; motivo: %s\n",
         track, ordinalAudio(track), m ? m->codec : "?", m ? m->canais : 0, m && m->idioma[0] ? ", " : "", m ? m->idioma : "", pos,
         nomeModo(modo), saidaRotulo(m ? m->canais : 6), motivo);
  if (tpk45_ativo())
    printf("[dts-tpk] 4/5: video of the file %s; opening as %s (%s%s)\n", codecVideoMkv(), nomeModo(modo), tpk45_marca(),
           hlsRecusadoNeste() ? "; the player refused HLS for this video codec earlier in this run" : "");
  fflush(stdout);
  convTrocar(track, modo, pos, url);
  return 1;
}

// HLS precisa do indice de quadros-chave inteiro (a playlist sai dele). MKV sem
// Cues nao tem: o mesmo audio sai pelo TS continuo, que busca por tempo. Uma vez
// por fonte; o 404/503 da playlist que o player ja pediu nao conta contra ele.
// `porque` NULL: o motivo e o erro do conversor (sem indice). Senao, o do player.
static void convRefazerProgPor(const char *porque) {
  char url[256];
  double pos = cv.inicio;
  int track = cv.track;
  printf("[dts-tpk] HLS nao serve para esta fonte (%s): refazendo no modo %s a partir de %.1f s\n",
         porque ? porque : dts_tpk_erro(), nomeModo(DTSTPK_PROG_TS), pos);
  fflush(stdout);
  convFechar();
  cv.refezProg = 1;
  if (!convAbrirSessao(track > 0 ? ordinalAudio(track) : -1, DTSTPK_PROG_TS, pos, url, sizeof url)) {
    cv.ativo = 0; cv.prog = 0; cv.deslocOk = 1;
    cv.buscarMs = pos > 1.0 ? (int)(pos * 1000.0) : -1;
    abrirSessao();
    return;
  }
  reconErroPend = 0;
  convTrocar(track, DTSTPK_PROG_TS, pos, url);
}
static void convRefazerProg(void) { convRefazerProgPor(NULL); }

// Tizen 4/5, entrega Auto: o player recusou o HLS antes de tocar (erro no
// Prepare, ou nao preparou). Uma vez por fonte, o mesmo audio sai pelo TS
// continuo, e as proximas conversoes desta execucao ja abrem nele.
// So com a sessao do conversor PRONTA (playlist servida): enquanto ele ainda le
// a fonte, a demora ou o erro nao dizem nada sobre o player aceitar HLS.
static int hlsPodeRecuar(void) {
  return tpk45_ativo() && tpk45_entrega() == TPK45_ENTREGA_AUTO && cv.modo == DTSTPK_HLS && !cv.prog && !cv.refezProg &&
         dts_tpk_estado() == DTSTPK_PRONTO;
}
static int hlsRecuar(const char *porque) {
  if (!hlsPodeRecuar()) return 0;
  hlsMarcarRecusa();
  printf("[dts-tpk] 4/5: the player did not take the HLS stream (%s; video of the file %s; picture %dx%d; what it asked the "
         "server is in the session summary below): one retry as continuous TS, and the next conversions of this run with "
         "this video codec open in it\n",
         porque, codecVideoMkv(), largura, altura);
  fflush(stdout);
  convRefazerProgPor(porque);
  return 1;
}

// SEM CABECALHO DE FAIXAS (MP4): quem sabe se ha
// DTS/TrueHD e o proprio conversor. A sonda dele roda AO LADO do original, que
// segue tocando; a troca so acontece quando ela acha a faixa (convBombear). Nao
// achou, ou a TV listou audio: nada muda e nada recarrega.
// So MP4 anunciado e VOD (duracao conhecida): uma sonda lateral em canal ao vivo
// abriria outra conexao na fonte, e ha provedor que derruba a primeira.
// A fonte foi anunciada como MP4, mas o fluxo ainda precisa do cabecalho
// Matroska (legendas embutidas / mkvfix, overlay, ordinais).
static int mkvSondaUrl(char *out, size_t n) {
  if (!out || n == 0) return 0;
  if (urlAtual[0] && mkvass_cabecalho(urlAtual, NULL, NULL)) { snprintf(out, n, "%s", urlAtual); return 1; }
  if (hostUrl[0] && mkvass_cabecalho(hostUrl, NULL, NULL)) { snprintf(out, n, "%s", hostUrl); return 1; }
  out[0] = 0;
  return 0;
}
static int mkvPrecisaCabecalho(void) {
  if (mkvN > 0) return 1;
  if (mf.ativo && mkvfix_ocultas() > 0) return 1;
  if (!fonteMp4) return 0;
  { char u[sizeof urlAtual]; return mkvSondaUrl(u, sizeof u); }
}
static int sondaMkvCabe(void) { return !fonteMp4 || mkvPrecisaCabecalho(); }
static int semCabecalho(void) { return fonteMp4 && durMs > 0 && !mkvPrecisaCabecalho(); }
static int faixasDaTv(void) {
  int i, n = 0;
  for (i = 0; i < nAudio; i++) if (faixaAudio[i].numero >= 0) n++;
  return n;
}
static void convSondar(int modo, const char *motivo) {
  if (parado || cv.ativo || cv.sondando || !convPossivel() || strstr(urlAtual, ".m3u8")) return;
  if (!convAbrirSessao(-1, modo, video_pos(), cv.url, sizeof cv.url)) return;
  cv.sondando = 1; cv.modo = modo;
  printf("[dts-tpk] %s, %s: o conversor procura DTS/TrueHD na fonte (modo %s); o original segue tocando\n",
         semCabecalho() ? "MP4" : "MKV", motivo, nomeModo(modo));
  fflush(stdout);
}

// Falha do convertido antes de tocar: volta ao original, na mesma posicao, e o
// aviso de sempre ("esta TV nao toca o audio") aparece (regra 4 do plano).
static void convDesistir(const char *motivo) {
  // Antes do primeiro quadro o player ainda nao tem posicao: vale onde o
  // convertido abriu (ou o seek pedido no meio).
  double pos = cv.jaTocou ? video_pos() : cv.seekPend ? cv.seekAlvo : cv.inicio;
  printf("[dts-tpk] desisti da conversao: %s; voltando a fonte original (sem som) em %.1f s\n", motivo, pos);
  fflush(stdout);
  convFechar();
  cv.ativo = 0; cv.desistiu = 1; cv.prog = 0; cv.deslocOk = 1;
  cv.buscarMs = pos > 1.0 ? (int)(pos * 1000.0) : -1;
  convReabrir(pos, i18n("volta ao original"));
  abrirSessao();
}

// A pessoa escolheu uma faixa que a TV toca: volta ao original na posicao e,
// quando as faixas chegarem, escolhe a de mesmo rotulo (cv.rotuloVolta).
static void convVoltar(void) {
  double pos = video_pos();
  printf("[dts-tpk] voltando ao audio da TV (%s) em %.1f s\n", cv.rotuloVolta, pos);
  fflush(stdout);
  convFechar();
  cv.ativo = 0; cv.prog = 0; cv.deslocOk = 1; cv.voltar = 1;
  cv.buscarMs = pos > 1.0 ? (int)(pos * 1000.0) : -1;
  convReabrir(pos, i18n("volta ao audio da TV"));
  abrirSessao();
}

// Cruza o arquivo com o que a TV listou. Roda a cada tick ate decidir, e loga
// uma vez por sessao quando ha codec recusado no arquivo.
static void avaliarAudioTv(void) {
  int i, nArq = 0, nRec = 0, nTv = 0;
  char lista[128] = "", recusados[48] = "";
  if (audioLogado || !faixasLidas || mkvN <= 0 || cv.ativo) return;
  // So as faixas do PLAYER contam (as DTS/TrueHD que o menu acrescenta, nao).
  for (i = 0; i < nAudio; i++) if (faixaAudio[i].numero >= 0) nTv++;
  for (i = 0; i < mkvN; i++) {
    const char *nome;
    if (mkvFx[i].tipo != 2) continue;
    nArq++;
    nome = faixasmkv_codec(mkvFx[i].codec);
    if (!nome[0]) nome = mkvFx[i].codec;
    if (strlen(lista) + strlen(nome) + 2 < sizeof lista) {
      if (lista[0]) strcat(lista, ",");
      strcat(lista, nome);
    }
    if (video_tpk_codec_recusado(mkvFx[i].codec)) {
      nRec++;
      if (!strstr(recusados, nome) && strlen(recusados) + strlen(nome) + 2 < sizeof recusados) {
        if (recusados[0]) strcat(recusados, "/");
        strcat(recusados, nome);
      }
    }
  }
  audioLogado = 1;
  if (!nRec) return;
  printf("[audio] TV recusou %s: faixas da TV=%d, no arquivo=%d [%s]%s\n", recusados, nTv, nArq, lista,
         nRec == nArq && nTv == 0 ? " -> sem audio tocavel" : "");
  fflush(stdout);
  if (nRec == nArq && nTv == 0) {
    int t = convPossivel() ? trilhaParaConverter(0) : 0;
    if (t > 0 && convIniciar(t, video_pos(), i18n("a TV nao listou audio e o arquivo so tem DTS/TrueHD"))) return;
    if (!cv.offLogado && ajustes_dts_tpk_modo() == DTSTPK_DESLIGADO) {
      cv.offLogado = 1;
      printf("[dts-tpk] teste Desligado: tocando o original (sem som), como o master\n");
      fflush(stdout);
    }
    audioNaoSup = 1;
  }
}

// 17/11 (remux de 145 faixas, 62 legendas de texto): legenda de TEXTO do
// arquivo que nao veio na lista do player entra como faixa so do app (numero
// < 0: o mkvass a colhe pelo ordinal e o overlay desenha, como no .tpk o texto
// ja vai), a mesma regra da LG (#510). So quando TODA linha de texto do player
// casou com o arquivo (tem codec): senao o ordinal dela e o do player e a
// mesma faixa apareceria duas vezes. Player com MENOS linhas que o arquivo e
// casamento que falhou: a lista de legendas passa a ser a do arquivo inteira
// (desenhada pelo app) enquanto nada foi escolhido; com uma escolha feita, a
// lista fica como esta e o log diz.
static void legendasDeTextoDoArquivo(void) {
  int k, jog = 0, semCodec = 0, arq = 0, antes = nLeg;
  for (k = 0; k < nLeg; k++) if (faixaLeg[k].numero >= 0) { jog++; if (!faixaLeg[k].codec[0]) semCodec++; }
  for (k = 0; k < mkvN; k++) if (mkvFx[k].tipo == 17 && faixasmkv_overlay(mkvFx[k].codec, 1)) arq++;
  if (!semCodec) {
    nLeg = faixasmkv_acrescentar_texto(faixaLeg, nLeg, MAX_FAIXAS, mkvFx, mkvN);
    if (nLeg > antes)
      printf("[mkv] %d legenda(s) de texto do arquivo fora da lista do player (%d linhas): entram desenhadas pelo app\n",
             nLeg - antes, jog);
  } else if (jog < arq && legAtual < 0) {
    int r = 0;
    for (k = 0; k < nLeg; k++) if (faixaLeg[k].numero < 0) faixaLeg[r++] = faixaLeg[k];   // as do app ficam
    nLeg = faixasmkv_acrescentar_texto(faixaLeg, r, MAX_FAIXAS, mkvFx, mkvN);
    printf("[mkv] o player listou %d legenda(s) de texto e o arquivo tem %d, sem casar (%d sem rotulo): "
           "a lista passa a ser a do arquivo, desenhada pelo app\n", jog, arq, semCodec);
  } else if (jog < arq) {
    printf("[mkv] o player listou %d legenda(s) de texto e o arquivo tem %d, sem casar; ja ha uma escolhida: "
           "a lista fica a do player\n", jog, arq);
  }
  fflush(stdout);
}

// Fio do app. Procura o cabecalho e, quando ha faixas novas, reescreve os
// rotulos. Sem mutex, como o resto deste arquivo: o rotulo sai de uma vez so.
static void sondaMkv(double pos) {
  Uint32 t = SDL_GetTicks();
  // Player fechado: nada a casar nem a escolher (video_bombear roda em todo
  // quadro, tambem depois do Voltar). O proximo titulo abre com video_tocar.
  if (!ativo) return;
  if (mkvEstado == 1 && t - mkvOlhou >= 500) {
    char sondaUrl[sizeof urlAtual];
    unsigned char *cab = NULL; long cabN = 0;
    mkvOlhou = t;
    if (mkvSondaUrl(sondaUrl, sizeof sondaUrl) && mkvass_cabecalho(sondaUrl, &cab, &cabN)) {
      MkvFaixa *fx = calloc(MKV_MAX_FAIXAS, sizeof *fx);
      int n = fx ? mkv_faixas_do_trecho(cab, cabN, fx, MKV_MAX_FAIXAS, NULL, 0, NULL) : 0;
      printf("[mkv] sonda pelo trecho da pre-busca (%ld bytes, sem rede): %d faixa(s)\n", cabN, n);
      fflush(stdout);
      if (n > 0) { guardarMkv(fx, n); mkvEstado = 3; }
      free(fx); free(cab);
    }
    // A TV nao listou audio (ou acusou o codec) e a conversao pode entrar: o
    // cabecalho e preciso ja, nao daqui a 5 s de video mudo.
    // O resgate (NotSupportedAudioCodec) nao espera o original preparar: ele
    // pode nem preparar.
    if (mkvEstado == 1 && (pronto || naoSupPend) && !mkvSondarJa && convPossivel() &&
        ((faixasLidas && nAudio == 0) || naoSupPend)) mkvSondarJa = 1;
    // Sem pre-busca (ou Tracks fora do trecho): Range proprio, com o video
    // andando. MP4 nao tem TrackEntry: nao vale a descida.
    if (mkvEstado == 1 && (pronto || (naoSupPend && mkvSondarJa)) && (pos >= 5.0 || mkvSondarJa) &&
        sondaMkvCabe()) {
      PedidoMkv *p = malloc(sizeof *p);
      pthread_t fio;
      mkvEstado = 3;
      if (p) {
        snprintf(p->url, sizeof p->url, "%s", urlAtual);
        p->geracao = mkvGeracao;
        mkvEstado = 2;
        if (pthread_create(&fio, NULL, fioMkv, p) == 0) pthread_detach(fio);
        else { free(p); mkvEstado = 3; }
      }
    }
  }
  if (tb.ativo) {
    if (faixasNovas && mkvN > 0) { faixasNovas = 0; montarListaQueimada(); }
    return;
  }
  if (cv.ativo) {
    // Convertido: a lista e a do arquivo, montada quando o player responde.
    if (faixasNovas && (mkvN > 0 || dv.ativo) && faixasLidas) { faixasNovas = 0; montarListaConvertida(); }
    return;
  }
  if (faixasNovas && mkvN > 0 && (nAudio || nLeg || faixasmkv_tem_imagem(mkvFx, mkvN))) {
    int m;
    faixasNovas = 0;
    m = faixasmkv_aplicar(faixaAudio, nAudio, faixaLeg, nLeg, mkvFx, mkvN);
    legendasDeTextoDoArquivo();
    // PGS: o player nao lista; entra no fim da lista, com o ordinal do arquivo.
    nLeg = faixasmkv_acrescentar_imagem(faixaLeg, nLeg, MAX_FAIXAS, mkvFx, mkvN);
    if (legOcultas()) legendasDoArquivo();
    printf("[mkv] %d rotulo(s) de faixa vindos do cabecalho\n", m);
    fflush(stdout);
    // Voltando do convertido: a faixa que a pessoa escolheu, pelo rotulo.
    if (cv.voltar) {
      int i;
      cv.voltar = 0;
      for (i = 0; i < nAudio; i++)
        if (!strcmp(faixaAudio[i].rotulo, cv.rotuloVolta)) { video_escolher_audio(i); break; }
      acrescentarRecusadas();
    } else {
      acrescentarRecusadas();
      // Rotulos e idiomas do cabecalho e as DTS/TrueHD no menu: a ordem do audio.
      if (!reconFaixasPend) escolherAudioPreferido();
    }
  } else if (mkvN > 0 && faixasLidas && !cv.recusadas && nAudio > 0) {
    acrescentarRecusadas();
    if (!reconFaixasPend) escolherAudioPreferido();
  }
  avaliarAudioTv();
}

// A deferred choice leaves once playback has really started. AUDIO leaves on the
// first tick, measured to be enough. SUBTITLE waits longer: at 0.00 s the write
// was swallowed even while Playing (the player's bookkeeping said "already on 2"
// while the demuxer kept track 0).
//
// The subtitle window used to count from EV_TOCANDO, which the host emits right
// after Start() with the buffer still filling - `tocando` does not prove a
// decoded frame exists. The 2500 ms expired during buffering and the write landed
// on nothing. Measured over five sessions on the TV, the write took effect only
// when it fell after the first frame (see the commit message for the table); the
// one session where it worked was the one whose buffer was slow.
#define LEG_ACOMODAR_MS 2500u
// The frame is proven by the position passing 0.25 s - the same signal the hole
// of #188 uses (player.c). It is the only "there is a picture" evidence Tizen
// exposes through .NET. Deliberately no ceiling: the one slow-buffer session that
// worked took 4519 ms, so a timeout would fire mid-buffer and restore the bug.
#define LEG_QUADRO_S   0.25
// Progressivo: o relogio cru do player (video_pos ainda soma o deslocamento).
static int temQuadro(void) {
  double p = cv.ativo && cv.prog ? (hPos && pronto ? hPos() / 1000.0 : 0) : posReal();
  return pronto && p >= LEG_QUADRO_S;
}
static void escolhasPendentes(void) {
  Uint32 agora = SDL_GetTicks();
  // Audio keeps its own state: it leaves on the first tick and never had this
  // defect, so it must not be made to wait for the frame.
  if (!audioComecou && (tocando || temQuadro())) audioComecou = 1;
  if (audioComecou && audioPend >= 0) {
    int i = audioPend; audioPend = -1;
    printf("[video] tpk: deferred audio dispatched track=%d\n", i);
    fflush(stdout);
    if (hEscolher) hEscolher(0, faixaAudio[i].numero);
  }
  // The subtitle window counts from this, the first frame.
  if (!comecou && temQuadro()) {
    comecou = 1; comecouEm = agora;
    // The position is the frame evidence and this logs it: on a RESUMED episode
    // the seek target can read >= LEG_QUADRO_S before any frame is decoded, and
    // the log would show "first frame" at 2730.12s one tick into the session.
    printf("[video] tpk: first frame at %.2fs\n", video_pos());
    if (cv.ativo && !cv.tocou)
      printf("[dts-tpk] primeiro quadro do convertido %u ms depois de abrir (modo %s, %s)\n",
             (unsigned)(agora - cv.abriuEm), nomeModo(cv.modo),
             !strncmp(cv.url, "http://127.0.0.1:", 17) ? "127.0.0.1" : "IP da rede");
    // Tizen 4/5: o tamanho que o player informa. 0x0 com som e posicao andando
    // = o player tomou o fluxo sem o video (o caso "HEVC dentro de HLS").
    if (cv.ativo && !cv.tocou && tpk45_ativo())
      printf("[dts-tpk] 4/5: converted stream playing as %s; the player reports a %dx%d picture, video of the file %s (%s)\n",
             nomeModo(cv.modo), largura, altura, codecVideoMkv(), tpk45_marca());
    if (cv.ativo) cv.tocou = cv.jaTocou = 1;
    fflush(stdout);
  }
  if (!comecou) return;
  // Hold writes while a seek is in flight; timeout if the host never confirms.
  int alvoArmado = atomic_load(&buscaAlvoMs);
  if (alvoArmado >= 0) {
    if (!legEsperaSeekEm) legEsperaSeekEm = agora ? agora : 1u;
    if (agora - legEsperaSeekEm < LEG_ESPERA_SEEK_MS) return;
    // #728: -2 = liberado sem ack; nao confirma o pouso pausado do reabrindo
    // (o ack atrasado do alvo atual confirma depois, via buscaUltimoMs). CAS:
    // o -1 de um ack que entrou entre a leitura e esta escrita nao se apaga,
    // nem o alvo novo de um seek que chegou no mesmo instante.
#ifdef NV_TEST_TPK_ACK
    tpk_teste_prazo_ponto();
#endif
    // #728 (r4): a gravacao do -2 corre na trava da geracao — entre a
    // classificacao e a confirmacao do ack nao cabe mais este CAS.
    int expirou;
    pthread_mutex_lock(&buscaGerTrava);
    expirou = atomic_compare_exchange_strong(&buscaAlvoMs, &alvoArmado, -2);
    pthread_mutex_unlock(&buscaGerTrava);
    if (expirou) {
      printf("[video] tpk: seek did not confirm in %u ms; choosing the subtitle anyway\n",
             LEG_ESPERA_SEEK_MS);
      fflush(stdout);
    }
  }
  legEsperaSeekEm = 0;
  // Seek landed: restart the settle clock and repeat an earlier write if it collided.
  if (atomic_exchange(&legSeekChegou, 0)) {
    comecouEm = agora;
    if (seekNearWrite && legAtual >= 0 && legEscrito == legAtual && legPend < 0)
      legReescrever = legAtual;
    seekNearWrite = 0;
  }
  if (legPend >= 0 && agora - comecouEm >= LEG_ACOMODAR_MS) {
    int i = legPend; legPend = -1; legReescrever = -1;
    printf("[video] tpk: settled subtitle dispatched track=%d (frame at %u ms)\n",
           i, (unsigned)(agora - comecouEm));
    fflush(stdout);
    legendaEnviar(i);
    return;
  }
  // Once, and only for the track that is still the current one.
  if (legReescrever >= 0 && agora - comecouEm >= LEG_ACOMODAR_MS) {
    int i = legReescrever; legReescrever = -1;
    if (legAtual >= 0 && i == legAtual) {
      printf("[video] tpk: subtitle track=%d written again after the seek\n", i);
      fflush(stdout);
      legendaEnviar(i);
    }
  }
}

static void recuperarPlayer(int alvoMs) {
  if (reconErroPend) return; // ja ha recuperacao/erro neste quadro: um hParar so
  farolprod_erro(FP_TIZEN_TPK, NULL, -2, 0);   // relogio congelado: tpk_preso
  { double p = progressoPos > 0.5 ? progressoPos : video_pos();
    if (p > 0.5) posReconLeg = p; }
  reconAlvoMs = alvoMs >= 0 ? alvoMs : buscaAlvoMs;
  reconPausa = pausaPedida;
  reconErroCod = -2; reconErroPend = 1; reconLinhaRede = 1; reconIniciou = 1;
  tocando = 0; vigiaAtiva = 0;
  hostInvalidar();
  if (hParar) hParar(); // host confirma/libera antes de aceitar outra abertura
}

static void vigiarPlayer(double pos) {
  Uint32 agora = SDL_GetTicks(), lentaEm = atomic_load(&consultaLentaEm);
  int lenta = lentaEm && agora - lentaEm < TPK_LENTA_VALE_MS;
  if (atomic_exchange(&vigiaReiniciar, 0)) vigiaAtiva = 0;
  if (!ativo || !reconPermitida || !pronto || ((!tocando || pausaPedida || bufferando) && !lenta) || terminou ||
      falhou || recon.pendente || reconBuscarMs >= 0) { vigiaAtiva = 0; return; }
  if (!vigiaAtiva || pos != progressoPos) {
    if (vigiaAtiva && pos != progressoPos) atomic_store(&consultaLentaEm, 0);
    vigiaAtiva = 1; progressoPos = pos; progressoEm = agora; return;
  }
  if (agora - progressoEm < TPK_PRESO_MS) return;
  printf("[video] tpk preso: relogio %.3fs sem andar ha %u ms (tentativa %d, recon %d); parar e recuperar\n",
         pos, (unsigned)(agora - progressoEm), recon.tentativa, recon.pendente ? 1 : 0);
  fflush(stdout);
  // Mesma maquina limitada da reconexao: nao cria um loop paralelo infinito.
  recuperarPlayer(-1);
}

// O convertido em andamento: sonda que falhou, prepare que nao vem, erro antes
// do primeiro quadro, seek depois de abrir, deslocamento do progressivo e o
// tempo de cada seek. Fio do app.
static void convBombear(void) {
  Uint32 agora = SDL_GetTicks();
  if (naoSupPend && cv.sondando) { naoSupPend = 0; cv.naoSup = 1; }   // a sonda em curso ja decide
  if (naoSupPend && !cv.ativo && (semCabecalho() || mkvEstado == 3 || mkvEstado == 0)) {
    // NotSupportedAudioCodec (log do host, outro fio): com o cabecalho lido,
    // converte ja; sem ele, a sonda foi antecipada em sondaMkv. Sem cabecalho
    // de faixas (MP4), a sonda do conversor decide.
    naoSupPend = 0;
    if (semCabecalho()) {
      cv.naoSup = 1;
      convSondar(modoDeAbrir(), "a TV acusou NotSupportedAudioCodec");
      if (!cv.sondando) audioNaoSup = 1;
    } else {
      int t = convPossivel() ? trilhaParaConverter(0) : 0;
      if (t > 0 && convIniciar(t, video_pos(), "a TV acusou NotSupportedAudioCodec")) return;
      if (t <= 0 && mkvN == 0 && convPossivel()) {
        // A sonda do cabecalho nao trouxe faixa nenhuma (host em pausa para
        // leitura lateral, rede): o conversor le o arquivo ele mesmo e decide.
        cv.naoSup = 1;
        convSondar(modoDeAbrir(), "cabecalho do MKV nao lido; a TV acusou NotSupportedAudioCodec");
        if (cv.sondando) return;
      }
      printf("[dts-tpk] rescue: nothing converted (track to convert %d, header tracks %d, converter %s)\n",
             t, mkvN, t > 0 ? "did not open" : convPossivel() ? "available" : "not possible");
      fflush(stdout);
      audioNaoSup = 1;
    }
  }
  if (!cv.ativo && !cv.sondando && semCabecalho() && pronto && faixasLidas && !faixasDaTv() && convPossivel())
    convSondar(modoDeAbrir(), i18n("a TV nao listou audio"));
  if (cv.sondando) {
    int e = dts_tpk_estado(), nTv = faixasDaTv();
    if (nTv > 0) {
      printf("[dts-tpk] a TV listou %d faixa(s) de audio: sem conversao\n", nTv);
      fflush(stdout);
      convFechar(); cv.sondando = 0; cv.desistiu = 1;
    } else if (e == DTSTPK_FALHOU && dts_tpk_sem_indice() && !cv.refezProg) {
      // MP4 fragmentado sem indice inteiro: a sonda de novo, no TS continuo.
      int modo = DTSTPK_PROG_TS;
      convFechar(); cv.sondando = 0; cv.refezProg = 1;
      convSondar(modo, i18n("sem indice de quadros-chave para o HLS"));
    } else if (e == DTSTPK_FALHOU) {
      printf("[dts-tpk] o conversor nao converte esta fonte (%s): fica o original\n", dts_tpk_erro());
      fflush(stdout);
      convFechar(); cv.sondando = 0; cv.desistiu = 1;
      if (cv.naoSup) audioNaoSup = 1;
    } else if (e == DTSTPK_PRONTO && ((pronto && faixasLidas && (int)(agora - faixasEm) >= 2500) || (cv.naoSup && resgateAte))) {
      // 2,5 s depois da lista: a releitura do audio do host (#165) ja veio.
      char url[256];
      double pos = video_pos();
      snprintf(url, sizeof url, "%s", cv.url);
      if (modoProg(cv.modo)) dts_tpk_url_em(pos, url, sizeof url);
      printf("[dts-tpk] convertendo o audio da fonte sem cabecalho MKV (%s) a partir de %.1f s, modo %s, saida %s; motivo: %s\n",
             dts_tpk_caminho(), pos, nomeModo(cv.modo), saidaRotulo(6),
             cv.naoSup ? "a TV acusou NotSupportedAudioCodec" : i18n("a TV nao listou audio"));
      fflush(stdout);
      convTrocar(0, cv.modo, pos, url);
    }
    return;
  }
  if (!cv.ativo) {
    // Voltando ao original (falha ou escolha): o seek para onde estava.
    if (cv.buscarMs >= 0 && pronto && tocando) {
      hostBuscar(cv.buscarMs, 0);
      cv.buscarMs = -1;
    }
    return;
  }
  if (!cv.jaTocou) {
    if (dts_tpk_estado() == DTSTPK_FALHOU && dts_tpk_sem_indice() && !cv.prog && !cv.refezProg && !dv.ativo) { convRefazerProg(); return; }
    if (dts_tpk_estado() == DTSTPK_FALHOU) {
      char m[200]; snprintf(m, sizeof m, i18n("a fonte nao abriu no conversor (%s)"), dts_tpk_erro());
      if (dv.ativo) doadorDesistir(m); else convDesistir(m);
      return;
    }
    if (reconErroPend) {
      char m[64];
      snprintf(m, sizeof m, i18n("o player recusou o fluxo convertido (erro 0x%08x)"), (unsigned)reconErroCod);
      reconErroPend = 0;
      if (dv.ativo) doadorSemComecar(m);
      else { if (hlsRecuar(m)) return; convDesistir(m); }
      return;
    }
    // AUDIO FROM ANOTHER SOURCE (owner 17/11, Fight Club 4K remux with every
    // donor): the TV takes the video segments and never asks for one audio
    // segment, then sits for 45 s. After 15 s without one: said with what it
    // did ask for, one retry with the master's form 1 (CODECS, BANDWIDTH
    // capped), then the audio that played before the pick.
    if (dv.ativo && !dv.prontoEm && doa_pronto()) {
      dv.prontoEm = agora ? agora : 1;
      printf("[doador] audio server ready %d ms after the open: the start checks count from now\n", (int)(agora - cv.abriuEm));
      fflush(stdout);
    }
    if (dv.ativo && !pronto && !dv.semAudioFeito && dv.prontoEm && (int)(agora - dv.prontoEm) > 15000 && doa_pedidos_audio() == 0) {
      char m[160];
      dv.semAudioFeito = 1;
      snprintf(m, sizeof m, "the TV player asked for no audio segment in 15 s (%d request(s) to the audio server, master form %d)",
               doa_pedidos(), dv.variante);
      doadorSemComecar(m);
      return;
    }
    // The retry (form 1) waits 15 s, not 30 (owner 18/11, log 2: 60 s of a
    // black picture before the file's own audio came back).
    if (dv.ativo && !pronto && (int)(agora - (dv.prontoEm ? dv.prontoEm : cv.abriuEm)) > (dv.variante ? 15000 : 30000)) {
      char m[160];
      snprintf(m, sizeof m, "the TV player did not prepare in %d s (%d audio request(s), master form %d)", dv.variante ? 15 : 30,
               doa_pedidos_audio(), dv.variante);
      doadorSemComecar(m);
      return;
    }
    // Tizen 4/5, entrega Auto: 25 s com a playlist PRONTA e o player sem
    // preparar ja valem a troca para o TS continuo (os 45 s de baixo ficam para
    // ele e para os hosts 6+). O relogio parte de quando o conversor ficou
    // pronto nesta abertura, nao de quando abriu: fonte lenta nao e recusa.
    { static Uint32 prontaEm, daAbertura;
      if (daAbertura != cv.abriuEm) { daAbertura = cv.abriuEm; prontaEm = 0; }
      if (!prontaEm && dts_tpk_estado() == DTSTPK_PRONTO) prontaEm = agora ? agora : 1u;
      if (!pronto && prontaEm && (int)(agora - prontaEm) > 25000 &&
          hlsRecuar("the playlist was ready for 25 s and the player did not prepare")) return; }
    // Com sinal: `agora` e lido no topo, e um convertido aberto neste mesmo
    // quadro (sonda, NotSupportedAudioCodec) tem abriuEm DEPOIS dele — sem
    // sinal a conta dava 4 bilhoes e desistia na hora (S95C, 16/10: "nao
    // preparou em 45 s" com 0 pedidos ao servidor).
    if (!pronto && (int)(agora - (dv.ativo && dv.prontoEm ? dv.prontoEm : cv.abriuEm)) > 45000) { convDesistir(i18n("o player nao preparou em 45 s")); return; }
  }
  // Troca no meio do filme (HLS): o player abriu do zero, e o seek vai depois
  // do Start, como no recarregar da reconexao.
  if (cv.buscarMs >= 0 && pronto && tocando) {
    hostBuscar(cv.buscarMs, 0);
    printf("[dts-tpk] seek para %.1f s depois de abrir o convertido\n", cv.buscarMs / 1000.0);
    fflush(stdout);
    cv.seekPend = 1; cv.seekAlvo = cv.buscarMs / 1000.0; cv.seekEm = agora;
    cv.buscarMs = -1;
  }
  // Progressivo: o player conta do comeco do fluxo ou da fonte? Decide uma vez
  // por abertura, com o quadro-chave onde o fluxo comeca (o servidor sabe).
  if (cv.prog && !cv.deslocOk && pronto && hPos) {
    // Com o marcador, so leitura real: o alvo publicado no ack do seek nao
    // pode virar deslocamento (valeria para a abertura inteira). O -1 do
    // marcador cai no raw < 0.3 e espera a primeira leitura de verdade.
    double raw = (hPosLida ? hPosLida() : hPos()) / 1000.0, base = dts_tpk_inicio_stream();
    if (raw >= 0.3 && base >= 0) {
      const char *como;
      if (fabs(raw - base) < 3.0) { cv.desloc = 0; como = i18n("absoluta (tempo da fonte)"); }
      else if (fabs(raw - (base + 10.0)) < 3.0) { cv.desloc = -10.0; como = i18n("absoluta com os +10 s do fluxo"); }
      else if (raw < 3.0) { cv.desloc = base; como = i18n("relativa ao comeco do fluxo"); }
      else { cv.desloc = base - raw; como = "desconhecida (ajustada pelo quadro-chave)"; }
      cv.deslocOk = 1;
      printf("[dts-tpk] progressivo: o player informou %.2f s com o fluxo comecando em %.3f s: posicao %s, desloc %+.2f s\n",
             raw, base, como, cv.desloc);
      fflush(stdout);
    }
  }
  if (cv.seekPend && pronto && tocando && cv.deslocOk) {
    // O player devolve o alvo logo depois do seek, antes de ter quadro: conta
    // so quando a posicao ANDA a partir do primeiro valor perto do alvo.
    static Uint32 baseEm; static double base = -1;
    double p = posReal();
    if (baseEm != cv.seekEm) { baseEm = cv.seekEm; base = -1; }
    // #728: o progressivo abre o fluxo novo no quadro-chave ANTES do alvo e o
    // primeiro quadro dele ja e a prova do pouso — nao ha eco de seek cru e a
    // posicao vem ancorada no inicio do fluxo (deslocOk). Esperar a amostra
    // acima do alvo segurava a capa e entregava o relogio mantido (antigo) a
    // proxima queda — regressao contra a base.
    if (cv.prog && fabs(p - cv.seekAlvo) <= 2.5) {
      printf("[dts-tpk] seek para %.1f s: primeiro quadro do fluxo novo em %.2f s (modo %s)\n",
             cv.seekAlvo, p, nomeModo(cv.modo));
      fflush(stdout);
      cv.seekPend = 0;
    }
    if (cv.seekPend) {
      if (base < 0 && fabs(p - cv.seekAlvo) < 2.5 && p >= cv.seekAlvo - 0.5) base = p;
      if (base >= 0 && p >= base + 0.3) {
        printf("[dts-tpk] seek para %.1f s: tocando de novo em %u ms (posicao %.2f s, modo %s)\n", cv.seekAlvo,
               (unsigned)(agora - cv.seekEm), p, nomeModo(cv.modo));
        fflush(stdout);
        cv.seekPend = 0;
      } else if ((int)(agora - cv.seekEm) > 30000) {
        printf("[dts-tpk] seek para %.1f s: posicao %.2f s depois de 30 s\n", cv.seekAlvo, p);
        fflush(stdout);
        cv.seekPend = 0;
      }
    }
  }
}

// Solta o "reabrindo" quando o player novo mostra quadro perto do alvo (ou anda
// 10 s em outro ponto: quadro-chave longe, seek que caiu ao lado). Falha, saida
// ou 60 s sem player: o app volta a ver o estado real.
static void reabrindoVigiar(void) {
  Uint32 agora = SDL_GetTicks();
  double p;
  if (!cv.reabrindo) return;
  if (retomando) return;   // a volta do fundo solta a capa so com o quadro pausado no ponto
  if (!ativo || falhou || agora - cv.reabriuEm > 60000u) {
    if (ativo && !falhou) { printf("[dts-tpk] reabrindo: sem quadro em 60 s, o app ve o estado real\n"); fflush(stdout); }
    cv.reabrindo = 0; cv.reabSeekUsr = 0; cv.reabAck = 0; cv.reabGer = 0; return;
  }
  // #728: a falha da geracao corrente aposenta a reabertura que esperava o
  // ack dela. O pouso pausado do seek do usuario so aceita o -1 do CAS do
  // EV_BUSCOU — o -2 da falha nao confirma (o -2 do prazo das legendas segue
  // sem confirmar) — e sem mais nada para desbloquear a espera ia aos 60 s.
  if (!tocando && cv.reabSeekUsr && !cv.reabAck && !cv.ativo && cv.reabGer &&
      cv.reabGer == atomic_load(&buscaFalhouGer)) {
    cv.reabrindo = 0; cv.reabSeekUsr = 0; cv.reabAck = 0; cv.reabGer = 0;
    atomic_store(&buscaFalhouGer, 0);
    return;
  }
  // #728: com o host PAUSADO so o seek do usuario libera — e so depois do ack
  // do alvo ATUAL: buscaAlvoMs so fica -1 pelo CAS do EV_BUSCOU (inclusive o
  // ack atrasado que casa buscaUltimoMs); o prazo das legendas e os clears
  // sem ack (-2) nao confirmam. Sem seek a confirmar
  // (cv.reabAck, alvo <= 1 s) ou no convertido (o pouso do fluxo novo ja e a
  // prova) o ack nao faz falta; na retomada normal a espera pelo tocar fica.
  if (!pronto || (!tocando && !(cv.reabSeekUsr &&
      (cv.reabAck || cv.ativo || atomic_load(&buscaAlvoMs) == -1))) || cv.buscarMs >= 0 ||
      reconBuscarMs >= 0 || recon.pendente || atomic_load(&buscaAlvoMs) >= 0 ||
      (cv.ativo && cv.seekPend) ||
      (cv.ativo && cv.prog && !cv.deslocOk)) { cv.reabTocandoEm = 0; return; }
  if (!cv.reabTocandoEm) cv.reabTocandoEm = agora ? agora : 1u;   // "| 1" passava agora (par) e virava 4 G ms
  p = posReal();
  // Com sinal: no quadro em que foi marcado, `agora | 1` pode passar de agora
  // por 1 ms, e a conta sem sinal dava 4 bilhoes (soltava em posicao 0).
  // O corte de 0,3 s espera o player provar que andou; pausado com o ack do
  // seek do usuario, p~0 ja e o pouso (o relogio nao anda para provar).
  if (p < 0.3 && tocando && (int)(agora - cv.reabTocandoEm) < 10000) return;
  // #728: so aceita posicao do host perto do alvo ou depois de esperar o seek.
  if (fabs(p - cv.posMantida) > 2.5 && (int)(agora - cv.reabTocandoEm) < 30000) return;
  printf("%s reaberto em %u ms: posicao %.2f s (alvo %.1f s)\n", cv.ativo ? "[dts-tpk]" : "[fonte-cdn]",
         (unsigned)(agora - cv.reabriuEm), p, cv.posMantida);
  fflush(stdout);
  cv.reabrindo = 0; cv.reabSeekUsr = 0; cv.reabAck = 0; cv.reabGer = 0;
}

// Aposenta o estado de busca/reabertura da sessao que o EV_FIM encerrou. Fim
// real com seek ou reabertura no ar: o alvo pendente e a posicao segurada nao
// pousam mais. Sem soltar isto o app ficava em "busca em voo" para sempre — a
// guarda de fim de parte nunca deixava passar nem um EOS confirmado (o retorno
// cedo do video_bombear barrava ate o limite de 60 s do reabrindoVigiar). A
// limpeza fica neste fio: o callback de EOF roda no "Nuvio video" do host e
// escrever la corria com video_tpk_capa()/video_busca_em_voo().
static void fimConsumir(void) {
  nv_recon_zerar(&recon);
  cv.reabrindo = 0; cv.seekPend = 0; mf.pend = 0;
  cv.reabSeekUsr = 0; cv.reabAck = 0; cv.reabGer = 0;
  reconErroPend = 0; reconBuscarMs = reconPausa = -1; reconBuscaUsr = 0;
  atomic_store(&retExatoMs, -1);
  pthread_mutex_lock(&buscaGerTrava);
  buscaGerFio = 0;
  buscaGerHost = 0;
  atomic_store(&buscaUltimoMs, -2);
  atomic_store(&buscaAlvoMs, -1);
  atomic_store(&buscaFalhouGer, 0);
  pthread_mutex_unlock(&buscaGerTrava);
  atomic_store(&playerPreso, -2);
}

// ---------------------------------------------------------------- SAIDA E VOLTA
// player.c, a cada quadro: se a tela do player esta aberta.
void video_tpk_tela_publicar(int tela) { atomic_store(&telaAberta, tela); }

// Adiantar o ponto (mkvfix.h): filme/episodio pelo servidor local, tela do
// player aberta.
static int adiPode(void) {
  // (Link do CDN vencido: o adiantado leva 403 e so desiste. cdnVelho() nao
  // vale aqui: e sempre 0 com o servidor local ativo.)
  return mf.ativo && !cv.ativo && reconPermitida && !emTrailer && !emCartao && atomic_load(&telaAberta);
}
// Host, fio principal do .NET, ANTES do Parar: so anota (o fio do app aplica).
__attribute__((visibility("default")))
void nv_tpk_video_suspenso(int ms) {
  atomic_store(&foraDaTela, 1);
  // MKV pelo servidor local (o caminho do libass): o adiantado comeca JA, no
  // fio do host; o fio do app quase nao roda com o app no fundo (log 13: ele
  // so comecava na volta e disputava a rede com a reabertura).
  atomic_store(&adiPedidoMs, -1);
  if (ms > 1000 && ativo && !parado && pronto && adiPode()) {
    atomic_store(&adiPedidoMs, ms);
    mkvfix_adiantar(ms / 1000.0, durMs / 1000.0);
  }
  atomic_store(&fundoMs, ms);
  atomic_store(&fundoEm, SDL_GetTicks());
  atomic_store(&fundoPend, 1);
}
// Host: o app voltou a tela (OnResume / AppControl, janela visivel).
__attribute__((visibility("default")))
void nv_tpk_video_voltou(void) { atomic_store(&foraDaTela, 0); atomic_store(&voltouPend, 1); }

static void retZerar(void) {
  retTb = 0;
  suspenso = retomando = retDesistiu = 0;
  retQuerTocar = retBusca = retPausaEnviada = retTentativas = retCab = 0;
  retAudio = retLeg = -1; retDurMs = 0; retDe = ""; retHost = 0;
  atomic_store(&retHostFim, 0); atomic_store(&retHostMs, -1);
  atomic_store(&fundoPend, 0); atomic_store(&voltouPend, 0); atomic_store(&retEvento, 0);
}

// Onde a sessao estava. Ordem: o alvo que o player.c conhece (seek em voo com
// as tentativas dele, ou o comeco de um scrub), a reabertura em curso, um seek
// ou reconexao em voo deste lado, e so entao o relogio do host.
static double fundoPosicao(int hostMs, double alvoPlayer) {
  int b = atomic_load(&buscaAlvoMs);
  if (alvoPlayer >= 0.0) { retDe = "player target (seek in flight or scrub start)"; return alvoPlayer; }
  if (retomando) { retDe = "resume target (left again while reopening)"; return retAlvo; }
  if (b >= 0) { retDe = "seek in flight"; return b / 1000.0; }
  if (cv.reabrindo) { retDe = "reopen target"; return cv.posMantida; }
  if (reconBuscarMs >= 0) { retDe = "reconnect target"; return reconBuscarMs / 1000.0; }
  if (nv_recon_ativa(&recon) && (recon.pendente || !pronto)) { retDe = "reconnect target"; return recon.alvo; }
  if (hostMs >= 0 && pronto) {
    if (cv.ativo && cv.prog) {
      if (!cv.deslocOk) { retDe = "clock (converted stream, offset unknown)"; return posReal(); }
      retDe = "host clock + converted stream offset"; return hostMs / 1000.0 + cv.desloc;
    }
    retDe = "host clock at stop"; return hostMs / 1000.0;
  }
  retDe = "last clock"; return posReal();
}

// Aplica a parada anotada pelo host. alvoPlayer < 0 = o player.c nao sabe mais.
static void fundoAplicar(double alvoPlayer) {
  int ms;
  if (!atomic_exchange(&fundoPend, 0)) return;
  ms = atomic_exchange(&fundoMs, -1);
  if (suspenso) {
    if (alvoPlayer >= 0.0) { retAlvo = alvoPlayer; retDe = "player target (seek in flight or scrub start)"; }
    return;
  }
  if (ativo && !parado && reconPermitida && !atomic_load(&telaAberta)) {
    // A sessao retida (tela do player fechada) que o host soltou no fundo:
    // nada a reabrir; o player.c solta a retida como no prazo.
    printf("[fundo] host stopped the retained session (player screen closed, host %d ms): dropping it\n", ms);
    fflush(stdout);
    atomic_store(&retEvento, 3);
    return;
  }
  if (!ativo || parado || !reconPermitida || emTrailer || emCartao || terminou || falhou || !urlAtual[0]) {
    printf("[fundo] host stopped the player: nothing to resume (active=%d stopped=%d vod=%d trailer=%d card=%d ended=%d failed=%d)\n",
           ativo, parado, reconPermitida, emTrailer, emCartao, terminou, falhou);
    fflush(stdout);
    return;
  }
  retAlvo = fundoPosicao(ms, alvoPlayer);
  if (!isfinite(retAlvo) || retAlvo < 0.0) retAlvo = 0.0;
  if (!retomando) { retAudio = audioAtual; retLeg = legAtual; }
  if (durMs > 0) retDurMs = durMs;
  printf("[fundo] session suspended at %.3f s (%s; host %d ms) state: ready=%d playing=%d pause=%d buffering=%d "
         "converted=%d mkvfix=%d cdn=%d audio=%d sub=%d%s\n",
         retAlvo, retDe, ms, pronto, tocando, pausaPedida, bufferando, cv.ativo, mf.ativo, cdn.usado,
         retAudio, retLeg, retomando ? " (was reopening)" : "");
  fflush(stdout);
  suspenso = 1; retomando = 0; retDesistiu = 0; retCab = 0;
  retSuspensoEm = SDL_GetTicks();
  // O adiantado ja saiu do fio do host com o relogio dele; o ponto de verdade
  // e outro (seek em voo, scrub): pede de novo (substitui o anterior).
  { int pedido = atomic_load(&adiPedidoMs);
    if (pedido >= 0 && fabs(retAlvo - pedido / 1000.0) > 1.0 && adiPode()) {
      printf("[fundo] prefetch moved from %.1f s to the real point %.1f s\n", pedido / 1000.0, retAlvo);
      fflush(stdout);
      atomic_store(&adiPedidoMs, (int)(retAlvo * 1000.0));
      mkvfix_adiantar(retAlvo, (retDurMs > 0 ? retDurMs : durMs) / 1000.0);
    } }
  // Nada deste lado mexe no player que o host esta parando.
  nv_recon_zerar(&recon);
  reconErroPend = 0; reconLinhaRede = 0; reconBuscarMs = -1; reconPausa = -1; reconAlvoMs = -1;
  atomic_store(&buscaAlvoMs, -1); atomic_store(&playerPreso, -2);
  vigiaAtiva = 0; tocando = 0; bufferando = 0;
}

// player.c, no ciclo de fundo: aplica a parada com o alvo que so ele conhece.
int video_tpk_fundo(double alvoPlayer) {
  fundoAplicar(alvoPlayer);
  return suspenso;
}

static void retDesistir(const char *porque) {
  printf("[fundo] resume gave up after %u ms: %s (target %.3f s, attempt %d): closing the player\n",
         (unsigned)(SDL_GetTicks() - retEm), porque, retAlvo, retTentativas + 1);
  fflush(stdout);
  retomando = 0; retDesistiu = 1; retCab = 0;
  falhou = 0; reconErroPend = 0;   // o player fecha; nao e o cartao de erro de fonte
  atomic_store(&retEvento, 2);
}

// Reabre a mesma fonte, a primeira vez ou depois de um erro.
static void retAbrir(void) {
  retBusca = retPausaEnviada = 0; retBuscaEm = retPousouEm = 0; retHost = 0;
  reconAudio = retAudio; reconLeg = retLeg; reconFaixasPend = 1;
  reconBuscarMs = -1; reconPausa = -1; reconErroPend = 0; reconLinhaRede = 0;
  nv_recon_zerar(&recon);
  pausaPedida = !retQuerTocar;
  retCab = 1;
  // Capa e relogio no alvo ate o quadro pausado (video_pos, video_tpk_capa).
  cv.reabrindo = 1; cv.posMantida = retAlvo; cv.reabriuEm = SDL_GetTicks(); cv.reabTocandoEm = 0;
  if (cv.ativo) {
    convReabrir(retAlvo, "back from background");
    if (cv.prog) {
      // Progressivo: o fluxo novo ja comeca no alvo (?t=); nada de seek cru.
      cv.deslocOk = 0;
      if (dts_tpk_url_em(retAlvo, cv.url, sizeof cv.url)) {
        cv.seekPend = 1; cv.seekAlvo = retAlvo; cv.seekEm = SDL_GetTicks();
      } else {
        printf("[fundo] converter gave no stream at %.1f s; reopening the current one\n", retAlvo);
        fflush(stdout);
      }
    }
  }
  abrirSessao();
}

static void retComecar(void) {
  Uint32 agora = SDL_GetTicks();
  printf("[fundo] back on screen after %u s: reopening at %.3f s (%s), paused, muted until there\n",
         (unsigned)((agora - retSuspensoEm) / 1000u), retAlvo, retDe);
  fflush(stdout);
  suspenso = 0; retomando = 1; retEm = agora; retTentativas = 0; retQuerTocar = 0; retTb = 0;
  mkvfix_adiantar_pressa();   // ainda baixando: termina sem o freio
  atomic_store(&retEvento, 1);
  retAbrir();
}

static void retPronto(Uint32 agora) {
  double p = posReal();
  printf("[fundo] resumed in %u ms: clock %.3f s, target %.3f s (off by %+.0f ms), %s, audio %d sub %d\n",
         (unsigned)(agora - retEm), p, retAlvo, (p - retAlvo) * 1000.0,
         retQuerTocar ? "playing (Play pressed)" : "paused", audioAtual, legAtual);
  fflush(stdout);
  if (hEscolher) hEscolher(5, 0);   // devolve o som
  retomando = 0; retCab = 0;
  cv.reabrindo = 0;                 // a capa sai: o quadro pausado e o ponto
  if (!retQuerTocar) pausaPedida = 1;
  else {
    pausaPedida = 0;
    if (!tocando && hPausar) hPausar(0);
  }
  progressoEm = agora; progressoPos = posReal();
}

// The burned stream gave up while reopening: the original file at the point
// (the burned picture's time), still paused and muted until it lands. A track
// the TV refuses (DTS/TrueHD) goes to the converter instead: that one plays,
// then pauses (it is not a reopen of the same player).
static void retTbOriginal(const char *porque) {
  double corr = tbr_correcao();
  retAlvo += corr;
  if (retDurMs > 0 && retAlvo > retDurMs / 1000.0) retAlvo = retDurMs / 1000.0;
  if (retAlvo < 0) retAlvo = 0;
  tbr_encerrar();
  tb.ativo = 0; tb.desistiu = 1; tb.voltar = 1;   // toast; the ASS tracks are back in Main
  tbDoaFechar(1);
  if (tb.tba) { tba_fechar(); tb.tba = 0; }
  retTb = 0;
  printf("[fundo] %s: back to the original file at %.3f s (player clock %+.0f ms to the burned picture); "
         "Nuvio draws the subtitles\n", porque, retAlvo, corr * 1000.0);
  fflush(stdout);
  { int pausar = !retQuerTocar;
    double alvo = retAlvo;
    retomando = 0; retCab = 0; cv.reabrindo = 0;
    if (tbConvertidoDeNovo(alvo)) {
      if (hEscolher) hEscolher(5, 0);   // the sound back (the reopen started muted)
      reconPausa = pausar ? 1 : -1;
      printf("[fundo] the audio track needs the converter: it opens at %.1f s and %s\n", alvo, pausar ? "pauses once playing" : "plays");
      fflush(stdout);
      return;
    }
    retomando = 1; }
  retEm = SDL_GetTicks();   // the original gets its own 20 s
  retTentativas = 0;
  retAbrir();
}
// An error (or no picture) on the burned stream while reopening.
static void retTbFalhou(const char *porque) {
  if (retTb == 0 && tbburn_pode() && tb.sub >= 0) {
    retTb = 1; retTbEm = SDL_GetTicks();
    printf("[fundo] %s on %s while reopening: asking TorBox for a fresh burned stream (subtitle %d, audio %d) for %.3f s\n",
           porque, tb.tba ? "Nuvio's Passthrough stream" : "TorBox's burned stream", tb.sub, tb.audio, retAlvo);
    fflush(stdout);
    if (hParar) hParar();   // the failed player does not keep its connection to TorBox
    tbburn_pedir(urlAtual, tb.sub, tb.audio);
    return;
  }
  retTbOriginal(retTb == 2 ? "the fresh burned stream failed too" : "burn-in is not possible now");
}
// Waiting for TorBox's fresh stream (retTb 1).
static void retTbEsperar(Uint32 agora) {
  static char m[4096];
  char motivo[160];
  int e = tbburn_resultado(m, sizeof m, motivo, sizeof motivo);
  if (e == TBB_PRONTO) {
    retTb = 2;
    printf("[fundo] TorBox gave a fresh burned stream in %u ms: reopening it at %.3f s\n", (unsigned)(agora - retTbEm), retAlvo);
    fflush(stdout);
    tbUrlPlayer(m);
    retEm = agora;   // its own 20 s
    retAbrir();
    return;
  }
  if (e == TBB_FALHOU || agora - retTbEm > 30000u) {
    tbburn_cancelar();
    retTbOriginal(e == TBB_FALHOU ? (motivo[0] ? motivo : "TorBox failed") : "no fresh stream from TorBox in 30 s");
  }
}

// A maquina da reabertura, a cada quadro. 1 = este quadro e dela.
static int retVigiar(void) {
  Uint32 agora = SDL_GetTicks();
  if (!retomando) return 0;
  if (reconErroPend || falhou) {
    unsigned cod = (unsigned)reconErroCod;
    reconErroPend = 0; reconLinhaRede = 0;
    if (tb.ativo && !falhou) {
      char o[48];
      snprintf(o, sizeof o, "player error 0x%x", cod);
      retTbFalhou(o);
      return 1;
    }
    if (falhou || retTentativas >= 1) { retDesistir(falhou ? "the source failed" : "player error again"); return 1; }
    retTentativas++;
    printf("[fundo] player error 0x%x while reopening: one more try\n", cod);
    fflush(stdout);
    retAbrir();
    return 1;
  }
  if (retTb == 1) { retTbEsperar(agora); return 1; }
  if (retBusca < 2 && agora - retEm >= RET_PRAZO_MS) {
    if (tb.ativo) retTbFalhou("no picture in 20 s");
    else retDesistir("no picture in 20 s");
    return 1;
  }
  if (retBusca == 0 && retHost) {
    // O host abriu no ponto (seek antes do Start) e ja pausou se pedido.
    int pousou, alvo = (int)(retAlvo * 1000.0);
    if (!atomic_load(&retHostFim)) return 1;
    pousou = atomic_load(&retHostMs);
    retPausaEnviada = atomic_load(&retHostPausado) != 0;
    retBusca = 2; retPousouEm = agora;
    printf("[fundo] host opened at the point %u ms after the return (seek to %d ms, %s)\n",
           (unsigned)(agora - retEm), pousou, retPausaEnviada ? "paused" : "playing");
    if (retAlvo > 1.0 && !(cv.ativo && cv.prog) && (pousou < 0 || pousou - alvo > 300 || alvo - pousou > 300)) {
      // O host nao buscou, ou o alvo mudou no caminho: o seek exato daqui.
      retBuscarExato(alvo);
      if (cv.ativo) { cv.seekPend = 1; cv.seekAlvo = retAlvo; cv.seekEm = agora; }
      retBusca = 1; retBuscaEm = agora;
      printf("[fundo] %s: exact seek to %.3f s from here\n", pousou < 0 ? "the host did not seek" : "target moved", retAlvo);
    }
    fflush(stdout);
    if (!retQuerTocar && !retPausaEnviada && hPausar) { hPausar(1); retPausaEnviada = 1; }
    return 1;
  }
  if (retBusca == 0) {
    if (!pronto || !tocando) return 1;
    if (retAlvo > 1.0 && !(cv.ativo && cv.prog)) {
      int ms = (int)(retAlvo * 1000.0);
      retBuscarExato(ms);   // 4 = seek exato
      if (cv.ativo) { cv.seekPend = 1; cv.seekAlvo = retAlvo; cv.seekEm = agora; }
      retBusca = 1; retBuscaEm = agora;
      printf("[fundo] first frame %u ms after the return: exact seek to %.3f s\n", (unsigned)(agora - retEm), retAlvo);
    } else {
      retBusca = 2; retPousouEm = agora;
      printf("[fundo] first frame %u ms after the return: no seek needed (%s)\n", (unsigned)(agora - retEm),
             cv.ativo && cv.prog ? "converted stream starts at the target" : "target at the start");
    }
    fflush(stdout);
    // O host segura o Pause ate o seek pousar (pausaPend no Video.cs).
    if (!retQuerTocar && hPausar) { hPausar(1); retPausaEnviada = 1; }
    return 1;
  }
  if (retBusca == 1) {
    if (atomic_load(&buscaAlvoMs) >= 0 && agora - retBuscaEm < RET_BUSCA_MS) return 1;
    if (atomic_load(&buscaAlvoMs) >= 0) {
      printf("[fundo] seek not confirmed in %u ms: going on from where it is\n", RET_BUSCA_MS);
      fflush(stdout);
      atomic_store(&buscaAlvoMs, -1);
      atomic_store(&retExatoMs, -1);
    }
    retBusca = 2; retPousouEm = agora;
  }
  if (!retQuerTocar) {
    if (tocando) {
      if (agora - retPousouEm >= RET_PAUSA_MS) { retDesistir("the TV did not pause"); return 1; }
      if (!retPausaEnviada && hPausar) { hPausar(1); retPausaEnviada = 1; }
      return 1;
    }
  }
  retPronto(agora);
  return 1;
}

// player.c: 1 = a reabertura comecou (tela pausada), 2 = desistiu (fechar).
int video_tpk_retomada_evento(void) { return atomic_exchange(&retEvento, 0); }
// Tizen 4/5 (tpk45.h): a linha de memoria de 10 s enquanto ha video.
static void tpk45Vigiar(void) {
  if (!tpk45_ativo() || !ativo) return;
  tpk45_tick(cv.ativo, cv.ativo ? nomeModo(cv.modo) : NULL);
}


void video_bombear(void) {
  NV_PASSO("video_bombear");
  // EOS wins over late polling errors and pending network retries.
  if (terminou) {
    if (retomando) {
      printf("[fundo] the title ended while reopening\n");
      fflush(stdout);
      if (hEscolher) hEscolher(5, 0);
      retomando = 0; retCab = 0;
    }
    fimConsumir();
    return;
  }
  // Saida e volta do app: a parada anotada pelo host (se o ciclo nao a viu),
  // a volta a tela, e nada mais enquanto suspensa ou desistida.
  // O ciclo de fundo do player.c aplica primeiro (com o alvo da tela); este e
  // o reserva, se o ciclo nao chegou em 0,5 s.
  if (atomic_load(&fundoPend) && SDL_GetTicks() - atomic_load(&fundoEm) >= 500u) fundoAplicar(-1.0);
  if (atomic_exchange(&voltouPend, 0)) {
    if (atomic_load(&fundoPend)) fundoAplicar(-1.0);   // volta antes do ciclo: aplica ja
    if (suspenso) retComecar();
  }
  if (suspenso || retDesistiu) return;
  NV_PASSO("video: cdnBombear"); cdnBombear();
  pthread_mutex_lock(&hostTrava);
  unsigned erroGer = hostErroGer;
  int erroCod = hostErroCod, erroPreparo = hostErroPreparo;
  if (erroGer && erroGer == hostGer) hostGer = 0; else erroGer = 0;
  hostErroGer = 0;
  pthread_mutex_unlock(&hostTrava);
  if (erroGer) {
#ifdef NV_TPK40
    if (erroPreparo && ativo && !parado && reconPermitida && !cv.ativo && !emTrailer && !mf.ativo &&
        !mf.relayTentou && !strncmp(hostUrl, "https://", 8) &&
        !strstr(hostUrl, "://127.0.0.1") && !strstr(hostUrl, "://localhost")) {
      // Este ramo desvia do EV_ERRO para tentar o relay TLS: a falha do
      // prepare conta uma vez aqui, com o codigo nativo da ErroGeracao.
      farolprod_erro(FP_TIZEN_TPK, NULL, erroCod, 0);
      mf.relayTentou = 1; mf.sondou = 1; mf.esperando = mf.esperaFallback = 1; mf.esperaDesde = SDL_GetTicks();
      snprintf(mfEspUrl, sizeof mfEspUrl, "%s", hostUrl);
      snprintf(mfEspCab, sizeof mfEspCab, "%s", hostCab);
      mkvfix_sondar_relay_tls(hostUrl, hostCab, strcmp(urlAtual, hostUrl) ? urlAtual : NULL,
                               cdn.arquivo ? cdn.usenet : 0, cdn.arquivo ? cdn.item : 0,
                               cdn.arquivo ? cdn.file : 0);
      hostPararTroca();
    } else
#endif
      nv_tpk_video_evento(EV_ERRO, erroCod, 0);
  }
  NV_PASSO("video: mfBombear"); mfBombear();
  NV_PASSO("video: tbBombear"); tbBombear();
  NV_PASSO("video: iniBombear"); iniBombear();
  NV_PASSO("video: convBombear"); convBombear();
  { unsigned g = audioext_pedido_geracao();
    if (g != extPedidoVisto) { extPedidoVisto = g; extReabrirPend = 1; } }
  if (extReabrirPend) extReabrir();
  // "Scan again" (Audio sync, owner 18/11): the whole sync once more from
  // where the picture is, subtitles first, then the audio refine scored with
  // them (doa_dopasuj_fino); no subtitle pair, the whole audio match.
  if (audioext_dopasuj_pedido_consumir()) {
    if (dv.ativo && doa_audio() >= DOA_DOADOR(0)) {
      printf("[doador] scan again at %.1f s: subtitles first, then the audio (offset now %+d ms)\n", video_pos(), audioext_offset_ms());
      fflush(stdout);
      doadorleg_cancelar();
      dv.autoFeito = 1; dv.legEstado = 1; dv.finoFeito = 0; dv.finoEm = 0;
      // The edit map from scratch (owner 18/11), then the refines again.
      dv.mapaPode = dv.mapaFeito = dv.mapaN = 0;
      doa_mapa_definir(NULL, 0);
      doadorleg_iniciar(dvPos());
    } else audioext_dopasuj_resultado(0, NULL);
  }
  if (!dv.ativo && audioext_dopasuj_ativo()) audioext_dopasuj_resultado(0, NULL);
  doadorBombear();
  tpk45Vigiar();
  NV_PASSO("video: reabrindoVigiar"); reabrindoVigiar();
  NV_PASSO("video: escolhasPendentes"); escolhasPendentes();
  NV_PASSO("video: legendaVigiarSilencio"); legendaVigiarSilencio(SDL_GetTicks());
  NV_PASSO("video: player/recon");
  // O SetPlaybackRate exige Ready/Playing/Paused: so com o prepare feito.
  int rate = video_taxa_efetiva();
  if (!velRecusada && pronto && hEscolher && velEnviada != rate) {
    velEnviada = rate;
    hEscolher(3, velEnviada);
  }
  // Reabrindo depois da volta: a maquina dela decide erro, prazo, seek e
  // pausa; o watchdog e a reconexao de sempre ficam de fora ate ela terminar.
  int emRet = retVigiar();
  if (retDesistiu) return;
  double pos = video_pos();
  int preso = atomic_exchange(&playerPreso, -2);
  // Ao vivo (sem reconexao) a tecla recusada so e ignorada, como antes do #412.
  if (!emRet && preso >= -1 && ativo && reconPermitida && !terminou && !recon.pendente && !falhou) recuperarPlayer(preso);
  if (emRet) vigiaAtiva = 0; else vigiarPlayer(pos);
  sondaMkv(pos);
  if (pronto && pos > 0.5) reconIniciou = 1;
  if (pronto && !cv.reabrindo && posReal() > 0.5) cv.fonteTocou = 1;
  if (cv.ativo && pronto && !cv.reabrindo && (cv.deslocOk || !cv.prog) && posReal() > 0.5) cv.posConhecida = posReal();
  if (pronto && reconBuscarMs < 0) nv_recon_progresso(&recon, pos);
  // O seek do recarregar sai com o player ja tocando: o host da Start logo
  // depois do prepare, e um seek no meio disso concorre com ele.
  if (reconBuscarMs >= 0 && pronto && tocando) {
    int ms = reconBuscarMs;
    unsigned buscaGerEnvio = buscaArmar(ms);
    cv.reabAck = 0;   // o seek da operacao sai agora: vale o ack que vier
    cv.reabGer = buscaGerEnvio;
    reconBuscarMs = -1;
    atomic_store(&buscaAlvoMs, ms);
    if (cv.ativo && cv.prog) {
      // Progressivo: o seek pendente reabre o fluxo no alvo (?t=); o TS nao tem
      // seek cru. Sem URL do servidor, fica no ponto atual.
      double alvo = ms / 1000.0;
      if (dts_tpk_url_em(alvo, cv.url, sizeof cv.url)) {
        cv.seekPend = 1; cv.seekAlvo = alvo; cv.seekEm = SDL_GetTicks(); cv.deslocOk = 0;
        convReabrir(alvo, "seek pendente");
        abrirSessao();
        if (cv.reabrindo) cv.reabSeekUsr = reconBuscaUsr;
      } else
        atomic_store(&buscaAlvoMs, -1);   // seek adiado sem fluxo novo: alvo fora de voo
    } else {
      hostBuscar(ms, buscaGerEnvio);
      if (cv.ativo) { cv.seekPend = 1; cv.seekAlvo = ms / 1000.0; cv.seekEm = SDL_GetTicks(); }
    }
    vigiaAtiva = 0;
    printf("[video] reconexao: retomado em %ds\n", ms / 1000);
    fflush(stdout);
  }
  if (reconPausa >= 0 && pronto && tocando && reconBuscarMs < 0 && !reconErroPend && !recon.pendente) {
    if (hPausar) hPausar(reconPausa);
    reconPausa = -1;
  }
  if (resgateAte) {
    if (cv.ativo || parado || !ativo) resgateAte = 0;   // o conversor assumiu (ou saiu)
    else if (!cv.sondando && (!naoSupPend || (int)(SDL_GetTicks() - resgateAte) >= 0)) {
      // convBombear ja decidiu e nao converteu (nenhuma faixa para converter,
      // conversor recusou), ou o cabecalho nao chegou a tempo: falhou. A sonda
      // do conversor (MP4) em curso decide antes.
      resgateAte = 0;
      printf("[dts-tpk] the converter did not take over: the source failed (TV refused the audio; header %s, %d track(s), %s)\n",
             mkvEstado == 3 ? "read" : mkvEstado == 2 ? "still reading" : "not read", mkvN,
             naoSupPend ? "timed out waiting" : "nothing to convert");
      fflush(stdout);
      falhou = 1;
    }
  }
  if (!falhou && !parado && (!pronto || reconBuscarMs >= 0 || (!pausaPedida && bufferando)) &&
      nv_recon_expirou(&recon, SDL_GetTicks())) {
    reconErroCod = NV_RECON_TPK_CONNECTION_FAILED; reconErroPend = 1;
    farolprod_erro(FP_TIZEN_TPK, NULL, NV_RECON_TPK_CONNECTION_FAILED, 0);
  }
  // A burned stream the TV player never prepares and never reports an error
  // for (Opus, 16/11: stuck at 0.3 s for minutes after the retry): after 30 s
  // it counts as a player error, so the retry / the original file follow.
  if (tb.ativo && pronto) { tb.esperaDesde = 0; tbLentoFim("it started"); }
  /* Owner 24/11/2026: 10 s after the switch with no picture yet, a notice
   * offers to go back (OK -> the original at the point the burned stream was
   * opened at). Without OK the 16/11 waits below go on. */
  if (tb.ativo && tb.esperaDesde && !pronto && !parado && !retomando && !tb.lento &&
      SDL_GetTicks() - tb.esperaDesde >= TB_LENTO_MS) {
    tb.lento = 1; tb.aviso = 3;
    printf("[tbburn] %s has no picture %u ms after the switch: notice up (OK goes back to the original at %.1f s)\n",
           tb.tba ? "Nuvio's Passthrough stream" : "TorBox's burned stream", (unsigned)(SDL_GetTicks() - tb.esperaDesde), tb.alvo);
    fflush(stdout);
  }
  if (tb.ativo && tb.esperaDesde && !pronto && !parado && !reconErroPend && !retomando && SDL_GetTicks() - tb.esperaDesde > 30000u) {
    printf("[tbburn] %s did not start in 30 s (no error from the TV player): treated as a player error\n",
           tb.tba ? "Nuvio's Passthrough stream" : "TorBox's burned stream");
    fflush(stdout);
    tb.esperaDesde = 0; reconErroCod = NV_RECON_TPK_CONNECTION_FAILED; reconErroPend = 1;
  }
  /* A burned stream that never played (30 s no start, or a player error before
   * its first picture) whose TorBox item is still in the account: the item is
   * stuck (logs 19-21). Back to the original + remove and re-add, once per file
   * per playback (tbburn.c), instead of the same-mode retry. Not known in the
   * account: the 16/11 path below (one retry, then the original). */
  if (reconErroPend && tb.ativo && !parado && !retomando && !tb.tocouLog && tbburn_item_na_conta(urlAtual) > 0) {
    printf("[tbburn] player error 0x%x on %s before it played\n", (unsigned)reconErroCod,
           tb.tba ? "Nuvio's Passthrough stream" : "TorBox's burned stream");
    fflush(stdout);
    reconErroPend = 0; reconLinhaRede = 0;
    nv_recon_zerar(&recon);
    tbLentoFim("back to the original");
    tbSemVideo(tb.tba ? "Nuvio's stream never started" : "TorBox's burned stream never started");
  }
  if (reconErroPend && tb.ativo && !parado && !retomando) {   // reopening after Home: retVigiar decides
    char mt[160] = "";
    if (tb.tba && tba_falhou(mt, sizeof mt)) { printf("[tbaudio] Nuvio's stream could not start: %s\n", mt); }
    printf("[tbburn] player error 0x%x on %s\n", (unsigned)reconErroCod,
           tb.tba ? "Nuvio's Passthrough stream (TorBox video + original audio)" : "TorBox's burned stream");
    fflush(stdout);
    reconErroPend = 0; reconLinhaRede = 0;
    nv_recon_zerar(&recon);
    // B (owner 14/11): Nuvio's stream gets one more try in the same mode at
    // the same position (at most once a minute) before burn-in turns off.
    // Another source's audio on it (owner 26/11/2026): the first try drops
    // the donor (the burned stream with this file's audio, the same retry).
    if (dv.ativo && dv.tb && tb.urlTb[0] && (!tb.retentouEm || SDL_GetTicks() - tb.retentouEm > 60000u)) {
      char md[160] = "";
      tb.retentouEm = SDL_GetTicks();
      printf("[doador] player error on the other source's master over the burned picture%s%s: without it\n", doa_falhou(md, sizeof md) ? ": " : "", md);
      fflush(stdout);
      tbDoaDesistir(i18n("the TV player did not start its audio"));
    } else if (tb.tba && tb.urlTb[0] && (!tb.retentouEm || SDL_GetTicks() - tb.retentouEm > 60000u)) {
      char m[sizeof tb.urlTb];
      double pos = video_pos();
      tb.retentouEm = SDL_GetTicks();
      snprintf(m, sizeof m, "%s", tb.urlTb);
      printf("[tbaudio] retrying Nuvio's stream once at %.1f s (%s)\n", pos, TBA_NOME[ajustes_tb_audio_modo()]);
      fflush(stdout);
      tbUrlPlayer(m);
      tbReabrir(pos);
    } else tbDesligar(tb.tba ? "the TV player failed on Nuvio's stream again" : "the TV player failed on TorBox's stream", 1);
  }
  if (reconErroPend && !cv.ativo && !parado) {
    Uint32 agora = SDL_GetTicks();
    if (resgateAte) {
      printf("[dts-tpk] player error 0x%x while the converter takes over: ignored\n", (unsigned)reconErroCod);
      fflush(stdout);
      reconErroPend = 0; reconLinhaRede = 0;
    } else if ((unsigned)reconErroCod == TPK_ERRO_AUDIO && !reconIniciou && convPossivel()) {
      printf("[dts-tpk] the TV refused the audio codec: the converter takes over (not a failed source; %u s to start)\n",
             RESGATE_MS / 1000u);
      fflush(stdout);
      resgateAte = (agora + RESGATE_MS) | 1u;
      naoSupPend = 1;
      reconErroPend = 0; reconLinhaRede = 0;
    }
  }
  if (reconErroPend) {
    int antes = recon.tentativa;
    int rede = nv_recon_rede_tpk(reconErroCod, NULL) || reconLinhaRede;
    // Link do CDN e a fonte ja tocou: qualquer erro pode ser o link vencido. A
    // reconexao abre de novo pelo link do addon, que da um link novo do CDN.
    if (!rede && cdn.usado && !cv.ativo && reconIniciou && !recon.tentativa) {
      rede = 1;
      printf("[fonte-cdn] player error 0x%x after playing with a CDN link (%u min old): reconnecting with a fresh link\n",
             (unsigned)reconErroCod, (unsigned)(cdnIdade() / 60000u));
      fflush(stdout);
    }
    reconErroPend = 0; reconLinhaRede = 0;
    int alvoMs = reconAlvoMs;
    reconAlvoMs = -1;
    if (reconPermitida && urlAtual[0] && (reconIniciou || recon.tentativa) &&
        nv_recon_erro(&recon, rede, SDL_GetTicks(), alvoMs >= 0 ? alvoMs / 1000.0 : pos)) {
      if (alvoMs >= 0) { recon.alvo = alvoMs / 1000.0; reconBuscaUsr = 0; }
      if (!antes) {
        reconAudio = audioAtual; reconLeg = legAtual; reconBuscaUsr = 0;
        // So a reabertura pelo servidor local ha pouco (mkvfix) e "preparo":
        // ali o player fala com o 127.0.0.1 do app, e a falha e do arquivo
        // sendo preparado. Com o arquivo ORIGINAL na TV (sonda no ar ou seek
        // segurado esperando ela) um erro de rede e a conexao de verdade
        // caindo — o aviso tem de ser o de conexao, nao o de preparo.
        reconPreparo = mf.ativo && mf.ligouEm &&
                       SDL_GetTicks() - mf.ligouEm < 8000u;
      }
      if (recon.tentativa != antes) {
        farolprod_recon(FP_TIZEN_TPK, NULL, reconErroCod, recon.tentativa,
                        nv_recon_espera_ms(recon.tentativa));
        if (reconPreparo)
          printf("[video] seek failed during the mkvfix check (0x%x): retry %d/%d in %us\n",
                 (unsigned)reconErroCod, recon.tentativa, NV_RECON_MAX,
                 nv_recon_espera_ms(recon.tentativa) / 1000u);
        else
          printf("[video] conexao caiu (0x%x): tentativa %d/%d, espera %us\n",
                 (unsigned)reconErroCod, recon.tentativa, NV_RECON_MAX,
                 nv_recon_espera_ms(recon.tentativa) / 1000u);
        fflush(stdout);
      }
      bufferando = 0;
    } else {
      if (recon.esgotou) { printf("[video] reconexao: desistiu depois de %d tentativas\n", NV_RECON_MAX); fflush(stdout); }
      falhou = 1;
    }
  }
  if (nv_recon_vencida(&recon, SDL_GetTicks())) {
    printf("[video] reconectando: alvo %.0fs, tentativa %d\n", recon.alvo, recon.tentativa);
    fflush(stdout);
    if (recon.alvo > 0.5) posReconLeg = recon.alvo;
    else if (progressoPos > 0.5) posReconLeg = progressoPos;
    reconFaixasPend = 1;
    reconBuscarMs = recon.alvo > 1.0 ? (int)(recon.alvo * 1000.0) : -1;
    if (!cv.ativo && recon.alvo >= 0) {
      /* #728: sem o convertido o player reabre antes do seek — video_pos() nao
       * pode cair para 0 e arrastar a legenda (igual ao #710 no .wgt). O alvo
       * mantido e o da tentativa NOVA: um seek enfileirado a 0 s substitui a
       * posicao da queda. reabSeekUsr/reabAck seguem a operacao que vem: valem
       * se o alvo e um seek do usuario (reconBuscaUsr); sem seek a confirmar
       * (reconBuscarMs < 0) o ack nasce dado. */
      cv.reabrindo = 1;
      cv.posMantida = recon.alvo;
      cv.reabriuEm = SDL_GetTicks();
      cv.reabTocandoEm = 0;
      cv.reabSeekUsr = reconBuscaUsr;
      cv.reabAck = reconBuscarMs < 0; cv.reabGer = 0;
      printf("[video] reconexao TPK: mantem pos %.1f s ate reabrir (tentativa %d)\n",
             cv.posMantida, recon.tentativa);
      fflush(stdout);
    }
    if (cv.ativo) {
      double alvo = recon.alvo > 1.0 ? recon.alvo : cv.posConhecida;
      convReabrir(alvo, "reconexao");
      cv.reabSeekUsr = reconBuscaUsr;
      // Progressivo: o fluxo recomeca no alvo (?t=); nunca seek cru nele.
      if (cv.prog) {
        reconBuscarMs = -1; cv.deslocOk = 0;
        if (dts_tpk_url_em(alvo, cv.url, sizeof cv.url)) {
          cv.seekPend = 1; cv.seekAlvo = alvo; cv.seekEm = SDL_GetTicks();
        } else {
          printf("[dts-tpk] reconexao: o servidor nao deu o fluxo em %.1f s; reabrindo o fluxo atual\n", alvo);
          fflush(stdout);
        }
      }
    }
    abrirSessao();
  }
}
void video_parar(void) {
  hostInvalidar();
  atomic_store(&fimSessaoVelha, 0);
  if (suspenso || retomando || retDesistiu) { printf("[fundo] player closed: resume state cleared\n"); fflush(stdout); }
  retZerar();
  mkvfix_adiantar_soltar("player closed");
  largura = altura = 0; // Stopped stream metadata must not shape the next live open.
  parado = 1; resgateAte = 0;
  cdn.pend = 0; cdn.usado = 0; cdn.arquivo = 0;
  atomic_fetch_add(&cdnGer, 1);
  if (cv.ativo || cv.sondando) convFechar();
  memset(&cv, 0, sizeof cv); cv.buscarMs = -1; naoSupPend = 0;
  if (tb.pend || tb.registrando) tbburn_cancelar();   // a re-add still waiting stops asking too
  tbDoaFechar(0);
  if (tb.tba) tba_fechar();
  tbr_encerrar();
  if (tb.origMarcado) tbburn_original_parou();
  memset(&tb, 0, sizeof tb);
  emTrailer = emCartao = 0;
  cartaoSemCover = 0;
  planoW = planoH = 0;
  temRoi = 0;
  memset(&mf, 0, sizeof mf);
  mkvfix_parar();
  capmkv_zerar();   // fio de capitulos em voo nao alimenta o proximo titulo
  audioPend = legPend = -1; comecou = 0; comecouEm = 0; audioComecou = 0; legReescrever = -1;
  legEscrito = -1; seekNearWrite = 0; legEsperaSeekEm = 0;
  atomic_store(&legSeekChegou, 0);
  legendaLimpar(1);
  nv_recon_zerar(&recon);
  reconErroPend = 0; reconFaixasPend = 0; reconBuscarMs = -1; reconPausa = -1; reconBuscaUsr = 0;
  reconAlvoMs = buscaAlvoMs = -1;
  posReconLeg = -1.0;
  atomic_store(&playerPreso, -2); // aviso de antes da saida nao reabre o video
  pthread_mutex_lock(&buscaGerTrava);
  buscaGerFio = 0;   // o host parou: ack da sessao morta nao confirma nada
  buscaGerHost = 0;
  atomic_store(&buscaFalhouGer, 0);
  pthread_mutex_unlock(&buscaGerTrava);
  if (ativo && hParar) hParar();
  ativo = pronto = tocando = 0;
  // AS FAIXAS SAEM COM O VIDEO (27/10). O memset do `cv` acima zerava
  // cv.recusadas e deixava mkvN/faixasLidas/nAudio do episodio fechado: o
  // proximo video_bombear refazia o casamento e a ordem do audio sobre a lista
  // velha ("[mkv] contagem" e "audio pela ordem ... fica" depois do Voltar).
  // A geracao nova faz um fioMkv ainda na rede descartar o que trouxer;
  // video_tocar zera o mesmo ao abrir o proximo.
  mkvGeracao++; mkvN = 0; mkvDurArq = 0; mkvDurAviso = 0; mkvEstado = 0; faixasNovas = 0; faixasLidas = 0;
  nAudio = nLeg = 0; audioAtual = 0; legAtual = -1; nNovasA = nNovasL = 0;
}
void video_pausar(int p) {
  int estavaPausado = pausaPedida;
  // Suspensa nao ha player; reabrindo, a maquina da volta aplica no fim.
  if (suspenso || retDesistiu) { pausaPedida = p != 0; return; }
  if (retomando) {
    retQuerTocar = !p; pausaPedida = p != 0;
    printf("[fundo] %s pressed while reopening\n", p ? "Pause" : "Play");
    fflush(stdout);
    return;
  }
  pausaPedida = p != 0; vigiaAtiva = 0;
  if (!p) atomic_store(&pausaAck, 0);
  // Retomar com o link do CDN vencido: abre de novo na posicao com link novo
  // (o player abre tocando). A pausa longa e o caso classico do link que morre.
  if (!p && estavaPausado && pronto && cdnVelho()) { cdnRenovar(posReal(), "resume"); return; }
  if (nv_recon_ativa(&recon) && (recon.pendente || reconErroPend || !pronto || reconBuscarMs >= 0)) reconPausa = pausaPedida; else if (hPausar) hPausar(p); }
// O host confirma a pausa desta sessao (EV_PAUSADO a=1, so com o player lido em
// Paused). Interrupcao da TV, Play, seek em voo, erro ou sessao nova apagam.
int video_pausa_confirmada(void) {
  return ativo && pronto && pausaPedida && atomic_load(&pausaAck) && !suspenso && !retomando &&
         !retDesistiu && !falhou && !terminou;
}
void video_volume(int pct) { if (hVolume) hVolume(pct); }
void video_buscar(double s) {
  // Seek entre o EV_FIM e o bombeamento que o consumiria: o `terminou = 0`
  // dos caminhos abaixo pularia a limpeza do fim e a reabertura velha (capa e
  // posicao seguradas) sobreviveria ao seek novo, confirmado e tudo.
  if (atomic_exchange(&terminou, 0)) fimConsumir();
  mf.buscaAlvo = s; mf.buscaEm = SDL_GetTicks() | 1u;
  if (suspenso || retDesistiu) { retAlvo = s; retDe = "seek while suspended"; return; }
  if (retomando) {
    // O alvo da volta passa a ser este; com o seek dela ja enviado, outro exato.
    retAlvo = s; cv.posMantida = s;
    if (retBusca > 0 && !(cv.ativo && cv.prog)) {
      int ms = (int)(s * 1000.0);
      retBuscarExato(ms);
      retBusca = 1; retBuscaEm = SDL_GetTicks();
    } else if (retBusca > 0) {
      retAbrir();   // progressivo: fluxo novo no alvo
    }
    printf("[fundo] seek to %.3f s while reopening\n", s);
    fflush(stdout);
    return;
  }
  if (nv_recon_ativa(&recon)) {
    recon.alvo = s;
    reconBuscaUsr = 1;   // o alvo da reconexao passa a ser o seek do usuario
    if (recon.pendente || reconErroPend || !pronto || reconBuscarMs >= 0) {
      reconBuscarMs = (int)(s * 1000.0);
      /* A posicao de referencia segue o alvo novo (na base integrada ela
       * alimenta o relogio mantido da #710): sem isto um seek a 0 s na espera
       * pregava o relogio na posicao da queda. */
      progressoEm = SDL_GetTicks(); progressoPos = s;
      /* #728: o "reabrindo" aponta para o alvo NOVO do seek na hora — sem isto o
       * vigia segurava a posicao da queda ate 30 s (barra, toast e capa presos).
       * A marca vale ja (reconBuscaUsr): a reabertura que vem mira recon.alvo,
       * o alvo do usuario — e o ack dela tera de chegar de novo (reabAck). */
      cv.reabSeekUsr = 1;
      if (cv.reabrindo) { cv.posMantida = s; cv.reabTocandoEm = 0; cv.reabAck = 0; cv.reabGer = 0; }
      return;
    }
  }
  progressoEm = SDL_GetTicks(); progressoPos = video_pos(); vigiaAtiva = 1;
  atomic_store(&pausaAck, 0);   // o host reconfirma ao pousar pausado
  unsigned buscaGerEnvio = buscaArmar((int)(s * 1000.0));
  // #728: o alvo do reabrindo passa a ser este seek — vale so o ack dele.
  if (cv.reabrindo) { cv.posMantida = s; cv.reabTocandoEm = 0; cv.reabSeekUsr = 1; cv.reabAck = 0;
                     cv.reabGer = buscaGerEnvio; }
  legEsperaSeekEm = 0;
  if (legEscrito >= 0 && travaLeg) {
    Uint32 envEm;
    SDL_LockMutex(travaLeg);
    envEm = legEnvEm;
    SDL_UnlockMutex(travaLeg);
    if (SDL_GetTicks() - envEm < LEG_ACOMODAR_MS * 2) seekNearWrite = 1;
  }
  if (cv.ativo) { cv.seekPend = 1; cv.seekAlvo = s; cv.seekEm = SDL_GetTicks(); }
  if (cv.ativo && cv.prog) {
    // Progressivo: o fluxo recomeca no quadro-chave antes de `s` (?t=).
    if (dts_tpk_url_em(s, cv.url, sizeof cv.url)) {
      printf("[dts-tpk] seek progressivo para %.1f s: fluxo novo\n", s);
      fflush(stdout);
      cv.deslocOk = 0;
      convReabrir(s, "seek");
      abrirSessao();
      if (cv.reabrindo) cv.reabSeekUsr = 1;
    } else {
      // Nunca um seek cru no fluxo progressivo (o player nao sabe buscar nele).
      printf("[dts-tpk] seek progressivo para %.1f s: o servidor nao deu o fluxo novo; fica onde esta\n", s);
      fflush(stdout);
      cv.seekPend = 0;
      atomic_store(&buscaAlvoMs, -1);   // seek recusado sem sair: alvo fora de voo
    }
    if (atomic_exchange(&terminou, 0)) fimConsumir();
    return;
  }
  // Seek com o link do CDN vencido: o seek abriria uma conexao nova com ele.
  if (pronto && cdnVelho()) { cdnRenovar(s, "seek"); cv.reabSeekUsr = 1; if (atomic_exchange(&terminou, 0)) fimConsumir(); return; }
  // MKV com o indice so no segundo SeekHead (mkvfix.h): a TV recusaria.
  if (!cv.ativo && !mf.ativo && pronto) {
    if (!mf.sondou) mfSondar();
    if (mf.sondou) {
      int e = mkvfix_estado();
      if (e == MKVFIX_PRECISA) { mfLigar(s, "seek (the TV can't seek this file as served)"); cv.reabSeekUsr = 1; if (atomic_exchange(&terminou, 0)) fimConsumir(); return; }
      if (e == MKVFIX_SONDANDO) {
        // Segura ate a sonda responder (mfBombear); o seek mais novo vence.
        // EOF antes de armar: o fimConsumir nao derruba o seek segurado.
        if (atomic_exchange(&terminou, 0)) fimConsumir();
        if (!mf.pend) mf.pendEm = SDL_GetTicks();
        // Seek retido substituido por um mais novo sem sair: no host legado a
        // geracao que o fio espera ver passa a ser a do pedido vencedor.
        if (mf.pend && !hBuscarGer) {
          pthread_mutex_lock(&buscaGerTrava);
          if (buscaGerFio == mf.pendGer) {
            buscaGerFio = buscaGerEnvio;
            buscaFioMs = (int)(s * 1000.0);
          }
          pthread_mutex_unlock(&buscaGerTrava);
        }
        mf.pendGer = buscaGerEnvio;
        mf.pend = 1; mf.pendAlvo = s;
        return;
      }
    }
  }
  hostBuscar((int)(s * 1000.0), buscaGerEnvio);
  // Um EV_FIM pode ter publicado depois da leitura da entrada (ex.: durante o
  // preparo ou no hBuscar): a zeragem cega apagava a notificacao antes do
  // bombeamento e fimConsumir nao rodava. O exchange consome esse EOF com a
  // mesma limpeza e ainda deixa passar o EOF que chegar depois desta linha.
  if (atomic_exchange(&terminou, 0)) fimConsumir();
  // #783: um EV_PRESO da sessao encerrada pode vencer o quadro que zera
  // terminou; a volta depois do seek nao pode reabrir o titulo terminado.
  atomic_store(&playerPreso, -2);
}
void video_janela(int x, int y, int w, int h) {
  planoX=x; planoY=y; planoW=w; planoH=h;
  temRoi = 0;   // reposicionar invalida o recorte do destino anterior
  if (hJanela) hJanela(x, y, w, h);
}

// RECORTE DE FONTE EMULADO PELO RETANGULO DE DESTINO (ROI).
//
// O webOS recorta pela FONTE: o ACB aceita (sx,sy,sw,sh) do quadro decodificado
// mais um destino, e os modos de aspecto do player saem disso. O
// Tizen.Multimedia.Player (tizen-tpk/Video.cs) NAO tem retangulo de fonte — so
// DisplaySettings.SetRoi, que e o DESTINO na tela. A primeira versao disto
// descartava a fonte e aplicava so o destino, e o resultado era que TODO modo
// de aspecto desenhava o mesmo retangulo: na TV o botao de recorte/zoom nao
// mudava nada, em nenhum modo (#178).
//
// A conta que substitui: desenhar o recorte (sx,sy,sw,sh) dentro de
// (dx,dy,dw,dh) e o MESMO que desenhar o quadro INTEIRO num retangulo maior,
// deslocado para que o pedaco desejado caia sobre o destino.
//
//   escalaX = dw/sw            (quanto a fonte e ampliada na horizontal)
//   escalaY = dh/sh            (idem vertical)
//   W = qw * escalaX           (o quadro inteiro nessa escala)
//   H = qh * escalaY
//   X = dx - sx * escalaX      (recua a origem para o recorte cair em dx)
//   Y = dy - sy * escalaY
//
// O que sobra para fora da tela e o que o recorte descartaria. O ROI resultante
// pode ser MAIOR que a tela e ter origem NEGATIVA — e Video.cs.Janela deixa
// esse retangulo passar cru ao SetRoi (so cai em LetterBox no quadro cheio sem
// zoom).
//
// ROI FORA DA TELA NAO SAI MAIS (#188, #195). Desde este zoom (1.6.x), todo
// trailer do destaque manda um ROI assim (o zoom padrao do trailer e 1,34) e
// as S90C/S90D/QN90D (Tizen 9) mostram a tela inicial da Samsung no lugar do
// video, com o som tocando. A imagem do que esta atras do app aparecendo onde
// o furo nao tem video ja foi vista na S90D (#185). NAO PROVADO que o firmware
// apaga o plano com ROI fora do painel, mas e o que o webOS faz (player.c,
// aplicarAspecto: "retangulo fora do painel nao e recorte, e retangulo
// invalido: o plano apaga") e o zoom nunca foi visto funcionando numa Samsung.
// Por isso o padrao volta a ser o de antes do zoom: video_recorte_fonte() = 0
// (o player fica nos modos sem recorte, o trailer sem zoom) e, se alguem
// chamar isto mesmo assim, um ROI que sai da tela vira o destino cru.
// NV_TPK_ZOOM_ROI=1 liga o zoom de novo, so para canario.
#ifndef NV_TPK_ZOOM_ROI
#define NV_TPK_ZOOM_ROI 0
#endif
// #203: no 4/5 (NV_TPK40) o botao de aspecto do PLAYER ficava sem efeito: sem
// recorte o ciclo so oferece "Original". O host 4/5 aplica o destino movendo a
// janela do video (Video.cs JanelaTizen45), que nao e o ROI que apagava o plano
// no Tizen 9, entao o player libera os modos de recorte la. O trailer segue
// sem zoom (video_recorte_fonte_trailer) a nao ser que o ajuste esteja ligado.
#ifdef NV_TPK40
#define NV_TPK_PLAYER_RECORTE 1
#else
#define NV_TPK_PLAYER_RECORTE 0
#endif
// Flag de EXECUCAO (#241, #290): Ajustes > Trailers > "Zoom no trailer e no
// player (experimental)" deixa cada dono testar na propria TV. Comeca no padrao de compilacao acima.
static int zoomRoi = 0;
// 1 so enquanto o que toca e um TRAILER (trailer.c marca depois do video_tocar);
// zerado a cada abertura e em video_parar. So informativo desde o #290: com o
// ajuste ligado o player tambem ganha ROI fora da tela.
void video_tpk_trailer_marcar(int sim) { emTrailer = sim ? 1 : 0; }
// #471: o destino atual e o furo do cartao da home (trailer.c, trailer_no_cartao).
void video_tpk_cartao_marcar(int sim) { emCartao = sim ? 1 : 0; }
void video_tpk_zoom_roi_definir(int ligado) {
  ligado = ligado ? 1 : 0;
  if (ligado == zoomRoi) return;
  zoomRoi = ligado;
  printf("[trailer] tpk zoom ROI (trailer + player): %s (setting)\n", ligado ? "on" : "off");
  fflush(stdout);
}
int video_tpk_zoom_roi(void) { return zoomRoi; }
#define TPK_TELA_W 1920   // o host (Program.cs) usa 1920x1080 e o layout tambem
#define TPK_TELA_H 1080
static unsigned roiForaLogado;
static int roiNaTela(int x, int y, int w, int h) {
  return w > 0 && h > 0 && x >= 0 && y >= 0 && x + w <= TPK_TELA_W && y + h <= TPK_TELA_H;
}
// Quadro (largura x altura) inteiro, proporcional, centrado em (x,y,w,h).
static void encaixar(int x, int y, int w, int h, int *fx, int *fy, int *fw, int *fh) {
  int ew = w, eh = h;
  if ((double)w * altura > (double)h * largura) ew = (int)((double)h * largura / altura + 0.5) & ~1;
  else eh = (int)((double)w * altura / largura + 0.5) & ~1;
  *fx = x + (w - ew) / 2; *fy = y + (h - eh) / 2; *fw = ew; *fh = eh;
}
// Versao da Tizen (gpunivel.c le platform.version). Maior e menor entram na
// conta: "6.5" nao pode virar 6 (#709 capa o ASS so na 6.0).
static int tizenMaior, tizenMenor;
void video_tpk_tizen_definir(const char *v) {
  tizenMaior = 0; tizenMenor = 0;
  if (v) sscanf(v, "%d.%d", &tizenMaior, &tizenMenor);
  assperf_tv_lenta_definir(tizenMaior >= 4 && tizenMaior <= 6);   /* busy ASS scenes: 50 %, further ahead */
  assperf_tizen_definir(tizenMaior);   /* default render mode: 7+ High, 6 Medium, 4/5 Low (owner 23/11/2026) */
}
int video_tpk_tizen_maior(void) { return tizenMaior; }
int video_tpk_tizen_menor(void) { return tizenMenor; }
// How the TV is kept off the ASS tracks (mkvfix.h): Void on Tizen 4-6 (their
// players broke up the video with 2.0.8's Hidden; Void confirmed on a Tizen 6
// TV, 17/11/2026), Hidden on 7+ and when the version is unknown (the S95C is
// fine with it).
static int modoAss(void) {
  static int logado = -1;
  int m = tizenMaior >= 4 && tizenMaior <= 6 ? MKVFIX_ASS_ANULAR : MKVFIX_ASS_ESCONDER;
  if (logado != m) {
    logado = m;
    printf("[mkvfix] ASS tracks and the TV: %s (Tizen %d)\n", m == MKVFIX_ASS_ANULAR ? "Void" : "Hidden", tizenMaior);
    fflush(stdout);
  }
  return m;
}
// COVER NO CARTAO (#471): so na Tizen 6.x (a TV do relato, uma AU7000 6.0) ou com
// o zoom experimental ligado. ROI com origem negativa nunca foi visto no 4/5 (#426)
// e apaga o plano na Tizen 9 (#188), entao as demais familias ficam no quadro
// inteiro encaixado. A prova visual do cover nesta TV ainda e do dono.
static int coverCartao(void) { return tizenMaior == 6 || NV_TPK_ZOOM_ROI || zoomRoi; }
// O modo EFETIVO: home.c abre o furo e trailer.c espera o recorte por aqui.
int video_tpk_cartao_cover(void) { return coverCartao() && !cartaoSemCover; }
void video_tpk_cartao_destino(float x, float y, float w, float h, float *ox, float *oy, float *ow, float *oh) {
  float fx=x, fy=y, fw=w, fh=h;
  if (!video_tpk_cartao_cover()) {
    float asp = (largura > 0 && altura > 0) ? (float)largura / (float)altura : 16.0f / 9.0f;
    if (w / h > asp) { fw = h * asp; fx = x + (w - fw) * 0.5f; }
    else             { fh = w / asp; fy = y + (h - fh) * 0.5f; }
    fx = (float)(int)(fx + 0.5f); fy = (float)(int)(fy + 0.5f);
    fw = (float)((int)(fw + 0.5f) & ~1); fh = (float)((int)(fh + 0.5f) & ~1);
  }
  if (ox) *ox=fx; if (oy) *oy=fy; if (ow) *ow=fw; if (oh) *oh=fh;
}
// O furo e a intersecao do plano final com o cartao: cover nunca apaga fora dele.
void video_tpk_cartao_furo(float x, float y, float w, float h, float *ox, float *oy, float *ow, float *oh) {
  float fx, fy, fw, fh;
  if (emTrailer && emCartao && planoW > 0 && planoH > 0) {
    fx=planoX; fy=planoY; fw=planoW; fh=planoH;
  } else video_tpk_cartao_destino(x,y,w,h,&fx,&fy,&fw,&fh);
  float right = fx + fw < x + w ? fx + fw : x + w;
  float bottom = fy + fh < y + h ? fy + fh : y + h;
  if (fx < x) fx=x; if (fy < y) fy=y;
  fw = right > fx ? right - fx : 0; fh = bottom > fy ? bottom - fy : 0;
  if (ox) *ox=fx; if (oy) *oy=fy; if (ow) *ow=fw; if (oh) *oh=fh;
}
static unsigned cartaoLogado;
static void cartaoModo(const char *modo, const char *porque) {
  if (cartaoLogado == sessao) return;
  cartaoLogado = sessao;
  printf("[trailer] tpk cartao: %s (%s, tizen %d)\n", modo, porque, tizenMaior);
  fflush(stdout);
}
static void cartaoEncaixar(int x, int y, int w, int h, const char *porque) {
  int fx, fy, fw, fh;
  encaixar(x, y, w, h, &fx, &fy, &fw, &fh);
  cartaoModo("letterbox", porque);
  video_janela(fx, fy, fw, fh);
}
void video_janela_fonte(int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh) {
  double qw = largura, qh = altura, ex, ey;
  int X, Y, W, H, lx, ly, lw, lh, cartao;

  // Sem as dimensoes do quadro, ou sem recorte de verdade, o destino cru serve.
  if (qw < 2.0 || qh < 2.0 || sw <= 0 || sh <= 0) { temRoi = 0; video_janela(dx, dy, dw, dh); return; }
  // Trailer do CARTAO: quadro inteiro encaixado (ver video_tpk_cartao_marcar).
  // Hero, detalhe e tela cheia seguem o caminho de sempre, abaixo.
  cartao = emTrailer && emCartao;
  if (cartao && !video_tpk_cartao_cover()) {
    // A home ja encaixou o destino pelo mesmo retangulo usado no furo.
    // Encaixar de novo perde pixels por arredondamento e expoe o fundo da TV.
    cartaoModo("letterbox", cartaoSemCover ? "cover recusado nesta sessao" : "cover sem prova nesta familia");
    video_janela(dx, dy, dw, dh);
    return;
  }
  if (cartao && sx <= 0 && sy <= 0 && sw >= (int)qw && sh >= (int)qh) { cartaoEncaixar(dx, dy, dw, dh, "quadro inteiro"); return; }
  // Recorte que cobre o quadro inteiro E o caso sem zoom: mesma coisa.
  if (sx <= 0 && sy <= 0 && sw >= (int)qw && sh >= (int)qh) { temRoi = 0; video_janela(dx, dy, dw, dh); return; }

  ex = (double)dw / (double)sw;
  ey = (double)dh / (double)sh;
  W  = (int)(qw * ex + 0.5);
  H  = (int)(qh * ey + 0.5);
  X  = (int)(dx - sx * ex + 0.5);
  Y  = (int)(dy - sy * ey + 0.5);

  // O plano maior que o painel (retrato no cartao) nao tem cover possivel.
  if (cartao && (W > TPK_TELA_W || H > TPK_TELA_H)) { cartaoSemCover = 1; cartaoEncaixar(dx, dy, dw, dh, "cover maior que o painel"); return; }

  printf("[video] tpk recorte %d,%d %dx%d de %.0fx%.0f -> roi %d,%d %dx%d\n",
         sx, sy, sw, sh, qw, qh, X, Y, W, H);
  fflush(stdout);
  if (cartao) cartaoModo("cover", "recorte de fonte");

  // Preserve the exact 2.0.4 fallback rectangle, including its opt-in gate.
  lx = X; ly = Y; lw = W; lh = H;
  if (cartao) encaixar(dx, dy, dw, dh, &lx, &ly, &lw, &lh);   // host sem ROI: encaixe
  else if (!NV_TPK_ZOOM_ROI && !NV_TPK_PLAYER_RECORTE && !zoomRoi && !roiNaTela(X,Y,W,H)) {
    lx = dx; ly = dy; lw = dw; lh = dh;
  }
  planoX=X; planoY=Y; planoW=W; planoH=H;
  // New hosts accept B without a diagnostic/experimental flag for the player.
  // Trailer zoom remains opt-in. Old staged hosts retain the previous gate.
  if (hAspecto && (!emTrailer || cartao || NV_TPK_ZOOM_ROI || zoomRoi || roiNaTela(X,Y,W,H))) {
    ultRoiX=X; ultRoiY=Y; ultRoiW=W; ultRoiH=H; temRoi=1;
    ultLegX=lx; ultLegY=ly; ultLegW=lw; ultLegH=lh;
    hAspecto(X,Y,W,H,lx,ly,lw,lh);
    return;
  }

  // #290: old host / trailer path.
  if (!cartao && !NV_TPK_ZOOM_ROI && !NV_TPK_PLAYER_RECORTE && !zoomRoi && !roiNaTela(X, Y, W, H)) {
    if (roiForaLogado != sessao) {
      roiForaLogado = sessao;
      printf("[video] tpk: roi fora da tela nao vai ao plano, fica o destino %d,%d %dx%d (sem zoom)\n",
             dx, dy, dw, dh);
      fflush(stdout);
    }
    temRoi = 0;
    video_janela(dx, dy, dw, dh);
    return;
  }

  ultRoiX = X; ultRoiY = Y; ultRoiW = W; ultRoiH = H; temRoi = 1;
  ultLegX=lx; ultLegY=ly; ultLegW=lw; ultLegH=lh;
  if (hJanela) hJanela(X, Y, W, H);
}
// #290 ("aspect ratio still doesn't work"): sem recorte o ciclo do player so
// oferecia modos que cabem na tela, e num 16:9 todos dao o mesmo retangulo. O
// mesmo ajuste experimental do trailer (desligado por padrao) libera os modos
// de recorte/zoom no player.
int  video_recorte_fonte(void) { return hAspecto != NULL || NV_TPK_ZOOM_ROI || NV_TPK_PLAYER_RECORTE || zoomRoi; }
int  video_recorte_fonte_trailer(void) { return NV_TPK_ZOOM_ROI || zoomRoi; }
// O host prende o plano em mais de um ponto depois do prepare; um ROI pedido
// cedo pode ser engolido. trailer.c/player.c repetem o pedido nos primeiros
// segundos por aqui — reenvia o ultimo ROI calculado, sem recalcular.
void video_recorte_reaplicar(void) {
  if (!temRoi) return;
  if (hAspecto) hAspecto(ultRoiX,ultRoiY,ultRoiW,ultRoiH,ultLegX,ultLegY,ultLegW,ultLegH);
  else if (hJanela) hJanela(ultRoiX,ultRoiY,ultRoiW,ultRoiH);
}
const char *video_url_atual(void) { return urlAtual; }
static double posReal(void) {
  if (cv.ativo && cv.prog) {
    // Ate o deslocamento ser conhecido, o comeco do fluxo (ou o alvo do seek, ou
    // a ultima posicao conhecida: 0 aqui virava "reconectando: alvo 0s").
    if (!cv.deslocOk) {
      double b = dts_tpk_inicio_stream();
      return b >= 0 ? b : cv.seekPend ? cv.seekAlvo : cv.posConhecida;
    }
    return (hPos && pronto) ? hPos() / 1000.0 + cv.desloc : cv.posConhecida;
  }
  return (hPos && pronto) ? hPos() / 1000.0 : 0;
}
// SEEK IN FLIGHT (player.c, owner 20/10): the host's position cache (posMs)
// only moves when SetPlayPositionAsync finishes, so until then video_pos() is
// the OLD position. The player keeps its target while this says 1.
int video_busca_em_voo(void) {
  // EOF publicado: a busca/reabertura no ar e da sessao que acabou — o proximo
  // bombeamento (ou um seek novo) a aposenta. Reporta-la aqui segurava o fim
  // de parte um quadro a mais e a capa sobre o video terminado.
  if (terminou) return 0;
  return atomic_load(&buscaAlvoMs) >= 0 || reconBuscarMs >= 0 || cv.reabrindo ||
         (cv.ativo && cv.seekPend) || mf.pend;
}
unsigned video_busca_falhas(void) { return atomic_load(&buscaFalhas); }
// The TV itself still seeking (sent, not confirmed, or reopening): without the
// converter's wait for playback (cv.seekPend). The landing hold (player.c
// capaPouso) hands over when this and buffering end (owner 28/11, log 8).
int video_tpk_busca_tv(void) {
  return atomic_load(&buscaAlvoMs) >= 0 || reconBuscarMs >= 0 || cv.reabrindo || mf.pend;
}
int video_tpk_reabrindo(void) { return cv.reabrindo || reconFaixasPend; }
int video_relogio_amostra(double *pos, double *carimbo, double *incerteza, unsigned *seq) {
  int ms; unsigned sq;
  if (!pronto || cv.reabrindo || (cv.ativo && cv.prog && !cv.deslocOk)) return 0;
  pthread_mutex_lock(&amTrava);
  sq = am.valido ? am.seq : 0; ms = am.ms; *carimbo = am.carimbo; *incerteza = am.incerteza;
  pthread_mutex_unlock(&amTrava);
  if (!sq) return 0;
  *pos = ms / 1000.0 + (cv.ativo && cv.prog ? cv.desloc : 0.0);
  *seq = sq;
  return 1;
}
/* Frame rate and HDR of the playing MKV (picture sync, legimagem.c).
 * 0 = unknown (not an MKV, or the header has no DefaultDuration). */
int video_tpk_quadro(double *fps, int *hdr) {
  int i;
  *fps = 0; *hdr = 0;
  for (i = 0; i < mkvN; i++)
    if (mkvFx[i].tipo == 1) {
      if (mkvFx[i].quadroNs > 0) *fps = 1e9 / (double)mkvFx[i].quadroNs;
      *hdr = mkvFx[i].transferencia == 16 || mkvFx[i].transferencia == 18 || mkvFx[i].dvPerfil > 0;
      break;
    }
  return *fps > 1.0;
}
int video_tpk_cor(int *matriz, int *faixa, int *hdr) {
  int i;
  *matriz = 0; *faixa = 0; *hdr = 0;
  for (i = 0; i < mkvN; i++)
    if (mkvFx[i].tipo == 1) {
      *matriz = mkvFx[i].matriz; *faixa = mkvFx[i].faixaCor;
      *hdr = mkvFx[i].transferencia == 16 || mkvFx[i].transferencia == 18 || mkvFx[i].dvPerfil > 0;
      return 1;
    }
  return 0;
}
int video_pos_incerta(void) {
  if (!atomic_load(&posIncerta)) return 0;
  // Sem leitura em 1,5 s (consulta presa): volta ao de antes em vez de esconder.
  if (SDL_GetTicks() - atomic_load(&incertaTick) > 1500u) { atomic_store(&posIncerta, 0); return 0; }
  return 1;
}
double video_pos(void) {
  double p;
  if (suspenso || retDesistiu) return retAlvo;
  // Opening at the saved point: the host is still seeking in Ready (no Start yet).
  if (ini.enviado && ini.estado == 0 && !tocando) return ini.ms / 1000.0;
  if (terminou && video_duracao() > 0) return video_duracao();
  if (cv.reabrindo) return cv.posMantida;
  p = posReal();
#ifdef NV_TPK
  if (posReconLeg >= 0.0) {
    if (!video_pronto() || p < 0.25 || p + 2.0 < posReconLeg || video_busca_em_voo())
      return posReconLeg;
    posReconLeg = -1.0;
  }
#endif
  return p;
}
double video_duracao(void) {
  // Progressivo: o player ve um fluxo sem fim; a duracao e a da fonte.
  if (cv.ativo && cv.prog) return dts_tpk_duracao();
  // A reabertura da volta ainda sem Prepare: a barra fica com a duracao de antes.
  if (durMs <= 0 && (suspenso || retomando || retDesistiu) && retDurMs > 0) return retDurMs / 1000.0;
  {
    double d = durMs / 1000.0, f = mkvDurArq;
    // TorBox's burned stream with TorBox's audio: the playlist's last segment
    // counts a full 5 s, so the player overstates the length by up to 5 s.
    // The file's own Duration wins when it is that much shorter.
    if (tb.ativo && !tb.tba && f > 0 && d > f && d - f < 5.5) {
      if (!mkvDurAviso) {
        mkvDurAviso = 1;
        printf("[tbburn] length: the player says %.2f s, the file %.2f s (TorBox's last segment is padded): using the file's\n", d, f);
        fflush(stdout);
      }
      return f;
    }
    return d;
  }
}
double video_pos_amostra(Uint64 *t) {
  if (t) *t = nv_ticks64();
  // A AMOSTRA nativa: so posicao lida do firmware DEPOIS da abertura corrente.
  // Nao sao leitura real: o alvo que o host publica em posMs no ack do
  // SetPlayPositionAsync, a posMantida da reabertura do convertido, a
  // posConhecida e a base do fluxo — e o alvo do posReconLeg da reconexao.
  if (cv.reabrindo) return 0.0;
  if (cv.ativo && cv.prog && !cv.deslocOk) return 0.0;
#ifdef NV_TPK
  if (posReconLeg >= 0.0) return 0.0;
#endif
  if (hPosLida) {
    // Alvo em voo: nenhuma amostra entre o pedido do seek e a resposta da TV
    // (EV_BUSCOU/EV_BUSCA_FALHOU em nv_tpk_video_evento) conta — um marcador
    // positivo nessa janela pode ser a leitura de ANTES do seek. Defesa em
    // profundidade: o host atual ja segura o marcador ate a leitura pos-ack.
    if (atomic_load(&buscaAlvoMs) >= 0) return 0.0;
    int ms = pronto ? hPosLida() : -1;
    if (ms < 0) return 0.0;
    return ms / 1000.0 + (cv.ativo && cv.prog ? cv.desloc : 0);
  }
  // Host antigo sem o marcador de leitura: o comportamento de antes.
  if (cv.ativo && cv.prog && !cv.deslocOk && cv.seekPend) return 0.0;
  return video_pos();
}
// Capitulos do MKV lidos por um fio lateral (capmkv.c, 203-capitulos).
double video_creditos(void) { return capmkv_creditos(video_duracao()); }
double video_creditos_nomeado(void) { return capmkv_creditos_nomeado(); }
double video_creditos_ultimo(double dur) { return capmkv_creditos_ultimo(dur); }
double video_buffer_fim(void) { return 0; }
// SAMSUNG (.tpk): o host so repassa a PORCENTAGEM do buffering (evento 7);
// nada de bytes, segundos, conexoes ou quadros. O host e o do link pedido.
void video_estatisticas(VideoStats *s) {
  video_stats_vazio(s);
  if (urlAtual[0]) s->bufferPct = bufPct;
  vazao_host_publico(urlAtual, s->host, sizeof s->host);
}
unsigned video_bufferando_ms(void) {
  unsigned ms;
  // Esperando para reconectar: o watchdog (app.c) nao troca de fonte.
  if (nv_recon_ativa(&recon)) return 0;
  ms = bufferando ? SDL_GetTicks() - bufferDesde : 0;
  // Reabrindo o convertido (seek no TS, troca): o anel de buffer aparece
  // (>= 600 ms), mas nunca os 30 s com que o app.c troca de fonte; o teto de
  // 60 s do reabrindo (reabrindoVigiar) devolve o estado real ao app.
  if (cv.reabrindo && ms > 25000u) ms = 25000u;
  return ms;
}
void video_definir_dv(int dv) { (void)dv; }
void video_definir_cabecalhos(const char *c) { snprintf(cabecalhos, sizeof cabecalhos, "%s", c ? c : ""); }
const char *video_cabecalhos(void) { return cabecalhos; }
void video_definir_mp4(int m) { fonteMp4 = m != 0; }
// Trailerio on the .tpk: MP4 only. The Samsung media server hangs on HLS
// masters with separate audio ("[DEADLOCK] ... 90 second", trailerapple.c,
// varianteMidia), and a Trailerio playlist may be one. 0 for HLS makes
// trailer.c try the next source.
int video_tocar_trailerio(const char *url, int hls) {
  if (hls) {
    printf("[trailer] tpk: Trailerio HLS skipped, next source (%.80s)\n", url ? url : "");
    fflush(stdout);
    return 0;
  }
  video_definir_cabecalhos(NULL);
  video_definir_dv(0);
  video_definir_mp4(1);
  return video_tocar(url);
}
int  video_tocando(void) { return tocando; }
int  video_pronto(void) { return pronto || cv.reabrindo; }
int  video_ativo(void) { return ativo; }
int  video_falhou(void) { return falhou; }
int  video_audio_nao_suportado(void) { return cv.ativo ? 0 : audioNaoSup; }
// video.c (video_fonte_tocou): recarregar uma fonte que ja tocou nao e fonte
// que nao abre. So convertendo, para o "Desligado" seguir como o master.
int video_tpk_fonte_tocou(void) { return cv.ativo && cv.fonteTocou; }
// player.c: o cartao de erro de fonte para o convertido (senao ele segue
// tocando atras do cartao e da tela inicial).
int video_tpk_convertendo(void) { return cv.ativo || cv.sondando; }
// player.c: o player novo do convertido ainda nao mostrou quadro numa fonte que
// ja tocava (seek no TS, reconexao, troca): a tela cobre o preto com uma capa.
// Ate o player estar no alvo, nao so no primeiro quadro: no HLS o player novo
// toca um instante do seg0 (o comeco do filme) antes de o seek pousar.
int video_tpk_capa(void) { return cv.reabrindo && !terminou; }
// video.c (video_dts_estado): o selo/aviso do DTS enquanto este arquivo converte.
// TrueHD nao tem selo de DTS: 0.
int video_tpk_dts_estado(void) {
  const VideoFaixa *f = audioAtual >= 0 && audioAtual < nAudio ? &faixaAudio[audioAtual] : NULL;
  if (!cv.ativo) return 0;
  // Sem cabecalho MKV (MP4): a lista e a do player (so a AC3); o conversor sabe.
  if (!cv.track) return strncmp(dts_tpk_caminho(), "DTS", 3) ? 0 : cv.tocou ? VIDEO_DTS_CONVERTIDO : VIDEO_DTS_PREPARANDO;
  if (!f || !video_faixa_dts(f)) return 0;
  return cv.tocou ? VIDEO_DTS_CONVERTIDO : VIDEO_DTS_PREPARANDO;
}
int  video_seek_desistiu(void) { return 0; }
int  video_terminou(void) { return terminou; }
int  video_conflito_recurso(void) { return conflito; }

// OUTRO APP COM O VIDEO DA TV (#178, rawldon AU7000 e mais 2 TVs nos registros
// 10257-10419). O host avisa a interrupcao so como EV_PAUSADO; aqui isso so
// zerava `tocando`, `pronto` seguia 1 e o trailer continuava "tocando" com o
// furo aberto — e o que aparecia no furo era o video do YouTube, dono do plano.
// A razao so chega pela linha de log do host (Video.cs: "interrompido: " +
// Reason); o clipe mudo do arranque loga "prime interrompido ..." e fica de
// fora de proposito. Conflito = a fonte falhou: o trailer fecha e volta a
// arte, o player do filme cai no caminho de erro de sempre.
// So conta com o Nuvio NA FRENTE. Nos logs da 1.6.0 metade dos ResourceConflict
// vem logo depois de "[janela] principal visivel=False": a pessoa saiu do app
// no meio do filme e a TV tomou o video, o que e so uma pausa. E o player
// PRINCIPAL nunca e marcado como falho aqui — isso faria o automatico trocar de
// fonte ao voltar; quem le `conflito` e so o trailer.
static volatile int janelaVisivel = 1;
void video_tpk_log_host(const char *linha) {
  if (!linha) return;
  // "erro ConnectionFailed" vem logo antes do evento 5 (Video.cs). A mesma
  // chamada do host ja entrega o erro por ErroGeracao com o codigo numerico:
  // o evento do anel sai so por la, para a falha nao entrar duas vezes.
  if (!strncmp(linha, "erro ", 5) && nv_recon_rede_tpk(0, linha)) {
    reconLinhaRede = 1;
  }
  // O player acusa o codec sem lista vazia: mesmo aviso, com a linha de prova.
  // Video.cs loga o nome do enum PlayerError do Tizen.Multimedia, que e
  // "AudioCodecNotSupported" (log do S95C, 16/10); o outro e o nome do CAPI.
  if (!strncmp(linha, "erro NotSupportedAudioCodec", 27) || !strncmp(linha, "erro AudioCodecNotSupported", 27)) {
    printf("[audio] TV recusou o audio da fonte: player acusou NotSupportedAudioCodec (faixas da TV=%d)\n", nAudio);
    fflush(stdout);
    // Com a conversao possivel, o fio do app decide (convBombear); sem ela, o
    // aviso de sempre.
    if (!cv.ativo && convPossivel()) naoSupPend = 1;
    else if (!cv.ativo) audioNaoSup = 1;
  }
  // Video.cs: DisplayRoi recusado -> o plano foi para o encaixe (lx..lh).
  if (!strncmp(linha, "[aspecto] ", 10) && strstr(linha, " DisplayRoi") && emTrailer && emCartao) {
    cartaoSemCover = 1;
    if (temRoi) { planoX=ultLegX; planoY=ultLegY; planoW=ultLegW; planoH=ultLegH; }
    return;
  }
  if (strstr(linha, "[janela] principal visivel=")) {
    janelaVisivel = strstr(linha, "visivel=True") != NULL;
    return;
  }
  if (!strstr(linha, "interrompido: ResourceConflict") || !janelaVisivel) return;
  if (atomic_load(&foraDaTela)) {
    printf("[fundo] ResourceConflict while leaving the app (Samsung's Home took the video): not another app\n");
    fflush(stdout);
    return;
  }
  tocando = 0;
  if (!conflito) { printf("[video] tpk: outro app tomou o video da TV; trailers automaticos desligados nesta sessao\n"); fflush(stdout); farolprod_erro(FP_TIZEN_TPK, linha, 0, 0); }
  conflito = 1;
}
int  video_n_audio(void) { return nAudio; }
int  video_n_legenda(void) { return nLeg; }
const VideoFaixa *video_audio(int i) { return (i >= 0 && i < nAudio) ? &faixaAudio[i] : 0; }
const VideoFaixa *video_legenda(int i) { return (i >= 0 && i < nLeg) ? &faixaLeg[i] : 0; }
int  video_legenda_ordinal_mkv(int i) { return (i >= 0 && i < nLeg) ? faixaLeg[i].ordinalMkv : -1; }
// #269: a sonda de verdade (antes era sempre 2, "nao e MKV", e nenhuma faixa
// ia ao overlay). 0 enquanto procura, ou com o cabecalho lido e ainda nao
// aplicado as faixas (sondaMkv, no proximo bombear); 2 quando nao e MKV.
int  video_mkv_sondado(void) {
  if (!urlAtual[0] || (!mkvPrecisaCabecalho() && fonteMp4) || mkvNaoMkv) return 2;
  if (mkvEstado == 1 || mkvEstado == 2) return 0;
  if (faixasNovas && mkvN > 0 && (nAudio || nLeg || faixasmkv_tem_imagem(mkvFx, mkvN))) return 0;
  return 1;
}
// Barato: a folha chama a cada quadro enquanto espera. O Range sai no proximo
// bombear, sem esperar os 5 s de video (precisa do prepare feito).
void video_sondar_mkv_agora(void) { if (mkvEstado == 1) mkvSondarJa = 1; }
int  video_audio_atual(void) { return audioAtual; }
int  video_legenda_atual(void) { return legAtual; }
void video_escolher_audio(int i) {
  if (i < 0 || i >= nAudio) return;
  // Original audio with burn-in: only Nuvio's generator changes, TorBox is not
  // asked again. The player switches renditions itself when it lists them
  // all; otherwise the stream reopens at the same position (logged why).
  if (tb.ativo && tb.tba && !tb.pend && !(dv.ativo && dv.tb)) {
    int ord, r;
    if (i == audioAtual) return;
    audioAtual = i; ord = tbIdxAudio(); r = tba_rendicao_de(ord);
    if (r < 0) {
      printf("[tbaudio] audio %d (%s) is not offered by Nuvio's stream\n", ord, faixaAudio[i].rotulo);
      fflush(stdout);
      return;
    }
    tba_definir_audio(ord);
    if (hEscolher && audioComecou && tb.hostA == tba_n_rendicoes()) {
      printf("[tbaudio] audio %d (%s): the player switches to rendition %d itself\n", ord, faixaAudio[i].rotulo, r);
      fflush(stdout);
      hEscolher(0, r);
      return;
    }
    // Why it reopens (owner 14/11: log it). Expected after a mode change:
    // the player lists only what it opened with until the stream is new.
    printf("[tbaudio] audio %d (%s): reopening at %.1f s; why: %s (player lists %d audio, Nuvio offers %d renditions, "
           "audio started %s, in-place switch %s, mode %s)\n", ord, faixaAudio[i].rotulo, video_pos(),
           !hEscolher ? "this host cannot pick a track in place" :
           !audioComecou ? "the audio has not started yet" :
           tb.hostA < 0 ? "the player has not listed its tracks yet" :
           "the player's list does not match the renditions",
           tb.hostA, tba_n_rendicoes(), audioComecou ? "yes" : "no", hEscolher ? "available" : "unavailable",
           TBA_NOME[tba_modo() >= 0 && tba_modo() < TBA_MODOS ? tba_modo() : 0]);
    fflush(stdout);
    tbReabrir(video_pos());
    return;
  }
  // TorBox burn-in: another audio = another burned stream from TorBox (not
  // while another source's audio plays on it: its renditions, below).
  if ((tb.ativo || tb.pend) && !(dv.ativo && dv.tb)) {
    int aud;
    if (i == audioAtual) return;
    audioAtual = i; aud = tbIdxAudio();
    if (aud == tb.audio) return;
    tb.audio = aud; tb.pend = 1; tb.pediuEm = SDL_GetTicks();
    printf("[tbburn] audio %d (%s) chosen: asking TorBox for subtitle %d with audio %d\n", i, faixaAudio[i].rotulo, tb.sub, aud);
    fflush(stdout);
    tbburn_pedir(urlAtual, tb.sub, aud);
    return;
  }
  // Audio from another source: a rendition of the donor server's master. The
  // server's track first (the segments it makes next); the TV switches in
  // place when its list is the master's, else the stream reopens where it is.
  if (dv.ativo && faixaAudio[i].stream_id < 0 && faixaAudio[i].numero == i) {
    if (i == audioAtual) return;
    doa_definir_audio(dv.chave[i]);
    if (i < dv.nR && dv.r[i].fonte == 1) {
      // The donor's track picked by hand: this title's, and the series'.
      AudioExtFaixa f;
      memset(&f, 0, sizeof f);
      f.stream = dv.r[i].si; f.canais = dv.r[i].canais;
      snprintf(f.codec, sizeof f.codec, "%s", dv.r[i].codecFonte);
      snprintf(f.idioma, sizeof f.idioma, "%s", dv.r[i].lingua);
      snprintf(f.titulo, sizeof f.titulo, "%.63s", dv.r[i].nome);
      audioext_definir_faixa(f.stream);
      audioext_lembrar_faixa_serie(&f);
    }
    // From an MPEG-TS rendition to an fMP4 one (FLAC, Opus) or back: burn-in
    // never switched between them in place (it starts on FLAC), and a donor's
    // FLAC picked while AAC played had no sound (owner 17/11). Reopened at the
    // same place instead, like a list that is not the master's.
    { int mp4Novo = i < dv.nR && (!strcmp(dv.r[i].codec, "flac") || !strcmp(dv.r[i].codec, "opus"));
      int mp4Era = audioAtual >= 0 && audioAtual < dv.nR && (!strcmp(dv.r[audioAtual].codec, "flac") || !strcmp(dv.r[audioAtual].codec, "opus"));
      int troca = mp4Novo != mp4Era;
      printf("[doador] audio: %s (key %d, %s)%s\n", faixaAudio[i].rotulo, dv.chave[i], i < dv.nR ? dv.r[i].codec : "?",
             troca ? ": MPEG-TS <-> fMP4, reopening where it is" :
             dv.nTv == nAudio ? ": the TV switches in place" : ": the TV's list is not the master's, reopening");
      fflush(stdout);
      if (troca && pronto && dv.nTv == nAudio) {
        double p = video_pos();
        audioAtual = i;
        if (dv.tb) { tbReabrir(p); return; }   // the burned picture: the same master, reopened where it is
        cv.buscarMs = p > 1.0 ? (int)(p * 1000.0) : -1;
        convReabrir(p, "audio from another source: MPEG-TS <-> fMP4 track change");
        abrirSessao();
        return;
      } }
    if (dv.nTv != nAudio && pronto) {
      double p = video_pos();
      audioAtual = i;
      if (dv.tb) { tbReabrir(p); return; }
      cv.buscarMs = p > 1.0 ? (int)(p * 1000.0) : -1;
      convReabrir(p, "audio from another source: track change");
      abrirSessao();
      return;
    }
  }
  // Faixa DTS/TrueHD do arquivo (a TV nao a lista): converte essa.
  if (faixaAudio[i].numero < 0 && faixaAudio[i].stream_id > 0) {
    const MkvFaixa *m = mkvTrack(faixaAudio[i].stream_id);
    if (m && faixaRecusada(m)) {
      if (cv.ativo && cv.track == faixaAudio[i].stream_id) { audioAtual = i; return; }
      if (convPossivel()) { audioAtual = i; convIniciar(faixaAudio[i].stream_id, video_pos(), "faixa escolhida no menu"); }
      return;
    }
    // Convertendo, uma faixa que a TV toca: volta ao original e escolhe ela.
    if (cv.ativo) {
      snprintf(cv.rotuloVolta, sizeof cv.rotuloVolta, "%s", faixaAudio[i].rotulo);
      audioAtual = i;
      convVoltar();
    }
    return;
  }
  audioAtual = i;
  // Deferred until the first tick: a write before Start is accepted and ignored.
  // The tick, not the frame - audio was measured working that way.
  if (!audioComecou) { audioPend = i; return; }
  if (hEscolher) hEscolher(0, faixaAudio[i].numero);
}
// THE FILE'S OWN AUDIO TRACKS for the language page (owner 18/11): whatever
// plays, from the MKV header (DTS/TrueHD included: they convert), else the
// player's list (or, while a donor plays, the list from before it).
int video_audio_arquivo(VideoFaixa *out, int max) {
  static VideoFaixa a[MAX_FAIXAS], l[MAX_FAIXAS];
  int na = 0, nl = 0, i;
  if (!out || max <= 0) return 0;
  if (mkvN > 0) listaDoArquivo(a, &na, l, &nl);
  else if (!dv.ativo) { na = nAudio; memcpy(a, faixaAudio, sizeof a); }
  else { na = arqSnapN; memcpy(a, arqSnap, sizeof a); }
  for (i = 0; i < na && i < max; i++) out[i] = a[i];
  return i;
}
// Which of them plays: -1 while another source's audio plays.
int video_audio_arquivo_atual(void) {
  static VideoFaixa a[MAX_FAIXAS];
  int n, i, id;
  if (dv.ativo || audioAtual < 0 || audioAtual >= nAudio) return -1;
  if (mkvN <= 0) return audioAtual;
  n = video_audio_arquivo(a, MAX_FAIXAS);
  id = cv.ativo ? cv.track : faixaAudio[audioAtual].stream_id;
  for (i = 0; i < n; i++) if (id > 0 && a[i].stream_id == id) return i;
  for (i = 0; i < n; i++) if (!strcmp(a[i].rotulo, faixaAudio[audioAtual].rotulo)) return i;
  return -1;
}
// Picks track `i` of video_audio_arquivo. While another source's audio plays
// its session closes (its connection goes back to the debrid) and the file's
// own audio comes back where the picture is: a DTS/TrueHD track converts
// again, any other plays through the TV player.
void video_escolher_audio_arquivo(int i) {
  static VideoFaixa a[MAX_FAIXAS];
  int n = video_audio_arquivo(a, MAX_FAIXAS), k;
  double p;
  const MkvFaixa *m;
  if (i < 0 || i >= n) return;
  if (!dv.ativo) {
    for (k = 0; k < nAudio; k++)
      if ((a[i].stream_id > 0 && faixaAudio[k].stream_id == a[i].stream_id) || !strcmp(faixaAudio[k].rotulo, a[i].rotulo)) {
        video_escolher_audio(k);
        return;
      }
    m = a[i].stream_id > 0 ? mkvTrack(a[i].stream_id) : NULL;
    if (m && faixaRecusada(m) && convPossivel()) convIniciar(a[i].stream_id, video_pos(), "faixa escolhida no menu");
    return;
  }
  // On TorBox's burned picture: the burned stream with this file's audio
  // (Passthrough serves the track picked; TorBox's audio mode keeps TorBox's).
  if (dv.tb) {
    char mt[sizeof tb.urlTb];
    p = video_pos();
    printf("[doador] back to this file's own audio at %.1f s on the burned picture: %s (picked on the language page)\n", p, a[i].rotulo);
    fflush(stdout);
    audioext_limpar();
    extPedidoVisto = audioext_pedido_geracao(); extReabrirPend = 0;
    tbDoaFechar(0);
    if (mkvN > 0) montarListaQueimada();
    for (k = 0; k < nAudio; k++)
      if ((a[i].stream_id > 0 && faixaAudio[k].stream_id == a[i].stream_id) || !strcmp(faixaAudio[k].rotulo, a[i].rotulo)) { audioAtual = k; break; }
    if (!tb.ativo || !tb.urlTb[0]) return;
    snprintf(mt, sizeof mt, "%s", tb.urlTb);
    tbUrlPlayer(mt);
    tbReabrir(p);
    return;
  }
  p = cv.jaTocou ? video_pos() : cv.seekPend ? cv.seekAlvo : cv.inicio;
  printf("[doador] back to this file's own audio at %.1f s: %s (picked on the language page; the other source's session closes)\n",
         p, a[i].rotulo);
  fflush(stdout);
  audioext_limpar();
  extPedidoVisto = audioext_pedido_geracao(); extReabrirPend = 0;
  convFechar();
  cv.ativo = 0; cv.prog = 0; cv.deslocOk = 1;
  m = a[i].stream_id > 0 ? mkvTrack(a[i].stream_id) : NULL;
  if (m && faixaRecusada(m) && !parado && convIniciar(a[i].stream_id, p, "back to the file's own audio (picked in the menu)")) return;
  snprintf(cv.rotuloVolta, sizeof cv.rotuloVolta, "%s", a[i].rotulo);
  cv.voltar = 1;
  cv.buscarMs = p > 1.0 ? (int)(p * 1000.0) : -1;
  convReabrir(p, i18n("volta ao audio da TV"));
  abrirSessao();
}
void video_escolher_legenda(int i) {
  if (i >= nLeg) return;
  // TorBox's burned stream has no subtitle tracks: nothing goes to the player.
  if (tb.ativo) { legAtual = -1; legPend = -1; legendaLimpar(1); legendaMarcarEnvio(-1); return; }
  // Convertendo, as legendas sao as do arquivo: texto vai ao overlay do app
  // (faixas.c/mkvass, lendo a fonte original); o fluxo convertido nao tem
  // legenda nenhuma, entao nada vai ao player.
  if (i >= 0 && cv.ativo) {
    legAtual = i; legPend = -1; legendaLimpar(1);
    printf("[dts-tpk] legenda %d (%s, %s) sem faixa no fluxo convertido: so o overlay do app desenha texto\n",
           i, faixaLeg[i].rotulo, faixaLeg[i].codec[0] ? faixaLeg[i].codec : "?");
    fflush(stdout);
    return;
  }
  // Escondida da TV (mkvfix.h): so o overlay do app desenha; nada vai ao player.
  if (i >= 0 && legOcultas()) {
    legAtual = i; legPend = -1; legendaLimpar(1); legendaMarcarEnvio(-1);
    return;
  }
  legAtual = i;
  // Every new choice supersedes an older deferred one, including immediate
  // choices made after the settle window but before the next pump.
  legPend = -1; legReescrever = -1; seekNearWrite = 0;
  legendaLimpar(1);
  // Faixa so do app (PGS, numero -1): nada a escrever no player.
  if (i >= 0 && faixaLeg[i].numero < 0) { legendaMarcarEnvio(-1); return; }
  if (i < 0) legendaMarcarEnvio(-1);
  if (i >= 0 && hEscolher) {
    if (!comecou || SDL_GetTicks() - comecouEm < LEG_ACOMODAR_MS ||
        atomic_load(&buscaAlvoMs) >= 0) { legPend = i; return; }
    legendaEnviar(i);
  }
}

int  video_legenda_nativa(char *d, int t) {
  if (!d || t < 2) return 0;
  d[0] = 0;
  if (!ativo || legAtual < 0 || !travaLeg) return 0;
  SDL_LockMutex(travaLeg);
  if (!legCuesBloqueados && legTexto[0] && (Sint32)(legAte - SDL_GetTicks()) > 0) snprintf(d, (size_t)t, "%s", legTexto);
  SDL_UnlockMutex(travaLeg);
  return d[0] != 0;
}
void video_legenda_externa(const char *u) { (void)u; }
// O atraso do estilo vale para a embutida (o player desloca o evento).
void video_legenda_estilo(const VideoLegendaEstilo *e) { if (e && hEscolher) hEscolher(2, e->atrasoMs); }
int  video_tem_atmos(void) { return 0; }
int  video_tem_dolby_vision(void) { return 0; }
const char *video_hdr(void) { return "desconhecido"; }
// Numeric host error is useful evidence even when no textual cause is exposed.
// Formatting happens on the app thread; the callback only publishes atomics.
const char *video_erro_texto(void) {
  static char texto[64];
  if (!atomic_load(&temErroDetalhe)) return "";
  snprintf(texto, sizeof texto, "Samsung player error 0x%08x",
           atomic_load(&erroDetalhe));
  return texto;
}
int video_decoder_anunciou(void) { return 1; }
// Escala do alvo de desenho (GPU adaptativa, LG): o host .tpk nao usa.
void video_escala_definir(int sw, int sh) { (void)sw; (void)sh; }
int  video_largura(void) { return largura; }
int  video_altura(void) { return altura; }
int  video_pode_forcar_sdr(void) { return 0; }
int  video_velocidade_suportada(void) { return !velRecusada && hEscolher != NULL; }
void video_velocidade(int c) {
  if (c <= 0 || c > 400) c = 100;
  if (!velRecusada) velPedida = c;
}
int  video_velocidade_atual(void) { return velRecusada ? 100 : velPedida; }
void video_velocidade_recusada(void) {
  velRecusada = 1; velPedida = 100;
  if (ativo && pronto && hEscolher && velEnviada != 100) hEscolher(3, 100);
  velEnviada = 100;
}
int  video_velocidade_bloqueada(void) { return 0; }
void video_forcar_sdr(void) {}
void video_encerrar(void) { video_parar(); }

// ---- Audio menu: original audio with burn-in (owners 13-14/11) -------------------
// One row under the audio tracks (faixas.c), shown whenever the Burn in row
// would be (TorBox Pro, the file on TorBox with an ASS track) and this build
// has the converter: "Original audio: Passthrough | TorBox audio". FLAC always
// goes as is (owner 14/11; the conversion stays in tbaudio with no row).
// Left/Right only changes the value shown; OK applies it (saves Settings and,
// while burned, reopens at the same position). Owner 14/11: never on its own.
static int tbaPend = -1;   // value shown, -1 = the current one
int video_tpk_tba_linhas(void) {
  if (!ativo || emTrailer || !tba_disponivel() || !(tb.ativo || tb.pend || tbburn_linha_visivel())) return 0;
  // Audio from another source in use (owner 26/11/2026): its server carries
  // the sound, so the Original audio row goes away.
  if (dv.ativo || tbDoaQuer()) return 0;
  return 1;
}
// The audio sheet's other-source pages stay during burn-in when this build
// has both servers (owner 26/11/2026).
int video_tpk_doador_na_queima(void) { return doa_disponivel() && tba_disponivel(); }
void video_tpk_tba_rotulo(int k, char *nome, unsigned long nn, char *sub, unsigned long ns) {
  int atual = ajustes_tb_audio_modo(), v = tbaPend >= 0 ? tbaPend : atual;
  const char *val = i18n(TBA_ROTULO[v]);
  (void)k;
  snprintf(nome, nn, "%s", i18n("Áudio original"));
  if (tbaPend >= 0 && tbaPend != atual) snprintf(sub, ns, "%s  ·  %s", val, i18n("OK para aplicar"));
  else snprintf(sub, ns, "%s", val);
}
void video_tpk_tba_passo(int k, int dir) {
  int v = tbaPend >= 0 ? tbaPend : ajustes_tb_audio_modo();
  (void)k;
  tbaPend = ((v + (dir > 0 ? 1 : -1)) % TBA_MODOS + TBA_MODOS) % TBA_MODOS;
}
void video_tpk_tba_soltar(void) { tbaPend = -1; }
void video_tpk_tba_ok(int k) {
  int v = tbaPend;
  (void)k;
  tbaPend = -1;
  if (v < 0 || v == ajustes_tb_audio_modo()) return;   // nothing changed: OK just closes
  ajustes_definir_tb_audio_modo(v);
  printf("[tbaudio] Audio menu: original audio %s (OK; saved in Settings)\n", TBA_NOME[v]);
  fflush(stdout);
  if (tb.ativo && tb.urlTb[0]) {
    double pos = video_pos();
    char m[sizeof tb.urlTb];
    snprintf(m, sizeof m, "%s", tb.urlTb);
    tbUrlPlayer(m);
    printf("[tbaudio] reopening at %.1f s: %s\n", pos, TBA_NOME[v]);
    fflush(stdout);
    tbReabrir(pos);
  }
}
#endif   // NV_TPK
