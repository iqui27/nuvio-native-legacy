// Implementacao de farolsinal.h — issue 38 (PLANO-GOSTO 1.3 e 2.2).
//
// O desenho inteiro gira em volta de uma ideia so: o que a tabela 2.2 paga e
// por VEZ (uma entrada do diario, um gesto, uma saida do player), e cada vez
// creditada fica num registro (`Cred`) com a chave da ficha usada e o delta
// que entrou. Desfazer e achar o registro e devolver o delta com sinal
// trocado — apagar entrada do diario, desmarcar visto, tirar do salvos e
// desfazer "nao e para mim" passam pelo mesmo caminho. Pendencia e o mesmo
// registro ainda sem ficha; quando ela chega o delta esperado aplica na
// hora, sem recomputar nada.
//
// Identidades (todas hash, nunca texto):
//   idh = fnv64(id)                    — a obra ("desmarcar o titulo inteiro")
//   hb  = fnv64(id | T | E | dom)      — a vez, no dominio do sinal
//   eh  = hb ^ mix(quando)             — a entrega pontual (dedup de evento)
// K_VEZ e K_GESTO dividem o dominio das vezes assistidas: o eco que a conta
// devolve de um gesto manual (ou a entrada do player que chega DEPOIS do
// check otimista) casa pela hb e vira ajuste, nunca segundo credito.
#ifdef _WIN32
#define NV_LINK nv_link
#else
#define NV_LINK link
#endif
#include "farolsinal.h"
#include "senserede.h"
#include "dados.h"
#include "dormiu.h"
#include "farolanel.h"
#include "idbase.h"
#include "js.h"
#include "mapa.h"
#include "perfis.h"
#include "perfisessao.h"
#include "progresso.h"
#include "salvos.h"
#include "sessao.h"
#include "visto.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#ifdef NV_UM_FIO
#include "fio1.h"
#endif

extern __attribute__((weak)) int perfil_ajustes_travados(int idx);
extern __attribute__((weak)) int perfil_infantil_ativo(void);
extern __attribute__((weak)) int perfil_infantil(int idx);
extern __attribute__((weak)) int seguro_perfil_ativo(void);
extern __attribute__((weak)) int farolconsent_estado_perfil(int perfil);
extern __attribute__((weak)) void farol_gosto_atualizado(void);
extern __attribute__((weak)) void farol_gosto_atualizado_fundo(void);
static int gostoTravado(void) {
  return perfil_ajustes_travados && perfil_ajustes_travados(perfis_ativo());
}
static int infantilAtivo(void) {
  return perfil_infantil_ativo && perfil_infantil_ativo();
}
static int seguroAtivo(void) {
  return seguro_perfil_ativo && seguro_perfil_ativo();
}
static int consentimentoPermite(int perfil) {
  if (infantilAtivo() || gostoTravado() || seguroAtivo()) return 0;
  if (perfil_infantil && perfil_infantil(perfil)) return 0;
  if (farolconsent_estado_perfil) {
    int st = farolconsent_estado_perfil(perfil);
    return st == 1 || st == 2;   // SO_TV ou SIM; NAO_PERGUNTADO mantem pendente
  }
  return 1;
}
static uint32_t satInc(uint32_t v) { return v < UINT32_MAX ? v + 1u : UINT32_MAX; }
static uint32_t satDec(uint32_t v) { return v > 0u ? v - 1u : 0u; }

#define FSIN_NOMES_MAX 512
static struct {
  uint8_t dim;
  int32_t id;
  char nome[64];
} nomeT[FSIN_NOMES_MAX];
static int nNomeT, nomeTProx;

static void regNomeLocked(int dim, int32_t id, const char *nome) {
  int i;
  if (!id || !nome || !nome[0]) return;
  for (i = 0; i < nNomeT; i++) {
    if (nomeT[i].dim == dim && nomeT[i].id == id) {
      snprintf(nomeT[i].nome, sizeof nomeT[i].nome, "%s", nome);
      return;
    }
  }
  if (nNomeT < FSIN_NOMES_MAX) i = nNomeT++;
  else { i = nomeTProx; nomeTProx = (nomeTProx + 1) % FSIN_NOMES_MAX; }
  nomeT[i].dim = (uint8_t)dim;
  nomeT[i].id = id;
  snprintf(nomeT[i].nome, sizeof nomeT[i].nome, "%s", nome);
}

static void regDetalheNomes(const MapaDetalhe *tmp) {
  int i;
  if (!tmp) return;
  for (i = 0; i < tmp->nGente && i < MAPA_GENTE_MAX; i++) {
    if (!tmp->gente[i].nome[0]) continue;
    if (tmp->gente[i].id > 0)
      regNomeLocked(FG_DIM_PESSOA, (int32_t)tmp->gente[i].id, tmp->gente[i].nome);
    regNomeLocked(FG_DIM_PESSOA, mapa_hash_nome(tmp->gente[i].nome),
                  tmp->gente[i].nome);
  }
  for (i = 0; i < tmp->nKw && i < MAPA_KW_MAX; i++) {
    const char *n = tmp->kw[i].nome[0] ? mapa_tema_nome(tmp->kw[i].nome) : NULL;
    if (!tmp->kw[i].id || !tmp->kw[i].nome[0]) continue;
    regNomeLocked(FG_DIM_TEMA, (int32_t)tmp->kw[i].id, n ? n : tmp->kw[i].nome);
  }
}

// Dominios de sinal: o "tipo" do credito, dobrado na hb para que canais de
// desfazer nao se cruzem (tirar dos salvos nao apaga o abandono etc.).
enum {
  K_VEZ,        // entrada do diario (o caminho central)
  K_GESTO,      // marcou assistido na mao (mesma hb da vez -> fusao no eco)
  K_SAIDA,      // abandono cedo na saida do player (nao desfaz com "nao vi")
  K_SALVO,
  K_TIROU,
  K_INTERESSE,
  K_RECUSA,
  K_MAIS,
  K_TEMP,       // temporada completa (uma vez por temporada)
  K_LARGADA,    // serie largada 21 dias (uma vez por titulo)
  K_NOTA        // nota antiga do Trakt (/sync/ratings, uma vez por conta)
};

#define FSIN_PEND_N   32    // fila de pendencias (secao 2.1: "fila de 32")
#define FSIN_CRED_N   512   // janela de creditos locais (por perfil, em disco)
#define FSIN_CRED_IMPORT_MAX 65536  // identidades importadas por perfil
#define FSIN_CRED_MAX (FSIN_CRED_N + FSIN_CRED_IMPORT_MAX)
#define FSIN_OBRA_N   1024  // chaves de ficha ja contadas em `titulos`
#define FSIN_PED_N    64    // pedidos de ficha para a fila lenta
#define FSIN_ALIAS_N  64    // chave pedida -> chave real da ficha
#define FSIN_ORI_N    64    // origens de Play recentes
#define FSIN_TEMP_N   8     // temporadas esperando conferida de "completa"
#define FSIN_USO_ALVO_PRAZO_MS (10u * 60u * 1000u) // prazo de 10 min para tocar apos abrir do Farol
#define FSIN_ABAND_MIN_S  60.0     // parou antes de 1 min: nem sinal
#define FSIN_ABAND_PCT    20.0     // largou antes de 20%: abandono cedo
#define FSIN_JANELA_FALHA (5u*60u*1000u)   // ms; falha de fonte anula abandono
#define FSIN_SONO_JANELA  (2*3600)         // suspeita de sono vale 2 h
#define FSIN_LARGADA_MS   (21LL*86400LL*1000LL)   // serie largada (secao 1.3)
#define FSIN_PEND_DIAS    30
#define FSIN_GRAVA_S      60
#define DIA_EPOCA         1767225600LL    // 1/1/2026 UTC = dia 0 do modelo
#define FSIN_VEZ_MAX      512             // entregas por fatia de varredura
#define FSIN_SEQ_TODA     INT_MAX         // curSeq sentinela: grupo do cursor
                                          // consumido inteiro (cursor FS 1)
                                          // — e "diario inteiro dentro do
                                          // modelo" no modelo restaurado
#define FSIN_RESGATE_FATIA 128            // entradas por fatia do resgate
                                          // incremental do diario
#define FSIN_AQUECE_TITULOS 400           // titulos mais novos por varredura
#define FSIN_NOTAS_MAX    512             // itens de /sync/ratings por entrega

typedef struct {
  uint64_t idh, hb, eh;   // obra / vez / entrega (hashes do topo)
  long long quando;       // epoch s da vez (decai junto; tambem da o dia)
  int64_t  chave;         // chave da ficha usada no credito (ja real, se veio)
  int32_t  delta;         // cap do credito / teto para deltaLivre (Q8.8)
  int32_t  aplicado;      // contribuicao real somada ao modelo por este Cred
  int16_t  faixa;         // faixaHora usada (para desfazer na mesma celula)
  uint8_t  kind;          // K_*
  uint8_t  orig;          // FarolNotaOrigem (0 = local/legado)
  int8_t   nota;          // 1..10 para K_NOTA
  uint8_t  semData;       // quando veio sem data do provedor
} Cred;

typedef struct {
  Cred     c;             // o credito esperando ficha (eh/kind identificam a vez)
  char     id[DIARIO_ID_MAX];
  long     tmdb;
  uint8_t  serie, tent;   // tent = buscas ja feitas (teto 2; depois solta)
  uint8_t  devolve;       // 1 = divida de estorno (o delta fica POSITIVO:
                          // sinais de tabela ja nascem negativos — o sinal
                          // nao pode ser o marcador)
} Pend;

typedef struct {
  int64_t  chave;         // a chave que as pendencias usam
  char     id[DIARIO_ID_MAX];
  long     tmdb;
  int      ger;           // esqGer na hora do pedido — esquecer invalida
  int      perfil;        // perfil da pendencia, independente do cache global
  uint8_t  serie;
} Ped;

typedef struct { int64_t de, para; } Ali;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  condPed = PTHREAD_COND_INITIALIZER;
static unsigned recusaRev;
#define TRAVA()  pthread_mutex_lock(&trava)
#define DTRAVA() pthread_mutex_unlock(&trava)

static void tocarRecusaRev(void) {
  __atomic_add_fetch(&recusaRev, 1u, __ATOMIC_RELEASE);
}

static struct {
  int    ligado;                    // ouvintes registrados / modulo acordado
  int    perfil;                    // 0 = nenhum modelo carregado
  int    rec;                       // "Recomendar nesta TV"
  long long cur;                    // cursor da varredura (epoch s)
  int    curSeq;                    // consumidas dentro do grupo `quando`==cur
  long long curRest;                // marca do resgate: ate aqui o diario
                                    // ja era do modelo restaurado (R1)
  long long varDe;                  // so entradas mais novas que isto (resgate)
  long long varCur;                 // cursor do resgate por lotes
  int    varSeq;                    // consumidas do grupo `quando`==varCur
  int    varrer;                    // varredura de diario pendente
  int    varGer;                    // geracao do cursor (RECARREGADO/limpeza)
  uint64_t varId[FSIN_AQUECE_TITULOS];    // ids de titulo ja contados na varredura
  int    nVarId;
  int    momentoBom;                // ultimo aviso do passo: sem player aberto
  int    largadaVarrida;            // serie-largada ja conferida nesta carga
  FarolGosto g;
  FarolFichaCache fc;
  Cred   *cred;              int nCred, capCred, nCredLoc;
  Pend   pend[FSIN_PEND_N];   int nPend;
  int64_t obra[FSIN_OBRA_N];  int nObra, obraProx;
  Ali    ali[FSIN_ALIAS_N];   int nAli;
  Ped    ped[FSIN_PED_N];     int nPed;
  struct { char id[DIARIO_ID_MAX]; short t; int perfil; int ger; }
         tempChk[FSIN_TEMP_N];
  int    nTempChk;
  struct { uint32_t h; uint8_t o, dia; } ori[FSIN_ORI_N];
  int    nOri, oriProx;
  FarolUsoContadores uso;
  struct { uint32_t h; uint32_t abertaMs; uint8_t fc, st; } usoAlvo; // st: 0=vazio, 1=aberta, 2=tocada
  int    usoSujo;
  int    sujo;                      // modelo/estado com gravacao pendente
  int    estadoFalhou;              // carga incompleta: preserva o par no disco
  int    fichaSujo;
  long long ultGrav;
  int    trocando;                  // init/troca de perfil em andamento
  int    pendTroca;                 // perfil que a troca em curso vai ativar
  int    diaFrio;                   // varredura esperando a carga do diario
  int    recarrega;                 // troca marcada pela restore: so le o disco
  int    esqGer;                    // subiu no esquecer/zera: invalida gravacao
  uint64_t mutGer;                   // revisao do estado para a calibracao
  uint64_t gravGer;                  // publicacao invalida flushes mais antigos
  int    fcLido;                    // arquivo de fichas ja entrou nesta carga
  char   dir[768];
} S;

static FarolSinalBusca busca;
static int      fioVivo;
static _Atomic int fioMorre;   // lido solto pelos fios antes de cada dep. externa
static pthread_t fioId;
// O fio de tras do passo: conferidas de temporada, varredura de largada e
// gravacoes — tudo o que a r2 viu parar o quadro (correcao FAROL38C).
static pthread_cond_t condTrab = PTHREAD_COND_INITIALIZER;
static pthread_cond_t condTroca = PTHREAD_COND_INITIALIZER;  // init/troca feita
static int      fioTrabVivo, fioTrabOcup;
static pthread_t fioTrabId;

static long long (*f_agora_s)(void);
static uint32_t  (*f_agora_ms)(void);
static long long agoraS(void) { return f_agora_s ? f_agora_s() : (long long)time(NULL); }
static uint32_t  agoraMs(void) {
  if (f_agora_ms) return f_agora_ms();
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
}

// ---------------------------------------------------------------- hash/dia --
static uint64_t mix64(uint64_t x) {
  x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33;
  x *= 0xc4ceb9fe1a85ec53ULL; x ^= x >> 33;
  return x;
}
static uint64_t fnv(const char *s) {
  uint64_t h = 1469598103934665603ULL;
  if (s) while (*s) { h ^= (unsigned char)*s++; h *= 1099511628211ULL; }
  return h;
}
static uint64_t h1(const char *id) { return fnv(id); }
static uint64_t h3(const char *id, int t, int e) {
  return fnv(id) ^ mix64((uint64_t)(unsigned)t * 0x9E3779B1u +
                         (uint64_t)(unsigned)e);
}
// hb de um sinal avulso: a obra no dominio `kind` (+ um inteiro, quando o
// sinal vale por temporada/dia).
static uint64_t hDom(const char *id, int kind, int n) {
  return fnv(id) ^ mix64((uint64_t)kind * 0xD6E8FEB86659FD93ULL + (unsigned)n);
}
static int diaDe(long long quando) {
  long long d = (quando - DIA_EPOCA) / 86400;
  if (d < 0) d = 0;
  if (d > 65535) d = 65535;
  return (int)d;
}
// "dia_semana*24 + hora" (DiarioEntrada.hora) -> faixa 0-7 do modelo:
// fds (dom/sab) * 4 + [manha, tarde, noite, madrugada].
static int faixaDeHora(int hora167) {
  int wd, h, p;
  if (hora167 < 0 || hora167 > 167) return -1;
  wd = hora167 / 24; h = hora167 % 24;
  p = h < 6 ? 3 : h < 12 ? 0 : h < 18 ? 1 : 2;
  return ((wd == 0 || wd == 6) ? 4 : 0) + p;
}
static int faixaAgora(long long quando) {
  time_t t = (time_t)quando; struct tm tmv;
  localtime_r(&t, &tmv);
  return faixaDeHora(tmv.tm_wday * 24 + tmv.tm_hour);
}

// ----------------------------------------------------------------- caminho --
static int caminhoNaPasta(const char *dir, const char *nome, char *dst, size_t cap) {
  int n = snprintf(dst, cap, "%s/%s", dir, nome);
  return n > 0 && (size_t)n < cap;
}
static int caminho(const char *nome, char *dst, size_t cap) {
  return caminhoNaPasta(S.dir, nome, dst, cap);
}
static void nomeNotas(char *dst, size_t cap) {
  // A marca e da CONTA (uma leitura so por conta, secao 1.3): duas contas na
  // mesma TV dividem dados_dir, entao o nome carrega o hash do usuario —
  // o mesmo FNV do plugins-%08llx de ajustes_device.inc.
  unsigned long long h = 1469598103934665603ULL;
  const char *p;
  for (p = sessao_usuario(); *p; p++) { h ^= (unsigned char)*p; h *= 1099511628211ULL; }
  snprintf(dst, cap, "farol-notas-%08llx.txt", h & 0xffffffffULL);
}
static void nomeEstado(int perfil, char *dst, size_t cap) {
  snprintf(dst, cap, "farol-sinal-p%d.txt", perfil);
}
static void nomeMedida(int perfil, char *dst, size_t cap) {
  snprintf(dst, cap, "farol-medida-p%d.txt", perfil);
}
static void nomeImportacao(int perfil, char *dst, size_t cap) {
  snprintf(dst, cap, "sense-importacao-p%d.txt", perfil);
}
static void nomeGosto(int perfil, char *dst, size_t cap) {
  farolgosto_nome((uint16_t)perfil, dst, cap);
}

// ------------------------------------------------------------------ modelo --
// Toda E/S de arquivo segue a mesma regra (correcao FAROL38D): o CONTEUDO
// sai do estado com a trava tomada (texto/serializacao = copia) e vai ao
// disco SEM ela — o fio da UI nunca espera flash, nem no fio de tras nem
// na troca de perfil; e a leitura chega em buffer, o parse e que entra na
// trava. tmp por chamada (seq): escritores concorrentes nao se atropelam.
static char *textoModelo(size_t *np) {        // com a trava tomada; malloc
  if (S.estadoFalhou) return NULL;
  char *b = malloc(FAROL_GOSTO_TXT_MAX + 1);
  size_t n;
  if (!b) return NULL;
  n = farolgosto_escrever(&S.g, b, FAROL_GOSTO_TXT_MAX);
  if (!n) { free(b); return NULL; }           // nao coube: nao grava por cima
  *np = n;
  return b;
}
static unsigned char *textoFichas(size_t *np) {  // com a trava tomada; malloc
  unsigned char *b = malloc(FAROL_FICHA_BIN_MAX);
  size_t n;
  if (!b) return NULL;
  n = farolficha_escrever(&S.fc, b, FAROL_FICHA_BIN_MAX);
  if (!n) { free(b); return NULL; }
  *np = n;
  return b;
}
// Arquivo inteiro para memoria — chamado FORA da trava.
static unsigned char *lerArqEx(const char *cam, size_t *np, int *erroOut) {
  const long teto = 24 * 1024 * 1024;
  struct stat st;
  FILE *f;
  unsigned char *b;
  long n;
  if (erroOut) *erroOut = 1;
  if (stat(cam, &st) != 0) {
    if (erroOut && errno == ENOENT) *erroOut = 0;
    return NULL;
  }
  if (!S_ISREG(st.st_mode) || st.st_size <= 0 || st.st_size > teto) return NULL;
  f = fopen(cam, "rb");
  if (!f) {
    if (erroOut && errno == ENOENT) *erroOut = 0;
    return NULL;
  }
  if (fseek(f, 0, SEEK_END) || (n = ftell(f)) <= 0 || n > teto ||
      fseek(f, 0, SEEK_SET)) {
    fclose(f);
    return NULL;
  }
  b = malloc((size_t)n);
  int ok = b && fread(b, 1, (size_t)n, f) == (size_t)n && !ferror(f);
  if (fclose(f)) ok = 0;
  if (!ok) { free(b); return NULL; }
  *np = (size_t)n;
  if (erroOut) *erroOut = 0;
  return b;
}
static unsigned char *lerArq(const char *cam, size_t *np) {
  return lerArqEx(cam, np, NULL);
}
// buf -> disco atomico (.tmp + rename), sem a trava na E/S. O rename final
// entra na trava so para a fronteira de encerramento: depois do sair ou se
// o esquecer/zera andou (geracao `ger` mudou), so o escritor `final`
// instala — um flush atrasado nao pisa na saida nem ressuscita arquivo
// apagado. 1 = ok.
static _Atomic unsigned seqDisco;

static int gravaTemporario(const char *tmp, const void *buf, size_t n) {
  FILE *f = fopen(tmp, "wbx");
  if (!f) return 0;
  int ok = fwrite(buf, 1, n, f) == n;
  if (fclose(f)) ok = 0;
  if (!ok) remove(tmp);
  return ok;
}

static int gravaBuf(const char *cam, const void *buf, size_t n, int final,
                    int ger, const uint64_t *gravGer) {
  char tmp[1200];
  snprintf(tmp, sizeof tmp, "%s.tmp.%ld.%u", cam, (long)getpid(),
           atomic_fetch_add(&seqDisco, 1));
  if (!gravaTemporario(tmp, buf, n)) return 0;
  TRAVA();
  int ok = final || (!fioMorre && S.esqGer == ger && (!gravGer || S.gravGer == *gravGer));
  if (ok) ok = rename(tmp, cam) == 0;
  DTRAVA();
  if (!ok) remove(tmp);
  return ok;
}

// Ida e volta do modelo pela copia em memoria + o caminho de escrita real —
// funcoes que so a sonda da r1 chama direto (correcao FAROL38D: a producao
// grava por gravaBuf fora da trava; estas duas ficam para o teste do formato
// persistido).
__attribute__((unused)) static void gravaModelo(void) {   // com a trava tomada
  char cam[1100], tmp[1200], nome[64];
  size_t n; char *b; FILE *f;
  if (S.perfil < 1) return;
  b = textoModelo(&n);
  if (!b) return;
  nomeGosto(S.perfil, nome, sizeof nome);
  if (caminho(nome, cam, sizeof cam)) {
    snprintf(tmp, sizeof tmp, "%s.tmp", cam);
    if ((f = fopen(tmp, "w"))) {
      int ok = fwrite(b, 1, n, f) == n;
      if (fclose(f)) ok = 0;
      if (ok) rename(tmp, cam); else remove(tmp);
    }
  }
  free(b);
}
__attribute__((unused)) static void leModelo(void) {   // com a trava tomada
  char cam[1100], nome[64];
  size_t n = 0; unsigned char *b;
  farolgosto_iniciar(&S.g, (uint16_t)S.perfil);
  nomeGosto(S.perfil, nome, sizeof nome);
  if (!caminho(nome, cam, sizeof cam)) return;
  b = lerArq(cam, &n);
  if (b) { farolgosto_ler(&S.g, (char *)b, n); free(b); }
}


// ------------------------------------------------------------- conjuntos ----
static void marcaSujo(void) { S.sujo = 1; S.mutGer++; }
static void marcaFichaSuja(void) { S.fichaSujo = 1; S.mutGer++; }
static void marcaUsoSujo(void) { S.usoSujo = 1; S.mutGer++; }

static int64_t aliasPara(int64_t c) {
  int i;
  for (i = 0; i < S.nAli; i++) if (S.ali[i].de == c) return S.ali[i].para;
  return c;
}
static void aliasPoe(int64_t de, int64_t para) {
  int i;
  if (!de || !para || de == para) return;
  for (i = 0; i < S.nAli; i++)
    if (S.ali[i].de == de) { S.ali[i].para = para; break; }
  if (i >= S.nAli) {
    if (S.nAli < FSIN_ALIAS_N) S.ali[S.nAli].de = de,
                               S.ali[S.nAli].para = para, S.nAli++;
    else { S.ali[S.nAli - 1].de = de; S.ali[S.nAli - 1].para = para; }
  }
  // A reserva ja contada migra para a chave real: sem isso a mesma obra
  // contava duas vezes em `titulos` (correcao FAROL38B). Se as duas chaves
  // ja estavam no anel a reserva sai — o real fica como a unica reserva.
  for (i = 0; i < S.nObra; i++)
    if (S.obra[i] == de) {
      int j, dup = 0;
      for (j = 0; j < S.nObra; j++)
        if (j != i && S.obra[j] == para) { dup = 1; break; }
      if (dup) { S.obra[i] = S.obra[S.nObra - 1]; S.nObra--; }
      else S.obra[i] = para;
      break;
    }
  marcaSujo();
}
static int obraVista(int64_t chave) {
  int i;
  for (i = 0; i < S.nObra; i++) if (S.obra[i] == chave) return 1;
  return 0;
}
static void obraMarca(int64_t chave) {
  int i;
  if (obraVista(chave)) return;
  if (S.nObra < FSIN_OBRA_N) i = S.nObra++;
  else { i = S.obraProx; S.obraProx = (S.obraProx + 1) % FSIN_OBRA_N; }
  S.obra[i] = chave; marcaSujo();
}
static int achaEh(uint64_t eh) {  // vaga de cred pela entrega exata; -1 sem
  int i;
  for (i = 0; i < S.nCred; i++) if (S.cred[i].eh == eh) return i;
  return -1;
}
// A vez no dominio visto/gesto com o `quando` mais perto (a fusao do diario
// pode mexer alguns segundos; o limite e a mesma janela de 6 h).
static int achaVez(uint64_t hb, long long perto) {
  int i, ach = -1;
  long long melhor = DIARIO_JANELA_S + 1;
  for (i = 0; i < S.nCred; i++) {
    long long d;
    if (S.cred[i].hb != hb || S.cred[i].kind > K_GESTO) continue;
    d = S.cred[i].quando > perto ? S.cred[i].quando - perto
                               : perto - S.cred[i].quando;
    if (d < melhor) { melhor = d; ach = i; }
  }
  return ach;
}
static int achaHb(uint64_t hb) {  // qualquer dominio: "ja recebeu este sinal?"
  int i;
  for (i = 0; i < S.nCred; i++) if (S.cred[i].hb == hb) return i;
  return -1;
}
// Algum registro (de qualquer dominio) ja conta este titulo? A nota antiga
// do Trakt so aquece quem o modelo ainda nao conhece (issue 43).
static int achaIdh(uint64_t idh) {
  int i;
  for (i = 0; i < S.nCred; i++) if (S.cred[i].idh == idh) return i;
  return -1;
}
static int pendTemIdh(uint64_t idh) {   // pendencia viva para o titulo?
  int i;
  for (i = 0; i < S.nPend; i++)
    if (S.pend[i].c.idh == idh && !S.pend[i].devolve) return i;
  return -1;
}
// Quanto deste delta de vez/gesto ainda pode entrar: a nota antiga do
// Trakt e a vez do diario sao o MESMO "gostou" do titulo — a tabela 2.2
// da "terminou e gostou = +2,0", nao a soma dos dois sinais (ressalva R2
// da r1: nota 8 + "terminou" somava +3,0 e o resultado mudava com a ordem
// de chegada). Fica o excedente sobre a nota positiva; sinal negativo nao
// e coberto (a reprova passa inteira). O `delta` gravado no Cred e sempre
// a parcela que entrou no modelo; as diferencas de ajuste/apagada se medem
// sobre o valor LIVRE dele — com a nota chegando depois, o excedente da
// vez encolhe junto.
static int deltaLivre(uint64_t idh, int delta) {
  int j;
  if (delta <= 0) return delta;
  for (j = 0; j < S.nCred; j++)
    if (S.cred[j].idh == idh && S.cred[j].kind == K_NOTA &&
        S.cred[j].delta > 0) {
      delta -= S.cred[j].delta;
      return delta > 0 ? delta : 0;
    }
  return delta;
}
static int credLocal(const Cred *c) {
  return c->kind != K_NOTA && c->orig == 0;
}

static void credLimpa(void) {
  free(S.cred);
  S.cred = NULL;
  S.nCred = S.capCred = S.nCredLoc = 0;
  S.mutGer++;
}

static int credReservaMais(int extra) {
  if (extra > FSIN_CRED_MAX - S.nCred) return 0;
  int precisa = S.nCred + extra;
  if (precisa <= S.capCred) return 1;
  int cap = S.capCred ? S.capCred : FSIN_CRED_N;
  while (cap < precisa) cap *= 2;
  if (cap > FSIN_CRED_MAX) cap = FSIN_CRED_MAX;
  Cred *c = realloc(S.cred, (size_t)cap * sizeof *c);
  if (!c) return 0;
  S.cred = c;
  S.capCred = cap;
  return 1;
}

static int credReserva(void) {
  return credReservaMais(1);
}

static int credReservaImportado(void) {
  return S.nCred - S.nCredLoc < FSIN_CRED_IMPORT_MAX && credReserva();
}

static int credLocalMaisAntigo(void) {
  int velho = -1;
  for (int i = 0; i < S.nCred; i++)
    if (credLocal(&S.cred[i]) && (velho < 0 || S.cred[i].quando < S.cred[velho].quando))
      velho = i;
  return velho;
}

static int credPoe(const Cred *c) {
  if (credLocal(c)) {
    if (S.nCredLoc >= FSIN_CRED_N) {
      int velho = credLocalMaisAntigo();
      if (velho < 0) return 0;
      S.cred[velho] = *c;
      S.mutGer++;
      return 1;
    }
    if (!credReserva()) return 0;
    S.nCredLoc++;
  } else if (!credReservaImportado()) return 0;
  S.cred[S.nCred++] = *c;
  S.mutGer++;
  return 1;
}
static void credTira(int i) {
  if (i < 0 || i >= S.nCred) return;
  S.nCredLoc -= credLocal(&S.cred[i]);
  S.cred[i] = S.cred[--S.nCred];
  S.mutGer++;
}
// A vez (K_VEZ/K_GESTO) desta hb ja creditou? Sem janela — para conferir
// "episodio visto" dentro da trava, sem perguntar ao diario.
static int vezCredida(uint64_t hb) {
  int i;
  for (i = 0; i < S.nCred; i++)
    if (S.cred[i].hb == hb && S.cred[i].kind <= K_GESTO) return 1;
  return 0;
}
static void pendTira(int i) {
  if (i >= 0 && i < S.nPend) {
    S.pend[i] = S.pend[--S.nPend];
    S.mutGer++;
  }
}

// ------------------------------------------------------------------ ficha --
// A chave que um sinal pede: com TMDB a do detalhe; sem ele a reserva do
// proprio id — a MESMA conta de reservaDeId+farolficha_chave, entao um
// CatItem sem TMDB gera a mesma chave negativa da ficha que ele monta
// (ressalva do lote: catalogo e detalhe nao podem cobrar duas vezes).
static int64_t chaveObra(const char *id, int serie, long tmdb) {
  int64_t ff = serie ? FF_SERIE : FF_FILME;
  if (tmdb <= 0 && id && !strncmp(id, "tmdb:", 5)) tmdb = strtol(id + 5, NULL, 10);
  if (tmdb > 0) return (ff << 32) | (int64_t)(uint32_t)tmdb;
  if (!id || !id[0]) return 0;
  return -((ff << 32) | (int64_t)(0x40000000u | (mapa_hash_titulo(id) & 0x3fffffffu)));
}
// Uma leitura bem-sucedida tambem pode promover a ficha na LRU.
static int obtemFicha(int64_t chave, FarolFicha *f) {
  int mudou = !S.fc.sujo || (S.fc.n > 0 && farolficha_chave(&S.fc.f[0]) != chave);
  int ok = farolficha_obter(&S.fc, chave, f);
  if (ok && mudou) S.mutGer++;
  return ok;
}

// Tenta a ficha pela chave (ja traduzida por alias), depois pelo catalogo.
// Devolve a CHAVE REAL (a positiva do TMDB ou a reserva da ficha montada), ou
// 0 quando nao ha ficha ainda. Com a trava tomada.
static int64_t pegaFicha(int64_t chave, const char *id, int serie,
                         FarolFicha *f) {
  int idx;
  const CatItem *ci;
  int64_t real;
  (void)serie;   // a ficha do CatItem ja sabe o tipo dela
  if (obtemFicha(chave, f))
    return farolficha_chave(f);
  if (id && id[0] && (idx = cat_indice_por_imdb(id)) >= 0 &&
      (ci = cat_item(idx)) != NULL && farolficha_ler_item(ci, f)) {
    real = farolficha_chave(f);
    // Cache ja tem ficha nesta chave (a detalhada do TMDB): NAO sobrescreve
    // com a reconstrucao pobre do catalogo (correcao FAROL38B).
    if (obtemFicha(real, f)) {
      if (real != chave) aliasPoe(chave, real);
      return real;
    }
    farolficha_guardar(&S.fc, f);
    marcaFichaSuja();
    if (real != chave) aliasPoe(chave, real);
    return real;
  }
  return 0;
}

static void pedeFicha(int64_t chave, const char *id, int serie, long tmdb);
static void fichaOk(int64_t chavePed, const FarolFicha *f, int ger, int perfil);
static void fichaFalhou(int64_t chavePed, int ger, int perfil);

// Credito esperando ficha; com `devolve` e a devolucao tardia (estorno que
// faltou ficha) — dominio separado: uma intencao e uma divida do mesmo eh
// nao se confundem.
static void pendPoe(const Cred *c, const char *id, int serie, long tmdb,
                    int devolve) {
  int i;
  for (i = 0; i < S.nPend; i++)      // a mesma entrega nao entra duas vezes
    if (S.pend[i].c.eh == c->eh && S.pend[i].c.kind == c->kind &&
        S.pend[i].devolve == !!devolve) {
      S.pend[i].c.delta = c->delta; marcaSujo(); return;
    }
  if (S.nPend >= FSIN_PEND_N) {  // teto 32: sai a mais velha (secao 2.1)
    int j; i = 0;
    for (j = 1; j < S.nPend; j++)
      if (S.pend[j].c.quando < S.pend[i].c.quando) i = j;
    pendTira(i);
  }
  i = S.nPend++;
  memset(&S.pend[i], 0, sizeof S.pend[i]);
  S.pend[i].c = *c;
  snprintf(S.pend[i].id, sizeof S.pend[i].id, "%s", id ? id : "");
  S.pend[i].tmdb = tmdb; S.pend[i].serie = (uint8_t)!!serie;
  S.pend[i].devolve = (uint8_t)!!devolve;
  marcaSujo();
  pedeFicha(c->chave, id, serie, tmdb);
}

// Converte a ficha da 36 para a ficha do modelo (os mesmos campos que a
// integracao de aplicar sempre montou).
static void montaGf(const FarolFicha *f, FarolGostoFicha *g) {
  memset(g, 0, sizeof *g);
  g->tmdb = f->tmdb;
  g->tipo = f->tipo == FF_SERIE ? FG_TIPO_SERIE : FG_TIPO_FILME;
  g->ano = (int16_t)f->ano;
  g->idioma = f->idioma;
  g->minutos = (int16_t)f->minutos;
  memcpy(g->genero, f->genero, sizeof g->genero);
  memcpy(g->pessoa, f->pessoa, sizeof g->pessoa);
  memcpy(g->tema, f->tema, sizeof g->tema);
}

// Converte e aplica; `obraNova` sai do anel de chaves (contrato do plano 3.4:
// quarenta episodios da mesma serie valem um titulo).
static void aplicar(const FarolFicha *f, int64_t real, int delta,
                    int dia, int faixa) {
  FarolGostoFicha g;
  int nova;
  montaGf(f, &g);
  nova = !obraVista(real);
  if (nova) obraMarca(real);
  farolgosto_aplicar(&S.g, &g, delta, (uint16_t)dia, faixa, nova);
  S.mutGer++;
}

// Devolve EXATAMENTE o que esta vez somou (correcao FAROL38B): por celula,
// depois[k] conta os creds vivos mais novos que ela na mesma celula — o
// estorno acha a saturacao com que ela entrou mesmo com creds ja despejados.
// So o cache fala: devolver nao remonta ficha do catalogo.
static void estornaCred(const FarolFicha *f, const Cred *c) {
  FarolGostoFicha g;
  int dims[FG_CEL_N], depois[FG_CEL_N], n, i;
  int32_t ids[FG_CEL_N];
  montaGf(f, &g);
  n = farolgosto_celulas(&g, dims, ids, FG_CEL_N);
  memset(depois, 0, sizeof depois);
  for (i = 0; i < S.nCred; i++) {
    const Cred *o = &S.cred[i];
    FarolFicha fo; FarolGostoFicha go;
    int dm[FG_CEL_N], m, a, b;
    int32_t ii[FG_CEL_N];
    int64_t ro;
    if (o->quando <= c->quando) continue;
    ro = aliasPara(o->chave);
    if (!ro || !obtemFicha(ro, &fo)) continue;
    montaGf(&fo, &go);
    m = farolgosto_celulas(&go, dm, ii, FG_CEL_N);
    for (a = 0; a < m; a++)
      for (b = 0; b < n; b++)
        if (dm[a] == dims[b] && ii[a] == ids[b]) { depois[b]++; break; }
  }
  farolgosto_estornar(&S.g, &g, c->delta, depois,
                      (uint16_t)diaDe(c->quando), c->faixa);
  S.mutGer++;
}

// Solta as pendencias cuja chave (traduzida) e a ficha que acabou de entrar.
static void drenaPends(int64_t real) {
  int i;
  FarolFicha f;
  for (i = S.nPend - 1; i >= 0; i--) {
    Pend p;
    if (aliasPara(S.pend[i].c.chave) != real) continue;
    // Coleta desligada: a ficha em voo nao credita nada — a intencao cai;
    // a DIVIDA de estorno espera a coleta voltar, porque ela e correcao,
    // nao coleta (correcao FAROL38B).
    if (!S.rec) {
      if (!S.pend[i].devolve) { pendTira(i); marcaSujo(); }
      continue;
    }
    if (!obtemFicha(real, &f)) continue;
    p = S.pend[i];
    p.c.chave = real;
    if (!p.devolve && !credPoe(&p.c)) continue;
    pendTira(i);
    if (p.devolve) {   // devolucao tardia: estorno, nunca credito novo
      estornaCred(&f, &p.c);
      marcaSujo();
      continue;          // a devolucao nao vira Cred: a vez ja saiu do anel
    }
    {
      int apl = (p.c.kind == K_NOTA) ? p.c.aplicado : p.c.delta;
      if (p.c.kind != K_NOTA || apl != 0)
        aplicar(&f, real, apl, diaDe(p.c.quando), p.c.faixa);
    }
  }
}
// Depois de um credito direto, a pendencia da MESMA entrega nao pode ficar:
// senao a ficha que chegar depois a aplicaria de novo.
static void pendCancelaEntrega(uint64_t eh, int kind) {
  int i;
  for (i = S.nPend - 1; i >= 0; i--)
    if (S.pend[i].c.eh == eh && S.pend[i].c.kind == kind)
      { pendTira(i); marcaSujo(); }
}

// O credito de uma vez: resolve a ficha (cache -> catalogo) ou pendencia +
// pedido para a fila lenta. Com a trava tomada.
static int credita(const char *id, int serie, long tmdb, const Cred *c) {
  int64_t real;
  FarolFicha f;
  Cred cc = *c;
  int apl;
  if (!cc.chave) return 1;               // id vazio: sem ficha nem fila
  if (cc.kind != K_NOTA) cc.aplicado = cc.delta;
  real = pegaFicha(aliasPara(cc.chave), id, serie, &f);
  if (!real) { pendPoe(&cc, id, serie, tmdb, 0); return 1; }
  if (real != cc.chave) aliasPoe(cc.chave, real);
  cc.chave = real;
  if (!credPoe(&cc)) return 0;
  apl = (cc.kind == K_NOTA) ? cc.aplicado : cc.delta;
  if (cc.kind != K_NOTA || apl != 0)
    aplicar(&f, real, apl, diaDe(cc.quando), cc.faixa);
  pendCancelaEntrega(cc.eh, cc.kind);
  drenaPends(real);
  marcaSujo();
  return 1;
}

// Devolve a contribuicao gravada de um Cred — o caminho unico de "desfazer":
// a chave guardada busca a ficha pela mesma estrada do credito e o estorno
// sai celula a celula, sem residuo e sem evidencia a mais (correcao
// FAROL38B). Sem ficha por perto a devolucao vira pendencia DEVOLVE (o dia
// e a faixa originais vao junto, para sair da mesma celula onde entrou) —
// e divida de estorno NAO e cancelada pelas varreduras de intencao.
static void desfaz(Cred *c, const char *id, int serie, long tmdb) {
  int64_t real;
  FarolFicha f;
  real = pegaFicha(aliasPara(c->chave), id, serie, &f);
  if (real) { estornaCred(&f, c); marcaSujo(); }
  else pendPoe(c, id, serie, tmdb, 1);
}

// ----------------------------------------------------------------- estado --
// Serializa o estado inteiro para um buffer — mesmo texto do antigo
// gravaEstado, so muda o destino (correcao FAROL38D: o flush sai da trava).
static char *textoEstado(size_t *np) {   // com a trava tomada; malloc
  if (S.estadoFalhou) return NULL;
  size_t cap = 128 + (size_t)S.nPend * 320 + (size_t)S.nCred * 240 +
               (size_t)S.nObra * 24 + (size_t)S.nAli * 48 +
               (size_t)S.nOri * 24;
  char *b = malloc(cap), *w = b, *fim;
  int i, nMeta = 0;
  if (!b) return NULL;
  fim = b + cap;
  w += snprintf(w, (size_t)(fim - w), "FS 3 %d %d %lld %d\n",
                S.perfil, S.rec, S.cur, S.curSeq);
  for (i = 0; i < S.nPend; i++) {
    const Pend *p = &S.pend[i];
    w += snprintf(w, (size_t)(fim - w),
                  "p %lld %llu %llu %llu %lld %d %d %u %u %u %u %ld %s\n",
                  (long long)p->c.chave, (unsigned long long)p->c.idh,
                  (unsigned long long)p->c.hb, (unsigned long long)p->c.eh,
                  p->c.quando, (int)p->c.delta, (int)p->c.faixa,
                  (unsigned)p->c.kind, (unsigned)p->tent, (unsigned)p->serie,
                  (unsigned)p->devolve, p->tmdb, p->id);
  }
  for (i = 0; i < S.nCred; i++) {
    const Cred *c = &S.cred[i];
    w += snprintf(w, (size_t)(fim - w), "c %llu %llu %llu %lld %lld %d %d %u\n",
                  (unsigned long long)c->idh, (unsigned long long)c->hb,
                  (unsigned long long)c->eh, c->quando, (long long)c->chave,
                  (int)c->delta, (int)c->faixa, (unsigned)c->kind);
  }
  for (i = 0; i < S.nPend; i++) {
    const Cred *c = &S.pend[i].c;
    if (c->kind == K_NOTA || c->orig || c->nota || c->semData || c->aplicado != c->delta) {
      nMeta++;
      w += snprintf(w, (size_t)(fim - w), "m 1 %llu %d %u %d%s\n",
                    (unsigned long long)c->eh, (int)c->aplicado,
                    (unsigned)c->orig, (int)c->nota, c->semData ? " 1" : "");
    }
  }
  for (i = 0; i < S.nCred; i++) {
    const Cred *c = &S.cred[i];
    if (c->kind == K_NOTA || c->orig || c->nota || c->semData || c->aplicado != c->delta) {
      nMeta++;
      w += snprintf(w, (size_t)(fim - w), "m 0 %llu %d %u %d%s\n",
                    (unsigned long long)c->eh, (int)c->aplicado,
                    (unsigned)c->orig, (int)c->nota, c->semData ? " 1" : "");
    }
  }
  for (i = 0; i < S.nObra; i++)
    w += snprintf(w, (size_t)(fim - w), "o %lld\n", (long long)S.obra[i]);
  for (i = 0; i < S.nAli; i++)
    w += snprintf(w, (size_t)(fim - w), "a %lld %lld\n",
                  (long long)S.ali[i].de, (long long)S.ali[i].para);
  for (i = 0; i < S.nOri; i++)
    w += snprintf(w, (size_t)(fim - w), "i %u %u %u\n",
                  (unsigned)S.ori[i].h, (unsigned)S.ori[i].o,
                  (unsigned)S.ori[i].dia);
  // "r <quando>": marca do resgate — entradas do diario ate esse instante
  // ja constavam do modelo quando ele foi restaurado; so o que e mais novo
  // volta a pesar (ressalva R1 da r1: o cursor sentinela deixava todo lote
  // novo do diario de fora para sempre).
  if (S.curRest > 0)
    w += snprintf(w, (size_t)(fim - w), "r %lld\n", S.curRest);
  w += snprintf(w, (size_t)(fim - w), "z %d %d %d %d %d %d\n",
                S.nPend, S.nCred, nMeta, S.nObra, S.nAli, S.nOri);
  *np = (size_t)(w - b);
  return b;
}
static void aplicaMeta(Cred *c, int apl, unsigned orig, int nota, int semData) {
  c->aplicado = apl;
  c->orig = (uint8_t)orig;
  c->nota = (int8_t)nota;
  c->semData = (uint8_t)semData;
}

typedef struct {
  unsigned long long eh;
  unsigned orig;
  int pend, aplicado, nota, semData;
} EstadoMeta;

static int lerMeta(const char *s, EstadoMeta *m) {
  int pos = -1;
  if (sscanf(s + 1, "%d %llu %d %u %d%n",
             &m->pend, &m->eh, &m->aplicado, &m->orig, &m->nota, &pos) != 5 ||
      pos < 0 || (m->pend != 0 && m->pend != 1)) return 0;
  const char *sd = s + 1 + pos;
  m->semData = 0;
  if (!*sd) return 1;
  if (sd[0] != ' ' || (sd[1] != '0' && sd[1] != '1') || sd[2]) return 0;
  m->semData = sd[1] - '0';
  return 1;
}

// Aplica o estado lido em buffer — o texto de gravaEstado, exigindo o
// terminador de cada linha: registro cortado no fim (sem '\n') rejeita o
// arquivo INTEIRO, igual a qualquer outro malformado (correcao FAROL38D —
// ressalva da r3: um id mordido pelo %31s ainda entrava).
static int aplicaEstado(char *b, size_t n) {    // com a trava tomada
  char *s = b, *fim = b + n, *nl;
  int i, mal = 0, versao = 1, fechado = 0;
  int nPendLidos = 0, nCredLidos = 0, nMeta = 0;
  int nObraLidos = 0, nAliLidos = 0, nOriLidos = 0;
  Ali aliLidos[FSIN_ALIAS_N];
  // A primeira linha TEM de ser o cabecalho "FS <ver> <perfil> <rec> <cur>
  // [<curSeq>]": versao desconhecida, perfil de outro ou arquivo
  // truncado/corrompido — recusa o arquivo INTEIRO (correcao FAROL38B). FS 1
  // nao guardava a posicao dentro do grupo de mesmo `quando`: o cursor
  // exclusivo dele vale como "o grupo de S.cur ja entrou inteiro".
  nl = memchr(s, '\n', (size_t)(fim - s));
  if (!nl || memchr(s, 0, (size_t)(nl - s))) return 0;
  *nl = 0;
  {
    int p = 0, r = 0, sq = 0; long long c = 0; char resto[8] = "";
    if (sscanf(s, "FS 3 %d %d %lld %d %7s", &p, &r, &c, &sq, resto) == 4 &&
        p == S.perfil && sq >= 0) {
      versao = 3;
      S.rec = !!r; S.cur = c; S.curSeq = sq;
    } else if (sscanf(s, "FS 2 %d %d %lld %d %7s", &p, &r, &c, &sq, resto) == 4 &&
               p == S.perfil && sq >= 0) {
      versao = 2;
      S.rec = !!r; S.cur = c; S.curSeq = sq;
    } else if (sscanf(s, "FS 1 %d %d %lld %7s", &p, &r, &c, resto) == 3 &&
               p == S.perfil) {
      S.rec = !!r; S.cur = c; S.curSeq = FSIN_SEQ_TODA;
    } else return 0;
    S.mutGer++;
  }
  char *registros = nl + 1;
  for (s = registros; s < fim; s = nl + 1) {
    nl = memchr(s, '\n', (size_t)(fim - s));
    if (!nl || memchr(s, 0, (size_t)(nl - s))) { mal = 1; break; }
    *nl = 0;
    if (s[0] == 'p' && S.nPend < FSIN_PEND_N) {
      Pend *p = &S.pend[S.nPend];
      int d, fx, k, te, sr, dv, pos = -1;
      long long ch, q;
      unsigned long long ih, hb, eh;
      memset(p, 0, sizeof *p);
      // Registro de pendencia e TUDO ou nada: 13 campos e kind valido, sem
      // sobra depois do id (o %n no fim pega o id mordido ou o campo a mais).
      if (sscanf(s + 1,
                 "%lld %llu %llu %llu %lld %d %d %d %d %d %d %ld %31s%n",
                 &ch, &ih, &hb, &eh, &q, &d, &fx, &k, &te, &sr, &dv, &p->tmdb,
                 p->id, &pos) == 13 && k >= 0 && k <= K_NOTA &&
          pos > 0 && !s[1 + pos]) {
        p->c.chave = ch; p->c.idh = ih; p->c.hb = hb; p->c.eh = eh;
        p->c.quando = q; p->c.delta = d; p->c.aplicado = d;
        p->c.faixa = (int16_t)fx;
        p->c.kind = (uint8_t)k; p->tent = (uint8_t)te; p->serie = (uint8_t)sr;
        p->devolve = (uint8_t)!!dv;
        S.nPend++;
        nPendLidos++;
      } else { mal = 1; break; }
    } else if (s[0] == 'c') {
      int d, fx, k, pos = -1; long long ch, q;
      unsigned long long ih, hb, eh;
      if (sscanf(s + 1, "%llu %llu %llu %lld %lld %d %d %d%n",
                 &ih, &hb, &eh, &q, &ch, &d, &fx, &k, &pos) == 8 &&
          k >= 0 && k <= K_NOTA && pos > 0 && !s[1 + pos] && credReserva()) {
        Cred *c = &S.cred[S.nCred];
        memset(c, 0, sizeof *c);
        c->idh = ih; c->hb = hb; c->eh = eh; c->quando = q; c->chave = ch;
        c->delta = d; c->aplicado = d; c->faixa = (int16_t)fx;
        c->kind = (uint8_t)k;
        S.nCred++;
        nCredLidos++;
      } else { mal = 1; break; }
    } else if (s[0] == 'm') {
      EstadoMeta m;
      if (!lerMeta(s, &m)) { mal = 1; break; }
      nMeta++;
    } else if (s[0] == 'o' && S.nObra < FSIN_OBRA_N) {
      long long ch; int pos = -1;
      if (sscanf(s + 1, "%lld%n", &ch, &pos) == 1 && pos > 0 && !s[1 + pos]) {
        S.obra[S.nObra++] = ch;
        nObraLidos++;
      } else { mal = 1; break; }
    } else if (s[0] == 'a') {
      long long de, para; int pos = -1;
      if (sscanf(s + 1, "%lld %lld%n", &de, &para, &pos) != 2 ||
          pos <= 0 || s[1 + pos] || nAliLidos >= FSIN_ALIAS_N ||
          !de || !para || de == para) { mal = 1; break; }
      for (i = 0; i < nAliLidos; i++)
        if (aliLidos[i].de == de) { mal = 1; break; }
      if (mal) break;
      aliLidos[nAliLidos++] = (Ali){de, para};
    } else if (s[0] == 'i' && S.nOri < FSIN_ORI_N) {
      unsigned h, o, d; int pos = -1;
      if (sscanf(s + 1, "%u %u %u%n", &h, &o, &d, &pos) == 3 &&
          pos > 0 && !s[1 + pos]) {
        S.ori[S.nOri].h = h; S.ori[S.nOri].o = (uint8_t)o;
        S.ori[S.nOri].dia = (uint8_t)d; S.nOri++;
        nOriLidos++;
      } else { mal = 1; break; }
    } else if (s[0] == 'r') {
      long long m; int pos = -1;
      if (sscanf(s + 1, "%lld%n", &m, &pos) == 1 && pos > 0 && !s[1 + pos] &&
          m > S.curRest)
        S.curRest = m;
      else { mal = 1; break; }
    } else if (versao >= 2 && s[0] == 'z') {
      char esperado[64];
      snprintf(esperado, sizeof esperado, "z %d %d %d %d %d %d",
               nPendLidos, nCredLidos, nMeta, nObraLidos, nAliLidos, nOriLidos);
      fechado = nl + 1 == fim && !strcmp(s, esperado);
      if (!fechado) { mal = 1; break; }
    } else if (versao >= 2) {
      mal = 1;
      break;
    }
  }
  // FS 2 legado acaba no ultimo registro. FS 3 sempre fecha com as contagens.
  if (versao == 3 && !fechado) mal = 1;

  // Todos os creditos ja existem, inclusive os precedidos pelo seu 'm'.
  if (!mal && nMeta) {
    int *head = NULL, *next = NULL;
    size_t mask = 0;
    if (S.nCred > 32) {
      size_t nb = 1;
      while (nb < 2 * (size_t)S.nCred) nb *= 2;
      head = malloc((nb + (size_t)S.nCred) * sizeof *head);
      if (head) {
        next = head + nb;
        mask = nb - 1;
        for (size_t j = 0; j < nb; j++) head[j] = -1;
        for (i = 0; i < S.nCred; i++) {
          size_t k = mix64(S.cred[i].eh) & mask;
          next[i] = head[k];
          head[k] = i;
        }
      }
    }
    for (s = registros; s < fim; s += strlen(s) + 1) {
      EstadoMeta m;
      if (s[0] != 'm' || !lerMeta(s, &m)) continue;
      if (m.pend) {
        for (i = 0; i < S.nPend; i++)
          if (S.pend[i].c.eh == m.eh)
            aplicaMeta(&S.pend[i].c, m.aplicado, m.orig, m.nota, m.semData);
      } else if (head) {
        for (i = head[mix64(m.eh) & mask]; i >= 0; i = next[i])
          if (S.cred[i].eh == m.eh)
            aplicaMeta(&S.cred[i], m.aplicado, m.orig, m.nota, m.semData);
      } else {
        for (i = 0; i < S.nCred; i++)
          if (S.cred[i].eh == m.eh)
            aplicaMeta(&S.cred[i], m.aplicado, m.orig, m.nota, m.semData);
      }
    }
    free(head);
  }
  // A origem dos creditos so fica conhecida depois dos registros 'm'.
  for (i = 0; !mal && i < S.nCred; i++) S.nCredLoc += credLocal(&S.cred[i]);
  if (mal || S.nCredLoc > FSIN_CRED_N || S.nCred - S.nCredLoc > FSIN_CRED_IMPORT_MAX) {
    // Estado parcial nao sobe: recomeca do zero como o cabecalho.
    credLimpa();
    S.nPend = S.nObra = S.obraProx = S.nAli = 0;
    S.nOri = S.oriProx = 0;
    S.rec = 1; S.cur = 0; S.curSeq = 0; S.curRest = 0;
    return 0;
  }
  // O rodape conta linhas; normalizar aliases pode reduzir o anel de obras.
  for (i = 0; i < nAliLidos; i++) aliasPoe(aliLidos[i].de, aliLidos[i].para);
  // Pendencia que veio do disco volta a fila de busca: o reinicio nao pode
  // deixar ficha pedida para tras (correcao FAROL38B).
  for (i = 0; i < S.nPend; i++)
    if (S.pend[i].tent < 2)
      pedeFicha(S.pend[i].c.chave, S.pend[i].id, S.pend[i].serie,
                S.pend[i].tmdb);
  return 1;
}

static int normalizarObraId(const char *src, char *dst, size_t cap) {
  size_t n = 0, tok = 0;
  int separadores = 0;
  if (!src || !dst || cap < 2) return 0;
  while (*src && (unsigned char)*src <= ' ') src++;
  while (tok < cap && (unsigned char)src[tok] > ' ') tok++;
  if (!tok || tok >= cap) return 0;
  int imdb = !strncasecmp(src, "tt", 2);
  // IMDb tem o episodio no primeiro ':'; os demais IDs guardam prefixo:id.
  while (n < tok && src[n] != '/') {
    if (src[n] == ':' && ++separadores == (imdb ? 1 : 2)) break;
    n++;
  }
  if (!n || src[0] == ':' || src[n - 1] == ':') return 0;
  memcpy(dst, src, n);
  dst[n] = 0;
  if (imdb) memcpy(dst, "tt", 2);
  else if (!strncasecmp(dst, "tmdb:", 5)) memcpy(dst, "tmdb:", 5);
  return 1;
}

static uint32_t baseImdbHash(const char *id) {
  char base[64];
  return normalizarObraId(id, base, sizeof base) ? mapa_hash_titulo(base) : 0;
}

static char *textoMedida(size_t *np) {   // com a trava tomada; malloc
  char *b = malloc(512);
  int n;
  if (!b) return NULL;
  n = snprintf(b, 512,
               "FM 1 %d\n"
               "v %u\na %u\nt %u\ne %u\nr %u\nl %u\ns %u\n"
               "xv %u\nxa %u\nxt %u\nna %u\nnt %u\nxq %u\n",
               S.perfil,
               S.uso.vistas, S.uso.abertas, S.uso.tocadas, S.uso.terminadas,
               S.uso.recusas, S.uso.cenasTv, S.uso.cenasServidor,
               S.uso.expVistas, S.uso.expAbertas, S.uso.expTocadas,
               S.uso.normAbertas, S.uso.normTocadas, S.uso.expSeq);
  if (n <= 0 || n >= 512) { free(b); return NULL; }
  *np = (size_t)n;
  return b;
}

static void aplicaMedida(char *b, size_t n) {   // com a trava tomada
  char *s = b, *fim = b + n, *nl;
  FarolUsoContadores u;
  int p = 0, mal = 0;
  char resto[8] = "";
  memset(&u, 0, sizeof u);
  nl = memchr(s, '\n', (size_t)(fim - s));
  if (!nl) return;
  *nl = 0;
  if (sscanf(s, "FM 1 %d %7s", &p, resto) != 1 || p != S.perfil) return;
  for (s = nl + 1; s < fim; s = nl + 1) {
    unsigned val = 0;
    nl = memchr(s, '\n', (size_t)(fim - s));
    if (!nl) { mal = 1; break; }
    *nl = 0;
    if (s[0] == 'x') {
      if (sscanf(s + 2, "%u %7s", &val, resto) != 1 || !s[1]) { mal = 1; break; }
      if (s[1] == 'v') u.expVistas = (uint32_t)val;
      else if (s[1] == 'a') u.expAbertas = (uint32_t)val;
      else if (s[1] == 't') u.expTocadas = (uint32_t)val;
      else if (s[1] == 'q') u.expSeq = (uint32_t)val;
    } else if (s[0] == 'n') {
      if (sscanf(s + 2, "%u %7s", &val, resto) != 1 || !s[1]) { mal = 1; break; }
      if (s[1] == 'a') u.normAbertas = (uint32_t)val;
      else if (s[1] == 't') u.normTocadas = (uint32_t)val;
    } else if (s[0] && s[1] == ' ') {
      if (sscanf(s + 2, "%u %7s", &val, resto) != 1) { mal = 1; break; }
      if (s[0] == 'v') u.vistas = (uint32_t)val;
      else if (s[0] == 'a') u.abertas = (uint32_t)val;
      else if (s[0] == 't') u.tocadas = (uint32_t)val;
      else if (s[0] == 'e') u.terminadas = (uint32_t)val;
      else if (s[0] == 'r') u.recusas = (uint32_t)val;
      else if (s[0] == 'l') u.cenasTv = (uint32_t)val;
      else if (s[0] == 's') u.cenasServidor = (uint32_t)val;
    } else { mal = 1; break; }
  }
  if (!mal) S.uso = u;
}

// Arma uma varredura do diario de volta ao comeco — cursor zerado e o
// conjunto de titulos contados esvaziado junto: a leva cobre os
// FSIN_AQUECE_TITULOS titulos mais novos (issue 43, PLANO-GOSTO 1.3), nao
// os 400 primeiros que passarem por acaso. A dupla (cur no fundo, curSeq
// TODA) e o marcador "o diario inteiro ja esta no modelo" — gravado no
// estado quando um modelo de backup sobe sem o anel de creds (issue 43):
// repassar dobraria cada peso restaurado, e entradas novas continuam
// chegando pela NOVA de sempre.
static void armaVarredura(void) {   // com a trava tomada
  if (S.cur == LLONG_MIN && S.curSeq == FSIN_SEQ_TODA) {
    // Modelo restaurado (sentinela): a marca curRest diz onde o diario que
    // ja era dele termina — o resgate em lotes cobre so o mais novo que
    // ela (ressalva R1 da r1: antes a sentinela segurava o passe para
    // sempre e o lote novo da conta nunca pesava). Sem marca ainda —
    // diario frio, nao medido — nao ha fronteira segura: espera.
    if (!S.curRest) return;
    S.varDe = S.curRest; S.varCur = 0; S.varSeq = 0; S.nVarId = 0;
    S.varrer = 1; S.varGer++; S.mutGer++;
    return;
  }
  S.cur = 0; S.curSeq = 0; S.varDe = 0; S.varCur = 0; S.varSeq = 0;
  S.varrer = 1; S.varGer++; S.nVarId = 0;
  S.mutGer++;
}

// Varredura vazia que so dispara a carga do diario neste fio (de impossivel
// casa nada): a leitura fria fica no fio de tras, nunca no passo.
static int cbNada(const DiarioEntrada *e, void *ctx) {
  (void)e; (void)ctx; return 0;
}
static void aqueceDiario(int perfil) {
  DiarioFiltro f;
  memset(&f, 0, sizeof f);
  f.de = LLONG_MAX;
  diario_percorrer(perfil, &f, cbNada, NULL);
}
// O `quando` da entrada mais nova do diario — a marca que separa "ja era do
// modelo restaurado" de "chegou depois" (ressalva R1 da r1).
static int cbMarca(const DiarioEntrada *e, void *ctx) {
  *(long long *)ctx = e->quando;
  return 0;
}
static long long marcaDiario(int perfil) {
  DiarioFiltro f;
  long long marca = 0;
  memset(&f, 0, sizeof f);
  f.decrescente = 1;
  diario_percorrer(perfil, &f, cbMarca, &marca);
  return marca;
}

// Troca o modelo carregado — a fronteira entre perfis: grava o que sai,
// zera tudo o que e do perfil e carrega o que entra. NENHUMA vaga de
// cred/pend cruza a fronteira (ressalva: delta nao vaza para outro perfil).
// Roda NO FIO DE TRAS (correcao FAROL38D): o conteudo que sai e serializado
// sob a trava e os arquivos que entram sao lidos fora dela; a E/S nunca
// segura a trava e a aplicacao so acontece se a troca ainda for a pedida —
// perfil mudou de novo, esquecer ou sair descartam o resultado.
static void fioTrocaPerfil(void) {
  char cam[1100], nome[64];
  char *gm = NULL, *ge = NULL, *gu = NULL, *bG = NULL, *bE = NULL, *bU = NULL;
  unsigned char *gf = NULL, *bF = NULL;
  size_t nGm = 0, nGe = 0, nGu = 0, nGf = 0, nBG = 0, nBE = 0, nBU = 0, nBF = 0;
  int pAnt, pNovo, ger, eGer, leF, soLer, errG = 0, errE = 0;
  uint64_t gGer;

  TRAVA();
  pAnt = S.perfil; pNovo = S.pendTroca;
  ger = S.varGer; eGer = S.esqGer; gGer = S.gravGer; leF = !S.fcLido;
  // Recarrega do backup (issue 43): troca para o MESMO perfil so para ler o
  // que a restauracao gravou — o modelo em RAM nao volta ao disco primeiro,
  // senao a versao velha em memoria pisava no arquivo recem-restaurado.
  soLer = S.recarrega && pNovo == pAnt;
  S.recarrega = 0;
  if (pAnt > 0 && !soLer) {
    gm = textoModelo(&nGm); ge = textoEstado(&nGe);
    if (S.usoSujo) gu = textoMedida(&nGu);
  }
  if (S.fc.sujo && !soLer) gf = textoFichas(&nGf);
  if (!soLer) { S.sujo = 0; S.fichaSujo = 0; S.usoSujo = 0; }
  DTRAVA();

  if (pAnt > 0) {
    if (gm) { nomeGosto(pAnt, nome, sizeof nome);
      if (caminho(nome, cam, sizeof cam)) gravaBuf(cam, gm, nGm, 0, eGer, &gGer); }
    if (ge) { nomeEstado(pAnt, nome, sizeof nome);
      if (caminho(nome, cam, sizeof cam)) gravaBuf(cam, ge, nGe, 0, eGer, &gGer); }
    if (gu) { nomeMedida(pAnt, nome, sizeof nome);
      if (caminho(nome, cam, sizeof cam)) gravaBuf(cam, gu, nGu, 0, eGer, NULL); }
  }
  if (gf && caminho("farol-fichas.bin", cam, sizeof cam))
    gravaBuf(cam, gf, nGf, 0, eGer, &gGer);
  free(gm); free(ge); free(gu); free(gf);

  if (!fioMorre && pNovo > 0) {
    nomeGosto(pNovo, nome, sizeof nome);
    if (caminho(nome, cam, sizeof cam)) bG = (char *)lerArqEx(cam, &nBG, &errG);
    else errG = 1;
    nomeEstado(pNovo, nome, sizeof nome);
    if (caminho(nome, cam, sizeof cam)) bE = (char *)lerArqEx(cam, &nBE, &errE);
    else errE = 1;
    if (!soLer) {
      nomeMedida(pNovo, nome, sizeof nome);
      if (caminho(nome, cam, sizeof cam)) bU = (char *)lerArq(cam, &nBU);
    }
    if (leF && caminho("farol-fichas.bin", cam, sizeof cam))
      bF = lerArq(cam, &nBF);
  } else if (!fioMorre && leF && caminho("farol-fichas.bin", cam, sizeof cam))
    bF = lerArq(cam, &nBF);

  TRAVA();
  // So aplica se a troca ainda e a pedida e a fronteira nao andou: perfil
  // mudou de novo, esquecer ou sair descartam tudo o que foi lido.
  if (!fioMorre && S.trocando && S.pendTroca == pNovo &&
      S.perfil == pAnt && S.varGer == ger && S.esqGer == eGer) {
    memset(&S.g, 0, sizeof S.g);
    credLimpa();
    S.nPend = S.nObra = S.obraProx = S.nAli = 0;
    S.nPed = S.nTempChk = S.nOri = S.oriProx = 0;
    if (!soLer) {
      memset(&S.uso, 0, sizeof S.uso);
      memset(&S.usoAlvo, 0, sizeof S.usoAlvo);
      S.usoSujo = 0;
    }
    S.cur = 0; S.curSeq = 0; S.curRest = 0; S.varDe = 0;
    S.varCur = 0; S.varSeq = 0;
    S.varrer = 1; S.varGer++; S.nVarId = 0;
    S.largadaVarrida = 0; S.diaFrio = 0;
    S.rec = 1; S.sujo = 0; S.estadoFalhou = 0; S.perfil = pNovo;
    if (pNovo > 0) {
      farolgosto_iniciar(&S.g, (uint16_t)pNovo);
      if (bG && farolgosto_ler(&S.g, bG, nBG) != 0) errG = 1;
      if (errG || errE || (bE && !aplicaEstado(bE, nBE))) {
        S.estadoFalhou = 1;
        S.esqGer++;   // invalida tambem buffers de gravacao ainda em voo
      }
      if (!soLer && bU) aplicaMedida(bU, nBU);
      // Modelo quente sem anel de creds (o backup so carrega o modelo —
      // secao 2.3): a dupla cursor-no-fundo + grupo-consumido persiste
      // como "o diario inteiro ja esta dentro dele" — repassar dobraria
      // cada peso restaurado (issue 43). Nao e mais bloqueio permanente:
      // quando a marca `curRest` do diario existir (gravada ou medida no
      // aquecimento), o resgate por lotes corre o que for mais novo que
      // ela — o lote de hoje volta a pesar (ressalva R1 da r1).
      if ((!bE || S.estadoFalhou) && S.g.titulos > 0) {
        S.cur = LLONG_MIN; S.curSeq = FSIN_SEQ_TODA;
      }
      // a carga fria do diario e unidade separada do fio de tras — a troca
      // nao toma a trava do diario e pode ser roubada por quem a pede
      // (correcao FAROL38D; a r3 viu a leitura fria no passo).
      S.diaFrio = 1;
    }
    if (bF) { farolficha_ler_mem(&S.fc, bF, nBF); S.fc.sujo = 0; }
    S.fcLido = 1;
    S.trocando = 0;
    S.mutGer++;
    tocarRecusaRev();
  }
  pthread_cond_broadcast(&condTroca);
  DTRAVA();
  free(bG); free(bE); free(bU); free(bF);
}

// ---------------------------------------------------------------- garante --
static void cbDiario(int perfil, int ev, const DiarioEntrada *e, void *ctx);
static void cbVisto(const char *imdb, const char *tipo, const VistoPar *pares,
                    int n, int visto);
static void cbSalvos(const CatItem *ci, int salvo);
static void cbTirou(const char *imdb);

// O registro dos ouvintes e UMA VEZ e FORA de qualquer trava: diario_ouvir
// toma o mutex do diario e diario_percorrer chama cbVar com ele tomado —
// registrar sob a nossa trava inverteria a ordem e trancaria os dois
// (correcao FAROL38B). Chamado por pthread_once no iniciar.
static void ligaOuvintes(void) {
  diario_ouvir(cbDiario, NULL);
  salvos_ao_definir(cbSalvos);
  visto_ao_marcar(cbVisto);
  prog_ao_retirar(cbTirou);
}
static pthread_once_t onceOuv = PTHREAD_ONCE_INIT;

// COM A TRAVA TOMADA: o chamador faz a conferencia e o uso do perfil no
// mesmo fecho — a corrida do TSan 66 era ler/decidir S.perfil fora do fecho
// (correcao FAROL38B).
static void *fioTrab(void *);   // definido com o fio de tras, adiante

// Acorda (ou cria) o fio de tras: so nasce com trabalho a fazer e leitura
// e criacao ficam no mesmo fecho (correcao FAROL38B). Com a trava tomada.
static void acordaTrab(void) {
  if (fioMorre) return;
  if (!fioTrabVivo) {
    if (!pthread_create(&fioTrabId, NULL, fioTrab, NULL)) fioTrabVivo = 1;
  } else pthread_cond_signal(&condTrab);
}

// O perfil pedido esta residindo? A troca de perfil saiu do fio da UI
// (correcao FAROL38D): quem chama com a trava so MARCA a troca e acorda o
// fio de tras; enquanto S.trocando valer, as funcoes devolvem o seguro —
// nem visto, nem pendencia, nem varredura do perfil velho vaza no novo.
static int garante_i(void) {
  int p;
  if (!S.dir[0]) snprintf(S.dir, sizeof S.dir, "%s", dados_dir());
  if (!S.ligado) {
    S.ligado = 1;
    farolficha_cache_iniciar(&S.fc);
    S.trocando = 1;
    S.momentoBom = 1;   // ate o primeiro passo avisar, trabalha normal
  }
  p = perfis_ativo();
  if (S.trocando ? S.pendTroca != p : S.perfil != p) {
    S.trocando = 1;
    S.pendTroca = p;
    S.mutGer++;
  }
  return !S.trocando && S.perfil > 0;
}

// travaPronta: como o antigo garante_i sincrono, so que a E/S que a troca
// de perfil pede NAO segura a trava — quem chama ROUBA a unidade de troca
// e a executa neste fio (fioTrocaPerfil nao toma a trava do diario, entao
// e seguro rouba-la ate de dentro dos ouvintes). Devolve COM A TRAVA
// TOMADA quando o perfil ativo ja esta residindo; 0 sem trava quando nao
// ha perfil ou o app ja saiu. O passo e o sair NAO usam: la a troca so e
// agendada, nunca executada no quadro (correcao FAROL38D).
static int travaPronta(void) {
  for (;;) {
    int troca;
    TRAVA();
    if (!fioMorre && garante_i()) return 1;
    troca = S.trocando;
    DTRAVA();
    if (!troca || fioMorre) return 0;
    fioTrocaPerfil();
  }
}

// "Terminou" so vale para quem viu ate o fim: registro do player com
// posicao (seg/dur) pede 90% — 10 s de 1 h nao e fim (correcao FAROL38B).
// Historico sem posicao (sync da conta, nota manual) continua valendo.
static int concluiu(const DiarioEntrada *e) {
  if (e->origem != DIARIO_ORIG_PLAYER || e->durSeg <= 0) return 1;
  return (long long)e->seg * 10 >= (long long)e->durSeg * 9;
}

// ----------------------------------------------------------- delta da vez --
// A tabela 2.2, linha a linha, para uma entrada do diario. Sono e parcial
// nao pesam (secao 1.3: "adormeceu nao e dislike"); "mais ou menos" (nota
// 4-6) pesa 0 — a ficha conta a obra, o sinal e neutro.
static int deltaDeEntrada(const DiarioEntrada *e) {
  int d;
  if (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL))
    return 0;
  if (e->nota10 >= 1 && e->nota10 <= 3) d = FG_D_REPROVOU;
  else if ((e->flags & DIARIO_F_CORACAO) || e->nota10 >= 7) d = FG_D_GOSTOU;
  else if (e->flags & DIARIO_F_REVER) d = FG_D_REVIU;
  else if (e->nota10 >= 4 && e->nota10 <= 6) d = 0;
  else d = concluiu(e) ? FG_D_TERMINOU : 0;
  // Serie pontua 0,1 por episodio; a temporada completa conta o valor cheio
  // uma vez — cobrado em confereTemporada.
  if (d > 0 && e->tipo == DIARIO_SERIE && (e->temporada > 0 || e->episodio > 0))
    d = (d * 26 + 128) / 256;
  if (e->flags & DIARIO_F_JUNTOS) d = (d + (d >= 0 ? 1 : -1)) / 2;
  return d;
}

// NOVA (e o passe da varredura): a vez ainda nao tem registro... ou tem o de
// um gesto/eco — a segunda entrega casa pela hb e so cobra a diferenca.
static void vezNova(const DiarioEntrada *e) {   // com a trava tomada
  Cred c;
  uint64_t hb = h3(e->id, e->temporada, e->episodio);
  uint64_t eh = hb ^ mix64((uint64_t)e->quando);
  uint64_t idh = h1(e->id);
  int i, delta = deltaDeEntrada(e), viaVez = 0;
  int faixa = e->hora >= 0 ? faixaDeHora(e->hora) : faixaAgora(e->quando);
  int serie = e->tipo == DIARIO_SERIE;
  i = achaEh(eh);
  if (i < 0) { i = achaVez(hb, e->quando); viaVez = i >= 0; }
  // O player com REVER entregou uma vez NOVA (a fusao nao colou porque a
  // segunda ida e de verdade): cai fora e credita cheio — mas so quando o
  // registro foi achado pela hb de vez; o achado pela eh exata e a MESMA
  // entrega, nunca vez nova (correcao FAROL38B). Nos demais casos e o eco
  // de um gesto ou a fusao re-entregue — so o que faltava, e so para cima.
  if (i >= 0 && !(viaVez && e->origem == DIARIO_ORIG_PLAYER &&
                  (e->flags & DIARIO_F_REVER) && S.cred[i].kind == K_VEZ)) {
    // A diferenca mede o LIVRE: o que a nota antiga do Trakt ja cobriu no
    // titulo nao soma de novo (ressalva R2 da r1).
    int diff = deltaLivre(idh, delta) - deltaLivre(idh, S.cred[i].delta);
    if (diff > 0) {
      int64_t real; FarolFicha f;
      if ((real = pegaFicha(aliasPara(S.cred[i].chave), e->id, serie, &f))) {
        aplicar(&f, real, diff, diaDe(e->quando), faixa);
      } else {   // sem ficha: a diferenca espera como a vez esperou
        Cred cc = S.cred[i]; cc.delta = diff; cc.eh = eh ^ 0xD1FF;
        pendPoe(&cc, e->id, serie, e->tmdb, 0);
      }
      S.cred[i].delta += diff;
      marcaSujo();
    }
    if (S.cred[i].kind == K_GESTO) {  // a entrada e a verdade do gesto
      S.cred[i].eh = eh; S.cred[i].quando = e->quando; S.cred[i].kind = K_VEZ;
      marcaSujo();
    }
    return;
  }
  memset(&c, 0, sizeof c);
  c.idh = idh; c.hb = hb; c.eh = eh; c.quando = e->quando;
  c.chave = chaveObra(e->id, serie, e->tmdb);
  c.delta = deltaLivre(idh, delta); c.faixa = (int16_t)faixa; c.kind = K_VEZ;
  // Sinal neutro credita mesmo assim (a obra conta — regra antiga); so o
  // delta positivo coberto pela nota do Trakt fica de fora — nada aplica
  // e nem pendencia fica (R2).
  if (c.delta || !delta) credita(e->id, serie, e->tmdb, &c);
  // Episodio de serie: talvez fechou a temporada.
  if (delta > 0 && serie && e->temporada > 0 && S.nTempChk < FSIN_TEMP_N) {
    int k;
    for (k = 0; k < S.nTempChk; k++)
      if (S.tempChk[k].t == e->temporada && !strcmp(S.tempChk[k].id, e->id))
        break;
    if (k == S.nTempChk) {
      snprintf(S.tempChk[k].id, sizeof S.tempChk[k].id, "%s", e->id);
      S.tempChk[k].t = e->temporada;
      // o fio de tras leva (perfil, geracao) junto: ao reentrar na trava
      // descarta se houve troca/esquecer/sair (correcao FAROL38D).
      S.tempChk[k].perfil = S.perfil; S.tempChk[k].ger = S.varGer;
      S.nTempChk++;
    }
  }
}

// A temporada que tinha o bonus K_TEMP ficou incompleta? O bonus volta —
// a contagem e pelas vezes creditadas (a trava do diario nao se toma aqui
// dentro). Com a trava tomada.
static void temporadaDesfeita(const char *id, int t, long tmdb) {
  int j = achaHb(hDom(id, K_TEMP, t));
  int idx, ne, k, tot = 0, vist = 0;
  if (t <= 0 || j < 0) return;
  if ((idx = cat_indice_por_imdb(id)) < 0) return;
  ne = cat_n_episodios(idx);
  for (k = 0; k < ne; k++) {
    const CatEp *ep = cat_episodio(idx, k);
    if (ep && ep->temporada == t) {
      tot++;
      if (vezCredida(h3(id, t, ep->episodio))) vist++;
    }
  }
  if (tot && vist < tot) {
    Cred cc = S.cred[j];
    credTira(j);
    desfaz(&cc, id, 1, tmdb);
  }
}

// A entrada apagada desfaz o que a vez somou — so pelo registro, nunca por
// palpite: entrada que nunca creditou nao tira nada.
static void vezApagada(const DiarioEntrada *e) {  // com a trava tomada
  uint64_t hb = h3(e->id, e->temporada, e->episodio);
  uint64_t eh = hb ^ mix64((uint64_t)e->quando);
  int i = achaEh(eh), serie = e->tipo == DIARIO_SERIE;
  if (i < 0) i = achaVez(hb, e->quando);
  if (i >= 0) {
    Cred c = S.cred[i];
    credTira(i);
    // Devolve so o que a vez somou de verdade: a parte que a nota antiga ja
    // cobria nunca entrou — estorna-la tiraria peso que nao e dela (R2).
    c.delta = deltaLivre(c.idh, c.delta);
    if (c.delta) desfaz(&c, e->id, serie, e->tmdb);
    // a temporada que esta entrada fechava nao fecha mais (correcao FAROL38B)
    temporadaDesfeita(e->id, e->temporada, e->tmdb);
  }
  // e se ainda era so pendencia, cancela antes da ficha chegar — mas NUNCA
  // a pendencia DEVOLVE de estorno: ela e divida, nao intencao (correcao
  // FAROL38B).
  for (i = S.nPend - 1; i >= 0; i--)
    if (S.pend[i].c.hb == hb && S.pend[i].c.kind <= K_GESTO &&
        !S.pend[i].devolve &&
        (S.pend[i].c.eh == eh ||
         (S.pend[i].c.quando > e->quando - DIARIO_JANELA_S &&
          S.pend[i].c.quando < e->quando + DIARIO_JANELA_S)))
      { pendTira(i); marcaSujo(); }
}

// ALTERADA (nota, flags, data ou fusao que enriqueceu): so a diferenca anda.
static void vezAlterada(const DiarioEntrada *e) {   // com a trava tomada
  uint64_t hb = h3(e->id, e->temporada, e->episodio);
  uint64_t eh = hb ^ mix64((uint64_t)e->quando);
  int i = achaEh(eh), serie = e->tipo == DIARIO_SERIE;
  int delta = deltaDeEntrada(e);
  if (i < 0) i = achaVez(hb, e->quando);
  if (i >= 0) {
    uint64_t idh = h1(e->id);
    int diff = deltaLivre(idh, delta) - deltaLivre(idh, S.cred[i].delta);
    if (diff) {
      int64_t real; FarolFicha f;
      int fx = e->hora >= 0 ? faixaDeHora(e->hora) : S.cred[i].faixa;
      if ((real = pegaFicha(aliasPara(S.cred[i].chave), e->id, serie, &f))) {
        aplicar(&f, real, diff, diaDe(e->quando), fx);
        marcaSujo();
      } else {
        Cred cc = S.cred[i]; cc.delta = diff;   // ajusta quando a ficha voltar
        pendPoe(&cc, e->id, serie, e->tmdb, 0);
      }
      S.cred[i].delta += diff;
    }
    S.cred[i].eh = eh; S.cred[i].quando = e->quando;
    marcaSujo();
    return;
  }
  for (i = S.nPend - 1; i >= 0; i--)
    if (S.pend[i].c.hb == hb && S.pend[i].c.kind == K_VEZ &&
        !S.pend[i].devolve)
      { S.pend[i].c.delta = deltaLivre(S.pend[i].c.idh, delta);
        S.pend[i].c.eh = eh;
        S.pend[i].c.quando = e->quando; marcaSujo(); return; }
  vezNova(e);   // registro desconhecido: e como se fosse nova
}

static void cbDiario(int perfil, int ev, const DiarioEntrada *e, void *ctx) {
  (void)ctx;
  if (!travaPronta()) return;
  if (ev == DIARIO_EV_RECARREGADO) armaVarredura();
  else if (e && perfil == S.perfil && S.rec) {
    if (ev == DIARIO_EV_NOVA) vezNova(e);
    else if (ev == DIARIO_EV_ALTERADA) vezAlterada(e);
    else if (ev == DIARIO_EV_APAGADA) vezApagada(e);
  }
  DTRAVA();
}

// -------------------------------------------------------- visto / desvisto --
// Marcar assistido vale +1,0 por vez — a entrada do diario que a conta (ou o
// player) devolve depois casa pela hb e so completa o que faltava.
static void cbVisto(const char *imdb, const char *tipo, const VistoPar *pares,
                    int n, int visto) {
  int serie, i, idx;
  long tmdb = 0;
  const CatItem *ci;
  if (!imdb || !imdb[0]) return;
  serie = tipo && !strcmp(tipo, "series");
  if ((idx = cat_indice_por_imdb(imdb)) >= 0 &&
      (ci = cat_item(idx)) != NULL) tmdb = ci->tmdb;
  if (visto) {
    long long agora = agoraS();
    int faixa = faixaAgora(agora);
    if (!travaPronta()) return;
    if (S.rec) {
      int total = n < 1 ? 1 : n;
      for (i = 0; i < total; i++) {
        int t = n < 1 ? 0 : pares[i].temporada;
        int e = n < 1 ? 0 : pares[i].episodio;
        uint64_t hb = h3(imdb, t, e);
        Cred c;
        if (achaVez(hb, agora) >= 0) continue;   // a vez ja conta
        memset(&c, 0, sizeof c);
        c.idh = h1(imdb); c.hb = hb; c.eh = hb ^ mix64((uint64_t)agora);
        c.quando = agora; c.chave = chaveObra(imdb, serie, tmdb);
        // episodio de serie preve a entrada de 0,1 — nao a vez inteira
        // (tabela 2.2; correcao FAROL38B).
        c.delta = serie && (t > 0 || e > 0)
                  ? (FG_D_TERMINOU * 26 + 128) / 256 : FG_D_TERMINOU;
        c.delta = deltaLivre(c.idh, c.delta);   // coberto pela nota? (R2)
        c.faixa = (int16_t)faixa; c.kind = K_GESTO;
        if (c.delta) credita(imdb, serie, tmdb, &c);
      }
    }
    DTRAVA();
    return;
  }
  // DESMARCOU: devolve os creditos de vez/gesto do alvo (e, no titulo
  // inteiro, o bonus de temporada e o "largada"). O DIARIO NAO E TOCADO:
  // desmarcar visto desfaz so o sinal do Farol — a entrada continua la
  // (correcao FAROL38B: o gesto apagava o historico do usuario).
  if (!travaPronta()) return;
  if (S.rec) {
    uint64_t idh = h1(imdb);
    for (i = S.nCred - 1; i >= 0; i--) {
      int alvo = 0, k;
      if (S.cred[i].idh != idh) continue;
      if (S.cred[i].kind > K_GESTO &&
          !(n < 1 && (S.cred[i].kind == K_TEMP || S.cred[i].kind == K_LARGADA)))
        continue;
      if (n < 1) alvo = 1;
      else for (k = 0; k < n; k++)
        if (S.cred[i].hb == h3(imdb, pares[k].temporada, pares[k].episodio))
          alvo = 1;
      if (alvo) {
        Cred cc = S.cred[i];
        credTira(i);
        // So devolve o que entrou de verdade: vez/gesto coberto pela nota
        // antiga nao estorna a parcela dela (R2). TEMP/LARGADA sao de outro
        // dominio — deltaLivre nao as toca.
        if (cc.kind <= K_GESTO) cc.delta = deltaLivre(cc.idh, cc.delta);
        if (cc.delta) desfaz(&cc, imdb, serie, tmdb);
      }
    }
    for (i = S.nPend - 1; i >= 0; i--) {
      int alvo = 0, k;
      if (S.pend[i].devolve || S.pend[i].c.idh != idh) continue;
      if (S.pend[i].c.kind > K_GESTO &&
          !(n < 1 && (S.pend[i].c.kind == K_TEMP ||
                      S.pend[i].c.kind == K_LARGADA)))
        continue;
      if (n < 1) alvo = 1;
      else for (k = 0; k < n; k++)
        if (S.pend[i].c.hb == h3(imdb, pares[k].temporada, pares[k].episodio))
          alvo = 1;
      if (alvo) { pendTira(i); marcaSujo(); }
    }
    // episodio desmarcado pode ter deixado a temporada incompleta
    if (serie && n >= 1)
      for (i = 0; i < n; i++) temporadaDesfeita(imdb, pares[i].temporada, tmdb);
  }
  DTRAVA();
}

// Salvos ("+"): +0,6; tirar devolve. Nivel de titulo, dominio proprio.
static void cbSalvos(const CatItem *ci, int salvo) {
  uint64_t hb;
  int i;
  if (!ci || !ci->imdb[0]) return;
  hb = hDom(ci->imdb, K_SALVO, 0);
  if (!travaPronta()) return;
  if (S.rec) {
    if (salvo) {
      if (achaHb(hb) < 0) {
        Cred c; long long agora = agoraS();
        memset(&c, 0, sizeof c);
        c.idh = h1(ci->imdb); c.hb = hb; c.eh = hb ^ mix64((uint64_t)agora);
        c.quando = agora;
        c.chave = chaveObra(ci->imdb, !strcmp(ci->tipo, "series"), ci->tmdb);
        c.delta = FG_D_SALVOU; c.faixa = (int16_t)faixaAgora(agora);
        c.kind = K_SALVO;
        credita(ci->imdb, !strcmp(ci->tipo, "series"), ci->tmdb, &c);
      }
    } else {
      if ((i = achaHb(hb)) >= 0) {
        Cred c = S.cred[i];
        credTira(i);
        desfaz(&c, ci->imdb, !strcmp(ci->tipo, "series"), ci->tmdb);
      }
      // Retirou antes da ficha chegar: a intencao pendente morre junto —
      // a ficha tardia nao pode creditar um salvo que ja nao existe
      // (correcao FAROL38B). Pendencia DEVOLVE (estorno) fica: e divida.
      for (i = S.nPend - 1; i >= 0; i--)
        if (S.pend[i].c.hb == hb && S.pend[i].c.kind == K_SALVO &&
            !S.pend[i].devolve) { pendTira(i); marcaSujo(); }
    }
  }
  DTRAVA();
}

// "Tirou do Continuar" (prog_marcar_removido / prog_ocultar_continuar): -0,6,
// uma vez por titulo — a recusa leve da secao 1.3.
static void cbTirou(const char *imdb) {
  char id[DIARIO_ID_MAX];
  uint64_t hb;
  int idx, serie = 0;
  long tmdb = 0;
  const CatItem *ci;
  if (!imdb || !imdb[0]) return;
  // o id composto so se divide nos ":T:E" finais — "tmdb:321" inteiro e o
  // proprio id (correcao FAROL38B: cortar no primeiro ':' juntava tmdb:321
  // e tmdb:654 na mesma obra).
  diario_separar_id(imdb, id, sizeof id, NULL, NULL);
  if ((idx = cat_indice_por_imdb(id)) >= 0 && (ci = cat_item(idx)) != NULL) {
    serie = !strcmp(ci->tipo, "series"); tmdb = ci->tmdb;
  }
  hb = hDom(id, K_TIROU, 0);
  if (!travaPronta()) return;
  if (S.rec && achaHb(hb) < 0) {
    Cred c; long long agora = agoraS();
    memset(&c, 0, sizeof c);
    c.idh = h1(id); c.hb = hb; c.eh = hb ^ mix64((uint64_t)agora);
    c.quando = agora; c.chave = chaveObra(id, serie, tmdb);
    c.delta = FG_D_TIROU; c.faixa = (int16_t)faixaAgora(agora);
    c.kind = K_TIROU;
    credita(id, serie, tmdb, &c);
  }
  DTRAVA();
}

// Um sinal avulso de CatItem (interesse, mais assim, recusa): dedup pela hb
// do dominio e credito direto. Com a trava tomada. 1 = sinal novo.
static int avulso(const CatItem *ci, int kind, int nDom, int delta) {
  Cred c;
  uint64_t hb = hDom(ci->imdb, kind, nDom);
  long long agora = agoraS();
  if (achaHb(hb) >= 0) return 0;
  memset(&c, 0, sizeof c);
  c.idh = h1(ci->imdb); c.hb = hb; c.eh = hb ^ mix64((uint64_t)agora);
  c.quando = agora;
  c.chave = chaveObra(ci->imdb, !strcmp(ci->tipo, "series"), ci->tmdb);
  c.delta = delta; c.faixa = (int16_t)faixaAgora(agora); c.kind = (uint8_t)kind;
  credita(ci->imdb, !strcmp(ci->tipo, "series"), ci->tmdb, &c);
  return 1;
}
static int desfazAvulso(const CatItem *ci, int kind, int nDom) {
  int i = achaHb(hDom(ci->imdb, kind, nDom));
  if (i >= 0) {
    Cred c = S.cred[i];
    credTira(i);
    desfaz(&c, ci->imdb, !strcmp(ci->tipo, "series"), ci->tmdb);
    return 1;
  }
  return 0;
}

// ------------------------------------------------------------------ saida --
void farolsinal_saida(const char *id, char tipo, int temporada, int episodio,
                      long tmdb, double posSeg, double durSeg, int concluiu) {
  DiarioEntrada sus;
  int falha, serie;
  Cred c;
  long long agora;
  (void)temporada; (void)episodio;   // o abandono e da obra inteira
  if (!id || !id[0]) return;
  {
    int atingiuTerm = (durSeg > 0.0)
      ? ((long long)posSeg * 10 >= (long long)durSeg * 9)
      : (concluiu != 0);
    if (!infantilAtivo()) {
      uint32_t h = baseImdbHash(id);
      if (h && travaPronta()) {
        if (S.rec && S.usoAlvo.h == h && S.usoAlvo.st == 2) {
          if (atingiuTerm) {
            S.uso.terminadas = satInc(S.uso.terminadas);
            marcaUsoSujo();
          }
          memset(&S.usoAlvo, 0, sizeof S.usoAlvo);
        }
        DTRAVA();
      }
    }
  }
  if (concluiu || posSeg < FSIN_ABAND_MIN_S ||
      durSeg <= 0 || posSeg * 100.0 >= durSeg * FSIN_ABAND_PCT) return;
  // Sono confirmado ou suspeito recente neste titulo: a saida era descanso,
  // nao desgosto (secao 1.3: "adormeceu nao e dislike"). A suspeita precisa
  // estar na janela DOS DOIS LADOS — nem velha demais nem no futuro
  // (correcao FAROL38B: relogio torto dispensava abandono real).
  if (dormiu_suspeita(id, &sus) && sus.quando > agoraS() - FSIN_SONO_JANELA &&
      sus.quando <= agoraS() + 300)
    return;
  // Falha de fonte/video nos ultimos 5 min: o player morreu, nao o gosto.
  falha = farolanel_contar(FE_ERRO_FONTE, FSIN_JANELA_FALHA, agoraMs()) ||
          farolanel_contar(FE_ERRO_NATIVO, FSIN_JANELA_FALHA, agoraMs()) ||
          farolanel_contar(FE_PIPELINE_MORREU, FSIN_JANELA_FALHA, agoraMs()) ||
          farolanel_contar(FE_PARADO, FSIN_JANELA_FALHA, agoraMs());
  if (falha) return;
  serie = tipo == DIARIO_SERIE;
  agora = agoraS();
  if (!travaPronta()) return;
  if (S.rec) {
    memset(&c, 0, sizeof c);
    c.idh = h1(id);
    c.hb = hDom(id, K_SAIDA, 0) ^ mix64((uint64_t)agora);
    c.eh = c.hb; c.quando = agora;
    c.chave = chaveObra(id, serie, tmdb);
    c.delta = FG_D_ABANDONOU; c.faixa = (int16_t)faixaAgora(agora);
    c.kind = K_SAIDA;
    credita(id, serie, tmdb, &c);
  }
  DTRAVA();
}

// --------------------------------------------------------- sinais avulsos --
void farolsinal_interesse(const CatItem *ci) {
  if (!ci || !ci->imdb[0]) return;
  if (!travaPronta()) return;
  if (S.rec)
    avulso(ci, K_INTERESSE, diaDe(agoraS()), FG_D_INTERESSE);
  DTRAVA();
}
void farolsinal_mais_assim(const CatItem *ci) {
  if (!ci || !ci->imdb[0] || gostoTravado()) return;
  if (!travaPronta()) return;
  if (S.rec) avulso(ci, K_MAIS, 0, FG_D_MAIS_ASSIM);
  DTRAVA();
}
void farolsinal_recusar(const CatItem *ci) {
  if (!ci || !ci->imdb[0] || gostoTravado()) return;
  if (!travaPronta()) return;
  if (S.rec && avulso(ci, K_RECUSA, 0, FG_D_REPROVOU)) {
    farolgosto_recusar(&S.g, mapa_hash_titulo(ci->imdb));
    marcaSujo();
    tocarRecusaRev();
    if (!infantilAtivo()) {
      S.uso.recusas = satInc(S.uso.recusas);
      marcaUsoSujo();
    }
  }
  DTRAVA();
}
void farolsinal_desfazer_recusa(const CatItem *ci) {
  if (!ci || !ci->imdb[0] || gostoTravado()) return;
  if (!travaPronta()) return;
  // a recusa sai tambem do anel — o titulo volta a aparecer nas fileiras
  // (correcao FAROL38B: "desfazer" deixava o hash para sempre).
  if (desfazAvulso(ci, K_RECUSA, 0)) {
    farolgosto_desrecusar(&S.g, mapa_hash_titulo(ci->imdb));
    marcaSujo();
    tocarRecusaRev();
    if (!infantilAtivo() && S.rec) {
      S.uso.recusas = satDec(S.uso.recusas);
      marcaUsoSujo();
    }
  }
  DTRAVA();
}
void farolsinal_mostrado(const CatItem *ci) {
  if (!ci || !ci->imdb[0]) return;
  if (!travaPronta()) return;
  if (S.rec) {
    farolgosto_mostrado(&S.g, mapa_hash_titulo(ci->imdb),
                        (uint8_t)(diaDe(agoraS()) & 0xff));
    marcaSujo();
  }
  DTRAVA();
}
void farolsinal_origem(const CatItem *ci, int origem) {
  int i;
  if (!ci || !ci->imdb[0] ||
      origem <= FS_ORIGEM_NENHUMA || origem >= FS_ORIGEM_N) return;
  uint32_t h = baseImdbHash(ci->imdb);
  if (!h || !travaPronta()) return;
  if (S.nOri < FSIN_ORI_N) i = S.nOri++;
  else { i = S.oriProx; S.oriProx = (S.oriProx + 1) % FSIN_ORI_N; }
  S.ori[i].h = h;
  S.ori[i].o = (uint8_t)origem;
  S.ori[i].dia = (uint8_t)(diaDe(agoraS()) & 0xff);
  marcaSujo();
  DTRAVA();
}

static int prontoLeve(void);

void farolsinal_uso_obter(FarolUsoContadores *dst) {
  if (!dst) return;
  memset(dst, 0, sizeof *dst);
  if (infantilAtivo()) return;
  if (!prontoLeve()) return;
  *dst = S.uso;
  DTRAVA();
}

void farolsinal_uso_vista(int comExploracao, int fileiraPrincipal) {
  if (infantilAtivo()) return;
  if (!travaPronta()) return;
  if (S.rec) {
    S.uso.vistas = satInc(S.uso.vistas);
    if (fileiraPrincipal) S.uso.expSeq = satInc(S.uso.expSeq);
    if (comExploracao) S.uso.expVistas = satInc(S.uso.expVistas);
    marcaUsoSujo();
  }
  DTRAVA();
}

void farolsinal_uso_cena(int doServidor) {
  if (infantilAtivo()) return;
  if (!travaPronta()) return;
  if (S.rec) {
    if (doServidor) S.uso.cenasServidor = satInc(S.uso.cenasServidor);
    else S.uso.cenasTv = satInc(S.uso.cenasTv);
    marcaUsoSujo();
  }
  DTRAVA();
}

void farolsinal_uso_aberta(const CatItem *ci, int foraCurva) {
  uint32_t h, agora;
  if (!ci || !ci->imdb[0] || infantilAtivo()) return;
  h = baseImdbHash(ci->imdb);
  agora = agoraMs();
  if (!h || !travaPronta()) return;
  if (S.rec) {
    S.uso.abertas = satInc(S.uso.abertas);
    if (foraCurva) S.uso.expAbertas = satInc(S.uso.expAbertas);
    else S.uso.normAbertas = satInc(S.uso.normAbertas);
    S.usoAlvo.h = h;
    S.usoAlvo.abertaMs = agora;
    S.usoAlvo.fc = (uint8_t)!!foraCurva;
    S.usoAlvo.st = 1;
    marcaUsoSujo();
  }
  DTRAVA();
}

void farolsinal_uso_tocada(const CatItem *ci) {
  uint32_t h, agora;
  if (!ci || !ci->imdb[0] || infantilAtivo()) return;
  h = baseImdbHash(ci->imdb);
  agora = agoraMs();
  if (!h || !travaPronta()) return;
  if (S.rec && S.usoAlvo.st == 1 && S.usoAlvo.h == h) {
    if ((uint32_t)(agora - S.usoAlvo.abertaMs) <= FSIN_USO_ALVO_PRAZO_MS) {
      S.usoAlvo.st = 2;
      S.uso.tocadas = satInc(S.uso.tocadas);
      if (S.usoAlvo.fc) S.uso.expTocadas = satInc(S.uso.expTocadas);
      else S.uso.normTocadas = satInc(S.uso.normTocadas);
      marcaUsoSujo();
    } else {
      memset(&S.usoAlvo, 0, sizeof S.usoAlvo);
    }
  }
  DTRAVA();
}

void farolsinal_uso_limpar_alvo(const CatItem *ci) {
  uint32_t h;
  if (!travaPronta()) return;
  if (!ci || !ci->imdb[0]) {
    memset(&S.usoAlvo, 0, sizeof S.usoAlvo);
  } else {
    h = baseImdbHash(ci->imdb);
    if (!h || S.usoAlvo.h == h) memset(&S.usoAlvo, 0, sizeof S.usoAlvo);
  }
  DTRAVA();
}

// ------------------------------------------------------------- fila lenta --
static void pedeFicha(int64_t chave, const char *id, int serie, long tmdb) {
  int i;
  if (!chave) return;
  chave = aliasPara(chave);
  for (i = 0; i < S.nPed; i++) if (S.ped[i].chave == chave) return;
  if (S.nPed >= FSIN_PED_N) return;
  i = S.nPed++;
  S.ped[i].chave = chave; S.ped[i].tmdb = tmdb; S.ped[i].serie = (uint8_t)!!serie;
  S.ped[i].ger = S.esqGer; S.ped[i].perfil = S.perfil;
  snprintf(S.ped[i].id, sizeof S.ped[i].id, "%s", id ? id : "");
  pthread_cond_signal(&condPed);
}

static void *fioLenta(void *u) {
  FarolFichaTmp tmp;
  char *corpo = malloc(128 * 1024);   // do fio, nao estatico: o fio solto
  (void)u;                            // na saida nao divide buffer com outro
  memset(&tmp, 0, sizeof tmp);
  if (!corpo) return NULL;
  for (;;) {
    Ped p;
    FarolSinalBusca b;
    int n;
    TRAVA();
    // Nunca com player aberto (secao 4.4): com pedido na fila e momento ruim
    // o fio dorme em fatias de 1 s ate o passo avisar que a TV liberou — sem
    // espera ocupada e sem pedido a mais no ar (sempre 1 por vez).
    while (!fioMorre && (!S.nPed || !S.momentoBom)) {
      if (!S.nPed) pthread_cond_wait(&condPed, &trava);
      else {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += 1;
        pthread_cond_timedwait(&condPed, &trava, &ts);
      }
    }
    if (fioMorre) { DTRAVA(); break; }
    p = S.ped[0];
    memmove(&S.ped[0], &S.ped[1], sizeof(Ped) * (size_t)(--S.nPed));
    b = busca;
    DTRAVA();
    if (!b) continue;
    n = b(p.id[0] ? p.id : NULL, p.tmdb, p.serie, corpo, 128 * 1024 - 1);
    if (n > 0) {
      FarolFicha f;
      corpo[n] = 0;
      if (farolficha_ler_tmdb(corpo, p.serie, &tmp, &f)) {
        TRAVA();
        regDetalheNomes(&tmp);
        DTRAVA();
        fichaOk(p.chave, &f, p.ger, p.perfil);
        continue;
      }
    }
    fichaFalhou(p.chave, p.ger, p.perfil);
  }
  free(corpo);
  return NULL;
}

// ger < 0: chamada direta (teste/servico), sem fronteira a conferir. ger >=
// 0: veio do fio de tras com a geracao do pedido — se houve esquecer no
// meio do transporte, a ficha tardia nao ressuscita o cache (correcao
// FAROL38D).
static void fichaOk(int64_t chavePed, const FarolFicha *f, int ger, int perfil) {
  int64_t real;
  if (!f) return;
  real = farolficha_chave(f);
  if (!travaPronta()) return;
  if (real && (ger < 0 || S.esqGer == ger)) {
    farolficha_guardar(&S.fc, f);
    marcaFichaSuja();
    if (real != chavePed && (ger < 0 || S.perfil == perfil)) aliasPoe(chavePed, real);
    drenaPends(real);
  }
  DTRAVA();
}
void farolsinal_ficha_ok(int64_t chavePed, const FarolFicha *f) {
  fichaOk(chavePed, f, -1, 0);
}
static void fichaFalhou(int64_t chavePed, int ger, int perfil) {
  int i;
  if (!travaPronta()) return;
  if (ger >= 0 && (S.esqGer != ger || S.perfil != perfil)) { DTRAVA(); return; }
  for (i = S.nPend - 1; i >= 0; i--)
    if (S.pend[i].c.chave == chavePed) {
      marcaSujo();
      if (++S.pend[i].tent < 2)
        pedeFicha(chavePed, S.pend[i].id, S.pend[i].serie, S.pend[i].tmdb);
      else pendTira(i);   // solta: nao fica pendente pra sempre
    }
  DTRAVA();
}
void farolsinal_ficha_falhou(int64_t chavePed) {
  fichaFalhou(chavePed, -1, 0);
}
void farolsinal_busca(FarolSinalBusca fn) {
  TRAVA(); busca = fn; pthread_cond_signal(&condPed); DTRAVA();
}
int  farolsinal_pendencias(void) {
  int n;
  if (!travaPronta()) return 0;
  n = S.nPend; DTRAVA(); return n;
}

// ------------------------------------------------- notas antigas do Trakt --
// /sync/ratings, UMA leitura por conta, no fio do Trakt (secao 1.3, issue
// 43): quem baixou entrega o corpo aqui; cada item vira um Cred do dominio
// K_NOTA — hb por titulo, entao uma segunda entrega nunca dobra — e a marca
// farol-notas.txt grava so quando o perfil que pediu ainda e o residente.
// A nota so aquece titulo que o modelo ainda nao conhece: com qualquer
// sinal vivo (credito ou pendencia) a verdade mais fresca e a do aparelho.
// Sem a nota do Trakt ha nada: nota 4-6 vira delta 0 e nem registro fica.

// Bloco "<nome>":{...} dentro de [p, f). NULL se nao ha. (O mesmo
// decodificador de diariotrakt.c — os dois leem respostas do Trakt.)
// ----------------------------------------------------- normalizacao / imp. --
static void sanitizarCursor(const char *src, char *dst, size_t cap) {
  size_t w = 0;
  if (!dst || cap < 2) return;
  if (src && src[0] && strcmp(src, "-")) {
    for (size_t i = 0; src[i] && w + 1 < cap; i++) {
      unsigned char ch = (unsigned char)src[i];
      if ((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') ||
          (ch >= 'a' && ch <= 'z') || ch == ':' || ch == '.' ||
          ch == '-' || ch == '_' || ch == '+') {
        dst[w++] = (char)ch;
      }
    }
  }
  dst[w] = 0;
}

typedef struct {
  unsigned long long sig[2];
  int                comp[2];
  char               cur[2][48];
} ImportEstado;

static int lerImportacao(const char *cam, ImportEstado *st) {
  size_t n = 0;
  unsigned char *raw = lerArq(cam, &n);
  char *b, *s, *fim, *nl;
  memset(st, 0, sizeof *st);
  if (!raw || n < 5) { free(raw); return 0; }
  b = malloc(n + 1);
  if (!b) { free(raw); return 0; }
  memcpy(b, raw, n);
  b[n] = 0;
  free(raw);
  s = b;
  fim = b + n;
  nl = memchr(s, '\n', (size_t)(fim - s));
  if (!nl) { free(b); return 0; }
  *nl = 0;
  if (strcmp(s, "SI 1")) { free(b); return 0; }
  for (s = nl + 1; s < fim; s = nl + 1) {
    int orig = 0, comp = 0, pos = -1;
    unsigned long long sig = 0;
    char cur[48] = "";
    nl = memchr(s, '\n', (size_t)(fim - s));
    if (!nl) { memset(st, 0, sizeof *st); free(b); return 0; }
    *nl = 0;
    if (!s[0]) continue;
    if (s[0] == 'o' &&
        sscanf(s + 1, "%d %llx %d %47s%n", &orig, &sig, &comp, cur, &pos) == 4 &&
        pos > 0 && !s[1 + pos] && (orig == 1 || orig == 2)) {
      int k = orig - 1;
      st->sig[k] = sig;
      st->comp[k] = comp ? 1 : 0;
      sanitizarCursor(cur, st->cur[k], sizeof st->cur[k]);
    } else {
      memset(st, 0, sizeof *st);
      free(b);
      return 0;
    }
  }
  free(b);
  return 1;
}

static int gravarImportacao(const char *cam, const ImportEstado *st, int eGer) {
  char buf[320];
  const char *c0 = st->cur[0][0] ? st->cur[0] : "-";
  const char *c1 = st->cur[1][0] ? st->cur[1] : "-";
  int n = snprintf(buf, sizeof buf,
                   "SI 1\no 1 %016llx %d %s\no 2 %016llx %d %s\n",
                   st->sig[0], st->comp[0] ? 1 : 0, c0,
                   st->sig[1], st->comp[1] ? 1 : 0, c1);
  if (n <= 0 || (size_t)n >= sizeof buf) return 0;
  return gravaBuf(cam, buf, (size_t)n, 0, eGer, NULL);
}

typedef struct {
  struct {
    char cam[1100], tmp[1200], bak[1200];
    int tinhaDestino, temTmp, temBak;
    dev_t dev;
    ino_t ino;
    off_t tam;
    long long mtimSec;
    long mtimNsec;
  } arq[3];
  int n;
} LoteDisco;

static void limpaLoteDisco(LoteDisco *lote) {
  for (int i = 0; i < lote->n; i++) {
    if (lote->arq[i].temTmp) { remove(lote->arq[i].tmp); lote->arq[i].temTmp = 0; }
    if (lote->arq[i].temBak) { remove(lote->arq[i].bak); lote->arq[i].temBak = 0; }
  }
}

static int destinoRegular(const char *cam, int *existe, struct stat *st) {
  *existe = stat(cam, st) == 0;
  return *existe ? S_ISREG(st->st_mode) : errno == ENOENT;
}

static struct timespec destinoMtime(const struct stat *st) {
#ifdef __APPLE__
  return st->st_mtimespec;
#elif defined(_WIN32)
  return (struct timespec){.tv_sec = st->st_mtime};
#else
  return st->st_mtim;
#endif
}

static int copiaBackup(const char *cam, const char *bak, struct stat *st) {
  unsigned char buf[8192];
  FILE *in = fopen(cam, "rb");
  if (!in) return 0;
  if (fstat(fileno(in), st) || !S_ISREG(st->st_mode)) {
    fclose(in);
    return 0;
  }
  FILE *out = fopen(bak, "wbx");
  int ok = out != NULL;
  if (out) {
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, in)) > 0 && fwrite(buf, 1, n, out) == n) {}
    ok = !n && !ferror(in);
    if (fclose(out)) ok = 0;
    if (!ok) remove(bak);
  }
  fclose(in);
  return ok;
}

// Resolve e valida todos os destinos antes de escrever o primeiro temporario.
static int preparaLoteDisco(LoteDisco *lote, const char *dir, int perfil,
                             const char *gm, size_t nGm, const char *ge, size_t nGe,
                             const unsigned char *gf, size_t nGf) {
  char gosto[64], estado[64];
  const char *nomes[] = {gosto, estado, "farol-fichas.bin"};
  const void *bufs[] = {gm, ge, gf};
  const size_t tamanhos[] = {nGm, nGe, nGf};
  unsigned seq = atomic_fetch_add(&seqDisco, 1);
  long pid = (long)getpid();
  nomeGosto(perfil, gosto, sizeof gosto);
  nomeEstado(perfil, estado, sizeof estado);
  for (int k = 0; k < 3; k++) {
    if (!bufs[k]) continue;
    int i = lote->n++;
    char cam[sizeof lote->arq[i].cam];
    struct stat st;
    if (!caminhoNaPasta(dir, nomes[k], cam, sizeof cam) ||
        !destinoRegular(cam, &lote->arq[i].tinhaDestino, &st)) return 0;
    strcpy(lote->arq[i].cam, cam);
    snprintf(lote->arq[i].tmp, sizeof lote->arq[i].tmp, "%s.tmp.%ld.%u", cam, pid, seq);
    snprintf(lote->arq[i].bak, sizeof lote->arq[i].bak, "%s.bak.%ld.%u", cam, pid, seq);
  }
  for (int k = 0, i = 0; k < 3; k++) {
    if (!bufs[k]) continue;
    if (!gravaTemporario(lote->arq[i].tmp, bufs[k], tamanhos[k])) goto falha;
    lote->arq[i++].temTmp = 1;
  }
  for (int i = 0; i < lote->n; i++) {
    if (!lote->arq[i].tinhaDestino) continue;
    const char *cam = lote->arq[i].cam, *bak = lote->arq[i].bak;
    struct stat st;
    if (NV_LINK(cam, bak) == 0) {
      lote->arq[i].temBak = 1;
      if (stat(bak, &st) || !S_ISREG(st.st_mode)) goto falha;
    } else {
      if (!copiaBackup(cam, bak, &st)) goto falha;
      lote->arq[i].temBak = 1;
    }
    struct timespec mtim = destinoMtime(&st);
    lote->arq[i].dev = st.st_dev;
    lote->arq[i].ino = st.st_ino;
    lote->arq[i].tam = st.st_size;
    lote->arq[i].mtimSec = mtim.tv_sec;
    lote->arq[i].mtimNsec = mtim.tv_nsec;
  }
  return 1;
falha:
  limpaLoteDisco(lote);
  return 0;
}

// Sob TRAVA(): nenhum flush externo ao lote pode intercalar seus renames.
// -1 pede outro preparo com a identidade atual dos destinos.
static int publicaLoteDiscoTrancado(LoteDisco *lote, int eGer) {
  int i, publicados = 0, mudou = 0;
  if (fioMorre || S.esqGer != eGer) return 0;
  for (i = 0; i < lote->n; i++) {
    struct stat st;
    int existe;
    if (!destinoRegular(lote->arq[i].cam, &existe, &st)) return 0;
    if (existe != lote->arq[i].tinhaDestino) mudou = 1;
    else if (existe) {
      struct timespec mtim = destinoMtime(&st);
      if (st.st_dev != lote->arq[i].dev || st.st_ino != lote->arq[i].ino ||
          st.st_size != lote->arq[i].tam || mtim.tv_sec != lote->arq[i].mtimSec ||
          mtim.tv_nsec != lote->arq[i].mtimNsec) mudou = 1;
    }
  }
  if (mudou) return -1;
  for (i = 0; i < lote->n; i++) {
    if (rename(lote->arq[i].tmp, lote->arq[i].cam)) goto desfaz;
    lote->arq[i].temTmp = 0;
    publicados++;
  }
  if (lote->n) S.gravGer++;
  return 1;

desfaz:
  for (i = publicados - 1; i >= 0; i--) {
    const char *cam = lote->arq[i].cam;
    if (lote->arq[i].tinhaDestino) {
      // Se o proprio filesystem impedir a restauracao, conserva o backup.
      lote->arq[i].temBak = 0;
      while (rename(lote->arq[i].bak, cam) && errno == EINTR) {}
    } else {
      while (unlink(cam) && errno == EINTR) {}
    }
  }
  return 0;
}

// Um flush concorrente pode adiantar a importacao, ou alterar o instantaneo.
// Neste ultimo caso o chamador serializa novamente antes de marcar o cursor.
static int gravaEstadoImportacao(int perfil, int eGer, uint64_t mutGer,
                                 const char *dir, const char *gm, size_t nGm,
                                 const char *ge, size_t nGe,
                                 const unsigned char *gf, size_t nGf) {
  LoteDisco lote = {0};
  if (!preparaLoteDisco(&lote, dir, perfil, gm, nGm, ge, nGe, gf, nGf)) return 0;
  TRAVA();
  int ok = 0;
  if (!fioMorre && S.perfil == perfil && S.esqGer == eGer &&
      !S.trocando && !S.recarrega && !S.estadoFalhou) {
    if (S.mutGer != mutGer) ok = -1;
    else ok = publicaLoteDiscoTrancado(&lote, eGer);
    if (ok == 1) {
      if (gm) S.sujo = 0;
      if (gf) S.fichaSujo = 0;
      if (lote.n) { S.ultGrav = agoraS(); S.mutGer++; }
    }
  }
  DTRAVA();
  limpaLoteDisco(&lote);
  return ok;
}

static int descarregarEstadoImportacao(int perfilEsp) {
  for (int tentativa = 0; tentativa < 8; tentativa++) {
    char dir[sizeof S.dir];
    char *gm = NULL, *ge = NULL;
    unsigned char *gf = NULL;
    size_t nGm = 0, nGe = 0, nGf = 0;
    if (!travaPronta()) return 0;
    int p = S.perfil, eGer = S.esqGer;
    uint64_t mutGer = S.mutGer;
    if (p != perfilEsp || p <= 0 || S.recarrega || S.estadoFalhou) {
      DTRAVA();
      return 0;
    }
    memcpy(dir, S.dir, sizeof dir);
    if (S.sujo) { gm = textoModelo(&nGm); ge = textoEstado(&nGe); }
    if (S.fichaSujo) gf = textoFichas(&nGf);
    int ok = (!S.sujo || (gm && ge)) && (!S.fichaSujo || gf);
    DTRAVA();
    if (ok) ok = gravaEstadoImportacao(p, eGer, mutGer, dir, gm, nGm, ge, nGe, gf, nGf);
    free(gm); free(ge); free(gf);
    if (ok >= 0) return ok;
  }
  return 0;
}

static int temVezPorIdh(uint64_t idh) {
  int i;
  for (i = 0; i < S.nCred; i++)
    if (S.cred[i].idh == idh && S.cred[i].kind <= K_GESTO) return 1;
  for (i = 0; i < S.nPend; i++)
    if (S.pend[i].c.idh == idh && !S.pend[i].devolve &&
        S.pend[i].c.kind <= K_GESTO) return 1;
  return 0;
}

static int maxPosVezPorIdh(uint64_t idh) {
  int i, m = 0;
  for (i = 0; i < S.nCred; i++)
    if (S.cred[i].idh == idh && S.cred[i].kind <= K_GESTO &&
        S.cred[i].delta > m) m = S.cred[i].delta;
  for (i = 0; i < S.nPend; i++)
    if (S.pend[i].c.idh == idh && !S.pend[i].devolve &&
        S.pend[i].c.kind <= K_GESTO && S.pend[i].c.delta > m)
      m = S.pend[i].c.delta;
  return m;
}

static int achaCredNotaHb(uint64_t hb) {
  int i;
  for (i = 0; i < S.nCred; i++)
    if (S.cred[i].hb == hb && S.cred[i].kind == K_NOTA) return i;
  return -1;
}

static int achaPendNotaHb(uint64_t hb) {
  int i;
  for (i = 0; i < S.nPend; i++)
    if (S.pend[i].c.hb == hb && !S.pend[i].devolve &&
        S.pend[i].c.kind == K_NOTA) return i;
  return -1;
}

int farolsinal_importacao_pode(int perfil, FarolNotaOrigem origem,
                               unsigned long long contaSig,
                               char *cursorOut, size_t cursorCap,
                               int *completoOut) {
  char nome[64], cam[1100];
  int ok = 0, k = (int)origem - 1;
  ImportEstado st;
  if (cursorOut && cursorCap) cursorOut[0] = 0;
  if (completoOut) *completoOut = 0;
  if (perfil < 1 || perfil > CONTA_PERFIL_MAX || !contaSig ||
      (origem != FSIN_ORIG_TRAKT && origem != FSIN_ORIG_SIMKL))
    return 0;
  if (!consentimentoPermite(perfil)) return 0;
  if (!travaPronta()) return 0;
  ok = (S.perfil == perfil && S.rec && !S.estadoFalhou && consentimentoPermite(perfil));
  nomeImportacao(perfil, nome, sizeof nome);
  if (ok) ok = caminho(nome, cam, sizeof cam);
  DTRAVA();
  if (!ok) return 0;
  if (lerImportacao(cam, &st) && st.sig[k] == contaSig) {
    if (completoOut) *completoOut = st.comp[k] ? 1 : 0;
    if (cursorOut && cursorCap)
      snprintf(cursorOut, cursorCap, "%s", st.cur[k]);
  }
  return 1;
}

int farolsinal_importar_notas(int perfil, uint64_t sessao,
                              const FarolNotaSync *itens, int n) {
  int i, eGer = 0, filaCheia = 0, sessOk = 1;
  if (perfil < 1 || perfil > CONTA_PERFIL_MAX || n < 0 || (n > 0 && !itens))
    return 0;
  if (!nv_perfil_sessao_atual(sessao) || !consentimentoPermite(perfil))
    return 0;
  if (!travaPronta()) return 0;
  if (S.perfil != perfil || !S.rec || S.estadoFalhou || !nv_perfil_sessao_atual(sessao) ||
      !consentimentoPermite(perfil)) {
    DTRAVA();
    return 0;
  }
  eGer = S.esqGer;
  for (i = 0; i < n; i++) {
    char oid[64];
    int serie, novoSemData;
    long tmdb;
    long long q;
    uint64_t idh, hbN;
    int64_t chaveBase, real;
    FarolFicha fTmp;

    if (!nv_perfil_sessao_atual(sessao) || fioMorre || S.esqGer != eGer) {
      sessOk = 0;
      break;
    }
    if (!normalizarObraId(itens[i].id, oid, sizeof oid)) continue;
    serie = (itens[i].tipo == DIARIO_SERIE);
    tmdb = itens[i].tmdb;
    novoSemData = itens[i].quando <= 0;
    q = novoSemData ? agoraS() : itens[i].quando;
    idh = h1(oid);
    hbN = hDom(oid, K_NOTA, 0);
    chaveBase = chaveObra(oid, serie, tmdb);

    // 1. Obra concluida/vista pelo provedor (ex.: Simkl): nunca duplica o diario.
    if (itens[i].visto && !temVezPorIdh(idh)) {
      int dVez = deltaLivre(idh, FG_D_TERMINOU);
      if (dVez > 0) {
        real = pegaFicha(aliasPara(chaveBase), oid, serie, &fTmp);
        if (!real && S.nPend >= FSIN_PEND_N) {
          filaCheia = 1;
        } else {
          Cred cv;
          memset(&cv, 0, sizeof cv);
          cv.idh = idh;
          cv.hb = h3(oid, 0, 0);
          cv.eh = cv.hb ^ mix64((uint64_t)q);
          cv.quando = q;
          cv.chave = chaveBase;
          cv.delta = dVez;
          cv.aplicado = dVez;
          cv.faixa = (int16_t)faixaAgora(q);
          cv.kind = K_VEZ;
          cv.orig = itens[i].origem;
          cv.semData = (uint8_t)novoSemData;
          if (!credita(oid, serie, tmdb, &cv)) filaCheia = 1;
        }
      }
    }

    // 2. Nota pessoal (1..10) ou remocao explicita (nota == 0 && !visto).
    if ((itens[i].nota >= 1 && itens[i].nota <= 10) ||
        (itens[i].nota == 0 && !itens[i].visto)) {
      int deltaAlvo = (itens[i].nota >= 1 && itens[i].nota <= 3) ? FG_D_REPROVOU :
                      (itens[i].nota >= 7 && itens[i].nota <= 10) ? FG_D_GOSTOU : 0;
      int ic = achaCredNotaHb(hbN);
      int ip = ic < 0 ? achaPendNotaHb(hbN) : -1;

      if (ic >= 0 || ip >= 0) {
        Cred oldC = ic >= 0 ? S.cred[ic] : S.pend[ip].c;
        if (oldC.semData != novoSemData) {
          if (novoSemData) continue;
        } else if (oldC.orig != 0 && itens[i].origem != 0 &&
                   oldC.orig != itens[i].origem) {
          int novoVence = novoSemData
            ? itens[i].origem == FSIN_ORIG_TRAKT && oldC.nota != itens[i].nota
            : q > oldC.quando || (q == oldC.quando && itens[i].origem == FSIN_ORIG_TRAKT);
          if (!novoVence) continue;
        } else if (novoSemData) {
          if (oldC.nota == itens[i].nota) continue;
        } else if (q < oldC.quando || (oldC.nota == itens[i].nota && q == oldC.quando)) {
          continue;
        }

        real = pegaFicha(aliasPara(chaveBase), oid, serie, &fTmp);
        // Se precisaremos enfileirar estorno ou credito novo e a fila esta cheia,
        // nao perde estado nem marca completo.
        if (ic >= 0 && oldC.aplicado != 0 && !real && S.nPend >= FSIN_PEND_N) {
          filaCheia = 1;
          continue;
        }
        if (deltaAlvo != 0 && ((!real && S.nPend >= FSIN_PEND_N) ||
                               (ic < 0 && !credReservaImportado()))) {
          filaCheia = 1;
          continue;
        }

        if (ic >= 0) {
          credTira(ic);
          marcaSujo();
          if (oldC.aplicado != 0) {
            // O credito ainda identifica a obra mesmo depois de sair do anel.
            obraMarca(real ? real : aliasPara(oldC.chave));
            Cred est = oldC;
            est.delta = oldC.aplicado;
            desfaz(&est, oid, serie, tmdb);
          }
        } else {
          pendTira(ip);
          marcaSujo();
        }

        if (deltaAlvo != 0) {
          int maxPos = maxPosVezPorIdh(idh);
          int apl = deltaAlvo;
          Cred cn;
          if (deltaAlvo > 0 && maxPos > 0)
            apl = (deltaAlvo > maxPos) ? (deltaAlvo - maxPos) : 0;
          memset(&cn, 0, sizeof cn);
          cn.idh = idh; cn.hb = hbN;
          cn.eh = hbN ^ mix64((uint64_t)q) ^ ((uint64_t)(unsigned)itens[i].nota << 40);
          cn.quando = q; cn.chave = chaveBase;
          cn.delta = deltaAlvo; cn.aplicado = apl;
          cn.faixa = (int16_t)faixaAgora(q);
          cn.kind = K_NOTA; cn.orig = itens[i].origem; cn.nota = itens[i].nota;
          cn.semData = (uint8_t)novoSemData;
          if (apl == 0 && !real) { credPoe(&cn); marcaSujo(); }
          else credita(oid, serie, tmdb, &cn);
        }
      } else {
        int jIdh, pIdh;
        if (deltaAlvo == 0) continue;
        if (!credReservaImportado()) { filaCheia = 1; continue; }
        jIdh = achaIdh(idh);
        pIdh = pendTemIdh(idh);
        if (jIdh >= 0 || pIdh >= 0) {
          int maxPos = maxPosVezPorIdh(idh);
          int apl = 0;
          Cred cn;
          if (deltaAlvo > 0)
            apl = (deltaAlvo > maxPos) ? (deltaAlvo - maxPos) : 0;
          memset(&cn, 0, sizeof cn);
          cn.idh = idh; cn.hb = hbN;
          cn.eh = hbN ^ mix64((uint64_t)q) ^ ((uint64_t)(unsigned)itens[i].nota << 40);
          cn.quando = q; cn.chave = chaveBase;
          cn.delta = deltaAlvo; cn.aplicado = apl;
          cn.faixa = (int16_t)faixaAgora(q);
          cn.kind = K_NOTA; cn.orig = itens[i].origem; cn.nota = itens[i].nota;
          cn.semData = (uint8_t)novoSemData;
          if (apl > 0) {
            real = pegaFicha(aliasPara(chaveBase), oid, serie, &fTmp);
            if (!real && S.nPend >= FSIN_PEND_N) {
              filaCheia = 1;
              continue;
            }
            credita(oid, serie, tmdb, &cn);
          } else {
            credPoe(&cn);
            marcaSujo();
          }
        } else {
          Cred cn;
          real = pegaFicha(aliasPara(chaveBase), oid, serie, &fTmp);
          if (!real && S.nPend >= FSIN_PEND_N) {
            filaCheia = 1;
            continue;
          }
          memset(&cn, 0, sizeof cn);
          cn.idh = idh; cn.hb = hbN;
          cn.eh = hbN ^ mix64((uint64_t)q) ^ ((uint64_t)(unsigned)itens[i].nota << 40);
          cn.quando = q; cn.chave = chaveBase;
          cn.delta = deltaAlvo; cn.aplicado = deltaAlvo;
          cn.faixa = (int16_t)faixaAgora(q);
          cn.kind = K_NOTA; cn.orig = itens[i].origem; cn.nota = itens[i].nota;
          cn.semData = (uint8_t)novoSemData;
          credita(oid, serie, tmdb, &cn);
        }
      }
    }
  }
  DTRAVA();
  if (!sessOk || !nv_perfil_sessao_atual(sessao)) return 0;
  if (!descarregarEstadoImportacao(perfil)) return 0;
  return !filaCheia;
}

int farolsinal_importacao_marcar(int perfil, uint64_t sessao,
                                 FarolNotaOrigem origem,
                                 unsigned long long contaSig,
                                 const char *cursor, int completo) {
  char nome[64], cam[1100];
  int eGer = 0, ok = 0, k = (int)origem - 1;
  ImportEstado st;
  if (perfil < 1 || perfil > CONTA_PERFIL_MAX || !contaSig ||
      (origem != FSIN_ORIG_TRAKT && origem != FSIN_ORIG_SIMKL))
    return 0;
  if (!nv_perfil_sessao_atual(sessao) || !consentimentoPermite(perfil))
    return 0;
  if (!travaPronta()) return 0;
  eGer = S.esqGer;
  ok = (S.perfil == perfil && S.rec && !S.estadoFalhou && nv_perfil_sessao_atual(sessao) &&
        consentimentoPermite(perfil));
  nomeImportacao(perfil, nome, sizeof nome);
  if (ok) ok = caminho(nome, cam, sizeof cam);
  DTRAVA();
  if (!ok) return 0;
  (void)lerImportacao(cam, &st);
  if (st.sig[k] != contaSig) st.cur[k][0] = 0;
  st.sig[k] = contaSig;
  st.comp[k] = completo ? 1 : 0;
  if (cursor && cursor[0]) sanitizarCursor(cursor, st.cur[k], sizeof st.cur[k]);
  if (!nv_perfil_sessao_atual(sessao)) return 0;
  return gravarImportacao(cam, &st, eGer);
}

typedef struct {
  FarolGosto g;
  FarolFichaCache *fc;
  int64_t obra[FSIN_OBRA_N];
  Ali ali[FSIN_ALIAS_N];
  struct { int i; Cred cred; } despejados[5];
  int nDespejados, nCred, nCredLoc, nObra, obraProx, nAli, sujo, fichaSujo;
  uint64_t mutGer;
} CalibracaoAnterior;

static void restauraCalibracao(const CalibracaoAnterior *ant) {
  for (int i = ant->nDespejados - 1; i >= 0; i--)
    S.cred[ant->despejados[i].i] = ant->despejados[i].cred;
  S.nCred = ant->nCred;
  S.nCredLoc = ant->nCredLoc;
  S.g = ant->g;
  S.fc = *ant->fc;
  memcpy(S.obra, ant->obra, sizeof S.obra);
  memcpy(S.ali, ant->ali, sizeof S.ali);
  S.nObra = ant->nObra;
  S.obraProx = ant->obraProx;
  S.nAli = ant->nAli;
  S.sujo = ant->sujo;
  S.fichaSujo = ant->fichaSujo;
  S.mutGer = ant->mutGer;
}

// Capacidade reservada antes da simulacao; a reaplicacao nao aloca.
static void aplicaCalibracaoCinco(const CatItem *itens, char ids[5][64],
                                   const uint8_t *series, const FarolFicha *fichas,
                                   long long agora, CalibracaoAnterior *ant) {
  for (int i = 0; i < 5; i++) {
    uint64_t hb = hDom(ids[i], K_MAIS, 1);
    int64_t baseChave = chaveObra(ids[i], series[i], itens[i].tmdb);
    int64_t fichaChave = farolficha_chave(&fichas[i]);
    int64_t baseRes = baseChave ? aliasPara(baseChave) : 0;
    int64_t fichaRes = fichaChave ? aliasPara(fichaChave) : 0;
    // A ficha local pode ser provisoria mesmo quando o alias ja aponta para o TMDB.
    int64_t real = (baseRes > 0 || !fichaRes) ? baseRes : fichaRes;
    Cred c;
    if (achaHb(hb) >= 0) continue;
    farolficha_guardar(&S.fc, &fichas[i]);
    marcaFichaSuja();
    if (baseChave && real && real != baseChave && real != baseRes)
      aliasPoe(baseChave, real);
    memset(&c, 0, sizeof c);
    c.idh = h1(ids[i]); c.hb = hb;
    c.eh = hb ^ mix64((uint64_t)agora ^ (uint64_t)(unsigned)(i + 1));
    c.quando = agora; c.chave = real;
    c.delta = FG_D_GOSTOU; c.aplicado = FG_D_GOSTOU;
    c.faixa = (int16_t)faixaAgora(agora);
    c.kind = K_MAIS;
    if (S.nCredLoc >= FSIN_CRED_N) {
      int velho = credLocalMaisAntigo();
      if (ant) {
        ant->despejados[ant->nDespejados].i = velho;
        ant->despejados[ant->nDespejados++].cred = S.cred[velho];
      }
      S.cred[velho] = c;
    } else {
      S.cred[S.nCred++] = c;
      S.nCredLoc++;
    }
    aplicar(&fichas[i], real, c.delta, diaDe(agora), c.faixa);
    marcaSujo();
  }
}

static int calibracaoPermitida(int perfil, uint64_t sessao) {
  return !fioMorre && S.perfil == perfil && perfis_ativo() == perfil && S.rec &&
         !S.trocando && !S.estadoFalhou && !S.recarrega &&
         nv_perfil_sessao_atual(sessao) && consentimentoPermite(perfil);
}

int farolsinal_calibrar_cinco(int perfil, uint64_t sessao,
                              const CatItem *itens, int n) {
  FarolFicha fichas[5];
  char ids[5][64];
  uint8_t series[5];
  int i, j;

  if (n != 5 || !itens || perfil < 1 || perfil > CONTA_PERFIL_MAX) return 0;
  if (!nv_perfil_sessao_atual(sessao) || !consentimentoPermite(perfil))
    return 0;

  for (i = 0; i < 5; i++) {
    if (!normalizarObraId(itens[i].imdb, ids[i], sizeof ids[i])) return 0;
    series[i] = !strcmp(itens[i].tipo, "series") ? 1 : 0;
    for (j = 0; j < i; j++) {
      if (series[j] == series[i] && !strcmp(ids[j], ids[i])) return 0;
    }
    CatItem norm = itens[i];
    strcpy(norm.imdb, ids[i]);
    if (!farolficha_ler_item(&norm, &fichas[i])) return 0;
    if (fichas[i].nGenero == 0 && fichas[i].nTema == 0 && fichas[i].nPessoa == 0)
      return 0;
  }

  for (int tentativa = 0; tentativa < 8; tentativa++) {
    CalibracaoAnterior ant;
    LoteDisco lote = {0};
    char dir[sizeof S.dir], *gm = NULL, *ge = NULL;
    unsigned char *gf = NULL;
    size_t nGm = 0, nGe = 0, nGf = 0;
    if (!travaPronta()) return 0;
    if (!calibracaoPermitida(perfil, sessao)) { DTRAVA(); return 0; }

    long long agora = agoraS();
    int novos = 0;
    for (i = 0; i < 5; i++)
      if (achaHb(hDom(ids[i], K_MAIS, 1)) < 0) novos++;
    int vagasLocais = FSIN_CRED_N - S.nCredLoc;
    int extra = novos < vagasLocais ? novos : vagasLocais;
    ant.fc = malloc(sizeof *ant.fc);
    if (!ant.fc || !credReservaMais(extra)) {
      free(ant.fc);
      DTRAVA();
      return 0;
    }
    ant.g = S.g;
    *ant.fc = S.fc;
    memcpy(ant.obra, S.obra, sizeof S.obra);
    memcpy(ant.ali, S.ali, sizeof S.ali);
    ant.nDespejados = 0;
    ant.nCred = S.nCred; ant.nCredLoc = S.nCredLoc;
    ant.nObra = S.nObra; ant.obraProx = S.obraProx; ant.nAli = S.nAli;
    ant.sujo = S.sujo; ant.fichaSujo = S.fichaSujo; ant.mutGer = S.mutGer;
    aplicaCalibracaoCinco(itens, ids, series, fichas, agora, &ant);
    if (S.sujo) { gm = textoModelo(&nGm); ge = textoEstado(&nGe); }
    if (S.fichaSujo) gf = textoFichas(&nGf);
    int ok = (!S.sujo || (gm && ge)) && (!S.fichaSujo || gf);
    restauraCalibracao(&ant);
    int eGer = S.esqGer;
    uint64_t mutGer0 = S.mutGer;
    memcpy(dir, S.dir, sizeof dir);
    DTRAVA();
    free(ant.fc);

    if (ok && (gm || gf))
      ok = preparaLoteDisco(&lote, dir, perfil, gm, nGm, ge, nGe, gf, nGf);
    free(gm); free(ge); free(gf);
    if (!ok) return 0;

    TRAVA();
    if (S.esqGer != eGer || !calibracaoPermitida(perfil, sessao)) {
      DTRAVA();
      limpaLoteDisco(&lote);
      return 0;
    }
    if (S.mutGer != mutGer0) {
      DTRAVA();
      limpaLoteDisco(&lote);
      continue;
    }
    ok = publicaLoteDiscoTrancado(&lote, eGer);
    if (ok == 1) {
      aplicaCalibracaoCinco(itens, ids, series, fichas, agora, NULL);
      S.sujo = S.fichaSujo = 0;
      if (lote.n) S.ultGrav = agora;
      S.mutGer++;
    }
    DTRAVA();
    limpaLoteDisco(&lote);
    if (ok < 0) continue;
    if (ok && farol_gosto_atualizado) farol_gosto_atualizado();
    return ok;
  }
  return 0;
}

static unsigned long long contaLegadoSig(void) {
  unsigned long long h = fnv(sessao_usuario());
  return h ? h : 1ULL;
}

static const char *bloco(const char *p, const char *f, const char *nome,
                         const char **fim) {
  char k[24];
  const char *b, *a;
  snprintf(k, sizeof k, "\"%s\"", nome);
  b = strstr(p, k);
  if (!b || b >= f) return NULL;
  a = strchr(b + strlen(k), '{');
  if (!a || a >= f) return NULL;
  *fim = js_fim(a);
  return *fim ? a : NULL;
}

// Um item de /sync/ratings: {"rated_at":...,"rating":8,"type":"movie",
// "movie":{"ids":{"imdb":"tt0133093","tmdb":603}}} (e "show" para serie).
// Episodio/temporada avaliados nao entram — o modelo e por titulo (2.1).
static int lerNotaItem(const char *p, const char *f, FarolNotaSync *r,
                       char *isoOut, size_t isoCap, long long padraoS) {
  char tipo[16], quando[48], imdb[64];
  const char *ob = NULL, *of = NULL, *ib, *ifim;
  int nota;
  memset(r, 0, sizeof *r);
  if (isoOut && isoCap) isoOut[0] = 0;
  if (!js_texto(p, f, "type", tipo, sizeof tipo)) return 0;
  if (!strcmp(tipo, "movie")) { r->tipo = DIARIO_FILME; ob = bloco(p, f, "movie", &of); }
  else if (!strcmp(tipo, "show")) { r->tipo = DIARIO_SERIE; ob = bloco(p, f, "show", &of); }
  else return 0;
  nota = js_int(p, f, "rating", 0);
  if (nota < 1 || nota > 10 || !ob || !of) return 0;
  r->nota = (int8_t)nota;
  ib = bloco(ob, of, "ids", &ifim);
  if (!ib) return 0;
  imdb[0] = 0;
  js_texto(ib, ifim, "imdb", imdb, sizeof imdb);
  r->tmdb = (long)js_num(ib, ifim, "tmdb", 0);
  if (!imdb[0]) {
    if (r->tmdb <= 0) return 0;
    snprintf(imdb, sizeof imdb, "tmdb:%ld", r->tmdb);
  }
  snprintf(r->id, sizeof r->id, "%s", imdb);
  r->quando = padraoS;
  r->origem = FSIN_ORIG_TRAKT;
  if (js_texto(p, f, "rated_at", quando, sizeof quando)) {
    long long ms = js_ms_iso(quando);
    if (ms > 0) {
      r->quando = ms / 1000;
      if (isoOut && isoCap) snprintf(isoOut, isoCap, "%s", quando);
    }
  }
  return 1;
}

int farolsinal_trakt_quer(void) {
  int comp = 0;
  int p = perfis_ativo();
  if (p < 1 || p > CONTA_PERFIL_MAX) return 0;
  if (!farolsinal_importacao_pode(p, FSIN_ORIG_TRAKT, contaLegadoSig(),
                                  NULL, 0, &comp))
    return 0;
  return !comp;
}

void farolsinal_trakt_notas(int perfil, const char *json) {
  const char *q = json, *arrEnd, *p;
  FarolNotaSync *itens = NULL;
  int cap = 0, n = 0, ok = 0;
  char maxIso[48] = "";
  uint64_t sess = nv_perfil_sessao_ler();

  if (!json || perfil < 1 || perfil > CONTA_PERFIL_MAX) return;
  while (*q && (unsigned char)*q <= ' ') q++;
  if (*q != '[') return;
  arrEnd = js_fim(q);
  if (!arrEnd || arrEnd[-1] != ']') return;
  {
    const char *tail = arrEnd;
    while (*tail && (unsigned char)*tail <= ' ') tail++;
    if (*tail) return;
  }

  for (p = js_raiz_array(q); p && p < arrEnd; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    FarolNotaSync it;
    char iso[48];
    if (!f || f > arrEnd) { free(itens); return; }
    if (lerNotaItem(p, f, &it, iso, sizeof iso, 0)) {
      if (n == cap) {
        int nCap = cap ? cap * 2 : 64;
        FarolNotaSync *nv = realloc(itens, sizeof *nv * (size_t)nCap);
        if (!nv) { free(itens); return; }
        itens = nv; cap = nCap;
      }
      itens[n++] = it;
      if (iso[0] && strcmp(iso, maxIso) > 0) snprintf(maxIso, sizeof maxIso, "%s", iso);
    }
  }

  ok = farolsinal_importar_notas(perfil, sess, itens, n);
  free(itens);
  if (ok) {
    if (farolsinal_importacao_marcar(perfil, sess, FSIN_ORIG_TRAKT,
                                     contaLegadoSig(), maxIso, 1)) {
      char nome[64], cam[1100];
      TRAVA();
      nomeNotas(nome, sizeof nome);
      if (caminho(nome, cam, sizeof cam)) remove(cam);
      DTRAVA();
      if (farol_gosto_atualizado_fundo) farol_gosto_atualizado_fundo();
    }
  }
}

// ---------------------------------------------------------------- ciclo ----
// Leituras de quadro NAO roubam a unidade de troca: quem pergunta do fio da
// UI (o clima do mapa e quem vier) nao pode pagar a releitura do perfil que
// esta em curso no fio de tras — roubar aqui devolvia arquivo e serializacao
// para o fio chamador (ressalva R6 da r1). Devolvem o seguro ate a troca
// fechar; o passo acorda o fio de tras e a resposta certa vem no proximo
// quadro.
static int prontoLeve(void) {        // trava + agenda, sem executar E/S
  int ok;
  TRAVA();
  ok = garante_i();
  if (!ok) DTRAVA();
  return ok;
}
int  farolsinal_recomendar(void) {
  int r; if (!prontoLeve()) return 0; r = S.rec; DTRAVA(); return r;
}
void farolsinal_definir_recomendar(int ligado) {
  if (gostoTravado()) return;
  if (travaPronta()) {
    if (S.rec != !!ligado) { S.rec = !!ligado; marcaSujo(); }
    DTRAVA();
  }
}
int farolsinal_modelo(FarolGosto *dst) {
  int ok;
  if (!dst) return 0;
  ok = prontoLeve();
  if (ok) *dst = S.g;
  if (ok) DTRAVA();
  return ok;
}
// A ficha ja conhecida do item: a da LRU (detalhe do TMDB, com tema e
// pessoas reais) ANTES de qualquer reconstrucao de catalogo. So leitura —
// nao enche a LRU com a ficha pobre derivada de CatItem, que deslocaria as
// detalhadas. A cola da Home (farol.c) usa para dar tema a segunda fileira;
// sem ela os "c<n>" salvos nunca tinham tema e a gosto2 nao saia (ressalva
// da revisao FAROL45 r1). 1 = `dst` recebeu a ficha.
int farolsinal_ficha_do_item(const CatItem *ci, FarolFicha *dst) {
  int64_t c, real;
  int ok = 0, serie;
  if (!ci || !dst || !ci->imdb[0]) return 0;
  if (!travaPronta()) return 0;
  serie = !strcmp(ci->tipo, "series");
  c = chaveObra(ci->imdb, serie, ci->tmdb);
  if (c) {
    real = aliasPara(c);
    if (obtemFicha(real, dst) ||
        (real != c && obtemFicha(c, dst)))
      ok = 1;
  }
  DTRAVA();
  return ok;
}
int farolsinal_origens(uint32_t *h, uint8_t *o, uint8_t *d, int max) {
  int i, n = 0;
  if (!prontoLeve()) return 0;
  n = S.nOri < max ? S.nOri : max;
  for (i = 0; i < n; i++) {
    if (h) h[i] = S.ori[i].h;
    if (o) o[i] = S.ori[i].o;
    if (d) d[i] = S.ori[i].dia;
  }
  DTRAVA();
  return n;
}

// O backup do aparelho (issue 43) regrava os arquivos por baixo quando a
// restauracao traz um modelo mais novo — o que esta em RAM seguiria pisando
// nele na gravacao seguinte. Uma troca para o proprio perfil com `recarrega`
// marcado: o fio de tras le o que a restauracao trouxe SEM serializar o que
// sai. Se ja ha troca em curso nao faz nada — ela le o disco do mesmo jeito.
void farolsinal_recarregar(void) {
  TRAVA();
  garante_i();
  if (S.perfil > 0 && !S.trocando) {
    S.recarrega = 1;
    S.trocando = 1;
    S.pendTroca = S.perfil;
    S.mutGer++;
    acordaTrab();
  }
  DTRAVA();
}
// A restauracao do backup marca a releitura ANTES de o arquivo restaurado
// pousar no disco: enquanto `recarrega` valer sem troca agendada, nem a
// gravacao de folga nem o instantaneo serializam modelo/estado — uma
// escrita da RAM velha nesse intervalo pisaria no arquivo que esta sendo
// trocado (ressalva R5 da r1). farolsinal_recarregar() ao fim agenda a
// unidade; se a aplicacao morrer antes, a marca some com ela.
void farolsinal_restaura_marcar(void) {
  TRAVA();
  garante_i();
  if (S.perfil > 0 && !S.recarrega) { S.recarrega = 1; S.mutGer++; }
  DTRAVA();
}

// Forca o descarrego do que ainda esta so na folga de FSIN_GRAVA_S — o
// instantaneo do backup por aparelho (issue 43) le os arquivos do disco e
// precisa do estado de agora. Mesma estrada do fio de tras: serializa sob a
// trava, grava fora dela. Chamavel de qualquer fio.
// Recebe a trava e a libera antes da E/S. Mantem as marcas sujas durante o
// flush para que uma publicacao em lote possa incluir os mesmos arquivos.
static void descarregaPendenciasTrancado(long long agora) {
  char dir[sizeof S.dir], cam[1100], nome[64];
  char *gm = NULL, *ge = NULL, *gu = NULL;
  unsigned char *gf = NULL;
  size_t nGm = 0, nGe = 0, nGu = 0, nGf = 0;
  int p = S.perfil, eGer = S.esqGer;
  uint64_t gGer = S.gravGer, mGer = S.mutGer;
  memcpy(dir, S.dir, sizeof dir);
  if (p > 0 && S.sujo && !S.recarrega) {
    gm = textoModelo(&nGm); ge = textoEstado(&nGe);
  }
  if (p > 0 && S.usoSujo) { gu = textoMedida(&nGu); S.usoSujo = 0; }
  if (S.fichaSujo) gf = textoFichas(&nGf);
  S.ultGrav = agora;
  DTRAVA();

  int okG = 0, okE = 0, okF = 0;
  if (gm && ge) {
    nomeGosto(p, nome, sizeof nome);
    okG = caminhoNaPasta(dir, nome, cam, sizeof cam) && gravaBuf(cam, gm, nGm, 0, eGer, &gGer);
    nomeEstado(p, nome, sizeof nome);
    okE = okG && caminhoNaPasta(dir, nome, cam, sizeof cam) && gravaBuf(cam, ge, nGe, 0, eGer, &gGer);
  }
  if (gu) {
    nomeMedida(p, nome, sizeof nome);
    if (caminhoNaPasta(dir, nome, cam, sizeof cam)) gravaBuf(cam, gu, nGu, 0, eGer, NULL);
  }
  if (gf && caminhoNaPasta(dir, "farol-fichas.bin", cam, sizeof cam))
    okF = gravaBuf(cam, gf, nGf, 0, eGer, &gGer);
  free(gm); free(ge); free(gu); free(gf);

  TRAVA();
  if (S.perfil == p && S.esqGer == eGer && S.gravGer == gGer && S.mutGer == mGer) {
    if (okG && okE) S.sujo = 0;
    if (okF) S.fichaSujo = 0;
  }
  DTRAVA();
}

void farolsinal_gravar(void) {
  if (travaPronta()) descarregaPendenciasTrancado(agoraS());
}

void farolsinal_iniciar(void) {
  // ouvintes: uma vez, fora de toda trava (ver ligaOuvintes)
  pthread_once(&onceOuv, ligaOuvintes);
  // O iniciar espera a carga do perfil fechar: a volta do travaPronta rouba
  // a unidade de troca e a executa aqui, com a E/S fora da trava — nem
  // fopen nem leitura de arquivo sob o mutex (correcao FAROL38D).
  if (travaPronta()) DTRAVA();
}
void farolsinal_pasta(const char *dir) {
  TRAVA();
  // pasta nova so faz sentido com o modelo ainda por carregar
  if (dir && *dir && S.perfil == 0) snprintf(S.dir, sizeof S.dir, "%s", dir);
  DTRAVA();
}
void farolsinal_relogio(long long (*s)(void), uint32_t (*ms)(void)) {
  f_agora_s = s; f_agora_ms = ms;
}

// O passe da varredura virou FATIA de teto rigido (correcao FAROL38C): no
// maximo FSIN_VEZ_MAX entregas por chamada, cortadas ate no meio de uma
// leva de mesmo `quando` — antes 700 vezes no mesmo instante entravam
// juntas num quadro so porque o teto nao cortava em empate. O cursor e a
// chave composta (S.cur, S.curSeq): tudo com `quando` maior que S.cur ja
// entrou e, dentro do grupo de mesmo `quando`, as S.curSeq primeiras na
// ordem da varredura tambem — f.saltar pula exatamente elas na fatia
// seguinte, sem entrega e sem processar de novo.
typedef struct {
  int n;              // processadas nesta fatia
  int cortou;         // 1 = bateu o teto, ha mais por varrer
  int abortou;        // 1 = perfil/geracao trocou ou fio morreu no meio
  int perfil;
  int ger;            // varGer capturado — esquecer/restart invalidam a vez
  int teto;           // entregas por fatia (o resgate anda em lotes menores)
  long long qUlt;     // `quando` da ultima processada
  int nUlt;           // processadas nesse `quando` nesta fatia
} VarCtx;
static int cbVar(const DiarioEntrada *e, void *ctx) {
  VarCtx *c = (VarCtx *)ctx;
  if (c->n >= c->teto) { c->cortou = 1; return 0; }
  TRAVA();
  if (S.perfil != c->perfil || S.varGer != c->ger || S.trocando || fioMorre)
    c->abortou = 1;                                  // correcao FAROL38D
  else if (S.rec) {
    // O aquecimento cobre os FSIN_AQUECE_TITULOS titulos mais novos do passe
    // (issue 43): alem do teto a fatia anda e o cursor avanca, mas a entrada
    // nao pesa. Episodios da mesma serie dividem um titulo (idh e do id).
    uint64_t idh = h1(e->id);
    int k;
    for (k = 0; k < S.nVarId && S.varId[k] != idh; k++);
    if (k < S.nVarId) vezNova(e);
    else if (S.nVarId < FSIN_AQUECE_TITULOS)
      { S.varId[S.nVarId++] = idh; vezNova(e); }
  }
  DTRAVA();
  if (c->abortou) return 0;
  c->n++;
  if (c->n == 1 || e->quando != c->qUlt) { c->qUlt = e->quando; c->nUlt = 1; }
  else c->nUlt++;
  return 1;
}

// Uma fatia da varredura, chamada pelo passo: a entrega mais pesada do
// quadro fica limitada a FSIN_VEZ_MAX vezes por passada, nunca mais a uma
// leva inteira de mesmo instante (correcao FAROL38C). O cursor so anda se a
// geracao nao mudou — um RECARREGADO/esquecer no meio da fatia manda
// recomeçar, nunca herda um cursor velho.
static void fatiaVarre(int perfil) {
  VarCtx c;
  DiarioFiltro f;
  long long q0, de;
  int seq0, ger, resg;
  memset(&c, 0, sizeof c); memset(&f, 0, sizeof f);
  TRAVA();
  c.perfil = perfil; c.ger = ger = S.varGer;
  c.teto = FSIN_VEZ_MAX;
  q0 = S.cur; seq0 = S.curSeq; de = S.varDe;
  resg = q0 == LLONG_MIN && seq0 == FSIN_SEQ_TODA && de > 0;
  if (resg) {
    // Cursor sentinela do modelo restaurado com a marca `curRest`: o
    // resgate anda em lotes so nas entradas MAIS NOVAS que ela — o diario
    // que ja era do modelo nao repassa (ressalva R1 da r1). O cursor
    // principal nao anda: o resgate tem o seu proprio.
    c.teto = FSIN_RESGATE_FATIA;
    f.de = de + 1;                 // de e INCLUSIVO: na marca ja era dela
    q0 = S.varCur; seq0 = S.varSeq;
    if (q0) {
      if (seq0 >= FSIN_SEQ_TODA) f.ate = q0;
      else { f.ate = q0 + 1; f.saltar = seq0; }
    }
  } else if (q0) {
    if (seq0 >= FSIN_SEQ_TODA) f.ate = q0;         // grupo do cursor consumido
    else { f.ate = q0 + 1; f.saltar = seq0; }      // retoma dentro do grupo
  }
  f.decrescente = 1;
  DTRAVA();
  diario_percorrer(perfil, &f, cbVar, &c);
  TRAVA();
  if (!c.abortou && S.varGer == ger) {
    if (resg) {
      if (c.cortou) {
        S.varCur = c.qUlt;
        S.varSeq = c.nUlt + (c.qUlt == q0 && seq0 < FSIN_SEQ_TODA ? seq0 : 0);
      } else { S.varDe = 0; S.varCur = 0; S.varSeq = 0; S.varrer = 0; }
    } else if (c.cortou) {
      S.cur = c.qUlt;
      S.curSeq = c.nUlt + (c.qUlt == q0 && seq0 < FSIN_SEQ_TODA ? seq0 : 0);
    } else S.varrer = 0;
    marcaSujo();
  }
  DTRAVA();
}

// O episodio completou a temporada? Credita o valor cheio UMA vez por
// temporada (regra da serie na tabela 2.2). Roda no fio de tras, fora do
// diario, com (perfil, geracao) capturados: o sinal de saida e conferido
// antes de cada dependencia externa e a reentrada na trava descarta se o
// perfil/geracao andou ou se houve sair (correcao FAROL38D — a r3 viu o
// credito da temporada cair no perfil errado e desfazer um esquecer).
static void confereTemporada(const char *id, int t, int perfil, int ger) {
  int idx, ne, i, tot = 0, vistos = 0;
  const CatEp *ep;
  uint64_t hb;
  unsigned catRev;
  if (fioMorre) return;
  if ((idx = cat_indice_por_imdb(id)) < 0) return;
  catRev = cat_revisao();
  ne = cat_n_episodios(idx);
  for (i = 0; i < ne && !fioMorre; i++) {
    const CatItem *ci;
    // Cada leitura so vale se `idx` ainda e a mesma obra: uma troca de
    // catalogo no meio do laco recicla o numero para outro item (CATREV) —
    // revisao + limites + identidade a cada passada. A identidade e o id
    // base: a serie do card de Continuar fica "tt123:2:1" no catalogo e a
    // busca (cat_indice_por_imdb) acha por "tt123" — a mesma regra dos dois
    // lados, senao a guarda reprova a propria obra (CATREVB).
    if (cat_revisao() != catRev || idx >= cat_n() ||
        (ci = cat_item(idx)) == NULL || !idbase_mesmo(ci->imdb, id)) return;
    if ((ep = cat_episodio(idx, i)) == NULL || ep->temporada != t) continue;
    tot++;
    if (diario_episodio(perfil, id, t, ep->episodio, NULL)) vistos++;
  }
  if (fioMorre || !tot || vistos < tot) return;
  hb = hDom(id, K_TEMP, t);
  TRAVA();
  if (!fioMorre && S.perfil == perfil && S.varGer == ger &&
      cat_revisao() == catRev && achaHb(hb) < 0) {
    const CatItem *ci = idx < cat_n() ? cat_item(idx) : NULL;
    if (ci && idbase_mesmo(ci->imdb, id)) {
      Cred c;
      long tmdb = ci->tmdb;
      long long agora = agoraS();
      memset(&c, 0, sizeof c);
      c.idh = h1(id); c.hb = hb; c.eh = hb ^ mix64((uint64_t)agora);
      c.quando = agora; c.chave = chaveObra(id, 1, tmdb);
      c.delta = FG_D_TERMINOU; c.faixa = (int16_t)faixaAgora(agora);
      c.kind = K_TEMP;
      credita(id, 1, tmdb, &c);
    }
  }
  DTRAVA();
}

// Conta episodios vistos do titulo — a regra §1.3 e "1-3 episodios".
static int contaEps(const DiarioEntrada *e, void *c) {
  int *n = (int *)c;
  if (e->temporada || e->episodio) (*n)++;
  return *n < 4;                       // so interessa saber 1..3
}

// "Serie largada" (secao 1.3): progresso parado ha 21+ dias, 1-3 episodios
// vistos, ultima vez ha 21+ dias, episodio mais adiante existe no catalogo
// e o titulo nunca tomou este sinal. Uma varredura por carga do modelo, no
// fio de tras.
static void varreLargada(int perfil, int ger) {
  ProgRegistro regs[64];
  int n, i;
  long long agora = agoraS();
  long long agoraMs = agora * 1000LL;
  if (fioMorre) return;
  n = prog_ler(regs, 64);
  for (i = 0; i < n && !fioMorre; i++) {
    int t = 0, e = 0, idx, ne, k, ha = 0, neps = 0, invalido = 0;
    long long q = 0;
    uint64_t hb;
    DiarioFiltro df;
    if (strcmp(regs[i].tipo, "series") || !regs[i].contentId[0] ||
        regs[i].perfil != perfil ||
        regs[i].lastWatchedMs <= 0 ||
        agoraMs - regs[i].lastWatchedMs < FSIN_LARGADA_MS) continue;
    hb = hDom(regs[i].contentId, K_LARGADA, 0);
    TRAVA();
    if (fioMorre || S.perfil != perfil || S.varGer != ger) invalido = 1;
    else ha = achaHb(hb) >= 0;
    DTRAVA();
    if (invalido) return;
    if (ha) continue;
    // §1.3: a data do ultimo episodio tambem tem de fazer os 21 dias — um
    // episodio visto esta semana nao e serie largada (correcao FAROL38B).
    if (!diario_ultimo_episodio(perfil, regs[i].contentId, &t, &e, &q) ||
        q <= 0 || q > agora || agora - q < FSIN_LARGADA_MS / 1000) continue;
    // e so com 1-3 episodios vistos: quem viu mais nao "largou", parou.
    memset(&df, 0, sizeof df);
    df.id = regs[i].contentId; df.tipo = DIARIO_SERIE;
    diario_percorrer(perfil, &df, contaEps, &neps);
    if (fioMorre) return;
    if (neps < 1 || neps > 3) continue;
    if ((idx = cat_indice_por_imdb(regs[i].contentId)) < 0) continue;
    { unsigned catRev = cat_revisao();
    ne = cat_n_episodios(idx);
    for (k = 0; k < ne && !ha && !fioMorre; k++) {
      const CatEp *ep;
      const CatItem *ci;
      // Mesma guarda da confereTemporada: a leitura so vale se `idx` ainda e
      // o item de contentId — revisao + limites + identidade pelo id base
      // (CATREV/CATREVB).
      if (cat_revisao() != catRev || idx >= cat_n() ||
          (ci = cat_item(idx)) == NULL || !idbase_mesmo(ci->imdb, regs[i].contentId))
        break;
      ep = cat_episodio(idx, k);
      if (ep && (ep->temporada > t || (ep->temporada == t && ep->episodio > e)))
        ha = 1;
    }
    if (!ha || cat_revisao() != catRev) continue; }
    TRAVA();
    if (!fioMorre && S.perfil == perfil && S.varGer == ger &&
        achaHb(hb) < 0) {
      Cred c;
      long long agora = agoraS();
      memset(&c, 0, sizeof c);
      c.idh = h1(regs[i].contentId); c.hb = hb;
      c.eh = hb ^ mix64((uint64_t)agora);
      c.quando = agora; c.chave = chaveObra(regs[i].contentId, 1, 0);
      c.delta = FG_D_LARGOU; c.faixa = (int16_t)faixaAgora(agora);
      c.kind = K_LARGADA;
      credita(regs[i].contentId, 1, 0, &c);
    }
    DTRAVA();
  }
}

// ------------------------------------------------------------- fio de tras --
// O que o passo delegava ao quadro e a r2 marcou: as conferidas de
// temporada, a varredura de serie-largada e as gravacoes de
// modelo/estado/fichas. Ficaram num fio proprio (correcao FAROL38C): o
// passo so acorda o fio; nenhuma escrita de arquivo volta ao fio chamador.
// Cada volta do fio executa UMA unidade e o NV_UM_FIO cede a fibra entre
// elas — sem fio de verdade o trabalho continua fatiado por rodada.
// Com a trava. farolsinal_aquecer roda na escolha de perfil, com o catalogo
// ainda sendo montado; a varredura de serie largada o le uma vez so por carga,
// entao espera o primeiro passo.
static int soCargaFria;
static int trabPendente(long long agora) {   // com a trava tomada
  return S.trocando || S.diaFrio ||
         (S.perfil > 0 &&
          (S.nTempChk > 0 || (!S.largadaVarrida && !soCargaFria) ||
           ((S.sujo || S.fichaSujo || S.usoSujo) &&
            agora - S.ultGrav >= FSIN_GRAVA_S)));
}
static void (*aquecerTambem)(void);   // com a trava tomada (farolsinal_aquecer)
static void trabFatia(void) {
  char id[DIARIO_ID_MAX]; int t, p, ger;
  long long agora;
  TRAVA();
  if (fioMorre) { DTRAVA(); return; }
  // a troca de perfil vem primeiro: nada de conferida/gravacao na fronteira
  if (S.trocando) { DTRAVA(); fioTrocaPerfil(); return; }
  if (!S.ligado || S.perfil <= 0) { DTRAVA(); return; }
  agora = agoraS();
  // temporada completa? (fila alimentada pelas vezes de episodio) — a unidade
  // leva (perfil, geracao) junto: a conferida descarta se a fronteira andou.
  if (S.nTempChk) {
    S.nTempChk--;
    snprintf(id, sizeof id, "%s", S.tempChk[S.nTempChk].id);
    t = S.tempChk[S.nTempChk].t;
    p = S.tempChk[S.nTempChk].perfil;
    ger = S.tempChk[S.nTempChk].ger;
    DTRAVA();
    confereTemporada(id, t, p, ger);
    return;
  }
  if (!S.largadaVarrida && !soCargaFria) {
    S.largadaVarrida = 1;
    p = S.perfil; ger = S.varGer;
    DTRAVA();
    varreLargada(p, ger);
    return;
  }
  // diario descarregado depois da troca (evicao)? a carga fria volta aqui,
  // neste fio — nunca no passo (correcao FAROL38D).
  if (S.diaFrio) {
    p = S.perfil; ger = S.esqGer;
    int restaurado = !S.estadoFalhou && !S.curRest &&
                     S.cur == LLONG_MIN && S.curSeq == FSIN_SEQ_TODA;
    void (*tambem)(void) = aquecerTambem;
    aquecerTambem = NULL;
    S.diaFrio = 0;
    DTRAVA();
    if (!fioMorre) aqueceDiario(p);
    if (!fioMorre && tambem) tambem();
    // So um backup sem estado precisa da fronteira entre o diario que ja
    // entrou no modelo e o proximo lote. Mede fora da trava do Farol.
    if (restaurado && !fioMorre) {
      long long marca = marcaDiario(p);
      TRAVA();
      if (!fioMorre && p == S.perfil && ger == S.esqGer && !S.curRest &&
          S.cur == LLONG_MIN && S.curSeq == FSIN_SEQ_TODA) {
        S.curRest = marca;
        S.mutGer++;
      }
      DTRAVA();
    }
    return;
  }
  // gravacoes juntas, com folga de 60 s — a serializacao sai sob a trava e
  // a E/S vai sem ela (correcao FAROL38D: nem este fio segura a trava no
  // disco; a fronteira do esquecer/sair e conferida no rename).
  if ((S.sujo || S.fichaSujo || S.usoSujo) && agora - S.ultGrav >= FSIN_GRAVA_S) {
    descarregaPendenciasTrancado(agora);
    return;
  }
  DTRAVA();
}
static void *fioTrab(void *u) {
  (void)u;
  for (;;) {
    TRAVA();
    while (!fioMorre && !trabPendente(agoraS()))
      pthread_cond_wait(&condTrab, &trava);
    if (fioMorre) { DTRAVA(); break; }
    fioTrabOcup = 1;
    DTRAVA();
    trabFatia();
    TRAVA();
    fioTrabOcup = 0;
    DTRAVA();
#ifdef NV_UM_FIO
    fio1_ceder();
#endif
  }
  return NULL;
}

void farolsinal_aquecer(void (*tambem)(void)) {
#ifndef NV_UM_FIO
  TRAVA();
  if (!fioMorre) {
    aquecerTambem = tambem;
    soCargaFria = 1;
    garante_i();
    if (trabPendente(agoraS())) acordaTrab();
  }
  DTRAVA();
#else
  (void)tambem;
#endif
}

void farolsinal_passo(int momentoBom) {
  int i, perfil, varre, pronto;
  long long agora;
  sense_rede_passo();
  TRAVA();
  soCargaFria = 0;
  pronto = garante_i();      // so agenda a troca; a E/S fica no fio de tras
  perfil = S.perfil; agora = agoraS();
  S.momentoBom = momentoBom;   // o fio lento le aqui — nunca com player aberto
  // a fila lenta so nasce quando ha transporte e pedido — leitura e
  // criacao no mesmo fecho (correcao FAROL38B: busca/fioVivo liam soltos)
  if (pronto && busca && !fioVivo && !fioMorre && S.nPed &&
      !pthread_create(&fioId, NULL, fioLenta, NULL)) fioVivo = 1;
  if (pronto) {
    // pendencias velhas demais morrem: a ficha nao veio em 30 dias
    for (i = S.nPend - 1; i >= 0; i--)
      if (S.pend[i].c.quando < agora - (long long)FSIN_PEND_DIAS * 86400)
        { pendTira(i); marcaSujo(); }
    varre = S.varrer;
  } else varre = 0;
  // conferidas, trocas de perfil, cargas e gravacoes vao para o fio de
  // tras — o quadro so agenda (correcao FAROL38C/D: a UI nao espera
  // diario, catalogo nem disco, nem no init nem na troca de perfil).
  if (trabPendente(agora)) acordaTrab();
  DTRAVA();
  // varredura do diario (pos-RECARREGADO ou primeira carga): UMA fatia por
  // passada com teto rigido de FSIN_VEZ_MAX entregas, cursor composto que
  // avanca ate em empate de `quando` — termina sempre (correcao FAROL38C).
  // diario_carregado NAO dispara a carga: se a loja ainda esta fria, quem
  // esquenta e o fio de tras e a varredura espera a proxima passada.
  if (varre && !diario_carregado(perfil)) {
    varre = 0;
    TRAVA();
    if (!S.trocando && S.perfil == perfil) { S.diaFrio = 1; acordaTrab(); }
    DTRAVA();
  }
  // O aquecimento (ate FSIN_AQUECE_TITULOS titulos) so anda em momentoBom —
  // o mesmo !player_aberto do caca_passo: com o player na frente o quadro
  // nao faz nem a leitura do diario nem a fila lenta (issue 43, secao 4.4).
  if (varre && momentoBom) fatiaVarre(perfil);
}

void farolsinal_sair(void) {
  char cam[1100], nome[64];
  char *gm = NULL, *ge = NULL, *gu = NULL;
  unsigned char *gf = NULL;
  size_t nGm = 0, nGe = 0, nGu = 0, nGf = 0;
  int vivo, tvivo, p;
  TRAVA();
  if (fioMorre) { DTRAVA(); return; }  // a primeira saida ja tomou a copia do estado
  garante_i();
  // NAO espera busca, troca nem varredura em curso: o fio da UI nao pode
  // pendurar na saida (correcao FAROL38B/C). Os fios veem fioMorre e
  // morrem sozinhos; o que ainda faltava grava do estado — a pendencia
  // volta na proxima carga. A copia sai sob a trava e a escrita vai SEM
  // ela (correcao FAROL38D): escritor em voo atrasado nao instala nada —
  // so estes buffers `final` pisam no disco depois do sinal.
  p = S.perfil;
  fioMorre = 1;
  pthread_cond_signal(&condPed);
  pthread_cond_signal(&condTrab);
  pthread_cond_broadcast(&condTroca);
  vivo = fioVivo; fioVivo = 0;
  tvivo = fioTrabVivo; fioTrabVivo = 0;
  if (p > 0) {
    gm = textoModelo(&nGm); ge = textoEstado(&nGe);
    if (S.usoSujo) gu = textoMedida(&nGu);
  }
  if (S.fc.sujo || S.fc.n) gf = textoFichas(&nGf);
  credLimpa();
  S.fc.sujo = 0; S.sujo = 0; S.usoSujo = 0; S.trocando = 0;
  DTRAVA();
  if (p > 0) {
    if (gm) { nomeGosto(p, nome, sizeof nome);
      if (caminho(nome, cam, sizeof cam)) gravaBuf(cam, gm, nGm, 1, 0, NULL); }
    if (ge) { nomeEstado(p, nome, sizeof nome);
      if (caminho(nome, cam, sizeof cam)) gravaBuf(cam, ge, nGe, 1, 0, NULL); }
    if (gu) { nomeMedida(p, nome, sizeof nome);
      if (caminho(nome, cam, sizeof cam)) gravaBuf(cam, gu, nGu, 1, 0, NULL); }
  }
  if (gf && caminho("farol-fichas.bin", cam, sizeof cam))
    gravaBuf(cam, gf, nGf, 1, 0, NULL);
  free(gm); free(ge); free(gu); free(gf);
  if (vivo) pthread_detach(fioId);
  if (tvivo) pthread_detach(fioTrabId);
}

void farolsinal_esquecer(void) {
  char cam[1100], nome[64];
  DIR *d;
  struct dirent *de;
  int p;
  // travaPronta no lugar do antigo TRAVA+garante_i (ressalva herdada da 38,
  // ligada ao logout na issue 43): com a troca de perfil pendente a rotina
  // cancelava a unidade e apagava o modelo do perfil ERRADO — roubar a
  // unidade e esperar a carga fechar apaga os arquivos certos. Sem perfil
  // residente (retorno 0) faz o reset do mesmo jeito, sob a trava.
  if (!travaPronta()) { TRAVA(); garante_i(); }
  // O logout esquece a CONTA: todos os perfis dela, nao so o residente —
  // o gosto do perfil 2 ficava no disco e subia para a conta seguinte
  // (revisao FAROL43-r1). Mesmo par de arquivos que sorg_esquecer e
  // fontepref_esquecer varrem.
  for (p = 1; p <= CONTA_PERFIL_MAX; p++) {
    nomeGosto(p, nome, sizeof nome);
    if (caminho(nome, cam, sizeof cam)) remove(cam);
    nomeEstado(p, nome, sizeof nome);
    if (caminho(nome, cam, sizeof cam)) remove(cam);
    nomeMedida(p, nome, sizeof nome);
    if (caminho(nome, cam, sizeof cam)) remove(cam);
    nomeImportacao(p, nome, sizeof nome);
    if (caminho(nome, cam, sizeof cam)) remove(cam);
  }
  // A marca das notas e por CONTA (hash do usuario) — e o logout de verdade
  // limpa a sessao ANTES do esquecer (ajustes.c), entao o nome nao pode
  // mais ser calculado aqui: varre o que houver de farol-notas-* na pasta.
  if (S.dir[0] && (d = opendir(S.dir)) != NULL) {
    while ((de = readdir(d)) != NULL)
      if (!strncmp(de->d_name, "farol-notas-", 12)) {
        if (caminho(de->d_name, cam, sizeof cam)) remove(cam);
      }
    closedir(d);
  }
  // Legado da primeira versao, quando a marca era um nome fixo.
  if (caminho("farol-notas.txt", cam, sizeof cam)) remove(cam);
  if (caminho("farol-fichas.bin", cam, sizeof cam)) remove(cam);
  farolgosto_iniciar(&S.g, (uint16_t)S.perfil);
  tocarRecusaRev();
  farolficha_cache_iniciar(&S.fc);
  credLimpa();
  S.nPend = S.nObra = S.obraProx = S.nAli = 0;
  S.nPed = S.nTempChk = S.nOri = S.oriProx = 0;
  memset(&S.uso, 0, sizeof S.uso);
  memset(&S.usoAlvo, 0, sizeof S.usoAlvo);
  S.usoSujo = 0;
  S.cur = 0; S.curSeq = 0; S.curRest = 0; S.varDe = 0; S.varCur = 0;
  S.varSeq = 0; S.varrer = 1; S.varGer++; S.nVarId = 0;
  S.largadaVarrida = 0; S.rec = 1; S.estadoFalhou = 0;
  S.sujo = 0;
  S.fichaSujo = 0;
  S.esqGer++;                 // invalida gravacao/varredura/conferida em voo
  S.diaFrio = 0;
  S.recarrega = 0;
  if (S.trocando) { S.trocando = 0; S.pendTroca = 0; }
  S.mutGer++;
  DTRAVA();
}

// "ZERAR/APAGAR O GOSTO" (o ajuste do Farol, contrato da issue 45): apaga o
// modelo do PERFIL ATIVO — RAM e os dois arquivos dele no disco, para a
// proxima carga nao reviver o gosto velho — junto dos aneis (exibidos,
// origens) e do que estava pendente. O cache de fichas fica: e metadado do
// TMDB, nao gosto, e a LRU do aparelho nao e da conta. Diferente de
// farolsinal_esquecer, que e do logout e esvazia a CONTA inteira.
// farol_gosto_zerar chama DEPOIS de tirar as fileiras da tela, com a
// identidade ainda atual — a regravacao cairia no perfil novo invertendo
// a ordem (contrato, item 5).
void farolsinal_zerar_gosto(void) {
  char cam[1100], nome[64];
  if (gostoTravado()) return;
  if (!travaPronta()) { TRAVA(); garante_i(); }
  if (S.perfil >= 1 && S.perfil <= CONTA_PERFIL_MAX) {
    nomeGosto(S.perfil, nome, sizeof nome);
    if (caminho(nome, cam, sizeof cam)) remove(cam);
    nomeEstado(S.perfil, nome, sizeof nome);
    if (caminho(nome, cam, sizeof cam)) remove(cam);
    nomeMedida(S.perfil, nome, sizeof nome);
    if (caminho(nome, cam, sizeof cam)) remove(cam);
    nomeImportacao(S.perfil, nome, sizeof nome);
    if (caminho(nome, cam, sizeof cam)) remove(cam);
  }
  {
    nomeNotas(nome, sizeof nome);
    if (caminho(nome, cam, sizeof cam)) remove(cam);
  }
  farolgosto_iniciar(&S.g, (uint16_t)S.perfil);
  tocarRecusaRev();
  credLimpa();
  S.nPend = S.nObra = S.obraProx = S.nAli = 0;
  S.nPed = S.nTempChk = S.nOri = S.oriProx = 0;
  memset(&S.uso, 0, sizeof S.uso);
  memset(&S.usoAlvo, 0, sizeof S.usoAlvo);
  S.usoSujo = 0;
  S.cur = 0; S.curSeq = 0; S.curRest = 0; S.varDe = 0; S.varCur = 0;
  S.varSeq = 0; S.varrer = 1; S.varGer++; S.nVarId = 0;
  S.largadaVarrida = 0; S.rec = 1; S.estadoFalhou = 0;
  S.sujo = 0;                  // nada do modelo velho para gravar de volta
  S.esqGer++;                  // invalida gravacao/varredura/conferida em voo
  S.diaFrio = 0;
  S.recarrega = 0;
  if (S.trocando) { S.trocando = 0; S.pendTroca = 0; }
  S.mutGer++;
  DTRAVA();
}

// 1 enquanto houver trabalho de fundo pendente ou em curso — fatia de
// varredura, conferida, largada ou gravacao (teste/servico; correcao
// FAROL38C).
int farolsinal_teste_trabalho(void) {
  int r;
  TRAVA();
  garante_i();
  r = S.trocando || S.diaFrio || S.varrer || fioTrabOcup ||
      trabPendente(agoraS());
  DTRAVA();
  return r;
}

void farolsinal_teste_zera(void) {
  TRAVA();
  memset(&S.g, 0, sizeof S.g);
  tocarRecusaRev();
  S.perfil = 0; S.rec = 1; S.cur = 0; S.curSeq = 0;
  S.curRest = 0; S.varDe = 0; S.varCur = 0; S.varSeq = 0;
  S.varrer = 0; S.varGer++; S.nVarId = 0; S.largadaVarrida = 0;
  S.momentoBom = 1;
  credLimpa();
  S.nPend = S.nObra = S.obraProx = S.nAli = 0;
  S.nPed = S.nTempChk = S.nOri = S.oriProx = 0;
  memset(&S.uso, 0, sizeof S.uso);
  memset(&S.usoAlvo, 0, sizeof S.usoAlvo);
  S.usoSujo = 0;
  S.sujo = S.fichaSujo = S.estadoFalhou = 0; S.ultGrav = 0;
  S.trocando = S.pendTroca = S.diaFrio = S.recarrega = 0; S.esqGer++;
  fioMorre = 0;                          // "reboot" tambem do fio lento
  DTRAVA();
}

unsigned farolsinal_recusa_rev(void) {
  return __atomic_load_n(&recusaRev, __ATOMIC_ACQUIRE);
}

int farolsinal_recusado_imdb(const char *imdb) {
  uint32_t h;
  int r;
  if (!imdb || !imdb[0]) return 0;
  h = mapa_hash_titulo(imdb);
  if (!h || !prontoLeve()) return 0;
  r = farolgosto_recusado(&S.g, h);
  DTRAVA();
  return r;
}

uint16_t farolsinal_dia_atual(void) {
  return (uint16_t)diaDe(agoraS());
}

void farolsinal_registrar_nome(int dim, int32_t id, const char *nome) {
  if (!id || !nome || !nome[0]) return;
  TRAVA();
  regNomeLocked(dim, id, nome);
  DTRAVA();
}

static int buscarNomeLocked(int dim, int32_t id, char *dst, size_t cap) {
  int i, ok = 0;
  if (!dst || !cap) return 0;
  dst[0] = 0;
  if (!id) return 0;
  TRAVA();
  for (i = 0; i < nNomeT; i++) {
    if (nomeT[i].dim == dim && nomeT[i].id == id && nomeT[i].nome[0]) {
      snprintf(dst, cap, "%s", nomeT[i].nome);
      ok = 1;
      break;
    }
  }
  DTRAVA();
  return ok;
}

int farolsinal_pessoa_nome(int32_t id, char *dst, size_t cap) {
  return buscarNomeLocked(FG_DIM_PESSOA, id, dst, cap);
}

int farolsinal_tema_nome(int32_t id, char *dst, size_t cap) {
  return buscarNomeLocked(FG_DIM_TEMA, id, dst, cap);
}
