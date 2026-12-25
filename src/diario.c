// O DIARIO. Contrato em diario.h; resumo para as outras frentes em
// docs/plans/social-pessoal/API-diario.md.
//
// MEMORIA: por perfil carregado, um vetor compacto de entradas (Ent, ~48 B),
// ordenado por `quando`, e uma tabela de titulos (Tit) com o id e o agregado,
// achada por hash. 5 mil entradas ~ 240 KB; o teto de 20 mil ~ 1 MB, e so
// perfis CONSULTADOS ficam carregados.
//
// DEPENDENCIAS DE PROPOSITO MINIMAS: dados_* (disco), perfis_ativo() e jsw
// (exportacao). As fontes moram em diariofontes.c e o cofre em diarionuvem.c.
#include "diario.h"
#include "dados.h"
#include "jsw.h"
#include "perfis.h"
#include "sha256.h"
#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define NPERFIS (CONTA_PERFIL_MAX + 1)   // 1..8; o 0 nao e usado
#define EV_MAX  64
#define OUV_MAX 8
#define GRAVAR_FOLGA_S 2

// Bit so de memoria: entrada mudou e ainda nao subiu ao cofre.
#define F_NUVEM 0x8000
#define ADICIONAR_SEM_DESTINO (-2)   // interno: destino incerto/cheio, nao entrada invalida

// Particao de memoria/disco: entradas criadas enquanto o principal esta ilegivel
// ficam na lateral. As duas particoes sao disjuntas; nunca ha copia espelho.
#define FONTE_PRINCIPAL 0
#define FONTE_LATERAL   1

typedef struct {
  long long quando;
  int  tit;
  int  seg, cor, dormiuSeg, durSeg;
  short t, e, hora;
  unsigned short flags, tags;
  unsigned char nota, com, origem;
  unsigned char fonte;             // FONTE_*; nao entra no formato textual
} Ent;

typedef struct {
  char id[DIARIO_ID_MAX];
  char tipo;
  int  tmdb;
  // agregado (recalculado quando `agSujo`)
  int  vezes, episodios, seg;
  long long primeiro, ultimo, notaQuando;
  unsigned char nota;
  unsigned short flags;
} Tit;

typedef struct {
  char id[DIARIO_ID_MAX];
  short t, e;
  long long quando;
  unsigned char subir;  // 1 = remocao a propagar na nuvem; 0 = guarda local
                        // (apagada com a nuvem desligada — nunca sobe depois,
                        // para nao derrubar na conta o que outro aparelho tem)
} DelEnt;

typedef struct {
  int carregado;
  Ent *ent; int n, cap;
  Tit *tit; int nTit, capTit;
  int *hash; int capHash;          // indice em tit, -1 vazio
  DelEnt *del; int nDel, capDel, delSujo;
  int agSujo;
  int sujo; long long sujoDesde;
  int bloqueado;                   // arquivo incerto/corrompido: nunca sobrescrever
  int novoBloqueado;               // lateral incerta: preservar sem regravar
  int temNovo;                     // lateral existe e precisa ser regravada mesmo vazia
  int dedupePend;                  // gemea lateral so pode sair depois do principal confirmar
  unsigned geracao;
  int nuvem;                       // DIARIO_NUVEM_*
  int consentPendente;             // DIARIO_PEND_*
} Loja;

static int fonteBloqueada(const Loja *L, const Ent *x) {
  if (!L || !x) return 1;
  return x->fonte == FONTE_LATERAL ? L->novoBloqueado : L->bloqueado;
}

typedef struct { int perfil, ev, temE; DiarioEntrada e; } Evento;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t delArqTrava = PTHREAD_MUTEX_INITIALIZER;
static Loja lojas[NPERFIS];
static Evento fila[EV_MAX];
static int nFila;
static int recarregarPend[NPERFIS];
static struct { DiarioOuvinte fn; void *ctx; } ouv[OUV_MAX];
static int nuvemLida;
static pthread_t flushThread;
static int flushStarted;
static _Atomic int flushBusy;
static _Atomic unsigned donoGeracao;

static void esperarFlush(void) {
  if (flushStarted) { pthread_join(flushThread, NULL); flushStarted = 0; }
}

unsigned diario_dono_geracao(void) { return donoGeracao; }
static unsigned donoHash;       // cursor/cofre legados; 0 = sem conta
unsigned diario_dono_hash(void) { return donoHash; }

// sessao_usuario() vem de sub[80] em sessao.c. A identidade gravada no
// cabecalho e o sub inteiro em hexadecimal; o nome do arquivo usa SHA-256 do
// mesmo sub so para caber no sistema de arquivos. Se o conteudo lido nao prova
// exatamente a mesma identidade, ele nao e atribuido nem sobrescrito.
#define DIARIO_DONO_MAX 79
#define DIARIO_DONO_HEX_MAX (DIARIO_DONO_MAX * 2)
static int donoValido = 1;
static char donoTextoHex[DIARIO_DONO_HEX_MAX + 1];
// SHA-256 da cadeia vazia: identidade local sem conta.
static char donoArquivoHex[65] = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";

long long diario_relogio_teste;     // != 0 congela o relogio (testes)
static long long agora(void) {
  return diario_relogio_teste ? diario_relogio_teste : (long long)time(NULL);
}

static int perfilReal(int p) {
  if (p <= 0) p = perfis_ativo();
  if (p < 1 || p >= NPERFIS) p = 1;
  return p;
}

// ------------------------------------------------------------------ puro

void diario_separar_id(const char *src, char *id, size_t tam, int *t, int *e) {
  const char *c;
  size_t n;
  int a = 0, b = 0;
  if (!src) src = "";
  // "tt123:2:5" ou "kitsu:123:1:4" — o id do titulo e tudo antes dos dois
  // ULTIMOS ":numero" (so se ambos forem numeros).
  c = strrchr(src, ':');
  n = strlen(src);
  if (c && c > src) {
    const char *d = c - 1;
    while (d > src && *d != ':') d--;
    if (*d == ':' && d > src) {
      char *f1, *f2;
      long x = strtol(d + 1, &f1, 10), y = strtol(c + 1, &f2, 10);
      if (f1 == c && *f2 == 0 && f1 != d + 1 && f2 != c + 1) {
        a = (int)x; b = (int)y; n = (size_t)(d - src);
      }
    }
  }
  if (tam) {
    if (n >= tam) n = tam - 1;
    memcpy(id, src, n); id[n] = 0;
  }
  if (t) *t = a;
  if (e) *e = b;
}

int diario_regra_confianca(char o) {
  switch (o) {
    case DIARIO_ORIG_PLAYER: return 5;
    case DIARIO_ORIG_TRAKT:
    case DIARIO_ORIG_SIMKL: return 4;
    case DIARIO_ORIG_CONTA: return 3;
    case DIARIO_ORIG_LETTERBOXD: return 2;
    case DIARIO_ORIG_MANUAL: return 1;
  }
  return 0;
}

int diario_regra_mesma_vez(const DiarioEntrada *a, const DiarioEntrada *b) {
  long long d;
  if (!a || !b || strcmp(a->id, b->id) || a->temporada != b->temporada ||
      a->episodio != b->episodio) return 0;
  d = a->quando - b->quando;
  if (d < 0) d = -d;
  return d < DIARIO_JANELA_S;
}

int diario_nota_da_reacao(int r) {
  return r == 1 ? 8 : r == 0 ? 5 : r == -1 ? 2 : 0;
}

static int diario_id_linha_valido(const char *id) {
  size_t i, n;
  if (!id || !id[0]) return 0;
  n = strlen(id);
  if (n >= DIARIO_ID_MAX) return 0;
  for (i = 0; i < n; i++)
    if ((unsigned char)id[i] < 32 || (unsigned char)id[i] == 127) return 0;
  return 1;
}

size_t diario_linha(const DiarioEntrada *e, char *dst, size_t tam) {
  int n;
  if (!e || !diario_id_linha_valido(e->id)) return 0;
  n = snprintf(dst, tam, "%s\t%c\t%c\t%d\t%d\t%lld\t%d\t%d\t%u\t%u\t%u\t%u\t%d\t%06x\t%d\t%d\n",
                   e->id, e->tipo ? e->tipo : DIARIO_FILME, e->origem ? e->origem : DIARIO_ORIG_MANUAL,
                   e->temporada, e->episodio, e->quando, e->seg, e->hora,
                   (unsigned)e->nota10, (unsigned)e->comPerfis,
                   (unsigned)e->flags, (unsigned)e->tags, e->tmdb,
                   e->cor & 0xffffffu, e->dormiuSeg, e->durSeg);
  return (n > 0 && (size_t)n < tam) ? (size_t)n : 0;
}

static int campoDecimal(const char *s, size_t n, long long *out) {
  unsigned long long v = 0, lim = 9223372036854775807ULL;
  int neg = 0;
  size_t i = 0;
  if (!n || !out) return 0;
  if (s[0] == '-') {
    neg = 1; i = 1; lim++;
    if (i == n) return 0;
  }
  if (n - i > 19) return 0;
  for (; i < n; i++) {
    unsigned d;
    if (s[i] < '0' || s[i] > '9') return 0;
    d = (unsigned)(s[i] - '0');
    if (v > (lim - d) / 10) return 0;
    v = v * 10 + d;
  }
  if (neg) {
    if (v == lim) *out = (-9223372036854775807LL - 1);
    else *out = -(long long)v;
  } else *out = (long long)v;
  return 1;
}

static int campoHexa(const char *s, size_t n, unsigned *out) {
  unsigned v = 0;
  size_t i;
  if (!n || n > 8 || !out) return 0;
  for (i = 0; i < n; i++) {
    unsigned d;
    if (s[i] >= '0' && s[i] <= '9') d = (unsigned)(s[i] - '0');
    else if (s[i] >= 'a' && s[i] <= 'f') d = (unsigned)(s[i] - 'a' + 10);
    else if (s[i] >= 'A' && s[i] <= 'F') d = (unsigned)(s[i] - 'A' + 10);
    else return 0;
    v = (v << 4) | d;
  }
  *out = v;
  return 1;
}

// Leitor estrito do formato proprio: exatamente 16 campos TAB, sem lixo no
// fim, sem espaco/sinal escondido nos numericos e sem id com controle. O
// escritor nunca emite outra coisa; aceitar menos do que isso transformava
// corrupcao parcial em entrada "valida".
int diario_ler_linha(const char *s, DiarioEntrada *e) {
  const char *campo[16], *cur, *tab;
  size_t len[16];
  long long v[13];
  unsigned cor;
  int i, j;
  memset(e, 0, sizeof *e);
  if (!s || *s == '#' || *s == '\n' || !*s) return 0;
  cur = s;
  for (i = 0; i < 15; i++) {
    tab = strchr(cur, '\t');
    if (!tab) return 0;
    campo[i] = cur; len[i] = (size_t)(tab - cur);
    cur = tab + 1;
  }
  if (strchr(cur, '\t')) return 0;
  campo[15] = cur; len[15] = strlen(cur);
  // diario_linha termina com LF; dentro do arquivo esse LF e cortado antes do
  // parser. Aceita so esse LF final, nunca espaco, CR ou lixo depois dos campos.
  if (len[15] && campo[15][len[15] - 1] == '\n') len[15]--;
  if (!len[0] || len[0] >= DIARIO_ID_MAX) return 0;
  for (i = 0; i < (int)len[0]; i++)
    if ((unsigned char)campo[0][i] < 32 || (unsigned char)campo[0][i] == 127) return 0;
  if (len[1] != 1 || len[2] != 1) return 0;
  if (campo[1][0] != DIARIO_FILME && campo[1][0] != DIARIO_SERIE) return 0;
  if (!diario_regra_confianca(campo[2][0])) return 0;
  // Campos numericos decimais: T, E, quando, seg, hora, nota, comum, flags,
  // tags, tmdb, dormiu e duracao. O campo 13 e a cor hexadecimal.
  for (i = 0, j = 0; i < 16; i++) {
    if (i < 3 || i == 13) continue;
    if (!campoDecimal(campo[i], len[i], &v[j++])) return 0;
  }
  if (!campoHexa(campo[13], len[13], &cor)) return 0;
  if (v[2] < 0 || v[5] < 0 || v[5] > 10) return 0;
  memcpy(e->id, campo[0], len[0]); e->id[len[0]] = 0;
  e->tipo = campo[1][0]; e->origem = campo[2][0];
  e->temporada = (short)v[0]; e->episodio = (short)v[1];
  e->quando = v[2]; e->seg = v[3] < 0 ? 0 : (int)v[3];
  e->hora = (short)(v[4] < -1 || v[4] > 167 ? -1 : v[4]);
  e->nota10 = (unsigned char)v[5]; e->comPerfis = (unsigned char)v[6];
  e->flags = (unsigned short)v[7]; e->tags = (unsigned short)v[8];
  e->tmdb = (int)v[9]; e->cor = cor & 16777215u;
  e->dormiuSeg = (int)v[10]; e->durSeg = (int)v[11];
  return 1;
}

typedef struct {
  char *p, *fim;
  int erro;
} CsvLinha;

static void csvByte(CsvLinha *l, char c) {
  if (l->p < l->fim) *l->p++ = c;
  else l->erro = 1;
}

static int csvFormula(const char *s) {
  // Planilhas podem ignorar espacos e controles antes da formula.
  for (; *s && ((unsigned char)*s <= ' ' || *s == '\x7f'); s++) {
    if (strchr("\t\r\n", *s)) return 1;
  }
  return *s && strchr("=+-@", *s) != NULL;
}

static void csvCampo(CsvLinha *l, const char *s, int textoLivre) {
  int aspas, prefixo;
  if (!s) return;
  aspas = strpbrk(s, ",\"\n\r") != NULL;
  prefixo = textoLivre && csvFormula(s);
  if (aspas) csvByte(l, '"');
  if (prefixo) csvByte(l, '\'');
  for (; *s && !l->erro; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"') csvByte(l, '"');
    if ((c < ' ' && c != '\r' && c != '\n') || c == 0x7f) c = ' ';
    csvByte(l, (char)c);
  }
  if (aspas) csvByte(l, '"');
}

static int idNumerico(const char *s) {
  return *s && s[strspn(s, "0123456789")] == 0;
}

static int idImdb(const char *id) {
  return id[0] == 't' && id[1] == 't' && idNumerico(id + 2);
}

static void idExportacao(const DiarioEntrada *e, char id[DIARIO_ID_MAX + 1]) {
  memcpy(id, e->id, DIARIO_ID_MAX);
  id[DIARIO_ID_MAX] = 0;
}

static int dataExportacao(long long quando, int utc, char *dst, size_t tam) {
  time_t q = (time_t)quando;
  struct tm t;
  if (quando <= 0 || (long long)q != quando) return 0;
  if (!(utc ? gmtime_r(&q, &t) : localtime_r(&q, &t))) return 0;
  if (t.tm_year > 8099) return 0;
  return strftime(dst, tam, utc ? "%Y-%m-%dT%H:%M:%SZ" : "%Y-%m-%d", &t) != 0;
}

// Formato do importador do Letterboxd (letterboxd.com/about/importing-data):
// imdbID e tmdbID casam o filme sem depender do titulo.
size_t diario_csv_letterboxd(const DiarioEntrada *e, const char *titulo, int ano,
                             int cabecalho, char *dst, size_t tam) {
  CsvLinha l;
  char tmp[64], tags[256], id[DIARIO_ID_MAX + 1];
  int i, n = 0;
  static const char *nomeTag[DIARIO_TAG_N] = {
    "visual", "soundtrack", "acting", "screenplay", "ending", "slow pace",
    "cried", "laughed a lot", "scary", "want to rewatch", "overrated", "underrated" };
  if (!dst || !tam) return 0;
  if (cabecalho) {
    n = snprintf(dst, tam, "Title,Year,imdbID,tmdbID,WatchedDate,Rating10,Rewatch,Tags\n");
    if (n < 0 || (size_t)n >= tam) return 0;
    if (!e) return (size_t)n;
  }
  if (!e) return 0;
  l = (CsvLinha){dst + n, dst + tam - 1, 0};
  csvCampo(&l, titulo, 1);
  csvByte(&l, ',');
  if (ano > 0) { snprintf(tmp, sizeof tmp, "%d", ano); csvCampo(&l, tmp, 0); }
  csvByte(&l, ',');
  idExportacao(e, id);
  if (idImdb(id)) csvCampo(&l, id, 0);
  csvByte(&l, ',');
  if (e->tmdb > 0) { snprintf(tmp, sizeof tmp, "%d", e->tmdb); csvCampo(&l, tmp, 0); }
  else if (!strncmp(id, "tmdb:", 5) && idNumerico(id + 5)) csvCampo(&l, id + 5, 0);
  csvByte(&l, ',');
  if (dataExportacao(e->quando, 0, tmp, sizeof tmp)) csvCampo(&l, tmp, 0);
  csvByte(&l, ',');
  if (e->nota10 && e->nota10 <= 10) {
    snprintf(tmp, sizeof tmp, "%u", (unsigned)e->nota10);
    csvCampo(&l, tmp, 0);
  }
  csvByte(&l, ',');
  csvCampo(&l, (e->flags & DIARIO_F_REVER) ? "true" : "false", 0);
  csvByte(&l, ',');
  tags[0] = 0;
  for (i = 0; i < DIARIO_TAG_N; i++) if (e->tags & (1u << i)) {
    size_t l = strlen(tags);
    snprintf(tags + l, sizeof tags - l, "%s%s", l ? ", " : "", nomeTag[i]);
  }
  csvCampo(&l, tags, 0);
  csvByte(&l, '\n');
  *l.p = 0;
  return l.erro ? 0 : (size_t)(l.p - dst);
}

static int exportarArquivo(const char *destino, const void *lote, size_t n,
                           int (*gravar)(FILE *, const void *, size_t)) {
  static const char padrao[] = ".nuvio-diario.XXXXXX";
  const char *barra;
  size_t dir;
  char *tmp;
  int fd, ok = 0;
  FILE *f = NULL;
  if (!destino || !*destino || (n && !lote)) return 0;
  barra = strrchr(destino, '/');
  dir = barra ? (size_t)(barra - destino) + 1 : 0;
  if (dir > SIZE_MAX - sizeof padrao) return 0;
  tmp = malloc(dir + sizeof padrao);
  if (!tmp) return 0;
  memcpy(tmp, destino, dir);
  memcpy(tmp + dir, padrao, sizeof padrao);
  fd = mkstemp(tmp);
  if (fd >= 0) {
    if (fchmod(fd, 0600) == 0) f = fdopen(fd, "wb");
    if (f) {
      ok = gravar(f, lote, n) && fflush(f) == 0 && fsync(fd) == 0;
      if (fclose(f) != 0) ok = 0;
      if (ok) ok = rename(tmp, destino) == 0;
    } else {
      close(fd);
    }
    if (!ok) unlink(tmp);
  }
  free(tmp);
  return ok;
}

static int csvComReview(FILE *f, char *buf, size_t tam, size_t linha,
                        const char *review, int cabecalho) {
  CsvLinha l;
  if (!linha) return 0;
  // Troca o LF da API de linha pela coluna Review e o CRLF do arquivo.
  l = (CsvLinha){buf + linha - 1, buf + tam - 1, 0};
  csvByte(&l, ',');
  csvCampo(&l, cabecalho ? "Review" : review, !cabecalho);
  csvByte(&l, '\r');
  csvByte(&l, '\n');
  linha = (size_t)(l.p - buf);
  return !l.erro && fwrite(buf, 1, linha, f) == linha;
}

static int gravarCsv(FILE *f, const void *lote, size_t n) {
  const DiarioLinhaExportacao *v = lote;
  char cabecalho[96], *buf = NULL;
  size_t cap = 0;
  size_t linha = diario_csv_letterboxd(NULL, NULL, 0, 1, cabecalho, sizeof cabecalho);
  int ok = csvComReview(f, cabecalho, sizeof cabecalho, linha, NULL, 1);
  for (size_t i = 0; ok && i < n; i++) {
    const DiarioLinhaExportacao *item = &v[i];
    size_t titulo, review, tam;
    if (item->entrada.tipo == DIARIO_SERIE || item->entrada.flags & DIARIO_F_PARCIAL) continue;
    titulo = item->titulo ? strlen(item->titulo) : 0;
    review = item->review ? strlen(item->review) : 0;
    // Ate dois bytes por byte de texto (aspas dobradas), mais campos fixos.
    if (titulo > (SIZE_MAX - 512) / 2 || review > (SIZE_MAX - 512) / 2 - titulo) {
      ok = 0;
      break;
    }
    tam = 512 + 2 * (titulo + review);
    if (tam > cap) {
      char *novo = realloc(buf, tam);
      if (!novo) { ok = 0; break; }
      buf = novo;
      cap = tam;
    }
    linha = diario_csv_letterboxd(&item->entrada, item->titulo, item->ano, 0, buf, cap);
    ok = csvComReview(f, buf, cap, linha, item->review, 0);
  }
  free(buf);
  return ok;
}

int diario_exportar_csv(const char *destino, const DiarioLinhaExportacao *lote, size_t n) {
  return exportarArquivo(destino, lote, n, gravarCsv);
}

static const char *idSimkl(const char *id, const char **valor, int *anime) {
  static const struct { const char *nome; int anime; } campos[] = {
    {"tmdb", 0}, {"tvdb", 0}, {"simkl", 0},
    {"mal", 1}, {"anidb", 1}, {"anilist", 1}, {"kitsu", 1}
  };
  const char *dois = strchr(id, ':');
  if (!dois || !idNumerico(dois + 1)) return NULL;
  for (size_t i = 0; i < sizeof campos / sizeof *campos; i++) {
    size_t tam = strlen(campos[i].nome);
    if ((size_t)(dois - id) != tam || memcmp(campos[i].nome, id, tam)) continue;
    *valor = dois + 1;
    *anime = campos[i].anime;
    return campos[i].nome;
  }
  return NULL;
}

enum { SIMKL_FILME, SIMKL_SERIE, SIMKL_ANIME };

static void jsonSimklEntrada(Jsw *w, const DiarioEntrada *e, int categoria) {
  char id[DIARIO_ID_MAX + 1], data[32], tmdb[32];
  const char *chave, *valor = NULL;
  long long simkl = 0;
  int anime = 0;
  int filme = e->tipo == DIARIO_FILME || !e->tipo;
  if (e->flags & DIARIO_F_PARCIAL || (!filme && e->tipo != DIARIO_SERIE)) return;
  if (e->temporada < 0 || e->episodio < 0) return;
  idExportacao(e, id);
  chave = idSimkl(id, &valor, &anime);
  if (categoria != (anime ? SIMKL_ANIME : filme ? SIMKL_FILME : SIMKL_SERIE)) return;
  if (idImdb(id)) { chave = "imdb"; valor = id; }
  if (chave && !strcmp(chave, "simkl")) {
    errno = 0;
    simkl = strtoll(valor, NULL, 10);
    chave = NULL;
    if (errno == ERANGE || simkl < 1) simkl = 0;
  }
  if (!chave && !simkl && e->tmdb <= 0) return;

  jsw_obj_ini(w);
  jsw_chave(w, "ids");
  jsw_obj_ini(w);
  if (chave) {
    errno = 0;
    long long idNumericoValor = strtoll(valor, NULL, 10);
    if (errno == 0 && idNumericoValor > 0 &&
        strcmp(chave, "imdb") != 0) jsw_ci(w, chave, idNumericoValor);
    else jsw_cs(w, chave, valor);
  }
  if (simkl) jsw_ci(w, "simkl", simkl);
  if (e->tmdb > 0 && (!chave || strcmp(chave, "tmdb"))) {
    (void)tmdb;
    jsw_ci(w, "tmdb", e->tmdb);
  }
  jsw_obj_fim(w);
  if (e->nota10 && e->nota10 <= 10) jsw_ci(w, "rating", e->nota10);
  if (e->flags & DIARIO_F_REVER) jsw_cb(w, "is_rewatch", 1);
  int temData = dataExportacao(e->quando, 1, data, sizeof data);
  if (!filme && (e->temporada || e->episodio)) {
    jsw_chave(w, "seasons");
    jsw_arr_ini(w);
    jsw_obj_ini(w);
    jsw_ci(w, "number", e->temporada);
    if (e->episodio) {
      jsw_chave(w, "episodes");
      jsw_arr_ini(w);
      jsw_obj_ini(w);
      jsw_ci(w, "number", e->episodio);
      if (temData) jsw_cs(w, "watched_at", data);
      jsw_obj_fim(w);
      jsw_arr_fim(w);
    }
    jsw_obj_fim(w);
    jsw_arr_fim(w);
    if (!e->episodio && temData) jsw_cs(w, "watched_at", data);
  } else {
    if (!filme || anime) jsw_cs(w, "status", "completed");
    if (temData) jsw_cs(w, "watched_at", data);
  }
  jsw_obj_fim(w);
}

static void jsonBackupEntrada(Jsw *w, const DiarioEntrada *e) {
  char id[DIARIO_ID_MAX + 1], tipo[] = {e->tipo, 0}, origem[] = {e->origem, 0};
  idExportacao(e, id);
  // Lista fechada de campos do DiarioEntrada. Sem acesso a dados da conta,
  // sessao, fontes ou configuracoes. A marca interna de sync fica na loja.
  jsw_obj_ini(w);
  jsw_cs(w, "id", id);
  jsw_cs(w, "tipo", tipo);
  jsw_cs(w, "origem", origem);
  jsw_ci(w, "temporada", e->temporada);
  jsw_ci(w, "episodio", e->episodio);
  jsw_ci(w, "quando", e->quando);
  jsw_ci(w, "seg", e->seg);
  jsw_ci(w, "hora", e->hora);
  jsw_ci(w, "nota10", e->nota10);
  jsw_ci(w, "comPerfis", e->comPerfis);
  jsw_ci(w, "flags", e->flags & ~F_NUVEM);
  jsw_ci(w, "tags", e->tags);
  jsw_ci(w, "tmdb", e->tmdb);
  jsw_ci(w, "cor", e->cor);
  jsw_ci(w, "dormiuSeg", e->dormiuSeg);
  jsw_ci(w, "durSeg", e->durSeg);
  jsw_obj_fim(w);
}

static int gravarJson(FILE *f, const void *lote, size_t n) {
  static const char *const categorias[] = { [SIMKL_FILME] = "movies",
    [SIMKL_SERIE] = "shows", [SIMKL_ANIME] = "anime" };
  const DiarioEntrada *v = lote;
  Jsw w;
  int ok;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  for (size_t c = 0; c < sizeof categorias / sizeof *categorias; c++) {
    jsw_chave(&w, categorias[c]);
    jsw_arr_ini(&w);
    for (size_t i = 0; i < n && !w.erro; i++) jsonSimklEntrada(&w, &v[i], (int)c);
    jsw_arr_fim(&w);
  }
  jsw_chave(&w, "nuvio_diario");
  jsw_obj_ini(&w);
  jsw_ci(&w, "version", 1);
  jsw_chave(&w, "entries");
  jsw_arr_ini(&w);
  for (size_t i = 0; i < n && !w.erro; i++) jsonBackupEntrada(&w, &v[i]);
  jsw_arr_fim(&w);
  jsw_obj_fim(&w);
  jsw_obj_fim(&w);
  ok = jsw_texto_final(&w) && fwrite(w.p, 1, w.n, f) == w.n;
  jsw_livre(&w);
  return ok;
}

int diario_exportar_json(const char *destino, const DiarioEntrada *lote, size_t n) {
  return exportarArquivo(destino, lote, n, gravarJson);
}

// --------------------------------------------------------------- interno

static unsigned hashStr(const char *s) {
  unsigned h = 2166136261u;
  for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  return h;
}

static int identidadeDono(const char *conta, char textoHex[DIARIO_DONO_HEX_MAX + 1],
                          char arquivoHex[65], unsigned *hash32) {
  static const char H[] = "0123456789abcdef";
  const unsigned char *u = (const unsigned char *)(conta ? conta : "");
  size_t i, n = strlen((const char *)u);
  Sha sh;
  unsigned char resumo[32];
  if (n > DIARIO_DONO_MAX) return 0;
  for (i = 0; i < n; i++) {
    textoHex[i * 2] = H[u[i] >> 4];
    textoHex[i * 2 + 1] = H[u[i] & 15];
  }
  textoHex[n * 2] = 0;
  sha_ini(&sh);
  sha_add(&sh, u, (unsigned long)n);
  sha_fim(&sh, resumo);
  hex(resumo, 32, arquivoHex);
  if (hash32) *hash32 = n ? hashStr((const char *)u) : 0;
  return 1;
}

static void refazerHash(Loja *L) {
  int cap = 64, i;
  while (cap < L->nTit * 2 + 2) cap *= 2;
  if (cap != L->capHash) {
    int *h = realloc(L->hash, sizeof(int) * (size_t)cap);
    if (!h) return;
    L->hash = h; L->capHash = cap;
  }
  for (i = 0; i < L->capHash; i++) L->hash[i] = -1;
  for (i = 0; i < L->nTit; i++) {
    unsigned k = hashStr(L->tit[i].id) & (unsigned)(L->capHash - 1);
    while (L->hash[k] >= 0) k = (k + 1) & (unsigned)(L->capHash - 1);
    L->hash[k] = i;
  }
}

static int acharTit(const Loja *L, const char *id) {
  unsigned k;
  if (!L->capHash || !id) return -1;
  k = hashStr(id) & (unsigned)(L->capHash - 1);
  while (L->hash[k] >= 0) {
    if (!strcmp(L->tit[L->hash[k]].id, id)) return L->hash[k];
    k = (k + 1) & (unsigned)(L->capHash - 1);
  }
  return -1;
}

static int criarTit(Loja *L, const char *id, char tipo) {
  int i = acharTit(L, id);
  if (i >= 0) return i;
  if (L->nTit == L->capTit) {
    int cap = L->capTit ? L->capTit * 2 : 64;
    Tit *t = realloc(L->tit, sizeof(Tit) * (size_t)cap);
    if (!t) return -1;
    L->tit = t; L->capTit = cap;
  }
  i = L->nTit++;
  memset(&L->tit[i], 0, sizeof L->tit[i]);
  snprintf(L->tit[i].id, sizeof L->tit[i].id, "%s", id);
  L->tit[i].tipo = tipo ? tipo : DIARIO_FILME;
  if (L->nTit * 2 + 2 > L->capHash) refazerHash(L);
  else {
    unsigned k = hashStr(id) & (unsigned)(L->capHash - 1);
    while (L->hash[k] >= 0) k = (k + 1) & (unsigned)(L->capHash - 1);
    L->hash[k] = i;
  }
  return i;
}

static void paraPublica(const Loja *L, const Ent *s, DiarioEntrada *d) {
  const Tit *t = &L->tit[s->tit];
  memset(d, 0, sizeof *d);
  memcpy(d->id, t->id, sizeof d->id);
  d->tipo = t->tipo; d->origem = (char)s->origem;
  d->temporada = s->t; d->episodio = s->e;
  d->quando = s->quando; d->seg = s->seg; d->hora = s->hora;
  d->nota10 = s->nota; d->comPerfis = s->com;
  d->flags = (unsigned short)(s->flags & 0x7fff); d->tags = s->tags;
  d->tmdb = t->tmdb; d->cor = (unsigned)s->cor; d->dormiuSeg = s->dormiuSeg; d->durSeg = s->durSeg;
}

static void enfileirar(int perfil, int ev, const Loja *L, const Ent *s) {
  if (nFila >= EV_MAX || !s) { recarregarPend[perfil] = 1; return; }
  fila[nFila].perfil = perfil; fila[nFila].ev = ev; fila[nFila].temE = 1;
  paraPublica(L, s, &fila[nFila].e);
  nFila++;
}

static void mudou(Loja *L) {
  L->geracao++;
  L->agSujo = 1;
  if (!L->sujo) { L->sujo = 1; L->sujoDesde = agora(); }
}

static int cmpEnt(const void *a, const void *b) {
  const Ent *x = a, *y = b;
  return x->quando < y->quando ? -1 : x->quando > y->quando;
}

// Recalcula os agregados de todos os titulos. O(n). Entrada PARCIAL (sono antes
// do fim) nao e uma vez vista: fica no diario, mas nao conta.
static void recalcular(Loja *L) {
  int i;
  if (!L->agSujo) return;
  for (i = 0; i < L->nTit; i++) {
    Tit *t = &L->tit[i];
    t->vezes = t->episodios = t->seg = 0; t->primeiro = t->ultimo = t->notaQuando = 0;
    t->nota = 0; t->flags = 0;
  }
  for (i = 0; i < L->n; i++) {
    Ent *e = &L->ent[i];
    Tit *t = &L->tit[e->tit];
    t->seg += e->seg;
    t->flags |= (unsigned short)(e->flags & 0x7fff);
    if (e->nota && e->quando >= t->notaQuando) { t->nota = e->nota; t->notaQuando = e->quando; }
    if (e->flags & DIARIO_F_PARCIAL) continue;
    t->vezes++;
    if (!(e->flags & DIARIO_F_REVER) && (e->t || e->e)) t->episodios++;
    if (!t->primeiro || e->quando < t->primeiro) t->primeiro = e->quando;
    if (e->quando > t->ultimo) t->ultimo = e->quando;
  }
  L->agSujo = 0;
}

static void reverGrupo(Loja *L, int de, char *feito, int marcarNuvem) {
  int j, primeira = 1;
  const Ent *a = &L->ent[de];
  int tit = a->tit, t = a->t, e = a->e;
  for (j = de; j < L->n; j++) {
    Ent *x = &L->ent[j];
    unsigned short antes;
    if (x->tit != tit || x->t != t || x->e != e) continue;
    if (feito) feito[j] = 1;
    antes = x->flags;
    if (x->flags & DIARIO_F_PARCIAL) x->flags &= (unsigned short)~DIARIO_F_REVER;
    else if (primeira) { x->flags &= (unsigned short)~DIARIO_F_REVER; primeira = 0; }
    else x->flags |= DIARIO_F_REVER;
    if (marcarNuvem && x->flags != antes) x->flags |= F_NUVEM;
  }
}

// REVER: dentro de cada (tit,t,e), so a primeira vez completa nao e rever.
static void recalcularReverCfg(Loja *L, int tit, int t, int e, int marcarNuvem) {
  int i;
  for (i = 0; i < L->n; i++)
    if (L->ent[i].tit == tit && L->ent[i].t == t && L->ent[i].e == e) {
      reverGrupo(L, i, NULL, marcarNuvem);
      return;
    }
}

static void recalcularRever(Loja *L, int tit, int t, int e) {
  recalcularReverCfg(L, tit, t, e, 1);
}

static const Loja *ordLoja;   // so durante o qsort, com a trava
static int cmpGrupo(const void *a, const void *b) {
  const Ent *x = &ordLoja->ent[*(const int *)a], *y = &ordLoja->ent[*(const int *)b];
  if (x->tit != y->tit) return x->tit < y->tit ? -1 : 1;
  if (x->t != y->t) return x->t < y->t ? -1 : 1;
  if (x->e != y->e) return x->e < y->e ? -1 : 1;
  if (x->quando != y->quando) return x->quando < y->quando ? -1 : 1;
  return *(const int *)a - *(const int *)b;
}

// O mesmo para todos os grupos, O(n log n): usado depois de um lote.
static void recalcularReverTudo(Loja *L, int marcarNuvem) {
  int i, *ord = malloc(sizeof(int) * ((size_t)L->n + 1)), primeira = 1;
  if (!ord) return;
  for (i = 0; i < L->n; i++) ord[i] = i;
  ordLoja = L;
  qsort(ord, (size_t)L->n, sizeof(int), cmpGrupo);
  for (i = 0; i < L->n; i++) {
    Ent *x = &L->ent[ord[i]];
    unsigned short antes = x->flags;
    if (i > 0) {
      const Ent *a = &L->ent[ord[i - 1]];
      if (a->tit != x->tit || a->t != x->t || a->e != x->e) primeira = 1;
    }
    if (x->flags & DIARIO_F_PARCIAL) x->flags &= (unsigned short)~DIARIO_F_REVER;
    else if (primeira) { x->flags &= (unsigned short)~DIARIO_F_REVER; primeira = 0; }
    else x->flags |= DIARIO_F_REVER;
    if (marcarNuvem && x->flags != antes) x->flags |= F_NUVEM;
  }
  free(ord);
}

static unsigned hashStr(const char *s);
static void pendEsquecer(void);
void diario_dono(const char *conta) {
  char textoHex[DIARIO_DONO_HEX_MAX + 1] = "";
  char arquivoHex[65] = "";
  unsigned h = 0;
  int valido = identidadeDono(conta, textoHex, arquivoHex, &h);
  int mudou;

  pthread_mutex_lock(&trava);
  mudou = valido != donoValido || strcmp(textoHex, donoTextoHex) != 0;
  pthread_mutex_unlock(&trava);
  if (!mudou) return;
  esperarFlush();

  pthread_mutex_lock(&trava);
  if (valido != donoValido || strcmp(textoHex, donoTextoHex) != 0) {
    int p;
    donoGeracao++;
    donoValido = valido;
    if (valido) {
      snprintf(donoTextoHex, sizeof donoTextoHex, "%s", textoHex);
      snprintf(donoArquivoHex, sizeof donoArquivoHex, "%s", arquivoHex);
      donoHash = h;
    } else {
      donoTextoHex[0] = 0;
      donoArquivoHex[0] = 0;
      donoHash = h;
    }
    // Outra conta/identidade invalida: o que estava carregado nao vale mais.
    for (p = 0; p < NPERFIS; p++) {
      unsigned g = lojas[p].geracao;
      free(lojas[p].ent); free(lojas[p].tit); free(lojas[p].hash); free(lojas[p].del);
      memset(&lojas[p], 0, sizeof lojas[p]);
      lojas[p].geracao = g + 1;
    }
    pendEsquecer();
    nFila = 0; nuvemLida = 0;
  }
  pthread_mutex_unlock(&trava);
}

static const char *nomeArquivo(int p, const char arquivoHex[65], char *buf, size_t tam) {
  snprintf(buf, tam, "diario-u%s-p%d.txt", arquivoHex, p);
  return buf;
}

// Particao lateral do MESMO dono forte. Ela nunca substitui nem copia o
// principal; guarda apenas entradas criadas enquanto o principal estava
// ilegivel/incerto, ate uma decisao de reparo.
static const char *nomeArquivoNovo(int p, const char arquivoHex[65], char *buf, size_t tam) {
  snprintf(buf, tam, "diario-u%s-p%d-novo.txt", arquivoHex, p);
  return buf;
}

static int hexMinusculo(char c) {
  return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
}

// Cabecalho estrito: exatamente "# nuvio diario v1 dono=<hex>" + LF. O hex e o
// sub inteiro da conta, byte a byte; ate comprimento/forma errados tornam o
// arquivo incerto. Nada de strtoul parcial: um prefixo valido nunca prova dono.
static int donoDoArquivo(const char *b, const char *esperadoHex) {
  static const char prefixo[] = "# nuvio diario v1 dono=";
  const char *p, *nl;
  size_t i, nTok, nEsp;
  if (!b || !esperadoHex || strncmp(b, prefixo, sizeof(prefixo) - 1)) return 0;
  p = b + sizeof(prefixo) - 1;
  nl = strchr(p, '\n');
  if (!nl) return 0;
  nTok = (size_t)(nl - p);
  nEsp = strlen(esperadoHex);
  if (nTok != nEsp || (nTok % 2) != 0 || nTok > DIARIO_DONO_HEX_MAX) return 0;
  for (i = 0; i < nTok; i++) if (!hexMinusculo(p[i])) return 0;
  return memcmp(p, esperadoHex, nTok) == 0;
}

static const char *delNomeArquivo(int p, unsigned dono, char *buf, size_t tam) {
  snprintf(buf, tam, "diario-del-%08x-p%d.txt", dono, p);
  return buf;
}

static int acharDel(const Loja *L, const char *id, int t, int e, long long quando) {
  int i;
  if (!L || !id || !id[0]) return -1;
  for (i = 0; i < L->nDel; i++) {
    if (L->del[i].t == (short)t && L->del[i].e == (short)e &&
        L->del[i].quando == quando && !strcmp(L->del[i].id, id)) return i;
  }
  return -1;
}

static void registrarDelSubir(Loja *L, const char *id, int t, int e, long long quando, int subir) {
  DelEnt *v;
  if (!L || !id || !id[0] || quando <= 0) return;
  if (acharDel(L, id, t, e, quando) >= 0) return;
  if (L->nDel == L->capDel) {
    int cap = L->capDel ? L->capDel * 2 : 32;
    v = realloc(L->del, sizeof(DelEnt) * (size_t)cap);
    if (!v) return;
    L->del = v; L->capDel = cap;
  }
  v = &L->del[L->nDel++];
  memset(v, 0, sizeof *v);
  snprintf(v->id, sizeof v->id, "%s", id);
  v->t = (short)t; v->e = (short)e; v->quando = quando;
  v->subir = (unsigned char)(subir ? 1 : 0);
  L->delSujo = 1;
}
static void removerDel(Loja *L, const char *id, int t, int e, long long quando) {
  int i = acharDel(L, id, t, e, quando);
  if (i < 0) return;
  memmove(&L->del[i], &L->del[i + 1], sizeof(DelEnt) * (size_t)(L->nDel - i - 1));
  L->nDel--;
  L->delSujo = 1;
}

static char *montarDel(const Loja *L, unsigned dono, int subirFiltro) {
  size_t cap = 64 + (size_t)L->nDel * 64, k;
  char *b = malloc(cap);
  int i;
  if (!b) return NULL;
  k = (size_t)snprintf(b, cap, "# nuvio diario del v1 dono=%08x\n", dono);
  for (i = 0; i < L->nDel; i++) {
    if ((int)L->del[i].subir != subirFiltro) continue;
    if (cap - k < 80) {
      char *n = realloc(b, cap * 2);
      if (!n) { free(b); return NULL; }
      b = n; cap *= 2;
    }
    // Formato v1 de 4 campos, identico ao de sempre: um leitor antigo
    // interpreta o arquivo da nuvem exatamente como antes — e o arquivo
    // local ele nem conhece, entao exclusao local jamais sobe por engano.
    k += (size_t)snprintf(b + k, cap - k, "%s\t%d\t%d\t%lld\n",
                          L->del[i].id, (int)L->del[i].t, (int)L->del[i].e, L->del[i].quando);
  }
  return b;
}

static const char *delLocNomeArquivo(int p, unsigned dono, char *buf, size_t tam) {
  snprintf(buf, tam, "diario-delloc-%08x-p%d.txt", dono, p);
  return buf;
}

static int gravarDelArquivo(int p, unsigned dono, int subir, const char *b) {
  char nome[64];
  if (subir) delNomeArquivo(p, dono, nome, sizeof nome);
  else delLocNomeArquivo(p, dono, nome, sizeof nome);
  return dados_gravar(nome, b);
}

static void gravarDel(int p) {
  char *b = NULL, *bLoc = NULL;
  unsigned dono = 0;
  Loja *L = &lojas[p];
  pthread_mutex_lock(&delArqTrava);
  pthread_mutex_lock(&trava);
  if (donoValido && L->carregado && L->delSujo) {
    int i, nSub = 0, nLoc = 0;
    dono = donoHash;
    for (i = 0; i < L->nDel; i++) { if (L->del[i].subir) nSub++; else nLoc++; }
    // convencao preservada: registro vazio grava arquivo vazio (sem cabecalho)
    b = nSub ? montarDel(L, dono, 1) : strdup("");
    bLoc = nLoc ? montarDel(L, dono, 0) : strdup("");
    if (b && bLoc) L->delSujo = 0;
  }
  pthread_mutex_unlock(&trava);
  if (b && bLoc) {
    int okc = gravarDelArquivo(p, dono, 1, b);
    int okl = gravarDelArquivo(p, dono, 0, bLoc);
    if (!okc || !okl) {
      pthread_mutex_lock(&trava);
      if (dono == donoHash && L->carregado) L->delSujo = 1;
      pthread_mutex_unlock(&trava);
    }
  }
  free(b);
  free(bLoc);
  pthread_mutex_unlock(&delArqTrava);
}

// O apagamento interativo confirma a marca no arquivo da sua classe antes
// de alterar a entrada. Segura delArqTrava e trava na ordem do flush.
static int registrarDelDuravel(int p, Loja *L, const char *id, int t, int e, long long q) {
  int subir = L->nuvem == DIARIO_NUVEM_SIM, sujoAntes = L->delSujo;
  if (!donoValido || q <= 0) return 0;
  int k = acharDel(L, id, t, e, q);
  if (k >= 0) {
    if (!sujoAntes) return 1;
    subir = L->del[k].subir;
  }
  // Uma movida anterior pode ter deixado a marca da data de origem na
  // outra classe. Grava-la primeiro impede que a exclusao da data nova
  // deixe a antiga ressuscitar.
  if (sujoAntes) {
    char *outra = montarDel(L, donoHash, !subir);
    int ok = outra && gravarDelArquivo(p, donoHash, !subir, outra);
    free(outra);
    if (!ok) return 0;
  }
  registrarDelSubir(L, id, t, e, q, subir);
  if (acharDel(L, id, t, e, q) < 0) return 0;
  char *b = montarDel(L, donoHash, subir);
  int ok = b && gravarDelArquivo(p, donoHash, subir, b);
  free(b);
  if (!ok && k < 0) removerDel(L, id, t, e, q);
  L->delSujo = sujoAntes;
  return ok;
}

// A volta deliberada a uma data antiga remove a marca daquela data antes
// de tombstonar a origem. Assim nenhuma queda deixa as duas datas apagadas.
static int reabrirDataSemTrava(int p, Loja *L, const char *id, int t, int e, long long q) {
  int k = acharDel(L, id, t, e, q);
  if (k < 0) return 1;
  int subir = L->del[k].subir;
  removerDel(L, id, t, e, q);
  char *locais = montarDel(L, donoHash, 0), *remotos = montarDel(L, donoHash, 1);
  int ok = locais && remotos && gravarDelArquivo(p, donoHash, 0, locais) &&
                                  gravarDelArquivo(p, donoHash, 1, remotos);
  free(locais);
  free(remotos);
  if (!ok) registrarDelSubir(L, id, t, e, q, subir);
  return ok;
}

static void lerDelArquivo(const char *nome, Loja *L, int subirArq) {
  char *b, *s;
  b = dados_ler(nome);
  if (!b) return;
  if (!strncmp(b, "# nuvio diario del v1", 21)) {
    const char *d = strstr(b, "dono="), *nl = strchr(b, '\n');
    unsigned dono = 0;
    if (d && (!nl || d < nl)) dono = (unsigned)strtoul(d + 5, NULL, 16);
    if (dono != donoHash) { free(b); return; }
  }
  for (s = b; s && *s;) {
    char *nl = strchr(s, '\n'), id[64];
    int t = 0, e = 0;
    long long q = 0;
    if (nl) *nl = 0;
    if (*s && *s != '#' && sscanf(s, "%63[^\t]\t%d\t%d\t%lld", id, &t, &e, &q) == 4 &&
        id[0] && strlen(id) < DIARIO_ID_MAX && q > 0) {
      registrarDelSubir(L, id, t, e, q, subirArq);
    }
    s = nl ? nl + 1 : NULL;
  }
  free(b);
}

static void lerDel(int p, Loja *L) {
  char nome[64];
  if (!donoValido) return;
  delNomeArquivo(p, donoHash, nome, sizeof nome);
  lerDelArquivo(nome, L, 1);
  delLocNomeArquivo(p, donoHash, nome, sizeof nome);
  lerDelArquivo(nome, L, 0);
  L->delSujo = 0;
}

// ------------------------------------------------------- journal pendente
//
// Escritas opacas da pessoa (conclusao do player, marca de sono, marcacao
// manual) recusadas por falta de destino seguro nao podem morrer com o
// processo: vao para um journal por perfil, no mesmo formato estrito do
// Diario. O replay e idempotente (fusao) e passa pelo registro de apagados;
// uma remocao/desfeita da pessoa cancela as pendencias da mesma chave, entao
// nada ressurge depois de removido. O journal NAO fura a politica de teto:
// a entrada so aparece quando existir gravacao segura; ate la a recusa
// continua visivel para o chamador (diario_adicionar segue devolvendo erro).

#ifndef DIARIO_PEND_RETRY_S
#define DIARIO_PEND_RETRY_S 10
#endif
// Bits de controle apenas no journal. 0x8000 sozinho e o formato anterior.
#define J_EDICAO  0x8000u
#define J_MOVIDA  0x4000u
#define J_EXATA   0x2000u
#define J_ENTREGAR 0x1000u
#define J_RESTAURA 0x0800u
// Confirmacao explicita por destino. Depois da conclusao, mantem o recibo
// da mesma nota/vinculo sem voltar a despachar (provPend fica limpo).
#define J_CONFIRMACAO (3u << 9)
#define J_CONFIRMA(dest) (1u << (9 + (dest)))
#define J_MASCARA (J_EDICAO | J_MOVIDA | J_EXATA | J_ENTREGAR | J_RESTAURA | J_CONFIRMACAO)

static int pendLido[NPERFIS];      // a contagem do journal esta valida
static int pendN[NPERFIS];         // entradas com envio ou gravacao pendente
static int pendArqN[NPERFIS];      // total de entradas no journal (inclui recibos)
static int pendRuim[NPERFIS];      // conteudo invalido: preservar sem tocar
static long long pendDepois[NPERFIS];

static int pendEntradaAtiva(const DiarioEntrada *e) {
  if (!(e->flags & J_EDICAO)) return 1;
  if (!(e->flags & J_ENTREGAR)) return 1;
  return e->provPend != 0;
}

static int pendContarAtivas(const DiarioEntrada *v, int n) {
  int a = 0;
  for (int i = 0; i < n; i++)
    if (pendEntradaAtiva(&v[i])) a++;
  return a;
}

static void pendAtualizarContagem(int p, const DiarioEntrada *v, int n) {
  pendLido[p] = 1;
  pendArqN[p] = n;
  pendN[p] = pendContarAtivas(v, n);
}

static int adicionarSemTrava(int p, Loja *L, const DiarioEntrada *e, int avisar, int lote, int marcarNuvem);
static int acharEnt(Loja *L, const char *id, int t, int e, long long quando);
static int deEntrada(Loja *L, const DiarioEntrada *e, Ent *x, int marcarNuvem);
static int adicionarNovaSemTrava(int p, Loja *L, const Ent *x, int avisar, int lote);
static int gravarPerfil(int p, int forcar);
static int acharEntExata(Loja *L, const char *id, int t, int e, long long quando) {
  int k = acharEnt(L, id, t, e, quando);
  return k >= 0 && L->ent[k].quando == quando ? k : -1;
}

// --- intencoes de envio a provedores (contrato em diario.h) ----------------
enum { PEND_LER_INVALIDO = -1, PEND_LER_RETENTAR = -2 };
static int pendLerArquivoDono(int p, DiarioEntrada **out, const char *hexArq, const char *hexTxt);
static int pendGravarArquivoDono(int p, const DiarioEntrada *v, int n, const char *hexArq, const char *hexTxt);
// Leitura de journal de OUTRO dono (conclusao tardia apos troca de conta):
// valida a estrutura e o cabecalho bem-formado sem conhecer o hex textual;
// devolve o hex lido em hexTxtOut (cap DIARIO_DONO_HEX_MAX+1) para a
// regravacao preservar o cabecalho original byte a byte.
static int pendLerArquivoNeutro(int p, DiarioEntrada **out, const char *hexArq, char *hexTxtOut);
static int pendLerArquivo(int p, DiarioEntrada **out) {
  int n = pendLerArquivoDono(p, out, donoArquivoHex, donoTextoHex);
  if (n < 0) {
    pendLido[p] = 0;
    if (n == PEND_LER_INVALIDO) pendRuim[p] = 1;
    else pendDepois[p] = agora() + DIARIO_PEND_RETRY_S;
  }
  return n;
}
static int pendGravarArquivo(int p, const DiarioEntrada *v, int n) {
  return pendGravarArquivoDono(p, v, n, donoArquivoHex, donoTextoHex);
}
static DiarioProvedores provCb;
static int provRegistrado;
typedef struct EnvioNota {
  struct EnvioNota *prox;
  unsigned long long rev;
  int perfil, destino;
  char dono[65];
} EnvioNota;
static EnvioNota *enviosNota;

static EnvioNota **provEnvioLocal(int destino, int perfil, unsigned long long rev,
                                 const char *dono) {
  EnvioNota **pp = &enviosNota;
  while (*pp && ((*pp)->destino != destino || (*pp)->perfil != perfil ||
                  (*pp)->rev != rev || strcmp((*pp)->dono, dono))) pp = &(*pp)->prox;
  return pp;
}

static void provLiberarSemTrava(int destino, int perfil, unsigned long long rev, const char *dono) {
  EnvioNota **pp = provEnvioLocal(destino, perfil, rev, dono);
  EnvioNota *item = *pp;
  if (!item) return;
  *pp = item->prox;
  free(item);
}

void diario_provedor_liberar(int destino, int perfil, unsigned long long rev, const char *hexDono) {
  if (!hexDono || !*hexDono) return;
  pthread_mutex_lock(&trava);
  provLiberarSemTrava(destino, perfil, rev, hexDono);
  pthread_mutex_unlock(&trava);
}

void diario_provedores_registrar(const DiarioProvedores *cb) {
  pthread_mutex_lock(&trava);
  if (cb) provCb = *cb;
  provRegistrado = cb != NULL;
  pthread_mutex_unlock(&trava);
}

// Limpa bits no journal por (destino, rev) exata ou por destino inteiro.
// Devolve 1 se o arquivo final ficou coerente (ou nada a fazer).
static int provLimparBitsSemTrava(int p, int destino, unsigned long long rev, int tudo) {
  DiarioEntrada *v = NULL;
  int n, i, mudouAlguma = 0, ok = 1;
  if (!donoValido) return 1;          // sem dono nao ha journal algum: nada a limpar
  if (pendRuim[p]) return 0;           // ilegivel = desconhecido: nunca finge sucesso
  if (pendLido[p] && !pendN[p]) return 1;
  n = pendLerArquivo(p, &v);
  if (n < 0) return 0;
  pendAtualizarContagem(p, v, n);
  for (i = 0; i < n; i++) {
    if (!(v[i].provPend & (1u << destino))) continue;
    if (tudo || v[i].revEd == rev) {
      v[i].provPend &= ~(1u << destino);
      mudouAlguma = 1;
    }
  }
  if (mudouAlguma) {
    if (pendGravarArquivo(p, v, n)) pendAtualizarContagem(p, v, n);
    else ok = 0;
  }
  free(v);
  return ok;
}

// A conclusao de um envio so vale para a EDICAO exata que o originou:
// mesma revisao, mesmo perfil (o arquivo do journal), mesmo dono (idem).
// Edicao mais nova — mesmo com o mesmo valor de nota — tem revisao distinta
// e nao e tocada. Falha de disco aqui nao perde nada: o bit fica e o envio
// se repete no arranque com o mesmo valor — benigno, como o contrato.
void diario_provedor_concluir(int destino, int perfil, unsigned long long rev, const char *hexDono) {
  int p = perfilReal(perfil);
  if (destino < 0 || destino >= DIARIO_PROV_N || !rev) return;
  pthread_mutex_lock(&trava);
  if (!hexDono || !hexDono[0]) {
    // conclusao sem identidade de origem: estado desconhecido — suspender.
    // O bit fica e o reenvio eventual repete o MESMO valor.
  } else if (!strcmp(hexDono, donoArquivoHex)) {
    (void)provLimparBitsSemTrava(p, destino, rev, 0);
  } else {
    // a conta mudou depois do despacho: a conclusao e do envio original e
    // vale para o journal DAQUELE dono — cirurgia direta no arquivo dele,
    // sem tocar no journal nem no diario da conta atual. Ilegivel ou falha
    // de escrita: o bit fica — direcao conservadora, nada se perde.
    {
      DiarioEntrada *v = NULL;
      char hexTxt[DIARIO_DONO_HEX_MAX + 1];
      int n, i, mudou = 0;
      n = pendLerArquivoNeutro(p, &v, hexDono, hexTxt);
      if (n >= 0) {
        for (i = 0; i < n; i++)
          if ((v[i].provPend & (1u << destino)) && v[i].revEd == rev) {
            v[i].provPend &= ~(1u << destino);
            mudou = 1;
          }
        if (mudou) (void)pendGravarArquivoDono(p, v, n, hexDono, hexTxt);
        free(v);
      }
    }
  }
  if (hexDono && *hexDono) provLiberarSemTrava(destino, p, rev, hexDono);
  pthread_mutex_unlock(&trava);
}

static int revEdicaoAtual(int p, unsigned long long *rev);

// --- revogacao por marca d'agua duravel ----------------------------------
// Arquivo diario-revog-u<hex>-p<N>-d<D>.txt com a revisao da marca: edicoes
// com revEd <= marca sao anteriores a troca/desconexao e perdem o reenvio;
// edicoes novas (revEd maior), ja da linhagem nova, sao imunes. A marca e
// gravada ANTES da purga e so e apagada quando o journal fica limpo — um
// crash no meio retenta no passo seguinte, e o pareamento novo nunca fica
// refem do estado do journal (ilegivel ou nao).
static void revogNomeArquivo(int p, int destino, char *buf, size_t tam) {
  snprintf(buf, tam, "diario-revog-u%s-p%d-d%d.txt", donoArquivoHex, p, destino);
}

// Ausencia confirmada equivale a zero. Numero invalido ou falha de I/O
// nunca e ausencia. O formato em disco e decimal positivo seguido de LF.
static int numeroLocalLer(const char *nome, unsigned long long *valor) {
  DadosLerEstado estado;
  size_t tam;
  char *fim, *txt = dados_ler_bytes(nome, &tam, &estado);
  *valor = 0;
  if (!txt) return estado == DADOS_LER_AUSENTE;
  errno = 0;
  unsigned long long lido = strtoull(txt, &fim, 10);
  int ok = tam >= 2 && lido && errno == 0 && txt[0] >= '1' && txt[0] <= '9' &&
           fim == txt + tam - 1 && *fim == '\n';
  if (ok) *valor = lido;
  free(txt);
  return ok;
}

static int revogMarcaLer(int p, int destino, unsigned long long *marca) {
  char nome[128];
  revogNomeArquivo(p, destino, nome, sizeof nome);
  return numeroLocalLer(nome, marca);
}

// Purga os bits do destino nas edicoes cobertas pela marca. Devolve 1 quando
// o journal ficou garantidamente limpo delas (ou nao havia o que limpar).
static int revogPurgarSemTrava(int p, int destino, unsigned long long marca) {
  DiarioEntrada *v = NULL;
  int n, i, mudou = 0;
  if (!donoValido) return 1;
  if (pendRuim[p]) return 0;           // ilegivel: desconhecido — retenta depois
  if (pendLido[p] && !pendArqN[p]) return 1;
  n = pendLerArquivo(p, &v);
  if (n < 0) return 0;
  pendAtualizarContagem(p, v, n);
  for (i = 0; i < n; i++)
    if (((v[i].provPend & (1u << destino)) || (v[i].flags & J_CONFIRMA(destino))) &&
        v[i].revEd && v[i].revEd <= marca) {
      v[i].provPend &= ~(1u << destino);
      v[i].flags &= ~J_CONFIRMA(destino);
      mudou = 1;
    }
  if (mudou) {
    if (pendGravarArquivo(p, v, n)) pendAtualizarContagem(p, v, n);
    else { free(v); return 0; }
  }
  free(v);
  return 1;
}

// Retenta as marcas pendentes do perfil — chamado no passo, antes do replay,
// para que nenhum reenvio coberto saia enquanto a purga nao fecha.
static void revogRetentarSemTrava(int p) {
  int dest;
  for (dest = 0; dest < DIARIO_PROV_N; dest++) {
    unsigned long long marca;
    char nome[128];
    if (!revogMarcaLer(p, dest, &marca) || !marca) continue;
    if (revogPurgarSemTrava(p, dest, marca)) {
      revogNomeArquivo(p, dest, nome, sizeof nome);
      dados_apagar(nome);
    }
  }
}

// Falha de escrita isola tambem o processo vivo. Uma nova autorizacao
// so recebe prova se puder publicar uma epoca distinta no disco.
// A incerteza e POR PERFIL: a marca d'agua e o journal sao por perfil, e a
// revogacao de um perfil nao diz nada sobre os demais. O bit de um perfil so
// abaixa quando uma revogacao daquele perfil estabelece a marca comprovada
// (ou comprova que nao havia o que isolar) — um novo pareamento bem-sucedido
// passa por este caminho e destrava o destino naquele perfil.
static unsigned revogIncerta[NPERFIS];

// Desconexao ou identidade nao demonstravel: a marca d'agua duravel isola o
// reenvio do que ja existia — sem recusar ativacao nem tocar em arquivo
// ilegivel. Distingue purga pendente da falha em estabelecer uma marca.
// perfil > 0 revoga so aquele perfil; perfil 0 resolve o perfil ativo;
// perfil < 0 revoga TODOS os perfis (saida da conta).
int diario_provedor_revogar(int destino, int perfil) {
  int p, ok = 1;
  if (destino < 0 || destino >= DIARIO_PROV_N) return -1;
  pthread_mutex_lock(&trava);
  if (!donoValido) { pthread_mutex_unlock(&trava); return 1; }
  for (p = 1; p < NPERFIS; p++) {
    unsigned long long marca, anterior;
    char nome[128], buf[32];
    if (perfil >= 0 && perfilReal(perfil) != p) continue;
    if (!revEdicaoAtual(p, &marca) ||
        !revogMarcaLer(p, destino, &anterior)) {
      revogIncerta[p] |= 1u << destino;
      ok = -1; continue;
    }
    if (anterior > marca) marca = anterior;
    if (!marca) {   // sem edicoes neste perfil: nada a isolar nem incerto
      revogIncerta[p] &= ~(1u << destino);
      continue;
    }
    revogNomeArquivo(p, destino, nome, sizeof nome);
    snprintf(buf, sizeof buf, "%llu\n", marca);
    if (marca > anterior && !dados_gravar(nome, buf)) {
      revogIncerta[p] |= 1u << destino;
      ok = -1; continue;
    }
    // A marca duravel deste perfil esta estabelecida (ou ja estava): a
    // incerteza acabou mesmo quando a purga fica pendente — ela e limpeza,
    // o despacho ja e governado pela comparacao com a marca.
    revogIncerta[p] &= ~(1u << destino);
    if (revogPurgarSemTrava(p, destino, marca)) dados_apagar(nome);
    else if (ok > 0) ok = 0;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

static void provPrepararSemTrava(int p, DiarioEntrada *e) {
  int dest;
  if (!provRegistrado || !provCb.vinculo || !provCb.aplicavel || !e->nota10) return;
  for (dest = 0; dest < DIARIO_PROV_N; dest++)
    if (!(revogIncerta[p] & (1u << dest)) &&
        provCb.aplicavel(dest, e->tipo, e->temporada, e->episodio, e->nota10) &&
        provCb.vinculo(dest, p, e->provVinculo[dest]))
      e->provPend |= 1u << dest;
}

static void provDispararSemTrava(int p, const DiarioEntrada *e) {
  if (!provRegistrado || !provCb.enviar || !provCb.vinculo || !e->revEd) return;
  for (int dest = 0; dest < DIARIO_PROV_N; dest++) {
    unsigned long long marca;
    char atual[DIARIO_PROV_VINCULO_TAM];
    if (!(e->provPend & ~revogIncerta[p] & (1u << dest)) || !e->provVinculo[dest][0] ||
        !revogMarcaLer(p, dest, &marca) || e->revEd <= marca ||
        !provCb.vinculo(dest, p, atual) || strcmp(e->provVinculo[dest], atual) ||
        *provEnvioLocal(dest, p, e->revEd, donoArquivoHex)) continue;
    EnvioNota *item = malloc(sizeof *item);
    if (!item) continue;
    if (!provCb.enviar(dest, p, e->id, e->tipo, e->temporada, e->episodio,
                       e->nota10, e->revEd, donoArquivoHex, e->provVinculo[dest],
                       (e->flags & J_CONFIRMA(dest)) != 0)) {
      free(item);
      continue;
    }
    item->destino = dest;
    item->perfil = p;
    item->rev = e->revEd;
    memcpy(item->dono, donoArquivoHex, sizeof item->dono);
    item->prox = enviosNota;
    enviosNota = item;
  }
}

static const char *pendNomeArquivo(int p, const char arquivoHex[65], char *buf, size_t tam) {
  snprintf(buf, tam, "diario-pend-u%s-p%d.txt", arquivoHex, p);
  return buf;
}

// Revisao persistente por edicao aceita: contador por perfil em arquivo
// proprio, gravado ANTES do journal que a usa — crash no meio no maximo
// perde um numero, nunca reutiliza. Zero dependencia de relogio ou aleatorio.
// Cache do contador vinculado ao DONO: a troca de conta em processo vivo
// nao pode continuar a numeracao do dono anterior — cada dono avanca a
// partir do SEU arquivo de contador.
static unsigned long long revMem[NPERFIS];
static char revMemHex[NPERFIS][65];

static int revEdicaoAtual(int p, unsigned long long *rev) {
  char nome[128];
  if (revMem[p] && !strcmp(revMemHex[p], donoArquivoHex)) { *rev = revMem[p]; return 1; }
  snprintf(nome, sizeof nome, "diario-rev-u%s-p%d.txt", donoArquivoHex, p);
  if (!numeroLocalLer(nome, rev)) return 0;
  revMem[p] = *rev;
  memcpy(revMemHex[p], donoArquivoHex, 65);
  return 1;
}

static unsigned long long revEdicaoProxima(int p) {
  char nome[128], buf[32];
  unsigned long long rev;
  if (!revEdicaoAtual(p, &rev) || !++rev) return 0;
  snprintf(nome, sizeof nome, "diario-rev-u%s-p%d.txt", donoArquivoHex, p);
  snprintf(buf, sizeof buf, "%llu\n", rev);
  if (!dados_gravar(nome, buf)) return 0;   // sem contador duravel, sem edicao
  revMem[p] = rev;
  memcpy(revMemHex[p], donoArquivoHex, 65);
  return rev;
}

// Le o journal inteiro num vetor crescido sob demanda — NAO ha teto fixo:
// cada pendencia e uma intencao da pessoa que ja foi recusada na cara dela,
// e descartar a N-esima seria perda silenciosa do mesmo jeito. Devolve n>=0
// (valido ou inexistente; *out e malloc do chamador, NULL quando vazio) ou
// um erro negativo (temporario ou conteudo invalido). Em ambos os casos
// o arquivo fica intocado.
static int pendLerArquivoDono(int p, DiarioEntrada **out, const char *hexArq, const char *hexTxt) {
  char nome[128], *b, *s;
  size_t tam = 0;
  DadosLerEstado est = DADOS_LER_ERRO;
  DiarioEntrada *v = NULL;
  int n = 0, cap = 0;
  *out = NULL;
  pendNomeArquivo(p, hexArq, nome, sizeof nome);
  b = dados_ler_bytes(nome, &tam, &est);
  if (!b) return est == DADOS_LER_AUSENTE ? 0 : PEND_LER_RETENTAR;
  if (!donoDoArquivo(b, hexTxt) || memchr(b, 0, tam)) { free(b); return PEND_LER_INVALIDO; }
  s = strchr(b, '\n');
  s = s ? s + 1 : NULL;
  for (; s && *s;) {
    char *nl = strchr(s, '\n');
    if (!nl) { free(b); free(v); return PEND_LER_INVALIDO; }   // linha final truncada
    *nl = 0;
    if (n == cap) {
      DiarioEntrada *nv;
      cap = cap ? cap * 2 : 16;
      nv = realloc(v, sizeof(DiarioEntrada) * (size_t)cap);
      if (!nv) { free(b); free(v); return PEND_LER_RETENTAR; }
      v = nv;
    }
    {
      // Linha do journal: campos do Diario + origem da movida (D) e
      // intencao de envio (R, P e vinculos V0/V1).
      // Isola os extras ANTES do parser estrito — a linha externa nao muda.
      char *tabR = strstr(s, "\tR"), *tabD = strstr(s, "\tD");
      long long movidaDe = 0;
      unsigned long long rev = 0;
      unsigned prov = 0;
      char *vinc = NULL;
      if (tabD && (!tabR || tabD < tabR)) {
        char *fimD, *d = tabD + 2;
        errno = 0;
        movidaDe = strtoll(d, &fimD, 10);
        if (errno || *d < '1' || *d > '9' || (tabR ? fimD != tabR : *fimD)) {
          free(b); free(v); return PEND_LER_INVALIDO;
        }
        *tabD = 0;
      }
      if (tabR) {
        char *fimR, *r = tabR + 2;
        *tabR = 0;     // os campos de envio nao comprometem a edicao local
        errno = 0;
        unsigned long long lido = strtoull(r, &fimR, 10);
        if (!errno && *r >= '1' && *r <= '9' && fimR[0] == '\t' && fimR[1] == 'P') {
          char *fimP, *bits = fimR + 2;
          unsigned long lidos = strtoul(bits, &fimP, 10);
          if (!errno && *bits >= '0' && *bits <= '9' &&
              lidos < (1u << DIARIO_PROV_N) && (!*fimP || *fimP == '\t')) {
            rev = lido;
            prov = (unsigned)lidos;
            if (*fimP == '\t') vinc = fimP;
          }
        }
      }
      if (!diario_ler_linha(s, &v[n])) { free(b); free(v); return PEND_LER_INVALIDO; }
      v[n].movidaDe = movidaDe;
      v[n].revEd = rev;
      unsigned comVinculo = prov | ((v[n].flags & J_CONFIRMACAO) >> 9);
      unsigned validados = 0;
      for (int dest = 0; dest < DIARIO_PROV_N && vinc; dest++) {
        if (!(comVinculo & (1u << dest))) continue;
        char *prox = strchr(vinc + 1, '\t');
        size_t tamVinc = prox ? (size_t)(prox - vinc) : strlen(vinc);
        if (tamVinc != 3 + DIARIO_PROV_VINCULO_TAM - 1 ||
            vinc[1] != 'V' || vinc[2] != '0' + dest) break;
        size_t j = 3;
        while (j < tamVinc && hexMinusculo(vinc[j])) j++;
        if (j != tamVinc) break;
        memcpy(v[n].provVinculo[dest], vinc + 3, DIARIO_PROV_VINCULO_TAM - 1);
        validados |= 1u << dest;
        vinc = prox;
      }
      if (!vinc && rev && validados == comVinculo) v[n].provPend = prov;
      else v[n].flags &= ~J_CONFIRMACAO;
    }
    n++;
    s = nl + 1;
  }
  free(b);
  *out = v;
  return n;
}

static int pendLerArquivoNeutro(int p, DiarioEntrada **out, const char *hexArq, char *hexTxtOut) {
  static const char prefixo[] = "# nuvio diario v1 dono=";
  char nome[128], *b, *nl;
  size_t tam = 0, nTok, i;
  DadosLerEstado est = DADOS_LER_ERRO;
  *out = NULL;
  pendNomeArquivo(p, hexArq, nome, sizeof nome);
  b = dados_ler_bytes(nome, &tam, &est);
  if (!b) return est == DADOS_LER_ERRO ? -1 : 0;
  if (strncmp(b, prefixo, sizeof(prefixo) - 1)) { free(b); return -1; }
  nl = strchr(b + sizeof(prefixo) - 1, '\n');
  if (!nl) { free(b); return -1; }
  nTok = (size_t)(nl - (b + sizeof(prefixo) - 1));
  if (!nTok || (nTok % 2) || nTok > DIARIO_DONO_HEX_MAX) { free(b); return -1; }
  for (i = 0; i < nTok; i++) if (!hexMinusculo((b + sizeof(prefixo) - 1)[i])) { free(b); return -1; }
  memcpy(hexTxtOut, b + sizeof(prefixo) - 1, nTok);
  hexTxtOut[nTok] = 0;
  free(b);
  return pendLerArquivoDono(p, out, hexArq, hexTxtOut);
}

static int pendGravarArquivoDono(int p, const DiarioEntrada *v, int n, const char *hexArq, const char *hexTxt) {
  char nome[128], *b;
  size_t cap, k;
  int i;
  pendNomeArquivo(p, hexArq, nome, sizeof nome);
  if (!n) return dados_apagar(nome);
  cap = 128 + (size_t)n * (264 + DIARIO_PROV_N * (DIARIO_PROV_VINCULO_TAM + 3));
  b = malloc(cap);
  if (!b) return 0;
  k = (size_t)snprintf(b, cap, "# nuvio diario v1 dono=%s\n", hexTxt);
  for (i = 0; i < n; i++) {
    size_t w2 = diario_linha(&v[i], b + k, cap - k);
    k += w2;
    if (!w2) { free(b); return 0; }
    if (v[i].revEd || v[i].movidaDe) {
      k--;   // sobrescreve o LF da linha base
      if (v[i].movidaDe)
        k += (size_t)snprintf(b + k, cap - k, "\tD%lld", v[i].movidaDe);
      if (v[i].revEd)
        k += (size_t)snprintf(b + k, cap - k, "\tR%llu\tP%u", v[i].revEd, v[i].provPend);
      for (int dest = 0; dest < DIARIO_PROV_N; dest++)
        if ((v[i].provPend & (1u << dest)) || (v[i].flags & J_CONFIRMA(dest)))
          k += (size_t)snprintf(b + k, cap - k, "\tV%d%s", dest, v[i].provVinculo[dest]);
      b[k++] = '\n';
      b[k] = 0;
    }
  }
  i = dados_gravar(nome, b);
  free(b);
  return i;
}

// Separa o ":T:E" embutido para a chave do journal bater com a dos caminhos
// de remocao, que ja trabalham com o id base.
static void pendNormalizar(DiarioEntrada *e) {
  char base[DIARIO_ID_MAX];
  int t = 0, ep = 0;
  diario_separar_id(e->id, base, sizeof base, &t, &ep);
  if (!e->temporada && !e->episodio && (t || ep)) {
    e->temporada = (short)t;
    e->episodio = (short)ep;
  }
  snprintf(e->id, sizeof e->id, "%s", base);
}

static int pendMesmaChave(const DiarioEntrada *a, const DiarioEntrada *b, long long quando) {
  return a->quando == quando && a->temporada == b->temporada &&
         a->episodio == b->episodio && !strcmp(a->id, b->id);
}

// O provedor avalia o titulo/episodio, nao a ocorrencia. Na mesma gravacao
// da nova intencao, retire so os reenvios superados para o mesmo vinculo.
static void provSubstituirPendencias(DiarioEntrada *v, int n, int nova, unsigned destinos) {
  const DiarioEntrada *x = &v[nova];
  if (!destinos) return;
  int ep = x->tipo == DIARIO_SERIE && x->episodio > 0;
  for (int i = 0; i < n; i++) {
    DiarioEntrada *y = &v[i];
    unsigned bits = y->provPend & destinos;
    if (i == nova || !bits || y->tipo != x->tipo || strcmp(y->id, x->id) ||
        ep != (y->tipo == DIARIO_SERIE && y->episodio > 0) ||
        (ep && (y->temporada != x->temporada || y->episodio != x->episodio))) continue;
    for (int dest = 0; dest < DIARIO_PROV_N; dest++) {
      unsigned bit = 1u << dest;
      if ((bits & bit) && !strcmp(y->provVinculo[dest], x->provVinculo[dest])) {
        y->provPend &= ~bit;
        y->flags &= ~J_CONFIRMA(dest);
      }
    }
  }
}

static int pendAdicionarSemTrava(int p, const DiarioEntrada *e, long long movidaDe,
                                 int substituiNota) {
  DiarioEntrada *v = NULL, x;
  int n, i;
  if (!donoValido || pendRuim[p] || !e) return 0;
  n = pendLerArquivo(p, &v);
  if (n < 0) return 0;
  pendAtualizarContagem(p, v, n);
  x = *e;
  pendNormalizar(&x);
  if (!x.quando) x.quando = agora();
  // Mesma ocorrencia ja pendente: FUSAO campo a campo — uma conclusao de
  // player (seg/dur) e uma marca de sono no mesmo instante sao escritas
  // separadas e nenhuma pode apagar os campos da outra. O valor novo vence
  // campo a campo quando traz informacao; o que ele nao traz fica da anterior.
  for (i = 0; movidaDe && i < n; i++) {
    if (pendMesmaChave(&v[i], &x, x.quando)) {
      // Ja havia uma intencao de outra ocorrencia na data de destino.
      free(v);
      return 0;
    }
  }
  for (i = 0; i < n; i++)
    if (pendMesmaChave(&v[i], &x, movidaDe ? movidaDe : x.quando)) {
      if (movidaDe && v[i].movidaDe) {
        // A primeira movida ainda depende do journal para ser recuperada.
        free(v);
        return -1;
      }
      if (!x.seg) x.seg = v[i].seg;
      if (!x.durSeg) x.durSeg = v[i].durSeg;
      if (!x.hora) x.hora = v[i].hora;
      x.comPerfis |= v[i].comPerfis;
      if (!(x.flags & J_EDICAO)) {
        if (v[i].flags & J_EDICAO) {
          x.nota10 = v[i].nota10;
          x.tags = v[i].tags;
          x.dormiuSeg = v[i].dormiuSeg;
          x.flags = v[i].flags & ~J_ENTREGAR;
        } else {
          if (!x.dormiuSeg) x.dormiuSeg = v[i].dormiuSeg;
          if (!x.nota10) x.nota10 = v[i].nota10;
          if (!x.tags) x.tags = v[i].tags;
          x.flags |= v[i].flags;
        }
      }
      x.flags |= v[i].flags & (J_MOVIDA | J_RESTAURA);
      if (v[i].movidaDe) x.movidaDe = v[i].movidaDe;
      if (!substituiNota && x.nota10 == v[i].nota10) {
        x.revEd = v[i].revEd;
        x.provPend = v[i].provPend;
        x.flags |= v[i].flags & J_CONFIRMACAO;
        memcpy(x.provVinculo, v[i].provVinculo, sizeof x.provVinculo);
      } else x.flags &= ~J_CONFIRMACAO;
      v[i] = x;
      break;
    }
  if (i == n) {
    DiarioEntrada *nv = realloc(v, sizeof(DiarioEntrada) * (size_t)(n + 1));
    if (!nv) { free(v); return 0; }   // sem memoria: falha visivel, como antes
    v = nv;
    v[n++] = x;
  }
  if (substituiNota) provSubstituirPendencias(v, n, i, x.provPend);
  if (pendGravarArquivo(p, v, n)) {
    pendAtualizarContagem(p, v, n);
    pendDepois[p] = agora() + DIARIO_PEND_RETRY_S;
    free(v);
    return 1;
  }
  free(v);
  return 0;
}

// Cancelamento preciso: dentro da janela de fusao (DIARIO_JANELA_S) a
// pendencia E a mesma vez que a pessoa apagou/negou — cancelar e o que impede
// a ressurreicao. Fora da janela e uma vez DISTINTA (um rewatch legitimo) e
// fica no journal. `quando` e o instante exato da ocorrencia removida.
// modo 0: qualquer pendencia da mesma vez (janela de fusao em torno do
// instante da ocorrencia apagada/negada). modo 1: tombstone remoto — so o
// instante exato, seguindo o contrato do registro de apagados: uma marcacao
// local com outro instante e outra ocorrencia e fica. modo 2: so as com
// marca de sono da mesma vez.
// Devolve 1 se cancelou, 0 se nao havia o que cancelar, -1 se falhou.
static int pendCancelarSemTrava(int p, const char *id, int t, int e, long long quando, int modo) {
  DiarioEntrada *v = NULL;
  int n, i, w = 0;
  if (!donoValido || pendRuim[p]) return -1;
  if (!id || !id[0]) return 0;
  if (pendLido[p] && !pendArqN[p]) return 0;
  n = pendLerArquivo(p, &v);
  if (n < 0) return -1;
  pendAtualizarContagem(p, v, n);
  DiarioEntrada *res = NULL;
  int nRes = 0;
  if (modo == 1) {
    res = malloc(sizeof(DiarioEntrada) * (size_t)(n ? n : 1));
    if (!res) { free(v); return -1; }
  }
  int matou = 0;
  for (i = 0; i < n; i++) {
    int mata = 0;
    long long d;
    if (!strcmp(v[i].id, id) && v[i].temporada == (short)t && v[i].episodio == (short)e) {
      d = v[i].quando - quando;
      if (d < 0) d = -d;
      if (modo == 1) mata = v[i].quando == quando;
      else if (d < DIARIO_JANELA_S) {
        if (modo == 2) mata = !(v[i].flags & J_EDICAO) &&
                            (v[i].flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)) != 0;
        else mata = 1;
      }
    }
    if (!mata) { v[w++] = v[i]; continue; }
    matou = 1;
    // Cancelamento exato de movida fusionada: a fusao incorporou ao registro
    // da movida as edicoes que existiam na chave de origem (nota/tags/intencao
    // de envio) — apagar o registro inteiro perderia essas edicoes se a copia
    // duravel delas so existia no journal. O desfazimento e simetrico: reemite
    // o conteudo de edicao como registro proprio na chave de origem, sem os
    // campos de movimentacao. Movidas sem fusao nao carregam intencao de envio
    // (revEd/provPend so entram pela fusao ou pela propria nota), entao o
    // residuo e inocuo — reaplica na origem o estado que ja esta la.
    if (modo == 1 && res && v[i].movidaDe) {
      DiarioEntrada r = v[i];
      r.quando = v[i].movidaDe;
      r.movidaDe = 0;
      r.flags &= (unsigned short)~(J_MOVIDA | J_RESTAURA);
      res[nRes++] = r;
    }
  }
  for (i = 0; i < nRes; i++) v[w++] = res[i];
  free(res);
  // O cancelamento so vale se a regravacao persistiu: confirmar com o
  // journal velho intacto no disco faria a pendencia reaparecer no restart
  // depois de um desfazer que "deu certo". Falha de escrita = nada confirmado.
  // O residuo reemitido compensa a contagem — o que decide e ter MORTO
  // alguma pendencia, nao o total final de registros.
  if (matou) {
    if (pendGravarArquivo(p, v, w)) { pendAtualizarContagem(p, v, w); free(v); return 1; }
    free(v);
    return -1;
  }
  free(v);
  return 0;
}

// Aplica o estado autoritativo da edicao antes de liberar o envio. Dados
// opacos continuam no caminho de adicao/fusao do journal.
static int pendAplicarEdicaoSemTrava(int p, Loja *L, const DiarioEntrada *x) {
  int k = acharEntExata(L, x->id, x->temporada, x->episodio, x->quando);
  if (x->flags & J_ENTREGAR)
    return k >= 0 && !fonteBloqueada(L, &L->ent[k]) && L->ent[k].nota == x->nota10;

  if (k < 0 && (x->flags & J_MOVIDA) && x->movidaDe) {
    k = acharEntExata(L, x->id, x->temporada, x->episodio, x->movidaDe);
    if (k < 0 && acharDel(L, x->id, x->temporada, x->episodio, x->movidaDe) >= 0) {
      DiarioEntrada restaurada = *x;
      Ent nova;
      restaurada.flags &= ~J_MASCARA;
      if (deEntrada(L, &restaurada, &nova, 1) < 0 || fonteBloqueada(L, &nova)) return 0;
      // A origem ja foi tombstonada. Insere a ocorrencia movida como
      // distinta, mesmo quando outra sessao cai na janela de fusao.
      return adicionarNovaSemTrava(p, L, &nova, 1, 0) == 1;
    }
  } else if (k < 0 && (x->flags & J_EXATA) && !(x->flags & J_MOVIDA) && x->nota10) {
    // A edicao pode ter sido gravada antes do primeiro flush da sessao.
    // So reconstrui pela copia do journal quando as duas particoes provam
    // a ausencia e nao existe uma sessao possivelmente fundida em outra data.
    if (L->bloqueado || L->novoBloqueado || L->dedupePend) return 0;
    int ti = acharTit(L, x->id);
    for (int i = 0; ti >= 0 && i < L->n; i++) {
      const Ent *y = &L->ent[i];
      if (y->tit == ti && y->t == x->temporada && y->e == x->episodio &&
          llabs(y->quando - x->quando) < DIARIO_JANELA_S) return 0;
    }
    DiarioEntrada restaurada = *x;
    Ent nova;
    restaurada.flags &= ~J_MASCARA;
    if (deEntrada(L, &restaurada, &nova, 1) < 0) return 0;
    return adicionarNovaSemTrava(p, L, &nova, 1, 0) == 1;
  } else if (k < 0 && !(x->flags & J_EXATA) && !x->revEd) {
    // Compatibilidade com a movida antiga, que so gravava a data nova.
    for (int i = 0; i < L->n; i++) {
      Ent *y = &L->ent[i];
      if (y->t != x->temporada || y->e != x->episodio || strcmp(L->tit[y->tit].id, x->id))
        continue;
      if (k >= 0) return 0;   // mais de uma origem possivel
      k = i;
    }
  }
  if (k < 0 || fonteBloqueada(L, &L->ent[k])) return 0;
  if ((x->flags & J_RESTAURA) && L->ent[k].quando == x->movidaDe &&
      !reabrirDataSemTrava(p, L, x->id, x->temporada, x->episodio, x->quando))
    return 0;

  Ent *y = &L->ent[k];
  Ent antes = *y;
  unsigned short fl = (unsigned short)((x->flags & ~(J_MASCARA | DIARIO_F_REVER)) |
                                       (y->flags & DIARIO_F_REVER));
  int moveu = y->quando != x->quando;
  if (moveu || x->movidaDe)
    registrarDelSubir(L, x->id, y->t, y->e, moveu ? y->quando : x->movidaDe,
                      L->nuvem == DIARIO_NUVEM_SIM);
  if (!y->seg) y->seg = x->seg;
  if (!y->durSeg) y->durSeg = x->durSeg;
  y->com |= x->comPerfis;
  if (moveu || y->nota != x->nota10 || y->tags != x->tags ||
      y->dormiuSeg != x->dormiuSeg || (y->flags & ~F_NUVEM) != fl ||
      antes.seg != y->seg || antes.durSeg != y->durSeg || antes.com != y->com) {
    int tit = y->tit, t = y->t, e = y->e;
    y->quando = x->quando;
    y->nota = x->nota10;
    y->tags = x->tags;
    y->dormiuSeg = x->dormiuSeg;
    y->flags = fl | F_NUVEM;
    if (moveu && L->n > 1) qsort(L->ent, (size_t)L->n, sizeof(Ent), cmpEnt);
    recalcularRever(L, tit, t, e);
    mudou(L);
    k = acharEntExata(L, x->id, t, e, x->quando);
    if (k >= 0) enfileirar(p, DIARIO_EV_ALTERADA, L, &L->ent[k]);
  }
  return 1;
}

// Replay: cada pendencia passa pelo mesmo caminho de uma escrita normal —
// fusao idempotente, registro de apagados e recusa de destino. O que entra
// (ou o que o registro de apagados barra) sai do journal; o resto fica para
// a proxima tentativa. Roda com a trava, no passo do laco principal, com
// folga de DIARIO_PEND_RETRY_S; os arquivos sao pequenos por natureza.
static void pendTentarSemTrava(int p) {
  Loja *L = &lojas[p];
  DiarioEntrada *v = NULL;
  int n, i, w = 0;
  if (!donoValido || pendRuim[p] || !L->carregado) return;
  revogRetentarSemTrava(p);
  if (pendRuim[p] || agora() < pendDepois[p] || (pendLido[p] && !pendN[p])) return;
  n = pendLerArquivo(p, &v);
  if (n < 0) return;
  pendAtualizarContagem(p, v, n);
  if (!n) { free(v); return; }
  for (i = 0; i < n; i++) {
    DiarioEntrada *x = &v[i];
    pendNormalizar(x);
    // Tombstone exato vence tanto a escrita local quanto a intencao externa.
    if (L->nDel > 0 && acharDel(L, x->id, x->temporada, x->episodio, x->quando) >= 0) {
      // So a volta explicita com a origem ainda viva pode reabrir a data.
      if (!(x->flags & J_RESTAURA) ||
          acharEntExata(L, x->id, x->temporada, x->episodio, x->movidaDe) < 0)
        continue;
    }
    if (pendEntradaAtiva(x)) {
      if (x->flags & J_EDICAO) {
        if (pendAplicarEdicaoSemTrava(p, L, x) && x->provPend)
          provDispararSemTrava(p, x);
      } else {
        (void)adicionarSemTrava(p, L, x, 1, 0, 1);
      }
    }
    v[w++] = *x;
  }
  if (w != n && pendGravarArquivo(p, v, w)) pendAtualizarContagem(p, v, w);
  if (pendN[p] > 0) pendDepois[p] = agora() + DIARIO_PEND_RETRY_S;
  free(v);
}

// Flush confirmado: a pendencia cuja ocorrencia ja esta em memoria acabou de
// ir para o arquivo principal — sai do journal. A que nao entrou (destino
// ainda sem espaco, ou apagada depois — o tombstone cuida) permanece.
static void pendLimparPersistidasSemTrava(int p) {
  Loja *L = &lojas[p];
  DiarioEntrada *v = NULL;
  int n, i, w = 0, mudouAlguma = 0;
  if (!donoValido || pendRuim[p] || !L->carregado) return;
  if (pendLido[p] && !pendArqN[p]) return;
  n = pendLerArquivo(p, &v);
  if (n < 0) return;
  pendAtualizarContagem(p, v, n);
  for (i = 0; i < n; i++) {
    DiarioEntrada x = v[i];
    pendNormalizar(&x);
    int k = (x.flags & J_EDICAO) ? acharEntExata(L, x.id, x.temporada, x.episodio, x.quando)
                              : acharEnt(L, x.id, x.temporada, x.episodio, x.quando);
    if (k < 0 || fonteBloqueada(L, &L->ent[k])) {
      v[w++] = v[i];
      continue;
    }
    if (x.movidaDe && L->delSujo) {
      // Retenta a finalizacao do journal quando a marca puder ir ao disco.
      L->sujo = 1;
      v[w++] = v[i];
      continue;
    }
    // A copia local ja foi confirmada. Manter so a entrega impede que a
    // espera pelo provedor reaplique tags/flags antigas em outro replay.
    if ((x.provPend || (x.flags & J_CONFIRMACAO)) && L->ent[k].nota == x.nota10) {
      if (!(v[i].flags & J_ENTREGAR)) mudouAlguma = 1;
      v[i].flags = (v[i].flags & ~(J_MOVIDA | J_RESTAURA)) | J_ENTREGAR;
      v[i].movidaDe = 0;
      v[w++] = v[i];
    }
  }
  if ((w != n || mudouAlguma) && pendGravarArquivo(p, v, w)) pendAtualizarContagem(p, v, w);
  free(v);
}

static void pendEsquecer(void) {
  memset(pendLido, 0, sizeof pendLido);
  memset(pendN, 0, sizeof pendN);
  memset(pendArqN, 0, sizeof pendArqN);
  memset(pendRuim, 0, sizeof pendRuim);
  memset(pendDepois, 0, sizeof pendDepois);
}

static void lerNuvem(void) {
  char *b, *s;
  if (nuvemLida) return;
  nuvemLida = 1;
  if (!donoValido) return;
  { char nome[64];
    snprintf(nome, sizeof nome, "diario-nuvem-%08x.txt", donoHash);
    b = dados_ler(nome);
  }
  if (!b) return;
  for (s = b; s && *s;) {
    int p, v, pend = 0;
    if (sscanf(s, "p%d=%d,%d", &p, &v, &pend) >= 2 && p >= 1 && p < NPERFIS && v >= 0 && v <= 2) {
      lojas[p].nuvem = v;
      lojas[p].consentPendente = pend > 0 && pend <= DIARIO_PEND_NOVA ? pend : pend != 0;
    }
    s = strchr(s, '\n'); if (s) s++;
  }
  free(b);
}

typedef struct {
  int *v;                         // indice em L->ent + 1; 0 = vazio
  int cap;                        // potencia de dois, transitorio do carregamento
  int n;
} EntIdx;

static unsigned long long entChaveHash(const Ent *x) {
  unsigned long long h = 1469598103934665603ULL;
  h = (h ^ (unsigned)x->tit) * 1099511628211ULL;
  h = (h ^ (unsigned)(unsigned short)x->t) * 1099511628211ULL;
  h = (h ^ (unsigned)(unsigned short)x->e) * 1099511628211ULL;
  h = (h ^ (unsigned long long)x->quando) * 1099511628211ULL;
  h = (h ^ (unsigned)x->fonte) * 1099511628211ULL;
  return h;
}

static int entIdxInserirTodos(EntIdx *idx, Loja *L) {
  int i;
  for (i = 0; i < L->n; i++) {
    unsigned long long h = entChaveHash(&L->ent[i]) & (unsigned long long)(idx->cap - 1);
    while (idx->v[h]) h = (h + 1) & (unsigned long long)(idx->cap - 1);
    idx->v[h] = i + 1;
  }
  idx->n = L->n;
  return 1;
}

static int entIdxGarantir(EntIdx *idx, Loja *L) {
  int cap = idx->cap;
  if (!cap) cap = 1024;
  while ((idx->n + 1) * 2 >= cap) cap *= 2;
  if (cap == idx->cap) return 1;
  { int *v = calloc((size_t)cap, sizeof(int));
    if (!v) return 0;
    free(idx->v);
    idx->v = v; idx->cap = cap;
    return entIdxInserirTodos(idx, L);
  }
}

// Acha exatamente (titulo interno, temporada, episodio, instante, particao).
// Devolve o
// indice ou -1; `vazio` recebe a posicao de insercao quando nao achou.
static int entIdxAchar(EntIdx *idx, Loja *L, const Ent *x, unsigned long long *vazio) {
  unsigned long long h;
  if (!idx->v || !idx->cap) return -1;
  h = entChaveHash(x) & (unsigned long long)(idx->cap - 1);
  while (idx->v[h]) {
    Ent *a = &L->ent[idx->v[h] - 1];
    if (a->tit == x->tit && a->t == x->t && a->e == x->e && a->quando == x->quando &&
        a->fonte == x->fonte)
      return idx->v[h] - 1;
    h = (h + 1) & (unsigned long long)(idx->cap - 1);
  }
  if (vazio) *vazio = h;
  return -1;
}

// Insere uma linha lida de arquivo. Se o mesmo par exato aparecer nas duas
// particoes por edicao externa, as duas permanecem porque o conflito e incerto;
// em operacao normal as particoes sao disjuntas. O indice evita custo quadratico.
static int inserirEntLida(Loja *L, EntIdx *idx, const Ent *x) {
  unsigned long long h = 0;
  int i;
  if (!entIdxGarantir(idx, L)) return 0;
  i = entIdxAchar(idx, L, x, &h);
  if (i >= 0) {
    L->ent[i] = *x;
    return 1;
  }
  if (L->n == L->cap) {
    int cap = L->cap ? L->cap * 2 : 256;
    Ent *v = realloc(L->ent, sizeof(Ent) * (size_t)cap);
    if (!v) return 0;
    L->ent = v; L->cap = cap;
  }
  L->ent[L->n] = *x;
  idx->v[h] = L->n + 1;
  idx->n++;
  L->n++;
  return 1;
}

static int linhasDiarioValidas(char *s) {
  for (; s && *s;) {
    char *nl = strchr(s, '\n');
    DiarioEntrada d;
    // Toda linha gravada termina em LF. Uma linha final sem LF pode ser
    // truncamento mesmo quando os campos visiveis ainda parecem validos.
    if (!nl) return 0;
    *nl = 0;
    if (!*s || !diario_ler_linha(s, &d)) return 0;
    s = nl + 1;
  }
  return 1;
}

// Le entradas depois do cabecalho. `s` pertence ao buffer e pode ser cortado
// nos fins de linha. Linhas invalidas marcam `ruim`, mas nao impedem a parte
// valida de aparecer em memoria.
static void carregarLinhas(Loja *L, EntIdx *idx, char *s, int *ruim, int fonte) {
  for (; s && *s;) {
    char *nl = strchr(s, '\n');
    DiarioEntrada d;
    if (nl) *nl = 0;
    if (!*s || !diario_ler_linha(s, &d)) {
      *ruim = 1;
    } else if (d.temporada || d.episodio ? acharDel(L, d.id, d.temporada, d.episodio, d.quando) >= 0
                                         : acharDel(L, d.id, 0, 0, d.quando) >= 0) {
      // Tombstone duravel do instante exato: a remocao foi aceita e gravada,
      // a ocorrencia nao reaparece nem se o arquivo ainda a contem.
    } else {
      Ent x; int ti;
      memset(&x, 0, sizeof x);
      ti = criarTit(L, d.id, d.tipo);
      if (ti < 0) *ruim = 1;
      else {
        if (d.tmdb && !L->tit[ti].tmdb) L->tit[ti].tmdb = d.tmdb;
        x.tit = ti; x.fonte = (unsigned char)fonte;
        x.quando = d.quando; x.seg = d.seg; x.cor = (int)d.cor;
        x.dormiuSeg = d.dormiuSeg; x.durSeg = d.durSeg;
        x.t = d.temporada; x.e = d.episodio; x.hora = d.hora;
        x.flags = d.flags; x.tags = d.tags; x.nota = d.nota10; x.com = d.comPerfis;
        x.origem = (unsigned char)d.origem;
        if (!inserirEntLida(L, idx, &x)) { *ruim = 1; break; }
      }
    }
    s = nl ? nl + 1 : NULL;
  }
}

// Fusao propria da dedupe de carga: nao usa a semantica de pull da nuvem.
// A gemea nasceu mais tarde, entao seus campos preenchidos prevalecem, mas
// marcas do principal nunca sao apagadas. Bits sao unidos; REVER/F_NUVEM do
// arquivo lateral nunca atravessam para o principal.
static int fundirGemea(Ent *y, const Ent *x) {
  Ent antes = *y;
  int novoManda = diario_regra_confianca((char)x->origem) > diario_regra_confianca((char)y->origem);
  if (novoManda) {
    y->origem = x->origem;
    if (x->seg) y->seg = x->seg;
    if (x->hora >= 0) y->hora = x->hora;
    if (x->cor) y->cor = x->cor;
    if (x->durSeg) y->durSeg = x->durSeg;
  } else {
    if (!y->seg) y->seg = x->seg;
    if (y->hora < 0) y->hora = x->hora;
    if (!y->cor) y->cor = x->cor;
    if (!y->durSeg) y->durSeg = x->durSeg;
  }
  if (x->nota) y->nota = x->nota;
  if (x->dormiuSeg) y->dormiuSeg = x->dormiuSeg;
  y->com |= x->com;
  y->tags |= x->tags;
  y->flags |= (unsigned short)(x->flags & 0x7fff & ~(DIARIO_F_REVER | DIARIO_F_DATA_APROX | DIARIO_F_PARCIAL));
  // Estados negativos nunca se propagam de uma so versao: uma sessao completa
  // nao vira parcial/aproximada por causa da gemea menos confiavel.
  if (!(x->flags & DIARIO_F_PARCIAL)) y->flags &= (unsigned short)~DIARIO_F_PARCIAL;
  if (!(x->flags & DIARIO_F_DATA_APROX)) y->flags &= (unsigned short)~DIARIO_F_DATA_APROX;
  return memcmp(&antes, y, sizeof antes) != 0;
}

static Loja *carregar(int p) {
  Loja *L = &lojas[p];
  char nome[96], *b = NULL, *s;
  size_t tamB = 0;
  DadosLerEstado est = DADOS_LER_ERRO;
  EntIdx idx = {0};
  lerNuvem();
  if (L->carregado) return L;
  L->carregado = 1;
  if (!L->geracao) L->geracao = 1;
  if (!donoValido) return L;
  refazerHash(L);
  lerDel(p, L);

  // As particoes sao independentes e disjuntas. O principal legivel entra como
  // FONTE_PRINCIPAL; a lateral valida entra como FONTE_LATERAL. Nao ha espelho
  // nem autoridade de um sobre o outro: uma falha passageira de leitura em um
  // arquivo nunca transforma o outro em substituto completo.
  b = dados_ler_bytes(nomeArquivo(p, donoArquivoHex, nome, sizeof nome), &tamB, &est);
  if (!b) {
    if (est == DADOS_LER_ERRO) L->bloqueado = 1;
  } else {
    if (!donoDoArquivo(b, donoTextoHex) || memchr(b, 0, tamB)) {
      L->bloqueado = 1;
    } else {
      int ruim = 0;
      char *prova;
      s = strchr(b, '\n');
      prova = strdup(s ? s + 1 : "");
      // Com linha ruim, a parte valida ainda pode aparecer porque o principal
      // e insubstituivel; `bloqueado` impede qualquer gravacao por cima.
      if (!prova || !linhasDiarioValidas(prova)) L->bloqueado = 1;
      carregarLinhas(L, &idx, s ? s + 1 : NULL, &ruim, FONTE_PRINCIPAL);
      if (ruim) L->bloqueado = 1;
      free(prova);
    }
  }
  free(b);

  { char novoNome[96], *novo, *sn;
    size_t tamNovo = 0;
    DadosLerEstado estNovo = DADOS_LER_ERRO;
    novo = dados_ler_bytes(nomeArquivoNovo(p, donoArquivoHex, novoNome, sizeof novoNome), &tamNovo, &estNovo);
    if (novo) {
      if (!donoDoArquivo(novo, donoTextoHex) || memchr(novo, 0, tamNovo)) {
        L->novoBloqueado = 1;
      } else {
        char *prova;
        sn = strchr(novo, '\n');
        prova = strdup(sn ? sn + 1 : "");
        // A lateral so contem entradas da propria particao. Se qualquer linha
        // esta ruim, ela inteira fica so preservada: validade parcial nao pode
        // criar uma segunda versao parcial do historico.
        if (!prova || !linhasDiarioValidas(prova)) L->novoBloqueado = 1;
        else {
          int ruimNovo = 0;
          L->temNovo = 1;
          carregarLinhas(L, &idx, sn ? sn + 1 : NULL, &ruimNovo, FONTE_LATERAL);
          if (ruimNovo) L->novoBloqueado = 1;
        }
        free(prova);
      }
    } else if (estNovo == DADOS_LER_ERRO) {
      L->novoBloqueado = 1;
    }
    free(novo);
  }

  // Uma reimportacao feita enquanto o principal estava ilegivel pode ter
  // criado na lateral a mesma ocorrencia exata que ja existia no principal.
  // Quando o principal volta sao e gravavel, fundir os campos na copia dele e
  // remover a gemea lateral e seguro: a ocorrencia permanece no principal e a
  // lateral sera regravada sem o duplicado. Com principal bloqueado/incerto,
  // nada e descartado.
  if (!L->bloqueado && L->n > 1) {
    unsigned char *remover = calloc((size_t)L->n, 1);
    int i, w = 0, limpar = 0;
    if (remover) {
      for (i = 0; i < L->n; i++) {
        Ent chave, *lat = &L->ent[i];
        unsigned long long h = 0;
        int j;
        if (lat->fonte != FONTE_LATERAL) continue;
        chave = *lat;
        chave.fonte = FONTE_PRINCIPAL;
        j = entIdxAchar(&idx, L, &chave, &h);
        if (j >= 0) {
          if (fundirGemea(&L->ent[j], lat)) L->ent[j].flags |= F_NUVEM;
          remover[i] = 1;
          limpar = 1;
        }
      }
      if (limpar) {
        for (i = 0; i < L->n; i++) {
          if (remover[i]) continue;
          if (w != i) L->ent[w] = L->ent[i];
          w++;
        }
        L->n = w;
        L->dedupePend = 1;
        mudou(L);
      }
      free(remover);
    }
  }

  free(idx.v);

  // O arquivo e gravado em ordem, mas uma edicao a mao (ou versao futura) nao
  // pode quebrar o "vetor por data" de que as consultas dependem.
  if (L->n > 1) {
    qsort(L->ent, (size_t)L->n, sizeof(Ent), cmpEnt);
    // A carga pode reunir um rewatch feito na lateral enquanto o principal
    // estava fora. Recalcula a invariante depois de ordenar; sem marcar envio
    // pendente, porque isso apenas reconstroi o estado derivado do arquivo.
    recalcularReverTudo(L, 0);
  }
  if (L->n > DIARIO_MAX) {
    memmove(L->ent, L->ent + (L->n - DIARIO_MAX), sizeof(Ent) * DIARIO_MAX);
    L->n = DIARIO_MAX;
    L->bloqueado = 1;           // havia mais historico do que a memoria representa
    L->novoBloqueado = 1;       // lateral truncada nunca pode ser regravada por cima
  }
  L->agSujo = 1;
  return L;
}

static int acharEnt(Loja *L, const char *id, int t, int e, long long quando) {
  int ti = acharTit(L, id), i, melhor = -1;
  if (ti < 0) return -1;
  for (i = L->n - 1; i >= 0; i--) {
    Ent *x = &L->ent[i];
    if (x->tit != ti || x->t != t || x->e != e) continue;
    if (!quando) return i;               // a mais recente (vetor por data)
    if (x->quando == quando) return i;
    if (melhor < 0) {
      long long d = x->quando - quando; if (d < 0) d = -d;
      if (d < 60) melhor = i;            // tolera arredondamento de segundos
    }
  }
  return melhor;
}

// Insere mantendo a ordem por data. Devolve o indice.
static int inserirEnt(Loja *L, const Ent *x) {
  int i;
  if (L->n >= DIARIO_MAX) return -1;
  if (L->n == L->cap) {
    int cap = L->cap ? L->cap * 2 : 256;
    Ent *v;
    if (cap > DIARIO_MAX) cap = DIARIO_MAX;
    if (cap <= L->n) return -1;
    v = realloc(L->ent, sizeof(Ent) * (size_t)cap);
    if (!v) return -1;
    L->ent = v; L->cap = cap;
  }
  i = L->n;
  while (i > 0 && L->ent[i - 1].quando > x->quando) i--;
  memmove(&L->ent[i + 1], &L->ent[i], sizeof(Ent) * (size_t)(L->n - i));
  L->ent[i] = *x;
  L->n++;
  return i;
}

// Funde `x` em `y` (y ja existe). Devolve 1 se algo mudou em y.
static int fundir(Ent *y, const Ent *x, int marcarNuvem) {
  Ent antes = *y;
  int novoManda = diario_regra_confianca((char)x->origem) > diario_regra_confianca((char)y->origem);
  if (!marcarNuvem && !(y->flags & F_NUVEM) && y->quando == x->quando) {
    // Atualizacao vinda da nuvem sobre entrada ja sincronizada: merge por campo
    // (nao zera campos preenchidos quando a nuvem vier 0/vazio).
    if (diario_regra_confianca((char)x->origem) >= diario_regra_confianca((char)y->origem))
      y->origem = x->origem;
    if (x->seg) y->seg = x->seg;
    if (x->hora >= 0) y->hora = x->hora;
    if (x->cor) y->cor = x->cor;
    if (x->durSeg) y->durSeg = x->durSeg;
    if (x->nota) y->nota = x->nota;
    if (x->tags) y->tags = x->tags;
    if (x->dormiuSeg) y->dormiuSeg = x->dormiuSeg;
    y->com |= x->com;
    y->flags = (unsigned short)((x->flags & 0x7fff & ~DIARIO_F_REVER) | (y->flags & DIARIO_F_REVER));
    return memcmp(&antes, y, sizeof antes) != 0;
  }
  if (novoManda) {
    y->origem = x->origem;
    if (x->quando) y->quando = x->quando;
    if (x->seg) y->seg = x->seg;
    if (x->hora >= 0) y->hora = x->hora;
    if (x->cor) y->cor = x->cor;
    if (x->durSeg) y->durSeg = x->durSeg;
    // Fonte com hora de verdade tira a "data aproximada".
    if (!(x->flags & DIARIO_F_DATA_APROX)) y->flags &= (unsigned short)~DIARIO_F_DATA_APROX;
  } else {
    if (!y->seg) y->seg = x->seg;
    if (y->hora < 0) y->hora = x->hora;
    if (!y->cor) y->cor = x->cor;
    if (!y->durSeg) y->durSeg = x->durSeg;
  }
  if (!y->nota) y->nota = x->nota;
  if (!y->dormiuSeg) y->dormiuSeg = x->dormiuSeg;
  y->com |= x->com;
  y->tags |= x->tags;
  y->flags |= (unsigned short)(x->flags & ~(DIARIO_F_REVER | DIARIO_F_DATA_APROX | DIARIO_F_PARCIAL));
  // PARCIAL so sobrevive se as duas forem parciais (uma vez completa ganha).
  if (!(x->flags & DIARIO_F_PARCIAL)) y->flags &= (unsigned short)~DIARIO_F_PARCIAL;
  if (memcmp(&antes, y, sizeof antes)) { if (marcarNuvem) y->flags |= F_NUVEM; return 1; }
  return 0;
}

static int deEntrada(Loja *L, const DiarioEntrada *e, Ent *x, int marcarNuvem) {
  char id[DIARIO_ID_MAX];
  int t = 0, ep = 0, ti;
  char tipo;
  diario_separar_id(e->id, id, sizeof id, &t, &ep);
  if (!diario_id_linha_valido(id)) return -1;
  if (e->temporada || e->episodio) { t = e->temporada; ep = e->episodio; }
  tipo = e->tipo ? e->tipo : ((t || ep) ? DIARIO_SERIE : DIARIO_FILME);
  ti = criarTit(L, id, tipo);
  if (ti < 0) return -1;
  if (tipo == DIARIO_SERIE) L->tit[ti].tipo = DIARIO_SERIE;
  if (e->tmdb > 0 && !L->tit[ti].tmdb) L->tit[ti].tmdb = e->tmdb;
  memset(x, 0, sizeof *x);
  x->tit = ti; x->t = (short)t; x->e = (short)ep;
  x->quando = e->quando > 0 ? e->quando : agora();
  x->seg = e->seg > 0 ? e->seg : 0;
  x->hora = (e->hora >= 0 && e->hora <= 167) ? e->hora : -1;
  x->nota = e->nota10 <= 10 ? e->nota10 : 10;
  x->com = e->comPerfis;
  x->flags = (unsigned short)((e->flags & 0x7fff & ~DIARIO_F_REVER) | (marcarNuvem ? F_NUVEM : 0));
  x->tags = e->tags;
  x->cor = (int)(e->cor & 0xffffffu);
  x->dormiuSeg = e->dormiuSeg; x->durSeg = e->durSeg;
  x->origem = (unsigned char)(diario_regra_confianca(e->origem) ? e->origem : DIARIO_ORIG_MANUAL);
  // Entrada criada com o principal ilegivel/incerto nasce na lateral. Com o
  // principal sao ela nasce nele; as particoes nunca se misturam na fusao.
  x->fonte = L->bloqueado ? FONTE_LATERAL : FONTE_PRINCIPAL;
  return 0;
}

static int adicionarNovaSemTrava(int p, Loja *L, const Ent *x, int avisar, int lote) {
  if (inserirEnt(L, x) < 0) return ADICIONAR_SEM_DESTINO;
  if (x->fonte == FONTE_LATERAL) L->temNovo = 1;
  if (!lote) recalcularRever(L, x->tit, x->t, x->e);
  mudou(L);
  if (avisar) {
    int k = acharEntExata(L, L->tit[x->tit].id, x->t, x->e, x->quando);
    if (k >= 0) enfileirar(p, DIARIO_EV_NOVA, L, &L->ent[k]);
  }
  return 1;
}

// Sem trava: o chamador ja segura. Devolve 1 nova, 0 fundida, -1 erro.
static int adicionarSemTrava(int p, Loja *L, const DiarioEntrada *e, int avisar, int lote, int marcarNuvem) {
  Ent x;
  int i, lo, hi;
  if (deEntrada(L, e, &x, marcarNuvem) < 0) return -1;
  // Quando a particao de destino tambem esta incerta, nao existe gravacao
  // segura possivel neste formato. Recusar e melhor do que aceitar uma
  // entrada que morreria apenas em memoria.
  if (fonteBloqueada(L, &x)) return ADICIONAR_SEM_DESTINO;
  if (x.fonte == FONTE_LATERAL) L->temNovo = 1;
  // Tombstone do instante exato manda para a fusao passiva (!marcarNuvem) e
  // para a importacao da conta: o retry de uma importacao parcial nao pode
  // ressuscitar o que a pessoa apagou. A acao deliberada da pessoa (player,
  // manual) continua limpando o tombstone — ver diario_apagar.
  if (L->nDel > 0 && acharDel(L, L->tit[x.tit].id, x.t, x.e, x.quando) >= 0 &&
      (!marcarNuvem || x.origem == DIARIO_ORIG_CONTA)) return 0;
  if (marcarNuvem && x.origem != DIARIO_ORIG_CONTA && L->nDel > 0) removerDel(L, L->tit[x.tit].id, x.t, x.e, x.quando);
  // So a janela de +-6 h importa: busca binaria ate o comeco dela.
  lo = 0; hi = L->n;
  while (lo < hi) {
    int m = (lo + hi) / 2;
    if (L->ent[m].quando <= x.quando - DIARIO_JANELA_S) lo = m + 1; else hi = m;
  }
  for (i = lo; i < L->n && L->ent[i].quando < x.quando + DIARIO_JANELA_S; i++) {
    Ent *y = &L->ent[i];
    if (fonteBloqueada(L, y)) continue;
    if (y->tit != x.tit || y->t != x.t || y->e != x.e) continue;
    {
      if (fundir(y, &x, marcarNuvem)) {
        Ent copia = *y;
        // A data pode ter mudado: reposiciona.
        memmove(&L->ent[i], &L->ent[i + 1], sizeof(Ent) * (size_t)(L->n - i - 1));
        L->n--;
        inserirEnt(L, &copia);
        if (!lote) recalcularRever(L, copia.tit, copia.t, copia.e);
        mudou(L);
        if (avisar) {
          int k = acharEnt(L, L->tit[copia.tit].id, copia.t, copia.e, copia.quando);
          if (k >= 0) enfileirar(p, DIARIO_EV_ALTERADA, L, &L->ent[k]);
        }
      }
      return 0;
    }
  }
  return adicionarNovaSemTrava(p, L, &x, avisar, lote);
}

// ------------------------------------------------------------------ API

void diario_iniciar(void) {
  pthread_mutex_lock(&trava);
  lerNuvem();
  pthread_mutex_unlock(&trava);
}

int diario_adicionar(int perfil, const DiarioEntrada *e) {
  int p = perfilReal(perfil), r, sujoDel;
  Loja *L;
  if (!e) return -1;
  pthread_mutex_lock(&trava);
  L = carregar(p);
  r = adicionarSemTrava(p, L, e, 1, 0, 1);
  // Fontes opacas (player, sono, manual) nao tem como a pessoa perceber e
  // repetir: a recusa vai para o journal duravel e o replay entrega quando
  // houver destino seguro. A recusa continua saindo como erro ao chamador.
  if (r == ADICIONAR_SEM_DESTINO &&
      (e->origem == DIARIO_ORIG_PLAYER || e->origem == DIARIO_ORIG_MANUAL))
    pendAdicionarSemTrava(p, e, 0, 0);
  sujoDel = L->delSujo;
  pthread_mutex_unlock(&trava);
  if (sujoDel) gravarDel(p);
  return r == ADICIONAR_SEM_DESTINO ? -1 : r;
}

static int adicionarLoteInterno(int perfil, const DiarioEntrada *v, int n, unsigned dono, int marcarNuvem) {
  int p = perfilReal(perfil), i, novas = 0, erro = 0, sujoDel;
  unsigned g;
  Loja *L;
  if (!v || n <= 0) return 0;
  pthread_mutex_lock(&trava);
  if (dono != donoGeracao) { pthread_mutex_unlock(&trava); return 0; }
  L = carregar(p);
  g = L->geracao;
  for (i = 0; i < n; i++) {
    int r = adicionarSemTrava(p, L, &v[i], 0, 1, marcarNuvem);
    if (r > 0) novas++;
    else if (r == ADICIONAR_SEM_DESTINO) erro = 1;
  }
  if (L->geracao != g) { recalcularReverTudo(L, marcarNuvem); recarregarPend[p] = 1; }
  sujoDel = L->delSujo;
  pthread_mutex_unlock(&trava);
  if (sujoDel) gravarDel(p);
  // Duplicata fundida nao e erro; recusa de gravacao segura sim. O importador
  // precisa desse sinal para nao transformar itens nao persistidos em cursor.
  return erro ? -1 : novas;
}

int diario_adicionar_lote(int perfil, const DiarioEntrada *v, int n) {
  return diario_adicionar_lote_se_dono(perfil, v, n, diario_dono_geracao());
}

int diario_adicionar_lote_se_dono(int perfil, const DiarioEntrada *v, int n, unsigned dono) {
  return adicionarLoteInterno(perfil, v, n, dono, 1);
}

// Restauracao vinda do cofre: entra no historico sem virar envio pendente de novo.
int diario_adicionar_lote_nuvem(int perfil, const DiarioEntrada *v, int n, unsigned dono) {
  return adicionarLoteInterno(perfil, v, n, dono, 0);
}

int diario_trakt_cursor(int perfil, long long cursor, unsigned dono) {
  char nome[48], valor[32];
  int p = perfilReal(perfil), ok = 0;
  snprintf(valor, sizeof valor, "%lld\n", cursor);
  pthread_mutex_lock(&trava);
  // Cursor e Diario precisam andar juntos. Se as duas particoes estao
  // incertas, as entradas foram recusadas; avancar aqui as pularia para
  // sempre na proxima importacao.
  if (donoValido && dono == donoGeracao) carregar(p);
  if (donoValido && dono == donoGeracao &&
      !(lojas[p].bloqueado && lojas[p].novoBloqueado)) {
    snprintf(nome, sizeof nome, "diario-trakt-%08x-p%d.txt", donoHash, p);
    ok = dados_gravar(nome, valor);
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int diario_simkl_cursor(int perfil, long long cursor, unsigned dono) {
  char nome[48], valor[32];
  int p = perfilReal(perfil), ok = 0;
  snprintf(valor, sizeof valor, "%lld\n", cursor);
  pthread_mutex_lock(&trava);
  // Mesma regra do cursor Trakt: sem particao segura, avancar aqui pularia
  // na proxima importacao os itens que acabaram de ser recusados.
  if (donoValido && dono == donoGeracao) carregar(p);
  if (donoValido && dono == donoGeracao &&
      !(lojas[p].bloqueado && lojas[p].novoBloqueado)) {
    snprintf(nome, sizeof nome, "diario-simkl-%08x-p%d.txt", donoHash, p);
    ok = dados_gravar(nome, valor);
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

typedef enum { M_NOTA, M_NOTA_LOCAL, M_FLAGS, M_TAGS, M_DATA, M_APAGAR } Mexida;

static int mexer(int perfil, const char *idEnt, int t, int e, long long quando,
                 Mexida m, unsigned a, unsigned b, long long novo, unsigned dono) {
  int p = perfilReal(perfil), i, ok = 0;
  long long mexidaQuando = 0;
  char id[DIARIO_ID_MAX];
  int t2 = 0, e2 = 0;
  Loja *L;
  diario_separar_id(idEnt, id, sizeof id, &t2, &e2);
  if (!t && !e) { t = t2; e = e2; }
  int mexeDel = m == M_APAGAR || m == M_DATA;
  if (mexeDel) pthread_mutex_lock(&delArqTrava);
  pthread_mutex_lock(&trava);
  if (m == M_DATA && dono != donoGeracao) {
    pthread_mutex_unlock(&trava);
    pthread_mutex_unlock(&delArqTrava);
    return 0;
  }
  L = carregar(p);
  // Enquanto uma gemea lateral ainda nao saiu do disco, uma edicao no
  // principal poderia ser revertida por essa copia se a limpeza falhasse no
  // meio. Recusar devolve 0 ao chamador: nada finge ter sido salvo.
  if (L->dedupePend) goto fim;
  i = acharEnt(L, id, t, e, quando);
  if (i >= 0 && fonteBloqueada(L, &L->ent[i])) i = -1;
  if (i >= 0 && m != M_APAGAR) {
    // Write-ahead: a edicao so pode ser confirmada se houver copia duravel
    // dela. O flush e postergado e a memoria morre com o processo, entao a
    // copia e o journal — gravado ANTES de mutar. Sem journal, recusa limpa:
    // nada de confirmar nem sincronizar o que nao foi salvo em lugar algum.
    // J_EDICAO marca a pendencia como estado autoritativo: no
    // replay ela manda nos campos editaveis; uma adicao pendente nunca
    // sobrescreve escolhas mais novas.
    Ent virt = L->ent[i];
    mexidaQuando = virt.quando;
    DiarioEntrada ed;
    int muda = 1;
    switch (m) {
      case M_NOTA:
      case M_NOTA_LOCAL: virt.nota = (unsigned char)(a > 10 ? 10 : a); break;
      case M_FLAGS: {
        unsigned liga = a & 0x7fffu & ~(unsigned)(DIARIO_F_REVER | J_MASCARA);
        unsigned desl = b & 0x7fffu & ~(unsigned)(DIARIO_F_REVER | J_MASCARA);
        virt.flags = (unsigned short)((virt.flags | liga) & ~desl);
        if (!(virt.flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS))) virt.dormiuSeg = 0;
        break;
      }
      case M_TAGS: virt.tags = (unsigned short)a; break;
      case M_DATA:
        if (novo == virt.quando) { ok = 1; goto fim; }
        if (novo <= 0 || acharEntExata(L, id, t, e, novo) >= 0) goto fim;
        virt.quando = novo;
        virt.flags &= (unsigned short)~DIARIO_F_DATA_APROX;
        break;
      default: muda = 0; break;
    }
    if (muda && memcmp(&virt, &L->ent[i], sizeof virt)) {
      paraPublica(L, &virt, &ed);
      ed.flags |= J_EDICAO | J_EXATA;
      if (m == M_DATA) {
        ed.flags |= J_MOVIDA;
        if (acharDel(L, id, t, e, novo) >= 0) ed.flags |= J_RESTAURA;
        ed.movidaDe = L->ent[i].quando;
      }
      // intencao de envio no MESMO registro duravel: revisao persistente
      // propria desta edicao + destino e vinculo. Se o contador falhar,
      // o journal ainda pode aceitar a edicao local sem envio.
      if (m == M_NOTA) {
        ed.revEd = revEdicaoProxima(p);
        if (ed.revEd) provPrepararSemTrava(p, &ed);
      }
      int gravou = pendAdicionarSemTrava(p, &ed, ed.movidaDe, m == M_NOTA || m == M_NOTA_LOCAL);
      if (gravou <= 0) {
        ok = gravou;
        goto fim;
      }
      if (!pendAplicarEdicaoSemTrava(p, L, &ed)) {
        // A copia duravel foi gravada antes da aplicacao; se a aplicacao
        // falha, a intencao tem de sair do journal na mesma transacao, senao
        // o replay executaria uma edicao que a pessoa viu ser recusada.
        // Se o cancelamento tambem falha, a intencao continua duravel e o
        // replay vai aplica-la: devolver 2 (pendente) em vez de mentir recusa
        // ou confirmacao — a data visivel ainda e a antiga ate o replay.
        // pendCancelarSemTrava e tri-valor desde a reconstrucao do replay:
        // 1 cancelou, 0 nao havia o que cancelar, -1 falhou. So o cancelamento
        // comprovado limpa a recusa; qualquer outro resultado deixa a intencao
        // duravel e o contrato visivel e 2 (pendente).
        if (pendCancelarSemTrava(p, ed.id, ed.temporada, ed.episodio, ed.quando, 1) > 0) goto fim;
        ok = 2;
        goto fim;
      }
      if (ed.provPend) provDispararSemTrava(p, &ed);
    }
    ok = 1;
  } else if (i >= 0) {
    Ent c = L->ent[i];
    mexidaQuando = c.quando;
    // A marca duravel impede que a edicao, o arquivo principal antigo ou
    // uma importacao da conta tragam a ocorrencia apagada de volta.
    if (!registrarDelDuravel(p, L, id, t, e, c.quando)) goto fim;
    enfileirar(p, DIARIO_EV_APAGADA, L, &c);
    memmove(&L->ent[i], &L->ent[i + 1], sizeof(Ent) * (size_t)(L->n - i - 1));
    L->n--;
    recalcularRever(L, c.tit, c.t, c.e);
    mudou(L);
    ok = 1;
  }
  // A pessoa removeu a ocorrencia (ou tirou a marca de sono): pendencias da
  // MESMA vez (dentro da janela de fusao do instante exato) morrem junto,
  // senao o replay as ressuscitaria. Uma vez distinta fora da janela fica.
  if (ok && m == M_APAGAR)
    pendCancelarSemTrava(p, id, t, e, mexidaQuando, 0);
  // A ocorrencia pode existir SO como intencao no journal (recusada por
  // diario cheio — o visto em grupo desfeito e o caso): sem este cancelamento
  // o replay a adicionaria depois do desfazer. Nada de tombstone nem evento
  // aqui — nunca houve ocorrencia duravel a proteger.
  if (!ok && m == M_APAGAR && i < 0)
    ok = pendCancelarSemTrava(p, id, t, e, quando, 0) > 0;
  else if (ok && m == M_FLAGS && (b & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)))
    pendCancelarSemTrava(p, id, t, e, mexidaQuando, 2);
fim:;
  int sujoDel = ok > 0 && L->delSujo;
  pthread_mutex_unlock(&trava);
  if (mexeDel) pthread_mutex_unlock(&delArqTrava);
  if (sujoDel) gravarDel(p);
  return ok;
}

int diario_definir_nota(int perfil, const char *id, int t, int e, long long q, int nota10) {
  if (nota10 < 0 || nota10 > 10) return 0;
  return mexer(perfil, id, t, e, q, M_NOTA, (unsigned)nota10, 0, 0, 0);
}
int diario_definir_nota_local(int perfil, const char *id, int t, int e, long long q, int nota10) {
  if (nota10 < 0 || nota10 > 10) return 0;
  return mexer(perfil, id, t, e, q, M_NOTA_LOCAL, (unsigned)nota10, 0, 0, 0);
}

int diario_provedor_confirmar(int destino, int perfil, unsigned dono,
                              const DiarioEntrada *nota, const char *vinculo) {
  DiarioEntrada *v = NULL, ed;
  int p = perfilReal(perfil), ok = 0;
  char atual[DIARIO_PROV_VINCULO_TAM];
  unsigned long long marca;
  if (destino < 0 || destino >= DIARIO_PROV_N || !nota || !nota->nota10 ||
      !vinculo || !*vinculo) return 0;
  unsigned bit = 1u << destino;
  pthread_mutex_lock(&trava);
  if (!donoValido || dono != donoGeracao || !provRegistrado ||
      !provCb.vinculo || !provCb.aplicavel || !provCb.enviar || (revogIncerta[p] & bit) ||
      !provCb.vinculo(destino, p, atual) || strcmp(vinculo, atual) ||
      !revogMarcaLer(p, destino, &marca)) goto fim;
  Loja *L = carregar(p);
  int k = acharEntExata(L, nota->id, nota->temporada, nota->episodio, nota->quando);
  if (L->dedupePend || k < 0 || fonteBloqueada(L, &L->ent[k]) ||
      L->ent[k].nota != nota->nota10 ||
      acharDel(L, nota->id, nota->temporada, nota->episodio, nota->quando) >= 0) goto fim;
  paraPublica(L, &L->ent[k], &ed);
  if (ed.tipo != nota->tipo ||
      !provCb.aplicavel(destino, ed.tipo, ed.temporada, ed.episodio, ed.nota10)) goto fim;
  if (pendRuim[p]) goto fim;
  int n = pendLerArquivo(p, &v);
  if (n < 0) goto fim;
  int i = 0;
  while (i < n && !pendMesmaChave(&v[i], &ed, ed.quando)) i++;
  if (i < n) {
    if (v[i].nota10 != ed.nota10) goto fim;
    ed = v[i];  // Mantem a edicao local e qualquer entrega do outro destino.
    if (ed.revEd > marca && !strcmp(ed.provVinculo[destino], vinculo) &&
        ((ed.flags & J_CONFIRMA(destino)) || (ed.provPend & bit))) {
      ok = 2;
      goto fim;  // Ja confirmada ou em andamento para este vinculo.
    }
  } else {
    DiarioEntrada *nv = realloc(v, sizeof(*v) * (size_t)(n + 1));
    if (!nv) goto fim;
    v = nv;
    n++;
    ed.flags |= J_EDICAO | J_EXATA | J_ENTREGAR;
  }
  if (ed.revEd <= marca || (ed.provPend & bit)) {
    // Uma troca de revisao nao pode roubar a conclusao do outro destino.
    if (ed.provPend & ~bit) goto fim;
    ed.revEd = revEdicaoProxima(p);
    if (ed.revEd <= marca) goto fim;
  }
  ed.flags |= J_EDICAO | J_EXATA | J_CONFIRMA(destino);
  ed.provPend |= bit;
  memcpy(ed.provVinculo[destino], atual, sizeof atual);
  v[i] = ed;
  provSubstituirPendencias(v, n, i, bit);
  if (!pendGravarArquivo(p, v, n)) goto fim;
  pendAtualizarContagem(p, v, n);
  pendDepois[p] = agora() + DIARIO_PEND_RETRY_S;
  // Este acionamento trata so o destino explicitamente escolhido.
  ed.provPend = bit;
  provDispararSemTrava(p, &ed);
  ok = 1;
fim:
  free(v);
  pthread_mutex_unlock(&trava);
  return ok;
}

int diario_provedor_envio_atual(int destino, int perfil, unsigned long long rev,
                                const char *hexDono, const char *vinculo) {
  int p = perfilReal(perfil), ok = 0;
  unsigned long long marca;
  DiarioEntrada *v = NULL;
  if (destino < 0 || destino >= DIARIO_PROV_N || !rev || !hexDono || !vinculo) return 0;
  unsigned bit = 1u << destino;
  pthread_mutex_lock(&trava);
  if (donoValido && !strcmp(hexDono, donoArquivoHex) && !(revogIncerta[p] & bit) &&
      revogMarcaLer(p, destino, &marca) && rev > marca && !pendRuim[p]) {
    int n = pendLerArquivo(p, &v);
    Loja *L = &lojas[p];
    for (int i = 0; i < n; i++) {
      const DiarioEntrada *x = &v[i];
      if (x->revEd != rev || !(x->provPend & bit) ||
          strcmp(x->provVinculo[destino], vinculo)) continue;
      int k = acharEntExata(L, x->id, x->temporada, x->episodio, x->quando);
      ok = L->carregado && k >= 0 && !fonteBloqueada(L, &L->ent[k]) &&
           L->ent[k].nota == x->nota10 &&
           acharDel(L, x->id, x->temporada, x->episodio, x->quando) < 0;
      break;
    }
  }
  free(v);
  pthread_mutex_unlock(&trava);
  return ok;
}
int diario_definir_flags(int perfil, const char *id, int t, int e, long long q,
                         unsigned ligar, unsigned desligar) {
  return mexer(perfil, id, t, e, q, M_FLAGS, ligar, desligar, 0, 0);
}
int diario_definir_tags(int perfil, const char *id, int t, int e, long long q, unsigned tags) {
  return mexer(perfil, id, t, e, q, M_TAGS, tags & ((1u << DIARIO_TAG_N) - 1), 0, 0, 0);
}
int diario_definir_data(int perfil, const char *id, int t, int e, long long q, long long novo) {
  unsigned dono = diario_dono_geracao();
  int p = perfilReal(perfil);
  int r = mexer(p, id, t, e, q, M_DATA, 0, 0, novo, dono);
  if (r >= 0) return r;
  esperarFlush();
  gravarDel(p);
  if (!gravarPerfil(p, 1)) return 0;
  return mexer(p, id, t, e, q, M_DATA, 0, 0, novo, dono) > 0;
}
int diario_apagar(int perfil, const char *id, int t, int e, long long q) {
  return mexer(perfil, id, t, e, q, M_APAGAR, 0, 0, 0, 0);
}

int diario_apagar_nuvem(int perfil, const char *idEnt, int t, int e, long long quando, unsigned dono) {
  int p = perfilReal(perfil), i, ti, sujoDel = 0;
  char id[DIARIO_ID_MAX];
  int t2 = 0, e2 = 0;
  Loja *L;
  if (!idEnt || !idEnt[0] || quando <= 0) return 0;
  diario_separar_id(idEnt, id, sizeof id, &t2, &e2);
  if (!id[0]) return 0;
  if (!t && !e) { t = t2; e = e2; }
  pthread_mutex_lock(&trava);
  if (dono != donoGeracao) { pthread_mutex_unlock(&trava); return 0; }
  L = carregar(p);
  // Um tombstone remoto so pode ser confirmado quando as duas particoes
  // provaram o que contem. Se alguma esta incerta, ou se uma gemea ainda nao
  // saiu do disco, a ausencia na memoria nao prova que o estado final ja foi
  // atingido; o chamador precisa manter a pagina pendente.
  if (L->dedupePend || L->bloqueado || L->novoBloqueado) {
    pthread_mutex_unlock(&trava);
    return -1;
  }
  // Cancele so o instante exato antes de remover a ocorrencia. Se o journal
  // falhar, retente a pagina: uma edicao antiga ainda pode recriar a sessao.
  if (pendCancelarSemTrava(p, id, t, e, quando, 1) < 0) {
    pthread_mutex_unlock(&trava);
    return -1;
  }
  if (acharDel(L, id, t, e, quando) >= 0) {
    removerDel(L, id, t, e, quando);
    sujoDel = L->delSujo;
  }
  ti = acharTit(L, id);
  if (ti >= 0) {
    for (i = L->n - 1; i >= 0; i--) {
      Ent *x = &L->ent[i];
      if (x->tit != ti || x->t != t || x->e != e || x->quando != quando) continue;
      {
        Ent c = *x;
        enfileirar(p, DIARIO_EV_APAGADA, L, &c);
        memmove(&L->ent[i], &L->ent[i + 1], sizeof(Ent) * (size_t)(L->n - i - 1));
        L->n--;
        recalcularReverCfg(L, c.tit, c.t, c.e, 0);
        mudou(L);
      }
      break;
    }
  }
  pthread_mutex_unlock(&trava);
  if (sujoDel) gravarDel(p);
  // Entrada ja ausente com as particoes integras e o estado desejado: a
  // confirmacao remota e idempotente. Erro/estado incerto saiu como -1 acima.
  return 1;
}

int diario_avaliar(int perfil, const char *idEnt, char tipo, int nota10) {
  int p = perfilReal(perfil), ti, i, alvo = -1, r = 0;
  char id[DIARIO_ID_MAX];
  Loja *L;
  if (nota10 < 0 || nota10 > 10) return 0;
  diario_separar_id(idEnt, id, sizeof id, NULL, NULL);
  if (!id[0]) return 0;
  pthread_mutex_lock(&trava);
  L = carregar(p);
  if (L->dedupePend) { pthread_mutex_unlock(&trava); return 0; }
  ti = acharTit(L, id);
  if (ti >= 0) {
    // Preferencia: a vez de nivel de titulo mais recente; senao a mais recente
    // de qualquer episodio (nota de serie mora na ultima vez vista dela).
    for (i = L->n - 1; i >= 0; i--) if (L->ent[i].tit == ti && !L->ent[i].t && !L->ent[i].e) { alvo = i; break; }
    if (alvo < 0) for (i = L->n - 1; i >= 0; i--) if (L->ent[i].tit == ti) { alvo = i; break; }
  }
  if (alvo >= 0 && fonteBloqueada(L, &L->ent[alvo])) alvo = -1;
  if (alvo >= 0) {
    Ent *x = &L->ent[alvo];
    if (x->nota != nota10) {
      x->nota = (unsigned char)nota10; x->flags |= F_NUVEM;
      mudou(L);
      enfileirar(p, DIARIO_EV_ALTERADA, L, x);
    }
    r = 1;
  }
  (void)tipo;
  pthread_mutex_unlock(&trava);
  return r;
}

int diario_n(int perfil) {
  int p = perfilReal(perfil), n;
  pthread_mutex_lock(&trava); n = carregar(p)->n; pthread_mutex_unlock(&trava);
  return n;
}
int diario_n_titulos(int perfil) {
  int p = perfilReal(perfil), n, i;
  Loja *L;
  pthread_mutex_lock(&trava);
  L = carregar(p); recalcular(L);
  // Titulo sem vez completa (apagado, ou so sono parcial) nao conta.
  for (n = 0, i = 0; i < L->nTit; i++) if (L->tit[i].vezes) n++;
  pthread_mutex_unlock(&trava);
  return n;
}

int diario_entrada(int perfil, int i, DiarioEntrada *s) {
  int p = perfilReal(perfil), ok = 0;
  Loja *L;
  pthread_mutex_lock(&trava);
  L = carregar(p);
  if (i >= 0 && i < L->n) { if (s) paraPublica(L, &L->ent[i], s); ok = 1; }
  pthread_mutex_unlock(&trava);
  return ok;
}

static void titPublico(const Tit *t, DiarioTitulo *s) {
  memset(s, 0, sizeof *s);
  memcpy(s->id, t->id, sizeof s->id);
  s->tipo = t->tipo; s->vezes = t->vezes; s->episodios = t->episodios;
  s->primeiro = t->primeiro; s->ultimo = t->ultimo; s->nota10 = t->nota;
  s->flags = t->flags; s->seg = t->seg; s->tmdb = t->tmdb;
}

int diario_titulo(int perfil, const char *idEnt, DiarioTitulo *s) {
  int p = perfilReal(perfil), ti, ok = 0;
  char id[DIARIO_ID_MAX];
  Loja *L;
  diario_separar_id(idEnt, id, sizeof id, NULL, NULL);
  pthread_mutex_lock(&trava);
  L = carregar(p); recalcular(L);
  ti = acharTit(L, id);
  if (ti >= 0 && L->tit[ti].vezes) { if (s) titPublico(&L->tit[ti], s); ok = 1; }
  else if (s) {
    if (ti >= 0) titPublico(&L->tit[ti], s);   // nota de quem so dormiu, p.ex.
    else { memset(s, 0, sizeof *s); snprintf(s->id, sizeof s->id, "%s", id); }
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int diario_titulo_i(int perfil, int i, DiarioTitulo *s) {
  int p = perfilReal(perfil), k, j, ok = 0;
  Loja *L;
  pthread_mutex_lock(&trava);
  L = carregar(p); recalcular(L);
  for (k = 0, j = 0; j < L->nTit; j++) {
    if (!L->tit[j].vezes) continue;
    if (k++ == i) { if (s) titPublico(&L->tit[j], s); ok = 1; break; }
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int diario_episodio(int perfil, const char *idEnt, int t, int e, long long *quando) {
  int p = perfilReal(perfil), ti, i, n = 0;
  char id[DIARIO_ID_MAX];
  Loja *L;
  diario_separar_id(idEnt, id, sizeof id, NULL, NULL);
  if (quando) *quando = 0;
  pthread_mutex_lock(&trava);
  L = carregar(p);
  ti = acharTit(L, id);
  if (ti >= 0) for (i = 0; i < L->n; i++) {
    Ent *x = &L->ent[i];
    if (x->tit != ti || x->t != t || x->e != e || (x->flags & DIARIO_F_PARCIAL)) continue;
    n++;
    if (quando) *quando = x->quando;
  }
  pthread_mutex_unlock(&trava);
  return n;
}

int diario_ultimo_episodio(int perfil, const char *idEnt, int *t, int *e, long long *quando) {
  int p = perfilReal(perfil), ti, i, ok = 0, bt = 0, be = 0;
  long long bq = 0;
  char id[DIARIO_ID_MAX];
  Loja *L;
  diario_separar_id(idEnt, id, sizeof id, NULL, NULL);
  pthread_mutex_lock(&trava);
  L = carregar(p);
  ti = acharTit(L, id);
  if (ti >= 0) for (i = 0; i < L->n; i++) {
    Ent *x = &L->ent[i];
    if (x->tit != ti || (!x->t && !x->e) || (x->flags & DIARIO_F_PARCIAL)) continue;
    if (!ok || x->t > bt || (x->t == bt && x->e > be) ||
        (x->t == bt && x->e == be && x->quando > bq)) {
      bt = x->t; be = x->e; bq = x->quando; ok = 1;
    }
  }
  pthread_mutex_unlock(&trava);
  if (t) *t = bt;
  if (e) *e = be;
  if (quando) *quando = bq;
  return ok;
}

typedef struct { DiarioEntrada *v; int max, n; } Junta;
static int juntar(const DiarioEntrada *e, void *c) {
  Junta *j = c;
  if (j->v && j->n < j->max) j->v[j->n] = *e;
  j->n++;
  return 1;
}

int diario_percorrer(int perfil, const DiarioFiltro *f, DiarioVisita cb, void *ctx) {
  int p = perfilReal(perfil), i, n = 0, ti = -2, ini, fim, passo, saltei = 0;
  char id[DIARIO_ID_MAX];
  Loja *L;
  DiarioFiltro z;
  if (!f) { memset(&z, 0, sizeof z); f = &z; }
  pthread_mutex_lock(&trava);
  L = carregar(p);
  if (f->id) {
    diario_separar_id(f->id, id, sizeof id, NULL, NULL);
    ti = acharTit(L, id);
    if (ti < 0) { pthread_mutex_unlock(&trava); return 0; }
  }
  if (f->decrescente) { ini = L->n - 1; fim = -1; passo = -1; }
  else { ini = 0; fim = L->n; passo = 1; }
  // Filtro so de `quando` (de/ate): o vetor esta ordenado por data, entao os
  // casados sao contiguos — as fronteiras se acham por busca binaria e o
  // salto da retomada vira aritmetica, sem reler o prefixo a cada fatia.
  // So vale quando nenhum outro campo filtra (id/tipo/flags/origem), porque
  // `saltar` conta entradas CASADAS, nao posicoes (correcao FAROL38D: o
  // passo da UI custava O(n) relendo o ja varrido).
  if (!f->id && !f->tipo && !f->comFlags && !f->semFlags && !f->origem &&
      (f->de || f->ate || f->saltar > 0)) {
    int lo = 0, hi = L->n;
    if (f->ate) {
      int a = 0, b = L->n, m;
      while (a < b) { m = a + (b - a) / 2;
        if (L->ent[m].quando < f->ate) a = m + 1; else b = m; }
      hi = a;                 // [0, hi) = quando < ate
    }
    if (f->de) {
      int a = lo, b = hi, m;
      while (a < b) { m = a + (b - a) / 2;
        if (L->ent[m].quando < f->de) a = m + 1; else b = m; }
      lo = a;                 // [lo, hi) = de <= quando < ate
    }
    saltei = f->saltar;
    if (f->decrescente) {
      ini = hi - 1 - f->saltar;
      fim = lo - 1;
      if (ini < lo) ini = fim;             // o salto cobriu o intervalo
    } else {
      ini = lo + f->saltar;
      fim = hi;
      if (ini >= hi) ini = fim;
    }
  }
  for (i = ini; i != fim; i += passo) {
    Ent *x = &L->ent[i];
    DiarioEntrada d;
    if (ti >= 0 && x->tit != ti) continue;
    if (f->tipo && L->tit[x->tit].tipo != f->tipo) continue;
    if (f->de && x->quando < f->de) continue;
    if (f->ate && x->quando >= f->ate) continue;
    if ((x->flags & f->comFlags) != f->comFlags) continue;
    if (x->flags & f->semFlags) continue;
    if (f->origem && x->origem != (unsigned char)f->origem) continue;
    if (saltei < f->saltar) { saltei++; continue; }
    n++;
    if (cb) {
      paraPublica(L, x, &d);
      if (!cb(&d, ctx)) break;
    }
  }
  pthread_mutex_unlock(&trava);
  return n;
}

int diario_por_titulo(int perfil, const char *id, DiarioEntrada *s, int max) {
  Junta j = { s, max, 0 };
  DiarioFiltro f;
  memset(&f, 0, sizeof f);
  f.id = id;
  diario_percorrer(perfil, &f, juntar, &j);
  return j.n;
}

int diario_por_periodo(int perfil, long long de, long long ate, DiarioEntrada *s, int max) {
  Junta j = { s, max, 0 };
  DiarioFiltro f;
  memset(&f, 0, sizeof f);
  f.de = de; f.ate = ate;
  diario_percorrer(perfil, &f, juntar, &j);
  return j.n;
}

int diario_por_lista(int perfil, const char *const *ids, int n, DiarioTitulo *s) {
  int p = perfilReal(perfil), i, vistos = 0;
  Loja *L;
  if (!ids || n <= 0) return 0;
  pthread_mutex_lock(&trava);
  L = carregar(p); recalcular(L);
  for (i = 0; i < n; i++) {
    char id[DIARIO_ID_MAX];
    int ti;
    diario_separar_id(ids[i], id, sizeof id, NULL, NULL);
    ti = acharTit(L, id);
    if (ti >= 0 && L->tit[ti].vezes) {
      vistos++;
      if (s) titPublico(&L->tit[ti], &s[i]);
    } else if (s) { memset(&s[i], 0, sizeof s[i]); snprintf(s[i].id, sizeof s[i].id, "%s", id); }
  }
  pthread_mutex_unlock(&trava);
  return vistos;
}

unsigned diario_geracao(int perfil) {
  int p = perfilReal(perfil);
  unsigned g;
  pthread_mutex_lock(&trava); g = lojas[p].geracao; pthread_mutex_unlock(&trava);
  return g;
}

// A loja ja leu o arquivo? Consulta barata que NAO dispara a carga — para
// quem so pode pagar I/O num fio proprio (correcao FAROL38D: o passo da UI
// adia a varredura ate a carga fria ter saido do fio de tras).
int diario_carregado(int perfil) {
  int p = perfilReal(perfil), c;
  pthread_mutex_lock(&trava); c = lojas[p].carregado;
  pthread_mutex_unlock(&trava);
  return c;
}

int diario_ouvir(DiarioOuvinte fn, void *ctx) {
  int i, ok = 0;
  if (!fn) return 0;
  pthread_mutex_lock(&trava);
  for (i = 0; i < OUV_MAX; i++) if (ouv[i].fn == fn && ouv[i].ctx == ctx) { ok = 1; break; }
  if (!ok) for (i = 0; i < OUV_MAX; i++) if (!ouv[i].fn) { ouv[i].fn = fn; ouv[i].ctx = ctx; ok = 1; break; }
  pthread_mutex_unlock(&trava);
  return ok;
}

void diario_parar_de_ouvir(DiarioOuvinte fn, void *ctx) {
  int i;
  pthread_mutex_lock(&trava);
  for (i = 0; i < OUV_MAX; i++) if (ouv[i].fn == fn && ouv[i].ctx == ctx) ouv[i].fn = NULL;
  pthread_mutex_unlock(&trava);
}

// Monta o arquivo inteiro. Chamado com uma copia da identidade do dono.
static char *montarArquivo(Loja *L, const char *donoHex, int fonte) {
  size_t cap = 256 + (size_t)L->n * 96, k;
  char *b = malloc(cap);
  int i;
  if (!b) return NULL;
  k = (size_t)snprintf(b, cap, "# nuvio diario v1 dono=%s\n", donoHex);
  for (i = 0; i < L->n; i++) {
    DiarioEntrada d;
    if (L->ent[i].fonte != fonte) continue;
    paraPublica(L, &L->ent[i], &d);
    d.flags = L->ent[i].flags;           // com a marca de envio pendente
    if (cap - k < 200) {
      char *n = realloc(b, cap * 2);
      if (!n) { free(b); return NULL; }
      b = n; cap *= 2;
    }
    k += diario_linha(&d, b + k, cap - k);
  }
  return b;
}

static int gravarPerfil(int p, int forcar) {
  Loja *L = &lojas[p];
  char *bPrincipal = NULL, *bLateral = NULL, nome[96], novoNome[96];
  char textoHex[DIARIO_DONO_HEX_MAX + 1] = "";
  char arquivoHex[65] = "";
  Loja copia = {0};
  unsigned geracao = 0;
  int bloqueado = 0, novoBloqueado = 0, temNovo = 0, dedupePend = 0;
  pthread_mutex_lock(&trava);
  if (donoValido && L->carregado && L->sujo &&
      (forcar || agora() - L->sujoDesde >= GRAVAR_FOLGA_S)) {
    copia = *L;
    copia.ent = malloc(sizeof(Ent) * (size_t)(L->n + 1));
    copia.tit = malloc(sizeof(Tit) * (size_t)(L->nTit + 1));
    if (copia.ent && copia.tit) {
      memcpy(copia.ent, L->ent, sizeof(Ent) * (size_t)L->n);
      memcpy(copia.tit, L->tit, sizeof(Tit) * (size_t)L->nTit);
      snprintf(textoHex, sizeof textoHex, "%s", donoTextoHex);
      snprintf(arquivoHex, sizeof arquivoHex, "%s", donoArquivoHex);
      geracao = L->geracao;
      bloqueado = L->bloqueado;
      novoBloqueado = L->novoBloqueado;
      temNovo = L->temNovo;
      dedupePend = L->dedupePend;
    }
  }
  pthread_mutex_unlock(&trava);
  if (geracao) {
    bPrincipal = montarArquivo(&copia, textoHex, FONTE_PRINCIPAL);
    if (temNovo) bLateral = montarArquivo(&copia, textoHex, FONTE_LATERAL);
  }
  free(copia.ent); free(copia.tit);
  if (bPrincipal && (!temNovo || bLateral)) {
    int principal = 0, lateral = 0, persistiu;
    nomeArquivo(p, arquivoHex, nome, sizeof nome);
    nomeArquivoNovo(p, arquivoHex, novoNome, sizeof novoNome);

    // Principal e lateral sao particoes disjuntas, nao copias. Cada arquivo so
    // recebe as entradas da propria particao; por isso nao existe ordem capaz
    // de ressuscitar apagados ou reverter edicoes. Arquivo incerto nunca e
    // regravado; se ambos estiverem bons, os dois precisam confirmar.
    if (!bloqueado) principal = dados_gravar(nome, bPrincipal);
    // Uma gemea lateral removida na carga so pode sair do disco depois que o
    // principal confirmou a versao que a incorporou. Se o principal falha, a
    // lateral inteira permanece intocada; assim nenhum metadado da gemea some
    // numa queda entre as duas gravacoes independentes.
    if (temNovo && !novoBloqueado && (bloqueado || principal || !dedupePend))
      lateral = dados_gravar(novoNome, bLateral);
    persistiu = (bloqueado || principal) && (!temNovo || lateral);

    free(bPrincipal); free(bLateral);
    pthread_mutex_lock(&trava);
    if (persistiu && L->geracao == geracao) {
      L->sujo = 0;
      if (lateral) L->temNovo = 1;
      L->dedupePend = 0;
      pendLimparPersistidasSemTrava(p);
    }
    pthread_mutex_unlock(&trava);
    return persistiu;
  }
  free(bPrincipal); free(bLateral);
  return 0;
}

void diario_nomes_gravar(void);   // diarionomes.c

void diario_gravar_agora(void) {
  int p;
  esperarFlush();
  for (p = 1; p < NPERFIS; p++) { gravarDel(p); gravarPerfil(p, 1); }
  diario_nomes_gravar();
}

static void *flush(void *u) {
  int p, gravou = 0;
  (void)u;
  for (p = 1; p < NPERFIS; p++) { gravarDel(p); gravou |= gravarPerfil(p, 0); }
  if (gravou) diario_nomes_gravar();
  atomic_store(&flushBusy, 0);
  return NULL;
}

void diario_passo(void) {
  static Evento local[EV_MAX];   // so o laco principal chama
  int n, p, i, rec[NPERFIS], algum = 0;
  struct { DiarioOuvinte fn; void *ctx; } o[OUV_MAX];
  if (pthread_mutex_trylock(&delArqTrava)) return;
  if (pthread_mutex_trylock(&trava)) { pthread_mutex_unlock(&delArqTrava); return; }
  n = nFila;
  if (n) memcpy(local, fila, sizeof(Evento) * (size_t)n);
  nFila = 0;
  // Replay do journal de escritas recusadas: perfil carregado, na hora e sem
  // arquivo incerto. Perfil nunca aberto espera a primeira consulta — nao vale
  // carregar oito diarios no arranque so para isso.
  for (p = 1; p < NPERFIS; p++)
    if (lojas[p].carregado && !pendRuim[p] &&
        (!pendLido[p] || pendN[p]) && agora() >= pendDepois[p])
      pendTentarSemTrava(p);
  for (p = 0; p < NPERFIS; p++) { rec[p] = recarregarPend[p]; algum |= rec[p] | lojas[p].sujo; }
  memset(recarregarPend, 0, sizeof recarregarPend);
  memcpy(o, ouv, sizeof o);
  pthread_mutex_unlock(&trava);
  pthread_mutex_unlock(&delArqTrava);
  if (!n && !algum) return;
  for (i = 0; i < n; i++) {
    int k;
    for (k = 0; k < OUV_MAX; k++)
      if (o[k].fn) o[k].fn(local[i].perfil, local[i].ev, local[i].temE ? &local[i].e : NULL, o[k].ctx);
  }
  for (p = 1; p < NPERFIS; p++) if (rec[p]) {
    int k;
    for (k = 0; k < OUV_MAX; k++) if (o[k].fn) o[k].fn(p, DIARIO_EV_RECARREGADO, NULL, o[k].ctx);
  }
  if (!atomic_load(&flushBusy)) {
    esperarFlush();
    atomic_store(&flushBusy, 1);
    if (!pthread_create(&flushThread, NULL, flush, NULL)) flushStarted = 1;
    else atomic_store(&flushBusy, 0);
  }
}

void diario_esquecer(void) {
  int p;
  diario_gravar_agora();
  pthread_mutex_lock(&trava);
  for (p = 0; p < NPERFIS; p++) {
    unsigned g = lojas[p].geracao;
    free(lojas[p].ent); free(lojas[p].tit); free(lojas[p].hash); free(lojas[p].del);
    memset(&lojas[p], 0, sizeof lojas[p]);
    lojas[p].geracao = g + 1;   // quem guardou a geracao ve que mudou
  }
  pendEsquecer();
  nFila = 0;
  nuvemLida = 0;
  pthread_mutex_unlock(&trava);
}

// ---------------------------------------------------------------- cofre

int diario_nuvem_estado(int perfil) {
  int p = perfilReal(perfil), v;
  pthread_mutex_lock(&trava); lerNuvem(); v = lojas[p].nuvem; pthread_mutex_unlock(&trava);
  return v;
}

// Chamar com a trava.
static void montarNuvem(char *buf, size_t tam) {
  size_t k = 0;
  buf[0] = 0;
  for (int i = 1; i < NPERFIS; i++)
    if (lojas[i].nuvem || lojas[i].consentPendente)
      k += (size_t)snprintf(buf + k, tam - k, "p%d=%d,%d\n", i, lojas[i].nuvem, lojas[i].consentPendente);
}

static void nuvemDefinir(int perfil, int estado, int marcarPendente) {
  int p = perfilReal(perfil), i, limpaDel = 0;
  char buf[256], nome[64], delNome[64];
  unsigned dono;
  if (estado < 0 || estado > 2) return;
  pthread_mutex_lock(&trava);
  lerNuvem();
  if (marcarPendente && estado == DIARIO_NUVEM_SIM && lojas[p].nuvem != DIARIO_NUVEM_SIM) {
    // Ligou agora: o historico inteiro sobe (em lotes, pelo diarionuvem.c).
    Loja *L = carregar(p);
    for (i = 0; i < L->n; i++) L->ent[i].flags |= F_NUVEM;
    if (L->n) mudou(L);
  }
  if (estado != DIARIO_NUVEM_SIM) {
    if (lojas[p].nDel > 0 || lojas[p].nuvem == DIARIO_NUVEM_SIM) limpaDel = 1;
    lojas[p].nDel = 0;
    lojas[p].delSujo = 0;
  }
  // A exclusao da copia do perfil removido vale mais que qualquer escolha do
  // perfil novo: so a resposta do servidor a encerra.
  if (DIARIO_PEND_E_APAGAR(lojas[p].consentPendente)) {}
  else if (!marcarPendente) lojas[p].consentPendente = 0;
  else if (lojas[p].nuvem != estado) lojas[p].consentPendente = 1;
  lojas[p].nuvem = estado;
  dono = donoHash;
  snprintf(nome, sizeof nome, "diario-nuvem-%08x.txt", dono);
  delNomeArquivo(p, dono, delNome, sizeof delNome);
  montarNuvem(buf, sizeof buf);
  pthread_mutex_unlock(&trava);
  dados_gravar(nome, buf);
  if (limpaDel) {
    pthread_mutex_lock(&delArqTrava);
    dados_gravar(delNome, "");
    pthread_mutex_unlock(&delArqTrava);
  }
}

void diario_nuvem_definir(int perfil, int estado) {
  nuvemDefinir(perfil, estado, 1);
}

void diario_nuvem_definir_local(int perfil, int estado) {
  nuvemDefinir(perfil, estado, 0);
}

int diario_nuvem_consent_pendente(int perfil) {
  int p = perfilReal(perfil), v;
  pthread_mutex_lock(&trava); lerNuvem(); v = lojas[p].consentPendente; pthread_mutex_unlock(&trava);
  return v;
}

void diario_nuvem_consent_confirmar(int perfil, int estado) {
  int p = perfilReal(perfil);
  char buf[256], nome[64];
  pthread_mutex_lock(&trava);
  lerNuvem();
  if (DIARIO_PEND_E_APAGAR(lojas[p].consentPendente)) {
    // O perfil novo pode ter ligado a copia enquanto a antiga esperava sair:
    // agora sim o "sim" dele sobe, com o cofre ja vazio.
    if (estado == DIARIO_NUVEM_NAO)
      lojas[p].consentPendente = lojas[p].nuvem == DIARIO_NUVEM_SIM ? DIARIO_PEND_CONSENT : 0;
  } else if (lojas[p].nuvem == estado) lojas[p].consentPendente = 0;
  snprintf(nome, sizeof nome, "diario-nuvem-%08x.txt", donoHash);
  montarNuvem(buf, sizeof buf);
  pthread_mutex_unlock(&trava);
  dados_gravar(nome, buf);
}

int diario_perfil_apagar(int p, int novo) {
  char buf[256], nome[128];
  Loja *L;
  int i, k, ok = 1;
  if (p < 1 || p >= NPERFIS) return 0;
  esperarFlush();
  pthread_mutex_lock(&delArqTrava);
  pthread_mutex_lock(&trava);
  if (!donoValido) { pthread_mutex_unlock(&trava); pthread_mutex_unlock(&delArqTrava); return 0; }
  lerNuvem();
  L = &lojas[p];
  { unsigned g = L->geracao;
    free(L->ent); free(L->tit); free(L->hash); free(L->del);
    memset(L, 0, sizeof *L);
    L->geracao = g + 1; }
  // Importacao ou resposta da nuvem que ainda esteja no ar era do perfil
  // removido: a geracao nova a recusa. A dos demais e pedida de novo.
  donoGeracao++;
  for (i = k = 0; i < nFila; i++) if (fila[i].perfil != p) fila[k++] = fila[i];
  nFila = k;
  recarregarPend[p] = 1;
  pendLido[p] = pendN[p] = pendArqN[p] = pendRuim[p] = 0;
  pendDepois[p] = 0;
  dados_apagar(nomeArquivo(p, donoArquivoHex, nome, sizeof nome));
  { DadosLerEstado est;
    free(dados_ler_estado(nome, &est));
    ok = est == DADOS_LER_AUSENTE; }
  dados_apagar(nomeArquivoNovo(p, donoArquivoHex, nome, sizeof nome));
  dados_apagar(pendNomeArquivo(p, donoArquivoHex, nome, sizeof nome));
  dados_apagar(delNomeArquivo(p, donoHash, nome, sizeof nome));
  dados_apagar(delLocNomeArquivo(p, donoHash, nome, sizeof nome));
  snprintf(nome, sizeof nome, "diario-trakt-%08x-p%d.txt", donoHash, p); dados_apagar(nome);
  snprintf(nome, sizeof nome, "diario-simkl-%08x-p%d.txt", donoHash, p); dados_apagar(nome);
  snprintf(nome, sizeof nome, "diario-sync-desde-%08x-p%d.txt", donoHash, p); dados_apagar(nome);
  // diario-rev fica: e so um contador, e voltar a zero repetiria numeros.
  L->consentPendente = novo ? DIARIO_PEND_NOVA : DIARIO_PEND_APAGAR;
  montarNuvem(buf, sizeof buf);
  snprintf(nome, sizeof nome, "diario-nuvem-%08x.txt", donoHash);
  if (!dados_gravar(nome, buf)) ok = 0;
  pthread_mutex_unlock(&trava);
  pthread_mutex_unlock(&delArqTrava);
  return ok;
}

int diario_nuvem_pendentes(int perfil) {
  int p = perfilReal(perfil), i, n = 0;
  Loja *L;
  pthread_mutex_lock(&trava);
  L = carregar(p);
  for (i = 0; i < L->n; i++) if (L->ent[i].flags & F_NUVEM) n++;
  for (i = 0; i < L->nDel; i++) if (L->del[i].subir) n++;
  pthread_mutex_unlock(&trava);
  return n;
}

// Para diarionuvem.c (fora da API publica): copia ate `max` entradas
// pendentes de envio. diario_nuvem_confirmar tira a marca das que subiram.
int diario_nuvem_lote(int perfil, DiarioEntrada *v, int max) {
  int p = perfilReal(perfil), i, n = 0;
  Loja *L;
  pthread_mutex_lock(&trava);
  L = carregar(p);
  for (i = 0; i < L->n && n < max; i++) if (L->ent[i].flags & F_NUVEM) paraPublica(L, &L->ent[i], &v[n++]);
  pthread_mutex_unlock(&trava);
  return n;
}

void diario_nuvem_confirmar(int perfil, const DiarioEntrada *v, int n) {
  int p = perfilReal(perfil), i, limpou = 0;
  Loja *L;
  pthread_mutex_lock(&trava);
  L = carregar(p);
  for (i = 0; i < n; i++) {
    int k = acharEnt(L, v[i].id, v[i].temporada, v[i].episodio, v[i].quando);
    if (k >= 0 && (L->ent[k].flags & F_NUVEM)) {
      DiarioEntrada atual;
      paraPublica(L, &L->ent[k], &atual);
      // So limpa se nao mudou de novo enquanto subia.
      if (!memcmp(&atual, &v[i], sizeof atual)) {
        L->ent[k].flags &= (unsigned short)~F_NUVEM;
        limpou = 1;
      }
    }
  }
  if (limpou) mudou(L);
  pthread_mutex_unlock(&trava);
}

int diario_nuvem_apagados(int perfil, DiarioEntrada *v, int max) {
  int p = perfilReal(perfil), i, n = 0;
  Loja *L;
  if (!v || max <= 0) return 0;
  pthread_mutex_lock(&trava);
  L = carregar(p);
  for (i = 0; i < L->nDel && n < max; i++) {
    DiarioEntrada *d;
    if (!L->del[i].subir) continue;
    d = &v[n++];
    memset(d, 0, sizeof *d);
    snprintf(d->id, sizeof d->id, "%s", L->del[i].id);
    d->temporada = L->del[i].t;
    d->episodio = L->del[i].e;
    d->quando = L->del[i].quando;
    d->tipo = (L->del[i].t || L->del[i].e) ? DIARIO_SERIE : DIARIO_FILME;
  }
  pthread_mutex_unlock(&trava);
  return n;
}

void diario_nuvem_confirmar_apagados(int perfil, const DiarioEntrada *v, int n) {
  int p = perfilReal(perfil), i, sujoDel;
  Loja *L;
  if (!v || n <= 0) return;
  pthread_mutex_lock(&trava);
  L = carregar(p);
  for (i = 0; i < n; i++) removerDel(L, v[i].id, v[i].temporada, v[i].episodio, v[i].quando);
  sujoDel = L->delSujo;
  pthread_mutex_unlock(&trava);
  if (sujoDel) gravarDel(p);
}
