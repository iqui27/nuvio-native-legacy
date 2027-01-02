#include "mediaurl.h"
#include "mkvass.h"

#include "rede.h"
#include "legenda.h"
#include "assrender.h"
#include "assperf.h"
#include "dados.h"
#include "imgsub.h"
#include "pgs.h"
#include "video.h"
#include "pgs_mkv_restore.h"
#include "fontefamilias.h"
#include "asssinais.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <math.h>
#include <limits.h>
#include <zlib.h>

// --- parametros --------------------------------------------------------------

// Quanto A FRENTE do playhead colher. 90 s e o alto da faixa que o spike
// sugeriu (60-90): cobre um seek curto para a frente sem esperar, e ainda
// mantem a fila de pedidos pequena.
#ifndef MKVASS_JANELA_SEG
#define MKVASS_JANELA_SEG 90.0
#endif
// Blocos que COMECARAM ate isto atras do playhead ainda entram: uma fala longa
// ou um letreiro de 8 s que comecou antes do seek precisa aparecer.
#define MKVASS_ATRAS_SEG 8.0
#define MKVASS_LATERAL_SEG 12.0
// Teto de Ranges por segundo de relogio. O fio de rede compete com o pipeline
// pela MESMA conexao/servidor (ver a nota de 320 KB em mkv.c); 8 pedidos
// pequenos por segundo e uma fracao do que um segmento de video custa.
#ifndef MKVASS_RANGES_POR_SEG
#define MKVASS_RANGES_POR_SEG 3
#endif
// Dois blocos do MESMO Cluster a menos de isto um do outro saem num Range so:
// baixar 64 KB de video no meio custa menos que um round-trip a mais na TV.
#define MKVASS_JUNTAR      (256L * 1024)
// Primeira leitura do arquivo: SeekHead, Info e Tracks moram nos primeiros KB
// em tudo que ffmpeg e mkvmerge produzem. Se o SeekHead apontar para fora, o
// elemento e buscado onde ele diz.
#define MKVASS_CAB         (16L * 1024)
// Na PRE-BUSCA (antes do video, sem disputa de conexao) a primeira leitura e
// maior: 64 KB costumam trazer Tracks, Chapters e as fontes pequenas, e o
// mesmo trecho serve a sonda de video.c (mkvass_cabecalho) sem outro pedido
// pela rede com o video tocando.
#define MKVASS_CAB_PRE     (64L * 1024)
// Quanto de MIDIA a pre-busca colhe antes de liberar o video: os primeiros
// 2,5 min a partir de onde o player vai comecar. O resto vem em segundo plano,
// como sempre.
#ifndef MKVASS_PREBUSCA_SEG
#define MKVASS_PREBUSCA_SEG 150.0
#endif
// Janela por bloco: cabecalho do BlockGroup + a linha. Uma fala de fansub tem
// 60-200 bytes; 512 sobra e evita o segundo Range para completar.
#define MKVASS_BLOCO       512L
// Teto do elemento Cues. Um filme de 3 h com cue por bloco de legenda e por
// quadro-chave de video fica em algumas centenas de KB — mas um remux com 137
// legendas indexadas (dono, 17/11: Fight Club 4K, 145 faixas) tem Cues de
// 9,35 MB, e com o teto antigo de 4 MB a faixa ia para a varredura do arquivo
// (Clusters de video baixados de novo, ao lado do video). O Cues agora chega
// em PEDACOS de MKVASS_CUES_PEDACO, cada um lido e solto antes do proximo: a
// memoria nao passa do que era o teto inteiro. MKVASS_CUES_MAX e teto de rede.
#define MKVASS_CUES_MAX    (16L * 1024 * 1024)
#define MKVASS_CUES_PEDACO (4L * 1024 * 1024)
#define MKVASS_CUES_1      (256L * 1024)
// Legendas de um arquivo (ordinal). Era 64 fixo: a sueca de texto do remux de
// 145 faixas (17/11) tinha ordinal 85. O mesmo teto de MKV_MAX_FAIXAS.
#define MKVASS_MAX_LEGENDAS 192
// Teto do INDICE (pontos) e do CORPO (texto colhido). Sao coisas diferentes, e
// trata-las como uma so foi o #384: o indice parava em 8000 pontos ("o mesmo
// teto de legenda.c, mais que isto o overlay nao aceita") e, num anime com
// karaoke e letreiro quadro a quadro, os 8000 acabavam junto com a abertura —
// dali ate o fim do episodio nao havia fala, e a colheita ainda fechava
// "completo: 8000/8000". Um ponto custa ~40 bytes: o indice cobre a faixa
// INTEIRA (o Cues tem teto proprio, MKVASS_CUES_MAX, que nem chega a tantos
// pontos). O que tem de caber na memoria da TV e o corpo, e esse fica na
// JANELA do playhead quando passa de MKVASS_CORPO_ALTO (ver despejar).
#ifndef MKVASS_MAX_PONTOS
#define MKVASS_MAX_PONTOS  200000
#endif
/* The whole Tracks element, read once (owner 23/11/2026, log 9: Fate/strange
 * Fake PMR remuxes have 4.4 and 17.1 MB Tracks; 16 MB, the body cap, missed
 * the second and the episode never started). */
#ifndef MKVASS_TRACKS_MAX
#define MKVASS_TRACKS_MAX  (32L * 1024 * 1024)
#endif
#ifndef MKVASS_CORPO_MAX
#define MKVASS_CORPO_MAX   (16L * 1024 * 1024)
#endif
// A faixa INTEIRA so e colhida em segundo plano ate este tanto de pontos — o
// teto antigo do indice, ou seja, exatamente o que a 2.0.2 ja colhia. Acima
// disso a faixa e colhida SO na janela do playhead, desde o primeiro bloco:
// o #384 nao pode virar o #308/#385 (o leitor lateral pedindo Range demais ao
// CDN do debrid, que freia e derruba o VIDEO). Uma faixa de 20 mil blocos em
// segundo plano seriam milhares de Ranges que ninguem pediu para ver.
#ifndef MKVASS_PONTOS_INTEIRA
#define MKVASS_PONTOS_INTEIRA 8000
#endif
// Acima disto o corpo deixa de ser "a faixa inteira" e passa a ser a janela.
// A folga ate MKVASS_CORPO_MAX e para o grupo que estiver chegando.
#ifndef MKVASS_CORPO_ALTO
#define MKVASS_CORPO_ALTO  (MKVASS_CORPO_MAX / 4 * 3)
#endif
// O que o despejo tenta manter em volta do playhead; encolhe (ate
// MKVASS_ATRAS_SEG atras e MKVASS_URGENTE_SEG a frente) enquanto o que fica
// passar de metade de MKVASS_CORPO_ALTO.
#define MKVASS_MANTER_ATRAS_SEG  30.0
#define MKVASS_MANTER_FRENTE_SEG (2.0 * MKVASS_JANELA_SEG)
// Dois pontos a menos disto um do outro nao sao separados pelo corte do
// despejo: a linha do corpo guarda o inicio em centesimos, e o corte so e
// exato (nenhuma linha fica do lado errado do seu ponto) com folga entre eles.
#define MKVASS_DESPEJO_FOLGA_SEG 0.025
// Falhas de Range seguidas antes de desistir (NOGO_REDE). Entre uma e outra
// o fio RECUA (0,5, 1, 2, 4 s): antes eram 500 ms fixos, e cinco pedidos em
// 2,5 s contra um CDN que acabou de recusar uma conexao so repetiam a recusa.
// NOGO_REDE nao e o fim: faixas.c tenta de novo com recuo, sem limite, enquanto
// a faixa estiver escolhida (ver mkvass_recuo_ms).
#define MKVASS_FALHAS_MAX  5
// Pausa apos o CDN pedir calma (#308) e recuo entre falhas: so os testes
// encurtam (-D); na TV valem 10 s (dobra ate 60 s) e 0,5 s (ate 8 s).
#ifndef MKVASS_PAUSA_CDN_INI_MS
#define MKVASS_PAUSA_CDN_INI_MS 10000L
#endif
#ifndef MKVASS_PAUSA_CDN_MAX_MS
#define MKVASS_PAUSA_CDN_MAX_MS 60000L
#endif
#ifndef MKVASS_RECUO_INI_MS
#define MKVASS_RECUO_INI_MS 500L
#endif
#ifndef MKVASS_RECUO_MAX_MS
#define MKVASS_RECUO_MAX_MS 8000L
#endif
static long pausasCdn;   // quantas pausas de CDN o modulo ja fez (testes)
// #385: os fios do mkvass sao leitura LATERAL ao video (rede_lateral). Fraca:
// os testes que trocam rede.c por um transporte local nao precisam defini-la.
/* Network use of the subtitle reader (owner 24/11/2026, burn-in sound after
 * seeks): bytes received and Range requests in flight, for the burn-in 10 s
 * line (video_tpk.c). Diagnostic only. */
static atomic_llong mkvRedeBytes;
static atomic_int mkvRedeVoo, mkvRedePedidos;
void mkvass_rede_uso(long long *bytes, int *emVoo, int *pedidos) {
  if (bytes) *bytes = atomic_load(&mkvRedeBytes);
  if (emVoo) *emVoo = atomic_load(&mkvRedeVoo);
  if (pedidos) *pedidos = atomic_load(&mkvRedePedidos);
}
__attribute__((weak)) void rede_lateral(int sim) { (void)sim; }
// Conexao que nem abriu (curl 6, 7, 35): o no do CDN recusou, sumiu ou
// derrubou o aperto de mao. Mesma familia do "CDN pediu calma" do #308.
static int conexaoRecusada(int e) { return e == 6 || e == 7 || e == 35; }
// Janela menor da varredura, depois de estouros de prazo: cada estouro corta a
// janela pela metade ate aqui. 64 KB ainda cobre o cabecalho de um Cluster e
// dezenas de blocos de legenda.
#define MKVASS_VARRE_CH_MIN (64L * 1024)
// Duracao quando o bloco nao traz BlockDuration (SimpleBlock). Raro em
// legenda — ffmpeg e mkvmerge escrevem BlockGroup — mas um valor e melhor que
// um evento de zero segundos que nunca aparece.
#define MKVASS_DUR_PADRAO  3.0
// After a jump the window starts MKVASS_ATRAS_SEG behind the playhead, but
// what is on screen NOW comes first: points from this far behind the playhead
// onward are fetched before the older ones (owner 16/11, Love Is War: the
// reader read 8 s of the past first and lines came up to 2.3 s late on
// TorBox's CDN, 0.4-4 s per Range).
#ifndef MKVASS_PERTO_SEG
#define MKVASS_PERTO_SEG   3.0
#endif
// Fala que comeca ate isto a frente do playhead e URGENTE: o lote vai ao
// overlay assim que chega, sem esperar a passada (que custa 1-2 s pelo teto
// de Ranges). Com a entrega sem pisca (legenda_atualizar_corpo) isto e barato.
#define MKVASS_URGENTE_SEG 20.0
// Fora do urgente, uma entrega a cada isto no maximo: cada entrega reparseia
// o corpo inteiro (legenda.c e libass).
#define MKVASS_ENTREGA_MS  2000L
// Com o corpo em janela (#384) o documento tem MBs e a colheita nunca acaba:
// ela acompanha o playhead, um Cluster por segundo de filme. Entregar a cada
// passada seria reparsear esses MBs uma vez por segundo o episodio inteiro.
// Fora do urgente a entrega espera isto — o que foi colhido esta a mais de
// MKVASS_URGENTE_SEG do playhead, entao chega com folga.
#ifndef MKVASS_ENTREGA_JANELA_MS
#define MKVASS_ENTREGA_JANELA_MS 10000L
#endif
// Ranges EM PARALELO. Medido na C9 com a fonte Debridio (23/09): ~1,2 s por
// Range, qualquer tamanho — um por vez colhia uma fala a cada 1,2 s, e a
// janela de 90 s levou 49 s. Tres conexoes a mais (o pipeline ja usa uma ou
// duas) triplicam o ritmo sem disputar banda: cada pedido e de ~1 KB.
#ifndef MKVASS_PARALELOS
#ifdef NV_TPK
#define MKVASS_PARALELOS   3
#define MKVASS_PARALELOS_TPK60 2   /* #709: menos disputa no Tizen 6 com ASS */
#else
#define MKVASS_PARALELOS   3
#endif
#endif
#define MKVASS_PREBUSCA    8
// VARREDURA (#92, webOS 25): quando o indice NAO tem CuePoint da faixa de
// legenda (mkvmerge --cues none, remux que so indexa o video) ou os tem sem
// CueRelativePosition, o bloco so se acha lendo o Cluster. Em vez de
// desistir e entregar a faixa ao renderizador da TV (o "pisca e corta metade
// da frase"), o modulo VARRE os Clusters: janelas de MKVASS_VARRE_CH bytes,
// pulando por cima do payload de video/audio que passa da janela (o proximo
// pedido comeca no fim do bloco, sem baixa-lo). Custa banda — baixa boa parte
// do arquivo, nao 0,07 % — por isso so entra quando o indice nao serve, e
// avisa no log. 512 KB e o compromisso entre round-trips (~1,2 s cada na C9)
// e o teto de MKVASS_RANGES_POR_SEG: no maximo 4 MB/s de leitura extra.
#define MKVASS_VARRE_CH    (512L * 1024)
// Teto de um bloco da faixa lido inteiro na varredura. Uma fala de ASS tem
// dezenas de bytes; um desenho vetorial, alguns KB. Mais que isto e video
// com o numero da faixa por coincidencia.
#define MKVASS_VARRE_BLOCO (1L * 1024 * 1024)
// JANELA da varredura, em segundos de midia a frente do playhead. E o que
// limita o trafego: sem indice, cada segundo de janela custa um segundo de
// VIDEO em bytes, nao algumas falas — num MKV de 1,4 GB varrer tudo dobraria
// o trafego da reproducao. A varredura NUNCA sai da janela: quando ela acaba
// o fio dorme ate o playhead andar, e um seek recomeca na nova posicao.
// (Os testes compilam com um valor menor para provar a proporcao.)
#ifndef MKVASS_VARRE_JANELA_SEG
#define MKVASS_VARRE_JANELA_SEG 120.0
#endif
// Atras do playhead: o Cluster que contem a posicao entra sempre; alem dele,
// so o que ficou para tras ha pouco (seek curto para tras).
#define MKVASS_VARRE_ATRAS_SEG 30.0
// Folga minima do buffer de VIDEO para a varredura pedir bytes. Abaixo disto
// ela pausa: o video tem prioridade sobre a legenda na mesma conexao.
// Quem informa e o player (mkvass_folga); sem informacao (Tizen, que so da
// porcentagem) nao ha pausa.
#define MKVASS_VARRE_FOLGA_SEG 20.0
// PGS cannot fall back to the TV renderer. Keep a small, serial acquisition
// allowance even when the native pipeline never reports 20 seconds ahead.
#define MKVASS_PGS_SCAN_BYTES (64L * 1024)
#ifndef MKVASS_PGS_SCAN_MS
#define MKVASS_PGS_SCAN_MS 5000L
#endif
// Trechos ja varridos guardados no modo SEM Cues nenhum (para o salto por
// bitrate nao reler o que ja veio).
#define MKVASS_COB 32

// --- EBML --------------------------------------------------------------------
//
// Os mesmos leitores de mkv.c, repetidos aqui de proposito: mkv.c e "so
// cabecalho" por contrato, e incluir o .c dele para partilhar tres funcoes
// estaticas amarraria os dois modulos pelo pior lado. Sao vinte linhas.

static int larguraDe(unsigned char b) {
  int i;
  for (i = 0; i < 8; i++) if (b & (0x80 >> i)) return i + 1;
  return 0;
}

static unsigned long lerId(const unsigned char *p, long resta, int *usou) {
  int w, i; unsigned long v = 0;
  if (resta < 1) return 0;
  w = larguraDe(p[0]);
  if (w < 1 || w > 4 || resta < w) return 0;
  for (i = 0; i < w; i++) v = (v << 8) | p[i];
  *usou = w;
  return v;
}

// POSICAO NO ARQUIVO: 64 bits mesmo no ARM de 32 bits (#269). `long` tem 32
// bits na TV (webOS e .tpk sao ARMv7): o Segment de um remux 4K passa de
// 2 GiB, e lerTam o recusava ("nao e MKV", HTTP 0) — e as posicoes do
// SeekHead e do Cues alem de 2 GiB davam a volta. Tamanhos DENTRO de um
// buffer continuam `long` (nada em memoria passa de 2 GiB).
typedef long long Off;

// Tamanho de elemento que pode passar de 2 GiB (o Segment). -1 invalido, -2
// desconhecido.
static Off lerTam64(const unsigned char *p, long resta, int *usou) {
  int w, i, todosUm = 1; unsigned long long v;
  if (resta < 1) return -1;
  w = larguraDe(p[0]);
  if (w < 1 || w > 8 || resta < w) return -1;
  v = p[0] & (0xFF >> w);
  if ((unsigned char)(p[0] & (0xFF >> w)) != (unsigned char)(0xFF >> w)) todosUm = 0;
  for (i = 1; i < w; i++) { if (p[i] != 0xFF) todosUm = 0; v = (v << 8) | p[i]; }
  *usou = w;
  if (todosUm) return -2;
  if (v > (unsigned long long)LLONG_MAX) return -1;
  return (Off)v;
}

// -1 invalido, -2 tamanho desconhecido.
static long lerTam(const unsigned char *p, long resta, int *usou) {
  int w, i, todosUm = 1; unsigned long long v;
  if (resta < 1) return -1;
  w = larguraDe(p[0]);
  if (w < 1 || w > 8 || resta < w) return -1;
  v = p[0] & (0xFF >> w);
  if ((unsigned char)(p[0] & (0xFF >> w)) != (unsigned char)(0xFF >> w)) todosUm = 0;
  for (i = 1; i < w; i++) { if (p[i] != 0xFF) todosUm = 0; v = (v << 8) | p[i]; }
  *usou = w;
  if (todosUm) return -2;
  if (v > LONG_MAX) return -1;
  return (long)v;
}

// Vint de DADO (o numero da faixa no Block): mascara removida, sem o caso
// "desconhecido".
static long long lerVint64(const unsigned char *p, long resta, int *usou) {
  int w, i; unsigned long long v;
  *usou = 0;
  if (resta < 1) return -1;
  w = larguraDe(p[0]);
  if (w < 1 || w > 8 || resta < w) return -1;
  v = p[0] & (0xFF >> w);
  for (i = 1; i < w; i++) v = (v << 8) | p[i];
  *usou = w;
  return (long long)v;
}

static long lerVint(const unsigned char *p, long resta, int *usou) {
  long long v = lerVint64(p, resta, usou);
  return v < 0 || v > LONG_MAX ? -1 : (long)v;
}

static unsigned long lerUint(const unsigned char *p, long n) {
  unsigned long v = 0; long i;
  if (n < 1 || n > 8) return 0;
  for (i = 0; i < n; i++) v = (v << 8) | p[i];
  return v;
}

// Posicao (SeekPosition, CueClusterPosition): 64 bits, -1 quando nao cabe.
static Off lerPos(const unsigned char *p, long n) {
  unsigned long long v = 0; long i;
  if (n < 1 || n > 8) return -1;
  for (i = 0; i < n; i++) v = (v << 8) | p[i];
  return v > (unsigned long long)LLONG_MAX ? -1 : (Off)v;
}

// Itera os filhos de um elemento: a cada chamada devolve id, ponteiro para os
// dados e tamanho; 0 quando acabou ou quando algo nao fecha.
typedef struct { const unsigned char *p; long n, o; } Iter;
static int proximo(Iter *it, unsigned long *id, const unsigned char **dados, long *tam) {
  int ui = 0, ut = 0; long t;
  if (it->o >= it->n) return 0;
  *id = lerId(it->p + it->o, it->n - it->o, &ui);
  if (!*id) return 0;
  t = lerTam(it->p + it->o + ui, it->n - it->o - ui, &ut);
  if (t < 0) return 0;
  it->o += ui + ut;
  if (t > it->n - it->o) return 0;
  *dados = it->p + it->o; *tam = t;
  it->o += t;
  return 1;
}

#define ID_EBML        0x1A45DFA3UL
#define ID_SEGMENT     0x18538067UL
#define ID_SEEKHEAD    0x114D9B74UL
#define ID_SEEK        0x4DBBUL
#define ID_SEEKID      0x53ABUL
#define ID_SEEKPOS     0x53ACUL
#define ID_INFO        0x1549A966UL
#define ID_TSSCALE     0x2AD7B1UL
#define ID_TRACKS      0x1654AE6BUL
#define ID_TRACKENTRY  0xAEUL
#define ID_TRACKNUMBER 0xD7UL
#define ID_TRACKTYPE   0x83UL
#define ID_CODECID     0x86UL
#define ID_CODECPRIV   0x63A2UL
#define ID_CUES        0x1C53BB6BUL
#define ID_CUEPOINT    0xBBUL
#define ID_CUETIME     0xB3UL
#define ID_CUETRACKPOS 0xB7UL
#define ID_CUETRACK    0xF7UL
#define ID_CUECLUSTER  0xF1UL
#define ID_CUERELPOS   0xF0UL
#define ID_CLUSTER     0x1F43B675UL
#define ID_TIMESTAMP   0xE7UL
#define ID_BLOCKGROUP  0xA0UL
#define ID_BLOCK       0xA1UL
#define ID_BLOCKDUR    0x9BUL
#define ID_SIMPLEBLOCK 0xA3UL
#define ID_ATTACHMENTS 0x1941A469UL
#define ID_ATTACHEDFILE 0x61A7UL
#define ID_FILENAME     0x466EUL
#define ID_FILEMIMETYPE 0x4660UL
#define ID_FILEDATA     0x465CUL

// --- estado ------------------------------------------------------------------

typedef struct {
  Off           cluster;   // posicao ABSOLUTA do elemento Cluster no arquivo
  long          rel;       // CueRelativePosition: a partir dos DADOS do Cluster
  unsigned long tempo;     // CueTime, em unidades de TimestampScale
  unsigned char colhido;   // 0 nao; 1 sim; 2 desistiu (bloco nao bate)
  Off           cursor;    // varredura: onde retomar (posicao absoluta; 0 = do inicio)
  double        cursorTs;  // tempo do Cluster no cursor (-1 = desconhecido). Enquanto
                           // ele passa da janela, o fio dorme SEM tocar a rede.
} Ponto;

// Varredura sem Cues nenhum: trecho ja lido, em bytes e em tempo de midia.
typedef struct { Off b0, b1; double t0, t1; } Cob;
// Janela de bytes da varredura: [ini, ini+n) do arquivo, num buffer so.
// `eof`: o servidor devolveu menos do que o pedido sem fim conhecido.
typedef struct { unsigned char *p; Off ini; long n; int eof; } Janela;

// Cache do cabecalho dos ultimos Clusters visitados: largura do cabecalho
// (id + tamanho) e Timestamp. Os blocos vem em ordem de tempo, entao os
// Clusters repetem-se em sequencia — um anel pequeno resolve.
#define CL_CACHE 16
typedef struct { Off pos; int hdr; unsigned long ts; int temTs; } ClCache;

typedef struct {
  char *nome;
  unsigned char *dados;
  long tam;
} FonteMkv;

struct MkvassPreparo {
  pthread_mutex_t trava;
  pthread_cond_t  sinal;
  char     url[NV_MEDIA_URL_MAX];       // mesmo limite de Stream.url e video_url_atual
  int      faixa;
  unsigned geracao;
  int      estado;
  double   pos;
  int      vivos;          // fios de colheita vivos (o novo espera o velho)
  int      parar;
  long     pedidos, bytes;
  int      nPontos, nColhidos;
  MkvassDiagnostico diag;
  int diagLog; long diagLogMs;
  int      varredura;      // 0 pelo indice; 1 varrendo Clusters (ver MKVASS_VARRE_CH)
  double   folga;          // buffer de video a frente (s); < 0 = desconhecido
  unsigned fontesLegG;     // geracao da legenda em que as fontes do MKV entraram (0 = nenhuma)
  // O QUE A URL ENSINOU, guardado entre as tentativas (mkvass_retomar) da
  // MESMA url e faixa; um pedido novo zera. `urlFinal`: o endereco depois dos
  // redirecionamentos, resolvido UMA vez ("" = nao resolvida ou igual).
  // `paralelos`: conexoes extras que o servidor aceita (cai para 1 no primeiro
  // freio). `varreCh`: janela da varredura (cai pela metade a cada prazo
  // estourado). `ultHttp`/`ultCurl`: a ultima falha, para o log e o aviso.
  char     urlFinal[NV_MEDIA_URL_MAX];
  int      paralelos;
  long     varreCh;
  int      ultHttp, ultCurl;
  // PRE-BUSCA (ver mkvass_prebuscar). `prebusca`: o fio desta geracao colhe
  // SEM entregar, esperando ser adotado. `prebuscaFase`: 0 nada, 1 correndo,
  // 2 acabou (o player solta o video). `prebuscaOrdinal`: a faixa que o fio
  // escolheu no cabecalho (-1 = ainda nao). `adotar`/`adotarLegG`: o pedido de
  // adocao de faixas.c e a geracao da legenda a que o fio passa a entregar.
  int      prebusca, prebuscaFase, prebuscaOrdinal, adotar;
  int      lateral;        // conserva pacing nas retomadas de rede
  unsigned adotarLegG;
  int      videoAberto;     // o pipeline esta com a url (mkvass_video_aberto)
  // Inicio do arquivo lido pela pre-busca, para a sonda (mkvass_cabecalho).
  unsigned char *cab;
  long     cabN;
  char     cabUrl[NV_MEDIA_URL_MAX];
  LegendaDocumento *referencia;
  char refUrl[NV_MEDIA_URL_MAX];
  int refFaixa;
  unsigned referencias;
  int isolado;
  void (*destruir)(MkvassPreparo *);
  void *contextoEscolha;
  size_t tamanhoContexto;
  MkvassEscolherCom escolherCom;
  double fracPreparo;
};

static MkvassPreparo estadoInicial = {
  .trava = PTHREAD_MUTEX_INITIALIZER, .sinal = PTHREAD_COND_INITIALIZER,
  .estado = MKVASS_OCIOSO, .folga = -1.0, .referencias = 1
};
static pthread_mutex_t ativoTrava = PTHREAD_MUTEX_INITIALIZER;
static MkvassPreparo *estadoAtivo = &estadoInicial;
// Mantem o nome usado pelas provas que incluem este arquivo. A API e os
// workers abaixo sempre retêm o seu dono; nao seguem este ponteiro mutavel.
#define S (*estadoAtivo)

static MkvassPreparo *reterEstado(MkvassPreparo *s) {
  __atomic_add_fetch(&s->referencias, 1, __ATOMIC_RELAXED);
  return s;
}
static void destruirEstado(MkvassPreparo *s) {
  free(s->cab);
  legenda_documento_liberar(s->referencia);
  free(s->contextoEscolha);
  if (s == &estadoInicial) {
    s->cab = NULL; s->cabN = 0; s->referencia = NULL; s->contextoEscolha = NULL;
    return;
  }
  pthread_cond_destroy(&s->sinal);
  pthread_mutex_destroy(&s->trava);
  free(s);
}
static void soltarEstado(MkvassPreparo *s) {
  void (*destruir)(MkvassPreparo *);
  if (!s || __atomic_sub_fetch(&s->referencias, 1, __ATOMIC_ACQ_REL)) return;
  destruir = __atomic_load_n(&s->destruir, __ATOMIC_ACQUIRE);
  if (destruir) destruir(s);
}
static MkvassPreparo *reterAtivo(void) {
  MkvassPreparo *s;
  pthread_mutex_lock(&ativoTrava);
  s = reterEstado(estadoAtivo);
  pthread_mutex_unlock(&ativoTrava);
  return s;
}
static int estadoDe(MkvassPreparo *s) {
  int e;
  pthread_mutex_lock(&s->trava); e = s->estado; pthread_mutex_unlock(&s->trava);
  return e;
}
static void pararEstado(MkvassPreparo *s) {
  pthread_mutex_lock(&s->trava);
  if (s->vivos > 0) s->parar = 1;
  s->prebusca = 0; s->adotar = 0;
  if (s->prebuscaFase == 1) s->prebuscaFase = 2;
  if (s->estado != MKVASS_COMPLETO && s->estado < MKVASS_NOGO) s->estado = MKVASS_OCIOSO;
  s->pos = 0.0;
  pthread_cond_broadcast(&s->sinal);
  pthread_mutex_unlock(&s->trava);
}

// Tudo abaixo e DO FIO: so o fio de colheita toca, sem trava.
typedef struct {
  MkvassPreparo *dono;
  unsigned g;
  char     url[sizeof S.url];
  char     cabecalhos[2048];  // fonte desta geracao; nunca relida depois (Android)
  int      faixa;
  Off      segIni;         // onde comecam os dados do Segment
  unsigned long escala;    // TimestampScale (ns por unidade)
  Off      posTracks, posCues, posInfo;   // absolutas; -1 = SeekHead nao disse
  Off      posAttachments;
  Off      posSeek2;       // SeekHead que o primeiro aponta (mkvpropedit); -1 nenhum
  int      seekHeadVisto;
  Off      segFim;         // fim do Segment (absoluto); -1 = tamanho desconhecido
  Off      primeiroCluster;// posicao do primeiro Cluster; -1 = ainda nao visto
  // VARREDURA (ver MKVASS_VARRE_CH): os `pontos` deixam de ser blocos e passam
  // a ser Clusters a varrer (rel = -1). `varreEncadeia`: a lista veio do
  // indice do VIDEO e pode faltar Cluster entre dois pontos — a varredura
  // segue de um ponto ate o Cluster do seguinte; 0 = a lista veio da propria
  // faixa (sem CueRelativePosition) e cada Cluster listado basta.
  long     pausaMs;        // pausa atual apos freio do CDN (0 = nenhuma); dobra ate 60 s
  int      varredura, varreEncadeia;
  // Modo SEM Cues nenhum (varreInteira): um trecho so, lido por um cursor
  // dentro da janela; seek longe salta por bitrate (varreDur vem do Info) e
  // ressincroniza no proximo Cluster; `cob` guarda o que ja foi lido.
  int      varreInteira, varreSaltou;
  double   varreDur;       // Duration do Segment, em segundos (0 = nao veio)
  double   varreTs;        // tempo do ultimo Cluster visto pela varredura (-1 = nenhum)
  Off      varreClFim;     // fim do Cluster dono de varreTs, exclusivo (<=0 = desconhecido)
  Cob      cob[MKVASS_COB];
  int      nCob;
  Janela   jan;            // janela da varredura, viva entre trechos
  Ponto   *pontos;
  int      nPontos, nColhidos;
  char    *corpo;          // cabecalho ASS + linhas Dialogue: colhidas (ou SRT, ver `texto`)
  // #421: faixa de TEXTO SIMPLES (S_TEXT/UTF8, S_TEXT/WEBVTT). O corpo e SubRip: o overlay desenha com o estilo do
  // app, igual a legenda externa (que funciona na mesma TV).
  int      texto;
  // Legenda de IMAGEM (S_HDMV/PGS): `imagem` usa o corpo vazio so para o overlay
  // reconhecer o dono (`texto` tambem fica ligado e desvia sidecar e despejo).
  // Os blocos esperam em `pend` (bytes crus, pequenos) ate a adocao e viram
  // bitmaps no imgsub em entregarImagens. `durCerta`: o bloco trazia
  // BlockDuration; sem ele o quadro fica na tela ate o proximo.
  MkvassDiagnostico diag;
  long     scanNext;
  double   ritmoPos;       // playhead na ultima verificacao do ritmo (seek = salto)
  long     ritmoMs;        // instante dessa verificacao (0 = ainda nao houve)
  int      diagLog;        // copia de s->diagLog feita sob trava nesta geracao
  int      imagem, durCerta;
  Pgs     *pgs;
  // Matroska ContentEncodings of the PGS track. Blocks stay compressed in `pend`
  // and are restored just before decoding.
  int      pgsCodif;       // 0 none, 1 zlib, 2 header stripping
  unsigned char *pgsTira;
  size_t   pgsTiraN;
  struct PendImg { double ini, fim; unsigned char *b; long n; } *pend;
  int      nPend, capPend;
  size_t   bytesPend;
  int      refInvalida; // forced, letreiro, comentario ou faixa codificada
  // ContentEncoding of the track (owner 25/11/2026: PGS failing everywhere).
  // mkvmerge zlib-compresses PGS by default (older versions ASS/SRT too):
  // MKVCOMP_ZLIB inflates each block, MKVCOMP_TIRA puts back the stripped
  // header bytes (`compPre`) before the block goes to its parser.
  int      comp;
  unsigned char compPre[256];
  int      compPreN;
  long     compFalhas;  // blocks that did not inflate
  long     pgsFalhas;   // PGS display sets the decoder rejected
  size_t   corpoTam, corpoCap;
  ClCache  cl[CL_CACHE];
  int      clProx;
  char     sidecar[64];
  char     sidecarFontes[80];
  int      falhas;         // Ranges falhados seguidos
  // POR QUE FALHOU (#92). `urlOrig`: a url pedida (a do player); `url` pode
  // ser o endereco final depois dos redirecionamentos. `ultSt`/`ultErro`: HTTP
  // e libcurl do ultimo Range falho. `definitivo`: o HTTP de uma recusa que
  // nao passa tentando de novo (404, 410, 401, 400, 416 no byte 0, 403 com uma
  // conexao so) — vira MKVASS_NOGO_HTTP. `freios`: recusas de CDN (429, 503,
  // 403) vistas. `reresolveu`: a url final ja foi trocada de volta pela
  // original uma vez (link vencido).
  char     urlOrig[sizeof S.url];
  int      ultSt, ultErro, definitivo, freios, reresolveu, paralelos;
  int      finalVisto;     // o endereco final ja foi lido de uma resposta
  long     varreCh;
  // CuePoint da faixa cujo bloco nao se acha pela posicao: sem
  // CueRelativePosition (rel = -1 desde o indice) ou com uma que nao cai num
  // bloco da faixa (vira -1 na colheita). Esses pontos sao colhidos lendo o
  // Cluster INTEIRO (colherCluster) — so dentro da janela de midia e com
  // folga de buffer, como a varredura, porque cada um custa um Cluster.
  int      semRel, relRuins;
  int      trechoSemCluster;   // colherCluster: o indice apontava para outra coisa
  double   folgaJan;           // S.folga copiada pelo laco (ver proximoPendente)
  int      sujo;           // corpo mudou desde a ultima entrega ao overlay
  // GERACAO DA LEGENDA a que este fio entrega (legenda_geracao na escolha da
  // faixa; a nova depois da primeira carga). Lote com geracao que nao e mais a
  // da legenda e de uma faixa que saiu: descartado. `herdar`: nova tentativa
  // da MESMA faixa (mkvass_retomar) — continua o documento em tela sem
  // recarregar, se ele ainda for desta geracao.
  unsigned legG;
  int      herdar;
  // `segurar` (mkvass_retomar_segurando): nao entrega ate nColhidos passar de
  // `colhidosIni` (o que o sidecar parcial trouxe) ou a faixa fechar.
  int      segurar, colhidosIni;
  int      entregas;       // 0 = a proxima e a primeira (fontes + carga cheia)
  long     t0, ultEntrega; // ms monotonicos: pedido, ultima entrega
  long     refUltima; int refColhidos; // snapshot so quando houve progresso
  int      eventosEntregues, primeiraFala;
  double   posRef;         // playhead quando o grupo foi pedido (medida)
  int      atrasados, perdidos, palpites, palpitesFalhos;
  int      tardeLinhas;        // "colhida TARDE" lines printed (one per start time)
  double   tardeIni;           // start of the last one printed
  long     redeMs, redeMaxMs, redeN;   // latencia dos Ranges (medida)
  struct Job *pre[MKVASS_PREBUSCA];     // pre-busca: Ranges ja pedidos ao pool
  struct Job *jobFontes;               // Attachments, lidos em segundo plano
  // 0 nada; 1 cabecalho pedido; 2 dados pedidos; 3 feito; 4 ADIADO do cabecalho;
  // 5 ADIADO dos dados (uma conexao so: ver buscarFontesAdiadas)
  int      fontesPasso;
  long     fontesCabN; Off fontesDadosIni;
  int      fontesRepetidas;             // pedidos de fontes refeitos apos falha de rede
  FonteMkv *fontes;
  int      nFontes;
  int      fontesCompletas;
  // FONTES SOB DEMANDA (.tpk, fontefamilias.h): as familias que o documento
  // pediu ate agora e quais das `fontes` ja foram ao libass (1 por fonte).
  FonteFamilias familias;
  FonteFamilias anexadas;   // every name the attached fonts answer to (built once)
  int anexadasLidas, semFonteN;   // semFonteN: requested families with no attached font, last logged
  unsigned char *fonteDada;
  // PRE-BUSCA: `prebusca` = ainda nao adotado (nao entrega); `escolher` decide
  // o ordinal pelo idioma; `fracIni` e onde o player vai comecar; `ordinal` e a
  // faixa escolhida (-1 = nenhuma).
  int      prebusca, ordinal, lateral;
  MkvassEscolher escolher;
  MkvassEscolherCom escolherCom;
  const void *contextoEscolha;
  int independente;
  // SIGNS & SONGS (asssinais.h, owner 19/11/2026): this ASS track's name says
  // Signs & Songs; the file's Signs & Songs ASS track to match against (0 =
  // none); asssinais told at the first delivery.
  int      trilhaSinais, faixaSinais, sinaisDitos;
  double   fracIni;
  // O servidor recusou o resto de um Range cortado (rede_resto_recusado): esta
  // tentativa para e vira MKVASS_NOGO_RESTO, com recuo longo em faixas.c.
  int      restoRecusado;
  int      fontesFalharam; // fontes anexadas indisponiveis: o libass usa as do app
  // #384 — CORPO EM JANELA. `janela`: o corpo ja passou de MKVASS_CORPO_ALTO
  // uma vez e deixou de guardar a faixa inteira; dali em diante so se colhe em
  // volta do playhead (ver despejar). `manterFrente`: quanto a frente o ultimo
  // despejo conseguiu manter — a colheita nao passa disso, senao baixaria o
  // que o proximo despejo joga fora. `despejados`: pontos devolvidos a fila.
  // `despejoPos`: o playhead no ultimo despejo. `cheio`: nem a janela minima
  // coube; espera o playhead andar.
  // `indiceCortado`: o Cues tinha mais pontos que MKVASS_MAX_PONTOS.
  // `corpoCortou`: uma linha nao coube em MKVASS_CORPO_MAX e se perdeu.
  // Com qualquer um dos dois a faixa NAO esta inteira: nada de "completo".
  int      janela, cheio, indiceCortado, corpoCortou;
  double   manterFrente, despejoPos;
  long     despejados, despejos;
} Fio;

// Fios construidos pela API sempre têm dono. O fallback so conserva as
// provas antigas que criam Fio/Job sinteticos com calloc/memset.
static MkvassPreparo *estadoDoFio(const Fio *f) {
  return f->dono ? f->dono : &estadoInicial;
}

static void publicarDiagnostico(Fio *f) {
  MkvassPreparo *s = estadoDoFio(f);
  // Coleta opt-in: sem NUVIO_PGS_DIAGNOSTICS=1 ninguem le o snapshot e o
  // mutex+copia a cada Range e a cada bloco e custo morto no caminho normal.
  // A flag e a copia do Fio: s->diagLog e reescrito sob s->trava a cada troca
  // de faixa e ler solto aqui corria com a geracao nova.
  if (!f->diagLog) return;
  f->diag.reader_seconds = f->varreTs;
  f->diag.scanning = f->varredura || f->semRel || f->relRuins;
  f->diag.buffered_bytes = f->jan.n;
  f->diag.pending_bytes = f->bytesPend;
  f->diag.pending_packets = f->nPend;
  pthread_mutex_lock(&s->trava);
  if (f->g == s->geracao) s->diag = f->diag;
  pthread_mutex_unlock(&s->trava);
}

// #269: ver mkvass_aceitar_texto. Lido pelo fio no cabecalho.
#ifdef NV_ANDROID
static volatile int aceitaTexto; // Media3 ja entrega texto ao overlay.
#else
static volatile int aceitaTexto = 1;
#endif
void mkvass_aceitar_texto(int sim) { aceitaTexto = sim ? 1 : 0; }
// Legenda de imagem (PGS) decodificada aqui e desenhada pelo app: so o .tpk liga.
static volatile int aceitaImagem;
void mkvass_aceitar_imagem(int sim) { aceitaImagem = sim ? 1 : 0; }

static int minhaVez(const Fio *f) {
  int ok;
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  ok = (f->g == estadoDoFio(f)->geracao) && !estadoDoFio(f)->parar;
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  return ok;
}

// Publicacoes do fio precisam conferir a geracao DENTRO do mesmo lock que a
// troca de faixa. Conferir com minhaVez() e gravar depois deixa uma janela em
// que o pedido novo pode nascer e o fio velho ainda sobrescrever seu estado.
static int definirEstadoSeAtual(Fio *f, int e) {
  int ok = 0;
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  if (f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar) { estadoDoFio(f)->estado = e; ok = 1; }
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  return ok;
}

// Estado do pipeline de video, so para o log das falhas (#92).
static const char *momentoVideo(const Fio *f) {
  int v;
  pthread_mutex_lock(&estadoDoFio(f)->trava); v = estadoDoFio(f)->videoAberto; pthread_mutex_unlock(&estadoDoFio(f)->trava);
  return v ? "com video aberto" : "antes do video";
}

// --- rede, com contagem e teto -----------------------------------------------

// Pre-busca com o video ainda fechado: sem teto por segundo (ver range).
static int foraDoTeto(const Fio *f) {
  int v;
  if (!f->prebusca) return 0;
  pthread_mutex_lock(&estadoDoFio(f)->trava); v = !estadoDoFio(f)->isolado && !estadoDoFio(f)->videoAberto; pthread_mutex_unlock(&estadoDoFio(f)->trava);
  return v;
}

static long agoraMs(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (long)ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}

// Teto de Ranges por segundo: SEGURA o fio quando o segundo corrente
// estourou. Todo pedido passa por aqui (range e o pool), entao o teto vale
// para tudo (cabecalho, Cues e blocos).
// Chamado por quem VAI pedir (o fio no range, o pool antes de cada pedido):
// o teto vale para o instante em que o servidor recebe o pedido.
static pthread_mutex_t vezTrava = PTHREAD_MUTEX_INITIALIZER;
static void esperarVez(void) {
  // Janela DESLIZANTE: no maximo MKVASS_RANGES_POR_SEG inicios em qualquer
  // 1 s (+50 ms de folga para o pedido chegar ao servidor). O corte por
  // segundo do relogio deixava 8 no fim de um segundo e 8 no comeco do
  // seguinte — 16 num segundo visto do servidor, com os fios do pool.
  static long inicios[MKVASS_RANGES_POR_SEG]; static int prox;
  long agora, espera;
  pthread_mutex_lock(&vezTrava);
  agora = agoraMs();
  espera = inicios[prox] ? inicios[prox] + 1050L - agora : 0;
  if (espera > 0) { usleep((useconds_t)(espera * 1000L)); agora = agoraMs(); }
  inicios[prox] = agora ? agora : 1;
  prox = (prox + 1) % MKVASS_RANGES_POR_SEG;
  pthread_mutex_unlock(&vezTrava);
}

// Lê um trecho da MESMA fonte do vídeo. No Android o addon pode exigir
// Referer/User-Agent/Origin (behaviorHints): o Media3 recebe esses cabeçalhos,
// então a leitura lateral do mkvass precisa mandar os mesmos ou o CDN responde
// 403 para um arquivo que o player abre normalmente.
static char *baixarTrechoFonte(const char *url, const char *cabecalhosFonte,
                               int segundos, long long ini, long long fim,
                               long *tam, int *status, int *erro,
                               char *final, unsigned tamFinal) {
#ifdef NV_ANDROID
  const char *c = cabecalhosFonte;
  if (c && *c) {
    char copia[2048];
    const char *vetor[10];
    char *l, *ctx = NULL;
    int nc = 0;
    snprintf(copia, sizeof copia, "%s", c);
    for (l = strtok_r(copia, "\n", &ctx); l && nc < 9; l = strtok_r(NULL, "\n", &ctx)) {
      size_t z = strlen(l);
      while (z && (l[z - 1] == '\r' || l[z - 1] == ' ')) l[--z] = 0;
      if (z) vetor[nc++] = l;
    }
    vetor[nc] = NULL;
    return rede_baixar_trecho_st_cab(url, segundos, nc ? vetor : NULL, ini, fim,
                                     tam, status, erro, final, tamFinal);
  }
#endif
  return rede_baixar_trecho_st(url, segundos, ini, fim, tam, status, erro, final, tamFinal);
}

// --- pool de Ranges ----------------------------------------------------------
//
// Fios fixos, vivos a sessao inteira: cada um guarda o seu handle da libcurl
// (rede.c: um handle por fio), e a conexao TLS fica aberta entre pedidos. Um
// fio novo por pedido pagaria o handshake de novo a cada fala.
typedef struct Job {
  MkvassPreparo *dono;
  char url[sizeof estadoInicial.url];
  char cabecalhos[2048];
  Off  ini; long n;
  unsigned char *r; long tam, ms;
  int st, erro;               // HTTP e libcurl da resposta (ver rede_baixar_trecho_st)
  int resto;                  // rede_resto_recusado() do fio do pool, logo apos o pedido
  int semTeto;                // pedido da pre-busca: fora do teto por segundo (ver range)
  int estado;                 // 0 na fila, 1 baixando, 2 pronto
  unsigned g;                 // geracao de quem pediu (contabilidade)
  struct Job *prox;
} Job;
static pthread_mutex_t PT = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  PTem = PTHREAD_COND_INITIALIZER, PFeito = PTHREAD_COND_INITIALIZER;
static Job *filaIni, *filaFim;
static int poolFios;

// Prazo de um Range: 15 s como sempre, mais 1 s por 64 KB. O Cues de 256 KB e
// a janela de 512 KB da varredura disputam a conexao com o video; um prazo
// fixo de 15 s para 512 KB numa TV que baixa o video a 9 Mbit/s estourava sem
// a rede estar caida.
static int prazoDe(long n) {
  long s = 15 + n / (64L * 1024);
  return s > 45 ? 45 : (int)s;
}

// Geracao velha ou mkvass_parar(): o pedido nao serve mais a ninguem.
static MkvassPreparo *estadoDoJob(const Job *j) {
  return j->dono ? j->dono : &estadoInicial;
}

static int jobObsoleto(const Job *j) {
  int velho;
  pthread_mutex_lock(&estadoDoJob(j)->trava);
  velho = j->g != estadoDoJob(j)->geracao || estadoDoJob(j)->parar;
  pthread_mutex_unlock(&estadoDoJob(j)->trava);
  return velho;
}

static void *poolFio(void *u) {
  (void)u;
  rede_lateral(1);
  for (;;) {
    Job *j; long t;
    pthread_mutex_lock(&PT);
    while (!filaIni) pthread_cond_wait(&PTem, &PT);
    j = filaIni; filaIni = j->prox; if (!filaIni) filaFim = NULL;
    j->estado = 1;
    pthread_mutex_unlock(&PT);
    // #330: Range de uma geracao que ja passou (a pessoa abriu outra fonte, ou
    // saiu do player) nao e baixado: ninguem vai usa-lo (colherJobDe descarta o
    // corpo) e, numa fila FIFO de 3 fios, ele atrasava os Ranges da fonte nova
    // e disputava a rede e a CPU com o video. Abrir a mesma serie varias vezes
    // empilhava ate 8 pre-buscas + as fontes anexadas (MBs) de cada fonte velha.
    if (jobObsoleto(j)) {
      j->tam = 0; j->st = j->erro = 0; j->r = NULL; j->resto = 0; j->ms = 0;
      pthread_mutex_lock(&PT);
      j->estado = 2;
      pthread_cond_broadcast(&PFeito);
      pthread_mutex_unlock(&PT);
      continue;
    }
    if (!j->semTeto) esperarVez();
    t = agoraMs();
    j->tam = 0; j->st = j->erro = 0;
    atomic_fetch_add(&mkvRedeVoo, 1); atomic_fetch_add(&mkvRedePedidos, 1);
    j->r = (unsigned char *)baixarTrechoFonte(j->url, j->cabecalhos, prazoDe(j->n), j->ini, j->ini + j->n - 1,
                                                  &j->tam, &j->st, &j->erro, NULL, 0);
    atomic_fetch_sub(&mkvRedeVoo, 1);
    if (j->r) atomic_fetch_add(&mkvRedeBytes, (long long)j->tam);
    j->resto = j->r ? 0 : rede_resto_recusado();
    j->ms = agoraMs() - t;
    // Contado AQUI, quando o servidor respondeu, e nao quando o fio consome:
    // a pre-busca consumida em rajada parecia 10 pedidos num segundo.
    pthread_mutex_lock(&estadoDoJob(j)->trava);
    if (j->g == estadoDoJob(j)->geracao && !estadoDoJob(j)->parar) { estadoDoJob(j)->pedidos++; if (j->r) estadoDoJob(j)->bytes += j->tam; }
    pthread_mutex_unlock(&estadoDoJob(j)->trava);
    pthread_mutex_lock(&PT);
    j->estado = 2;
    pthread_cond_broadcast(&PFeito);
    pthread_mutex_unlock(&PT);
  }
  return NULL;
}

static Job *submeter(Fio *f, Off ini, long n) {
  Job *j = calloc(1, sizeof *j);
  if (!j) return NULL;
  j->dono = reterEstado(estadoDoFio(f));
  snprintf(j->url, sizeof j->url, "%s", f->url);
  snprintf(j->cabecalhos, sizeof j->cabecalhos, "%s", f->cabecalhos);
  j->ini = ini; j->n = n; j->g = f->g; j->semTeto = foraDoTeto(f);
  pthread_mutex_lock(&PT);
  while (poolFios < MKVASS_PARALELOS) {
    pthread_t t;
    if (pthread_create(&t, NULL, poolFio, NULL) != 0) break;
    pthread_detach(t); poolFios++;
  }
  if (!poolFios) { pthread_mutex_unlock(&PT); soltarEstado(j->dono); free(j); return NULL; }
  if (filaFim) filaFim->prox = j; else filaIni = j;
  filaFim = j;
  pthread_cond_signal(&PTem);
  pthread_mutex_unlock(&PT);
  return j;
}

static int jobPronto(Job *j) {
  int e;
  pthread_mutex_lock(&PT); e = j->estado; pthread_mutex_unlock(&PT);
  return e == 2;
}

static void contarRede(Fio *f, long ms) {
  f->redeN++; f->redeMs += ms; if (ms > f->redeMaxMs) f->redeMaxMs = ms;
}

// Recusa que NAO passa tentando de novo a mesma url: arquivo que sumiu (404,
// 410), link sem permissao (401), pedido mal formado (400) e 416 no byte 0 (o
// servidor nao serve Range nenhum). 416 mais adiante e so "passou do fim".
static int httpDefinitivo(int st, Off ini) {
  return st == 400 || st == 401 || st == 404 || st == 410 || (st == 416 && ini == 0);
}
// FREIO do CDN: 429 (pedidos demais), 503 (ocupado) e 403 — que os CDNs de
// debrid tambem usam para "conexoes demais neste link". A resposta e ter UMA
// conexao extra, nao cinco pedidos seguidos (ver falhou).
static int httpFreio(int st) { return st == 403 || st == 429 || st == 503; }

static void publicarAprendido(Fio *f) {
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  if (f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar) {
    estadoDoFio(f)->ultHttp = f->ultSt; estadoDoFio(f)->ultCurl = f->ultErro;
    estadoDoFio(f)->paralelos = f->paralelos; estadoDoFio(f)->varreCh = f->varreCh;
    if (strcmp(f->url, f->urlOrig)) snprintf(estadoDoFio(f)->urlFinal, sizeof estadoDoFio(f)->urlFinal, "%s", f->url);
    else estadoDoFio(f)->urlFinal[0] = 0;
  }
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
}

// UM Range falhou. Conta a falha e decide O QUE ELA ENSINA (#92):
//   - recusa definitiva: na url final, volta UMA vez a original (o link do
//     debrid pode ter vencido e o redirecionador emite outro); na original, a
//     faixa desiste com o codigo (MKVASS_NOGO_HTTP) em vez de "falha de rede";
//   - freio do CDN: passa a UMA conexao extra (a do video e a outra);
//   - prazo estourado (curl 28): janela da varredura pela metade, e a partir
//     do segundo seguido tambem uma conexao so.
// Uma linha de log por falha, com HTTP e libcurl: era o que faltava para ler
// um "falha de rede" no registro de quem relatou. E se o VIDEO ja estava com
// a url aberta (#92, v1.4.7): a hipotese do CDN que recusa conexao a mais
// enquanto o pipeline toca so se confirma ou cai com isso no registro.
//   - resto recusado (`resto`): o servidor fechou um Range no meio e o pedido
//     do resto voltou com zero bytes. Insistir 0,5-8 s depois so repete a
//     recusa (medido no relato: 77465 e 11929 bytes, toda vez): a tentativa
//     para e faixas.c recua 20-60 s (MKVASS_NOGO_RESTO).
static void falhou(Fio *f, Off ini, long n, int st, int erro, int resto) {
  f->diag.scan_state = MKVASS_SCAN_RETRY;
  // Contadores do leitor: so com a coleta ligada (NUVIO_PGS_DIAGNOSTICS=1) —
  // desligada ninguem le f->diag e o incremento e custo morto no caminho quente.
  if (f->diagLog) f->diag.range_failures++;
  publicarDiagnostico(f);
  int def;
  f->falhas++;
  f->ultSt = st; f->ultErro = erro;
  printf("[mkvass] Range %lld+%ld falhou: HTTP %d, curl %d (%d seguida(s), %d conexao(oes) extra(s), url %s, %s)\n",
         ini, n, st, erro, f->falhas, f->paralelos, strcmp(f->url, f->urlOrig) ? "final" : "original",
         momentoVideo(f));
  if (resto && !f->restoRecusado) {
    f->restoRecusado = 1;
    printf("[mkvass] servidor recusou o resto do Range %lld+%ld (0 bytes depois do corte, %s): "
           "esta tentativa para\n", ini, n, momentoVideo(f));
  }
  def = httpDefinitivo(st, ini) || (st == 403 && f->paralelos <= 1 && f->freios > 0);
  if (def) {
    if (!f->reresolveu && strcmp(f->url, f->urlOrig)) {
      f->reresolveu = 1;
      snprintf(f->url, sizeof f->url, "%s", f->urlOrig);
      f->falhas = 0;
      f->finalVisto = 0;     // a proxima resposta traz o link novo
      printf("[mkvass] HTTP %d na url final: de volta a url original (o link pode ter vencido)\n", st);
    } else {
      f->definitivo = st;
      f->falhas = MKVASS_FALHAS_MAX;
      printf("[mkvass] HTTP %d: recusa definitiva, nao adianta tentar de novo\n", st);
    }
  } else if (conexaoRecusada(erro)) {
    // #385: o host do video RECUSOU a conexao (no registro do .tpk, o no do
    // CDN do TorBox, 11 vezes em 13-15 s com o video aberto). Nada de mais
    // quatro Ranges com recuo de 0,5-8 s: esta rodada acaba aqui (a pre-busca
    // desiste, o cabecalho e o Cues voltam no-go de rede para faixas.c recuar,
    // o laco dos blocos pausa como no #308) e, quando voltar, UMA conexao
    // extra. rede.c ja pos o host em pausa: ate ela vencer, nenhum Range
    // lateral abre conexao a ele.
    f->falhas = MKVASS_FALHAS_MAX;
    f->paralelos = 1;
    printf("[mkvass] host do video recusou conexao (curl %d, %s): sem nova tentativa agora, "
           "leitura da legenda em pausa\n", erro, momentoVideo(f));
  } else {
    if (httpFreio(st)) f->freios++;
    // curl 18/56 aqui e um corte que NEM o resto trouxe (rede.c ja junta os
    // pedacos de um 206 cortado): o CDN derrubando conexao a mais no link.
    if ((httpFreio(st) || erro == 18 || erro == 56 || (erro == 28 && f->falhas >= 2)) &&
        f->paralelos > 1) {
      f->paralelos = 1;
      printf("[mkvass] freio do servidor (HTTP %d, curl %d): 1 conexao extra daqui em diante\n", st, erro);
    }
    if (erro == 28 && f->varreCh > MKVASS_VARRE_CH_MIN) {
      f->varreCh /= 2;
      if (f->varreCh < MKVASS_VARRE_CH_MIN) f->varreCh = MKVASS_VARRE_CH_MIN;
      printf("[mkvass] prazo estourado: janela da varredura agora %ld KB\n", f->varreCh / 1024);
    }
  }
  fflush(stdout);
  publicarAprendido(f);
}

// O host deste link CORTA Range (rede_corte_host: um 206 que fechou no meio,
// #92 com o Real-Debrid): o corte foi remendado pela rede, mas conexao a mais
// no mesmo link e a suspeita — daqui em diante UMA conexao extra.
static void conferirCorte(Fio *f) {
  long teto;
  if (f->paralelos <= 1) return;
  teto = rede_corte_host(f->url);
  if (teto <= 0 && strcmp(f->url, f->urlOrig)) teto = rede_corte_host(f->urlOrig);
  if (teto <= 0) return;
  f->paralelos = 1;
  printf("[mkvass] o servidor corta Range (pedidos de ate %ld KB): 1 conexao extra daqui em diante\n",
         teto / 1024);
  fflush(stdout);
  publicarAprendido(f);
}

// Recuo entre falhas seguidas DENTRO do fio: 0,5, 1, 2, 4, 8 s. Acorda antes
// so para parar ou trocar de faixa — o playhead andando nao encurta o recuo.
static void esperarMs(Fio *f, long ms);
static void recuar(Fio *f) {
  long ms = MKVASS_RECUO_INI_MS;
  int k;
  for (k = 1; k < f->falhas && ms < MKVASS_RECUO_MAX_MS; k++) ms *= 2;
  if (ms > MKVASS_RECUO_MAX_MS) ms = MKVASS_RECUO_MAX_MS;
  esperarMs(f, ms);
}

static void esperarMs(Fio *f, long ms) {
  long ate = agoraMs() + ms;
  while (minhaVez(f)) {
    long falta = ate - agoraMs();
    struct timespec rt;
    if (falta <= 0) break;
    if (falta > 250) falta = 250;
    pthread_mutex_lock(&estadoDoFio(f)->trava);
    clock_gettime(CLOCK_REALTIME, &rt);
    rt.tv_nsec += falta * 1000000L;
    while (rt.tv_nsec >= 1000000000L) { rt.tv_sec++; rt.tv_nsec -= 1000000000L; }
    if (f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar) pthread_cond_timedwait(&estadoDoFio(f)->sinal, &estadoDoFio(f)->trava, &rt);
    pthread_mutex_unlock(&estadoDoFio(f)->trava);
  }
}

// Espera o job, faz a MESMA contabilidade de range() e devolve o corpo (que
// passa a ser de quem chamou). O job e liberado.
//
// `fontes`: o pedido das FONTES ANEXADAS. A falha dele NAO conta como falha da
// colheita (#92, v1.4.7): no registro do relato o anexo de 5,6 MB era cortado
// em 11929 bytes quatro vezes seguidas, e essas quatro falhas — somadas a do
// Cues — fechavam as MKVASS_FALHAS_MAX e mandavam a faixa a TV. Fonte que nao
// vem e so fonte: o libass desenha com as do app. Tambem nao vira recusa
// definitiva nem freio: quem decide isso sao os Ranges da propria legenda.
static unsigned char *colherJobDe(Fio *f, Job *j, long *tam, int fontes) {
  unsigned char *r; int atual, st, erro, resto; Off ini; long n;
  pthread_mutex_lock(&PT);
  while (j->estado != 2) pthread_cond_wait(&PFeito, &PT);
  pthread_mutex_unlock(&PT);
  r = j->r; *tam = j->tam;
  st = j->st; erro = j->erro; ini = j->ini; n = j->n; resto = j->resto;
  contarRede(f, j->ms);
  soltarEstado(j->dono); free(j);
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  atual = f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar;
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  if (!atual) { free(r); *tam = 0; return NULL; }
  if (!r && fontes) {
    f->ultSt = st; f->ultErro = erro;
    printf("[mkvass] Range %lld+%ld (fontes anexadas) falhou: HTTP %d, curl %d (%s%s) — nao conta "
           "como falha da legenda\n", ini, n, st, erro, momentoVideo(f), resto ? ", resto recusado" : "");
    fflush(stdout);
    return NULL;
  }
  if (!r) { falhou(f, ini, n, st, erro, resto); return NULL; }
  if (!fontes) f->falhas = 0;
  conferirCorte(f);
  return r;
}
static unsigned char *colherJob(Fio *f, Job *j, long *tam) { return colherJobDe(f, j, tam, 0); }

// Um Range. Conta pedidos e bytes e passa pelo teto. Se o mesmo trecho ja foi
// pedido ao pool (pre-busca do laco), espera aquele em vez de pedir de novo.
static int avancarFontes(Fio *f, int esperar);

static unsigned char *range(Fio *f, Off ini, long n, long *tam) {
  char *r; int atual, k, st = 0, erro = 0, pedirFinal = !f->finalVisto; long t;
  char fin[sizeof f->url];
  for (k = 0; k < MKVASS_PREBUSCA; k++)
    if (f->pre[k] && f->pre[k]->ini == ini && f->pre[k]->n == n) {
      Job *j = f->pre[k]; f->pre[k] = NULL;
      return colherJob(f, j, tam);
    }
  // Recusa definitiva ja vista: nao bate de novo no servidor. Resto recusado:
  // esta tentativa acabou (faixas.c recua 20-60 s).
  if (f->definitivo || f->restoRecusado) { *tam = 0; return NULL; }
  // Uma conexao so: o pedido das fontes que ja esta no pool termina antes
  // deste sair — mas SO ELE (#92, v1.4.7): o passo seguinte e os pedidos de
  // novo ficam adiados (avancarFontes com esperar 1). Antes o Cues esperava o
  // anexo de 5,6 MB inteiro, e as quatro falhas dele contavam como da legenda.
  if (f->jobFontes && !foraDoTeto(f)) avancarFontes(f, 1);
  // PRE-BUSCA fora do teto por segundo: o teto existe para nao disputar a
  // conexao com o VIDEO, e ele ainda nao comecou. Quem segura o ritmo ali e
  // MKVASS_PARALELOS (e o freio do CDN, que derruba para uma conexao).
  if (!foraDoTeto(f)) esperarVez();
  *tam = 0;
  t = agoraMs();
  atomic_fetch_add(&mkvRedeVoo, 1); atomic_fetch_add(&mkvRedePedidos, 1);
  r = baixarTrechoFonte(f->url, f->cabecalhos, prazoDe(n), ini, ini + n - 1, tam, &st, &erro,
                            pedirFinal ? fin : NULL, sizeof fin);
  atomic_fetch_sub(&mkvRedeVoo, 1);
  if (r) atomic_fetch_add(&mkvRedeBytes, (long long)*tam);
  contarRede(f, agoraMs() - t);
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  atual = f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar;
  if (atual) {
    estadoDoFio(f)->pedidos++;
    if (r) estadoDoFio(f)->bytes += *tam;
  }
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  if (!atual) { free(r); *tam = 0; return NULL; }
  if (!r) { falhou(f, ini, n, st, erro, rede_resto_recusado()); return NULL; }
  f->falhas = 0;
  // URL FINAL UMA VEZ (#92), lida da PRIMEIRA resposta (sem pedido a mais):
  // link de addon (AIOStreams, Comet...) e um redirecionador, e cada Range
  // pagava o 307 de novo. Num registro de 24/09 (webOS, anime pelo
  // AIOStreams) o redirecionador estourava o prazo (curl 28 com HTTP 307)
  // enquanto o CDN do TorBox respondia ao video. Guardada para as tentativas
  // seguintes; se o endereco final recusar (link vencido), falhou() volta a
  // original uma vez. O sidecar continua pelo nome da url PEDIDA.
  if (pedirFinal) {
    f->finalVisto = 1;
    if (fin[0] && strcmp(fin, f->url)) {
      char a[120], b[120];
      snprintf(f->url, sizeof f->url, "%s", fin);
      printf("[mkvass] url final resolvida: %s -> %s\n",
             rede_url_publica(f->urlOrig, a, sizeof a), rede_url_publica(f->url, b, sizeof b));
      fflush(stdout);
      publicarAprendido(f);
    }
  }
  conferirCorte(f);
  return (unsigned char *)r;
}

// Os pedidos de UMA VEZ SO (cabecalho, Tracks, Cues): antes um unico Range
// falho ali virava NOGO_REDE na hora, e tres desses — um por tentativa de
// faixas.c — devolviam a faixa a TV com "falha de rede" em poucos segundos.
// Agora cada um insiste com recuo, como os blocos, ate MKVASS_FALHAS_MAX ou
// uma recusa definitiva.
static unsigned char *rangeInsistir(Fio *f, Off ini, long n, long *tam) {
  for (;;) {
    unsigned char *p = range(f, ini, n, tam);
    if (p) return p;
    if (f->definitivo || f->restoRecusado || f->falhas >= MKVASS_FALHAS_MAX || !minhaVez(f)) return NULL;
    recuar(f);
    if (!minhaVez(f)) return NULL;
  }
}

// Descarta a pre-busca que sobrou (contada como pedido: o servidor a recebeu).
static void soltarPrebusca(Fio *f) {
  int k;
  for (k = 0; k < MKVASS_PREBUSCA; k++)
    if (f->pre[k]) { long t; Job *j = f->pre[k]; f->pre[k] = NULL; free(colherJob(f, j, &t)); }
}

// --- corpo ASS ---------------------------------------------------------------

static int corpoAnexar(Fio *f, const char *s, size_t n) {
  if (f->corpoTam + n + 1 > f->corpoCap) {
    size_t nc = f->corpoCap ? f->corpoCap : 8192;
    char *nv;
    while (nc < f->corpoTam + n + 1) nc *= 2;
    if (nc > MKVASS_CORPO_MAX) {
      // A linha se perde. Antes isto era calado e a faixa ainda fechava
      // "completo"; agora fica marcado (ver corpoCortou na struct).
      if (!f->corpoCortou) {
        f->corpoCortou = 1;
        printf("[mkvass] corpo no teto de %ld KB com %zu KB colhidos: uma fala de %zu bytes ficou de fora "
               "(a faixa nao fecha completa)\n", (long)(MKVASS_CORPO_MAX / 1024), f->corpoTam / 1024, n);
        fflush(stdout);
      }
      return 0;
    }
    nv = realloc(f->corpo, nc);
    if (!nv) return 0;
    f->corpo = nv; f->corpoCap = nc;
  }
  memcpy(f->corpo + f->corpoTam, s, n);
  f->corpoTam += n;
  f->corpo[f->corpoTam] = 0;
  return 1;
}

// O CodecPrivate da faixa e o cabecalho ASS inteiro ([Script Info], estilos e
// a linha Format: dos eventos). Fica tudo ate [Events]; dali em diante o
// modulo escreve a PROPRIA linha Format:, porque as linhas Dialogue: que ele
// monta seguem a ordem classica (Layer, Start, End, Style, Name, margens,
// Effect, Text) e nao a ordem que o arquivo original declarou — o bloco do
// Matroska ja vem SEM Start/End e com ReadOrder na frente, entao a ordem do
// arquivo nao serve para nada aqui.
// A secao de eventos que o modulo abre. O despejo (#384) acha por ela onde o
// cabecalho acaba e as linhas Dialogue: comecam.
static const char CORPO_EVENTOS[] = "\n[Events]\nFormat: Layer, Start, End, Style, Name, "
                                    "MarginL, MarginR, MarginV, Effect, Text\n";

static int montarCabecalho(Fio *f, const unsigned char *priv, long n) {
  const char *ev;
  size_t ate = (size_t)n;
  char *tmp = malloc((size_t)n + 1);
  if (!tmp) return 0;
  memcpy(tmp, priv, (size_t)n); tmp[n] = 0;
  ev = strstr(tmp, "[Events]");
  if (ev) ate = (size_t)(ev - tmp);
  f->corpoTam = 0;
  if (!corpoAnexar(f, tmp, ate)) { free(tmp); return 0; }
  free(tmp);
  if (f->corpoTam && f->corpo[f->corpoTam - 1] != '\n') corpoAnexar(f, "\n", 1);
  return corpoAnexar(f, CORPO_EVENTOS, sizeof CORPO_EVENTOS - 1);
}

#if ASS_NOVO
#define MKVASS_FONTES_MAX 256
#else
#define MKVASS_FONTES_MAX 32
#endif

static int extensaoFonte(const char *nome, const char *mime) {
  const char *p = nome ? strrchr(nome, '.') : NULL;
  if (mime && (!strncasecmp(mime, "font/", 5) || !strncasecmp(mime, "application/x-font", 18))) return 1;
#if ASS_NOVO
  if (mime && (!strcasecmp(mime, "application/vnd.ms-opentype") ||
               !strcasecmp(mime, "application/x-truetype-font") ||
               !strncasecmp(mime, "application/font-", 17))) return 1;
#endif
  if (!p) return 0;
  return !strcasecmp(p, ".ttf") || !strcasecmp(p, ".otf") ||
         !strcasecmp(p, ".ttc") || !strcasecmp(p, ".otc");
}

static void liberarFontes(Fio *f) {
  int i;
  for (i = 0; i < f->nFontes; i++) { free(f->fontes[i].nome); free(f->fontes[i].dados); }
  free(f->fontes); f->fontes = NULL; f->nFontes = 0;
  free(f->fonteDada); f->fonteDada = NULL;   // as proximas fontes comecam nao entregues
}

static int lerAttachments(Fio *f, const unsigned char *p, long n) {
  Iter it = { p, n, 0 }; unsigned long id; const unsigned char *d; long t;
  while (proximo(&it, &id, &d, &t)) {
    Iter j; unsigned long fid; const unsigned char *fd; long ft;
    const unsigned char *dados = NULL; long dadosN = 0;
    char nome[256] = {0}, mime[128] = {0};
    if (id != ID_ATTACHEDFILE) continue;
    j.p = d; j.n = t; j.o = 0;
    while (proximo(&j, &fid, &fd, &ft)) {
      if (fid == ID_FILENAME) {
        size_t z = (size_t)ft < sizeof nome - 1 ? (size_t)ft : sizeof nome - 1;
        memcpy(nome, fd, z); nome[z] = 0;
      } else if (fid == ID_FILEMIMETYPE) {
        size_t z = (size_t)ft < sizeof mime - 1 ? (size_t)ft : sizeof mime - 1;
        memcpy(mime, fd, z); mime[z] = 0;
      } else if (fid == ID_FILEDATA) { dados = fd; dadosN = ft; }
    }
    if (!dados || dadosN <= 0 || !extensaoFonte(nome, mime)) continue;
    if (f->nFontes >= MKVASS_FONTES_MAX) {
      continue;
    }
    {
      FonteMkv *nv = realloc(f->fontes, (size_t)(f->nFontes + 1) * sizeof *nv);
      if (!nv) return 0;
      f->fontes = nv;
      f->fontes[f->nFontes].nome = strdup(nome[0] ? nome : "attachment.ttf");
      f->fontes[f->nFontes].dados = malloc((size_t)dadosN);
      if (!f->fontes[f->nFontes].nome || !f->fontes[f->nFontes].dados) {
        free(f->fontes[f->nFontes].nome); free(f->fontes[f->nFontes].dados); return 0;
      }
      memcpy(f->fontes[f->nFontes].dados, dados, (size_t)dadosN);
      f->fontes[f->nFontes].tam = dadosN;
      f->nFontes++;
    }
  }
  return 1;
}

// SubRip: "HH:MM:SS,mmm".
static void tempoSrt(double s, char *dst, size_t tam) {
  long long ms; int h, m, sec;
  if (s < 0) s = 0;
  ms = llround(s * 1000.0);
  h = (int)(ms / 3600000LL); ms -= (long long)h * 3600000LL;
  m = (int)(ms / 60000LL);   ms -= (long long)m * 60000LL;
  sec = (int)(ms / 1000LL);  ms -= (long long)sec * 1000LL;
  snprintf(dst, tam, "%02d:%02d:%02d,%03lld", h, m, sec, ms);
}

// Bloco de S_TEXT/UTF8 (o texto cru da fala, com <i>/<b> e quebras) ->
// entrada SubRip. Linha em branco dentro da fala encerraria o bloco no parser
// do SRT: as quebras seguidas viram uma so, e as das pontas saem. Sem numero
// de sequencia (o parser so procura a linha com "-->").
static int anexarTexto(Fio *f, const unsigned char *dados, long n, double ini, double fim) {
  char a[24], b[24], *linha;
  size_t w, cap = (size_t)n + 64u;
  long k;
  int temTexto = 0;
  tempoSrt(ini, a, sizeof a); tempoSrt(fim, b, sizeof b);
  linha = malloc(cap);
  if (!linha) return 0;
  w = (size_t)snprintf(linha, cap, "\n%s --> %s\n", a, b);
  for (k = 0; k < n && w + 3 < cap; k++) {
    char c = (char)dados[k];
    if (c == '\r' || c == 0) continue;
    if (c == '\n') {
      if (!temTexto || linha[w - 1] == '\n') continue;
    } else if (c != ' ' && c != '\t') temTexto = 1;
    linha[w++] = c;
  }
  while (w && linha[w - 1] == '\n') w--;
  if (!temTexto) { free(linha); return 0; }
  linha[w++] = '\n'; linha[w] = 0;
  k = corpoAnexar(f, linha, w);
  free(linha);
  return (int)k;
}

static void tempoAss(double s, char *dst, size_t tam) {
  long cs; int h, m, sec;
  if (s < 0) s = 0;
  /* CENTESIMOS, como o formato ASS manda. Antes saiam milesimos ("31.660"), e o
   * libass le a fracao como centesimos SEMPRE: string2timecode faz
   * ms * 10. "0:14:31.660" virava 871 s + 6,60 s = 877,6 s (conferido com o
   * libass 0.17.5: Start 877600). Resultado: cada fala entrava 0 a 9,9 s
   * atrasada, conforme os milesimos, e as que ficavam com duracao negativa
   * nunca apareciam. Era o "fora de sincronia" e parte das "falas faltando".
   * O parser de legenda.c le "%lf" e aceita os dois formatos. O erro de
   * arredondamento fica abaixo de 5 ms, menos de um quadro. */
  cs = (long)llround(s * 100.0);
  h = (int)(cs / 360000L); cs -= (long)h * 360000L;
  m = (int)(cs / 6000L);   cs -= (long)m * 6000L;
  sec = (int)(cs / 100L);  cs -= (long)sec * 100L;
  snprintf(dst, tam, "%d:%02d:%02d.%02ld", h, m, sec, cs);
}

#define MKVASS_PEND_MAX 512
#define MKVASS_PEND_BYTES (16u << 20)

// PGS: guarda o bloco cru (RLE, dezenas de KB no maximo) para decodificar na
// entrega, na ordem de chegada. Sem BlockDuration o fim fica -1.
static int anexarImagem(Fio *f, const unsigned char *dados, long n, double ini, double fim) {
  struct PendImg *p;
  if (f->diagLog) {
    f->diag.packets++;
    if (n > 0) f->diag.payload_bytes += (uint64_t)n;
    f->diag.pending_drops++;
  }
  if (n <= 0 || f->nPend >= MKVASS_PEND_MAX || f->bytesPend + (size_t)n > MKVASS_PEND_BYTES) return 0;
  if (f->nPend == f->capPend) {
    int c = f->capPend ? f->capPend * 2 : 32;
    struct PendImg *g = realloc(f->pend, (size_t)c * sizeof *g);
    if (!g) return 0;
    f->pend = g; f->capPend = c;
  }
  p = &f->pend[f->nPend];
  p->b = malloc((size_t)n);
  if (!p->b) return 0;
  memcpy(p->b, dados, (size_t)n);
  p->n = n; p->ini = ini; p->fim = f->durCerta ? fim : -1.0;
  f->nPend++; f->bytesPend += (size_t)n;
  if (f->diagLog) f->diag.pending_drops--;
  return 1;
}

static void soltarPendentes(Fio *f) {
  int i;
  for (i = 0; i < f->nPend; i++) free(f->pend[i].b);
  f->nPend = 0; f->bytesPend = 0;
}

// Bloco "ReadOrder,Layer,Style,Name,MarginL,MarginR,MarginV,Effect,Text" ->
// "Dialogue: Layer,Start,End,Style,Name,MarginL,MarginR,MarginV,Effect,Text".
static int anexarEventoCru(Fio *f, const unsigned char *dados, long n,
                           double ini, double fim) {
  char a[24], b[24];
  char *linha;
  const char *p = (const char *)dados;
  long i = 0, layerIni, layerFim, k;
  size_t w, capacidade;
  if (f->imagem) return anexarImagem(f, dados, n, ini, fim);
  if (f->texto) return anexarTexto(f, dados, n, ini, fim);
  // Pula ReadOrder; guarda Layer.
  while (i < n && p[i] != ',') i++;
  if (i >= n) return 0;
  layerIni = ++i;
  while (i < n && p[i] != ',') i++;
  if (i >= n) return 0;
  layerFim = i++;
  tempoAss(ini, a, sizeof a); tempoAss(fim, b, sizeof b);
  /* O texto ASS e um campo sem limite pratico (desenhos vetoriais e algumas
   * falas de karaoke passam facilmente de 1 KiB). A versao antiga usava uma
   * linha[1024] e silenciosamente cortava o evento no meio de uma tag. */
  capacidade = (size_t)n + 64u;
  linha = malloc(capacidade);
  if (!linha) return 0;
  w = (size_t)snprintf(linha, capacidade, "Dialogue: %.*s,%s,%s,",
                       (int)(layerFim - layerIni), p + layerIni, a, b);
  // O resto (Style ate Text) vai como esta. Quebra de linha crua dentro do
  // bloco viraria fim de linha do corpo e partiria o evento em dois; a quebra
  // do ASS e \N e essa passa intacta.
  for (k = i; k < n && w + 2 < capacidade; k++) {
    char c = p[k];
    if (c == '\r' || c == '\n') c = ' ';
    linha[w++] = c;
  }
  linha[w++] = '\n'; linha[w] = 0;
  k = corpoAnexar(f, linha, w);
  free(linha);
  return (int)k;
}

// MKVCOMP_NADA is 0: a calloc'd Fio reads blocks as they are.
enum { MKVCOMP_NADA = 0, MKVCOMP_ZLIB, MKVCOMP_TIRA, MKVCOMP_OUTRA };
// One PGS display set inflates to a few MB at most; past this it is garbage.
#define MKVCOMP_MAX (16L << 20)

// zlib (or gzip) block -> new buffer, *saida bytes. NULL when it does not inflate.
static unsigned char *inflarBloco(const unsigned char *d, long n, long *saida) {
  z_stream z; unsigned char *out = NULL; long cap = n * 4 + 1024; int r;
  *saida = 0;
  if (n <= 0) return NULL;
  memset(&z, 0, sizeof z);
  if (inflateInit2(&z, 15 + 32) != Z_OK) return NULL;
  z.next_in = (unsigned char *)d; z.avail_in = (uInt)n;
  for (;;) {
    unsigned char *g;
    if (cap > MKVCOMP_MAX) cap = MKVCOMP_MAX;
    g = realloc(out, (size_t)cap);
    if (!g) break;
    out = g;
    z.next_out = out + z.total_out; z.avail_out = (uInt)(cap - (long)z.total_out);
    r = inflate(&z, Z_NO_FLUSH);
    if (r == Z_STREAM_END) { *saida = (long)z.total_out; inflateEnd(&z); return out; }
    if (r != Z_OK && r != Z_BUF_ERROR) break;
    if (z.avail_out) break;              // input ended before the stream did
    if (cap >= MKVCOMP_MAX) break;
    cap *= 2;
  }
  inflateEnd(&z); free(out);
  return NULL;
}

// Every block of the track passes here: undo the track's ContentEncoding.
static int anexarEvento(Fio *f, const unsigned char *dados, long n,
                        double ini, double fim) {
  unsigned char *b; long m; int r;
  if (f->comp == MKVCOMP_NADA) return anexarEventoCru(f, dados, n, ini, fim);
  if (f->comp == MKVCOMP_TIRA) {
    if (n < 0 || n > LONG_MAX - f->compPreN || !(b = malloc((size_t)(n + f->compPreN)))) return 0;
    memcpy(b, f->compPre, (size_t)f->compPreN); memcpy(b + f->compPreN, dados, (size_t)n);
    m = n + f->compPreN;
  } else if (!(b = inflarBloco(dados, n, &m))) {
    if (f->compFalhas++ < 3) { printf("[mkvass] faixa %d: bloco %ld bytes nao descomprimiu (zlib)\n", f->faixa, n); fflush(stdout); }
    return 0;
  }
  r = anexarEventoCru(f, b, m, ini, fim);
  free(b);
  return r;
}

// ContentEncodings of a TrackEntry. Returns the MKVCOMP_* of the frames and
// fills the stripped header; *escopoPriv: CodecPrivate is compressed too.
static int lerCodificacao(const unsigned char *d, long n, unsigned char *pre, int *preN,
                          int *escopoPriv, int *cifrado) {
  Iter it = { d, n, 0 }; unsigned long id; const unsigned char *e; long t;
  int comp = MKVCOMP_NADA;
  *preN = 0; *escopoPriv = 0; *cifrado = 0;
  while (proximo(&it, &id, &e, &t)) {
    Iter j = { e, t, 0 }; unsigned long fid; const unsigned char *fd; long ft;
    long escopo = 1, tipo = 0, algo = 0;
    const unsigned char *cfg = NULL; long cfgN = 0; int temComp = 0;
    if (id != 0x6240) continue;
    while (proximo(&j, &fid, &fd, &ft)) {
      if (fid == 0x5032) escopo = (long)lerUint(fd, ft);
      else if (fid == 0x5033) tipo = (long)lerUint(fd, ft);
      else if (fid == 0x5035) *cifrado = 1;
      else if (fid == 0x5034) {
        Iter k = { fd, ft, 0 }; unsigned long cid; const unsigned char *cd; long ct;
        temComp = 1;
        while (proximo(&k, &cid, &cd, &ct)) {
          if (cid == 0x4254) algo = (long)lerUint(cd, ct);
          else if (cid == 0x4255) { cfg = cd; cfgN = ct; }
        }
      }
    }
    if (tipo == 1) { *cifrado = 1; continue; }
    if (!temComp && tipo != 0) continue;
    if (escopo & 2) *escopoPriv = 1;
    if (!(escopo & 1)) continue;
    if (algo == 0) comp = MKVCOMP_ZLIB;
    else if (algo == 3 && cfgN >= 0 && cfgN <= 256) {
      comp = MKVCOMP_TIRA;
      if (cfgN) memcpy(pre, cfg, (size_t)cfgN);
      *preN = (int)cfgN;
    } else comp = MKVCOMP_OUTRA;
  }
  return comp;
}

// --- sidecar -----------------------------------------------------------------

// FNV-1a de 64 bits da URL: o nome do sidecar. Nao e criptografico e nao
// precisa ser — colisao aqui custa uma legenda errada num arquivo que a pessoa
// ainda pode trocar na folha.
static void nomeSidecar(const char *url, int faixa, char *dst, size_t tam) {
  unsigned long long h = 1469598103934665603ULL;
  const unsigned char *p = (const unsigned char *)url;
  while (*p) { h ^= *p++; h *= 1099511628211ULL; }
  // A faixa entra no nome: um MKV com duas legendas ASS (normal e "signs")
  // tem dois sidecars, e o da faixa errada nao pode responder pela outra.
  snprintf(dst, tam, "mkvass-%016llx-%d.ass", h, faixa);
}

// v3: os tempos passaram a centesimos (ver tempoAss). Sidecars v2 guardam
// milesimos, que o libass le errado — sao descartados e colhidos de novo.
// v4 (#384): o "completo-v3" podia ser um corpo TRUNCADO nos 8000 primeiros
// pontos do indice (a abertura do anime e mais nada), gravado como completo.
// O completo passa a ser gravado como v4. Um v3 ainda vale quando tem menos
// eventos do que o teto antigo deixaria num truncado (sidecarCompleto): sao as
// faixas normais, que nao precisam ser colhidas de novo. O parcial nao muda de
// versao: ele leva um bit por ponto, e um parcial feito com o indice cortado
// tem 8000 bits para um indice que agora e maior — restaurarParcial o ignora.
#define MARCA_COMPLETO    "; mkvass-estado: completo-v4\n"
#define MARCA_COMPLETO_V3 "; mkvass-estado: completo-v3\n"
#define MARCA_V3_EVENTOS  7000
#define MARCA_PARCIAL  "; mkvass-estado: parcial-v3 "
#if ASS_NOVO
/* TPK: o teto de 32 arquivos cortava fontes de fansub (Kaguya: 32 de ~40, e
 * Kozuka/Lato/PWFicelles caiam em ArialMT). A marca nova invalida os caches
 * gravados com o corte. */
#define MARCA_FONTES   "NVASS-FONTES-2\n"
#else
#define MARCA_FONTES   "NVASS-FONTES-1\n"
#endif

static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static size_t b64_tamanho(size_t n) { return ((n + 2u) / 3u) * 4u; }

static void b64_codificar(char *dst, const unsigned char *src, size_t n) {
  size_t i = 0, o = 0;
  while (i < n) {
    size_t resto = n - i;
    unsigned a = src[i++], b = resto > 1u ? src[i++] : 0, c = resto > 2u ? src[i++] : 0;
    dst[o++] = B64[a >> 2]; dst[o++] = B64[((a & 3u) << 4) | (b >> 4)];
    dst[o++] = resto > 1u ? B64[((b & 15u) << 2) | (c >> 6)] : '=';
    dst[o++] = resto > 2u ? B64[c & 63u] : '=';
  }
  dst[o] = 0;
}

static int b64_valor(unsigned char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

static unsigned char *b64_decodificar(const char *src, size_t n, size_t *tam) {
  unsigned char *dst; size_t i, o = 0;
  if (!src || !tam || n % 4u || n > 24u * 1024u * 1024u) return NULL;
  dst = malloc(n / 4u * 3u + 1u);
  if (!dst) return NULL;
  for (i = 0; i < n; i += 4u) {
    int a = b64_valor((unsigned char)src[i]), b = b64_valor((unsigned char)src[i + 1]);
    int c = src[i + 2] == '=' ? 0 : b64_valor((unsigned char)src[i + 2]);
    int d = src[i + 3] == '=' ? 0 : b64_valor((unsigned char)src[i + 3]);
    if (a < 0 || b < 0 || c < 0 || d < 0 ||
        (src[i + 2] == '=' && src[i + 3] != '=') ||
        ((src[i + 2] == '=' || src[i + 3] == '=') && i + 4u != n)) {
      free(dst); return NULL;
    }
    dst[o++] = (unsigned char)((a << 2) | (b >> 4));
    if (src[i + 2] != '=') dst[o++] = (unsigned char)((b << 4) | (c >> 2));
    if (src[i + 3] != '=') dst[o++] = (unsigned char)((c << 6) | d);
  }
  *tam = o;
  return dst;
}

// Corpo de um sidecar COMPLETO em que se pode confiar, ou NULL (parcial,
// outra versao, ou o "completo" truncado da 2.0.2 — ver MARCA_COMPLETO).
static const char *sidecarCompleto(const char *sc) {
  const char *corpo, *p; int n = 0;
  if (!sc) return NULL;
  if (!strncmp(sc, MARCA_COMPLETO, strlen(MARCA_COMPLETO))) return sc + strlen(MARCA_COMPLETO);
  if (strncmp(sc, MARCA_COMPLETO_V3, strlen(MARCA_COMPLETO_V3))) return NULL;
  corpo = sc + strlen(MARCA_COMPLETO_V3);
  // Um truncado tem os 8000 pontos do teto antigo (menos os desistidos, que
  // sao raros): na duvida, colhe de novo — custa uma colheita, uma vez.
  for (p = corpo; n < MARCA_V3_EVENTOS && (p = strstr(p, "\nDialogue: ")) != NULL; p += 11) n++;
  for (p = corpo; n < MARCA_V3_EVENTOS && (p = strstr(p, " --> ")) != NULL; p += 5) n++;
  if (n >= MARCA_V3_EVENTOS) {
    printf("[mkvass] sidecar completo antigo com %d+ eventos: pode estar cortado no teto de 8000, "
           "a faixa e colhida de novo\n", n);
    fflush(stdout);
    return NULL;
  }
  return corpo;
}

static const char *linhaCache(const char **p, size_t *n) {
  const char *ini = *p, *fim = strchr(ini, '\n');
  if (!fim) return NULL;
  *n = (size_t)(fim - ini); *p = fim + 1;
  return ini;
}

// Somente workers: serializa o par corpo/fontes entre donos independentes.
// Nenhum Range, renderer ou lock da UI e chamado dentro desta trava.
static pthread_mutex_t cacheTrava = PTHREAD_MUTEX_INITIALIZER;

/* The attached fonts of the last file, in memory (log 12, owner 23/11/2026).
 * A second pick on the same file (another track, or the same one again)
 * downloaded the fonts again and loaded its document twice: once before the
 * fonts (Arial) and once after, 300-500 ms of frozen app each. With the fonts
 * already here, the first delivery has them: one load. One file at a time
 * (cleared by the next file), at most MKVASS_MEMFONTES_MAX. Under cacheTrava. */
#ifndef MKVASS_MEMFONTES_MAX
#define MKVASS_MEMFONTES_MAX (32L * 1024 * 1024)
#endif
static struct { unsigned long long chave; FonteMkv *f; int n; long bytes; } memFontes;
static unsigned long long chaveArquivo(const char *url) {
  unsigned long long h = 1469598103934665603ULL;
  const unsigned char *p = (const unsigned char *)(url ? url : "");
  while (*p) { h ^= *p++; h *= 1099511628211ULL; }
  return h ? h : 1;
}
static void memFontesSoltar_locked(void) {
  for (int i = 0; i < memFontes.n; i++) { free(memFontes.f[i].nome); free(memFontes.f[i].dados); }
  free(memFontes.f); memFontes.f = NULL; memFontes.n = 0; memFontes.bytes = 0; memFontes.chave = 0;
}
/* Keeps a copy of `f`'s fonts for its file. */
static void memFontesGuardar(const Fio *f, const char *url) {
  long tot = 0; int i;
  FonteMkv *c;
  if (!f->fontesCompletas || f->nFontes <= 0) return;
  for (i = 0; i < f->nFontes; i++) tot += f->fontes[i].tam;
  if (tot > MKVASS_MEMFONTES_MAX) return;
  c = calloc((size_t)f->nFontes, sizeof *c);
  if (!c) return;
  for (i = 0; i < f->nFontes; i++) {
    c[i].nome = strdup(f->fontes[i].nome); c[i].dados = malloc((size_t)f->fontes[i].tam); c[i].tam = f->fontes[i].tam;
    if (!c[i].nome || !c[i].dados) {
      for (int k = 0; k <= i; k++) { free(c[k].nome); free(c[k].dados); }
      free(c); return;
    }
    memcpy(c[i].dados, f->fontes[i].dados, (size_t)f->fontes[i].tam);
  }
  pthread_mutex_lock(&cacheTrava);
  memFontesSoltar_locked();
  memFontes.chave = chaveArquivo(url); memFontes.f = c; memFontes.n = f->nFontes; memFontes.bytes = tot;
  pthread_mutex_unlock(&cacheTrava);
}
/* 1 = `f` got the fonts of its file from memory (no download). */
static int memFontesPegar(Fio *f, const char *url) {
  int ok = 0, i;
  pthread_mutex_lock(&cacheTrava);
  if (memFontes.n > 0 && memFontes.chave == chaveArquivo(url)) {
    FonteMkv *c = calloc((size_t)memFontes.n, sizeof *c);
    if (c) {
      for (i = 0; i < memFontes.n; i++) {
        c[i].nome = strdup(memFontes.f[i].nome); c[i].dados = malloc((size_t)memFontes.f[i].tam); c[i].tam = memFontes.f[i].tam;
        if (!c[i].nome || !c[i].dados) break;
        memcpy(c[i].dados, memFontes.f[i].dados, (size_t)c[i].tam);
      }
      if (i == memFontes.n) {
        liberarFontes(f);
        f->fontes = c; f->nFontes = memFontes.n; ok = 1;
      } else { for (int k = 0; k <= i && k < memFontes.n; k++) { free(c[k].nome); free(c[k].dados); } free(c); }
    }
  }
  pthread_mutex_unlock(&cacheTrava);
  return ok;
}

static int lerFontesSidecar(Fio *f) {
  char *cache = dados_ler(f->sidecarFontes);
  const char *p; size_t linhaN, cacheN; long count, i, total = 0;
  if (!cache) return 0;
  cacheN = strlen(cache);
  if (cacheN > 24u * 1024u * 1024u || strncmp(cache, MARCA_FONTES, strlen(MARCA_FONTES))) {
    free(cache); return 0;
  }
  p = cache + strlen(MARCA_FONTES);
  { const char *l = linhaCache(&p, &linhaN); char tmp[16];
    if (!l || !linhaN || linhaN >= sizeof tmp) { free(cache); return 0; }
    memcpy(tmp, l, linhaN); tmp[linhaN] = 0; count = strtol(tmp, NULL, 10);
    if (count < 0 || count > MKVASS_FONTES_MAX) { free(cache); return 0; } }
  liberarFontes(f);
  for (i = 0; i < count; i++) {
    size_t nome64N = 0, nomeN = 0;
    const char *nome64 = linhaCache(&p, &nome64N);
    unsigned char *nome = nome64 ? b64_decodificar(nome64, nome64N, &nomeN) : NULL;
    const char *dados64; size_t dados64N, dadosN = 0;
    unsigned char *dados;
    FonteMkv *nv;
    if (!nome || nomeN == 0 || nomeN >= 256 || memchr(nome, 0, nomeN)) { free(nome); goto falha; }
    dados64 = linhaCache(&p, &dados64N);
    dados = dados64 ? b64_decodificar(dados64, dados64N, &dadosN) : NULL;
    if (!dados || dadosN == 0 || dadosN > MKVASS_CORPO_MAX || total > MKVASS_CORPO_MAX - (long)dadosN) {
      free(nome); free(dados); goto falha;
    }
    nv = realloc(f->fontes, (size_t)(f->nFontes + 1) * sizeof *nv);
    if (!nv) { free(nome); free(dados); goto falha; }
    f->fontes = nv;
    f->fontes[f->nFontes].nome = malloc(nomeN + 1u);
    if (!f->fontes[f->nFontes].nome) { free(nome); free(dados); goto falha; }
    memcpy(f->fontes[f->nFontes].nome, nome, nomeN); f->fontes[f->nFontes].nome[nomeN] = 0;
    f->fontes[f->nFontes].dados = dados; f->fontes[f->nFontes].tam = (long)dadosN;
    f->nFontes++; total += (long)dadosN;
    free(nome);
  }
  if (p != cache + cacheN) goto falha;
  f->fontesCompletas = 1;
  free(cache); return 1;
falha:
  liberarFontes(f); free(cache); return 0;
}

static char *lerSidecar(Fio *f, int *fontesConfirmadas) {
  char *corpo;
  pthread_mutex_lock(&cacheTrava);
  corpo = dados_ler(f->sidecar);
  *fontesConfirmadas = sidecarCompleto(corpo) && lerFontesSidecar(f);
  pthread_mutex_unlock(&cacheTrava);
  return corpo;
}

// Uma limpeza tardia nao rebaixa um cache completo, validado pelo mesmo
// leitor de fontes da abertura. Nao troca as fontes ja colhidas por `f`.
// Quem chama segura cacheTrava.
static int cacheCompleto(Fio *f) {
  char *corpo = dados_ler(f->sidecar);
  int ok = 0;
  if (sidecarCompleto(corpo)) {
    Fio prova = {0};
    snprintf(prova.sidecarFontes, sizeof prova.sidecarFontes, "%s", f->sidecarFontes);
    ok = lerFontesSidecar(&prova);
    liberarFontes(&prova);
  }
  free(corpo);
  return ok;
}

// Quem chama segura cacheTrava durante o par fontes/corpo.
static int gravarFontesSidecar(Fio *f) {
  size_t cap = strlen(MARCA_FONTES) + 8u, usado;
  char *cache, *p;
  int i, ok;
  if (!f->fontesCompletas || f->nFontes < 0 || f->nFontes > MKVASS_FONTES_MAX) return 0;
  for (i = 0; i < f->nFontes; i++) {
    size_t nn = strlen(f->fontes[i].nome), dn = (size_t)f->fontes[i].tam;
    if (nn > 255 || dn == 0 || dn > MKVASS_CORPO_MAX) return 0;
    cap += b64_tamanho(nn) + b64_tamanho(dn) + 2u;
  }
  if (cap > 24u * 1024u * 1024u) return 0;
  cache = malloc(cap + 1u); if (!cache) return 0;
  p = cache; usado = strlen(MARCA_FONTES); memcpy(p, MARCA_FONTES, usado); p += usado;
  p += sprintf(p, "%d\n", f->nFontes);
  for (i = 0; i < f->nFontes; i++) {
    size_t nn = strlen(f->fontes[i].nome), dn = (size_t)f->fontes[i].tam;
    b64_codificar(p, (const unsigned char *)f->fontes[i].nome, nn); p += b64_tamanho(nn); *p++ = '\n';
    b64_codificar(p, f->fontes[i].dados, dn); p += b64_tamanho(dn); *p++ = '\n';
  }
  *p = 0;
  ok = dados_gravar_leve(f->sidecarFontes, cache);
  free(cache); return ok;
}

// Grava o corpo com a marca de estado na PRIMEIRA linha (';' e comentario em
// ASS, e antes de qualquer secao o parser de legenda.c ignora a linha). No
// parcial a marca leva um bit por CuePoint, na ordem do indice: e o que deixa
// a proxima abertura continuar de onde parou em vez de recomecar.
static void gravarSidecar(Fio *f, int completo, int saindo) {
  char *tudo; size_t n, i; int gravou = 0;
  if (!f->corpo || !f->corpoTam || !f->sidecar[0]) return;
  n = f->corpoTam + 64 + (completo ? 0 : (size_t)f->nPontos);
  tudo = malloc(n + 1);
  if (!tudo) return;
  if (completo) strcpy(tudo, MARCA_COMPLETO);
  else {
    // Escreve pelo ponteiro: strcat por bit relia a marca inteira a cada um, e
    // com o indice cobrindo a faixa toda (#384) isso virou dezenas de milhares.
    char *w;
    strcpy(tudo, MARCA_PARCIAL);
    w = tudo + strlen(tudo);
    for (i = 0; i < (size_t)f->nPontos; i++) *w++ = f->pontos[i].colhido == 1 ? '1' : '0';
    *w++ = '\n'; *w = 0;
  }
  memcpy(tudo + strlen(tudo), f->corpo, f->corpoTam + 1);
  // Dentro de um dono, o novo fio espera o anterior terminar. Entre donos,
  // a transacao de cache protege os .tmp e mantem corpo/fontes da mesma
  // escrita. A UI nao segura nem espera esta trava ao cancelar o preparo.
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  int atual = f->g == estadoDoFio(f)->geracao || saindo;
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  if (atual) {
    pthread_mutex_lock(&cacheTrava);
    if (!completo && cacheCompleto(f)) {
      // Preserva um completo que outro dono terminou antes desta limpeza.
    } else if (completo && !gravarFontesSidecar(f)) {
      fprintf(stderr, "[mkvass] cache completo adiado: fontes Matroska nao foram confirmadas\n");
    } else {
      gravou = dados_gravar_leve(f->sidecar, tudo);
    }
    pthread_mutex_unlock(&cacheTrava);
  }
  free(tudo);
  if (!gravou) return;
  printf("[mkvass] sidecar %s gravado (%s, %d/%d blocos, %zu bytes)\n",
         f->sidecar, completo ? "completo" : "parcial", f->nColhidos, f->nPontos,
         f->corpoTam);
  fflush(stdout);
}

// --- cabecalho: SeekHead, Info, Tracks ---------------------------------------

static void lerSeekHead(Fio *f, const unsigned char *p, long n) {
  Iter it = { p, n, 0 }; unsigned long id; const unsigned char *d; long t;
  while (proximo(&it, &id, &d, &t)) {
    if (id != ID_SEEK) continue;
    { Iter j = { d, t, 0 }; unsigned long sid; const unsigned char *sd; long st;
      unsigned long alvo = 0; Off pos = -1;
      while (proximo(&j, &sid, &sd, &st)) {
        if (sid == ID_SEEKID)  alvo = lerUint(sd, st);
        if (sid == ID_SEEKPOS) pos  = lerPos(sd, st);
      }
      if (pos < 0 || pos > LLONG_MAX - f->segIni) continue;
      if (alvo == ID_TRACKS)      f->posTracks = f->segIni + pos;
      if (alvo == ID_CUES)        f->posCues = f->segIni + pos;
      if (alvo == ID_INFO)        f->posInfo = f->segIni + pos;
      if (alvo == ID_ATTACHMENTS) f->posAttachments = f->segIni + pos;
      if (alvo == ID_SEEKHEAD)    f->posSeek2 = f->segIni + pos; }
  }
}

// Float EBML (4 ou 8 bytes, big-endian). Leitura propria de 64 bits: lerUint
// devolve unsigned long, que no ARM de 32 bits do webOS nao guarda 8 bytes.
static double lerFloat(const unsigned char *p, long n) {
  if (n == 4) { union { unsigned int u; float f; } v; v.u = (unsigned int)lerUint(p, 4); return v.f; }
  if (n == 8) { union { unsigned long long u; double d; } v; long i; v.u = 0;
                for (i = 0; i < 8; i++) v.u = (v.u << 8) | p[i]; return v.d; }
  return 0.0;
}

#define ID_DURATION 0x4489UL

static void lerInfo(Fio *f, const unsigned char *p, long n) {
  Iter it = { p, n, 0 }; unsigned long id; const unsigned char *d; long t;
  double dur = 0.0;
  while (proximo(&it, &id, &d, &t)) {
    if (id == ID_TSSCALE) { unsigned long v = lerUint(d, t); if (v) f->escala = v; }
    else if (id == ID_DURATION) dur = lerFloat(d, t);
  }
  // Duration e em unidades de TimestampScale; a escala pode vir depois dela
  // no mesmo Info, por isso a conversao e feita ao fim.
  if (dur > 0.0) f->varreDur = dur * (double)f->escala / 1e9;
}

#define ID_LANGUAGE    0x22B59CUL
#define ID_LANG_BCP47  0x22B59DUL

// PRE-BUSCA: a faixa ainda nao foi escolhida (f->faixa == 0). Junta o idioma
// de cada legenda do arquivo, na ordem das TrackEntry (o ordinal que a TV e o
// faixas.c usam), e pergunta ao player qual colher. A escolhida vira pedido
// por ordinal, e lerTracks segue como se faixas.c tivesse pedido.
// Devolve 0 escolheu; -1 nada a colher (sem legenda, nada casou).
static int escolherNoCabecalho(Fio *f, const unsigned char *p, long n) {
  Iter it = { p, n, 0 }; unsigned long id; const unsigned char *d; long t;
  char idiomas[MKVASS_MAX_LEGENDAS][16];
  const char *vetor[MKVASS_MAX_LEGENDAS];
  unsigned char sinais[MKVASS_MAX_LEGENDAS];
  int nLeg = 0, ord;
  while (proximo(&it, &id, &d, &t) && nLeg < MKVASS_MAX_LEGENDAS) {
    Iter j = { d, t, 0 }; unsigned long fid; const unsigned char *fd; long ft;
    int tipo = 0; char lang[16] = "", bcp[16] = "", nome[128] = "";
    if (id != ID_TRACKENTRY) continue;
    while (proximo(&j, &fid, &fd, &ft)) {
      if (fid == ID_TRACKTYPE) tipo = (int)lerUint(fd, ft);
      else if (fid == ID_LANGUAGE || fid == ID_LANG_BCP47) {
        char *dst = fid == ID_LANGUAGE ? lang : bcp;
        size_t z = (size_t)ft < 15 ? (size_t)ft : 15;
        memcpy(dst, fd, z); dst[z] = 0;
      } else if (fid == 0x536E) { size_t z = (size_t)ft < sizeof nome - 1 ? (size_t)ft : sizeof nome - 1; memcpy(nome, fd, z); nome[z] = 0; }
    }
    if (tipo != 17) continue;
    // Sem Language o padrao do Matroska e "eng" — o mesmo que mkv.c le.
    snprintf(idiomas[nLeg], sizeof idiomas[nLeg], "%s", bcp[0] ? bcp : lang[0] ? lang : "eng");
    vetor[nLeg] = idiomas[nLeg];
    sinais[nLeg] = (unsigned char)asssinais_nome(nome);
    nLeg++;
  }
  ord = nLeg && f->escolherCom
      ? f->escolherCom(vetor, nLeg, f->contextoEscolha)
      : nLeg && f->escolher ? f->escolher(vetor, nLeg) : -1;
  if (ord < 0 || ord >= nLeg) {
    printf("[mkvass] pre-busca: %d legenda(s) no arquivo, nenhuma no idioma preferido\n", nLeg);
    fflush(stdout);
    return -1;
  }
  /* The chooser only sees languages: it took a Signs & Songs track while the
   * same language has a Full/Dialogue one (logs 13/15: the prefetch read the
   * Signs & Songs track's header, Cues and fonts, then the dialogue track was
   * picked). The dialogue track first; the Signs & Songs one is read as data
   * only, from the relay (asssinais.h). */
  if (sinais[ord]) {
    int k;
    for (k = 0; k < nLeg; k++)
      if (!sinais[k] && !strcasecmp(idiomas[k], idiomas[ord])) {
        printf("[mkvass] pre-busca: ordinal %d is Signs & Songs; taking the %s dialogue track (ordinal %d)\n",
               ord, idiomas[ord], k);
        ord = k; break;
      }
  }
  f->ordinal = ord;
  f->faixa = -ord - 1;
  printf("[mkvass] pre-busca: legenda de ordinal %d (%s) escolhida no cabecalho, de %d\n",
         ord, idiomas[ord], nLeg);
  fflush(stdout);
  return 0;
}

// Soltar o player de uma pre-busca de TEXTO: a TV ja desenha a faixa nativa
// desde o primeiro quadro (faixas.c overlayAssumir, "TV enquanto aguarda
// texto"), os cues do app chegam em segundo plano e o handoff acontece no
// PROGRESSO de faixas.c. Nao ha por que segurar o video ate MKVASS_PREBUSCA_MS.
static void prebuscaTextoSoltar(Fio *f);


// Bound temporary PGS restoration and stored header prefixes to 8 MiB.
#define PGS_BLOCO_MAX (8u << 20)

// ContentEncodings (0x6D80) of a PGS track: one frame-scoped compression only.
// 0 = understood (f->pgsCodif set), -1 = anything the decoder could not read.
static int lerCodificacaoPgs(Fio *f, const unsigned char *d, long n) {
  Iter a; unsigned long id; const unsigned char *v; long t; int vistos = 0;
  a.p = d; a.n = n; a.o = 0;
  f->pgsCodif = 0; f->pgsTiraN = 0;
  while (a.o < a.n) {
    if (!proximo(&a, &id, &v, &t)) return -1;
    Iter b; unsigned long id2; const unsigned char *v2; long t2;
    unsigned long escopo = 1; int temComp = 0;
    unsigned long algo = 0; const unsigned char *cfg = NULL; long cfgN = 0;
    if (id != 0x6240) continue;
    if (++vistos > 1) return -1;
    b.p = v; b.n = t; b.o = 0;
    while (b.o < b.n) {
      if (!proximo(&b, &id2, &v2, &t2)) return -1;
      if (id2 == 0x5032) {
        if (t2 < 1 || t2 > 8) return -1;
        escopo = (unsigned long)lerUint(v2, t2);
      }
      else if (id2 == 0x5035) return -1;   // encrypted
      else if (id2 == 0x5034) {
        Iter c; unsigned long id3; const unsigned char *v3; long t3;
        temComp = 1;
        c.p = v2; c.n = t2; c.o = 0;
        while (c.o < c.n) {
          if (!proximo(&c, &id3, &v3, &t3)) return -1;
          if (id3 == 0x4254) {
            if (t3 < 1 || t3 > 8) return -1;
            algo = (unsigned long)lerUint(v3, t3);
          }
          else if (id3 == 0x4255) { cfg = v3; cfgN = t3; }
        }
      }
    }
    if (!temComp || !(escopo & 1)) continue;
    if (algo == 0) f->pgsCodif = 1;
    else if (algo == 3 && cfgN >= 0 && (size_t)cfgN <= PGS_BLOCO_MAX) {
      if (cfgN) {
        f->pgsTira = malloc((size_t)cfgN);
        if (!f->pgsTira) return -1;
        memcpy(f->pgsTira, cfg, (size_t)cfgN);
      }
      f->pgsCodif = 2; f->pgsTiraN = (size_t)cfgN;
    } else return -1;
  }
  return 0;
}

/* SIGNS & SONGS (asssinais.h): with the chosen ASS track known, read every
 * TrackEntry again for the track names. The partner: an ASS track named
 * Signs & Songs, of the chosen track's language if there is one. */
static void sinaisDoArquivo(Fio *f, const unsigned char *p, long n) {
  Iter it = { p, n, 0 }; unsigned long id; const unsigned char *d; long t;
  struct { int numero, ass, sinais; char lang[16]; } v[64];
  int nv = 0, i, meu = -1, par = 0, parLang = 0;
  while (proximo(&it, &id, &d, &t) && nv < 64) {
    Iter j; unsigned long fid; const unsigned char *fd; long ft;
    char nome[128] = "";
    if (id != ID_TRACKENTRY) continue;
    memset(&v[nv], 0, sizeof v[nv]);
    j.p = d; j.n = t; j.o = 0;
    while (proximo(&j, &fid, &fd, &ft)) {
      if (fid == ID_TRACKNUMBER) v[nv].numero = (int)lerUint(fd, ft);
      else if (fid == ID_CODECID)
        v[nv].ass = ft >= 10 && (!strncmp((const char *)fd, "S_TEXT/ASS", 10) || !strncmp((const char *)fd, "S_TEXT/SSA", 10));
      else if (fid == 0x536E) { size_t k = (size_t)ft < sizeof nome - 1 ? (size_t)ft : sizeof nome - 1; memcpy(nome, fd, k); nome[k] = 0; }
      else if ((fid == 0x22B59C || fid == 0x22B59D) && !v[nv].lang[0]) {
        size_t k = (size_t)ft < sizeof v[nv].lang - 1 ? (size_t)ft : sizeof v[nv].lang - 1;
        memcpy(v[nv].lang, fd, k); v[nv].lang[k] = 0;
        { char *h = strchr(v[nv].lang, '-'); if (h) *h = 0; }   // en-US -> en
      }
    }
    v[nv].sinais = asssinais_nome(nome);
    if (v[nv].numero == f->faixa) meu = nv;
    nv++;
  }
  f->trilhaSinais = meu >= 0 && v[meu].sinais;
  f->faixaSinais = 0;
  if (meu < 0 || f->trilhaSinais) return;
  for (i = 0; i < nv; i++) {
    int mesma;
    if (i == meu || !v[i].ass || !v[i].sinais) continue;
    mesma = v[i].lang[0] && !strcasecmp(v[i].lang, v[meu].lang);
    if (!par || (mesma && !parLang)) { par = v[i].numero; parLang = mesma; }
  }
  f->faixaSinais = par;
}

// Devolve: 1 achou a faixa e e ASS (ou texto simples aceito); 0 nao achou;
// -1 achou e nao serve.
static int lerTracks(Fio *f, const unsigned char *p, long n) {
  Iter it = { p, n, 0 }; unsigned long id; const unsigned char *d; long t;
  int ordinalLeg = 0;
  if (f->faixa == 0 && escolherNoCabecalho(f, p, n) < 0) return -1;
  while (proximo(&it, &id, &d, &t)) {
    Iter j; unsigned long fid; const unsigned char *fd; long ft;
    int numero = 0, tipo = 0, ehAss = 0, ehTexto = 0, ehPgs = 0, refInvalida = 0; const unsigned char *priv = NULL; long privN = 0;
    const unsigned char *codif = NULL; long codifN = 0;   // PGS: restored per frame (pgs_mkv_restore.h)
    const unsigned char *enc = NULL; long encN = 0; int privComprimido = 0;
    if (id != ID_TRACKENTRY) continue;
    j.p = d; j.n = t; j.o = 0;
    while (proximo(&j, &fid, &fd, &ft)) {
      if (fid == ID_TRACKNUMBER) numero = (int)lerUint(fd, ft);
      else if (fid == ID_TRACKTYPE) tipo = (int)lerUint(fd, ft);
      else if (fid == ID_CODECID) {
        ehAss = ft >= 10 && (!strncmp((const char *)fd, "S_TEXT/ASS", 10) ||
                             !strncmp((const char *)fd, "S_TEXT/SSA", 10));
        ehTexto = (ft == 11 && !memcmp(fd, "S_TEXT/UTF8", 11)) ||
                  (ft == 13 && !memcmp(fd, "S_TEXT/WEBVTT", 13));
        ehPgs = ft == 10 && !memcmp(fd, "S_HDMV/PGS", 10);
      }
      else if (fid == ID_CODECPRIV) { priv = fd; privN = ft; }
      else if (fid == 0x55AA && lerUint(fd, ft)) refInvalida = 1;
      else if (fid == 0x6D80) { refInvalida = 1; codif = enc = fd; codifN = encN = ft; }
      else if (fid == 0x536E) {
        char nome[96]; size_t k = (size_t)ft < sizeof nome - 1 ? (size_t)ft : sizeof nome - 1;
        memcpy(nome, fd, k); nome[k] = 0;
        for (size_t x = 0; x < k; x++) if (nome[x] >= 'A' && nome[x] <= 'Z') nome[x] += 'a' - 'A';
        if (strstr(nome, "forced") || strstr(nome, "sign") || strstr(nome, "song") ||
            strstr(nome, "letreiro") || strstr(nome, "forzad") || strstr(nome, "forc") ||
            strstr(nome, "comment") || strstr(nome, "coment")) refInvalida = 1;
      }
    }
    if (f->faixa < 0) {
      if (tipo != 17 || ordinalLeg++ != -f->faixa - 1) continue;
      f->faixa = numero;
    } else if (numero != f->faixa) continue;
    f->refInvalida = refInvalida;
    f->comp = MKVCOMP_NADA; f->compPreN = 0; f->compFalhas = 0; f->pgsFalhas = 0;
    if (enc && !ehPgs) {   // PGS: lerCodificacaoPgs below, restored per frame
      int escopoPriv = 0, cifrado = 0;
      f->comp = lerCodificacao(enc, encN, f->compPre, &f->compPreN, &escopoPriv, &cifrado);
      printf("[mkvass] faixa %d: ContentEncoding %s%s%s\n", f->faixa,
             f->comp == MKVCOMP_ZLIB ? "zlib" : f->comp == MKVCOMP_TIRA ? "header stripping" :
             f->comp == MKVCOMP_OUTRA ? "algoritmo desconhecido" : "nenhum nos blocos",
             escopoPriv ? ", CodecPrivate tambem" : "", cifrado ? ", CIFRADA" : "");
      fflush(stdout);
      if (cifrado || f->comp == MKVCOMP_OUTRA) return -1;
      privComprimido = escopoPriv;
    }
    // #421: o mesmo SubRip das externas, inclusive na pre-busca.
    if (!ehAss && ehTexto && aceitaTexto) {
      f->texto = 1;
      f->corpoTam = 0;
      if (!corpoAnexar(f, "", 0)) return -1;
      if (f->prebusca) prebuscaTextoSoltar(f);
      printf("[mkvass] faixa %d e texto simples (SubRip pelo overlay do app)\n", f->faixa);
      fflush(stdout);
      return 1;
    }
    if (ehPgs && aceitaImagem) {
      if (codif && lerCodificacaoPgs(f, codif, codifN) < 0) {
        printf("[mkvass] faixa %d: PGS com ContentEncoding sem suporte\n", f->faixa);
        fflush(stdout);
        return -1;
      }
      f->pgs = pgs_novo();
      if (!f->pgs) return -1;
      f->texto = f->imagem = 1;
      f->corpoTam = 0;
      if (!corpoAnexar(f, "", 0)) return -1;
      if (f->prebusca) prebuscaTextoSoltar(f);
      printf("[mkvass] faixa %d e PGS (bitmap decodificado pelo app)\n", f->faixa);
      fflush(stdout);
      return 1;
    }
    if (!ehAss || !priv) return -1;
#ifdef NV_TPK
    // #709: o teto de 2 pedidos vale so para a faixa ASS (anime no Tizen 6);
    // texto/PGS e as outras geracoes seguem com MKVASS_PARALELOS.
    // A libnuvio.so e compartilhada pelos pacotes 60/65/8/9 e o TPK40 herda os
    // mesmos objetos: a decisao e em tempo de execucao, pela versao da Tizen.
    // So a 6.0 exata: "6.5" tambem vira 6 por atoi e o TPK65 perderia um pedido.
    if (video_tpk_tizen_maior() == 6 && video_tpk_tizen_menor() == 0 &&
        f->paralelos > MKVASS_PARALELOS_TPK60)
      f->paralelos = MKVASS_PARALELOS_TPK60;
#endif
    // CodecPrivate inside the ContentEncoding scope (ASS header compressed).
    if (privComprimido) {
      unsigned char *b = NULL; long m = 0; int r;
      if (f->comp == MKVCOMP_ZLIB) b = inflarBloco(priv, privN, &m);
      else if (f->comp == MKVCOMP_TIRA && (b = malloc((size_t)(privN + f->compPreN)))) {
        memcpy(b, f->compPre, (size_t)f->compPreN); memcpy(b + f->compPreN, priv, (size_t)privN);
        m = privN + f->compPreN;
      }
      if (!b) return -1;
      sinaisDoArquivo(f, p, n);
      if (!f->independente) assrender_preaquecer();
      r = montarCabecalho(f, b, m) ? 1 : -1;
      free(b);
      return r;
    }
    sinaisDoArquivo(f, p, n);
    // O libass sobe aqui, com a faixa ASS ja achada, e nao quando o fio nasce:
    // o aquecimento le a pasta de fontes inteira para a memoria (106 MB na C9,
    // 2-12 s e +65-120 MB de RSS na webOS) e antes rodava em toda pre-busca,
    // mesmo para MP4 e MKV sem ASS. 2.0.1: 35 de 38 pessoas com "[ass] libass
    // iniciado" nunca carregaram uma faixa ASS nesse log.
    // O proximo episodio somente colhe: nao aquece/troca o renderer atual.
    if (!f->independente) assrender_preaquecer();
    return montarCabecalho(f, priv, privN) ? 1 : -1;
  }
  return 0;
}

// Le o cabecalho: EBML, Segment, e os elementos de nivel 1 que cabem na
// primeira janela. O que o SeekHead apontar para fora e buscado depois.
// Teto de pedido que o host ja ensinou (rede_corte_host), 0 = nenhum.
static long tetoHost(const Fio *f) {
  long t = rede_corte_host(f->url);
  if (t <= 0 && strcmp(f->url, f->urlOrig)) t = rede_corte_host(f->urlOrig);
  return t > 0 ? t : 0;
}

// Primeira leitura: 16 KB; na pre-busca 64 KB, mas nunca mais que o teto do
// host — num CDN que corta, cada pedaco a mais e uma ida (1,2 s na C9).
static long tamCabecalho(const Fio *f) {
  long n = f->prebusca ? MKVASS_CAB_PRE : MKVASS_CAB, t = tetoHost(f);
  if (t > 0 && n > t) n = t > MKVASS_CAB ? t : MKVASS_CAB;
  return n;
}

static int lerCabecalho(Fio *f) {
  long n = 0, o = 0; int ui = 0, ut = 0; unsigned long id; long tam; Off segTam;
  int achouTracks = 0, achouInfo = 0, achouAttachments = 0, tracksVisto = 0;
  unsigned char *p = rangeInsistir(f, 0, tamCabecalho(f), &n);
  if (!p) return MKVASS_NOGO_REDE;
  if (n < 64 || lerId(p, n, &ui) != ID_EBML) { free(p); return MKVASS_NOGO_NAO_MKV; }
  // Guarda o inicio do arquivo para a sonda de video.c (mkvass_cabecalho).
  if (f->prebusca) {
    unsigned char *c = malloc((size_t)n);
    if (c) {
      memcpy(c, p, (size_t)n);
      pthread_mutex_lock(&estadoDoFio(f)->trava);
      if (f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar) {
        free(estadoDoFio(f)->cab); estadoDoFio(f)->cab = c; estadoDoFio(f)->cabN = n; c = NULL;
        snprintf(estadoDoFio(f)->cabUrl, sizeof estadoDoFio(f)->cabUrl, "%s", f->urlOrig);
      }
      pthread_mutex_unlock(&estadoDoFio(f)->trava);
      free(c);
    }
  }
  tam = lerTam(p + ui, n - ui, &ut);
  if (tam < 0) { free(p); return MKVASS_NOGO_NAO_MKV; }
  o = ui + ut + tam;
  if (lerId(p + o, n - o, &ui) != ID_SEGMENT) { free(p); return MKVASS_NOGO_NAO_MKV; }
  // 64 bits: o Segment de um filme 4K passa de 2 GiB (#269).
  segTam = lerTam64(p + o + ui, n - o - ui, &ut);
  if (segTam == -1) { free(p); return MKVASS_NOGO_NAO_MKV; }
  o += ui + ut;
  f->segIni = o;
  // O tamanho do Segment e o fim do arquivo para a varredura: pedir alem dele
  // e um 416 que rede.c devolve como falha. -2 = desconhecido (transmissao).
  f->segFim = segTam >= 0 && segTam <= LLONG_MAX - o ? o + segTam : -1;
  f->primeiroCluster = -1;
  f->escala = 1000000UL;
  f->posTracks = f->posCues = f->posInfo = f->posAttachments = f->posSeek2 = -1;
  while (o < n) {
    id = lerId(p + o, n - o, &ui);
    if (!id) break;
    tam = lerTam(p + o + ui, n - o - ui, &ut);
    if (tam < 0) break;
    o += ui + ut;
    if (o + tam > n) {             // elemento passa da janela: o SeekHead resolve
      // Sem SeekHead que diga onde esta o Tracks, o proprio inicio dele serve
      // (#308: Tracks de 96 KB num remux sem SeekHead para ele).
      if (id == ID_TRACKS && f->posTracks < 0) f->posTracks = f->segIni + (o - ui - ut - f->segIni);
      break;
    }
    if (id == ID_SEEKHEAD) { f->seekHeadVisto = 1; lerSeekHead(f, p + o, tam); }
    else if (id == ID_INFO) { lerInfo(f, p + o, tam); achouInfo = 1; }
    else if (id == ID_TRACKS) {
      tracksVisto = 1;
      achouTracks = lerTracks(f, p + o, tam);
      if (achouTracks < 0) { free(p); return MKVASS_NOGO_FAIXA; }
    }
    else if (id == ID_ATTACHMENTS) {
      achouAttachments = lerAttachments(f, p + o, tam);
      if (!achouAttachments) { free(p); return MKVASS_NOGO_REDE; }
      f->fontesCompletas = 1;
      memFontesGuardar(f, f->urlOrig);
    }
    else if (id == ID_CLUSTER) { f->primeiroCluster = o - ui - ut; break; }
    o += tam;
  }
  free(p);
  // Fora da janela: uma viagem a mais, so quando o SeekHead sabe onde.
  if (!achouInfo && f->posInfo >= 0) {
    p = rangeInsistir(f, f->posInfo, 4096, &n);
    if (p) { ui = 0; if (lerId(p, n, &ui) == ID_INFO) { tam = lerTam(p + ui, n - ui, &ut);
               if (tam > 0 && ui + ut + tam <= n) lerInfo(f, p + ui + ut, tam); }
             free(p); }
  }
  /* Attachments costumam ficar depois de Tracks e fora da primeira janela.
   * O SeekHead da maioria dos muxers aponta para eles; lemos o tamanho do
   * elemento primeiro e so entao buscamos os bytes, sem baixar o video. */
  //
  // EM SEGUNDO PLANO (#92): na C9 cada Range custa ~1,2 s e as fontes vinham
  // antes de tudo, em dois pedidos — a primeira fala esperava por elas. Agora
  // o pedido vai ao pool e o laco segue colhendo; quando as fontes chegam, a
  // proxima entrega recarrega com elas (avancarFontes).
  //
  // UMA CONEXAO SO (host que corta Range): as fontes nao saem em paralelo com
  // o Cues — ficam ADIADAS (passo 4) para quando o fio estiver ocioso, com a
  // janela da legenda ja colhida (buscarFontesAdiadas). Antes o Cues esperava
  // o anexo inteiro (#92, v1.4.7: 5,6 MB cortados em 11929 bytes, quatro vezes).
  // Na pre-busca com o video ainda fechado sai em paralelo mesmo assim: nao ha
  // video para disputar a conexao, e depois dele e que o CDN do relato cortava.
  if (!achouAttachments && !f->fontesCompletas && f->posAttachments >= 0 && memFontesPegar(f, f->urlOrig)) {
    f->fontesCompletas = 1; f->fontesPasso = 3;
    printf("[mkvass] fonts of this file already here: %d, no download (one load)\n", f->nFontes);
    fflush(stdout);
  }
  if (!achouAttachments && !f->fontesCompletas && f->posAttachments >= 0) {
    if (foraDoTeto(f)) {
      f->jobFontes = submeter(f, f->posAttachments, 64);
      f->fontesPasso = f->jobFontes ? 1 : 3;
    } else f->fontesPasso = 4;
  }
  if (achouAttachments) f->fontesCompletas = 1;
  else if (f->posAttachments < 0 && f->seekHeadVisto) f->fontesCompletas = 1;
  if (!achouTracks) {
    // Tracks inteiro na janela e a faixa nao esta la: nao ha o que buscar.
    if (tracksVisto || f->posTracks < 0) return MKVASS_NOGO_FAIXA;
    p = rangeInsistir(f, f->posTracks, 64L * 1024, &n);
    if (!p) return MKVASS_NOGO_REDE;
    ui = 0;
    if (lerId(p, n, &ui) != ID_TRACKS) { free(p); return MKVASS_NOGO_SEM_RANGE; }
    tam = lerTam(p + ui, n - ui, &ut);
    // #308: o CodecPrivate de um fansub (estilos e typesetting) leva o Tracks a
    // 96 KB; com os 64 KB fixos acima o elemento vinha cortado e a faixa ASS
    // virava "nao e ASS", indo para a TV como texto simples. Agora pede o
    // elemento inteiro (teto de MKVASS_CORPO_MAX, o mesmo do corpo ASS).
    if (tam > 0 && tam <= MKVASS_TRACKS_MAX && ui + ut + tam > n) {
      long total = ui + ut + tam;
      free(p);
      p = rangeInsistir(f, f->posTracks, total, &n);
      if (!p) return MKVASS_NOGO_REDE;
      ui = 0;
      if (lerId(p, n, &ui) != ID_TRACKS) { free(p); return MKVASS_NOGO_SEM_RANGE; }
      tam = lerTam(p + ui, n - ui, &ut);
    }
    if (tam <= 0 || ui + ut + tam > n) { free(p); return MKVASS_NOGO_FAIXA; }
    // #308: a sonda de rotulos (mkv.c) le o cabecalho guardado em estadoDoFio(f)->cab; com o
    // Tracks inteiro agora na mao, estende o cabecalho ate o fim dele.
    if (f->prebusca && f->posTracks > 0) {
      pthread_mutex_lock(&estadoDoFio(f)->trava);
      if (f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar && estadoDoFio(f)->cab && estadoDoFio(f)->cabN >= f->posTracks && estadoDoFio(f)->cabN < f->posTracks + n) {
        long ptr = (long)f->posTracks, nn = ptr + n;
        unsigned char *nc = malloc((size_t)nn);
        if (nc) {
          memcpy(nc, estadoDoFio(f)->cab, (size_t)ptr); memcpy(nc + ptr, p, (size_t)n);
          free(estadoDoFio(f)->cab); estadoDoFio(f)->cab = nc; estadoDoFio(f)->cabN = nn;
        }
      }
      pthread_mutex_unlock(&estadoDoFio(f)->trava);
    }
    achouTracks = lerTracks(f, p + ui + ut, tam);
    free(p);
    if (achouTracks <= 0) return MKVASS_NOGO_FAIXA;
  }
  return 0;
}

// As fontes podem ir ao pool AGORA, ao lado dos Ranges da legenda? Com mais
// de uma conexao extra, ou na pre-busca com o video fechado.
static int fontesEmParalelo(const Fio *f) { return foraDoTeto(f); }

// Anda o pedido das fontes. `esperar`: 0 so olha; 1 espera o pedido que esta
// no ar (uma conexao so: range() nao sai com ele no ar); 2 espera ate o fim,
// pedindo o que faltar (fio ocioso, ou o sidecar completo, que exige as
// fontes). Com uma conexao so e esperar < 2, o passo seguinte (os dados depois
// do cabecalho, ou um pedido de novo) fica ADIADO em vez de sair em paralelo.
// Devolve 1 quando as fontes acabaram de entrar.
static int avancarFontes(Fio *f, int esperar) {
  long n = 0; unsigned char *p;
  if (f->fontesPasso != 1 && f->fontesPasso != 2) return 0;
  if (!esperar && !jobPronto(f->jobFontes)) return 0;
  { Off ji = f->jobFontes->ini; long jn = f->jobFontes->n; int resto = 0, passo = f->fontesPasso;
    pthread_mutex_lock(&PT); while (f->jobFontes->estado != 2) pthread_cond_wait(&PFeito, &PT);
    resto = f->jobFontes->resto; pthread_mutex_unlock(&PT);
    p = colherJobDe(f, f->jobFontes, &n, 1);
    f->jobFontes = NULL;
    // Falha de rede no pedido das fontes (o 429 de um CDN que aceita uma
    // conexao, que este pedido em paralelo com o Cues provoca): pede de novo,
    // ate tres vezes. Antes a legenda seguia sem as fontes do fansub. Resto
    // recusado nao repete: seria o mesmo corte (#92, v1.4.7).
    if (!p && !resto && !f->definitivo && f->fontesRepetidas < 3 && minhaVez(f)) {
      f->fontesRepetidas++;
      if (esperar < 2 && !fontesEmParalelo(f)) {
        f->fontesPasso = passo == 1 ? 4 : 5;
        f->fontesDadosIni = ji; f->fontesCabN = passo == 1 ? f->fontesCabN : jn;
        printf("[mkvass] fontes anexadas: adiadas para quando a janela estiver colhida (%d/3)\n",
               f->fontesRepetidas);
        fflush(stdout);
        return 0;
      }
      f->jobFontes = submeter(f, ji, jn);
      if (f->jobFontes) {
        printf("[mkvass] fontes anexadas: pedido de novo (%d/3)\n", f->fontesRepetidas);
        fflush(stdout);
        // Com esperar 1 (range() com uma conexao so) espera-se SO o pedido
        // que estava no ar; o novo corre em paralelo so se isso e permitido.
        if (esperar == 2) return avancarFontes(f, 2);
        return 0;
      }
    } }
  if (f->fontesPasso == 1) {
    int ai, at = 0; long an;
    if (!p || n < 2) { free(p); f->fontesPasso = 3; goto falhou; }
    ai = larguraDe(p[0]);
    an = ai > 0 && ai < n ? lerTam(p + ai, n - ai, &at) : -1;
    /* Attached fonts limit (assperf.h): o teto era MKVASS_CORPO_MAX (16 MB, o
     * do corpo ASS), e as fontes CJK de um fansub passam disso. */
    { long teto = (long)ASSPERF_FONTES_TETO;
      if (teto < MKVASS_CORPO_MAX) teto = MKVASS_CORPO_MAX;
      if (an <= 0 || an > teto) { free(p); f->fontesPasso = 3; goto falhou; } }
    if (ai + at + an <= n) {
      int ok = lerAttachments(f, p + ai + at, an);
      free(p); f->fontesPasso = 3;
      if (!ok) goto falhou;
    } else {
      free(p);
      f->fontesCabN = an;
      f->fontesDadosIni = f->posAttachments + ai + at;
      // Uma conexao so: os dados (MB, as vezes) nao saem ao lado do Cues.
      if (esperar < 2 && !fontesEmParalelo(f)) { f->fontesPasso = 5; return 0; }
      f->jobFontes = submeter(f, f->fontesDadosIni, an);
      f->fontesPasso = f->jobFontes ? 2 : 3;
      if (!f->jobFontes) goto falhou;
      if (esperar == 2) return avancarFontes(f, 2);
      return 0;
    }
  } else {
    int ok = p && n >= f->fontesCabN && lerAttachments(f, p, f->fontesCabN);
    free(p); f->fontesPasso = 3;
    if (!ok) goto falhou;
  }
  f->fontesCompletas = 1;
  memFontesGuardar(f, f->urlOrig);
  // A proxima entrega e "primeira" de novo: limpa, passa as fontes, recarrega.
  // Tambem numa retomada (herdar): o fio anterior pode ter caido antes das
  // fontes. Orfao (entregas < 0) continua orfao.
  if (f->entregas >= 0) f->entregas = 0;
  // Retomada so recarrega se as fontes ainda nao estao no libass desta geracao.
  { int temFontes;
    pthread_mutex_lock(&estadoDoFio(f)->trava); temFontes = estadoDoFio(f)->fontesLegG && estadoDoFio(f)->fontesLegG == f->legG; pthread_mutex_unlock(&estadoDoFio(f)->trava);
    if (f->nFontes && !temFontes) f->herdar = 0; }
  f->sujo = 1;
  printf("[mkvass] fontes anexadas: %d, %ld ms desde a escolha\n", f->nFontes, agoraMs() - f->t0);
  fflush(stdout);
  return 1;
falhou:
  // A legenda NAO vai para a TV por isto: o overlay segue, e o libass desenha
  // com as fontes do app (a mensagem antiga, "segue com as da TV", era falsa —
  // nada mudava de dono aqui; o que devolvia a faixa a TV era a contagem de
  // falhas, que agora nao inclui as fontes).
  f->fontesFalharam = 1;
  /* Log 19 (owner 24/11/2026, Kaguya): a track switch stops this thread and
   * its font download with it (HTTP 0, curl 0). That is not "unavailable":
   * the next track's thread asks for them again. */
  if (!minhaVez(f)) {
    printf("[mkvass] attached fonts: download stopped (track switch or this reader ended; the next reader asks again), not unavailable\n");
    fflush(stdout);
    return 0;
  }
  printf("[mkvass] fontes anexadas indisponiveis: usando as do app (HTTP %d, curl %d, %s)\n",
         f->ultSt, f->ultErro, momentoVideo(f));
  fflush(stdout);
  return 0;
}

// Fontes ADIADAS (uma conexao so, ver lerCabecalho): pedidas agora, com o fio
// ocioso e a janela da legenda ja colhida, e esperadas aqui. Devolve 1 quando
// entraram (a proxima entrega recarrega com elas).
static int buscarFontesAdiadasPor(Fio *f, const char *motivo) {
  if ((f->fontesPasso != 4 && f->fontesPasso != 5) || f->prebusca) return 0;
  if (f->fontesPasso == 4) { f->jobFontes = submeter(f, f->posAttachments, 64); f->fontesPasso = 1; }
  else { f->jobFontes = submeter(f, f->fontesDadosIni, f->fontesCabN); f->fontesPasso = 2; }
  if (!f->jobFontes) { f->fontesPasso = 3; return 0; }
  printf("[mkvass] fontes anexadas: pedidas agora, %s (uma conexao so; %ld ms desde a escolha)\n", motivo, agoraMs() - f->t0);
  fflush(stdout);
  return avancarFontes(f, 2);
}
static int buscarFontesAdiadas(Fio *f) {
  return buscarFontesAdiadasPor(f, "subtitle window already collected");
}
// Owner 18/11 (log 10, Kaguya S3E02): a window of frame-by-frame typesetting
// (5000+ blocks around the ED) took 33 s to collect, and the signs were drawn
// in Arial all that time. The fonts now come right after the first subtitles
// reach the screen (or MKVASS_FONTES_PRAZO_MS after the choice), before the
// rest of the window: what is further ahead waits ~1-3 s for them.
#ifndef MKVASS_FONTES_PRAZO_MS
#define MKVASS_FONTES_PRAZO_MS 2000L
#endif
static int buscarFontesCedo(Fio *f) {
  if ((f->fontesPasso != 4 && f->fontesPasso != 5) || f->prebusca) return 0;
  if (f->primeiraFala) return buscarFontesAdiadasPor(f, "right after the first subtitles reached the screen");
  if (agoraMs() - f->t0 >= MKVASS_FONTES_PRAZO_MS) return buscarFontesAdiadasPor(f, "2 s after the choice, no subtitle on screen yet");
  return 0;
}

// --- Cues ----------------------------------------------------------------------

static int cmpPonto(const void *a, const void *b) {
  const Ponto *x = a, *y = b;
  if (x->tempo < y->tempo) return -1;
  if (x->tempo > y->tempo) return 1;
  if (x->cluster != y->cluster) return x->cluster < y->cluster ? -1 : 1;
  return x->rel < y->rel ? -1 : x->rel > y->rel;
}

// --- varredura: quando o indice nao aponta os blocos da faixa ------------------

// Um Cluster candidato a varredura: posicao absoluta e o CueTime do indice.
typedef struct { Off cluster; unsigned long tempo; } ClVarre;

static int cmpClVarre(const void *a, const void *b) {
  const ClVarre *x = a, *y = b;
  return x->cluster < y->cluster ? -1 : x->cluster > y->cluster;
}

static int anexarClVarre(ClVarre **v, int *n, int *cap, Off cluster, unsigned long tempo) {
  if (*n >= MKVASS_MAX_PONTOS) return 1;
  if (*n >= *cap) {
    int nc = *cap ? *cap * 2 : 64;
    ClVarre *nv = realloc(*v, (size_t)nc * sizeof *nv);
    if (!nv) return 0;
    *v = nv; *cap = nc;
  }
  (*v)[*n].cluster = cluster; (*v)[*n].tempo = tempo; (*n)++;
  return 1;
}

// Anda pelos elementos de nivel 1 a partir do Segment ate o primeiro Cluster:
// um Range de 16 bytes por elemento (SeekHead, Info, Tracks, Attachments,
// Tags — meia duzia de idas). So e chamado quando nao ha Cues para dizer onde
// os Clusters estao e o primeiro nao coube na janela do cabecalho (fontes
// anexadas de varios MB antes do video, o caso dos fansubs).
static int acharPrimeiroCluster(Fio *f) {
  Off o = f->segIni; int passos = 0;
  while (passos++ < 32 && (f->segFim < 0 || o < f->segFim)) {
    long n = 0; Off tam; int ui = 0, ut = 0; unsigned long id;
    unsigned char *p = rangeInsistir(f, o, 16, &n);
    if (!p) return 0;
    id = lerId(p, n, &ui);
    tam = id ? lerTam64(p + ui, n - ui, &ut) : -1;
    free(p);
    if (!id || tam == -1) return 0;
    if (id == ID_CLUSTER) { f->primeiroCluster = o; return 1; }
    if (tam == -2) return 0;
    o += ui + ut + tam;
  }
  return 0;
}

// Troca o indice por blocos pela lista de Clusters a varrer (ordenada, sem
// repeticao). Ver `varreEncadeia` na struct.
static int armarVarredura(Fio *f, ClVarre *v, int n, int encadeia) {
  int i, k = 0;
  qsort(v, (size_t)n, sizeof *v, cmpClVarre);
  free(f->pontos);
  f->pontos = calloc((size_t)n, sizeof *f->pontos);
  if (!f->pontos) { f->nPontos = 0; return 0; }
  for (i = 0; i < n; i++) {
    if (k && f->pontos[k - 1].cluster == v[i].cluster) continue;
    f->pontos[k].cluster = v[i].cluster; f->pontos[k].rel = -1;
    f->pontos[k].tempo = v[i].tempo; f->pontos[k].colhido = 0;
    f->pontos[k].cursor = 0; f->pontos[k].cursorTs = -1.0; k++;
  }
  f->nPontos = k;
  f->varredura = 1; f->varreEncadeia = encadeia;
  return k > 0;
}

// Sem Cues nenhum: um trecho so, do primeiro Cluster ao fim do Segment —
// lido pelo cursor, dentro da janela, com salto por bitrate no seek.
static int armarVarreduraInteira(Fio *f) {
  ClVarre v;
  if (f->primeiroCluster < 0 && !acharPrimeiroCluster(f)) return 0;
  v.cluster = f->primeiroCluster; v.tempo = 0;
  if (!armarVarredura(f, &v, 1, 1)) return 0;
  f->varreInteira = 1; f->varreTs = -1.0; f->varreClFim = -1;
  return 1;
}

// CUES ILEGIVEL (#92, v1.4.7). O Cues mora no FIM do arquivo; no relato o
// Range dele era cortado em 77465 bytes e o resto recusado. Sem ele, em vez de
// entregar a faixa a TV, VARRE os Clusters perto do playhead: o byte e
// estimado por playhead x (tamanho / duracao) — Duration do Info, tamanho do
// Segment — e ressincroniza no proximo Cluster (id 1F 43 B6 75, ver
// ressincronizar); dali le os cabecalhos dos blocos e so o payload da faixa de
// legenda. Os pedidos saem em pedacos do teto do host (rede_corte_host, 32 KB
// no minimo) pelo proprio rede_baixar_trecho_st. So quando a falha e do HOST
// que corta (corte aprendido ou resto recusado): uma falha qualquer de rede
// continua sendo NOGO_REDE, e a proxima tentativa le o Cues, que e muito mais
// barato que varrer.
static int cuesPorVarredura(Fio *f, const char *porque) {
  long teto = tetoHost(f);
  if (f->definitivo || !minhaVez(f)) return MKVASS_NOGO_REDE;
  if (!f->restoRecusado && teto <= 0) return MKVASS_NOGO_REDE;
  printf("[mkvass] Cues ilegivel (%s, %s): varrendo os Clusters perto do playhead "
         "(salto por bitrate, pedidos de ate %ld KB)\n", porque, momentoVideo(f),
         (teto > 0 ? teto : MKVASS_VARRE_CH) / 1024);
  fflush(stdout);
  // A varredura e outra tentativa: o resto recusado do Cues nao a condena.
  f->restoRecusado = 0; f->falhas = 0;
  if (armarVarreduraInteira(f)) return 0;
  return MKVASS_NOGO_REDE;
}

// Um CuePoint: o ponto da faixa vai a f->pontos (e o Cluster a daFaixa); o
// das outras so serve a varredura pela lista do video, e so enquanto a faixa
// nao apareceu no indice (depois disso a lista nunca e usada) — e sem repetir
// o Cluster do ponto anterior: num remux com 137 legendas indexadas eram
// ~390 mil entradas (6 MB) para uns poucos milhares de Clusters. 0 = sem memoria.
static int cuePontoLer(Fio *f, const unsigned char *d, long t,
                       ClVarre **daFaixa, int *nFaixa, int *capFaixa,
                       ClVarre **doVideo, int *nVideo, int *capVideo, int *semRel, int *cap) {
  Iter j; unsigned long cid; const unsigned char *cd; long ct;
  unsigned long tempo = 0;
  j.p = d; j.n = t; j.o = 0;
  while (proximo(&j, &cid, &cd, &ct)) {
    if (cid == ID_CUETIME) tempo = lerUint(cd, ct);
    else if (cid == ID_CUETRACKPOS) {
      Iter k = { cd, ct, 0 }; unsigned long kid; const unsigned char *kd; long kt;
      long trk = -1, rel = -1; Off cl = -1;
      while (proximo(&k, &kid, &kd, &kt)) {
        if (kid == ID_CUETRACK)   trk = (long)lerUint(kd, kt);
        if (kid == ID_CUECLUSTER) cl  = lerPos(kd, kt);
        if (kid == ID_CUERELPOS)  rel = (long)lerUint(kd, kt);
      }
      if (cl < 0 || cl > LLONG_MAX - f->segIni) continue;
      if (trk != f->faixa) {
        if (*nFaixa) continue;
        if (*nVideo && (*doVideo)[*nVideo - 1].cluster == f->segIni + cl) continue;
        if (!anexarClVarre(doVideo, nVideo, capVideo, f->segIni + cl, tempo)) return 0;
        continue;
      }
      if (!*nFaixa) { free(*doVideo); *doVideo = NULL; *nVideo = *capVideo = 0; }
      if (!anexarClVarre(daFaixa, nFaixa, capFaixa, f->segIni + cl, tempo)) return 0;
      // Sem CueRelativePosition o ponto fica com rel = -1: o Cluster e
      // conhecido e sera lido inteiro (colherCluster). Antes isto mandava a
      // faixa TODA para a varredura.
      if (rel < 0) (*semRel)++;
      if (f->nPontos >= MKVASS_MAX_PONTOS) { f->indiceCortado = 1; continue; }
      if (f->nPontos >= *cap) {
        Ponto *nv = realloc(f->pontos, (size_t)*cap * 2 * sizeof *nv);
        if (!nv) return 0;
        f->pontos = nv; *cap *= 2;
      }
      f->pontos[f->nPontos].cluster = f->segIni + cl;
      f->pontos[f->nPontos].rel = rel;
      f->pontos[f->nPontos].tempo = tempo;
      f->pontos[f->nPontos].colhido = 0;
      f->nPontos++;
    }
  }
  return 1;
}

static int lerCues(Fio *f) {
  long n = 0, tam; int ui = 0, ut = 0; unsigned char *p;
  unsigned long id;
  int semRel = 0, cap = 256, r = 0;
  // Clusters citados pelo indice: os da PROPRIA faixa (CuePoint sem
  // CueRelativePosition) e os das OUTRAS (o video). Servem a varredura quando
  // o indice por bloco nao existe.
  ClVarre *daFaixa = NULL, *doVideo = NULL;
  int nFaixa = 0, capFaixa = 0, nVideo = 0, capVideo = 0;
  // SEEKHEAD ENCADEADO (dono, 16/10, log 21: Baka and Test [KH] S1-01). O
  // mkvpropedit, sem espaco no SeekHead do inicio, deixa nele UMA entrada que
  // aponta para um segundo SeekHead no fim do arquivo, e e esse que diz onde
  // esta o Cues. Sem segui-lo a legenda baixava o arquivo inteiro (~128 MB por
  // minuto) achando que nao havia indice.
  if (f->posCues < 0 && f->posSeek2 > 0) {
    long n2 = 0; int u1 = 0, u2 = 0;
    long quer = f->segFim > f->posSeek2 && f->segFim - f->posSeek2 < 4096 ? (long)(f->segFim - f->posSeek2) : 4096;
    unsigned char *q = rangeInsistir(f, f->posSeek2, quer, &n2);
    unsigned long id2 = q ? lerId(q, n2, &u1) : 0;
    long t2 = id2 == ID_SEEKHEAD ? lerTam(q + u1, n2 - u1, &u2) : -1;
    Off antes = f->posSeek2;
    if (t2 > 0 && u1 + u2 + t2 <= n2) lerSeekHead(f, q + u1 + u2, t2);
    f->posSeek2 = -1;   // nunca encadeia de novo
    printf("[mkvass] faixa %d: segundo SeekHead em %lld (%s): Cues %s\n", f->faixa, (long long)antes,
           id2 == ID_SEEKHEAD ? "lido" : "ilegivel", f->posCues >= 0 ? "achado" : "nao listado");
    fflush(stdout);
    free(q);
  }
  // Sem Cues no SeekHead: nao ha indice nenhum. Varre do primeiro Cluster.
  if (f->posCues < 0) return armarVarreduraInteira(f) ? 0 : MKVASS_NOGO_SEM_INDICE;
  // UM Range com folga (MKVASS_CUES_1) em vez de "16 bytes para ler o tamanho
  // e depois o corpo": na C9 cada ida custa ~1,5 s. O Cues de um episodio de
  // 24 min cabe folgado; maior que isso, o resto vem num segundo pedido.
  // Num host com TETO (corta Range) os 256 KB sairiam em oito pedacos, um
  // por ida: o primeiro pedido e do tamanho do teto e so o que faltar do
  // elemento vem depois (o caminho de "Cues maior que a primeira leitura").
  // O fim do Segment tambem limita: nao ha Cues depois dele.
  { long primeiro = MKVASS_CUES_1, t = tetoHost(f);
    if (t > 0 && t < primeiro) primeiro = t;
    if (f->segFim > f->posCues && f->posCues + primeiro > f->segFim) primeiro = (long)(f->segFim - f->posCues);
    p = rangeInsistir(f, f->posCues, primeiro, &n); }
  if (!p) return cuesPorVarredura(f, f->restoRecusado ? "resto recusado" : "o host corta Range");
  id = lerId(p, n, &ui);
  if (id != ID_CUES) {
    // O inicio do arquivo onde pedimos o fim: o servidor ignorou o Range.
    // Outra coisa ali: o SeekHead mente sobre o Cues — vale a varredura.
    if (n >= 4 && lerId(p, n, &ui) == ID_EBML) { free(p); return MKVASS_NOGO_SEM_RANGE; }
    free(p);
    return armarVarreduraInteira(f) ? 0 : MKVASS_NOGO_SEM_INDICE;
  }
  tam = lerTam(p + ui, n - ui, &ut);
  if (tam <= 0 || tam > MKVASS_CUES_MAX) {
    free(p);
    // 17/11: sem esta linha o log so dizia "o indice nao aponta os blocos
    // desta faixa", e o indice nem tinha sido lido.
    if (tam > MKVASS_CUES_MAX)
      printf("[mkvass] faixa %d: Cues de %ld bytes, acima do teto de %ld: o indice nao e lido e a faixa e varrida pelo arquivo\n",
             f->faixa, tam, (long)MKVASS_CUES_MAX);
    fflush(stdout);
    return armarVarreduraInteira(f) ? 0 : MKVASS_NOGO_SEM_INDICE;
  }
  f->pontos = calloc((size_t)cap, sizeof *f->pontos);
  if (!f->pontos) { free(p); return MKVASS_NOGO_REDE; }
  {
    // EM PEDACOS: `p` guarda o que ainda nao fechou um CuePoint (a cauda) mais
    // o pedaco novo; o que fecha e lido e sai. O primeiro pedaco e o que o
    // Range de MKVASS_CUES_1 ja trouxe.
    long hdr = ui + ut, nb = n - hdr, capP = n, pedacos = 0;
    Off recebido;
    int ruim = 0;
    if (nb > tam) nb = tam;
    memmove(p, p + hdr, (size_t)nb);
    recebido = nb;
    for (;;) {
      long o = 0;
      while (o < nb) {
        int a = 0, b = 0; unsigned long eid = lerId(p + o, nb - o, &a); long et;
        if (!eid) { if (larguraDe(p[o]) < 1 || larguraDe(p[o]) > 4) ruim = 1; break; }
        et = lerTam(p + o + a, nb - o - a, &b);
        if (et == -1 && nb - o - a >= 8) { ruim = 1; break; }   // lixo, nao "ainda nao chegou"
        if (et == -2 || et > MKVASS_CUES_PEDACO) { ruim = 1; break; }
        if (et < 0 || et > nb - o - a - b) break;               // incompleto: espera o proximo pedaco
        if (eid == ID_CUEPOINT && !cuePontoLer(f, p + o + a + b, et, &daFaixa, &nFaixa, &capFaixa,
                                               &doVideo, &nVideo, &capVideo, &semRel, &cap)) r = MKVASS_NOGO_REDE;
        o += a + b + et;
      }
      if (ruim || r) break;
      memmove(p, p + o, (size_t)(nb - o)); nb -= o;
      if (recebido >= tam) break;
      {
        long quer = tam - recebido > MKVASS_CUES_PEDACO ? MKVASS_CUES_PEDACO : (long)(tam - recebido), m = 0;
        unsigned char *q;
        if (nb + quer > capP) {
          unsigned char *nv = realloc(p, (size_t)(nb + quer));
          if (!nv) { r = MKVASS_NOGO_REDE; break; }
          p = nv; capP = nb + quer;
        }
        q = rangeInsistir(f, f->posCues + hdr + recebido, quer, &m);
        if (!q || m < quer) {
          free(q); free(p); free(daFaixa); free(doVideo);
          free(f->pontos); f->pontos = NULL; f->nPontos = 0;
          return cuesPorVarredura(f, f->restoRecusado ? "resto recusado" : "o host corta Range");
        }
        memcpy(p + nb, q, (size_t)quer); free(q);
        nb += quer; recebido += quer; pedacos++;
      }
    }
    free(p);
    if (!r && (ruim || nb)) {
      printf("[mkvass] faixa %d: Cues de %ld bytes ilegivel a partir de %lld: varre o arquivo\n",
             f->faixa, tam, (long long)(recebido - nb));
      fflush(stdout);
      free(daFaixa); free(doVideo);
      free(f->pontos); f->pontos = NULL; f->nPontos = 0;
      return armarVarreduraInteira(f) ? 0 : MKVASS_NOGO_SEM_INDICE;
    }
    if (pedacos) {
      printf("[mkvass] faixa %d: Cues de %ld bytes lido em %ld pedaco(s) de ate %ld KB (nunca inteiro na memoria)\n",
             f->faixa, tam, pedacos + 1, MKVASS_CUES_PEDACO / 1024);
      fflush(stdout);
    }
  }
  if (r) { free(daFaixa); free(doVideo); return r; }
  if (f->nPontos) {
    free(daFaixa); free(doVideo);
    qsort(f->pontos, (size_t)f->nPontos, sizeof *f->pontos, cmpPonto);
    f->semRel = semRel;
    if (f->indiceCortado) {
      printf("[mkvass] faixa %d: o indice tem mais de %d pontos — o que passa disso fica de fora "
             "e a faixa nao fecha completa\n", f->faixa, MKVASS_MAX_PONTOS);
      fflush(stdout);
    }
    if (semRel)
      printf("[mkvass] faixa %d: %d de %d CuePoints sem CueRelativePosition — "
             "o Cluster deles e lido inteiro, na janela do playhead\n", f->faixa, semRel, f->nPontos);
    return 0;
  }
  // O indice nao tem CuePoint da faixa. Antes isto era no-go e a faixa
  // voltava ao renderizador da TV. Agora VARRE: pela lista da propria faixa
  // (so sobra quando o teto de pontos cortou tudo), senao pela do video (pode
  // faltar Cluster entre dois pontos, por isso encadeia), senao o arquivo
  // inteiro.
  if (nFaixa)      r = armarVarredura(f, daFaixa, nFaixa, 0) ? 0 : MKVASS_NOGO_SEM_REL;
  else if (nVideo) r = armarVarredura(f, doVideo, nVideo, 1) ? 0 : MKVASS_NOGO_SEM_INDICE;
  else             r = armarVarreduraInteira(f) ? 0 : MKVASS_NOGO_SEM_INDICE;
  free(daFaixa); free(doVideo);
  // "Sem indice" por um Range que falhou no caminho (acharPrimeiroCluster) e
  // falha de REDE, passageira — nao o arquivo (ver mkvass_recuo_ms).
  if (r == MKVASS_NOGO_SEM_INDICE && f->falhas) r = MKVASS_NOGO_REDE;
  return r;
}

// --- blocos --------------------------------------------------------------------

static double segundosDe(const Fio *f, unsigned long unidades) {
  return (double)unidades * (double)f->escala / 1e9;
}

// Cabecalho do Cluster: largura (id + tamanho) e o Timestamp, que e o primeiro
// filho em tudo que os muxers produzem. Um Range de 24 bytes por Cluster
// novo; repetidos saem do anel.
static const ClCache *cluster(Fio *f, Off pos) {
  int i; long n = 0; int ui = 0, ut = 0; long tam; unsigned char *p; ClCache *c;
  for (i = 0; i < CL_CACHE; i++) if (f->cl[i].hdr && f->cl[i].pos == pos) return &f->cl[i];
  p = range(f, pos, 24, &n);
  if (!p) return NULL;
  if (lerId(p, n, &ui) != ID_CLUSTER) { free(p); return NULL; }
  tam = lerTam(p + ui, n - ui, &ut);
  if (tam == -1) { free(p); return NULL; }
  c = &f->cl[f->clProx]; f->clProx = (f->clProx + 1) % CL_CACHE;
  c->pos = pos; c->hdr = ui + ut; c->temTs = 0; c->ts = 0;
  { long o = ui + ut; int vi = 0, vt = 0;
    if (o < n && lerId(p + o, n - o, &vi) == ID_TIMESTAMP) {
      long vt2 = lerTam(p + o + vi, n - o - vi, &vt);
      if (vt2 > 0 && o + vi + vt + vt2 <= n) { c->ts = lerUint(p + o + vi + vt, vt2); c->temTs = 1; }
    } }
  free(p);
  return c;
}

/* Tamanhos dos frames de um Block laced. O primeiro byte do payload e o
 * numero de frames menos um; os formatos Xiph, fixed e EBML diferem apenas
 * na forma de escrever os N-1 primeiros tamanhos. */
static int tamanhosLace(const unsigned char *p, long n, unsigned flags,
                        long **saida, int *nFrames, long *cab) {
  long *tam = NULL, pos = 0, soma = 0;
  int i, nf;
  if (!(flags & 0x06)) {
    tam = calloc(1, sizeof *tam);
    if (!tam) return 0;
    tam[0] = n; *saida = tam; *nFrames = 1; *cab = 0; return 1;
  }
  if (n < 1) return 0;
  nf = (int)p[pos++] + 1;
  if (nf < 1 || nf > 256) return 0;
  tam = calloc((size_t)nf, sizeof *tam);
  if (!tam) return 0;
  if ((flags & 0x06) == 0x02) {             /* Xiph lacing */
    for (i = 0; i < nf - 1; i++) {
      long v = 0;
      do {
        if (pos >= n) { free(tam); return 0; }
        unsigned b = p[pos++];
        if (v > n - pos || b > n - pos - v) { free(tam); return 0; }
        v += b;
      } while (p[pos - 1] == 255);
      if (soma > n - pos || v > n - pos - soma) { free(tam); return 0; }
      tam[i] = v; soma += v;
    }
  } else if ((flags & 0x06) == 0x04) {      /* fixed-size lacing */
    long resto = n - pos;
    if (resto < 0 || resto % nf) { free(tam); return 0; }
    for (i = 0; i < nf - 1; i++) tam[i] = resto / nf;
    soma = tam[0] * (nf - 1);
  } else {                                  /* EBML lacing */
    int w = 0; long v;
    v = lerVint(p + pos, n - pos, &w);
    if (v < 0) { free(tam); return 0; }
    tam[0] = v; soma = v; pos += w;
    if (soma > n - pos) { free(tam); return 0; }
    for (i = 1; i < nf - 1; i++) {
      long long raw = lerVint64(p + pos, n - pos, &w), delta;
      if (raw < 0) { free(tam); return 0; }
      pos += w;
      /* O bias usa os 7*w bits de DADO, inclusive para w=8. Fazê-lo em long
       * estourava no ARM de 32 bits, e LONG_MAX dava outro valor no host. */
      delta = raw - ((1LL << (7 * w - 1)) - 1LL);
      if (delta < -(long long)tam[i - 1] ||
          delta > (long long)(n - pos) - tam[i - 1]) { free(tam); return 0; }
      tam[i] = (long)((long long)tam[i - 1] + delta);
      if (soma > n - pos || tam[i] > n - pos - soma) { free(tam); return 0; }
      soma += tam[i];
    }
  }
  if (pos > n || soma > n - pos) { free(tam); return 0; }
  tam[nf - 1] = n - pos - soma;
  *saida = tam; *nFrames = nf; *cab = pos;
  return 1;
}

// Interpreta UM bloco (BlockGroup ou SimpleBlock) em p[0..n). Devolve os bytes
// que ele ocupa (para andar ate o proximo), 0 quando nao e da faixa ou nao
// fecha, e -k quando faltam k bytes para o bloco caber na janela.
static long lerBloco(Fio *f, const unsigned char *p, long n, const ClCache *cl,
                     unsigned long cueTempo) {
  int ui = 0, ut = 0; unsigned long id; long tam, total;
  const unsigned char *bl = NULL; long blN = 0; unsigned long dur = 0; int temDur = 0;
  id = lerId(p, n, &ui);
  if (id != ID_BLOCKGROUP && id != ID_SIMPLEBLOCK) return 0;
  tam = lerTam(p + ui, n - ui, &ut);
  if (tam <= 0) return 0;
  if (tam > LONG_MAX - ui - ut) return 0;
  total = ui + ut + tam;
  if (total > n) return -(total - n);
  if (id == ID_BLOCKGROUP) {
    Iter it = { p + ui + ut, tam, 0 }; unsigned long gid; const unsigned char *gd; long gt;
    while (proximo(&it, &gid, &gd, &gt)) {
      if (gid == ID_BLOCK) { bl = gd; blN = gt; }
      else if (gid == ID_BLOCKDUR) { dur = lerUint(gd, gt); temDur = 1; }
    }
  } else { bl = p + ui + ut; blN = tam; }
  if (!bl || blN < 4) return total;
  { int vt = 0; long trk = lerVint(bl, blN, &vt); int rel; unsigned flags;
    double ini, fim;
    if (trk != f->faixa || vt + 3 > blN) return total;
    rel = (int)(short)((bl[vt] << 8) | bl[vt + 1]);
    flags = bl[vt + 2];
    // Start = Timestamp do Cluster + relativo do bloco. Sem Timestamp no
    // Cluster (nao deveria acontecer), o CueTime e a mesma coisa vista do
    // indice.
    ini = cl->temTs ? segundosDe(f, cl->ts) + (double)rel * (double)f->escala / 1e9
                    : segundosDe(f, cueTempo);
    fim = ini + (temDur ? segundosDe(f, dur) : MKVASS_DUR_PADRAO);
    if (fim <= ini) fim = ini + 0.5;
    f->durCerta = temDur;
    {
      const unsigned char *frames = bl + vt + 3;
      long framesN = blN - vt - 3, cab, *tams = NULL, off = 0;
      int nf = 0, fi;
      if (!tamanhosLace(frames, framesN, flags, &tams, &nf, &cab)) { if (f->diagLog) f->diag.parse_errors++; return total; }
      for (fi = 0; fi < nf; fi++) {
        if (tams[fi] > 0 && anexarEvento(f, frames + cab + off, tams[fi], ini, fim)) {
          f->sujo = 1;
          // A fala chegou quando ja devia estar na tela (ou ja tinha saido).
          // Antes do seek/escolha e esperado; no meio do filme e o sintoma.
          if (f->posRef > 0 && fim <= f->posRef) f->perdidos++;
          else if (f->posRef > 0 && ini < f->posRef) {
            f->atrasados++;
            // A typeset sign is many events with the same start (owner 16/11:
            // the same line 20 times): one line per start time.
            if (!f->imagem && f->tardeLinhas < 20 && (!f->tardeLinhas || ini != f->tardeIni)) {
              f->tardeLinhas++; f->tardeIni = ini;
              printf("[mkvass] fala %.3f-%.3f colhida TARDE: playhead %.3f (%+.0f ms)\n",
                     ini, fim, f->posRef, (f->posRef - ini) * 1000.0);
            }
          }
        }
        off += tams[fi];
      }
      free(tams);
    }
    return total;
  }
}

static int blocoDaFaixa(const Fio *f, const unsigned char *p, long n);

// Interpreta os pontos [i..j] a partir de um buffer que comeca no byte
// `bufIni` do arquivo. Mesmo contrato de colherGrupo.
static int colherDoBuffer(Fio *f, int i, int j, unsigned char *p, long n, Off bufIni,
                          const ClCache *cl) {
  int k;
  for (k = i; k <= j; k++) {
    // A diferenca e pequena (cabe no buffer) so quando o ponto esta nele.
    Off oo = f->pontos[k].cluster + cl->hdr + f->pontos[k].rel - bufIni;
    long o = oo >= 0 && oo < n ? (long)oo : -1;
    // So um bloco DESTA faixa vale: lerBloco tambem "aceita" um bloco de video
    // (devolve o tamanho para andar), e o ponto sairia colhido sem fala.
    long r = (o >= 0 && o < n && blocoDaFaixa(f, p + o, n - o))
           ? lerBloco(f, p + o, n - o, cl, f->pontos[k].tempo) : 0;
    if (r < 0) {
      // Uma fala maior que a janela: completa com um Range so para ela. O
      // tamanho vem do arquivo (hostil ou corrompido): sem teto, um Block
      // declarando ~2 GB pedia 2 GB e a reserva, e se o malloc falhava o ponto
      // saia "colhido" sem fala. Acima do teto do corpo o ponto e desistido.
      long falta = -r, m = 0;
      unsigned char *q, *resto;
      if (falta > MKVASS_CORPO_MAX) {
        f->pontos[k].colhido = 2;
        continue;
      }
      q = malloc((size_t)(n - o + falta));
      if (!q) { f->pontos[k].colhido = 2; continue; }
      resto = range(f, bufIni + n, falta, &m);
      if (resto && m >= falta) {
        memcpy(q, p + o, (size_t)(n - o)); memcpy(q + (n - o), resto, (size_t)falta);
        r = lerBloco(f, q, n - o + falta, cl, f->pontos[k].tempo);
      }
      if (!resto || m < falta) { free(q); free(resto); return -2; }
      free(q); free(resto);
    }
    if (r == 0) {
      // A posicao do indice nao cai num bloco da faixa. Antes o ponto era
      // dado como desistido e a fala sumia; agora volta a fila para o Cluster
      // ser lido inteiro (colherCluster).
      f->pontos[k].rel = -1; f->pontos[k].colhido = 0;
      if (++f->relRuins <= 3)
        printf("[mkvass] CueRelativePosition nao aponta um bloco da faixa (%.3f s): "
               "o Cluster sera lido inteiro\n", segundosDe(f, f->pontos[k].tempo));
      continue;
    }
    f->pontos[k].colhido = 1;
    f->nColhidos++;
  }
  return 1;
}

// 1 quando p[0..n) comeca com um bloco (BlockGroup com Block primeiro, ou
// SimpleBlock) desta faixa. So o cabecalho: o bloco pode passar da janela.
static int blocoDaFaixa(const Fio *f, const unsigned char *p, long n) {
  int ui = 0, ut = 0, vt = 0; unsigned long id; long tam, blN;
  const unsigned char *bl;
  id = lerId(p, n, &ui);
  if (id != ID_BLOCKGROUP && id != ID_SIMPLEBLOCK) return 0;
  tam = lerTam(p + ui, n - ui, &ut);
  if (tam < 4) return 0;
  bl = p + ui + ut; blN = n - ui - ut; if (blN > tam) blN = tam;
  if (id == ID_BLOCKGROUP) {
    int bi = 0, bt = 0; long bn;
    if (lerId(bl, blN, &bi) != ID_BLOCK) return 0;
    bn = lerTam(bl + bi, blN - bi, &bt);
    if (bn < 4 || bi + bt + bn > tam) return 0;
    bl += bi + bt; blN -= bi + bt;
  }
  return lerVint(bl, blN, &vt) == f->faixa && vt > 0;
}

// PALPITE do cabecalho do Cluster: id (4 bytes) + tamanho (1 a 8). O
// CueRelativePosition conta a partir dos DADOS do Cluster, entao o bloco esta
// em cluster + 5..12 + rel. Um Range cobrindo os oito lugares possiveis acha o
// bloco sem o Range de 24 bytes do cabecalho — METADE dos pedidos, porque na
// legenda de anime quase toda fala cai num Cluster diferente. O Start vem do
// CueTime (e o timestamp absoluto do bloco, pela especificacao). So vale com
// UM lugar que bate; ambiguo ou nenhum, volta ao caminho do cabecalho.
// Devolve: 1 colheu, 0 rede, -2 resposta curta, 2 palpite nao serviu.
static int colherPorPalpite(Fio *f, int i, int j) {
  Off cl0 = f->pontos[i].cluster;
  Off base = cl0 + 5 + f->pontos[i].rel;
  long len = 7 + f->pontos[j].rel - f->pontos[i].rel + MKVASS_BLOCO;
  long n = 0; unsigned char *p; int h, achou = 0, bate = 0, r;
  ClCache *c;
  p = range(f, base, len, &n);
  if (!p) return 0;
  if (n < len) { free(p); return -2; }
  for (h = 5; h <= 12; h++)
    if (blocoDaFaixa(f, p + (h - 5), n - (h - 5))) { achou = h; bate++; }
  if (bate != 1) { free(p); f->palpitesFalhos++; return 2; }
  c = &f->cl[f->clProx]; f->clProx = (f->clProx + 1) % CL_CACHE;
  c->pos = cl0; c->hdr = achou; c->temTs = 0; c->ts = 0;
  f->palpites++;
  r = colherDoBuffer(f, i, j, p, n, base, c);
  free(p);
  return r;
}

static const ClCache *clusterVisto(const Fio *f, Off pos) {
  int k;
  for (k = 0; k < CL_CACHE; k++) if (f->cl[k].hdr && f->cl[k].pos == pos) return &f->cl[k];
  return NULL;
}

static int temPre(const Fio *f, Off ini, long n) {
  int k;
  for (k = 0; k < MKVASS_PREBUSCA; k++)
    if (f->pre[k] && f->pre[k]->ini == ini && f->pre[k]->n == n) return 1;
  return 0;
}

// Da varredura (definidas adiante): a primeira janela de um trecho.
static long varreTam(const Fio *f, Off o, Off fim, long precisa);
static Off varreFim(const Fio *f, int i);

// O Range que colherGrupo vai pedir para [i..j]: pelo cabecalho conhecido,
// ou o do palpite.
static void rangeDoGrupo(const Fio *f, int i, int j, Off *ini, long *n) {
  const ClCache *cl = clusterVisto(f, f->pontos[i].cluster);
  Off cl0 = f->pontos[i].cluster;
  // Varredura: a primeira janela do trecho (o mesmo calculo de garantir).
  if (f->varredura || f->pontos[i].rel < 0) { *ini = cl0; *n = varreTam(f, cl0, varreFim(f, i), 16); return; }
  // Palpite ja no ar para este grupo: e ele que colherGrupo vai usar.
  if (cl && temPre(f, cl0 + 5 + f->pontos[i].rel,
                   7 + f->pontos[j].rel - f->pontos[i].rel + MKVASS_BLOCO)) cl = NULL;
  if (cl) { *ini = cl0 + cl->hdr + f->pontos[i].rel;
            *n = f->pontos[j].rel - f->pontos[i].rel + MKVASS_BLOCO; }
  else    { *ini = cl0 + 5 + f->pontos[i].rel;
            *n = 7 + f->pontos[j].rel - f->pontos[i].rel + MKVASS_BLOCO; }
}

// --- varredura: ler os Clusters quando o indice nao aponta os blocos ---------

static void entregar(Fio *f);

// Janela de bytes da varredura: [ini, ini+n) do arquivo, num buffer so.
// `eof`: o servidor devolveu menos do que o pedido sem fim conhecido — nao ha
// mais arquivo depois da janela.

// Tamanho do proximo pedido da varredura a partir de `o`, sem passar de `fim`
// (0 = desconhecido). O MESMO calculo na pre-busca (rangeDoGrupo), senao o
// Range pedido de antemao nao casa com o que a varredura pede.
static long varreTam(const Fio *f, Off o, Off fim, long precisa) {
  long ch = f->varreCh > 0 ? f->varreCh : MKVASS_VARRE_CH;
  long len = precisa > ch ? precisa : ch;
  if (fim > 0 && o + len > fim) len = (long)(fim - o);
  return len;
}

// Teto de um pedido DENTRO de um Cluster de tamanho desconhecido: a borda
// real so se conhece lendo, e o limite que varreFim devolve (proxima Cue ou
// fim do Segment) NAO e ela — pode haver outro Cluster sem Cue antes dele.
// Cada Range fica em MKVASS_PGS_SCAN_BYTES a partir de `o` (ou no fim do
// trecho, se menor): um pedido de varreCh inteiro atravessaria a borda
// baixando video do Cluster seguinte.
static Off limIndefinido(Off o, Off fim) {
  Off lim = o + MKVASS_PGS_SCAN_BYTES;
  return fim > 0 && fim < lim ? fim : lim;
}

// Fim do trecho do ponto i: o Cluster do ponto seguinte, ou o fim do Segment
// (0 = desconhecido: le ate o servidor devolver menos do que o pedido).
static Off varreFim(const Fio *f, int i) {
  // Pelo indice da faixa (colherCluster) o proximo ponto pode ser do MESMO
  // Cluster: o trecho vai ate o fim do Segment e para no fim deste Cluster
  // (varreEncadeia = 0).
  if (f->varredura && i + 1 < f->nPontos) return f->pontos[i + 1].cluster;
  return f->segFim > 0 ? f->segFim : 0;
}

// Called only on cache misses. Charge the requested size, including a full
// subtitle block (at most 1 MiB), so large objects cannot bypass the budget.
// A seek abandons this operation; stop/track change wake the condition wait.
static int ritmoPgs(Fio *f, Off o, long *len, long precisa) {
  if (!f->imagem) return 1;
  while (minhaVez(f)) {
    double folga, pos;
    long wait, agora = agoraMs();
    pthread_mutex_lock(&estadoDoFio(f)->trava);
    folga = estadoDoFio(f)->folga; pos = estadoDoFio(f)->pos;
    pthread_mutex_unlock(&estadoDoFio(f)->trava);
    // Seek: o ritmo recomeca — a divida de scanNext e o fim de Cluster em
    // varreClFim eram da posicao velha, e segurar o 1o Range do destino por
    // eles atrasa a PGS vigente. Qualquer salto que o avanco do playhead nao
    // explica (nem a 4x) e seek, nao so um acima de MKVASS_VARRE_ATRAS_SEG;
    // o passo continuo da reproducao nao e (ritmoPos acompanha a cada Range).
    if (f->ritmoMs > 0 &&
        fabs(pos - f->ritmoPos) > (agora - f->ritmoMs) / 1000.0 * 4.0 + 0.75) {
      f->scanNext = 0; f->varreClFim = -1;
    }
    f->ritmoPos = pos; f->ritmoMs = agora;
    if (fabs(pos - f->posRef) > MKVASS_VARRE_ATRAS_SEG) { f->scanNext = 0; return 0; }
    f->diag.throttled = folga >= 0 && folga < MKVASS_VARRE_FOLGA_SEG;
    // O Cluster em que o playhead JA entrou pode trazer a PGS vigente:
    // adiar essa leitura a faz expirar antes de aparecer (a base terminava
    // o trecho iniciado). O ritmo so freia o que esta a frente do playhead.
    // varreTs == pos: retomada no instante exato do Cluster (o passo so
    // publica de 0,5 em 0,5 s) — a PGS vigente esta nele, libera tambem.
    // A excecao cobre so pedidos inteiros DENTRO do Cluster dono de varreTs:
    // o cabecalho do Cluster seguinte e pedido antes de o Timestamp dele
    // entrar em varreTs, entao o Range que comeca no fim ou cruza o fim fica
    // no orcamento normal. Fim desconhecido (<=0): a borda real so aparece
    // lendo e o Cluster pode ser o do playhead, entao o ritmo livre vale
    // enquanto varreTs <= pos (o proximo Timestamp publicado > pos recolhe
    // o orcamento de volta).
    if (f->varreTs >= 0.0 && f->varreTs <= pos &&
        (f->varreClFim <= 0 || o + *len <= f->varreClFim)) f->diag.throttled = 0;
    f->diag.scan_state = MKVASS_SCAN_BUDGET;
    publicarDiagnostico(f);
    if (!f->diag.throttled) return 1;
    wait = f->scanNext - agoraMs();
    if (wait <= 0) {
      if (*len > MKVASS_PGS_SCAN_BYTES) *len = MKVASS_PGS_SCAN_BYTES;
      if (*len < precisa) *len = precisa;
      f->scanNext = agoraMs() + MKVASS_PGS_SCAN_MS *
          ((*len + MKVASS_PGS_SCAN_BYTES - 1) / MKVASS_PGS_SCAN_BYTES);
      return 1;
    }
    esperarMs(f, wait < 100 ? wait : 100);
  }
  return 0;
}

// Garante `precisa` bytes a partir de `o` na janela, pedindo outro Range
// quando e o caso. *out aponta para o byte `o`; *disp diz quantos ha dali
// ate o fim da janela. Devolve 1 ok; 2 acabou o trecho/arquivo; 0 a rede
// falhou; -2 resposta curta dentro de um fim conhecido (truncada).
static int garantir(Fio *f, Janela *w, Off o, long precisa, Off fim,
                    const unsigned char **out, long *disp) {
  long n = 0, len; unsigned char *p;
  f->diag.reader_byte = o;
  if (fim > 0 && o + precisa > fim) precisa = (long)(fim - o);
  if (precisa <= 0) return 2;
  if (w->p && o >= w->ini && o + precisa <= w->ini + w->n) {
    *out = w->p + (o - w->ini); *disp = (long)(w->ini + w->n - o); return 1;
  }
  if (w->p && w->eof && o >= w->ini) {
    if (o >= w->ini + w->n) return 2;
    *out = w->p + (o - w->ini); *disp = (long)(w->ini + w->n - o); return 1;
  }
  len = varreTam(f, o, fim, precisa);
  if (len <= 0) return 2;
  if (!ritmoPgs(f, o, &len, precisa)) return 3;
  f->diag.scan_state = MKVASS_SCAN_READING;
  publicarDiagnostico(f);
  p = range(f, o, len, &n);
  if (!p) return 0;
  free(w->p); w->p = p; w->ini = o; w->n = n; w->eof = n < len;
  if (n < precisa) { if (f->diagLog) f->diag.parse_errors++; return fim > 0 ? -2 : 2; }
  *out = p; *disp = n;
  return 1;
}

// --- cobertura (modo sem Cues nenhum) ------------------------------------------

static const Cob *cobQueContem(const Fio *f, Off b) {
  int k;
  for (k = 0; k < f->nCob; k++) if (b >= f->cob[k].b0 && b < f->cob[k].b1) return &f->cob[k];
  return NULL;
}

static const Cob *cobNoTempo(const Fio *f, double t) {
  int k;
  for (k = 0; k < f->nCob; k++) if (t >= f->cob[k].t0 && t <= f->cob[k].t1) return &f->cob[k];
  return NULL;
}

// Registra [b0,b1) como lido, fundindo com vizinhos que encostam.
static void cobAdicionar(Fio *f, Off b0, Off b1, double t0, double t1) {
  int k;
  if (b1 <= b0) return;
  for (k = 0; k < f->nCob; k++) {
    Cob *c = &f->cob[k];
    if (b0 <= c->b1 && b1 >= c->b0) {
      if (b0 < c->b0) { c->b0 = b0; c->t0 = t0; }
      if (b1 > c->b1) { c->b1 = b1; c->t1 = t1; }
      // Pode ter encostado no seguinte: funde uma vez.
      { int m; for (m = 0; m < f->nCob; m++) {
          Cob *d = &f->cob[m];
          if (d == c || d->b0 > c->b1 || d->b1 < c->b0) continue;
          if (d->b0 < c->b0) { c->b0 = d->b0; c->t0 = d->t0; }
          if (d->b1 > c->b1) { c->b1 = d->b1; c->t1 = d->t1; }
          f->cob[m] = f->cob[--f->nCob]; break; } }
      return;
    }
  }
  if (f->nCob < MKVASS_COB) { Cob c = { b0, b1, t0, t1 }; f->cob[f->nCob++] = c; }
}

// 1 quando um so trecho lido vai do primeiro Cluster ao fim do Segment.
static int cobCompleta(const Fio *f) {
  const Cob *c = cobQueContem(f, f->primeiroCluster);
  return c && f->segFim > 0 && c->b1 >= f->segFim;
}

// Acha o proximo Cluster a partir de `byte` procurando o id 1F 43 B6 75 e
// conferindo que o que segue e um tamanho valido e um Timestamp (E7). E a
// ressincronizacao classica do Matroska. Devolve a posicao e o tempo do
// Cluster em *ts; -1 se nao achou em ate 4 MB.
static Off ressincronizar(Fio *f, Off byte, double *ts) {
  int tent;
  for (tent = 0; tent < 8; tent++) {
    long n = 0, k; unsigned char *p;
    long len = f->varreCh > 0 ? f->varreCh : MKVASS_VARRE_CH;
    if (f->segFim > 0 && byte + len > f->segFim) len = (long)(f->segFim - byte);
    if (len < 16) return -1;
    if (!ritmoPgs(f, byte, &len, 16)) return -1;
    p = range(f, byte, len, &n);
    if (!p) return -1;
    for (k = 0; k + 16 <= n; k++) {
      int ut = 0, ti = 0, tt = 0; long tam, tn; unsigned long v;
      if (p[k] != 0x1F || p[k + 1] != 0x43 || p[k + 2] != 0xB6 || p[k + 3] != 0x75) continue;
      tam = lerTam(p + k + 4, n - k - 4, &ut);
      if (tam == -1 || (tam > 0 && f->segFim > 0 && byte + k + 4 + ut + tam > f->segFim + 1)) continue;
      if (lerId(p + k + 4 + ut, n - k - 4 - ut, &ti) != ID_TIMESTAMP) continue;
      tn = lerTam(p + k + 4 + ut + ti, n - k - 4 - ut - ti, &tt);
      if (tn < 1 || tn > 8 || k + 4 + ut + ti + tt + tn > n) continue;
      v = lerUint(p + k + 4 + ut + ti + tt, tn);
      *ts = segundosDe(f, v);
      free(p);
      return byte + k;
    }
    free(p);
    // Sem Cluster na janela: segue (a janela e menor que um Cluster de 4K).
    byte += n > 8 ? n - 8 : n;
    if (n < len) return -1;
  }
  return -1;
}

// Poe o cursor do modo sem Cues onde a janela [pos - atras, pos + janela]
// pede. Fica como esta se o cursor ja serve; usa o que ja foi lido quando o
// playhead voltou para dentro de um trecho coberto; senao SALTA: estima o
// byte por bitrate (Duration do Info) e ressincroniza no proximo Cluster.
// Sem Duration nao ha salto: a varredura segue sequencial (limitada pela
// janela, entao um seek longo espera o playhead... e a rede).
static void posicionarVarredura(Fio *f, double pos) {
  Ponto *p = &f->pontos[0];
  double alvo = pos - MKVASS_VARRE_ATRAS_SEG / 3.0, ts = -1.0;
  const Cob *c;
  Off byte, b = -1; int tent;
  if (f->varreTs >= 0.0 && f->varreTs >= pos - MKVASS_VARRE_ATRAS_SEG &&
      f->varreTs <= pos + MKVASS_VARRE_JANELA_SEG) return;
  // Ja lemos o tempo do playhead: continua do fim daquele trecho.
  c = cobNoTempo(f, pos);
  if (c) { p->cursor = c->b1; p->cursorTs = -1.0; f->varreTs = c->t1; f->varreClFim = c->b1; return; }
  if (alvo <= 0.0) { p->cursor = f->primeiroCluster; p->cursorTs = -1.0; f->varreTs = 0.0; f->varreClFim = -1; return; }
  if (f->varreDur <= 1.0 || f->segFim <= f->primeiroCluster) return;
  byte = f->primeiroCluster + (Off)((double)(f->segFim - f->primeiroCluster) * (alvo / f->varreDur));
  for (tent = 0; tent < 4; tent++) {
    if (byte < f->primeiroCluster) byte = f->primeiroCluster;
    if (byte >= f->segFim) byte = f->segFim - MKVASS_VARRE_CH;
    b = ressincronizar(f, byte, &ts);
    if (b < 0) return;
    // Aceita ate 60 s antes do alvo (custa varrer isso) e nunca depois dele.
    if (ts <= alvo + 2.0 && ts >= alvo - 60.0) break;
    byte = b + (Off)((alvo - ts) * (double)(f->segFim - f->primeiroCluster) / f->varreDur);
    if (ts > alvo) byte -= MKVASS_VARRE_CH;   // errou para a frente: recua um pouco mais
  }
  if (b < 0) return;
  c = cobQueContem(f, b);
  if (c) { p->cursor = c->b1; f->varreTs = c->t1; f->varreClFim = c->b1; }
  else   { p->cursor = b; f->varreTs = ts; f->varreClFim = -1; }
  p->cursorTs = -1.0;
  f->varreSaltou = 1;
  f->scanNext = 0;   // a divida do ritmo era da posicao anterior
  printf("[mkvass] varredura saltou para %.0f s (byte %lld, alvo %.0f s, playhead %.0f s)\n",
         f->varreTs, p->cursor, alvo, pos);
  fflush(stdout);
}

// Varre o trecho do ponto i: do seu Cluster ate o Cluster do ponto seguinte
// (ou so este Cluster, quando a lista veio da propria faixa). Le em janelas
// de MKVASS_VARRE_CH e PULA os blocos de outras faixas que passam da janela:
// o proximo pedido comeca no fim deles, sem baixar o payload de video. Cada
// bloco da faixa vai para o corpo pelo mesmo lerBloco do caminho indexado.
// PARA quando um Cluster comeca depois de `tLim` (fim da janela de midia),
// guardando o cursor para retomar dali. Devolve 1 quando terminou o trecho,
// 3 quando parou na janela (ou a troca de faixa interrompeu), 0 se a rede
// falhou, -2 numa resposta curta.
// Pelo indice: o bloco no offset `rel` dos dados do Cluster `pos` ja veio pelo
// CueRelativePosition de outro ponto. Ler o Cluster inteiro nao o repete.
static int relJaColhido(const Fio *f, Off pos, long rel) {
  int k;
  if (f->varredura) return 0;
  for (k = 0; k < f->nPontos; k++)
    if (f->pontos[k].cluster == pos && f->pontos[k].rel == rel && f->pontos[k].colhido == 1) return 1;
  return 0;
}

static int varrerTrecho(Fio *f, int i, double tLim) {
  // A janela VIVE no Fio: o trecho seguinte costuma comecar dentro dela
  // (cauda do Range anterior), e uma janela local por trecho rebaixava isso.
  Janela *wp = &f->jan;
  Off ini = f->pontos[i].cursor > 0 ? f->pontos[i].cursor : f->pontos[i].cluster;
  Off o = ini, fim = varreFim(f, i); long t0 = agoraMs();
  unsigned long cueTempo = f->pontos[i].tempo;
  double tsIni = -1.0, tsFim = -1.0;
  int r = 3, clusters = 0, blocos = 0, terminou = 0;
  f->diag.scan_state = MKVASS_SCAN_READING;
  // O Cluster do cursor ja e conhecido e continua fora da janela: nada a
  // fazer, e sem rede — cada poll ocioso custava uma janela de 512 KB.
  if (f->pontos[i].cursor > 0 && f->pontos[i].cursorTs >= 0.0 && tLim > 0.0 &&
      f->pontos[i].cursorTs > tLim) return 3;
  while (fim <= 0 || o < fim) {
    const unsigned char *p; long disp, tam; Off dados, clFim; int ui = 0, ut = 0, g;
    unsigned long id; ClCache cl;
    if (!minhaVez(f)) goto sair;
    // Modo sem Cues: o que ja foi lido (antes de um salto) e pulado.
    if (f->varreInteira && f->nCob) {
      const Cob *c = cobQueContem(f, o);
      if (c) {
        if (tsIni >= 0.0) cobAdicionar(f, ini, o, tsIni, tsFim);
        ini = o = c->b1; tsIni = tsFim = c->t1; f->varreTs = c->t1; f->varreClFim = c->b1;
        if (c->t1 > tLim) goto sair;
        continue;
      }
    }
    g = garantir(f, wp, o, 16, fim, &p, &disp);
    if (g == 2) break;
    if (g != 1) { r = g; goto sair; }
    id = lerId(p, disp, &ui);
    if (!id) { if (f->diagLog) f->diag.parse_errors++; break; }
    tam = lerTam(p + ui, disp - ui, &ut);
    if (tam == -1) { if (f->diagLog) f->diag.parse_errors++; break; }
    if (id != ID_CLUSTER) {
      // Pelo indice (colherCluster) o CueClusterPosition TEM de ser um
      // Cluster; outra coisa ali e indice errado, e andar dali ate achar um
      // leria o arquivo.
      if (!f->varredura) { f->trechoSemCluster = 1; break; }
      if (tam == -2) break;             // tamanho desconhecido fora de Cluster: sem como pular
      o += ui + ut + tam; continue;
    }
    dados = o + ui + ut;
    // Tamanho desconhecido (-2): o fim real NAO e o limite de varreFim (a
    // proxima Cue ou o fim do Segment) — pode haver outro Cluster sem Cue
    // antes dele e um Range ate aquele limite atravessaria a borda EBML.
    // Fica 0: cada pedido para em limIndefinido e a borda aparece quando o
    // laco interno ve o id do proximo Cluster.
    clFim = tam == -2 ? 0 : dados + tam;
    if (clFim > 0 && fim > 0 && clFim > fim) clFim = fim;
    cl.pos = o; cl.hdr = ui + ut; cl.ts = 0; cl.temTs = 0;
    // O Timestamp e o primeiro filho: decide AQUI se o Cluster ainda esta na
    // janela. Fora dela, o cursor fica no comeco do Cluster e o fio dorme.
    { long ctam2, cab2; int cui2 = 0, cut2 = 0;
      Off limCab = clFim > 0 ? clFim : limIndefinido(dados, fim);
      g = garantir(f, wp, dados, 16, limCab, &p, &disp);
      if (g == 1 && lerId(p, disp, &cui2) == ID_TIMESTAMP) {
        ctam2 = lerTam(p + cui2, disp - cui2, &cut2); cab2 = cui2 + cut2;
        if (ctam2 > 0 && ctam2 <= 8 && garantir(f, wp, dados, cab2 + ctam2, limCab, &p, &disp) == 1) {
          double ts = segundosDe(f, lerUint(p + cab2, ctam2));
          if (tLim > 0.0 && ts > tLim) {
            f->pontos[i].cursor = cl.pos; f->pontos[i].cursorTs = ts;
            goto sair;
          }
          f->varreTs = ts; f->varreClFim = clFim;
          if (tsIni < 0.0) tsIni = ts;
          tsFim = ts;
        }
      } else if (g != 1 && g != 2) { r = g; goto sair; } }
    clusters++;
    o = dados;
    while (clFim <= 0 || o < clFim) {
      long ctam, cab; Off cfim; int cui = 0, cut = 0; unsigned long cid;
      Off lim = clFim > 0 ? clFim : limIndefinido(o, fim);
      if (!minhaVez(f)) goto sair;
      g = garantir(f, wp, o, 16, lim, &p, &disp);
      if (g == 2) { o = clFim > 0 ? clFim : o; if (clFim <= 0) fim = o; break; }
      if (g != 1) { r = g; goto sair; }
      cid = lerId(p, disp, &cui);
      if (!cid) { if (f->diagLog) f->diag.parse_errors++; o = clFim > 0 ? clFim : o; if (clFim <= 0) fim = o; break; }
      // Borda real do Cluster de tamanho desconhecido: outro Cluster nao
      // pode ser filho deste — o id aqui e o COMECO do proximo Cluster.
      if (clFim <= 0 && cid == ID_CLUSTER) { clFim = o; f->varreClFim = o; break; }
      ctam = lerTam(p + cui, disp - cui, &cut);
      if (ctam < 0) { if (f->diagLog) f->diag.parse_errors++; o = clFim > 0 ? clFim : o; if (clFim <= 0) fim = o; break; }
      cab = cui + cut; cfim = o + cab + ctam;
      if (cid == ID_TIMESTAMP && ctam > 0 && ctam <= 8) {
        g = garantir(f, wp, o, cab + ctam, lim, &p, &disp);
        if (g == 1) { cl.ts = lerUint(p + cab, ctam); cl.temTs = 1; }
        else if (g != 2) { r = g; goto sair; }
      } else if ((cid == ID_SIMPLEBLOCK || cid == ID_BLOCKGROUP) && ctam > 0) {
        // So o cabecalho do bloco decide se e da faixa; o payload de video
        // fica onde esta.
        long peek = cab + ctam; if (peek > 40) peek = 40;
        g = garantir(f, wp, o, peek, lim, &p, &disp);
        if (g == 1 && ctam <= MKVASS_VARRE_BLOCO && blocoDaFaixa(f, p, disp) &&
            !relJaColhido(f, cl.pos, (long)(o - dados))) {
          // O tamanho do bloco ja veio do cabecalho EBML: cfim e borda real
          // DESTE Cluster, nao do seguinte — o teto de limIndefinido vale para
          // sondar a borda, nao para um bloco identificado. Com lim aqui o
          // garantir truncaria precisa a 64 KiB e lerBloco leria alem do
          // Range devolvido. E sem o bloco inteiro na janela, pula sem ler.
          Off limBloco = clFim > 0 ? clFim : (fim > 0 && cfim > fim ? fim : cfim);
          g = garantir(f, wp, o, cab + ctam, limBloco, &p, &disp);
          if (g == 1 && disp >= cab + ctam) {
            if (lerBloco(f, p, cab + ctam, &cl, cueTempo) > 0) blocos++;
            // A primeira fala vai ja; as seguintes no ritmo de MKVASS_ENTREGA_MS.
            if (f->sujo && (!f->primeiraFala || agoraMs() - f->ultEntrega >= MKVASS_ENTREGA_MS))
              entregar(f);
          } else if (g != 1 && g != 2) { r = g; goto sair; }
        } else if (g != 1 && g != 2) { r = g; goto sair; }
      }
      o = cfim;
    }
    // Cluster inteiro lido: o cursor avanca (o ponto retoma daqui se parar).
    f->pontos[i].cursor = o; f->pontos[i].cursorTs = -1.0;
    if (!f->varreEncadeia) break;
  }
  // Fim do trecho. No modo sem Cues so conta como terminado se a cobertura
  // for continua do primeiro Cluster ao fim do Segment (sem buracos de salto).
  if (f->varreInteira) {
    if (tsIni >= 0.0) cobAdicionar(f, ini, o, tsIni, tsFim);
    tsIni = -1.0;
    f->pontos[i].cursor = fim > 0 ? fim : o;
    terminou = cobCompleta(f);
  } else terminou = 1;
  r = terminou ? 1 : 3;
sair:
    if (f->varreInteira && tsIni >= 0.0) cobAdicionar(f, ini, o, tsIni, tsFim);
  if (terminou) {
    f->pontos[i].colhido = 1; f->nColhidos++;
    if (f->nColhidos <= 3 || (blocos && !f->imagem))
      printf("[mkvass] trecho %d/%d varrido: %d Cluster(s), %d bloco(s) da faixa, %ld ms\n",
             i + 1, f->nPontos, clusters, blocos, agoraMs() - t0);
  }
  return r;
}

// Proximo trecho da varredura DENTRO da janela: o Cluster que contem o
// playhead entra sempre; depois os que comecam ate `janela` s a frente; atras,
// so ate MKVASS_VARRE_ATRAS_SEG. Fora disso: -1, e o fio dorme. E isto que
// impede a varredura de baixar o arquivo inteiro.
static int proximoVarre(const Fio *f, double pos) {
  int i, ult = -1;
  for (i = 0; i < f->nPontos; i++) {
    if (segundosDe(f, f->pontos[i].tempo) <= pos) ult = i; else break;
  }
  for (i = 0; i < f->nPontos; i++) {
    double t = segundosDe(f, f->pontos[i].tempo);
    if (f->pontos[i].colhido) continue;
    if (t > pos + (f->lateral ? MKVASS_LATERAL_SEG : MKVASS_VARRE_JANELA_SEG)) break;
    if (i != ult && t < pos - MKVASS_VARRE_ATRAS_SEG) continue;
    return i;
  }
  return -1;
}

static void dormir(Fio *f, long ms) {
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  if (f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar) {
    struct timespec rt; clock_gettime(CLOCK_REALTIME, &rt);
    rt.tv_nsec += ms * 1000000L;
    while (rt.tv_nsec >= 1000000000L) { rt.tv_sec++; rt.tv_nsec -= 1000000000L; }
    pthread_cond_timedwait(&estadoDoFio(f)->sinal, &estadoDoFio(f)->trava, &rt);
  }
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
}

// --- pre-busca: adocao ------------------------------------------------------------

static void prebuscaFase(Fio *f, int fase) {
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  if (f->g == estadoDoFio(f)->geracao) estadoDoFio(f)->nColhidos = f->nColhidos;   // o player loga o que chegou
  if (f->g == estadoDoFio(f)->geracao && estadoDoFio(f)->prebuscaFase) estadoDoFio(f)->prebuscaFase = fase;
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
}

// Definida antes de lerTracks: quando a faixa escolhida na pre-busca e TEXTO
// simples, o player e solto na hora (fase 2) — a TV desenha a nativa enquanto
// os cues chegam em segundo plano. A colheita segue normalmente.
static void prebuscaTextoSoltar(Fio *f) {
  prebuscaFase(f, 2);
  printf("[mkvass] pre-busca de texto: video solto, colheita segue em segundo plano\n");
  fflush(stdout);
}

// faixas.c pediu esta mesma faixa (mkvass_iniciar_ordinal com a url e o
// ordinal da pre-busca): o fio passa a entregar a legenda desta geracao, com
// o que ja colheu, sem pedir nada de novo.
static void verAdocao(Fio *f) {
  int adotou = 0;
  if (!f->prebusca) return;
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  if (f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar && estadoDoFio(f)->adotar) {
    f->prebusca = 0; f->legG = estadoDoFio(f)->adotarLegG;
    f->herdar = 0; f->segurar = 0; f->entregas = 0;
    estadoDoFio(f)->adotar = 0; estadoDoFio(f)->prebusca = 0;
    if (estadoDoFio(f)->prebuscaFase == 1) estadoDoFio(f)->prebuscaFase = 2;
    adotou = 1;
  }
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  if (!adotou) return;
  if (!f->texto) assrender_preaquecer();
  printf("[mkvass] pre-busca ADOTADA (ordinal %d): %d/%d blocos ja colhidos, %zu bytes de corpo, "
         "%ld ms desde a pre-busca\n", f->ordinal, f->nColhidos, f->nPontos, f->corpoTam, agoraMs() - f->t0);
  fflush(stdout);
  // "Desde a escolha" passa a contar da adocao: e o que a pessoa ve.
  f->t0 = agoraMs();
  if (f->corpo && f->corpoTam) f->sujo = 1;
}

// A pre-busca chegou ao fim do que devia ler antes do video: solta o player
// (fase 2) e DORME sem tocar a rede ate ser adotada (1) ou trocada/parada (0).
static int esperarAdocao(Fio *f) {
  prebuscaFase(f, 2);
  while (minhaVez(f)) {
    verAdocao(f);
    if (!f->prebusca) return 1;
    dormir(f, 250);
  }
  return 0;
}

// O laco da VARREDURA (separado do laco indexado de proposito: aquele colhe
// a faixa inteira em segundo plano porque cada fala custa 1 KB; este NUNCA
// sai da janela porque cada segundo custa um segundo de video).
//   - so trechos em [pos - atras, pos + janela]; seek -> a janela muda e o
//     proximo trecho e o da nova posicao (no modo sem Cues, salto por bitrate);
//   - PAUSA enquanto o buffer de video a frente < MKVASS_VARRE_FOLGA_SEG
//     (o player informa por mkvass_folga; sem informacao nao pausa);
//   - uma linha por minuto com os bytes varridos.
// Devolve 1 quando fechou COMPLETO; 0 quando saiu (parar, troca, rede).
static double alcanceFrente(const Fio *f);
static int varrerLaco(Fio *f) {
  long ultLog = agoraMs(), bytesMarca, pausas = 0;
  int pausado = 0;
  pthread_mutex_lock(&estadoDoFio(f)->trava); bytesMarca = estadoDoFio(f)->bytes; pthread_mutex_unlock(&estadoDoFio(f)->trava);
  while (minhaVez(f)) {
    double pos, folga; int i, ocioso = 0;
    verAdocao(f);
    pthread_mutex_lock(&estadoDoFio(f)->trava);
    pos = estadoDoFio(f)->pos; folga = estadoDoFio(f)->folga; estadoDoFio(f)->nColhidos = f->nColhidos;
    pthread_mutex_unlock(&estadoDoFio(f)->trava);
    avancarFontes(f, 0);
    if (!f->imagem && folga >= 0.0 && folga < MKVASS_VARRE_FOLGA_SEG) {
      if (!pausado) {
        pausado = 1; pausas++;
        printf("[mkvass] varredura PAUSADA: buffer de video %.0f s a frente (< %.0f s)\n",
               folga, MKVASS_VARRE_FOLGA_SEG);
        fflush(stdout);
      }
      f->diag.scan_state = MKVASS_SCAN_VIDEO;
      ocioso = 1;
    } else {
      if (pausado) {
        pausado = 0;
        printf("[mkvass] varredura retomada: buffer de video %.0f s a frente\n", folga);
        fflush(stdout);
      }
      f->posRef = pos;
      if (f->varreInteira) posicionarVarredura(f, pos);
      i = proximoVarre(f, pos);
      // Pre-busca: a janela a frente de onde o video vai comecar ja foi lida.
      if (f->prebusca && (i < 0 || (f->pontos[i].cursorTs >= 0.0 &&
                                    f->pontos[i].cursorTs > pos + alcanceFrente(f)))) {
        entregar(f);
        printf("[mkvass] pre-busca pronta (varredura): cursor %.0f s, %ld ms\n", f->varreTs, agoraMs() - f->t0);
        fflush(stdout);
        if (!esperarAdocao(f)) return 0;
        entregar(f);
        continue;
      }
      if (i < 0) { ocioso = 1; f->diag.scan_state = MKVASS_SCAN_WINDOW; }
      else if (f->pontos[i].cursor > 0 && f->pontos[i].cursorTs >= 0.0 &&
               f->pontos[i].cursorTs > pos + (f->lateral ? MKVASS_LATERAL_SEG : MKVASS_VARRE_JANELA_SEG)) ocioso = 1;
      else {
        int r;
        f->posRef = pos;
        r = varrerTrecho(f, i, pos + (f->lateral ? MKVASS_LATERAL_SEG : f->prebusca ? MKVASS_PREBUSCA_SEG : MKVASS_VARRE_JANELA_SEG));
        if (r == -2) {
          if (definirEstadoSeAtual(f, MKVASS_NOGO_REDE)) {
            printf("[mkvass] Range curto na varredura: desistindo\n"); fflush(stdout);
          }
          return 0;
        }
        if (r == 0) {
          if (f->restoRecusado) {
            if (definirEstadoSeAtual(f, MKVASS_NOGO_RESTO)) {
              printf("[mkvass] varredura: o servidor recusou o resto (HTTP %d, curl %d, %s)\n",
                     f->ultSt, f->ultErro, momentoVideo(f));
              fflush(stdout);
            }
            return 0;
          }
          if (f->falhas >= MKVASS_FALHAS_MAX) {
            if (definirEstadoSeAtual(f, f->definitivo ? MKVASS_NOGO_HTTP : MKVASS_NOGO_REDE)) {
              printf("[mkvass] %d Ranges falhados seguidos na varredura: parando esta tentativa "
                     "(HTTP %d, curl %d)\n", f->falhas, f->ultSt, f->ultErro);
              fflush(stdout);
            }
            return 0;
          }
          recuar(f);
        }
        if (r == 3) { ocioso = 1; f->diag.scan_state = MKVASS_SCAN_WINDOW; }
      }
    }
    if (f->sujo && (!f->primeiraFala || ocioso || agoraMs() - f->ultEntrega >= MKVASS_ENTREGA_MS))
      entregar(f);
    if (agoraMs() - ultLog >= 60000L) {
      long bytes;
      pthread_mutex_lock(&estadoDoFio(f)->trava); bytes = estadoDoFio(f)->bytes; pthread_mutex_unlock(&estadoDoFio(f)->trava);
      printf("[mkvass] varredura: %ld KB no ultimo minuto, cursor %.0f s, playhead %.0f s, "
             "buffer %.0f s, %d/%d trechos, pausas %ld\n",
             (bytes - bytesMarca) / 1024, f->varreTs, pos, folga, f->nColhidos, f->nPontos, pausas);
      fflush(stdout);
      bytesMarca = bytes; ultLog = agoraMs();
    }
    if (f->nColhidos >= f->nPontos) {
      if (f->prebusca && !esperarAdocao(f)) return 0;
      if (avancarFontes(f, 2)) entregar(f);
      buscarFontesAdiadas(f);
      entregar(f);
      // Fala que nao coube no corpo (#384): o que ha nao e a faixa inteira, e
      // um sidecar "completo" o repetiria em toda reabertura.
      if (!f->corpoCortou) gravarSidecar(f, 1, 0);
      pthread_mutex_lock(&estadoDoFio(f)->trava);
      if (f->g == estadoDoFio(f)->geracao) estadoDoFio(f)->nColhidos = f->nColhidos;
      pthread_mutex_unlock(&estadoDoFio(f)->trava);
      if (!definirEstadoSeAtual(f, MKVASS_COMPLETO)) return 0;
      printf("[mkvass] varredura completa: %d trecho(s), %ld Ranges, %ld ms desde a escolha (pausas %ld)\n",
             f->nPontos, estadoDoFio(f)->pedidos, agoraMs() - f->t0, pausas);
      fflush(stdout);
      return 1;
    }
    publicarDiagnostico(f);
    if (ocioso) { if (!pausado) buscarFontesAdiadas(f); dormir(f, 250); }
  }
  return 0;
}

// Ponto sem posicao util (rel = -1): le o Cluster do CueClusterPosition
// INTEIRO — pelo mesmo leitor da varredura, que pula o payload de video maior
// que a janela sem baixa-lo — e tira de la todo bloco da faixa. Um Cluster so,
// e nao a cadeia de Clusters da varredura. Todo ponto pendente do mesmo
// Cluster sai junto. Devolve como colherGrupo.
static int colherCluster(Fio *f, int i) {
  int k, r;
  f->trechoSemCluster = 0;
  r = varrerTrecho(f, i, 0.0);
  if (r == 3) return 1;                 // troca de faixa no meio: o laco ve
  if (r != 1) return r;
  if (f->trechoSemCluster) {
    // O indice nao apontava um Cluster: insistir nao ajuda.
    f->pontos[i].colhido = 2; f->nColhidos--;
    return 1;
  }
  for (k = 0; k < f->nPontos; k++)
    if (k != i && f->pontos[k].cluster == f->pontos[i].cluster && f->pontos[k].colhido != 1) {
      f->pontos[k].colhido = 1; f->nColhidos++;
    }
  return 1;
}

// Colhe o grupo de pontos [i..j] (mesmo Cluster, proximos) num Range so.
// Marca cada um como colhido (1) ou desistido (2). Devolve 1 se a rede
// respondeu.
static int colherGrupo(Fio *f, int i, int j) {
  const ClCache *cl = NULL;
  Off ini; long n = 0, len; unsigned char *p; int k, r;
  // Na varredura quem colhe e varrerLaco; este caminho e o indexado.
  if (f->pontos[i].rel < 0) return colherCluster(f, i);
  cl = clusterVisto(f, f->pontos[i].cluster);
  // A pre-busca pediu o palpite antes de outro grupo ensinar o cabecalho
  // deste Cluster: usa o que ja veio em vez de pedir outro Range.
  if (cl && temPre(f, f->pontos[i].cluster + 5 + f->pontos[i].rel,
                   7 + f->pontos[j].rel - f->pontos[i].rel + MKVASS_BLOCO)) cl = NULL;
  if (!cl) {
    r = colherPorPalpite(f, i, j);
    if (r != 2) return r;
    cl = cluster(f, f->pontos[i].cluster);
  }
  if (!cl) {
    // Range falhou (NULL) ou o cue nao aponta para um Cluster: no segundo
    // caso o indice mente e insistir nao ajuda.
    if (f->falhas) return 0;
    for (k = i; k <= j; k++) f->pontos[k].colhido = 2;
    return 1;
  }
  ini = f->pontos[i].cluster + cl->hdr + f->pontos[i].rel;
  // Mesmo Cluster (grupoFim): a distancia e a dos `rel`, nunca de GB.
  len = (long)(f->pontos[j].cluster + cl->hdr + f->pontos[j].rel + MKVASS_BLOCO - ini);
  p = range(f, ini, len, &n);
  if (!p) return 0;
  // Um 206 curto nao e um bloco invalido: e uma resposta truncada. Nao
  // transforme isso em "desistido", pois os desistidos contam como completos
  // e poderiam fechar um sidecar sem o texto. O worker converte o caso em
  // NOGO_REDE apos a politica de falhas, preservando o fallback nativo.
  if (n < len) { free(p); return -2; }
  r = colherDoBuffer(f, i, j, p, n, ini, cl);
  free(p);
  return r;
}

// Entrega o corpo ao overlay. legenda_definir_corpo REFAZ o vetor de cues do
// zero a partir do corpo inteiro, em vez de um "anexar" incremental — e por
// escolha: o vetor precisa continuar ordenado e com a maior duracao
// recalculada. Documentos grandes custam mais que um quadro (#412), por
// isso os lotes seguintes nao seguram a trava lida pelo player.
// A entrega e por LOTE (uma vez por passada do laco), nao por
// bloco.
//
// Na PRIMEIRA entrega o mutex de S fica preso. Conferir a geracao, soltar o
// mutex e so entao chamar legenda_definir_corpo deixava a troca de faixa entrar
// no meio: o fio velho publicava cues antigos depois que o novo ja era atual.
// legenda_definir_corpo so toma a trava interna de legenda e nao chama mkvass,
// portanto esta ordem nao forma ciclo com os chamadores.
// SO A PRIMEIRA entrega passa fontes e carrega do zero. As seguintes sao o
// mesmo documento com mais eventos: legenda_atualizar_corpo troca a faixa do
// libass sem apagar o quadro em tela. Antes, TODA entrega (uma por passada, a
// cada 1-2 s enquanto colhia) apagava a legenda, desligava o libass e
// reenviava as fontes — o pisca "por lote".
// Serializa so os coletores: uma retomada pode herdar legG, entao o lote
// velho deve terminar antes da primeira publicacao do coletor novo.
static pthread_mutex_t entregaTrava = PTHREAD_MUTEX_INITIALIZER;

/* FONTES SOB DEMANDA (16/11/2026, fontefamilias.h). No .tpk o libass so
 * recebe as fontes anexadas que o documento pede (Fontname dos estilos, \fn
 * dos eventos); cada uma entra uma vez. Cada entrega rele o corpo inteiro
 * (o lote novo pode trazer um \fn que nenhum evento anterior usava) e manda
 * as fontes recem-pedidas ANTES do corpo, para o evento que as usa ja
 * nascer com elas. Fora do .tpk, todas, como sempre. Sem memoria para a
 * marcacao: todas tambem. */
#if ASS_NOVO
static void anexadaNome(const char *nome, void *u) {
  FonteFamilias *s = u;
  if (!fontefam_tem(s, nome)) fontefam_por(s, nome, strlen(nome));
}
// Diagnostic (owner 18/11, log 10): the families the script asks for that no
// attached font provides -> libass draws them with the app's fonts (Arial).
// Logged when that list grows, so "missing fonts" can be told apart from
// "fonts not here yet".
static void logarSemFonte(Fio *f) {
  char lista[600] = "";
  int n = 0, i;
  size_t u = 0;
  if (!f->nFontes || !f->familias.n) return;
  if (!f->anexadasLidas) {
    f->anexadasLidas = 1;
    for (i = 0; i < f->nFontes; i++)
      fontefam_nomes(f->fontes[i].dados, (size_t)f->fontes[i].tam, anexadaNome, &f->anexadas);
  }
  for (i = 0; i < f->familias.n; i++) {
    if (fontefam_tem(&f->anexadas, f->familias.nomes[i])) continue;
    n++;
    if (u < sizeof lista - 80) u += (size_t)snprintf(lista + u, sizeof lista - u, "%s%s", u ? ", " : "", f->familias.nomes[i]);
  }
  if (n <= f->semFonteN) return;
  f->semFonteN = n;
  printf("[mkvass] %d familia(s) pedida(s) sem fonte anexada (o libass usa as do app): %s\n", n, lista);
  fflush(stdout);
}
#endif

static void entregarFontes(Fio *f, const char *corpo, int primeira) {
  int i, dadas = 0, novas = 0;
  double mb = 0, mbTotal = 0;
#if ASS_NOVO
  if (f->nFontes > 0 && !f->fonteDada) f->fonteDada = (unsigned char *)calloc((size_t)f->nFontes, 1);
  if (f->fonteDada) {
    // Every attached font already in libass: nothing left to look for in the body.
    for (i = 0; i < f->nFontes && f->fonteDada[i]; i++) {}
    if (i < f->nFontes) fontefam_varrer(&f->familias, corpo, strlen(corpo));
  }
#else
  (void)corpo;
#endif
  if (!primeira && !f->fonteDada) return;   // fora do .tpk: tudo foi na primeira
  for (i = 0; i < f->nFontes; i++) {
    mbTotal += f->fontes[i].tam / 1048576.0;
    if (f->fonteDada && f->fonteDada[i]) { dadas++; mb += f->fontes[i].tam / 1048576.0; continue; }
    if (f->fonteDada && !fontefam_quer(&f->familias, f->fontes[i].dados, (size_t)f->fontes[i].tam)) continue;
    assrender_adicionar_fonte(f->fontes[i].nome, f->fontes[i].dados, (size_t)f->fontes[i].tam);
    if (f->fonteDada) f->fonteDada[i] = 1;
    dadas++; novas++; mb += f->fontes[i].tam / 1048576.0;
  }
  if (f->fonteDada && (primeira || novas) && f->nFontes)
    printf("[mkvass] fontes sob demanda: %d de %d anexadas no libass (%.1f de %.1f MB; %d familias pedidas)%s\n",
           dadas, f->nFontes, mb, mbTotal, f->familias.n, primeira ? "" : ", \\fn novo no lote");
#if ASS_NOVO
  if (f->fonteDada && f->nFontes) logarSemFonte(f);
#endif
}

static int entregarCorpoSeAtual(Fio *f, const char *corpo) {
  int ok = 0, travado = 1;
  pthread_mutex_lock(&entregaTrava);
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  if (f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar) {
    if (!f->entregas && !(f->herdar && legenda_ligada_em(f->legG))) {
      // Primeira carga: so se a legenda ainda e da geracao que a escolha
      // deixou. Outro dono no meio (externa, outra faixa, desligada) = este
      // corpo e de uma faixa que saiu.
      if (legenda_geracao() == f->legG) {
        unsigned g, velha = f->legG;
        assrender_limpar_fontes();
        if (f->fonteDada) memset(f->fonteDada, 0, (size_t)f->nFontes);   // a lista do libass recomeca aqui
        entregarFontes(f, corpo, 1);
        g = legenda_definir_corpo_se(corpo, f->legG);
        if (g) { f->legG = g; ok = 1; estadoDoFio(f)->fontesLegG = f->nFontes ? g : 0; }
        /* The same track loaded again (the attached fonts arrived: logs 13
         * and 15, owner 19/11/2026): the Signs & Songs matching follows it to
         * the new generation. It stayed on the first one, so no line was ever
         * looked up ("lookups=0"). */
        if (g && f->sinaisDitos) asssinais_trocar_geracao(velha, g);
      }
    } else {
      // #412: parse/recriacao do ASS pode levar >120 ms. O quadro usa
      // estadoDoFio(f)->trava em passo/folga/estado; nao espera pelo documento inteiro.
      // A geracao da legenda e conferida atomicamente por *_corpo_se e
      // pelo assrender. `f` pertence apenas a este coletor.
      pthread_mutex_unlock(&estadoDoFio(f)->trava);
      travado = 0;
      if (legenda_geracao() == f->legG) entregarFontes(f, corpo, 0);
      ok = legenda_atualizar_corpo_se(corpo, f->legG);
    }
    if (ok) f->entregas++;
    else if (f->entregas >= 0) {
      printf("[mkvass] lote da faixa %d DESCARTADO: a legenda trocou de dono (geracao %u)\n",
             f->faixa, f->legG);
      fflush(stdout);
      f->entregas = -1000000;     // loga uma vez; nunca volta a ser a primeira
    }
    /* Signs & Songs (asssinais.h): the generation this track's lines live
     * under is known now. ASS only (texto/imagem have no styled lines). */
    if (ok && !f->sinaisDitos && !f->texto && !f->imagem) {
      f->sinaisDitos = 1;
      asssinais_definir(f->legG, f->trilhaSinais, f->faixaSinais, f->escala);
    }
  }
  if (travado) pthread_mutex_unlock(&estadoDoFio(f)->trava);
  pthread_mutex_unlock(&entregaTrava);
  return ok;
}

static int contarEventos(const Fio *f) {
  int n = 0; const char *p = f->corpo;
  const char *marca = f->texto ? " --> " : "\nDialogue: ";
  size_t passo = strlen(marca);
  while (p && (p = strstr(p, marca)) != NULL) { n++; p += passo; }
  return n;
}

// ponytail: um snapshot por fonte, limitado ao corpo existente. Sem cache de rede novo.
static void guardarReferencia(Fio *f) {
  LegendaDocumento *doc = NULL;
  // Faixas menores seguem pelo coletor completo de sempre. Este desvio so
  // cobre o indice que ja excede o teto de 7999 eventos do legref/AutoSync.
  if (f->nPontos >= 8000 && f->corpo && !f->texto && !f->varredura && !f->indiceCortado &&
      !f->corpoCortou && !f->refInvalida) {
    int a = 0, melhor = 0, de = 0, ate = 0;
    // Maior sequencia sem buracos. Cortes conservadores nos tempos dos cues
    // vizinhos: nunca inclui um ponto nao colhido (inclusive no mesmo tempo).
    for (int b = 0; b <= f->nPontos; b++) {
      if (b < f->nPontos && f->pontos[b].colhido == 1) continue;
      if (b - a > melhor) { melhor = b - a; de = a; ate = b; }
      a = b + 1;
    }
    if (melhor > 0) {
      LegendaDocumentoInfo info = { .flags = LEGENDA_DOC_COMPLETO | LEGENDA_DOC_JANELA };
      info.janelaInicio = de ? segundosDe(f, f->pontos[de - 1].tempo) + .01 : 0;
      info.janelaFim = ate < f->nPontos ? segundosDe(f, f->pontos[ate].tempo) - .01
                                     : segundosDe(f, f->pontos[ate - 1].tempo) + 15;
      if (info.janelaFim > info.janelaInicio) {
        snprintf(info.origem, sizeof info.origem, "Embedded");
        snprintf(info.identidade, sizeof info.identidade, "mkv-track:%d", f->faixa);
        LegendaDocumento *todo = legenda_documento_criar(f->corpo, &info);
        int n = 0, k = 0; const LegendaCue *v = legenda_documento_dados(todo, &n);
        if (todo && !(legenda_documento_info(todo)->flags & LEGENDA_DOC_COMPLETO)) n = 0;
        LegendaCue *rec = n > 0 ? malloc((size_t)n * sizeof *rec) : NULL;
        if (rec) {
          for (int i = 0; i < n; i++)
            if (v[i].inicio >= info.janelaInicio && v[i].fim <= info.janelaFim) rec[k++] = v[i];
          if (k > 0 && k < 8000) doc = legenda_documento_de_cues(rec, k, &info);
        }
        free(rec); legenda_documento_liberar(todo);
      }
    }
  }
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  if (f->g == estadoDoFio(f)->geracao) {
    legenda_documento_liberar(estadoDoFio(f)->referencia); estadoDoFio(f)->referencia = doc; doc = NULL;
    snprintf(estadoDoFio(f)->refUrl, sizeof estadoDoFio(f)->refUrl, "%s", f->urlOrig); estadoDoFio(f)->refFaixa = f->faixa;
  }
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  legenda_documento_liberar(doc);
}

static int contarDesistidos(const Fio *f);

static unsigned char *pgsRestaurar(const Fio *f, const unsigned char *b, long n, size_t *saida) {
  if (n < 0) return NULL;
  if (!f->pgsCodif) return NULL;
  return pgs_mkv_restaurar(f->pgsCodif, f->pgsTira, f->pgsTiraN, b, (size_t)n, saida);
}

// Decodifica os blocos pendentes para o armazem do desenho. O corpo vazio so
// confere (e toma) o dono do overlay: se a legenda trocou de dono, o lote some.
static void entregarImagens(Fio *f) {
  int i, n;
  if (!f->nPend) return;
  n = (f->entregas >= 0 && entregarCorpoSeAtual(f, "")) ? f->nPend : 0;
  // Decode and publish one frame at a time. A batch of compressed packets
  // can expand far beyond the 48 MiB queue limit if all bitmaps coexist.
  for (i = 0; i < n && minhaVez(f); i++) {
    PgsQuadro dec = {0};
    const unsigned char *bloco = f->pend[i].b;
    size_t tam = (size_t)f->pend[i].n;
    unsigned char *restaurado = NULL;
    double pos;
    if (f->diagLog) f->diag.decode_attempts++;
    if (f->pgsCodif) {
      restaurado = pgsRestaurar(f, bloco, f->pend[i].n, &tam);
      if (!restaurado) { if (f->diagLog) f->diag.restore_errors++; continue; }
      bloco = restaurado;
    }
    int decoded = pgs_decodificar(f->pgs, bloco, tam, &dec);
    free(restaurado);
    if (!decoded) {
      if (f->diagLog) f->diag.decode_errors++;
      // A display set the decoder rejects (owner 25/11/2026, PGS failing):
      // the first ones and then every 100th, with the first bytes.
      if (f->pgsFalhas++ < 3 || f->pgsFalhas % 100 == 0) {
        const unsigned char *b = f->pend[i].b; long m = f->pend[i].n;
        printf("[mkvass] PGS: bloco %.3f s (%ld bytes, %02x %02x %02x) recusado pelo decodificador, %ld ate agora\n",
               f->pend[i].ini, m, m > 0 ? b[0] : 0, m > 1 ? b[1] : 0, m > 2 ? b[2] : 0, f->pgsFalhas);
        fflush(stdout);
      }
      continue;
    }
    if (f->diagLog) f->diag.decoded++;
    pthread_mutex_lock(&estadoDoFio(f)->trava);
    int publica = f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar;
    pos = estadoDoFio(f)->pos;
    pthread_mutex_unlock(&estadoDoFio(f)->trava);
    if (publica) {
      if (f->diagLog && pos > f->pend[i].ini) {
        double late = pos - f->pend[i].ini;
        f->diag.late++;
        if (late > f->diag.max_lateness) f->diag.max_lateness = late;
      }
      if (f->diagLog) f->diag.emitted++;
      imgsub_por(f->legG, f->pend[i].ini, f->pend[i].fim, &dec);
    } else pgs_quadro_liberar(&dec);
  }
  if (f->diagLog) f->diag.pending_drops += f->nPend - i;
  soltarPendentes(f);
  publicarDiagnostico(f);
}

/* A big first document waits for the attached fonts (log 12, owner
 * 23/11/2026): a 7231-event partial sidecar was loaded before the fonts and
 * again after them, freezing the app 510 + 353 ms. Waits at most
 * MKVASS_ESPERA_FONTES_MS (then delivers as before); small first deliveries
 * still go at once so the first lines show fast. Fio thread. */
#ifndef MKVASS_GRANDE_EVENTOS
#define MKVASS_GRANDE_EVENTOS 1000
#endif
#ifndef MKVASS_ESPERA_FONTES_MS
#define MKVASS_ESPERA_FONTES_MS 1500L
#endif
static void esperarFontesGrande(Fio *f) {
  long t0;
  if (f->fontesCompletas || f->fontesFalharam || f->primeiraFala || f->eventosEntregues > 0 || f->prebusca) return;
  if (f->nColhidos < MKVASS_GRANDE_EVENTOS) return;
  if (f->fontesPasso != 1 && f->fontesPasso != 2 && f->fontesPasso != 4 && f->fontesPasso != 5) return;
  t0 = agoraMs();
  while (!f->fontesCompletas && !f->fontesFalharam && agoraMs() - t0 < MKVASS_ESPERA_FONTES_MS && minhaVez(f)) {
    if (f->fontesPasso == 4 || f->fontesPasso == 5) {   // deferred: ask now (one connection: nothing else in flight)
      if (f->fontesPasso == 4) { f->jobFontes = submeter(f, f->posAttachments, 64); f->fontesPasso = 1; }
      else { f->jobFontes = submeter(f, f->fontesDadosIni, f->fontesCabN); f->fontesPasso = 2; }
      if (!f->jobFontes) { f->fontesPasso = 3; break; }
    }
    if ((f->fontesPasso == 1 || f->fontesPasso == 2) && f->jobFontes && jobPronto(f->jobFontes)) {
      (void)avancarFontes(f, 1);
      continue;
    }
    if (f->fontesPasso != 1 && f->fontesPasso != 2) break;
    { struct timespec t = { 0, 20000000L }; nanosleep(&t, NULL); }
  }
  printf("[mkvass] big document (%d blocks) waited %ld ms for the attached fonts: %s\n", f->nColhidos, agoraMs() - t0,
         f->fontesCompletas ? "one load" : "not here yet, loading without them (a second load follows)");
  fflush(stdout);
}

static void entregar(Fio *f) {
  int n;
  // O snapshot independe da adocao/dono do overlay, inclusive na pre-busca.
  if (f->sujo && f->refColhidos != f->nColhidos && agoraMs() - f->refUltima >= MKVASS_ENTREGA_MS) {
    guardarReferencia(f); f->refUltima = agoraMs(); f->refColhidos = f->nColhidos;
  }
  // Pre-busca nao adotada: colhe, mas o overlay ainda nao e deste fio.
  if (f->prebusca) { verAdocao(f); if (f->prebusca) return; }
  if (f->imagem) { entregarImagens(f); f->sujo = 0; return; }
  if (!f->sujo || !f->corpo) return;
  // TV desenhando por enquanto: so religa o overlay com fala NOVA (ver
  // mkvass_retomar_segurando). A faixa completa solta sempre.
  if (f->segurar) {
    if (f->nColhidos <= f->colhidosIni && f->nColhidos + contarDesistidos(f) < f->nPontos) return;
    f->segurar = 0;
  }
  // Orfao (a legenda trocou de dono): nem reparseia. A colheita segue para o
  // sidecar, que a proxima escolha desta faixa aproveita.
  if (f->entregas < 0) { f->sujo = 0; return; }
  esperarFontesGrande(f);
  if (!entregarCorpoSeAtual(f, f->corpo)) return;
  f->sujo = 0; f->ultEntrega = agoraMs();
  n = contarEventos(f);
  if (n > 0 && !f->primeiraFala) {
    f->primeiraFala = 1;
    printf("[mkvass] primeira entrega com fala: %d eventos, %ld ms desde a escolha (playhead %.1f s, %ld Ranges)\n",
           n, f->ultEntrega - f->t0, f->posRef, estadoDoFio(f)->pedidos);
    fflush(stdout);
  }
  f->eventosEntregues = n;
}

// Restaura um sidecar parcial: corpo e bits. Devolve 1 se serviu.
static int restaurarParcial(Fio *f, const char *sc) {
  const char *bits = sc + strlen(MARCA_PARCIAL), *nl = strchr(bits, '\n');
  int i;
  if (!nl || (int)(nl - bits) != f->nPontos) return 0;   // indice mudou: ignora
  free(f->corpo); f->corpo = NULL; f->corpoTam = f->corpoCap = 0;
  if (!corpoAnexar(f, nl + 1, strlen(nl + 1))) return 0;
  f->nColhidos = 0;
  for (i = 0; i < f->nPontos; i++) {
    f->pontos[i].colhido = bits[i] == '1' ? 1 : 0;
    if (bits[i] == '1') f->nColhidos++;
  }
  f->sujo = 1;
  return 1;
}

// Pontos em que o modulo desistiu (o indice apontava para algo que nao era um
// bloco desta faixa). Contam como feitos para o "completo".
static int contarDesistidos(const Fio *f) {
  int i, n = 0;
  for (i = 0; i < f->nPontos; i++) if (f->pontos[i].colhido == 2) n++;
  return n;
}

// --- #384: corpo em janela ---------------------------------------------------
//
// A faixa de um anime com karaoke e letreiro quadro a quadro nao cabe inteira:
// no relato, os 8000 eventos da ABERTURA ja eram 9,6 MB de corpo. Enquanto o
// corpo cabe (MKVASS_CORPO_ALTO), nada muda: a faixa inteira e colhida em
// segundo plano e o sidecar fecha completo. Quando passa, o que esta LONGE do
// playhead sai do corpo e os pontos correspondentes voltam a fila (colhido =
// 0); dali em diante so se colhe em volta do playhead, e um seek colhe de
// novo o que tinha saido. "Completo" so acontece se tudo estiver colhido ao
// mesmo tempo — com a faixa em janela, nao acontece, e nao deve.
//
// Antes, o que nao cabia era recusado em silencio (corpoAnexar devolvia 0 e o
// ponto ficava marcado como colhido), sempre do bloco N em diante.

// Inicio, em segundos, de uma linha "Dialogue: Layer,H:MM:SS.cc,..." do corpo
// (o formato que anexarEvento escreve). < 0 quando a linha nao e um evento.
// Na mao e nao com sscanf: ha libc em que sscanf mede a string INTEIRA a cada
// chamada, e aqui a string e o corpo de varios MB.
static double inicioDaLinha(const char *l, const char *fim) {
  const char *p; long v[4] = { 0, 0, 0, 0 }; int k = 0, dig = 0;
  if (fim - l < 20 || memcmp(l, "Dialogue: ", 10)) return -1.0;
  p = memchr(l + 10, ',', (size_t)(fim - l - 10));
  if (!p) return -1.0;
  for (p++; p < fim; p++) {
    if (*p >= '0' && *p <= '9') {
      if (v[k] > 1000000L) return -1.0;
      v[k] = v[k] * 10 + (*p - '0'); dig++;
    } else if (dig && ((*p == ':' && k < 2) || (*p == '.' && k == 2))) { k++; dig = 0; }
    else if (dig && *p == ',' && k == 3) return (double)v[0] * 3600.0 + (double)v[1] * 60.0 + (double)v[2] + (double)v[3] / 100.0;
    else return -1.0;
  }
  return -1.0;
}

// Fim do evento, lido com os mesmos limites e regras do inicio.
static double fimDaLinha(const char *l, const char *fim) {
  const char *p; long v[4] = { 0, 0, 0, 0 }; int k = 0, dig = 0;
  if (inicioDaLinha(l, fim) < 0.0) return -1.0;
  p = memchr(l + 10, ',', (size_t)(fim - l - 10));
  p = memchr(p + 1, ',', (size_t)(fim - p - 1));
  if (!p) return -1.0;
  for (p++; p < fim; p++) {
    if (*p >= '0' && *p <= '9') {
      if (v[k] > 1000000L) return -1.0;
      v[k] = v[k] * 10 + (*p - '0'); dig++;
    } else if (dig && ((*p == ':' && k < 2) || (*p == '.' && k == 2))) { k++; dig = 0; }
    else if (dig && *p == ',' && k == 3) return (double)v[0] * 3600.0 + (double)v[1] * 60.0 + (double)v[2] + (double)v[3] / 100.0;
    else return -1.0;
  }
  return -1.0;
}

// Os pontos a manter para a janela [a, b] s: o intervalo [*i0, *i1) do indice
// (ordenado por tempo) e os cortes *ta / *tb em segundos. Cada corte cai no
// MEIO de uma folga de pelo menos MKVASS_DESPEJO_FOLGA_SEG entre dois pontos,
// andando para FORA ate achar uma: assim a linha de um ponto mantido nunca e
// lida como de fora (o inicio da linha e o do ponto arredondado a centesimos),
// e nenhuma fala sai do corpo com o ponto ainda marcado, nem fica no corpo com
// o ponto de volta a fila (que a colheria em dobro).
static void limitesDaJanela(const Fio *f, double a, double b, int *i0, int *i1, double *ta, double *tb) {
  int n = f->nPontos, i, j;
  for (i = 0; i < n && segundosDe(f, f->pontos[i].tempo) < a; i++) {}
  while (i > 0 && i < n && segundosDe(f, f->pontos[i].tempo) -
                           segundosDe(f, f->pontos[i - 1].tempo) < MKVASS_DESPEJO_FOLGA_SEG) i--;
  for (j = i; j < n && segundosDe(f, f->pontos[j].tempo) <= b; j++) {}
  while (j > 0 && j < n && segundosDe(f, f->pontos[j].tempo) -
                           segundosDe(f, f->pontos[j - 1].tempo) < MKVASS_DESPEJO_FOLGA_SEG) j++;
  *i0 = i; *i1 = j;
  *ta = i <= 0 ? -1e300 : i >= n ? 1e300
      : (segundosDe(f, f->pontos[i - 1].tempo) + segundosDe(f, f->pontos[i].tempo)) / 2.0;
  *tb = j >= n ? 1e300 : j <= 0 ? -1e300
      : (segundosDe(f, f->pontos[j - 1].tempo) + segundosDe(f, f->pontos[j].tempo)) / 2.0;
}

// Linhas antes de ta que ainda estao na tela em pos seguram o ponto colhido
// do mesmo centesimo de inicio (1 -> 3). Pontos no mesmo centesimo nao dizem
// qual linha e de qual, entao a posse e do centesimo: ficaLinha mantem toda
// linha dele, e nenhum ponto fica marcado sem a sua fala. Ponto de Cluster
// inteiro (rel < 0) colhe falas de outros tempos e nao e segurado.
static int primeiroNoCs(const Fio *f, int i0, long long cs) {
  int lo = 0, hi = i0;
  while (lo < hi) {
    int meio = lo + (hi - lo) / 2;
    if (llround(segundosDe(f, f->pontos[meio].tempo) * 100.0) < cs) lo = meio + 1;
    else hi = meio;
  }
  return lo;
}

static void marcarAtivos(Fio *f, const char *ev, const char *fim, double ta, int i0, double pos) {
  const char *l = ev;
  while (l < fim) {
    const char *nl = memchr(l, '\n', (size_t)(fim - l)), *prox = nl ? nl + 1 : fim;
    double t = inicioDaLinha(l, prox);
    if (t >= 0.0 && t < ta && fimDaLinha(l, prox) > pos) {
      long long cs = llround(t * 100.0);
      int k;
      for (k = primeiroNoCs(f, i0, cs); k < i0 && llround(segundosDe(f, f->pontos[k].tempo) * 100.0) == cs; k++)
        if (f->pontos[k].colhido == 1 && f->pontos[k].rel >= 0) f->pontos[k].colhido = 3;
    }
    l = prox;
  }
}

// A linha fica com os cortes [ta, tb), ou antes de ta se ainda esta na tela
// ou se o seu centesimo foi segurado por marcarAtivos. Linha que nao e evento
// (ou cujo tempo nao se le) fica sempre.
static int ficaLinha(const Fio *f, const char *l, const char *prox, double ta, double tb, int i0, double pos) {
  double t = inicioDaLinha(l, prox);
  long long cs;
  int k;
  if (t < 0.0) return 1;
  if (t >= tb) return 0;
  if (t >= ta || fimDaLinha(l, prox) > pos) return 1;
  cs = llround(t * 100.0);
  for (k = primeiroNoCs(f, i0, cs); k < i0 && llround(segundosDe(f, f->pontos[k].tempo) * 100.0) == cs; k++)
    if (f->pontos[k].colhido == 3) return 1;
  return 0;
}

// Bytes que ficam com a mesma regra do despejo (marca, conta, desmarca).
static size_t bytesNaJanela(Fio *f, const char *ev, const char *fim, double ta, double tb, int i0, double pos) {
  size_t fica = 0; const char *l = ev;
  int k;
  marcarAtivos(f, ev, fim, ta, i0, pos);
  while (l < fim) {
    const char *nl = memchr(l, '\n', (size_t)(fim - l)), *prox = nl ? nl + 1 : fim;
    if (ficaLinha(f, l, prox, ta, tb, i0, pos)) fica += (size_t)(prox - l);
    l = prox;
  }
  for (k = 0; k < i0; k++) if (f->pontos[k].colhido == 3) f->pontos[k].colhido = 1;
  return fica;
}

// Tira do corpo o que esta longe de `pos` e devolve os pontos a fila. So no
// caminho indexado de ASS: a varredura tem o laco proprio (ja preso a janela)
// e uma faixa de texto simples nao chega a este tamanho.
static void despejar(Fio *f, double pos) {
  double atras = MKVASS_MANTER_ATRAS_SEG, frente = MKVASS_MANTER_FRENTE_SEG, ta, tb;
  char *ev, *fim, *l, *w; size_t cab, antes = f->corpoTam;
  int i, i0, i1, saiu = 0;
  if (f->texto || f->varredura || !f->corpo || !f->nPontos) return;
  ev = strstr(f->corpo, CORPO_EVENTOS);
  if (!ev) return;
  ev += sizeof CORPO_EVENTOS - 1;
  cab = (size_t)(ev - f->corpo);
  fim = f->corpo + f->corpoTam;
  for (;;) {
    limitesDaJanela(f, pos - atras, pos + frente, &i0, &i1, &ta, &tb);
    if (cab + bytesNaJanela(f, ev, fim, ta, tb, i0, pos) <= (size_t)(MKVASS_CORPO_ALTO / 2) ||
        (atras <= MKVASS_ATRAS_SEG && frente <= MKVASS_URGENTE_SEG)) break;
    atras /= 2.0;  if (atras < MKVASS_ATRAS_SEG) atras = MKVASS_ATRAS_SEG;
    frente /= 2.0; if (frente < MKVASS_URGENTE_SEG) frente = MKVASS_URGENTE_SEG;
  }
  marcarAtivos(f, ev, fim, ta, i0, pos);
  for (l = w = ev; l < fim; ) {
    char *nl = memchr(l, '\n', (size_t)(fim - l)), *prox = nl ? nl + 1 : fim;
    if (ficaLinha(f, l, prox, ta, tb, i0, pos)) { if (w != l) memmove(w, l, (size_t)(prox - l)); w += prox - l; }
    l = prox;
  }
  f->corpoTam = (size_t)(w - f->corpo);
  f->corpo[f->corpoTam] = 0;
  for (i = 0; i < f->nPontos; i++) {
    if (f->pontos[i].colhido == 3) f->pontos[i].colhido = 1;
    else if ((i < i0 || i >= i1) && f->pontos[i].colhido == 1) { f->pontos[i].colhido = 0; saiu++; }
  }
  f->nColhidos -= saiu; f->despejados += saiu; f->despejos++;
  // TV desenhando por enquanto (segurar): a fala nova continua sendo "mais do
  // que ha agora", nao "mais do que havia antes do despejo".
  if (f->colhidosIni > f->nColhidos) f->colhidosIni = f->nColhidos;
  f->janela = 1; f->manterFrente = frente; f->despejoPos = pos;
  if (f->corpoTam == antes) return;      // nada longe do playhead: nem log
  f->sujo = 1;
  // As dez primeiras e depois uma a cada dez: tocando uma abertura densa o
  // despejo se repete a cada minuto ou dois.
  if (f->despejos <= 10 || f->despejos % 10 == 0) {
    printf("[mkvass] corpo em janela (despejo %ld, playhead %.0f s): de %zu para %zu KB, ficam %d/%d blocos "
           "entre %.0f e %.0f s — o resto da faixa volta quando o playhead chegar\n",
           f->despejos, pos, antes / 1024, f->corpoTam / 1024, f->nColhidos, f->nPontos,
           i0 < f->nPontos ? segundosDe(f, f->pontos[i0].tempo) : 0.0,
           i1 > 0 ? segundosDe(f, f->pontos[i1 - 1].tempo) : 0.0);
    fflush(stdout);
  }
}

// Ate onde a frente do playhead a colheita vai. Em janela, com o corpo ja
// acima do alvo do despejo (metade de MKVASS_CORPO_ALTO), nao alem do que o
// ultimo despejo manteve: colher mais longe seria baixar o que o proximo
// despejo joga fora. Abaixo do alvo ha espaco, e vale a janela de sempre.
// --- assperf "Read subs from local relay" ------------------------------------
//
// O mkvfix ja passa o arquivo INTEIRO ao player da TV pelo 127.0.0.1 (so troca
// o TrackType das legendas escondidas). Os blocos da legenda vem nesse fluxo,
// segundos a frente do playhead (o buffer do player). O mkvfix os separa
// (mkvass_relay_bloco) e o fio de colheita os aproveita aqui: o ponto do
// indice que bate (Cluster + CueRelativePosition + tempo) vira colhido SEM
// Range nenhum ao CDN — a fala chega antes e o TorBox recebe menos pedidos.
// Bloco sem ponto que bata e descartado (nunca vira fala "solta").
typedef struct { long long clPos, blkPos; int clHdr, temTs; unsigned long clTs; unsigned char *b; long n; double t; } RelayBloco;
#define RELAY_MAX 8192
#define RELAY_BYTES (8L << 20)
static pthread_mutex_t relayTrava = PTHREAD_MUTEX_INITIALIZER;
static RelayBloco relayFila[RELAY_MAX];
static int relayIni, relayN;
static long relayBytes;
/* ESTACIONADOS (dono 26/10: as falas depois da cena do celular, 22:20,
 * chegavam 0,4-2,5 s tarde). O player da TV le bem mais que 12 s a frente; em
 * janela o colhedor jogava fora o que passava do alcance (log 8: 8226 blocos
 * vistos, 3393 usados) e a cena seguinte dependia de Ranges ao CDN, que nao
 * davam conta da cena densa. Agora o bloco longe espera aqui (so o fio de
 * colheita mexe) e entra quando o playhead chega perto — sem rede nenhuma. */
/* Cap: ASSPERF_PARQUE (6 MB on the .tpk; 0 = thrown away, as elsewhere). */
static pthread_mutex_t parqueTrava = PTHREAD_MUTEX_INITIALIZER;   // depois de relayTrava, nunca antes
static RelayBloco *relayParque;
static int relayParqueN, relayParqueCap;
static long relayParqueBytes;
static void relayParqueLimpar(void) {
  int i;
  pthread_mutex_lock(&parqueTrava);
  for (i = 0; i < relayParqueN; i++) free(relayParque[i].b);
  relayParqueN = 0; relayParqueBytes = 0;
  pthread_mutex_unlock(&parqueTrava);
}
static int relayFaixa;          // faixa do fio que colhe agora (0 = nenhum); atomico
static MkvassPreparo *relayDono;

int mkvass_relay_faixa(void) {
  if (!ass_novo_ligado()) return 0;
  return __atomic_load_n(&relayFaixa, __ATOMIC_ACQUIRE);
}

void mkvass_relay_bloco(long long clPos, int clHdr, unsigned long clTs, int temTs,
                        long long blkPos, const unsigned char *b, long n) {
  RelayBloco *r; int vazia; MkvassPreparo *dono = NULL;
  if (!b || n <= 0 || n > (1L << 20)) return;
  pthread_mutex_lock(&relayTrava);
  /* Cheia: fica o que ja esta (o mais perto do playhead), sai o que chega —
   * antes saia o mais velho, justo o que a tela ia pedir primeiro. */
  if (relayN >= RELAY_MAX || (relayN && relayBytes + n > RELAY_BYTES)) { pthread_mutex_unlock(&relayTrava); return; }
  r = &relayFila[(relayIni + relayN) % RELAY_MAX];
  r->b = malloc((size_t)n);
  if (!r->b) { pthread_mutex_unlock(&relayTrava); return; }
  memcpy(r->b, b, (size_t)n); r->n = n;
  r->clPos = clPos; r->clHdr = clHdr; r->clTs = clTs; r->temTs = temTs; r->blkPos = blkPos;
  vazia = relayN == 0;
  relayN++; relayBytes += n;
  if (vazia && relayDono) dono = reterEstado(relayDono);
  pthread_mutex_unlock(&relayTrava);
  // Acorda o fio que dorme esperando a posicao andar.
  if (dono) {
    pthread_mutex_lock(&dono->trava); pthread_cond_broadcast(&dono->sinal); pthread_mutex_unlock(&dono->trava);
    soltarEstado(dono);
  }
}

static void relayLimpar(void) {
  pthread_mutex_lock(&relayTrava);
  while (relayN) { free(relayFila[relayIni].b); relayFila[relayIni].b = NULL; relayIni = (relayIni + 1) % RELAY_MAX; relayN--; }
  relayBytes = 0;
  relayParqueLimpar();   // so o fio de colheita (relayLigar / relayDrenar) chega aqui
  pthread_mutex_unlock(&relayTrava);
}

/* BLOCKS SEEN BEFORE THE PICK (owner 23/11/2026, log 11: "after I select a
 * track, the subtitles don't show up until I seek forward"). The relay used
 * to read the stream only while a harvest was on, so the blocks already in
 * the TV player's buffer when a track was picked (tens of seconds ahead of
 * the playhead) had gone by unread: they could only come by Range, late, and
 * a seek (the TV reading those bytes again) was what made them appear. Now
 * mkvfix hands over every block of the hidden ASS tracks; with no harvest on
 * that track they wait here (the newest RELAY_ANTES_BYTES), and a harvest
 * that starts takes its track's blocks into the queue at once. */
#define RELAY_ANTES_MAX   4096
#define RELAY_ANTES_BYTES (4L << 20)
typedef struct { RelayBloco r; long trk; } RelayAntes;
static RelayAntes relayAntes[RELAY_ANTES_MAX];   // sob relayTrava
static int relayAntesIni, relayAntesN;
static long relayAntesBytes;
static void relayAntesSair_locked(void) {
  RelayAntes *a = &relayAntes[relayAntesIni];
  relayAntesBytes -= a->r.n; free(a->r.b); a->r.b = NULL;
  relayAntesIni = (relayAntesIni + 1) % RELAY_ANTES_MAX; relayAntesN--;
}
static int relayTempoRel(const unsigned char *b, long n, long *trk, int *rel);
void mkvass_relay_antes(long long clPos, int clHdr, unsigned long clTs, int temTs,
                        long long blkPos, const unsigned char *b, long n) {
  long trk = -1; int rel = 0;
  RelayAntes *a;
  if (!ass_novo_ligado() || !b || n <= 0 || n > RELAY_ANTES_BYTES / 8 || !temTs || !relayTempoRel(b, n, &trk, &rel)) return;
  pthread_mutex_lock(&relayTrava);
  /* Full: the oldest goes (the newest are the ones ahead of the playhead). */
  while (relayAntesN && (relayAntesN >= RELAY_ANTES_MAX || relayAntesBytes + n > RELAY_ANTES_BYTES)) relayAntesSair_locked();
  a = &relayAntes[(relayAntesIni + relayAntesN) % RELAY_ANTES_MAX];
  a->r.b = malloc((size_t)n);
  if (a->r.b) {
    memcpy(a->r.b, b, (size_t)n); a->r.n = n; a->trk = trk;
    a->r.clPos = clPos; a->r.clHdr = clHdr; a->r.clTs = clTs; a->r.temTs = temTs; a->r.blkPos = blkPos; a->r.t = 0;
    relayAntesN++; relayAntesBytes += n;
  }
  pthread_mutex_unlock(&relayTrava);
}
void mkvass_relay_antes_limpar(void) {
  pthread_mutex_lock(&relayTrava);
  while (relayAntesN) relayAntesSair_locked();
  relayAntesIni = 0; relayAntesBytes = 0;
  pthread_mutex_unlock(&relayTrava);
}

static void relayLigar(Fio *f, int ligar) {
  int antes = 0;
  pthread_mutex_lock(&relayTrava);
  if (ligar) {
    int k;
    if (relayDono) soltarEstado(relayDono);
    relayDono = reterEstado(estadoDoFio(f));
    __atomic_store_n(&relayFaixa, f->faixa, __ATOMIC_RELEASE);
    /* The queue starts with what the relay already saw of this track (above);
     * the rest of the old queue was another harvest's. */
    while (relayN) { free(relayFila[relayIni].b); relayFila[relayIni].b = NULL; relayIni = (relayIni + 1) % RELAY_MAX; relayN--; }
    relayBytes = 0;
    relayParqueLimpar();
    for (k = 0; k < relayAntesN && relayN < RELAY_MAX; k++) {
      RelayAntes *a = &relayAntes[(relayAntesIni + k) % RELAY_ANTES_MAX];
      RelayBloco *r;
      if (a->trk != f->faixa || !a->r.b || relayBytes + a->r.n > RELAY_BYTES) continue;
      r = &relayFila[(relayIni + relayN) % RELAY_MAX];
      *r = a->r;
      r->b = malloc((size_t)a->r.n);
      if (!r->b) break;
      memcpy(r->b, a->r.b, (size_t)a->r.n);
      relayN++; relayBytes += r->n; antes++;
    }
  } else if (relayDono == estadoDoFio(f)) {
    soltarEstado(relayDono); relayDono = NULL;
    __atomic_store_n(&relayFaixa, 0, __ATOMIC_RELEASE);
    relayParqueLimpar();   // a colheita parou (troca, aviso de memoria): os estacionados saem
  }
  pthread_mutex_unlock(&relayTrava);
  if (ligar && antes) {
    printf("[mkvass] relay: %d block(s) of track %d the TV had already read, taken without a Range\n", antes, f->faixa);
    fflush(stdout);
  }
}

// Track number e relativo de tempo de um bloco (elemento inteiro em b).
static int relayTempoRel(const unsigned char *b, long n, long *trk, int *rel) {
  int ui = 0, ut = 0, vt = 0; unsigned long id = lerId(b, n, &ui); long tam;
  const unsigned char *bl; long blN;
  if (id != ID_BLOCKGROUP && id != ID_SIMPLEBLOCK) return 0;
  tam = lerTam(b + ui, n - ui, &ut);
  if (tam < 4 || ui + ut + tam > n) return 0;
  bl = b + ui + ut; blN = tam;
  if (id == ID_BLOCKGROUP) {
    Iter it = { bl, tam, 0 }; unsigned long gid; const unsigned char *gd; long gt;
    bl = NULL;
    while (proximo(&it, &gid, &gd, &gt)) if (gid == ID_BLOCK) { bl = gd; blN = gt; break; }
    if (!bl) return 0;
  }
  *trk = lerVint(bl, blN, &vt);
  if (*trk < 0 || vt + 3 > blN) return 0;
  *rel = (int)(short)((bl[vt] << 8) | bl[vt + 1]);
  return 1;
}

// O fio de colheita usa o que o mkvfix viu. Devolve quantos pontos colheu;
// *urgente = 1 se algum e da cena de agora (entregar ja).
static int relayDrenar(Fio *f, double pos, int *urgente) {
  RelayBloco loc[256];
  int n = 0, i, usados = 0, fonte;
  *urgente = 0;
  if (!f->pontos || f->varredura || f->imagem || f->faixa != __atomic_load_n(&relayFaixa, __ATOMIC_ACQUIRE)) {
    if (f->varredura || f->imagem) relayLimpar();
    return 0;
  }
  /* fonte 0: os estacionados que o playhead alcancou; 1: a fila do mkvfix. */
  for (fonte = 0; fonte < 2; fonte++)
  for (;;) {
    n = 0;
    if (fonte == 0) {
      int w = 0; double ate = pos + alcanceFrente(f);
      if (!f->janela) break;
      pthread_mutex_lock(&parqueTrava);
      for (i = 0; i < relayParqueN; i++) {
        RelayBloco *r = &relayParque[i];
        if (n < 256 && r->t <= ate) { relayParqueBytes -= r->n; loc[n++] = *r; continue; }
        relayParque[w++] = *r;
      }
      relayParqueN = w;
      pthread_mutex_unlock(&parqueTrava);
      if (!n) break;
    } else {
      pthread_mutex_lock(&relayTrava);
      while (relayN && n < 256) {
        loc[n++] = relayFila[relayIni];
        relayBytes -= relayFila[relayIni].n; relayFila[relayIni].b = NULL;
        relayIni = (relayIni + 1) % RELAY_MAX; relayN--;
      }
      pthread_mutex_unlock(&relayTrava);
      if (!n) break;
    }
    for (i = 0; i < n; i++) {
      RelayBloco *r = &loc[i];
      long trk = -1; int rel = 0, lo = 0, hi = f->nPontos, k, guardado = 0;
      unsigned long tempo;
      long long relPos = r->blkPos - (r->clPos + r->clHdr);
      if (!r->temTs || !relayTempoRel(r->b, r->n, &trk, &rel) || trk != f->faixa ||
          (long long)r->clTs + rel < 0) { free(r->b); continue; }
      tempo = (unsigned long)((long long)r->clTs + rel);
      // Primeiro ponto com tempo >= `tempo` (o indice e ordenado por tempo).
      while (lo < hi) { int m = (lo + hi) / 2; if (f->pontos[m].tempo < tempo) lo = m + 1; else hi = m; }
      for (k = lo; k < f->nPontos && f->pontos[k].tempo == tempo; k++) {
        Ponto *pt = &f->pontos[k];
        if (pt->cluster != r->clPos || (pt->rel != relPos && pt->rel != -1) || pt->colhido) continue;
        { double t = segundosDe(f, tempo);
          // Em janela (#384) so o que o despejo manteria: atras sai; longe a
          // frente ESPERA no estacionamento (era jogado fora).
          if (f->janela && t < pos - MKVASS_ATRAS_SEG) break;
          if (f->janela && t > pos + alcanceFrente(f)) {
            pthread_mutex_lock(&parqueTrava);
            if (relayParqueBytes + r->n <= ASSPERF_PARQUE) {
              if (relayParqueN == relayParqueCap) {
                int nc = relayParqueCap ? relayParqueCap * 2 : 1024;
                RelayBloco *nv = (RelayBloco *)realloc(relayParque, (size_t)nc * sizeof *nv);
                if (nv) { relayParque = nv; relayParqueCap = nc; }
              }
              if (relayParqueN < relayParqueCap) {
                r->t = t;
                relayParque[relayParqueN++] = *r; relayParqueBytes += r->n; guardado = 1;
              }
            }
            pthread_mutex_unlock(&parqueTrava);
            break;
          } }
        { ClCache cl; long lido;
          memset(&cl, 0, sizeof cl);
          cl.pos = r->clPos; cl.hdr = r->clHdr; cl.ts = r->clTs; cl.temTs = 1;
          lido = lerBloco(f, r->b, r->n, &cl, tempo);
          if (lido > 0) {
            pt->colhido = 1; f->nColhidos++; usados++;
            if (segundosDe(f, tempo) < pos + MKVASS_URGENTE_SEG) *urgente = 1;
          } }
        break;
      }
      if (!guardado) free(r->b);
    }
  }
  return usados;
}

static double alcanceFrente(const Fio *f) {
  // O leitor lateral conserva a janela depois de adotado por faixas.c.
  double a = f->lateral ? MKVASS_LATERAL_SEG : f->prebusca ? MKVASS_PREBUSCA_SEG : MKVASS_JANELA_SEG;
  return f->janela && f->manterFrente < a && f->corpoTam >= (size_t)(MKVASS_CORPO_ALTO / 2)
         ? f->manterFrente : a;
}

// Proximo ponto pendente pela prioridade do laco (ver trabalhar). -1 quando
// nao ha nenhum. *noJanela diz se ele esta em [ini, fim]. Com o corpo em
// janela (#384) so vale o que esta em [ini, fim]: o resto seria despejado.
// Na janela, primeiro o que comeca de MKVASS_PERTO_SEG antes do playhead em
// diante (o que esta na tela agora e o que vem); o resto de [ini, perto) por
// ultimo.
static int proximoPendente(const Fio *f, double ini, double fim, int *noJanela) {
  int i, frente = -1, atras = -1, antigo = -1;
  double pos = ini + MKVASS_ATRAS_SEG, perto = pos - MKVASS_PERTO_SEG;
  int pausa = !f->imagem && f->folgaJan >= 0.0 && f->folgaJan < MKVASS_VARRE_FOLGA_SEG;
  *noJanela = 0;
  for (i = 0; i < f->nPontos; i++) {
    double t;
    if (f->pontos[i].colhido) continue;
    t = segundosDe(f, f->pontos[i].tempo);
    // Ponto de Cluster inteiro (rel = -1): custa um Cluster de VIDEO em
    // bytes, entao segue as regras da varredura — so na janela de midia e
    // com folga de buffer. O resto da faixa continua em segundo plano.
    if (f->pontos[i].rel < 0 &&
        (pausa || t > pos + MKVASS_VARRE_JANELA_SEG || t < pos - MKVASS_VARRE_ATRAS_SEG)) continue;
    if (t >= ini && t <= fim) {
      if (t >= perto) { *noJanela = 1; return i; }
      if (antigo < 0) antigo = i;  // [ini, perto): depois do que esta na tela
      continue;
    }
    if (t > fim && antigo >= 0) break;   // ordenado por tempo: nada mais perto adiante
    if (f->janela || f->lateral) { if (t > fim) break; continue; }
    if (t > fim) { if (frente < 0) frente = i; }
    else atras = i;               // o ultimo antes de ini: o mais perto
  }
  if (antigo >= 0) { *noJanela = 1; return antigo; }
  return frente >= 0 ? frente : atras;
}

// Fim do grupo que comeca em i: vizinhos do mesmo Cluster a menos de
// MKVASS_JUNTAR. O MESMO calculo no laco e na pre-busca, senao o Range
// pedido de antemao nao casa com o que colherGrupo pede.
static int grupoFim(const Fio *f, int i) {
  int j = i;
  while (j + 1 < f->nPontos && !f->pontos[j + 1].colhido &&
         f->pontos[j + 1].cluster == f->pontos[i].cluster &&
         f->pontos[j + 1].rel >= f->pontos[i].rel &&
         f->pontos[j + 1].rel - f->pontos[i].rel < MKVASS_JUNTAR &&
         (!f->lateral || segundosDe(f, f->pontos[j + 1].tempo) <= f->posRef + MKVASS_LATERAL_SEG)) j++;
  return j;
}

// TorBox burn-in (tbburn.h, owner 12/11: a 5th connection to TorBox's CDN
// crashed it): while TorBox's stream plays, the TV player holds one connection
// and auto-sync may read once, so the reader keeps to `tetoConexoes` in total
// (its own read + prefetches). 0 = no cap (the usual MKVASS_PARALELOS).
static atomic_int tetoConexoes;
void mkvass_teto_conexoes(int n) { atomic_store(&tetoConexoes, n < 0 ? 0 : n); }
static int preBuscaMax(const Fio *f) {
  int p = f->paralelos, t = atomic_load(&tetoConexoes);
  if (t > 0 && p > t - 1) p = t - 1;
  return p;
}

// Mantem ate MKVASS_PARALELOS Ranges no ar: os proximos grupos pela mesma
// prioridade do laco (reservados com colhido = 3 so durante a escolha).
static void preBuscar(Fio *f, double pos) {
  int ii[MKVASS_PARALELOS], jj[MKVASS_PARALELOS], n, k, m, noAr = 0;
  f->posRef = pos;
  for (k = 0; k < MKVASS_PREBUSCA; k++) if (f->pre[k]) noAr++;
  for (n = 0; n < MKVASS_PARALELOS; n++) {
    int noJ, i = proximoPendente(f, pos - MKVASS_ATRAS_SEG,
                                 pos + alcanceFrente(f), &noJ);
    if (i < 0) break;
    ii[n] = i; jj[n] = grupoFim(f, i);
    for (m = ii[n]; m <= jj[n]; m++) f->pontos[m].colhido = 3;
  }
  for (k = 0; k < n; k++) for (m = ii[k]; m <= jj[k]; m++) f->pontos[m].colhido = 0;
  // Pre-busca que nao serve a nenhum dos proximos grupos (o playhead saltou,
  // ou o grupo foi colhido por outro caminho) sai, para nao ocupar lugar.
  for (m = 0; m < MKVASS_PREBUSCA; m++) {
    int serve = 0;
    if (!f->pre[m]) continue;
    for (k = 0; k < n && !serve; k++) {
      Off ini; long len; rangeDoGrupo(f, ii[k], jj[k], &ini, &len);
      serve = f->pre[m]->ini == ini && f->pre[m]->n == len;
    }
    if (!serve && jobPronto(f->pre[m])) { long t; Job *j = f->pre[m]; f->pre[m] = NULL; free(colherJob(f, j, &t)); noAr--; }
  }
  // `paralelos` cai para 1 no primeiro freio do CDN (ver falhou): sem
  // pre-busca nenhuma, o fio pede um Range por vez e o servidor ve UMA
  // conexao alem da do video. (Com a pre-busca de 1, o cabecalho de Cluster e
  // o palpite que o fio pede por conta propria ainda saiam em paralelo.)
  for (k = 0; k < n && f->paralelos > 1 && foraDoTeto(f) && noAr < preBuscaMax(f); k++) {
    Off ini; long len; int slot;
    rangeDoGrupo(f, ii[k], jj[k], &ini, &len);
    if (temPre(f, ini, len)) continue;
    for (slot = 0; slot < MKVASS_PREBUSCA && f->pre[slot]; slot++) {}
    if (slot >= MKVASS_PREBUSCA) break;
    f->pre[slot] = submeter(f, ini, len);
    if (f->pre[slot]) noAr++;
  }
}

// --- o fio -----------------------------------------------------------------------

static void *trabalhar(void *arg) {
  Fio *f = arg;
  char *sc;
  int r, fontesConfirmadas = 0;
  rede_lateral(1);

  // Espera o fio anterior morrer: os dois escreveriam o mesmo sidecar e
  // entregariam corpos ao overlay fora de ordem.
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  while (estadoDoFio(f)->vivos > 1 && f->g == estadoDoFio(f)->geracao) pthread_cond_wait(&estadoDoFio(f)->sinal, &estadoDoFio(f)->trava);
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  if (!minhaVez(f)) goto fim;

  // Pre-busca: a faixa so e conhecida depois do cabecalho, e o nome do sidecar
  // depende dela — a conferencia vem la embaixo.
  sc = NULL;
  if (!f->prebusca) {
    nomeSidecar(f->url, f->faixa, f->sidecar, sizeof f->sidecar);
    snprintf(f->sidecarFontes, sizeof f->sidecarFontes, "%s.fonts", f->sidecar);
    sc = lerSidecar(f, &fontesConfirmadas);
  }
  if (sidecarCompleto(sc)) {
    // Os eventos e anexos usam versoes/provas separadas. Um marcador de corpo
    // sem cache de fontes correspondente nao pode virar cache completo.
    if (fontesConfirmadas) {
      if (!entregarCorpoSeAtual(f, sidecarCompleto(sc))) { free(sc); goto fim; }
      if (!definirEstadoSeAtual(f, MKVASS_COMPLETO)) { free(sc); goto fim; }
      printf("[mkvass] sidecar completo %s: sem rede\n", f->sidecar);
      fflush(stdout);
      free(sc);
      goto fim;
    }
  }

  // Tentativa nova da mesma url: o endereco final que a anterior leu.
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  if (f->g == estadoDoFio(f)->geracao && estadoDoFio(f)->urlFinal[0] && strcmp(estadoDoFio(f)->urlFinal, f->url)) {
    snprintf(f->url, sizeof f->url, "%s", estadoDoFio(f)->urlFinal);
    f->finalVisto = 1;
  }
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  if (f->finalVisto) {
    char a[120], b[120];
    printf("[mkvass] url final reaproveitada: %s -> %s\n",
           rede_url_publica(f->urlOrig, a, sizeof a), rede_url_publica(f->url, b, sizeof b));
    fflush(stdout);
  }

  r = lerCabecalho(f);
  if (!r && f->prebusca) {
    // A faixa escolhida no cabecalho: agora o sidecar tem nome — o MESMO que o
    // pedido de faixas.c por ordinal usaria (a url pedida e -ordinal-1).
    // Completo: nada mais a ler; so esperar a adocao e entregar.
    char *c;
    nomeSidecar(f->urlOrig, -f->ordinal - 1, f->sidecar, sizeof f->sidecar);
    snprintf(f->sidecarFontes, sizeof f->sidecarFontes, "%s.fonts", f->sidecar);
    pthread_mutex_lock(&estadoDoFio(f)->trava);
    if (f->g == estadoDoFio(f)->geracao) estadoDoFio(f)->prebuscaOrdinal = f->ordinal;
    // Onde o player vai comecar: a janela pre-buscada comeca ali.
    if (f->g == estadoDoFio(f)->geracao && f->fracIni > 0.0 && f->varreDur > 1.0) estadoDoFio(f)->pos = f->fracIni * f->varreDur;
    pthread_mutex_unlock(&estadoDoFio(f)->trava);
    c = lerSidecar(f, &fontesConfirmadas);
    const char *cc;
    if ((cc = sidecarCompleto(c)) != NULL && fontesConfirmadas) {
      printf("[mkvass] pre-busca: sidecar completo %s, sem mais rede\n", f->sidecar);
      fflush(stdout);
      if (!esperarAdocao(f) || !entregarCorpoSeAtual(f, cc) ||
          !definirEstadoSeAtual(f, MKVASS_COMPLETO)) { free(c); goto fim; }
      free(c);
      goto fim;
    }
    sc = c;
  }
  if (!r) r = lerCues(f);
  // Rede que falhou com uma recusa definitiva: e o codigo que vai a folha.
  if (r == MKVASS_NOGO_REDE && f->definitivo) r = MKVASS_NOGO_HTTP;
  if (r == MKVASS_NOGO_REDE && f->restoRecusado) r = MKVASS_NOGO_RESTO;
  // Pre-busca que nao tem o que colher (nenhuma legenda no idioma, faixa nao
  // ASS, nao e MKV) ou que falhou: nao e no-go de ninguem — faixas.c ainda nao
  // escolheu nada. Volta a ocioso; a escolha de verdade comeca do zero.
  if (r && f->prebusca) {
    printf("[mkvass] pre-busca sem colheita: %s (HTTP %d, curl %d, %ld ms)\n",
           r == MKVASS_NOGO_NAO_MKV ? "nao e MKV" : r == MKVASS_NOGO_FAIXA ? "nenhuma faixa de texto a colher"
           : r == MKVASS_NOGO_RESTO ? "o servidor recusou o resto" : "rede ou indice",
           f->ultSt, f->ultErro, agoraMs() - f->t0);
    fflush(stdout);
    definirEstadoSeAtual(f, MKVASS_OCIOSO);
    free(sc);
    goto fim;
  }
  if (r) {
    if (!definirEstadoSeAtual(f, r)) { free(sc); goto fim; }
    printf("[mkvass] no-go %d (faixa %d): %s (HTTP %d, curl %d)\n", r, f->faixa,
           r == MKVASS_NOGO_NAO_MKV ? "nao e MKV" :
           r == MKVASS_NOGO_SEM_RANGE ? "servidor sem Range" :
           r == MKVASS_NOGO_FAIXA ? "faixa nao e ASS" :
           r == MKVASS_NOGO_SEM_INDICE ? "sem CuePoint da faixa" :
           r == MKVASS_NOGO_SEM_REL ? "sem CueRelativePosition" :
           r == MKVASS_NOGO_HTTP ? "servidor recusou" :
           r == MKVASS_NOGO_RESTO ? "servidor recusou o resto" : "rede", f->ultSt, f->ultErro);
    fflush(stdout);
    free(sc);
    goto fim;
  }
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  if (f->g != estadoDoFio(f)->geracao || estadoDoFio(f)->parar) { pthread_mutex_unlock(&estadoDoFio(f)->trava); free(sc); goto fim; }
  estadoDoFio(f)->nPontos = f->nPontos; estadoDoFio(f)->varredura = f->varredura;
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  if (f->varredura) {
    // A linha que separa as hipoteses do #92 no log de quem nao tem indice:
    // o app NAO entregou a faixa a TV, esta varrendo.
    // Sem ';' dentro do formato: a varredura-i18n anda para tras ate o ';'
    // anterior para achar o printf, e um ';' no texto a deixava sem contexto.
    printf("[mkvass] faixa %d: %s — VARREDURA de %d trecho(s) "
           "(lista=%s, baixa os Clusters e nao so as falas, Segment ate %lld)\n",
           f->faixa, f->varreInteira ? "sem indice utilizavel" : "o indice nao aponta os blocos desta faixa", f->nPontos,
           f->varreInteira ? "arquivo-inteiro" : f->varreEncadeia ? "cues-do-video" : "cues-da-faixa", f->segFim);
    fflush(stdout);
  }

  if (sc && !strncmp(sc, MARCA_PARCIAL, strlen(MARCA_PARCIAL)) && restaurarParcial(f, sc))
    printf("[mkvass] sidecar parcial: %d/%d blocos ja colhidos\n", f->nColhidos, f->nPontos);
  f->colhidosIni = f->nColhidos;
  free(sc);
  // #384: faixa maior que o que a 2.0.2 colhia inteira. So a janela do
  // playhead, pelo mesmo leitor (uma conexao, mesmo teto de Ranges, pausa no
  // freio do CDN); nunca fecha "completo" e o sidecar sai parcial.
  if (!f->varredura && f->nPontos > MKVASS_PONTOS_INTEIRA) {
    f->janela = 1; f->manterFrente = MKVASS_MANTER_FRENTE_SEG;
    pthread_mutex_lock(&estadoDoFio(f)->trava); f->despejoPos = estadoDoFio(f)->pos; pthread_mutex_unlock(&estadoDoFio(f)->trava);
    printf("[mkvass] faixa %d: %d blocos, mais que os %d colhidos inteiros — colheita SO na janela do playhead "
           "(sem faixa inteira em segundo plano, sem sidecar completo)\n",
           f->faixa, f->nPontos, MKVASS_PONTOS_INTEIRA);
    fflush(stdout);
  }
  printf("[mkvass] faixa %d: %d blocos indexados, escala %lu ns, cabecalho %zu bytes "
         "(%ld ms desde a escolha, %ld Ranges, medio %ld ms, max %ld; fontes=%d)\n",
         f->faixa, f->nPontos, f->escala, f->corpoTam, agoraMs() - f->t0, f->redeN,
         f->redeN ? f->redeMs / f->redeN : 0, f->redeMaxMs,
         // fontes: 1 pedidas ao pool (segundo plano), 3 lidas/sem anexo, 0 nada
         f->fontesPasso ? f->fontesPasso : f->fontesCompletas ? 3 : 0);
  fflush(stdout);
  entregar(f);
  if (!definirEstadoSeAtual(f, MKVASS_COLHENDO)) goto fim;

  // VARREDURA: laco proprio, preso a janela (ver varrerLaco).
  if (f->varredura) { if (varrerLaco(f)) goto fim; goto sair; }

  // O laco. Cada escolha pega o proximo ponto pendente nesta ordem: a janela
  // [pos - atras, pos + janela] em ordem de tempo; depois o resto A FRENTE; por
  // ultimo o que ficou atras, do mais perto para o mais longe. Assim a faixa
  // inteira chega em segundo plano (e o sidecar fecha completo), mas a fala
  // da proxima cena e sempre a primeira da fila. Antes so a janela era
  // colhida, e o fio dormia quando ela acabava.
  { int janelaCheia = 0; double janelaDe = -1;
  if (!f->imagem) relayLigar(f, 1);
  while (minhaVez(f)) {
    double pos, ini, fim; int i, feitos = 0, colheuAlgo = 0;
    verAdocao(f);
    pthread_mutex_lock(&estadoDoFio(f)->trava);
    if (f->g != estadoDoFio(f)->geracao || estadoDoFio(f)->parar) { pthread_mutex_unlock(&estadoDoFio(f)->trava); goto sair; }
    // Publica os colhidos ATE AGORA, contando os que o despejo devolveu a fila
    // (#384): faixas.c mede progresso por este numero crescer.
    pos = estadoDoFio(f)->pos; estadoDoFio(f)->nColhidos = f->nColhidos + (int)f->despejados; f->folgaJan = estadoDoFio(f)->folga;
    pthread_mutex_unlock(&estadoDoFio(f)->trava);
    publicarDiagnostico(f);
    // assperf: o que o mkvfix ja viu no fluxo do player entra antes de
    // qualquer Range (ver relayDrenar).
    { int urg = 0; if (relayDrenar(f, pos, &urg) && urg && !f->prebusca) entregar(f); }
    while (feitos < MKVASS_RANGES_POR_SEG && minhaVez(f)) {
      double t; int j, noJanela;
      // #384: o corpo passou do que a TV guarda. Fica a janela do playhead; o
      // que saiu volta a fila e e colhido de novo quando o playhead chegar.
      // Se nem a janela minima coube (`cheio`), nada mais entra ate o playhead
      // andar — sem isto o laco colheria e despejaria o mesmo trecho sem fim.
      if (f->corpoTam > (size_t)MKVASS_CORPO_ALTO) {
        if (!f->cheio || fabs(pos - f->despejoPos) >= 1.0) despejar(f, pos);
        f->cheio = f->corpoTam > (size_t)MKVASS_CORPO_ALTO;
        if (f->cheio) break;
      } else {
        f->cheio = 0;
        // Ja em janela e o playhead foi para longe (seek, ou minutos tocando):
        // o que ficou do trecho antigo sai, e abre espaco para a janela cheia.
        if (f->janela && fabs(pos - f->despejoPos) > MKVASS_MANTER_FRENTE_SEG) despejar(f, pos);
      }
      ini = pos - MKVASS_ATRAS_SEG;
      fim = pos + alcanceFrente(f);
      { int urg = 0; if (relayDrenar(f, pos, &urg) && urg && !f->prebusca) entregar(f); }
      if (buscarFontesCedo(f)) entregar(f);
      i = proximoPendente(f, ini, fim, &noJanela);
      // Pre-busca: a janela dos primeiros minutos esta colhida. Solta o video
      // e espera a adocao sem rede; o resto da faixa vem depois, adotada.
      if (f->prebusca && (i < 0 || !noJanela)) {
        printf("[mkvass] pre-busca pronta: janela %.0f-%.0f s, %d/%d blocos, %ld Ranges, %ld ms "
               "(fontes: %s)\n", ini, fim, f->nColhidos, f->nPontos, f->redeN, agoraMs() - f->t0,
               f->fontesCompletas ? "lidas" : f->fontesFalharam ? "indisponiveis"
               : f->fontesPasso >= 4 ? "adiadas" : "a caminho");
        fflush(stdout);
        if (!esperarAdocao(f)) goto sair;
        entregar(f);
        break;
      }
      if (i < 0) {
        f->diag.scan_state = !f->imagem && f->folgaJan >= 0 &&
            f->folgaJan < MKVASS_VARRE_FOLGA_SEG && f->semRel
            ? MKVASS_SCAN_VIDEO : MKVASS_SCAN_WINDOW;
        publicarDiagnostico(f);
        break;
      }
      if (!noJanela && (!janelaCheia || janelaDe != pos)) {
        janelaCheia = 1; janelaDe = pos;
        printf("[mkvass] janela %.0f-%.0f s colhida: %ld ms desde a escolha, %d/%d blocos, %ld Ranges "
               "(medio %ld ms, max %ld), palpites %d (falhos %d), tarde %d, antes do playhead %d\n",
               ini, fim, agoraMs() - f->t0, f->nColhidos, f->nPontos, estadoDoFio(f)->pedidos,
               f->redeN ? f->redeMs / f->redeN : 0, f->redeMaxMs,
               f->palpites, f->palpitesFalhos, f->atrasados, f->perdidos);
        fflush(stdout);
        // Janela colhida: as fontes adiadas (uma conexao so) vem antes do
        // resto da faixa, que e segundo plano de verdade.
        if (buscarFontesAdiadas(f)) entregar(f);
      }
      t = segundosDe(f, f->pontos[i].tempo);
      // Junta os vizinhos do mesmo Cluster que cabem em MKVASS_JUNTAR.
      f->posRef = pos;
      j = grupoFim(f, i);
      // Os proximos grupos ja vao para o pool enquanto este e lido.
      preBuscar(f, pos);
      avancarFontes(f, 0);
      f->posRef = pos;
      { int colheu = colherGrupo(f, i, j);
      if (colheu == -2) {
        if (definirEstadoSeAtual(f, MKVASS_NOGO_REDE)) {
          printf("[mkvass] Range curto: desistindo sem completar a faixa\n");
          fflush(stdout);
        }
        goto sair;
      }
      if (!colheu) {
        if (f->restoRecusado) {
          if (definirEstadoSeAtual(f, MKVASS_NOGO_RESTO)) {
            printf("[mkvass] o servidor recusou o resto: parando esta tentativa (HTTP %d, curl %d, %s)\n",
                   f->ultSt, f->ultErro, momentoVideo(f));
            fflush(stdout);
          }
          goto sair;
        }
        // #308: curl 28, 429 e 5xx sao o CDN pedindo calma, nao o fim da faixa.
        // PAUSA a leitura lateral (10 s, dobrando ate 60 s) em vez de falhar:
        // a faixa nao vai para a TV, e o video fica com a conexao so para ele.
        // #385: conexao recusada (curl 6/7/35) e o mesmo pedido, ja na primeira.
        if (f->falhas >= MKVASS_FALHAS_MAX && !f->definitivo &&
            (f->ultErro == 28 || f->ultSt == 429 || f->ultSt >= 500 || conexaoRecusada(f->ultErro))) {
          f->pausaMs = f->pausaMs ? (f->pausaMs * 2 > MKVASS_PAUSA_CDN_MAX_MS ? MKVASS_PAUSA_CDN_MAX_MS : f->pausaMs * 2) : MKVASS_PAUSA_CDN_INI_MS;
          __atomic_add_fetch(&pausasCdn, 1, __ATOMIC_RELAXED);
          printf("[mkvass] CDN pediu calma (HTTP %d, curl %d): leitura da legenda em pausa %ld ms\n",
                 f->ultSt, f->ultErro, f->pausaMs);
          fflush(stdout);
          f->falhas = 1;
          esperarMs(f, f->pausaMs);
          continue;
        }
        if (f->falhas >= MKVASS_FALHAS_MAX) {
          if (definirEstadoSeAtual(f, f->definitivo ? MKVASS_NOGO_HTTP : MKVASS_NOGO_REDE)) {
            printf("[mkvass] %d Ranges falhados seguidos: parando esta tentativa (HTTP %d, curl %d)\n",
                   f->falhas, f->ultSt, f->ultErro);
            fflush(stdout);
          }
          goto sair;
        }
        recuar(f);
      } else { colheuAlgo = 1; f->pausaMs = 0; }
      }
      feitos++;
      // Fala da cena de agora: ao overlay ja, sem esperar a passada.
      if (t < pos + MKVASS_URGENTE_SEG ||
          agoraMs() - f->ultEntrega >= (f->janela ? MKVASS_ENTREGA_JANELA_MS : MKVASS_ENTREGA_MS))
        entregar(f);
      // O playhead pode ter saltado (seek) durante o Range: reprioriza.
      pthread_mutex_lock(&estadoDoFio(f)->trava);
      pos = estadoDoFio(f)->pos;
      pthread_mutex_unlock(&estadoDoFio(f)->trava);
    }
    // Em janela a entrega do fim da passada tambem espera (ver
    // MKVASS_ENTREGA_JANELA_MS); a urgente, acima, nao.
    if (!f->janela || agoraMs() - f->ultEntrega >= MKVASS_ENTREGA_JANELA_MS) entregar(f);
    pthread_mutex_lock(&estadoDoFio(f)->trava);
    if (f->g != estadoDoFio(f)->geracao || estadoDoFio(f)->parar) { pthread_mutex_unlock(&estadoDoFio(f)->trava); goto sair; }
    estadoDoFio(f)->nColhidos = f->nColhidos + (int)f->despejados;
    pthread_mutex_unlock(&estadoDoFio(f)->trava);
    // #384: indice cortado ou fala que nao coube = a faixa NAO esta inteira,
    // por mais que todo ponto conhecido esteja marcado. Fica colhendo (ocioso).
    if (!f->indiceCortado && !f->corpoCortou &&
        f->nColhidos + contarDesistidos(f) >= f->nPontos) {
      soltarPrebusca(f);
      // Faixa inteira colhida ainda na pre-busca (episodio curto, rede boa):
      // espera a adocao antes de fechar, senao o fio morreria com tudo e
      // faixas.c comecaria outro do zero.
      if (f->prebusca && !esperarAdocao(f)) goto sair;
      // O sidecar completo exige as fontes: espera o pedido delas.
      if (avancarFontes(f, 2)) entregar(f);
      if (buscarFontesAdiadas(f)) entregar(f);
      // Tudo o que o indice tinha. Os desistidos (2) contam como feitos: o
      // indice apontava para algo que nao era um bloco desta faixa.
      gravarSidecar(f, 1, 0);
      if (!definirEstadoSeAtual(f, MKVASS_COMPLETO)) goto fim;
      printf("[mkvass] completo: %d/%d blocos, %ld Ranges, %ld ms desde a escolha "
             "(palpites %d, falhos %d; tarde %d, antes do playhead %d)\n",
             f->nColhidos, f->nPontos, estadoDoFio(f)->pedidos, agoraMs() - f->t0,
             f->palpites, f->palpitesFalhos, f->atrasados, f->perdidos);
      fflush(stdout);
      goto fim;
    }
    if (!feitos || !colheuAlgo) {
      // Ocioso com a janela colhida: e a hora das fontes adiadas.
      if (!feitos && buscarFontesAdiadas(f)) entregar(f);
      // Nada pendente que a rede devolvesse: espera a posicao andar.
      pthread_mutex_lock(&estadoDoFio(f)->trava);
      if (f->g == estadoDoFio(f)->geracao && !estadoDoFio(f)->parar) {
        // CLOCK_MONOTONIC no cond exigiria pthread_condattr_setclock, que o
        // sysroot do webOS 4 nao garante; um timeout de 250 ms por REALTIME
        // erra pouco e o laco tolera.
        struct timespec rt; clock_gettime(CLOCK_REALTIME, &rt);
        rt.tv_nsec += 250L * 1000000L;
        if (rt.tv_nsec >= 1000000000L) { rt.tv_sec++; rt.tv_nsec -= 1000000000L; }
        pthread_cond_timedwait(&estadoDoFio(f)->sinal, &estadoDoFio(f)->trava, &rt);
      }
      pthread_mutex_unlock(&estadoDoFio(f)->trava);
    }
  } }
sair:
  relayLigar(f, 0);
  // Saiu antes do fim (parar, troca de faixa, rede): guarda o que ha para a
  // proxima abertura nao repetir os Ranges ja pagos.
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  if (f->g == estadoDoFio(f)->geracao) estadoDoFio(f)->nColhidos = f->nColhidos + (int)f->despejados;
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  if (f->nColhidos > 0 && estadoDe(estadoDoFio(f)) != MKVASS_COMPLETO) gravarSidecar(f, 0, 1);

fim:
  relayLigar(f, 0);
  guardarReferencia(f);
  soltarPrebusca(f);
  free(f->jan.p); f->jan.p = NULL; f->jan.n = 0;
  soltarPendentes(f);
  f->diag.throttled = 0; f->diag.scan_state = MKVASS_SCAN_IDLE;
  publicarDiagnostico(f);
  // A pre-busca acabou de qualquer jeito: o player nao espera mais por ela.
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  if (f->g == estadoDoFio(f)->geracao) {
    if (estadoDoFio(f)->prebuscaFase == 1) estadoDoFio(f)->prebuscaFase = 2;
    if (f->prebusca) estadoDoFio(f)->prebusca = 0;
  }
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  if (f->jobFontes) { long t; free(colherJobDe(f, f->jobFontes, &t, 1)); f->jobFontes = NULL; }
  pthread_mutex_lock(&estadoDoFio(f)->trava);
  estadoDoFio(f)->vivos--;
  pthread_cond_broadcast(&estadoDoFio(f)->sinal);
  pthread_mutex_unlock(&estadoDoFio(f)->trava);
  soltarPendentes(f); free(f->pend); pgs_liberar(f->pgs); free(f->pgsTira);
  free(f->pontos); free(f->corpo); liberarFontes(f); fontefam_liberar(&f->familias); fontefam_liberar(&f->anexadas); soltarEstado(f->dono); free(f);
  return NULL;
}

// --- API ---------------------------------------------------------------------------

// `escolher` != NULL: PRE-BUSCA (numeroFaixa 0; a faixa sai do cabecalho).
static int iniciarFioDe(MkvassPreparo *s, const char *url, int numeroFaixa, int herdar, int segurar,
                      MkvassEscolher escolher, double fracIni) {
  Fio *f; pthread_t t;
  if (!url || !*url || rede_url_local(url) || (numeroFaixa == 0 && !escolher && !s->escolherCom)) return 0;
  // ADOCAO: faixas.c pede por ordinal a faixa que a pre-busca desta url ja
  // esta colhendo. Nada de fio novo: o vivo passa a entregar (verAdocao).
  if (!escolher && !s->isolado && !herdar && numeroFaixa < 0) {
    int adotou = 0, col = 0, tot = 0; long ped = 0;
    pthread_mutex_lock(&s->trava);
    if (s->prebusca && s->vivos > 0 && !s->parar && s->estado < MKVASS_NOGO &&
        s->prebuscaOrdinal == -numeroFaixa - 1 && !strcmp(s->url, url)) {
      s->adotar = 1; s->adotarLegG = legenda_geracao();
      s->faixa = numeroFaixa;
      col = s->nColhidos; tot = s->nPontos; ped = s->pedidos;
      pthread_cond_broadcast(&s->sinal);
      adotou = 1;
    }
    pthread_mutex_unlock(&s->trava);
    if (adotou) {
      printf("[mkvass] ordinal %d pedido: adota a pre-busca em curso (%d/%d blocos, %ld Ranges ja feitos)\n",
             -numeroFaixa - 1, col, tot, ped);
      fflush(stdout);
      return 1;
    }
  }
  f = calloc(1, sizeof *f);
  if (!f) return 0;
  f->dono = reterEstado(s);
  snprintf(f->url, sizeof f->url, "%s", url);
  snprintf(f->urlOrig, sizeof f->urlOrig, "%s", url);
#ifdef NV_ANDROID
  /* A fonte pode mudar enquanto esta leitura lateral continua. Os cabecalhos
   * sao copiados na abertura desta geracao; reler video_cabecalhos() em cada
   * Range mandaria a credencial da fonte nova ao servidor da fonte antiga. */
  snprintf(f->cabecalhos, sizeof f->cabecalhos, "%s", video_cabecalhos());
#endif
  f->faixa = numeroFaixa;
  f->legG = legenda_geracao();
  f->herdar = herdar;
  f->segurar = segurar;
  f->t0 = agoraMs();
  f->ordinal = -1;
  f->prebusca = escolher != NULL || (numeroFaixa == 0 && s->escolherCom);
  f->lateral = f->prebusca;
  f->escolher = escolher;
  if (s->isolado && numeroFaixa == 0 && !escolher) {
    f->escolherCom = s->escolherCom;
    f->contextoEscolha = s->contextoEscolha;
    f->independente = 1;
  }
  f->fracIni = fracIni > 0.0 && fracIni < 1.0 ? fracIni : 0.0;
  pthread_mutex_lock(&s->trava);
  // Tentativa nova da MESMA url (mkvass_retomar): herda o que ela ensinou —
  // url final, uma conexao so, janela menor. Escolha nova: comeca do zero,
  // MENOS a url final da mesma url (a pre-busca ja pagou o redirecionamento;
  // pagar de novo e um pedido a mais no addon e no CDN).
  if (!herdar || strcmp(s->url, url)) {
    if (strcmp(s->url, url)) s->urlFinal[0] = 0;
    s->paralelos = MKVASS_PARALELOS; s->varreCh = MKVASS_VARRE_CH;
    s->ultHttp = s->ultCurl = 0;
  }
  if (strcmp(s->refUrl, url) || !herdar) {
    legenda_documento_liberar(s->referencia); s->referencia = NULL; s->refUrl[0] = 0;
  }
  if (strcmp(s->cabUrl, url)) { free(s->cab); s->cab = NULL; s->cabN = 0; s->cabUrl[0] = 0; }
  // CORRIDA DA ADOCAO: faixas.c escolheu antes de a pre-busca publicar o
  // ordinal (cabecalho lateral lento, por exemplo no .tpk). A adocao la em
  // cima falhou e este fio substitui o leitor lateral da MESMA url: conserva
  // a janela lateral de 12 s em vez de voltar a colher 90 s a frente.
  if (herdar || (s->prebusca && !strcmp(s->url, url))) f->lateral = s->lateral;
  s->lateral = f->lateral;
  f->paralelos = s->paralelos > 0 ? s->paralelos : MKVASS_PARALELOS;
  // Host que ja cortou Range nesta sessao (rede_corte_host): comeca com UMA.
  if (rede_corte_host(url) > 0 || (s->urlFinal[0] && rede_corte_host(s->urlFinal) > 0))
    f->paralelos = 1;
  f->varreCh = s->varreCh > 0 ? s->varreCh : MKVASS_VARRE_CH;
  s->geracao++;
  f->g = s->geracao;
  snprintf(s->url, sizeof s->url, "%s", url);
  s->faixa = numeroFaixa;
  s->estado = MKVASS_PREPARANDO;
  s->parar = 0;
  s->pedidos = s->bytes = 0;
  memset(&s->diag, 0, sizeof s->diag);
  s->diag.reader_seconds = f->varreTs = -1.0; f->varreClFim = -1;
  s->diag.reader_byte = -1;
  s->diagLog = getenv("NUVIO_PGS_DIAGNOSTICS") && !strcmp(getenv("NUVIO_PGS_DIAGNOSTICS"), "1");
  s->diagLogMs = 0;
  f->diagLog = s->diagLog;
  s->nPontos = s->nColhidos = 0; s->varredura = 0; s->folga = -1.0;
  s->prebusca = f->prebusca; s->prebuscaFase = f->prebusca ? 1 : 0;
  s->prebuscaOrdinal = -1; s->adotar = 0;
  if (f->prebusca) s->pos = 0.0;
  s->vivos++;
  pthread_cond_broadcast(&s->sinal);   // acorda o fio antigo para ele ver a geracao nova
  pthread_mutex_unlock(&s->trava);
  imgsub_limpar();   // fora de s->trava (ver mkvass_parar); o dono mais novo ja expulsa quadro velho
  if (pthread_create(&t, NULL, trabalhar, f) == 0) pthread_detach(t);
  else {
    pthread_mutex_lock(&s->trava);
    s->vivos--; s->estado = f->prebusca ? MKVASS_OCIOSO : MKVASS_NOGO_REDE;
    s->prebusca = 0; s->prebuscaFase = 0;
    pthread_mutex_unlock(&s->trava);
    soltarEstado(f->dono); free(f);
    return 0;
  }
  return 1;
}

static int iniciarFio(const char *url, int numeroFaixa, int herdar, int segurar,
                      MkvassEscolher escolher, double fracIni) {
  MkvassPreparo *s = reterAtivo();
  int ok = iniciarFioDe(s, url, numeroFaixa, herdar, segurar, escolher, fracIni);
  soltarEstado(s);
  return ok;
}

static void iniciarFaixa(const char *url, int numeroFaixa, int herdar, int segurar) {
  iniciarFio(url, numeroFaixa, herdar, segurar, NULL, 0.0);
}

void mkvass_iniciar(const char *url, int numeroFaixa) {
  if (numeroFaixa <= 0) return;
  iniciarFaixa(url, numeroFaixa, 0, 0);
}

void mkvass_iniciar_ordinal(const char *url, int ordinalFaixa) {
  if (ordinalFaixa < 0 || ordinalFaixa >= MKVASS_MAX_LEGENDAS) return;
  iniciarFaixa(url, -ordinalFaixa - 1, 0, 0);
}

int mkvass_prebuscar(const char *url, MkvassEscolher escolher, double fracInicio) {
  if (!url || !*url || !escolher) return 0;
  printf("[mkvass] leitura lateral: cabecalho, fontes, Cues e janela de 12 s "
         "(inicio em %.0f %%)\n", fracInicio * 100.0);
  fflush(stdout);
  return iniciarFio(url, 0, 0, 0, escolher, fracInicio);
}

int mkvass_prebusca_fase(void) {
  MkvassPreparo *s = reterAtivo();
  int v;
  pthread_mutex_lock(&s->trava); v = s->prebuscaFase; pthread_mutex_unlock(&s->trava);
  soltarEstado(s);
  return v;
}

int mkvass_cabecalho(const char *url, unsigned char **buf, long *n) {
  MkvassPreparo *s = reterAtivo();
  int ok = 0;
  if (!url) { soltarEstado(s); return 0; }
  if (buf) *buf = NULL;
  if (n) *n = 0;
  pthread_mutex_lock(&s->trava);
  if (s->cab && s->cabN > 0 && !strcmp(s->cabUrl, url)) {
    if (!buf || !n) ok = 1;          // so a pergunta "ha?"
    else {
      *buf = malloc((size_t)s->cabN);
      if (*buf) { memcpy(*buf, s->cab, (size_t)s->cabN); *n = s->cabN; ok = 1; }
    }
  }
  pthread_mutex_unlock(&s->trava);
  soltarEstado(s);
  return ok;
}

LegendaDocumento *mkvass_referencia(const char *url, uint64_t sessao,
                                    const int *excluidas, int nExcluidas) {
  MkvassPreparo *s = reterAtivo();
  LegendaDocumento *d = NULL, *base = NULL;
  pthread_mutex_lock(&s->trava);
  int ok = url && !strcmp(url, s->refUrl);
  for (int i = 0; i < nExcluidas; i++) if (excluidas[i] == s->refFaixa) ok = 0;
  if (ok) base = legenda_documento_reter(s->referencia);
  pthread_mutex_unlock(&s->trava);
  if (base) {
    int n; const LegendaCue *v = legenda_documento_dados(base, &n);
    LegendaDocumentoInfo info = *legenda_documento_info(base); info.sessao = sessao;
    d = legenda_documento_de_cues(v, n, &info);
    legenda_documento_liberar(base);
  }
  soltarEstado(s);
  return d;
}

void mkvass_video_aberto(int aberto) {
  MkvassPreparo *s = reterAtivo();
  pthread_mutex_lock(&s->trava); s->videoAberto = aberto ? 1 : 0; pthread_mutex_unlock(&s->trava);
  soltarEstado(s);
}

static void retomar(int segurar) {
  MkvassPreparo *s = reterAtivo();
  char url[sizeof s->url]; int faixa;
  pthread_mutex_lock(&s->trava);
  snprintf(url, sizeof url, "%s", s->url); faixa = s->faixa;
  pthread_mutex_unlock(&s->trava);
  iniciarFioDe(s, url, faixa, 1, segurar, NULL, 0.0);
  soltarEstado(s);
}

void mkvass_retomar(void) { retomar(0); }
void mkvass_retomar_segurando(void) { retomar(1); }

// PASSAGEIRA x DEFINITIVA. Rede (timeout, 5xx, freio do CDN, Range falhado
// seguido) e o servidor que devolveu o arquivo inteiro UMA vez podem passar:
// recuo de 2, 5, 15, 30 e depois 60 s, sem limite — a rede da TV que caiu por
// um minuto volta, e a legenda do app volta com ela. O resto e do arquivo
// (nao e MKV, faixa nao e ASS, sem indice) ou do servidor (recusa HTTP
// definitiva, Range recusado de novo) e nao muda tentando.
long mkvass_pausas_cdn(void) { return __atomic_load_n(&pausasCdn, __ATOMIC_RELAXED); }

long mkvass_recuo_ms(int estado, int falhas, int recusasRange) {
  static const long recuo[] = { 2000L, 5000L, 15000L, 30000L, 60000L };
  // Resto recusado: 2 s e 5 s depois o CDN recusava igual (#92, v1.4.7).
  static const long longo[] = { 20000L, 30000L, 45000L, 60000L };
  const int n = (int)(sizeof recuo / sizeof recuo[0]);
  if (falhas < 0) falhas = 0;
  if (estado == MKVASS_NOGO_RESTO) return longo[falhas < 3 ? falhas : 3];
  if (falhas >= n) falhas = n - 1;
  if (estado == MKVASS_NOGO_REDE) return recuo[falhas];
  if (estado == MKVASS_NOGO_SEM_RANGE && recusasRange == 0) return recuo[falhas];
  return 0;
}

void mkvass_ultima_falha(int *http, int *curl) {
  MkvassPreparo *s = reterAtivo();
  pthread_mutex_lock(&s->trava);
  if (http) *http = s->ultHttp;
  if (curl) *curl = s->ultCurl;
  pthread_mutex_unlock(&s->trava);
  soltarEstado(s);
}

void mkvass_diagnostico(MkvassDiagnostico *out) {
  MkvassPreparo *s;
  if (!out) return;
  s = reterAtivo();
  pthread_mutex_lock(&s->trava);
  *out = s->diag;
  out->generation = s->geracao; out->state = s->estado;
  out->scanning = s->varredura || s->diag.scanning;
  out->playback_seconds = s->pos; out->video_headroom = s->folga;
  out->requests = s->pedidos; out->network_bytes = s->bytes;
  pthread_mutex_unlock(&s->trava);
  soltarEstado(s);
}

void mkvass_passo(double posSeg) {
  int logar = 0;
  MkvassPreparo *s = reterAtivo();
  pthread_mutex_lock(&s->trava);
  // Pre-busca nao adotada: a janela e a de onde o video VAI comecar; o 0 do
  // pipeline antes da retomada a arrastaria para o inicio do arquivo.
  if (s->prebusca) { pthread_mutex_unlock(&s->trava); soltarEstado(s); return; }
  if (s->estado == MKVASS_COLHENDO || s->estado == MKVASS_PREPARANDO) {
    // Meio segundo de histerese: acordar o fio a cada quadro por 16 ms de
    // avanco nao muda a janela e so custa trocas de contexto.
    if (fabs(posSeg - s->pos) >= 0.5) { s->pos = posSeg; pthread_cond_broadcast(&s->sinal); }
  } else if (s->estado == MKVASS_COMPLETO) s->pos = posSeg;
  if (s->diagLog && agoraMs() - s->diagLogMs >= 5000) {
    s->diagLogMs = agoraMs(); logar = 1;
  }
  pthread_mutex_unlock(&s->trava);
  soltarEstado(s);
  if (logar) {
    MkvassDiagnostico d;
    static const char *reasons[] = {"idle", "reading", "headroom-budget", "window", "video-headroom", "http-retry"};
    mkvass_diagnostico(&d);
    printf("[pgs-reader] gen=%u state=%d scan=%d reason=%s headroom=%.2f pos=%.3f "
           "cursor=%.3f byte=%lld cache=%zu net=%ld ranges=%ld failures=%llu "
           "packets=%llu payload=%llu pending=%d/%zu dropped=%llu parse_errors=%llu "
           "attempts=%llu decoded=%llu restore_errors=%llu decode_errors=%llu emitted=%llu "
           "late=%llu max_late=%.3f\n",
           d.generation, d.state, d.scanning, reasons[d.scan_state], d.video_headroom,
           d.playback_seconds, d.reader_seconds, d.reader_byte, d.buffered_bytes,
           d.network_bytes, d.requests, (unsigned long long)d.range_failures,
           (unsigned long long)d.packets, (unsigned long long)d.payload_bytes,
           d.pending_packets, d.pending_bytes, (unsigned long long)d.pending_drops,
           (unsigned long long)d.parse_errors, (unsigned long long)d.decode_attempts,
           (unsigned long long)d.decoded, (unsigned long long)d.restore_errors,
           (unsigned long long)d.decode_errors, (unsigned long long)d.emitted,
           (unsigned long long)d.late, d.max_lateness);
  }
}

void mkvass_folga(double segundosAFrente) {
  MkvassPreparo *s = reterAtivo();
  pthread_mutex_lock(&s->trava);
  // Acorda o fio so quando cruza o limiar da pausa, nos dois sentidos.
  { int antes = s->folga >= 0.0 && s->folga < MKVASS_VARRE_FOLGA_SEG;
    int depois = segundosAFrente >= 0.0 && segundosAFrente < MKVASS_VARRE_FOLGA_SEG;
    s->folga = segundosAFrente;
    if (antes != depois) pthread_cond_broadcast(&s->sinal); }
  pthread_mutex_unlock(&s->trava);
  soltarEstado(s);
}

void mkvass_parar(void) {
  imgsub_limpar();   // fora da trava: o desenho segura a trava do imgsub entre pegar e soltar
  MkvassPreparo *s = reterAtivo();
  pararEstado(s);
  soltarEstado(s);
}

int mkvass_estado(void) {
  MkvassPreparo *s = reterAtivo();
  int e;
  pthread_mutex_lock(&s->trava); e = s->estado; pthread_mutex_unlock(&s->trava);
  soltarEstado(s);
  return e;
}

int mkvass_nogo(void) { return mkvass_estado() >= MKVASS_NOGO; }

int mkvass_varredura(void) {
  MkvassPreparo *s = reterAtivo();
  int v;
  pthread_mutex_lock(&s->trava); v = s->varredura; pthread_mutex_unlock(&s->trava);
  soltarEstado(s);
  return v;
}

int mkvass_ocupado(void) {
  MkvassPreparo *s = reterAtivo();
  int v;
  pthread_mutex_lock(&s->trava); v = s->vivos; pthread_mutex_unlock(&s->trava);
  soltarEstado(s);
  return v > 0;
}

void mkvass_estatisticas(long *pedidos, long *bytes, int *colhidos, int *total) {
  MkvassPreparo *s = reterAtivo();
  pthread_mutex_lock(&s->trava);
  if (pedidos)  *pedidos  = s->pedidos;
  if (bytes)    *bytes    = s->bytes;
  if (colhidos) *colhidos = s->nColhidos;
  if (total)    *total    = s->nPontos;
  pthread_mutex_unlock(&s->trava);
  soltarEstado(s);
}

MkvassPreparo *mkvass_preparo_criar(const char *url, MkvassEscolherCom escolher,
                                  const void *contexto, size_t tamanhoContexto,
                                  double fracInicio) {
  MkvassPreparo *s;
  if (!url || !*url || strlen(url) >= sizeof estadoInicial.url || !escolher ||
      tamanhoContexto > 4096 || (tamanhoContexto && !contexto) ||
      !isfinite(fracInicio) || fracInicio < 0.0 || fracInicio >= 1.0) return NULL;
  s = calloc(1, sizeof *s);
  if (!s) return NULL;
  if (pthread_mutex_init(&s->trava, NULL)) { free(s); return NULL; }
  if (pthread_cond_init(&s->sinal, NULL)) { pthread_mutex_destroy(&s->trava); free(s); return NULL; }
  s->referencias = 1; s->isolado = 1; s->destruir = destruirEstado;
  // O estado inicial e estatico; habilita sua limpeza somente quando a
  // API independente pode substituir seu dono. Publica uma unica vez.
  void (*semDestrutor)(MkvassPreparo *) = NULL;
  __atomic_compare_exchange_n(&estadoInicial.destruir, &semDestrutor, destruirEstado,
                              0, __ATOMIC_RELEASE, __ATOMIC_RELAXED);
  s->estado = MKVASS_OCIOSO; s->folga = -1.0;
  s->escolherCom = escolher; s->fracPreparo = fracInicio;
  if (tamanhoContexto) {
    s->contextoEscolha = malloc(tamanhoContexto);
    if (!s->contextoEscolha) { soltarEstado(s); return NULL; }
    memcpy(s->contextoEscolha, contexto, tamanhoContexto);
    s->tamanhoContexto = tamanhoContexto;
  }
  if (!iniciarFioDe(s, url, 0, 0, 0, NULL, fracInicio)) { soltarEstado(s); return NULL; }
  return s;
}

int mkvass_preparo_fase(MkvassPreparo *s) {
  int fase = 0;
  if (!s) return 0;
  pthread_mutex_lock(&s->trava);
  if (!s->parar) fase = s->prebuscaFase;
  pthread_mutex_unlock(&s->trava);
  return fase;
}

int mkvass_preparo_adotar(MkvassPreparo **preparo, const char *url, double fracInicio) {
  MkvassPreparo *s, *antigo;
  int ok;
  if (!preparo || !(s = *preparo) || !url || !isfinite(fracInicio)) return 0;
  pthread_mutex_lock(&ativoTrava);
  antigo = estadoAtivo;
  pthread_mutex_lock(&antigo->trava);
  ok = !antigo->videoAberto;
  pthread_mutex_unlock(&antigo->trava);
  pthread_mutex_lock(&s->trava);
  ok = ok && s->isolado && !s->parar && !strcmp(s->url, url) &&
       fabs(s->fracPreparo - fracInicio) < 0.000001;
  if (ok) {
    pararEstado(antigo);
    s->isolado = 0;
    estadoAtivo = s; // transfere a referencia do handle para a API ativa
    *preparo = NULL;
  }
  pthread_mutex_unlock(&s->trava);
  pthread_mutex_unlock(&ativoTrava);
  if (!ok) return 0;
  soltarEstado(antigo);
  return 1;
}

void mkvass_preparo_cancelar(MkvassPreparo **preparo) {
  MkvassPreparo *s;
  if (!preparo || !(s = *preparo)) return;
  *preparo = NULL;
  pararEstado(s);
  soltarEstado(s); // worker e jobs em voo guardam suas proprias referencias
}
