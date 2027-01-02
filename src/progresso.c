#include "progresso.h"
#include "idbase.h"
#include "idcanal.h"
#include "jfid.h"
#include "dados.h"
#include "perfis.h"
#include <pthread.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#define ARQ "progresso.txt"
#define CABECALHO "#nvprog3"
#define CABECALHO_V2 "#nvprog2"

// O sync converte segundos em milissegundos inteiros. NaN, infinito e valores
// fora dessa faixa nao sao progresso e nao podem chegar ao arquivo ou ao cast.
static int temposValidos(double pos, double dur) {
  const double limite = (double)LLONG_MAX / 1000.0;
  return isfinite(pos) && isfinite(dur) && dur > 1.0 &&
         pos < limite && dur < limite;
}

// Dois fios tocam aqui: o principal (player fechando, olho, pos-play, catalogo
// reaplicando) e o do sync (pendentes para o push, marcar empurrados). Um
// mutex por chamada publica; as funcoes internas assumem o mutex tomado.
static pthread_mutex_t tranca = PTHREAD_MUTEX_INITIALIZER;
#define TRANCAR()   pthread_mutex_lock(&tranca)
#define DESTRANCAR() pthread_mutex_unlock(&tranca)

// Ouvinte do gesto "tirou do Continuar" — chamado FORA do mutex (farol-38).
static void (*aoRetirar)(const char *imdb);
void prog_ao_retirar(void (*fn)(const char *imdb)) { aoRetirar = fn; }

static ProgRegistro regs[PROG_MAX];
static int nRegs;
static int carregado;

// O DISCO FORA DA TRAVA. progresso.txt e gravado com fsync do arquivo e da pasta
// (dados.c). Com a gravacao dentro da `tranca`, quem so queria ler esperava o
// cartao: na TCL (23/12/2026) o fio de desenho perdia 17 a 44 ms a cada ponto do
// player. Agora o texto e montado com a tranca e gravado sem ela. `fotoSeq` da a
// ordem: uma foto mais velha nunca passa por cima de uma mais nova.
// Ordem das travas: tranca -> disco. Quem esta com `disco` nunca pede a tranca.
static pthread_mutex_t disco = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ocioso = PTHREAD_COND_INITIALIZER;
static unsigned fotoSeq;      // tranca
static unsigned discoSeq;     // disco
static char *adiado;          // tranca: a foto que o fio ainda nao pegou
static unsigned adiadoSeq;
static int fioVivo, adiar;    // tranca
static unsigned revisao;      // atomico: sobe a cada mudanca que prog_ler enxerga
static void subirRevisao(void) { __atomic_add_fetch(&revisao, 1, __ATOMIC_ACQ_REL); }
unsigned prog_revisao(void) { return __atomic_load_n(&revisao, __ATOMIC_ACQUIRE); }
static long long (*relogio)(void);

static long long relogioPadrao(void) {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (long long)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

long long prog_agora_ms(void) { return relogio ? relogio() : relogioPadrao(); }
void prog_definir_relogio(long long (*r)(void)) { relogio = r; }
// Com a tranca. Espera o fio do disco terminar; volta com a tranca tomada.
static void esperarFio(void) { while (fioVivo) pthread_cond_wait(&ocioso, &tranca); }
static void adiadosEsquecerCache(void);
void prog_invalidar(void) { TRANCAR(); esperarFio(); carregado = 0; nRegs = 0; adiadosEsquecerCache(); subirRevisao(); DESTRANCAR(); }
void prog_disco_adiado(int ligar) { TRANCAR(); adiar = ligar; DESTRANCAR(); }

// ------------------------------------------------------------ identidade (sem estado)

void prog_content_id(char *dst, unsigned n, const char *imdb, int *temporada, int *episodio) {
  size_t L;
  if (!dst || !n) return;
  dst[0] = 0;
  if (!imdb) return;
  // idbase_len, e nao o corte no primeiro ':': "kitsu:41370" virava "kitsu", a
  // mesma chave de progresso para todo anime do addon (idbase.h).
  L = idbase_len(imdb);
  if (L >= n) L = n - 1;
  memcpy(dst, imdb, L);
  dst[L] = 0;
  if (temporada && episodio && imdb[idbase_len(imdb)] == ':') {
    int t = 0, e = 0;
    if (sscanf(imdb + idbase_len(imdb) + 1, "%d:%d", &t, &e) == 2 && t >= 0 && e > 0) { *temporada = t; *episodio = e; }
  }
}

void prog_chave(char *dst, unsigned n, const char *contentId, int temporada, int episodio) {
  char id[64];
  if (!dst || !n) return;
  prog_content_id(id, sizeof id, contentId, NULL, NULL);
  if (id[0] && temporada >= 0 && episodio > 0)
    snprintf(dst, n, "%s_s%de%d", id, temporada, episodio);
  else
    snprintf(dst, n, "%s", id);
}

// ------------------------------------------------------------ disco (mutex tomado)

// Linha do formato ANTIGO: "imdb pos dur [temp ep]" (separado por tab ou
// espaco), escrita por catalogo.c. `imdb` podia ser composto ("tt123:4:9").
static int lerLinhaAntiga(const char *linha, ProgRegistro *r) {
  char id[40];
  double pos, dur;
  int temp = 0, ep = 0, n;
  n = sscanf(linha, "%39s %lf %lf %d %d", id, &pos, &dur, &temp, &ep);
  if (n < 3 || !temposValidos(pos, dur)) return 0;
  memset(r, 0, sizeof *r);
  { int tI = 0, eI = 0;
    prog_content_id(r->contentId, sizeof r->contentId, id, &tI, &eI);
    // Colunas 4-5 ganham; o id composto e o fallback.
    if (!(temp >= 0 && ep > 0)) { temp = tI; ep = eI; } }
  if (!r->contentId[0]) return 0;
  r->temporada = ep > 0 ? temp : 0;
  r->episodio  = ep > 0 ? ep : 0;
  snprintf(r->tipo, sizeof r->tipo, "%s", ep > 0 ? "series" : "movie");
  prog_chave(r->chave, sizeof r->chave, r->contentId, r->temporada, r->episodio);
  r->posSeg = pos < 0 ? 0 : pos;
  r->durSeg = dur;
  r->lastWatchedMs = 0;
  r->pendente = 1;        // nunca foi empurrado com a chave certa
  r->perfil = perfis_ativo();
  r->tocou = -1;
  return 1;
}

// V2: perfil chave contentId tipo temp ep posSeg durSeg lastMs pendente tocou.
// V3 acrescenta videoId ("-" representa ausencia) e o marcador de correcao do ID.
static int lerLinhaNova(const char *linha, ProgRegistro *r, int versao) {
  char *campos[13], *ctx, *p;
  int n = 0;
  memset(r, 0, sizeof *r);
  for (p = strtok_r((char *)linha, "\t", &ctx); p && n < 13;
       p = strtok_r(NULL, "\t", &ctx)) campos[n++] = p;
  if ((versao >= 3 && n != 12 && n != 13) || (versao < 3 && n != 10 && n != 11) ||
      !campos[1][0] || !campos[2][0] ||
      sscanf(campos[0], "%d", &r->perfil) != 1 ||
      sscanf(campos[1], "%47s", r->chave) != 1 ||
      sscanf(campos[2], "%47s", r->contentId) != 1 ||
      sscanf(campos[3], "%7s", r->tipo) != 1 ||
      sscanf(campos[4], "%d", &r->temporada) != 1 ||
      sscanf(campos[5], "%d", &r->episodio) != 1 ||
      sscanf(campos[6], "%lf", &r->posSeg) != 1 ||
      sscanf(campos[7], "%lf", &r->durSeg) != 1 ||
      sscanf(campos[8], "%lld", &r->lastWatchedMs) != 1 ||
      sscanf(campos[9], "%d", &r->pendente) != 1 ||
      (n >= 11 ? sscanf(campos[10], "%d", &r->tocou) != 1 : 0)) return 0;
  if (n == 10) r->tocou = -1;
  if (versao >= 3) {
    if (strcmp(campos[11], "-")) snprintf(r->videoId, sizeof r->videoId, "%s", campos[11]);
    if (n == 13 && sscanf(campos[12], "%d", &r->videoIdPendente) != 1) return 0;
    if (n == 12) r->videoIdPendente = 0;
  }
  if (r->tocou < -1 || r->tocou > 1 || r->videoIdPendente < 0 || r->videoIdPendente > 1) return 0;
  if (!r->chave[0] || !r->contentId[0] ||
      !temposValidos(r->posSeg, r->durSeg)) return 0;
  if (r->posSeg < 0) r->posSeg = 0;
  return 1;
}

static char *fotografar(unsigned *seq);
static int escrever(char *foto, unsigned seq);

static void carregar(void) {
  char *buf, *linha, *ctx;
  int novo = 0, versao = 0, reparados = 0;
  if (carregado) return;
  carregado = 1;
  nRegs = 0;
  buf = dados_ler(ARQ);
  if (!buf) return;
  for (linha = strtok_r(buf, "\n", &ctx); linha && nRegs < PROG_MAX;
       linha = strtok_r(NULL, "\n", &ctx)) {
    ProgRegistro r;
    size_t fim = strlen(linha);
    if (fim && linha[fim - 1] == '\r') linha[fim - 1] = 0;
    if (!linha[0] || linha[0] == '\r') continue;
    if (!strcmp(linha, CABECALHO)) { novo = 1; versao = 3; continue; }
    if (!strcmp(linha, CABECALHO_V2)) { novo = 1; versao = 2; continue; }
    if (novo ? lerLinhaNova(linha, &r, versao) : lerLinhaAntiga(linha, &r)) {
      // Episode coordinates prove the type even in a poisoned old cache (#524).
      if (r.temporada >= 0 && r.episodio > 0 && strcmp(r.tipo, "series")) {
        snprintf(r.tipo, sizeof r.tipo, "series");
        prog_chave(r.chave, sizeof r.chave, r.contentId, r.temporada, r.episodio);
        r.pendente = 1;
        reparados++;
      }
      // V2 sent episodes with the old video_id. Requeue only the ID fix;
      // it must not make a clean local checkpoint win over a newer cloud row.
      if (versao == 2 && r.episodio > 0) { r.videoIdPendente = 1; reparados++; }
      // Duplicata (mesmo perfil e chave) fica com a mais nova.
      int i, dup = -1;
      for (i = 0; i < nRegs; i++)
        if (regs[i].perfil == r.perfil && !strcmp(regs[i].chave, r.chave)) { dup = i; break; }
      if (dup >= 0) {
        if (r.lastWatchedMs >= regs[dup].lastWatchedMs) regs[dup] = r;
      } else {
        regs[nRegs++] = r;
      }
    }
  }
  free(buf);
  if (!novo && nRegs) printf("[progresso] %d linhas migradas do formato antigo\n", nRegs);
  if (reparados) { unsigned seq; char *foto = fotografar(&seq); escrever(foto, seq); }
}

// O arquivo inteiro como texto, com a tranca. NULL sem memoria.
static char *fotografar(unsigned *seq) {
  // 320 bytes cobrem todos os campos no limite, inclusive o videoId.
  size_t tam = (size_t)nRegs * 320 + 64;
  char *buf = malloc(tam), *p;
  int i, escrito;
  subirRevisao();
  *seq = ++fotoSeq;
  if (!buf) return NULL;
  p = buf;
  p += snprintf(p, tam, "%s\n", CABECALHO);
  for (i = 0; i < nRegs; i++) {
    const ProgRegistro *r = &regs[i];
    size_t livre = tam - (size_t)(p - buf);
    escrito = snprintf(p, livre, "%d\t%s\t%s\t%s\t%d\t%d\t%.0f\t%.0f\t%lld\t%d\t%d\t%s\t%d\n",
                 r->perfil, r->chave, r->contentId, r->tipo,
                 r->temporada, r->episodio, r->posSeg, r->durSeg,
                 r->lastWatchedMs, r->pendente ? 1 : 0, r->tocou,
                 r->videoId[0] ? r->videoId : "-", r->videoIdPendente ? 1 : 0);
    if (escrito < 0 || (size_t)escrito >= livre) { free(buf); return NULL; }
    p += escrito;
  }
  return buf;
}

// Grava a foto e a libera. Se uma mais nova ja esta no disco, esta ja foi junto.
static int escrever(char *foto, unsigned seq) {
  int ok = 0;
  if (!foto) return 0;
  pthread_mutex_lock(&disco);
  if ((int)(seq - discoSeq) <= 0) ok = 1;
  else if (dados_gravar(ARQ, foto)) { discoSeq = seq; ok = 1; }
  pthread_mutex_unlock(&disco);
  free(foto);
  return ok;
}

static void *fioDisco(void *u) {
  (void)u;
  TRANCAR();
  while (adiado) {
    char *foto = adiado;
    unsigned seq = adiadoSeq;
    adiado = NULL;
    DESTRANCAR();
    if (!escrever(foto, seq)) { printf("[progresso] ponto nao gravado no disco\n"); fflush(stdout); }
    TRANCAR();
  }
  fioVivo = 0;
  pthread_cond_broadcast(&ocioso);
  DESTRANCAR();
  return NULL;
}

// Com a tranca, que sai solta: grava a foto de agora, ja ou no fio do disco.
static int gravarSoltando(int podeAdiar) {
  unsigned seq;
  char *foto = fotografar(&seq);
#ifndef __EMSCRIPTEN__
  if (foto && podeAdiar && adiar) {
    pthread_t t;
    free(adiado);
    adiado = foto; adiadoSeq = seq;
    if (fioVivo) { DESTRANCAR(); return 1; }
    if (!pthread_create(&t, NULL, fioDisco, NULL)) {
      fioVivo = 1; pthread_detach(t); DESTRANCAR(); return 1;
    }
    adiado = NULL;   // sem fio: grava aqui mesmo
  }
#else
  (void)podeAdiar;
#endif
  DESTRANCAR();
  return escrever(foto, seq);
}

// Quando o arquivo esta cheio, sai a linha NAO pendente mais antiga. Pendente
// nunca sai: e informacao que so este aparelho tem.
static int abrirVaga(void) {
  int i, alvo = -1;
  if (nRegs < PROG_MAX) return nRegs;
  for (i = 0; i < nRegs; i++) {
    if (regs[i].pendente || regs[i].videoIdPendente) continue;
    if (alvo < 0 || regs[i].lastWatchedMs < regs[alvo].lastWatchedMs) alvo = i;
  }
  return alvo;
}

static int achar(int perfil, const char *chave) {
  int i;
  for (i = 0; i < nRegs; i++)
    if (regs[i].perfil == perfil && !strcmp(regs[i].chave, chave)) return i;
  return -1;
}

static int maisNovoPrimeiro(const void *a, const void *b) {
  const ProgRegistro *x = a, *y = b;
  if (x->lastWatchedMs != y->lastWatchedMs) return x->lastWatchedMs < y->lastWatchedMs ? 1 : -1;
  return strcmp(x->chave, y->chave);
}

// ------------------------------------------------------------ leitura

int prog_ler(ProgRegistro *saida, int max) {
  int i, k = 0, maisVelho = -1, perfil = perfis_ativo();
  if (!saida || max < 1) return 0;
  TRANCAR();
  carregar();
  for (i = 0; i < nRegs; i++) {
    int j;
    if (regs[i].perfil != perfil) continue;
    if (k < max) { saida[k++] = regs[i]; continue; }
    // O limite vale DEPOIS da escolha dos mais novos. Truncar na ordem do
    // arquivo antes de ordenar descartava justamente a sessao recem-gravada.
    if (maisVelho < 0) {
      maisVelho = 0;
      for (j = 1; j < k; j++)
        if (maisNovoPrimeiro(&saida[j], &saida[maisVelho]) > 0) maisVelho = j;
    }
    if (maisNovoPrimeiro(&regs[i], &saida[maisVelho]) < 0) {
      saida[maisVelho] = regs[i];
      maisVelho = -1;
    }
  }
  DESTRANCAR();
  qsort(saida, (size_t)k, sizeof *saida, maisNovoPrimeiro);
  return k;
}

static int removidoVenceDe(int perfil, const char *imdb, long long instanteMs);
static int adiadoVenceDe(int perfil, const char *imdb, const char *tipo, long long instanteMs,
                         int meio);

int prog_continuar_de_perfil(int perfil, int pctConcluido, ProgRegistro *saida) {
  return prog_continuar_de_perfil_min(perfil, 1, pctConcluido, saida);
}

int prog_continuar_de_perfil_min(int perfil, int pctMinimo, int pctConcluido, ProgRegistro *saida) {
  int i, melhor = -1;
  if (!saida) return 0;
  TRANCAR();
  carregar();
  for (i = 0; i < nRegs; i++) {
    const ProgRegistro *r = &regs[i];
    double p;
    if (r->perfil != perfil || r->durSeg < 60.0) continue;
    p = r->posSeg / r->durSeg;
    if (!prog_inicio_continuar(r, pctMinimo) || p * 100.0 >= pctConcluido) continue;
    if (removidoVenceDe(perfil, r->contentId, r->lastWatchedMs) ||
        adiadoVenceDe(perfil, r->contentId, r->tipo, r->lastWatchedMs, 0)) continue;
    if (melhor < 0 || maisNovoPrimeiro(r, &regs[melhor]) < 0) melhor = i;
  }
  if (melhor >= 0) *saida = regs[melhor];
  DESTRANCAR();
  return melhor >= 0;
}

int prog_por_chave(const char *chave, ProgRegistro *saida) {
  int i;
  if (!chave || !*chave) return 0;
  TRANCAR();
  carregar();
  i = achar(perfis_ativo(), chave);
  if (i >= 0 && saida) *saida = regs[i];
  DESTRANCAR();
  return i >= 0;
}

int prog_pendentes(ProgRegistro *saida, int max) {
  int i, k = 0, perfil = perfis_ativo();
  if (!saida || max < 1) return 0;
  TRANCAR();
  carregar();
  for (i = 0; i < nRegs && k < max; i++)
    if (regs[i].perfil == perfil && (regs[i].pendente || regs[i].videoIdPendente))
      saida[k++] = regs[i];
  DESTRANCAR();
  return k;
}

// ------------------------------------------------------------ escrita

// videoId vai para a CONTA e precisa ser o id externo publicado. O apelido
// interno de idcanal.c so existe na sessao; persisti-lo quebraria o sync e a
// retomada depois do processo morrer. Ele cabe em 64 bytes justamente porque
// o id externo nao cabe — entao aqui vale menos que o par serie+temporada+
// episodio ja gravado na chave.
static int videoIdExternoValido(const char *videoId, size_t cap) {
  return videoId && *videoId &&
         strncmp(videoId, IDCANAL_PREFIXO, sizeof IDCANAL_PREFIXO - 1) &&
         strnlen(videoId, cap) < cap && !strpbrk(videoId, "\t\r\n");
}

static void adiadoTirar(int perfil, const char *obra, int serie);
static void adiadoAssentar(int perfil, const char *obra, int serie);

static int progGravarLocalVideo(const char *imdb, int temporada, int episodio,
                                double posSeg, double durSeg, int tocou,
                                const char *videoId) {
  ProgRegistro r;
  int i, ok;
  if (!imdb || !*imdb || !temposValidos(posSeg, durSeg)) return 0;
  if (jfid_e(imdb)) return 0;   // personal-server ids never sync to the account
  memset(&r, 0, sizeof r);
  { int tI = 0, eI = 0;
    prog_content_id(r.contentId, sizeof r.contentId, imdb, &tI, &eI);
    if (!(episodio > 0)) { temporada = tI; episodio = eI; } }
  if (!r.contentId[0]) return 0;
  r.perfil = perfis_ativo();
  r.temporada = episodio > 0 ? temporada : 0;
  r.episodio  = episodio > 0 ? episodio : 0;
  if (r.episodio > 0 && videoIdExternoValido(videoId, sizeof r.videoId))
    snprintf(r.videoId, sizeof r.videoId, "%s", videoId);
  snprintf(r.tipo, sizeof r.tipo, "%s", episodio > 0 ? "series" : "movie");
  prog_chave(r.chave, sizeof r.chave, r.contentId, r.temporada, r.episodio);
  r.posSeg = posSeg < 0 ? 0 : posSeg;
  r.durSeg = durSeg;
  r.lastWatchedMs = prog_agora_ms();
  r.pendente = 1;
  r.tocou = tocou;
  TRANCAR();
  carregar();
  if (prog_marca_manual(r.posSeg, r.durSeg, tocou))
    adiadoAssentar(r.perfil, r.contentId, r.episodio > 0);
  else
    adiadoTirar(r.perfil, r.contentId, r.episodio > 0);   // assistiu aqui: o adiamento acaba
  i = achar(r.perfil, r.chave);
  if (i >= 0) {
    if (!r.videoId[0] && videoIdExternoValido(regs[i].videoId, sizeof r.videoId))
      snprintf(r.videoId, sizeof r.videoId, "%s", regs[i].videoId);
    r.videoIdPendente = regs[i].videoIdPendente;
  } else {
    i = abrirVaga();
    if (i >= 0 && i == nRegs) nRegs++;
  }
  if (i < 0) { DESTRANCAR(); return 0; }
  regs[i] = r;
  ok = gravarSoltando(1);
  return ok;
}

int prog_gravar_local_video(const char *imdb, int temporada, int episodio,
                            double posSeg, double durSeg, int tocou,
                            const char *videoId) {
  if (imdb && !strncmp(imdb, "arq:", 4)) return 0;   // do arquivo do canal: o endereco vence
  return progGravarLocalVideo(imdb, temporada, episodio, posSeg, durSeg,
                              tocou, videoId);
}

int prog_gravar_local(const char *imdb, int temporada, int episodio,
                      double posSeg, double durSeg, int tocou) {
  const char *videoId = imdb && idbase_tem_episodio(imdb) ? imdb : NULL;
  return prog_gravar_local_video(imdb, temporada, episodio, posSeg, durSeg,
                                 tocou, videoId);
}

int prog_aplicar_remoto(const ProgRegistro *rem) {
  ProgRegistro r;
  int i;
  if (!rem || !rem->contentId[0] || !temposValidos(rem->posSeg, rem->durSeg) ||
      !memchr(rem->contentId, 0, sizeof rem->contentId) ||
      !memchr(rem->videoId, 0, sizeof rem->videoId) ||
      !memchr(rem->chave, 0, sizeof rem->chave) ||
      !memchr(rem->tipo, 0, sizeof rem->tipo)) return 0;
  r = *rem;
  r.perfil = perfis_ativo();
  r.pendente = 0;
  r.videoIdPendente = 0;
  if (r.posSeg < 0) r.posSeg = 0;
  if (!r.chave[0]) prog_chave(r.chave, sizeof r.chave, r.contentId, r.temporada, r.episodio);
  if (!r.tipo[0]) snprintf(r.tipo, sizeof r.tipo, "%s", r.episodio > 0 ? "series" : "movie");
  TRANCAR();
  carregar();
  i = achar(r.perfil, r.chave);
  if (i >= 0) {
    if (regs[i].videoIdPendente) {
      r.videoIdPendente = 1;
      snprintf(r.videoId, sizeof r.videoId, "%s", regs[i].videoId);
    } else if (!r.videoId[0] && regs[i].videoId[0]) {
      snprintf(r.videoId, sizeof r.videoId, "%s", regs[i].videoId);
    }
  }
  // `tocou` nao viaja: posicao de outro aparelho e desconhecida (-1), salvo o
  // eco do proprio push (mesma posicao e duracao, updated_at mais novo).
  r.tocou = i >= 0 && fabs(r.posSeg - regs[i].posSeg) <= 5.0 &&
            fabs(r.durSeg - regs[i].durSeg) < 1.0 ? regs[i].tocou : -1;
  if (i >= 0) {
    if (regs[i].pendente || r.lastWatchedMs <= regs[i].lastWatchedMs) { DESTRANCAR(); return 0; }
  } else {
    i = abrirVaga();
    if (i < 0) { DESTRANCAR(); return 0; }
    if (i == nRegs) nRegs++;
  }
  regs[i] = r;
  gravarSoltando(0);
  return 1;
}

int prog_tocou(const char *imdb) {
  char chave[48];
  ProgRegistro r;
  if (!imdb || !*imdb) return -1;
  prog_chave(chave, sizeof chave, imdb, 0, 0);
  return prog_por_chave(chave, &r) ? r.tocou : -1;
}

void prog_confirmar_empurrados(const ProgRegistro *enviados, int n) {
  int i, k, mudou = 0;
  if (!enviados || n < 1) return;
  TRANCAR();
  carregar();
  for (k = 0; k < n; k++) {
    const ProgRegistro *e = &enviados[k];
    if (!memchr(e->chave, 0, sizeof e->chave) ||
        !memchr(e->videoId, 0, sizeof e->videoId)) continue;
    i = achar(e->perfil, e->chave);
    if (i >= 0 && (regs[i].pendente || regs[i].videoIdPendente) &&
        regs[i].videoIdPendente == e->videoIdPendente &&
        regs[i].lastWatchedMs == e->lastWatchedMs &&
        regs[i].posSeg == e->posSeg && regs[i].durSeg == e->durSeg &&
        !strcmp(regs[i].videoId, e->videoId)) {
      regs[i].pendente = 0;
      regs[i].videoIdPendente = 0;
      mudou = 1;
    }
  }
  if (mudou) gravarSoltando(0); else DESTRANCAR();
}

// Compatibilidade para confirmacoes imediatas por chave. Um pedido de rede
// em voo usa prog_confirmar_empurrados com a copia que de fato enviou.
void prog_marcar_empurrados(const char *const *chaves, int n) {
  int i, k, perfil = perfis_ativo(), mudou = 0;
  if (!chaves || n < 1) return;
  TRANCAR();
  carregar();
  for (k = 0; k < n; k++) {
    if (!chaves[k]) continue;
    i = achar(perfil, chaves[k]);
    if (i >= 0 && (regs[i].pendente || regs[i].videoIdPendente)) {
      regs[i].pendente = 0;
      regs[i].videoIdPendente = 0;
      mudou = 1;
    }
  }
  if (mudou) gravarSoltando(0); else DESTRANCAR();
}

void prog_remover(const char *chave) {
  int i;
  if (!chave || !*chave) return;
  TRANCAR();
  carregar();
  i = achar(perfis_ativo(), chave);
  if (i >= 0) { regs[i] = regs[--nRegs]; gravarSoltando(0); }
  else DESTRANCAR();
}

// --- REMOCOES DE "CONTINUAR ASSISTINDO" ---------------------------------------
//
// SO EM MEMORIA, e de proposito. A janela que isto cobre e a do DELETE em voo
// e a do servidor que ainda nao refletiu (segundos, no pior caso o ciclo de
// sync seguinte). Numa abertura nova do app os tres servidores ja receberam o
// DELETE — ou ele falhou, e ai mostrar o card de volta e a verdade, e a pessoa
// tira de novo. Persistir exigiria um formato novo em progresso.txt, que o
// push para a conta le linha a linha como progresso (prog_pendentes).
//
// 32 cabem com folga: a fileira mostra 12, e ninguem tira mais que isso numa
// sessao. Cheio, a vaga mais velha e reaproveitada — e a que o servidor ja
// teve mais tempo de refletir.
#define PROG_REMOVIDOS_MAX 32
static struct { int perfil; char obra[24]; long long ms; } removidos[PROG_REMOVIDOS_MAX];
static int nRemovidos;

void prog_marcar_removido(const char *imdb) {
  char obra[24];
  int i, alvo = -1, perfil = perfis_ativo();
  long long agora = prog_agora_ms();
  prog_content_id(obra, sizeof obra, imdb, NULL, NULL);
  if (!obra[0]) return;
  TRANCAR();
  for (i = 0; i < nRemovidos && alvo < 0; i++)
    if (removidos[i].perfil == perfil && !strcmp(removidos[i].obra, obra)) alvo = i;
  if (alvo < 0 && nRemovidos < PROG_REMOVIDOS_MAX) alvo = nRemovidos++;
  if (alvo < 0) {
    alvo = 0;
    for (i = 1; i < nRemovidos; i++) if (removidos[i].ms < removidos[alvo].ms) alvo = i;
  }
  removidos[alvo].perfil = perfil;
  snprintf(removidos[alvo].obra, sizeof removidos[alvo].obra, "%s", obra);
  removidos[alvo].ms = agora;
  subirRevisao();
  DESTRANCAR();
  if (aoRetirar) aoRetirar(imdb);
}

// Vale para QUALQUER perfil: a escolha de perfil olha o ultimo item de quem
// ainda nao esta ativo. Chamar com a trava tomada.

int prog_removido_vence(const char *imdb, long long instanteMs) {
  int r;
  TRANCAR();
  r = removidoVenceDe(perfis_ativo(), imdb, instanteMs);
  DESTRANCAR();
  return r;
}

static int removidoVenceDe(int perfil, const char *imdb, long long instanteMs) {
  char obra[24];
  int i;
  long long ms = 0;
  prog_content_id(obra, sizeof obra, imdb, NULL, NULL);
  if (!obra[0]) return 0;
  for (i = 0; i < nRemovidos; i++)
    if (removidos[i].perfil == perfil && !strcmp(removidos[i].obra, obra)) { ms = removidos[i].ms; break; }
  if (!ms) return 0;
  // EMPATE FICA COM A REMOCAO: o mesmo milissegundo e o proprio item que foi
  // tirado, nao uma sessao nova.
  if (instanteMs > ms) return 0;
  // ASSISTIU DE NOVO AQUI: o player gravou depois da remocao. O item da
  // refacao pode vir do Trakt com o paused_at velho (o scrobble ainda nao
  // chegou la), e sem esta consulta o registro local novo perderia para ele.
  carregar();
  for (i = 0; i < nRegs; i++)
    if (regs[i].perfil == perfil && !strcmp(regs[i].contentId, obra) &&
        regs[i].lastWatchedMs > ms) return 0;
  return 1;
}

// --- "OCULTO DE CONTINUAR ASSISTINDO" (#203), PERSISTIDO ----------------------
//
// O "Tirar de Continuar assistindo" nao fazia nada num item "A seguir": ele nao
// tem ponto de retomada para apagar, e o proximo episodio e RECALCULADO a cada
// ciclo (Trakt/Simkl/conta). A lista abaixo guarda "esta obra, neste perfil,
// foi tirada em <instante>" EM DISCO (cwoculto.txt) e vale para todas as fontes
// (descoberta.c aplica em montarContinuar).
//
// VOLTA SOZINHA quando a pessoa assiste um episodio NOVO da obra: o item da
// fonte remota (ou o registro local) com instante MAIS NOVO que o carimbo vence
// a ocultacao. O "a seguir" velho tem o instante do ultimo episodio visto, que
// e anterior ao carimbo, e por isso continua fora. Sem esta regra a serie
// ficaria presa fora da fileira para sempre.
#define ARQ_OCULTO "cwoculto.txt"
#define OCULTOS_MAX 64
static struct { int perfil; char obra[24]; long long ms; } ocultos[OCULTOS_MAX];
static int nOcultos, ocultosCarregado;

static void ocultosCarregar(void) {
  char *buf, *linha, *ctx;
  if (ocultosCarregado) return;
  ocultosCarregado = 1;
  nOcultos = 0;
  buf = dados_ler(ARQ_OCULTO);
  if (!buf) return;
  for (linha = strtok_r(buf, "\n", &ctx); linha && nOcultos < OCULTOS_MAX;
       linha = strtok_r(NULL, "\n", &ctx)) {
    int perfil = 0, n = 0; long long ms = 0; char obra[24];
    if (sscanf(linha, "%d\t%23[^\t]\t%lld%n", &perfil, obra, &ms, &n) < 3) continue;
    ocultos[nOcultos].perfil = perfil;
    snprintf(ocultos[nOcultos].obra, sizeof ocultos[nOcultos].obra, "%s", obra);
    ocultos[nOcultos].ms = ms;
    nOcultos++;
  }
  free(buf);
}

static void ocultosGravar(void) {
  char *buf = (char *)malloc((size_t)nOcultos * 64 + 8), *p;
  int i;
  if (!buf) return;
  p = buf; *p = 0;
  for (i = 0; i < nOcultos; i++)
    p += sprintf(p, "%d\t%s\t%lld\n", ocultos[i].perfil, ocultos[i].obra, ocultos[i].ms);
  dados_gravar(ARQ_OCULTO, buf);
  free(buf);
}

static int ocultoIndice(int perfil, const char *obra) {
  int i;
  for (i = 0; i < nOcultos; i++)
    if (ocultos[i].perfil == perfil && !strcmp(ocultos[i].obra, obra)) return i;
  return -1;
}

void prog_ocultar_continuar(const char *imdb) {
  char obra[24];
  int i, perfil = perfis_ativo();
  long long agora = prog_agora_ms();
  prog_content_id(obra, sizeof obra, imdb, NULL, NULL);
  if (!obra[0]) return;
  TRANCAR();
  ocultosCarregar();
  i = ocultoIndice(perfil, obra);
  if (i < 0 && nOcultos < OCULTOS_MAX) i = nOcultos++;
  if (i < 0) {   // cheio: a vaga mais velha
    int k; i = 0;
    for (k = 1; k < nOcultos; k++) if (ocultos[k].ms < ocultos[i].ms) i = k;
  }
  ocultos[i].perfil = perfil;
  snprintf(ocultos[i].obra, sizeof ocultos[i].obra, "%s", obra);
  ocultos[i].ms = agora;
  subirRevisao();
  ocultosGravar();
  DESTRANCAR();
  if (aoRetirar) aoRetirar(imdb);
}

// Chamar com a trava tomada. 1 = continua oculto.
static int ocultoVence(int perfil, const char *obra, long long instanteMs) {
  int i = ocultoIndice(perfil, obra), k;
  if (i < 0) return 0;
  if (instanteMs > ocultos[i].ms) return 0;
  carregar();
  for (k = 0; k < nRegs; k++)
    if (regs[k].perfil == perfil && !strcmp(regs[k].contentId, obra) &&
        regs[k].lastWatchedMs > ocultos[i].ms) return 0;
  return 1;
}

int prog_oculto_vence(const char *imdb, long long instanteMs) {
  char obra[24];
  int r;
  prog_content_id(obra, sizeof obra, imdb, NULL, NULL);
  if (!obra[0]) return 0;
  TRANCAR();
  ocultosCarregar();
  r = ocultoVence(perfis_ativo(), obra, instanteMs);
  DESTRANCAR();
  return r;
}

int prog_oculto_soltar(const char *imdb, long long instanteMs) {
  char obra[24];
  int i, r = 0, perfil = perfis_ativo();
  prog_content_id(obra, sizeof obra, imdb, NULL, NULL);
  if (!obra[0]) return 0;
  TRANCAR();
  ocultosCarregar();
  i = ocultoIndice(perfil, obra);
  if (i >= 0 && !ocultoVence(perfil, obra, instanteMs)) {
    ocultos[i] = ocultos[--nOcultos];
    subirRevisao();
    ocultosGravar();
    r = 1;
  }
  DESTRANCAR();
  return r;
}

// --- "ADIAR POR 7 DIAS" -------------------------------------------------------
//
// SO EXIBICAO, como cwretido.h: o item continua no catalogo com o ponto dele, e
// quem desenha a fileira pergunta aqui. Nenhum ponto e guardado. Lista propria,
// e nao a dos ocultos: aquela avisa o Farol e devolve a obra com episodio novo.
// `ms` e quando adiou; `visto`, o instante do ponto na hora (o relogio do
// servidor pode estar a frente do da TV).
//
// RELOGIO ERRADO: so esconde dentro de [ms - folga, ms + prazo). Fora disso a
// obra aparece, entao data muito atras ou muito a frente nunca esconde para
// sempre.
#define ARQ_ADIADO "cwadiado.txt"
#define ADIADOS_MAX 64
#define ADIADO_FOLGA_MS (60LL * 60 * 1000)
// A marcacao volta das contas com o relogio delas.
#define ADIADO_ECO_MS (5LL * 60 * 1000)
typedef struct { int perfil, serie; char obra[48]; long long ms, visto, eco; } Adiado;
static Adiado adiados[ADIADOS_MAX];
static int nAdiados, adiadosCarregado;

static void adiadosCarregar(void) {
  char *buf, *linha, *ctx;
  if (adiadosCarregado) return;
  adiadosCarregado = 1;
  nAdiados = 0;
  buf = dados_ler(ARQ_ADIADO);
  if (!buf) return;
  for (linha = strtok_r(buf, "\n", &ctx); linha && nAdiados < ADIADOS_MAX;
       linha = strtok_r(NULL, "\n", &ctx)) {
    Adiado a;
    memset(&a, 0, sizeof a);
    if (sscanf(linha, "%d\t%d\t%47[^\t]\t%lld\t%lld\t%lld", &a.perfil, &a.serie, a.obra, &a.ms,
               &a.visto, &a.eco) < 5 || a.ms <= 0) continue;
    adiados[nAdiados++] = a;
  }
  free(buf);
}

static int adiadosGravar(void) {
  char *buf = (char *)malloc((size_t)nAdiados * 128 + 8), *p;
  int i, ok;
  if (!buf) return 0;
  p = buf; *p = 0;
  for (i = 0; i < nAdiados; i++)
    p += sprintf(p, "%d\t%d\t%s\t%lld\t%lld\t%lld\n", adiados[i].perfil, adiados[i].serie,
                 adiados[i].obra, adiados[i].ms, adiados[i].visto, adiados[i].eco);
  ok = dados_gravar(ARQ_ADIADO, buf);
  free(buf);
  return ok;
}

static void adiadosEsquecerCache(void) { nAdiados = 0; adiadosCarregado = 0; }

static int adiadoSerie(const char *tipo) { return !tipo || strcmp(tipo, "movie") != 0; }

// "tmdb:550" e um filme E uma serie: fora dos ids unicos, o tipo faz parte.
static int adiadoMesmoTipo(const char *obra, int a, int b) {
  return a == b || idbase_e_imdb(obra) || jfid_e(obra);
}

static int adiadoIndice(int perfil, const char *obra, int serie) {
  int i;
  for (i = 0; i < nAdiados; i++)
    if (adiados[i].perfil == perfil && !strcmp(adiados[i].obra, obra) &&
        adiadoMesmoTipo(obra, adiados[i].serie, serie)) return i;
  return -1;
}

// Com a trava tomada.
static void adiadoTirar(int perfil, const char *obra, int serie) {
  int i;
  adiadosCarregar();
  i = adiadoIndice(perfil, obra, serie);
  if (i < 0) return;
  adiados[i] = adiados[--nAdiados];
  subirRevisao();
  adiadosGravar();
}

// Com a trava tomada. Marcacao manual: o que ela carimba agora nao traz de volta.
static void adiadoAssentar(int perfil, const char *obra, int serie) {
  long long ate = prog_agora_ms() + ADIADO_ECO_MS;
  int i;
  adiadosCarregar();
  i = adiadoIndice(perfil, obra, serie);
  if (i < 0 || adiados[i].eco >= ate) return;
  adiados[i].eco = ate;
  subirRevisao();
  adiadosGravar();
}

// Com a trava tomada. 1 = continua adiado para um item de instante `instanteMs`;
// `meio` = o item esta no meio do video. A folga do eco (`eco`) so vale para o que
// parece marcacao: no meio do video, o que for mais novo que o adiamento solta.
static int adiadoVence(const Adiado *a, long long instanteMs, int meio) {
  long long agora = prog_agora_ms(), base = a->visto > a->ms ? a->visto : a->ms;
  long long marca = a->eco > base ? a->eco : base;
  int k;
  if (agora < a->ms - ADIADO_FOLGA_MS || agora - a->ms >= PROG_ADIAR_MS) return 0;
  if (instanteMs > (meio ? base : marca)) return 0;
  // Progresso mais novo que chegou de outro aparelho (ou foi gravado aqui).
  carregar();
  for (k = 0; k < nRegs; k++)
    if (regs[k].perfil == a->perfil &&
        regs[k].lastWatchedMs > (prog_marca_manual(regs[k].posSeg, regs[k].durSeg, -1) ? marca : base) &&
        !strcmp(regs[k].contentId, a->obra) &&
        adiadoMesmoTipo(a->obra, a->serie, adiadoSerie(regs[k].tipo))) return 0;
  return 1;
}

static int adiadoVenceDe(int perfil, const char *imdb, const char *tipo, long long instanteMs,
                         int meio) {
  char obra[48];
  int i;
  adiadosCarregar();
  if (!nAdiados) return 0;
  prog_content_id(obra, sizeof obra, imdb, NULL, NULL);
  i = obra[0] ? adiadoIndice(perfil, obra, adiadoSerie(tipo)) : -1;
  return i >= 0 && adiadoVence(&adiados[i], instanteMs, meio);
}

int prog_adiado_vence_em(const char *imdb, const char *tipo, long long instanteMs, int pct) {
  int r;
  if (!imdb || !*imdb) return 0;
  TRANCAR();
  r = adiadoVenceDe(perfis_ativo(), imdb, tipo, instanteMs, pct > 0 && pct < 100);
  DESTRANCAR();
  return r;
}

int prog_adiado_vence(const char *imdb, const char *tipo, long long instanteMs) {
  return prog_adiado_vence_em(imdb, tipo, instanteMs, 0);
}

int prog_adiado_serie(const char *imdb, long long vistoMs) {
  return prog_adiado_vence(imdb, "series", vistoMs);
}

void prog_adiar_marcou(const char *imdb, const char *tipo) {
  char obra[48];
  prog_content_id(obra, sizeof obra, imdb, NULL, NULL);
  if (!obra[0]) return;
  TRANCAR();
  adiadoAssentar(perfis_ativo(), obra, adiadoSerie(tipo));
  DESTRANCAR();
}

unsigned prog_adiado_rev(void) {
  // Fio de desenho: por quadro, so comparacoes; refaz quando os registros ou o
  // perfil mudam, ou quando o relogio cruza o comeco ou o fim de um prazo.
  static unsigned valor, vistaRev = ~0u;
  static int vistoPerfil = -1;
  static long long de, ate;
  unsigned r = prog_revisao();
  int i, perfil = perfis_ativo();
  long long agora = prog_agora_ms();
  if (r == vistaRev && perfil == vistoPerfil && agora >= de && agora < ate) return valor;
  vistaRev = r; vistoPerfil = perfil;
  de = LLONG_MIN; ate = LLONG_MAX; valor = 0;
  TRANCAR();
  adiadosCarregar();
  for (i = 0; i < nAdiados; i++) {
    const Adiado *a = &adiados[i];
    long long lim[2] = { a->ms - ADIADO_FOLGA_MS, a->ms + PROG_ADIAR_MS };
    const char *c;
    int k;
    if (a->perfil != perfil) continue;
    for (k = 0; k < 2; k++) {
      if (lim[k] <= agora) { if (lim[k] > de) de = lim[k]; }
      else if (lim[k] < ate) ate = lim[k];
    }
    if (!adiadoVence(a, 0, 0)) continue;
    for (c = a->obra; *c; c++) valor = (valor ^ (unsigned char)*c) * 16777619u;
    valor = (valor ^ (unsigned)a->serie) * 16777619u;
    valor = (valor ^ (unsigned)a->ms) * 16777619u;
    valor = (valor ^ (unsigned)a->visto) * 16777619u;
    valor = ((valor ^ (unsigned)a->eco) * 16777619u) | 1u;
  }
  DESTRANCAR();
  return valor;
}

long long prog_adiar_continuar(const char *imdb, const char *tipo, long long vistoMs) {
  Adiado novo, antes;
  int i, k, ok, nAntes;
  memset(&novo, 0, sizeof novo);
  prog_content_id(novo.obra, sizeof novo.obra, imdb, NULL, NULL);
  if (!novo.obra[0]) return 0;
  novo.perfil = perfis_ativo();
  novo.serie = adiadoSerie(tipo);
  novo.ms = prog_agora_ms();
  novo.visto = vistoMs;
  TRANCAR();
  carregar();
  for (k = 0; k < nRegs; k++)
    if (regs[k].perfil == novo.perfil && regs[k].lastWatchedMs > novo.visto &&
        !strcmp(regs[k].contentId, novo.obra) &&
        adiadoMesmoTipo(novo.obra, novo.serie, adiadoSerie(regs[k].tipo)))
      novo.visto = regs[k].lastWatchedMs;
  adiadosCarregar();
  nAntes = nAdiados;
  i = adiadoIndice(novo.perfil, novo.obra, novo.serie);
  if (i < 0 && nAdiados < ADIADOS_MAX) i = nAdiados++;
  if (i < 0)   // cheio: a vaga mais velha
    for (i = 0, k = 1; k < nAdiados; k++) if (adiados[k].ms < adiados[i].ms) i = k;
  antes = adiados[i];
  adiados[i] = novo;
  ok = adiadosGravar();
  if (!ok) { adiados[i] = antes; nAdiados = nAntes; }   // sem disco: nada adiado
  else subirRevisao();
  DESTRANCAR();
  return ok ? novo.ms + PROG_ADIAR_MS : 0;
}

void prog_adiar_desfazer(const char *imdb, const char *tipo) {
  char obra[48];
  prog_content_id(obra, sizeof obra, imdb, NULL, NULL);
  if (!obra[0]) return;
  TRANCAR();
  adiadoTirar(perfis_ativo(), obra, adiadoSerie(tipo));
  DESTRANCAR();
}

void prog_esquecer_tudo(void) {
  TRANCAR();
  esperarFio();
  // Uma gravacao ja fotografada por outro fio nao pode trazer o arquivo de volta.
  pthread_mutex_lock(&disco);
  dados_apagar(ARQ);
  discoSeq = ++fotoSeq;
  pthread_mutex_unlock(&disco);
  subirRevisao();
  dados_apagar(ARQ_OCULTO);
  dados_apagar(ARQ_ADIADO);
  nAdiados = 0; adiadosCarregado = 0;
  carregado = 0;
  nRegs = 0;
  nOcultos = 0; ocultosCarregado = 0;
  // Logout: as remocoes eram da conta que saiu.
  nRemovidos = 0;
  DESTRANCAR();
}
