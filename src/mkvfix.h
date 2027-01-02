// SEEK NUM MKV CUJO INDICE A TV NAO ACHA (dono, 16/10/2026, logs 21 e 24).
//
// Baka and Test [KH] S1-01: todo seek (e o Retomar) voltava "Failed to set play
// position : InvalidState" e o video seguia de onde estava. Os outros episodios
// do mesmo pacote buscavam normal. O que so esse arquivo tem: o SeekHead do
// inicio tem 17 bytes e UMA entrada, que aponta para um SEGUNDO SeekHead no fim
// do arquivo — e e o segundo que diz onde esta o Cues (o indice de seek). E o
// que o mkvpropedit deixa quando edita um arquivo e falta espaco no inicio. O
// player da Samsung nao segue o segundo SeekHead: acha que nao ha indice e
// recusa todo seek.
//
// O CONSERTO, SEM CONVERSOR: um servidor em 127.0.0.1 repassa os Ranges do
// player ao link de verdade (o mesmo arquivo, byte a byte) e troca so a regiao
// do SeekHead do inicio mais o Void logo atras dele (70 bytes no caso real) por
// um SeekHead que lista o Cues DIRETO (e mantem a entrada para o segundo, e o
// que mais couber), completado por um Void do mesmo tamanho. Nenhum
// deslocamento do arquivo muda.
//
// Quando: video_tpk.c sonda o link que o player recebeu (2-3 Ranges pequenos)
// quando o player fica pronto. So o PRIMEIRO SEEK de um arquivo que precisa
// reabre pelo servidor, ja no alvo (o mesmo caminho da troca do link do CDN);
// arquivo normal nunca passa por aqui. O link do CDN vencido: o servidor pede
// de novo ao link de origem e segue.
//
// LEGENDAS DE TEXTO ESCONDIDAS DA TV (dono, 20/10/2026, S01E03 Itsuki Gang).
//
// O Tizen.Multimedia.Player decodifica SEMPRE a faixa de legenda padrao do MKV,
// mesmo com o app desenhando a legenda (o .tpk nao tem como desligar a
// legenda nativa: "legenda nativa desligada" so parava de escrever a faixa).
// Num evento ASS de desenho vetorial gigante (\p1 de 71 KB com \move, aos
// 22:15.08, nas duas faixas do arquivo; o resto do episodio nao passa de 640
// bytes por evento) o player da TV trava inteiro: o relogio para ~2 s depois,
// GetPlayPosition leva 5 s e o app via "conexao caiu". Mesma temporada inteira,
// sempre no mesmo quadro, com legenda desligada ou externa. O AVPlay (outros
// apps, NuvioTVSmart) silencia o motor de legenda da TV e passa.
//
// O CONSERTO: o mesmo servidor local serve o arquivo byte a byte, mas o
// TrackType de cada legenda de texto vira "controle" (0x11 -> 0x20: um byte,
// mesmo tamanho, nenhum deslocamento muda). A TV nao cria a faixa e ignora os
// blocos dela; o app segue lendo e desenhando a legenda pelo link original
// (mkvass). So arquivos com faixa ASS/SSA passam por aqui.
// Medido no corte do S01E03 (dono, 20/10): GStreamer (base do player nativo
// do Tizen) e FFmpeg entregam video e audio identicos ao original, byte a
// byte. Trocar a TrackEntry inteira por Void NAO serve: o FFmpeg acusa
// "Invalid track number" e joga fora o resto do Cluster (metade do video).
//
// Nunca vai para log: link, cabecalhos, token.
#ifndef NV_MKVFIX_H
#define NV_MKVFIX_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>

enum {
  MKVFIX_NADA = 0,      // nada sondado
  MKVFIX_SONDANDO,      // lendo o cabecalho
  MKVFIX_NORMAL,        // o SeekHead do inicio ja lista o Cues (ou nao e MKV)
  MKVFIX_PRECISA,       // so o segundo SeekHead lista o Cues: o servidor conserta
  MKVFIX_SEM_INDICE,    // nenhum Cues achado: nada a consertar
  MKVFIX_FALHOU         // rede / Range recusado
};

// ---- puro (testes) --------------------------------------------------------
#define MKVFIX_ENTRADAS 16
typedef struct {
  int64_t segIni;        // inicio dos dados do Segment (absoluto)
  int64_t regiao;        // inicio do 1o SeekHead (absoluto); -1 = nao ha
  int regiaoN;           // bytes do SeekHead + o Void logo depois dele
  int n;                 // entradas do 1o SeekHead
  uint32_t id[MKVFIX_ENTRADAS];
  int64_t pos[MKVFIX_ENTRADAS];   // relativas ao Segment, como no arquivo
} MkvfixCab;
// O inicio do arquivo (n bytes). 1 = Matroska com o 1o elemento do Segment lido.
int  mkvfix_ler_inicio(const unsigned char *b, long n, MkvfixCab *c);
// Um elemento SeekHead inteiro (cabecalho incluso) em `b`: as entradas.
// Devolve quantas, -1 se nao e SeekHead / esta cortado.
int  mkvfix_ler_seekhead(const unsigned char *b, long n, uint32_t *id, int64_t *pos, int max);
// Posicao (relativa) de `alvo` nas entradas, ou -1.
int64_t mkvfix_entrada(const uint32_t *id, const int64_t *pos, int n, uint32_t alvo);
// Monta exatamente `len` bytes: SeekHead com as entradas na ordem dada (as que
// couberem; repetidas pelo id ficam de fora) e um Void no resto. Devolve
// quantas entradas entraram (0 = nao coube nem a primeira).
int  mkvfix_montar(const uint32_t *id, const int64_t *pos, int n, unsigned char *out, int len);
// O elemento Tracks inteiro (cabecalho incluso) em `b`. Quando ha ao menos uma
// legenda ASS/SSA, devolve quantas legendas de TEXTO (S_TEXT/*, S_ASS, S_SSA)
// esconder e, em `off`, a posicao (relativa a `b`) do byte de VALOR do
// TrackType de cada uma (hoje 0x11; o servidor manda 0x20). 0 = nada a
// esconder; -1 = nao e Tracks / esta cortado.
#define MKVFIX_TIPO_LEGENDA  0x11
#define MKVFIX_TIPO_ESCONDIDA 0x20
#define MKVFIX_OCULTAS 16
int  mkvfix_legendas_texto(const unsigned char *b, long n, int64_t *off, int max);
// The same, also giving each one's TrackNumber in `num` (0 = the entry has
// none). Used by the Void mode below.
int  mkvfix_legendas_texto_num(const unsigned char *b, long n, int64_t *off, uint64_t *num, int max);

// HOW THE TV IS KEPT OFF THE ASS TRACKS (Tizen 4-6 playback damage, 16/11/2026).
// 2.0.8 changes each text subtitle's TrackType to "control" (HIDDEN). Its
// blocks stay in the Clusters, under a track the TV no longer has. Tizen 4-6
// players show blocky damage in the video in ASS-heavy scenes since then
// (2.0.7, which hid nothing, is clean); the S95C (Tizen 9) is fine.
// VOID keeps the TrackEntry as it is and turns every block of those tracks
// into an EBML Void element of the same size (its one-byte ID A0/A3 -> EC):
// every Matroska reader skips Void, so the TV gets no ASS data and no block of
// an unknown track. Void fixed it on a Tizen 6 TV (17/11/2026).
enum { MKVFIX_ASS_ESCONDER = 1, MKVFIX_ASS_ANULAR = 2 };
// Mode for the next probe (video_tpk.c picks it by the Tizen version).
void mkvfix_modo_ass(int modo);
int  mkvfix_modo_ass_atual(void);

// The Void walker: follows the Clusters in the bytes going to the TV and
// rewrites the ID of every SimpleBlock / BlockGroup of the given tracks to
// Void. It only rewrites inside a Cluster it is sure of (walked from the file
// start, or found by its ID + size + Timestamp child after a Range that starts
// mid-file); anything it can't follow passes untouched. Bytes of a block
// header still being read are held back (at most MKVFIX_VOID_HB) so the ID
// byte is changed before it is sent.
#define MKVFIX_VOID_HB 64
typedef struct {
  int st, ret;
  int64_t pos;                 // absolute position of the next input byte
  int64_t clFim;               // end of the current Cluster
  int64_t segFim;              // end of the Segment (-1 unknown)
  int64_t ate;                 // SKIP: end of what is skipped
  uint32_t win;                // SCAN window
  unsigned char cv[24]; int cvN;   // header being verified (already sent)
  unsigned char hb[MKVFIX_VOID_HB]; int hbN;   // child header held back
  uint64_t faixa[MKVFIX_OCULTAS]; int nf;
  long anulados, indecisos, perdas, sincronias;   // counters (read by the caller)
  int64_t bytesAnulados;
} MkvfixVoid;
void mkvfix_void_iniciar(MkvfixVoid *v, const uint64_t *faixas, int n, int64_t pos);
// Consumes `n` bytes at v->pos; writes what can go out to `out` (room for
// n + MKVFIX_VOID_HB). Returns the bytes written.
long mkvfix_void_passar(MkvfixVoid *v, const unsigned char *in, long n, unsigned char *out);
// End of the response: the held bytes, unchanged. Returns the bytes written.
long mkvfix_void_fim(MkvfixVoid *v, unsigned char *out);

// Posicao absoluta do Tracks a partir do inicio do arquivo ja lido (pelo
// SeekHead ou pelos elementos do topo dentro de `n`); -1 se nao achou.
int64_t mkvfix_tracks_pos(const unsigned char *b, long n, const MkvfixCab *c);

// 1 = a lista "Nome: valor\n" da fonte tem algum cabecalho que o player da
// TV nao sabe mandar: qualquer um alem de User-Agent e Cookie (Video.cs, so
// esses dois viram propriedade do Tizen.Multimedia.Player). Puro, testavel.
static inline int mkvfix_cab_fora_da_tv(const char *cab) {
  const char *p = cab;
  while (p && *p) {
    size_t n = strcspn(p, "\r\n");
    if (n && strncasecmp(p, "User-Agent:", 11) && strncasecmp(p, "Cookie:", 7)) return 1;
    p += n; while (*p == '\r' || *p == '\n') p++;
  }
  return 0;
}

// ---- o servidor (fio do app) ----------------------------------------------
// Sonda `url` (o link que o player tocou) num fio. `origem` (pode ser NULL ou
// igual) e de onde pedir um link novo se o do CDN vencer. Troca a sessao
// anterior (cancela as conexoes dela).
void mkvfix_sondar(const char *url, const char *cabecalhos, const char *origem);
// #648: o player da TV so manda User-Agent e Cookie; uma fonte cujo addon
// exige outro cabecalho (Referer, Origin, Authorization) pede ao servidor a
// mesma sonda, marcada como repasse puro de bytes (o curl envia os cabecalhos).
void mkvfix_sondar_relay(const char *url, const char *cabecalhos, const char *origem);
// 1 = a sessao atual e um repasse de cabecalhos (mkvfix_sondar_relay) ja
// servivel: o arquivo deve tocar pelo servidor (mkvfix_url) desde a abertura.
int  mkvfix_relay(void);
// Selected-file refresh identity is copied before the probe thread starts.
void mkvfix_sondar_arquivo(const char *url, const char *cabecalhos, int usenet, int item, int file);
void mkvfix_sondar_arquivo_relay(const char *url, const char *cabecalhos, int usenet, int item, int file);
void mkvfix_sondar_relay_tls(const char *url, const char *cabecalhos, const char *origem,
                              int usenet, int item, int file);
void mkvfix_arquivo_atualizar(const char *url, int usenet, int item, int file);
int  mkvfix_estado(void);
// WHAT THE PLAYING FILE IS, from its first bytes (the probe above reads them
// anyway). "Audio from another source" opens MKV and MP4 only (its FFmpeg has
// the matroska and mov demuxers): anything else hides it (owner 17/11).
enum { MKVFIX_CONT_DESCONHECIDO = 0, MKVFIX_CONT_MKV, MKVFIX_CONT_MP4, MKVFIX_CONT_TS, MKVFIX_CONT_M2TS,
       MKVFIX_CONT_AVI, MKVFIX_CONT_OUTRO };
int  mkvfix_conteiner(void);   // of the current probe; 0 while unknown
// #315: 1 quando a sonda do arquivo em reproducao PROVOU video em MPEG-4
// Parte 2 (XviD/DivX) dentro do AVI. Sem prova, 0 — e nada de mensagem nova.
int  mkvfix_video_mpeg4p2(void);
static inline int mkvfix_conteiner_de(const unsigned char *b, long n) {
  static const char *const caixas[] = { "ftyp", "moov", "mdat", "free", "wide", "skip", "styp" };
  if (n >= 4 && b[0] == 0x1A && b[1] == 0x45 && b[2] == 0xDF && b[3] == 0xA3) return MKVFIX_CONT_MKV;
  if (n >= 8) for (unsigned i = 0; i < sizeof caixas / sizeof *caixas; i++) if (!memcmp(b + 4, caixas[i], 4)) return MKVFIX_CONT_MP4;
  if (n >= 189 && b[0] == 0x47 && b[188] == 0x47) return MKVFIX_CONT_TS;
  if (n >= 197 && b[4] == 0x47 && b[196] == 0x47) return MKVFIX_CONT_M2TS;
  if (n >= 12 && !memcmp(b, "RIFF", 4) && !memcmp(b + 8, "AVI ", 4)) return MKVFIX_CONT_AVI;
  return n > 0 ? MKVFIX_CONT_OUTRO : MKVFIX_CONT_DESCONHECIDO;
}
// O codec de video de um AVI, provado pelos bytes (#315). AVI quase sempre
// e XviD/DivX (MPEG-4 Parte 2), que muitas TVs nao decodificam — e a resposta
// certa na tela e explicar, nao o generico "nao foi possivel abrir a fonte".
// Le o RIFF pedaco a pedaco (cada pedaco ocupa um numero PAR de bytes) ate o
// 'strh' do fluxo de video ('vids') e devolve 1 quando o fccHandler e um
// FourCC de MPEG-4 Parte 2. 0 = nao provado (outro codec, arquivo cortado ou
// nao e AVI): sem prova, sem mensagem.
static inline unsigned mkvfix_tam4(const unsigned char *b) {
  return (unsigned)b[0] | ((unsigned)b[1] << 8) | ((unsigned)b[2] << 16) | ((unsigned)b[3] << 24);
}
static inline int mkvfix_avi_mpeg4p2(const unsigned char *b, long n) {
  static const char *const p2[] = { "XVID", "XVIX", "DIVX", "DX50", "DIV3", "DIV4", "DIV5", "DIV6",
                                    "FMP4", "MP4V", "MP41", "MP42", "MP43", "MP4S", NULL };
  long p;
  if (n < 12 || memcmp(b, "RIFF", 4) || memcmp(b + 8, "AVI ", 4)) return 0;
  for (p = 12; p + 12 <= n;) {
    unsigned tam = mkvfix_tam4(b + p + 4);
    long dados = p + 8, fim = dados + tam < n ? dados + tam : n, h;
    if (dados + 4 > fim) return 0;
    if (!memcmp(b + p, "LIST", 4) && !memcmp(b + dados, "movi", 4)) return 0;
    if (!memcmp(b + p, "LIST", 4) && !memcmp(b + dados, "hdrl", 4)) {
      // Dentro do hdrl: 'avih' e um LIST 'strl' por fluxo; no strl, o 'strh'
      // abre com fccType/fccHandler (8 bytes: o minimo que interessa aqui).
      for (h = dados + 4; h + 12 <= fim;) {
        unsigned ht = mkvfix_tam4(b + h + 4);
        long hdados = h + 8, hfim = hdados + ht < fim ? hdados + ht : fim, q;
        if (hdados + 4 > hfim) break;
        if (!memcmp(b + h, "LIST", 4) && !memcmp(b + hdados, "strl", 4)) {
          for (q = hdados + 4; q + 16 <= hfim;) {
            unsigned qt = mkvfix_tam4(b + q + 4);
            if (!memcmp(b + q, "strh", 4) && qt >= 8 && !memcmp(b + q + 8, "vids", 4)) {
              char fc[5] = { (char)b[q + 12], (char)b[q + 13], (char)b[q + 14], (char)b[q + 15], 0 };
              int i;
              for (i = 0; p2[i]; i++) if (!strcmp(fc, p2[i])) return 1;
              return 0;   // codec de video lido e nao e MPEG-4 Parte 2
            }
            if ((long)qt > hfim - q - 8) break;
            q += 8 + qt + (qt & 1);
          }
        }
        if ((long)ht > fim - h - 8) break;
        h += 8 + ht + (ht & 1);
      }
    }
    p += 8 + tam + (tam & 1);
  }
  return 0;
}
static inline const char *mkvfix_conteiner_nome(int k) {
  switch (k) {
    case MKVFIX_CONT_MKV: return "Matroska"; case MKVFIX_CONT_MP4: return "MP4";
    case MKVFIX_CONT_TS: return "MPEG-TS"; case MKVFIX_CONT_M2TS: return "M2TS (Blu-ray TS)";
    case MKVFIX_CONT_AVI: return "AVI"; case MKVFIX_CONT_OUTRO: return "unknown format";
    default: return "not read yet";
  }
}
// 1 unless the file is known to be something the donor server cannot open.
static inline int mkvfix_conteiner_doador_ok(int k) { return k == MKVFIX_CONT_DESCONHECIDO || k == MKVFIX_CONT_MKV || k == MKVFIX_CONT_MP4; }
// Legendas de texto que a sessao atual esconde da TV (0 = nenhuma ou sondando).
// > 0: o arquivo deve tocar pelo servidor (mkvfix_url) desde a abertura.
int  mkvfix_ocultas(void);
// Relay measurements since the last call (the "[mkvfix] 10s" log line): bytes
// sent to the TV, ms blocked sending (the TV not reading), ms waiting on the
// CDN, blocks voided, Void walker resyncs / lost / undecided, connections open.
typedef struct {
  long long bytes, envioMs, cdnMs, bytesAnulados;
  long anulados, sincronias, perdas, indecisos;
  int conexoes;
} MkvfixMedidas;
void mkvfix_medidas(MkvfixMedidas *m);
// O endereco local do arquivo consertado (sobe o servidor na primeira vez).
// 0 se a sessao atual nao e MKVFIX_PRECISA nem esconde legendas, ou o servidor
// nao subiu.
int  mkvfix_url(char *out, size_t n);
int  mkvfix_e_url(const char *url);
// Fim do video: cancela a sessao e as conexoes (o servidor fica de pe).
void mkvfix_parar(void);

// ADIANTAR NA SAIDA DO APP (Home/sono, 09/11). Com a sessao suspensa no ponto,
// baixa ~8 MiB em volta do byte estimado do ponto para a memoria (um pedido, ate 4 MiB/s, no
// maximo 10 s), e o seek da reabertura recebe esse comeco daqui e o resto do
// CDN na mesma resposta. Nao toca o player nem o decodificador da TV.
// mkvfix_cues_posicao: no elemento Cues (b,n), o CueClusterPosition (relativo
// ao Segment) do maior CuePoint <= alvoMs da faixa com mais pontos; -1 sem
// nenhum. *cueMs = o tempo dele; *maxMs = o maior CueTime (confere a escala).
int64_t mkvfix_cues_posicao(const unsigned char *b, long n, int64_t alvoMs, int64_t *cueMs, int64_t *maxMs);
// Como a de cima, e o primeiro CuePoint DEPOIS do alvo (tempo, posicao; -1).
int64_t mkvfix_cues_ponto(const unsigned char *b, long n, int64_t alvoMs, int64_t *cueMs, int64_t *maxMs,
                          int64_t *proxMs, int64_t *proxPos);
// Onde a janela comeca (relativo ao Segment): a estimativa do byte do alvo
// entre os dois CuePoint (ou pela taxa media), menos `antes`, nunca antes do cue.
int64_t mkvfix_janela_ini(int64_t cueMs, int64_t cuePos, int64_t proxMs, int64_t proxPos,
                          int64_t alvoMs, double bytesPorMs, int64_t antes);
// Nao espera: pode ser chamada do fio do host no OnPause. Um pedido novo
// substitui o anterior.
void mkvfix_adiantar(double alvoSeg, double durSeg);
void mkvfix_adiantar_pressa(void);            // a tela voltou: termina sem o freio
void mkvfix_adiantar_soltar(const char *porque);
// Pouca memoria: solta o adiantado E os pedidos curtos guardados (o indice;
// ate 12 MiB que senao ficam ate o app fechar). A proxima abertura pede ao CDN.
void mkvfix_memoria_soltar(const char *porque);

#endif
