#include "conquistasdados.h"
#include "recomenda.h"  // NV_AUT_TAM
#include "caca.h"
#include "catalogo.h"
#include "conquista.h"
#include "dados.h"
#include "diario.h"
#include "farolficha.h"
#include "farolsinal.h"
#include "rede.h"
#include <ctype.h>
#include <pthread.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdlib.h>

// Opcionais quando conquistasdados.c e ligado em testes puros isolados.
int recomenda_cabecalhos_local(const char **cab, char *aut, size_t na, char *via, size_t nv,
                               char *perfil, size_t np);
__attribute__((weak)) int diario_n_titulos(int perfil) { (void)perfil; return 0; }
__attribute__((weak)) int diario_titulo(int perfil, const char *id, DiarioTitulo *saida) {
  (void)perfil; (void)id; (void)saida; return 0;
}
__attribute__((weak)) int diario_titulo_i(int perfil, int i, DiarioTitulo *saida) {
  (void)perfil; (void)i; (void)saida; return 0;
}
__attribute__((weak)) int diario_nome(const char *id, char *tit, size_t tt,
                                      int *ano, char *poster, size_t tp) {
  (void)id; (void)tit; (void)tt; (void)ano; (void)poster; (void)tp; return 0;
}
__attribute__((weak)) unsigned diario_geracao(int perfil) { (void)perfil; return 0u; }
__attribute__((weak)) int cat_indice_por_imdb(const char *imdb) { (void)imdb; return -1; }
__attribute__((weak)) const CatItem *cat_item(int idx) { (void)idx; return NULL; }
__attribute__((weak)) unsigned cat_revisao_itens(void) { return 0u; }
__attribute__((weak)) unsigned long long cat_historico_geracao(void) { return 0ULL; }
__attribute__((weak)) int farolsinal_ficha_do_item(const CatItem *ci, FarolFicha *dst) {
  (void)ci; (void)dst; return 0;
}
__attribute__((weak)) void farolficha_cache_iniciar(FarolFichaCache *c) { (void)c; }
__attribute__((weak)) int farolficha_ler_item(const CatItem *ci, FarolFicha *f) {
  (void)ci; (void)f; return 0;
}
__attribute__((weak)) int64_t farolficha_chave(const FarolFicha *f) { (void)f; return 0; }
__attribute__((weak)) int farolficha_obter(FarolFichaCache *c, int64_t chave, FarolFicha *dst) {
  (void)c; (void)chave; (void)dst; return 0;
}
__attribute__((weak)) int farolficha_ler_arquivo(FarolFichaCache *c, const char *caminho) {
  (void)c; (void)caminho; return 0;
}
__attribute__((weak)) const char *dados_dir(void) { return NULL; }
__attribute__((weak)) int caca_n(void) { return 0; }
__attribute__((weak)) int caca_info(int i, CacaInfo *saida) { (void)i; (void)saida; return 0; }
__attribute__((weak)) void caca_chave(int tipo, long alvo, const char *lista,
                                      char *dst, size_t tam) {
  (void)tipo; (void)alvo; (void)lista;
  if (dst && tam) dst[0] = 0;
}
__attribute__((weak)) unsigned caca_revisao(void) { return 0u; }
__attribute__((weak)) int caca_n_trilhas(void) { return 0; }
__attribute__((weak)) int caca_trilha(int i, CacaTrilha *saida) { (void)i; (void)saida; return 0; }
__attribute__((weak)) int caca_achar(int tipo, long alvo, const char *lista) {
  (void)tipo; (void)alvo; (void)lista; return -1;
}
__attribute__((weak)) int recomenda_cabecalhos_local(const char **cab, char *aut, size_t na,
                                                     char *via, size_t nv,
                                                     char *perfil, size_t np) {
  (void)cab; (void)aut; (void)na; (void)via; (void)nv; (void)perfil; (void)np; return 0;
}
__attribute__((weak)) char *rede_baixar_st(const char *url, int segundos,
                                           const char *const *cabecalhos, int *st) {
  (void)url; (void)segundos; (void)cabecalhos;
  if (st) *st = 0;
  return NULL;
}

static atomic_uint cqdCompletedGen = 1;
static int cacaNivelDe(const CacaInfo *ci);
#include "dados.h"
#include "perfis.h"
#include "sessao.h"
#include "catalogo.h"
#include "progresso.h"
#include "ajustes.h"
#include <time.h>
#include "trilhasdados.h"
#include "trilhas_catalogo.inc"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Conta (sub do JWT, ate 79 bytes em sessao.c) e perfil. Hex evita caminhos
// e colisoes por remover caracteres; arquivos antigos sem conta nao migram.
static void arquivo(char *dst, size_t cap, const char *sufixo) {
  char conta[160];
  const unsigned char *u = (const unsigned char *)sessao_usuario();
  size_t n = 0;
  while (*u && n + 2 < sizeof conta) {
    snprintf(conta + n, 3, "%02x", *u++); n += 2;
  }
  conta[n] = 0;
  snprintf(dst, cap, "conquistas-%s-p%d%s.txt", n ? conta : "anon", perfis_ativo(), sufixo);
}

// Serializa o ledger e o estado local. As variantes internas recebem o nome
// pronto e rodam com a trava tomada pela transacao de atualizacao.
static pthread_mutex_t atuMtx = PTHREAD_MUTEX_INITIALIZER;

static void carregarArquivo(const char *nome, CqEstado *s) {
  char *txt = dados_ler(nome);
  cqregra_ler(txt, s);
  free(txt);
}

static int gravarArquivo(const char *nome, const CqEstado *s) {
  char buf[CQ_MAX * (CQ_CHAVE_MAX + CQ_NOME_MAX + 64)];
  return cqregra_serializar(s, buf, sizeof buf) && dados_gravar(nome, buf);
}

void cqd_carregar(CqEstado *s) {
  char nome[208];
  arquivo(nome, sizeof nome, "");
  pthread_mutex_lock(&atuMtx);
  carregarArquivo(nome, s);
  pthread_mutex_unlock(&atuMtx);
}

int cqd_gravar(const CqEstado *s) {
  char nome[208];
  arquivo(nome, sizeof nome, "");
  pthread_mutex_lock(&atuMtx);
  int ok = gravarArquivo(nome, s);
  pthread_mutex_unlock(&atuMtx);
  return ok;
}

typedef struct {
  long long marcaMs, progMs;
  int historico;
} PassoLocal;

static void fotografarPassos(const CqTrilha *t, const ProgRegistro *regs, int n, PassoLocal *passos) {
  for (int i = 0; i < t->n; i++) {
    PassoLocal *p = &passos[i];
    p->marcaMs = p->progMs = 0;
    p->historico = cat_historico_estado_tempo(t->p[i].imdb, "movie", &p->marcaMs);
    for (int j = 0; j < n; j++) {
      const ProgRegistro *r = &regs[j];
      if (!strcmp(r->contentId, t->p[i].imdb) && !strcmp(r->tipo, "movie") &&
          r->episodio == 0 && r->tocou && r->durSeg >= 120 && r->posSeg >= r->durSeg) {
        long long ms = r->lastWatchedMs > 0 ? r->lastWatchedMs : 1;
        if (ms > p->progMs) p->progMs = ms;
      }
    }
  }
}

// The completion ledger survives resume removal; a later explicit unwatch wins.
static int lerPassosArquivo(const CqTrilha *t, const PassoLocal *passos, const char *nome,
                            const char *concluido, long long concluidoMs,
                            unsigned char *visto, long long *fim) {
  char *txt = dados_ler(nome), *linha, *ctx;
  int vistos = 0;
  memset(fim, 0, (size_t)t->n * sizeof *fim);
  for (linha = txt ? strtok_r(txt, "\n", &ctx) : NULL; linha; linha = strtok_r(NULL, "\n", &ctx)) {
    char id[24]; long long ms;
    if (sscanf(linha, "%23s %lld", id, &ms) != 2 || ms <= 0) continue;
    for (int i = 0; i < t->n; i++)
      if (!strcmp(id, t->p[i].imdb) && ms > fim[i]) fim[i] = ms;
  }
  free(txt);
  for (int i = 0; i < t->n; i++) {
    const PassoLocal *p = &passos[i];
    if (p->historico == 1 && p->marcaMs > fim[i]) fim[i] = p->marcaMs;
    if (concluido && !strcmp(concluido, t->p[i].imdb) && concluidoMs > fim[i]) fim[i] = concluidoMs;
    if (p->progMs > fim[i]) fim[i] = p->progMs;
    visto[i] = p->historico == 1 || (fim[i] > 0 && (p->historico < 0 || fim[i] > p->marcaMs));
    vistos += visto[i];
  }
  return vistos;
}

static int ler_passos(const CqTrilha *t, unsigned char *visto, long long *fim) {
  PassoLocal passos[CQ_TRILHA_MAX];
  ProgRegistro regs[PROG_MAX];
  char nome[208];
  fotografarPassos(t, regs, prog_ler(regs, PROG_MAX), passos);
  arquivo(nome, sizeof nome, "-completed");
  pthread_mutex_lock(&atuMtx);
  int vistos = lerPassosArquivo(t, passos, nome, NULL, 0, visto, fim);
  pthread_mutex_unlock(&atuMtx);
  return vistos;
}

static int cacaFamiliaDe(int tipo, const char *chave) {
  if (caca_tipo_pessoa(tipo)) return CQ_FAM_DIRETOR;
  if (tipo == CACA_TRILHA && chave &&
      (strstr(chave, "oscar") || strstr(chave, "premio") || strstr(chave, "award")))
    return CQ_FAM_PREMIO;
  return CQ_FAM_TRILHA;
}

static int cacaDegrausNivel(int degraus) {
  if (degraus & CONQ_ORDEM) return 5;
  if (degraus & CONQ_COMPLETA) return 4;
  if (degraus & CONQ_QUASE) return 3;
  if (degraus & CONQ_METADE) return 2;
  if (degraus & CONQ_PRIMEIRO) return 1;
  return 0;
}

static int cacaNivelDe(const CacaInfo *ci) {
  int emOrdem = ((ci->ganhos | ci->degraus) & CONQ_ORDEM) != 0;
  int nv = cqregra_nivel(ci->vistos, ci->total, emOrdem);
  int dg = cacaDegrausNivel(ci->ganhos | ci->degraus);
  return dg > nv ? dg : nv;
}

struct CqdLocal {
  char estado[208], ledger[208], imdb[32];
  long long concluidoMs;
  PassoLocal passos[sizeof TRILHAS_G / sizeof TRILHAS_G[0]][CQ_TRILHA_MAX];
  CacaInfo cacas[CACA_MAX];
  int nCacas;
};

static void fotografarLocal(CqdLocal *local, const char *id) {
  ProgRegistro regs[PROG_MAX];
  int n = prog_ler(regs, PROG_MAX);
  arquivo(local->estado, sizeof local->estado, "");
  arquivo(local->ledger, sizeof local->ledger, "-completed");
  snprintf(local->imdb, sizeof local->imdb, "%s", id ? id : "");
  local->concluidoMs = local->imdb[0] ? prog_agora_ms() : 0;
  local->nCacas = 0;
  int cn = caca_n();
  for (int i = 0; i < cn && local->nCacas < CACA_MAX; i++)
    if (caca_info(i, &local->cacas[local->nCacas])) local->nCacas++;
  for (int ti = 0; ti < TRILHAS_G_N; ti++) {
    const CqTrilha *t = &TRILHAS_G[ti];
    if (t->n <= CQ_TRILHA_MAX) fotografarPassos(t, regs, n, local->passos[ti]);
  }
}

CqdLocal *cqd_local_fotografar(const char *id) {
  if (!ajustes_conquistas()) return NULL;
  CqdLocal *local = malloc(sizeof *local);
  if (local) fotografarLocal(local, id);
  return local;
}

int cqd_local_ativo(const CqdLocal *local) {
  char nome[208];
  arquivo(nome, sizeof nome, "");
  return !strcmp(nome, local->estado);
}

static void atualizarSemTrava(const CqdLocal *local, const char *concluido) {
  CqEstado s, antes;
  char buf[16384];
  size_t off = 0;
  carregarArquivo(local->estado, &s);
  antes = s;
  buf[0] = 0;
  for (int ti = 0; ti < TRILHAS_G_N; ti++) {
    const CqTrilha *t = &TRILHAS_G[ti];
    long long fim[CQ_TRILHA_MAX];
    unsigned char visto[CQ_TRILHA_MAX];
    char chave[CQ_CHAVE_MAX + 1];
    if (t->n > CQ_TRILHA_MAX) continue;
    int vistos = lerPassosArquivo(t, local->passos[ti], local->ledger,
                                  concluido, local->concluidoMs, visto, fim);
    for (int i = 0; i < t->n; i++) if (fim[i]) {
      int n = snprintf(buf + off, sizeof buf - off, "%s %lld\n", t->p[i].imdb, fim[i]);
      if (n < 0 || (size_t)n >= sizeof buf - off) return;
      off += (size_t)n;
    }
    snprintf(chave, sizeof chave, "trilha:%s", t->id);
    int nivel = cqregra_nivel(vistos, t->n, 0);
    int cac = 0;
    for (int i = 0; i < local->nCacas; i++) {
      const CacaInfo *ci = &local->cacas[i];
      if (ci->tipo != CACA_TRILHA || strcmp(ci->lista, t->id)) continue;
      cac = 1;
      if (ci->total > 0) {
        if (ci->vistos > vistos && ci->total == t->n) vistos = ci->vistos;
        int nvc = cacaNivelDe(ci);
        if (nvc > nivel) nivel = nvc;
      }
      break;
    }
    if (!vistos && !cac && !cqregra_buscar(&s, chave)) continue;
    const char *nome = ti == 0 ? "Os vencedores do Oscar de Melhor Filme" : t->nome;
    int subiu = cqregra_registrar(&s, chave, CQ_FAM_PREMIO, nome,
                      nivel, vistos, t->n, (long)time(NULL));
    if (!concluido && subiu > 0)
      for (int i = 0; i < s.n; i++)
        if (!strcmp(s.e[i].chave, chave)) s.e[i].avisado = s.e[i].nivel;
  }
  for (int ciIdx = 0; ciIdx < local->nCacas; ciIdx++) {
    const CacaInfo *ci = &local->cacas[ciIdx];
    char chave[96], nome[96];
    if (ci->total <= 0) continue;
    caca_chave(ci->tipo, ci->alvo, ci->lista, chave, sizeof chave);
    if (!chave[0] || !strcmp(chave, "?") || cqd_trilha_buscar(chave)) continue;
    int fam = cacaFamiliaDe(ci->tipo, chave);
    int nivel = cacaNivelDe(ci);
    snprintf(nome, sizeof nome, "%s", ci->nome[0] ? ci->nome : chave);
    int subiu = cqregra_registrar(&s, chave, fam, nome, nivel,
                                 ci->vistos, ci->total, (long)time(NULL));
    if ((!concluido || !(ci->flags & CACA_F_SEMEADA)) && subiu > 0)
      for (int i = 0; i < s.n; i++)
        if (!strcmp(s.e[i].chave, chave)) s.e[i].avisado = s.e[i].nivel;
  }
  char *antigo = dados_ler(local->ledger);
  if ((antigo && strcmp(antigo, buf)) || (!antigo && off)) {
    if (dados_gravar(local->ledger, buf)) atomic_fetch_add(&cqdCompletedGen, 1);
  }
  free(antigo);
  if (memcmp(&s, &antes, sizeof s)) gravarArquivo(local->estado, &s);
}

void cqd_local_atualizar(const CqdLocal *local) {
  pthread_mutex_lock(&atuMtx);
  // Baseline antes de gravar o progresso desta sessao: importar nao avisa.
  atualizarSemTrava(local, NULL);
  if (local->imdb[0]) atualizarSemTrava(local, local->imdb);
  pthread_mutex_unlock(&atuMtx);
}

void cqd_atualizar_local(void) { cqd_concluir_local(NULL); }

void cqd_concluir_local(const char *id) {
  if (!ajustes_conquistas()) return;
  CqdLocal local;
  fotografarLocal(&local, id);
  cqd_local_atualizar(&local);
}

// ------------------------------- servidor & mapa ----------------------------
#define SRV_RAR_MAX   128
#define SRV_AMG_MAX    64
#define SRV_AMG_NOMES   8
#define MAPA_SEEN_MAX 1024
#define MAPA_SET_MAX   64

typedef struct { char chave[96]; int permil; } SrvRar;
typedef struct {
  char chave[96];
  char nomes[SRV_AMG_NOMES][40];
  int total;
} SrvAmg;

typedef struct {
  SrvRar rar[SRV_RAR_MAX];
  int nRar;
  SrvAmg amg[SRV_AMG_MAX];
  int nAmg;
  int comunidade, temporada;
  int mapaOk;
  int decadas[CQD_DECADAS];
  char paises[MAPA_SET_MAX][32];
  int nPaises, paisesCount;
  char idiomas[MAPA_SET_MAX][8];
  int nIdiomas, idiomasCount;
} SrvCache;

#ifdef NV_REC_URL
typedef struct {
  char url[320];
  char dono[208];
  char arq[216];
  char aut[NV_AUT_TAM], via[64], perfil[64];
} SrvJob;
#endif

static pthread_mutex_t srvMtx = PTHREAD_MUTEX_INITIALIZER;
static int srvInFlight;
static char srvPendDono[208], srvPendArq[216];
static char *srvPendJson;
static char srvDono[208];
static SrvCache srvCache;
static unsigned srvSeq = 1;
#ifdef NV_REC_URL
static time_t srvUltSync;
static char srvUltSyncDono[208];
#endif

static const char *jSkip(const char *p, const char *fim) {
  while (p < fim && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
  return p;
}

static const char *jReadStr(const char *p, const char *fim, char *dst, size_t tam) {
  size_t n = 0;
  if (dst && tam) dst[0] = 0;
  if (!p || p >= fim || *p != '"') return p;
  p++;
  while (p < fim && *p != '"') {
    unsigned char ch = (unsigned char)*p++;
    if (ch == '\\' && p < fim) {
      char e = *p++;
      if (e == 'n') ch = '\n';
      else if (e == 't') ch = '\t';
      else if (e == 'r') ch = '\r';
      else if (e == 'u' && p + 4 <= fim) {
        unsigned cp = 0;
        for (int k = 0; k < 4; k++) {
          char h = p[k];
          unsigned d = (h >= '0' && h <= '9') ? (unsigned)(h - '0') :
                       (h >= 'a' && h <= 'f') ? (unsigned)(h - 'a' + 10) :
                       (h >= 'A' && h <= 'F') ? (unsigned)(h - 'A' + 10) : 0u;
          cp = (cp << 4) | d;
        }
        p += 4;
        if (dst && n + 4 < tam) {
          if (cp < 0x80u) dst[n++] = (char)cp;
          else if (cp < 0x800u) {
            dst[n++] = (char)(0xC0u | (cp >> 6));
            dst[n++] = (char)(0x80u | (cp & 0x3Fu));
          } else {
            dst[n++] = (char)(0xE0u | (cp >> 12));
            dst[n++] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
            dst[n++] = (char)(0x80u | (cp & 0x3Fu));
          }
        }
        continue;
      } else ch = (unsigned char)e;
    }
    if (dst && n + 1 < tam) dst[n++] = (char)ch;
  }
  if (dst && tam) dst[n] = 0;
  return (p < fim && *p == '"') ? p + 1 : fim;
}

static const char *jMatchBrace(const char *p, const char *fim) {
  char open, close;
  int dep = 0;
  if (!p || p >= fim || (*p != '{' && *p != '[')) return fim;
  open = *p;
  close = (open == '{') ? '}' : ']';
  for (; p < fim; p++) {
    if (*p == '"') {
      p = jReadStr(p, fim, NULL, 0) - 1;
      continue;
    }
    if (*p == open) dep++;
    else if (*p == close && --dep == 0) return p;
  }
  return fim;
}

static const char *jValEnd(const char *p, const char *fim) {
  p = jSkip(p, fim);
  if (p >= fim) return fim;
  if (*p == '"') return jReadStr(p, fim, NULL, 0);
  if (*p == '{' || *p == '[') {
    const char *c = jMatchBrace(p, fim);
    return c < fim ? c + 1 : fim;
  }
  while (p < fim && *p != ',' && *p != '}' && *p != ']') p++;
  return p;
}

static int jFindKey(const char *objIni, const char *objFim, const char *chave,
                    const char **valIni, const char **valFim) {
  const char *p = jSkip(objIni, objFim);
  if (p >= objFim || *p != '{') return 0;
  p++;
  while (p < objFim) {
    char k[96];
    const char *v, *ve;
    p = jSkip(p, objFim);
    if (p >= objFim || *p == '}') break;
    if (*p == ',') { p++; continue; }
    if (*p != '"') break;
    p = jReadStr(p, objFim, k, sizeof k);
    p = jSkip(p, objFim);
    if (p >= objFim || *p != ':') break;
    v = jSkip(p + 1, objFim);
    ve = jValEnd(v, objFim);
    if (!strcmp(k, chave)) {
      if (valIni) *valIni = v;
      if (valFim) *valFim = ve;
      return 1;
    }
    p = ve;
  }
  return 0;
}

static void mapaNormAdd(char dst[][32], int *pn, int cap, const char *raw) {
  char clean[32];
  size_t len = 0;
  if (!raw) return;
  while (*raw) {
    while (*raw && (*raw == ',' || *raw == '/' || *raw == ';' || *raw == ' ' || *raw == '\t')) raw++;
    if (!*raw) break;
    len = 0;
    while (*raw && *raw != ',' && *raw != '/' && *raw != ';' && len + 1 < sizeof clean)
      clean[len++] = *raw++;
    while (len > 0 && (clean[len - 1] == ' ' || clean[len - 1] == '\t')) len--;
    clean[len] = 0;
    if (!len || !strcasecmp(clean, "N/A") || !strcasecmp(clean, "unknown")) continue;
    int dup = 0;
    for (int i = 0; i < *pn; i++)
      if (!strcasecmp(dst[i], clean)) { dup = 1; break; }
    if (!dup && *pn < cap) snprintf(dst[(*pn)++], 32, "%s", clean);
  }
}

static void mapaNormAddLang(char dst[][8], int *pn, int cap, const char *raw) {
  char c[8];
  size_t n = 0;
  if (!raw || !raw[0]) return;
  while (raw[n] && raw[n] != '-' && raw[n] != '_' && raw[n] != ' ' && n + 1 < sizeof c) {
    c[n] = (char)tolower((unsigned char)raw[n]);
    n++;
  }
  c[n] = 0;
  if (n < 2 || !strcmp(c, "xx")) return;
  for (int i = 0; i < *pn; i++) if (!strcasecmp(dst[i], c)) return;
  if (*pn < cap) snprintf(dst[(*pn)++], 8, "%s", c);
}

static void srvParseJson(const char *json) {
  const char *ini, *fim, *vi, *vf;
  memset(&srvCache, 0, sizeof srvCache);
  if (!json || !json[0]) return;
  ini = jSkip(json, json + strlen(json));
  if (*ini != '{') return;
  fim = jMatchBrace(ini, json + strlen(json));
  if (fim <= ini) return;
  fim++;

  if (jFindKey(ini, fim, "comunidade", &vi, &vf))
    srvCache.comunidade = (int)strtol(vi, NULL, 10);
  if (jFindKey(ini, fim, "temporada", &vi, &vf))
    srvCache.temporada = (int)strtol(vi, NULL, 10);

  if (jFindKey(ini, fim, "raridade", &vi, &vf) && *vi == '{') {
    const char *p = vi + 1;
    while (p < vf && srvCache.nRar < SRV_RAR_MAX) {
      char k[96];
      const char *v, *ve;
      p = jSkip(p, vf);
      if (p >= vf || *p == '}') break;
      if (*p == ',') { p++; continue; }
      if (*p != '"') break;
      p = jReadStr(p, vf, k, sizeof k);
      p = jSkip(p, vf);
      if (p >= vf || *p != ':') break;
      v = jSkip(p + 1, vf);
      ve = jValEnd(v, vf);
      if (k[0] && v < ve && ((*v >= '0' && *v <= '9') || *v == '-')) {
        snprintf(srvCache.rar[srvCache.nRar].chave, 96, "%s", k);
        srvCache.rar[srvCache.nRar].permil = (int)(strtod(v, NULL) + 0.5);
        srvCache.nRar++;
      }
      p = ve;
    }
  }

  if (jFindKey(ini, fim, "amigosNaTrilha", &vi, &vf) && *vi == '{') {
    const char *p = vi + 1;
    while (p < vf && srvCache.nAmg < SRV_AMG_MAX) {
      char k[96];
      const char *v, *ve;
      p = jSkip(p, vf);
      if (p >= vf || *p == '}') break;
      if (*p == ',') { p++; continue; }
      if (*p != '"') break;
      p = jReadStr(p, vf, k, sizeof k);
      p = jSkip(p, vf);
      if (p >= vf || *p != ':') break;
      v = jSkip(p + 1, vf);
      ve = jValEnd(v, vf);
      if (k[0] && *v == '[') {
        SrvAmg *a = &srvCache.amg[srvCache.nAmg];
        const char *ap = v + 1;
        memset(a, 0, sizeof *a);
        snprintf(a->chave, sizeof a->chave, "%s", k);
        while (ap < ve) {
          const char *ee;
          ap = jSkip(ap, ve);
          if (ap >= ve || *ap == ']') break;
          if (*ap == ',') { ap++; continue; }
          ee = jValEnd(ap, ve);
          if (*ap == '{') {
            char nm[40] = "";
            const char *ni, *nf;
            if (jFindKey(ap, ee, "nome", &ni, &nf) && *ni == '"')
              jReadStr(ni, nf, nm, sizeof nm);
            else if (jFindKey(ap, ee, "id", &ni, &nf) && *ni == '"')
              jReadStr(ni, nf, nm, sizeof nm);
            if (nm[0] && a->total < SRV_AMG_NOMES)
              snprintf(a->nomes[a->total], sizeof a->nomes[0], "%s", nm);
            a->total++;
          }
          ap = ee;
        }
        if (a->total > 0) srvCache.nAmg++;
      }
      p = ve;
    }
  }

  if (jFindKey(ini, fim, "mapa", &vi, &vf) && *vi == '{') {
    const char *mi, *mf;
    if (jFindKey(vi, vf, "ok", &mi, &mf))
      srvCache.mapaOk = (int)strtol(mi, NULL, 10) > 0;
    if (jFindKey(vi, vf, "decadas", &mi, &mf) && *mi == '[') {
      const char *dp = mi + 1;
      int di = 0;
      while (dp < mf && di < CQD_DECADAS) {
        dp = jSkip(dp, mf);
        if (dp >= mf || *dp == ']') break;
        if (*dp == ',') { dp++; continue; }
        srvCache.decadas[di++] = (int)strtol(dp, NULL, 10);
        dp = jValEnd(dp, mf);
      }
    }
    if (jFindKey(vi, vf, "paises", &mi, &mf)) {
      if (*mi == '[') {
        const char *pp = mi + 1;
        while (pp < mf) {
          const char *pe;
          char tok[32];
          pp = jSkip(pp, mf);
          if (pp >= mf || *pp == ']') break;
          if (*pp == ',') { pp++; continue; }
          pe = jValEnd(pp, mf);
          if (*pp == '"') {
            jReadStr(pp, pe, tok, sizeof tok);
            mapaNormAdd(srvCache.paises, &srvCache.nPaises, MAPA_SET_MAX, tok);
          }
          pp = pe;
        }
        srvCache.paisesCount = srvCache.nPaises;
      } else if (*mi >= '0' && *mi <= '9') {
        srvCache.paisesCount = (int)strtol(mi, NULL, 10);
      }
    }
    if (jFindKey(vi, vf, "idiomas", &mi, &mf)) {
      if (*mi == '[') {
        const char *lp = mi + 1;
        while (lp < mf) {
          const char *le;
          char tok[16];
          lp = jSkip(lp, mf);
          if (lp >= mf || *lp == ']') break;
          if (*lp == ',') { lp++; continue; }
          le = jValEnd(lp, mf);
          if (*lp == '"') {
            jReadStr(lp, le, tok, sizeof tok);
            mapaNormAddLang(srvCache.idiomas, &srvCache.nIdiomas, MAPA_SET_MAX, tok);
          }
          lp = le;
        }
        srvCache.idiomasCount = srvCache.nIdiomas;
      } else if (*mi >= '0' && *mi <= '9') {
        srvCache.idiomasCount = (int)strtol(mi, NULL, 10);
      }
    }
  }
}

static void srvAdopt(void) {
  const char *u = sessao_usuario();
  char dono[208] = "";
  char *pend = NULL;
  char pendArq[216] = "";
  int pendMatch = 0;
  if (u && u[0]) arquivo(dono, sizeof dono, "");
  pthread_mutex_lock(&srvMtx);
  if (srvPendJson) {
    if (dono[0] && !strcmp(srvPendDono, dono)) {
      pend = srvPendJson;
      snprintf(pendArq, sizeof pendArq, "%s", srvPendArq);
      srvPendJson = NULL;
      pendMatch = 1;
    } else if (!srvInFlight) {
      free(srvPendJson);
      srvPendJson = NULL;
    }
  }
  pthread_mutex_unlock(&srvMtx);

  if (pendMatch && pend) {
    if (pendArq[0]) dados_gravar(pendArq, pend);
    snprintf(srvDono, sizeof srvDono, "%s", dono);
    srvParseJson(pend);
    srvSeq++;
    free(pend);
    return;
  }
  int vazio = !srvCache.nRar && !srvCache.nAmg && !srvCache.mapaOk && !srvCache.comunidade;
  if (strcmp(srvDono, dono) || (dono[0] && vazio)) {
    int mudou = strcmp(srvDono, dono) != 0;
    snprintf(srvDono, sizeof srvDono, "%s", dono);
    if (mudou) memset(&srvCache, 0, sizeof srvCache);
    if (dono[0]) {
      char arq[216];
      arquivo(arq, sizeof arq, "-srv");
      char *disk = dados_ler(arq);
      if (disk) { srvParseJson(disk); free(disk); srvSeq++; }
    }
    if (mudou) srvSeq++;
  }
}

#ifdef NV_REC_URL
static void *srvThreadFn(void *arg) {
  SrvJob *j = (SrvJob *)arg;
  const char *cab[4];
  int st = 0, n = 0;
  char *body;
  if (j->aut[0]) cab[n++] = j->aut;
  if (j->via[0]) cab[n++] = j->via;
  if (j->perfil[0]) cab[n++] = j->perfil;
  cab[n] = NULL;
  body = rede_baixar_st(j->url, 8, cab, &st);
  pthread_mutex_lock(&srvMtx);
  if (st == 200 && body && body[0]) {
    free(srvPendJson);
    srvPendJson = body;
    snprintf(srvPendDono, sizeof srvPendDono, "%s", j->dono);
    snprintf(srvPendArq, sizeof srvPendArq, "%s", j->arq);
  } else {
    free(body);
  }
  srvInFlight = 0;
  pthread_mutex_unlock(&srvMtx);
  free(j);
  return NULL;
}
#endif

void cqd_sincronizar_servidor(void) {
  srvDono[0] = 0;
  srvAdopt();
#ifndef NV_REC_URL
  return;
#else
  if (!NV_REC_URL[0]) return;
  const char *u = sessao_usuario();
  if (!u || !u[0]) return;
  char dono[208], arq[216];
  arquivo(dono, sizeof dono, "");
  arquivo(arq, sizeof arq, "-srv");
  time_t agora = time(NULL);
  SrvJob *j;
  const char *cab[4];
  pthread_t th;
  size_t ulen;
  if (!dono[0] || !arq[0]) return;
  pthread_mutex_lock(&srvMtx);
  if (srvInFlight || (!strcmp(srvUltSyncDono, dono) && agora - srvUltSync < 60)) {
    pthread_mutex_unlock(&srvMtx);
    return;
  }
  pthread_mutex_unlock(&srvMtx);

  j = calloc(1, sizeof *j);
  if (!j) return;
  if (!recomenda_cabecalhos_local(cab, j->aut, sizeof j->aut, j->via, sizeof j->via,
                                  j->perfil, sizeof j->perfil) || !j->aut[0]) {
    free(j);
    return;
  }
  snprintf(j->dono, sizeof j->dono, "%s", dono);
  snprintf(j->arq, sizeof j->arq, "%s", arq);
  snprintf(j->url, sizeof j->url, "%s", NV_REC_URL);
  ulen = strlen(j->url);
  while (ulen > 0 && j->url[ulen - 1] == '/') j->url[--ulen] = 0;
  if (ulen + sizeof("/v1/conquistas") >= sizeof j->url) { free(j); return; }
  strcat(j->url, "/v1/conquistas");

  pthread_mutex_lock(&srvMtx);
  if (srvInFlight) { pthread_mutex_unlock(&srvMtx); free(j); return; }
  srvInFlight = 1;
  srvUltSync = agora;
  snprintf(srvUltSyncDono, sizeof srvUltSyncDono, "%s", dono);
  pthread_mutex_unlock(&srvMtx);

  if (pthread_create(&th, NULL, srvThreadFn, j) == 0) {
    pthread_detach(th);
  } else {
    pthread_mutex_lock(&srvMtx);
    srvInFlight = 0;
    pthread_mutex_unlock(&srvMtx);
    free(j);
  }
#endif
}

static int srvChaveCasa(const char *a, const char *b) {
  if (!a || !b) return 0;
  if (!strcmp(a, b)) return 1;
  if (!strncmp(a, "trilha:", 7) && !strcmp(a + 7, b)) return 1;
  if (!strncmp(b, "trilha:", 7) && !strcmp(a, b + 7)) return 1;
  return 0;
}

int cqd_raridade(const char *chave) {
  srvAdopt();
  if (!chave || !chave[0]) return -1;
  for (int i = 0; i < srvCache.nRar; i++)
    if (srvChaveCasa(srvCache.rar[i].chave, chave)) return srvCache.rar[i].permil;
  return -1;
}

int cqd_amigos_na_trilha(const char *chave) {
  srvAdopt();
  if (!chave || !chave[0]) return 0;
  for (int i = 0; i < srvCache.nAmg; i++)
    if (srvChaveCasa(srvCache.amg[i].chave, chave)) return srvCache.amg[i].total;
  return 0;
}

int cqd_amigos_na_trilha_nomes(const char *chave, char *dst, size_t tam) {
  srvAdopt();
  if (dst && tam) dst[0] = 0;
  if (!chave || !chave[0]) return 0;
  for (int i = 0; i < srvCache.nAmg; i++) {
    if (!srvChaveCasa(srvCache.amg[i].chave, chave)) continue;
    const SrvAmg *a = &srvCache.amg[i];
    if (dst && tam > 0) {
      size_t off = 0;
      int mostrados = a->total < SRV_AMG_NOMES ? a->total : SRV_AMG_NOMES;
      if (mostrados > 3) mostrados = 3;
      for (int k = 0; k < mostrados && a->nomes[k][0]; k++) {
        int wr = snprintf(dst + off, tam - off, "%s%s", k ? ", " : "", a->nomes[k]);
        if (wr < 0 || (size_t)wr >= tam - off) { off = tam - 1; break; }
        off += (size_t)wr;
      }
      if (a->total > mostrados && off + 8 < tam)
        snprintf(dst + off, tam - off, " +%d", a->total - mostrados);
    }
    return a->total;
  }
  return 0;
}

int cqd_comunidade(void) { srvAdopt(); return srvCache.comunidade; }
int cqd_temporada(void) { srvAdopt(); return srvCache.temporada; }

static FarolFichaCache *mapaFichaCache(void) {
  static FarolFichaCache *fc;
  static int tentou;
  static char dirAnt[256];
  const char *d = dados_dir();
  char path[320];
  if (!d || !d[0]) return NULL;
  if (tentou && !strcmp(dirAnt, d)) return fc;
  snprintf(dirAnt, sizeof dirAnt, "%s", d);
  tentou = 1;
  if (!fc) fc = calloc(1, sizeof *fc);
  if (!fc) return NULL;
  farolficha_cache_iniciar(fc);
  snprintf(path, sizeof path, "%s/farol-fichas.bin", d);
  if (!farolficha_ler_arquivo(fc, path)) {
    free(fc);
    fc = NULL;
  }
  return fc;
}

static int mapaAnoDeStr(const char *s) {
  if (!s) return 0;
  for (; *s; s++) {
    if ((s[0] == '1' && s[1] == '9') || (s[0] == '2' && s[1] == '0')) {
      if (isdigit((unsigned char)s[2]) && isdigit((unsigned char)s[3])) {
        int a = (s[0] - '0') * 1000 + (s[1] - '0') * 100 +
                (s[2] - '0') * 10 + (s[3] - '0');
        if (a >= 1900 && a <= 2099) return a;
      }
    }
  }
  return 0;
}

static int mapaRegSeen(char seen[][32], int *nSeen, const char *id) {
  if (!id || !id[0]) return 0;
  for (int i = 0; i < *nSeen; i++)
    if (!strcmp(seen[i], id)) return 1;
  if (*nSeen < MAPA_SEEN_MAX) snprintf(seen[(*nSeen)++], 32, "%s", id);
  return 0;
}

static void mapaRegItem(CqMapa *m, const char *titulo, int ano, const CatItem *ci,
                        char paises[][32], int *nPaises,
                        char idiomas[][8], int *nIdiomas, FarolFichaCache *fc) {
  if (ano >= CQD_DECADA_INI && ano <= 2099) {
    int di = (ano - CQD_DECADA_INI) / 10;
    if (di >= CQD_DECADAS) di = CQD_DECADAS - 1;
    m->decada[di] = 1;
    m->decadaQtd[di]++;
    if (titulo && titulo[0]) {
      if (!m->decadaEx[di][0][0]) {
        snprintf(m->decadaEx[di][0], sizeof m->decadaEx[0][0], "%s", titulo);
      } else if (!m->decadaEx[di][1][0] && strcmp(m->decadaEx[di][0], titulo)) {
        snprintf(m->decadaEx[di][1], sizeof m->decadaEx[0][1], "%s", titulo);
      }
    }
  }
  if (ci) {
    if (ci->pais[0]) mapaNormAdd(paises, nPaises, MAPA_SET_MAX, ci->pais);
    FarolFicha ff;
    memset(&ff, 0, sizeof ff);
    if (!farolsinal_ficha_do_item(ci, &ff) || !ff.idioma) {
      if (fc && farolficha_ler_item(ci, &ff)) {
        int64_t ch = farolficha_chave(&ff);
        if (!ch || !farolficha_obter(fc, ch, &ff)) ff.idioma = 0;
      } else {
        ff.idioma = 0;
      }
    }
    if (ff.idioma) {
      char code[4] = { (char)((ff.idioma >> 8) & 0xFF), (char)(ff.idioma & 0xFF), 0 };
      mapaNormAddLang(idiomas, nIdiomas, MAPA_SET_MAX, code);
    }
  }
}

void cqd_mapa(CqMapa *m) {
  static CqMapa cache;
  static int cacheValido;
  static char cacheDono[208];
  static int cachePf = -1;
  static unsigned cacheDiGen, cacheCatRev, cacheSrvSeq, cacheCompGen;
  static unsigned long long cacheHistGen;

  if (!m) return;
  memset(m, 0, sizeof *m);
  srvAdopt();

  char dono[208];
  arquivo(dono, sizeof dono, "");
  int pf = perfis_ativo();
  if (pf < 0) pf = 0;
  unsigned diGen = diario_geracao(pf);
  unsigned catRev = cat_revisao_itens();
  unsigned compGen = atomic_load(&cqdCompletedGen);
  unsigned long long histGen = cat_historico_geracao();

  if (cacheValido && !strcmp(cacheDono, dono) && cachePf == pf &&
      cacheDiGen == diGen && cacheCatRev == catRev && cacheHistGen == histGen &&
      cacheSrvSeq == srvSeq && cacheCompGen == compGen) {
    *m = cache;
    return;
  }

  char (*seen)[32] = calloc(MAPA_SEEN_MAX, sizeof *seen);
  int nSeen = 0;
  char paises[MAPA_SET_MAX][32], idiomas[MAPA_SET_MAX][8];
  int nPaises = 0, nIdiomas = 0;
  FarolFichaCache *fc = mapaFichaCache();

  int nd = diario_n_titulos(pf);
  for (int i = 0; i < nd; i++) {
    DiarioTitulo dt;
    char tit[160] = "";
    int ano = 0;
    if (!diario_titulo_i(pf, i, &dt)) continue;
    diario_nome(dt.id, tit, sizeof tit, &ano, NULL, 0);
    int cidx = cat_indice_por_imdb(dt.id);
    const CatItem *ci = cidx >= 0 ? cat_item(cidx) : NULL;
    if (ano <= 0 && ci) ano = mapaAnoDeStr(ci->meta);
    if (!tit[0] && ci) snprintf(tit, sizeof tit, "%s", ci->titulo);
    mapaRegSeen(seen, &nSeen, dt.id);
    mapaRegItem(m, tit, ano, ci, paises, &nPaises, idiomas, &nIdiomas, fc);
  }

  for (int ti = 0; ti < TRILHAS_G_N; ti++) {
    const CqTrilha *t = &TRILHAS_G[ti];
    unsigned char visto[CQ_TRILHA_MAX];
    long long fim[CQ_TRILHA_MAX];
    if (t->n > CQ_TRILHA_MAX) continue;
    ler_passos(t, visto, fim);
    for (int j = 0; j < t->n; j++) {
      if (!visto[j] || !t->p[j].imdb[0]) continue;
      if (seen && mapaRegSeen(seen, &nSeen, t->p[j].imdb)) continue;
      int cidx = cat_indice_por_imdb(t->p[j].imdb);
      const CatItem *ci = cidx >= 0 ? cat_item(cidx) : NULL;
      int ano = t->p[j].ano > 0 ? t->p[j].ano : (ci ? mapaAnoDeStr(ci->meta) : 0);
      const char *tit = (t->p[j].titulo && t->p[j].titulo[0])
                          ? t->p[j].titulo : (ci ? ci->titulo : "");
      mapaRegItem(m, tit, ano, ci, paises, &nPaises, idiomas, &nIdiomas, fc);
    }
  }
  free(seen);

  if (srvCache.mapaOk) {
    for (int d = 0; d < CQD_DECADAS; d++) {
      if (srvCache.decadas[d] > m->decadaQtd[d]) m->decadaQtd[d] = srvCache.decadas[d];
      if (m->decadaQtd[d] > 0) m->decada[d] = 1;
    }
    for (int i = 0; i < srvCache.nPaises; i++)
      mapaNormAdd(paises, &nPaises, MAPA_SET_MAX, srvCache.paises[i]);
    for (int i = 0; i < srvCache.nIdiomas; i++)
      mapaNormAddLang(idiomas, &nIdiomas, MAPA_SET_MAX, srvCache.idiomas[i]);
  }

  for (int d = 0; d < CQD_DECADAS; d++) {
    if (m->decadaQtd[d] > 0) { m->decada[d] = 1; m->decadas++; }
  }
  m->paises = (srvCache.mapaOk && srvCache.paisesCount > nPaises) ? srvCache.paisesCount : nPaises;
  m->idiomas = (srvCache.mapaOk && srvCache.idiomasCount > nIdiomas) ? srvCache.idiomasCount : nIdiomas;
  m->ok = (m->decadas > 0 || srvCache.mapaOk) ? 1 : 0;

  cache = *m;
  cacheValido = 1;
  snprintf(cacheDono, sizeof cacheDono, "%s", dono);
  cachePf = pf;
  cacheDiGen = diGen;
  cacheCatRev = catRev;
  cacheHistGen = histGen;
  cacheSrvSeq = srvSeq;
  cacheCompGen = compGen;
}

static int contemSemCaso(const char *palheiro, const char *agulha) {
  size_t na;
  if (!palheiro || !agulha || !agulha[0]) return 0;
  na = strlen(agulha);
  for (; *palheiro; palheiro++)
    if (!strncasecmp(palheiro, agulha, na)) return 1;
  return 0;
}

int cqd_sugestoes_diario(CqSugestao *dst, int max) {
  CqSugestao cand[32];
  int nc = 0, i, j, pf = perfis_ativo();
  if (!dst || max <= 0) return 0;
  if (pf < 0) pf = 0;

  for (i = 0; i < TRILHAS_G_N && nc < 32; i++) {
    const CqTrilha *t = &TRILHAS_G[i];
    unsigned char visto[CQ_TRILHA_MAX];
    long long fim[CQ_TRILHA_MAX];
    int v = 0;
    if (caca_achar(CACA_TRILHA, 0, t->id) >= 0) continue;
    if (t->n <= CQ_TRILHA_MAX) {
      v = ler_passos(t, visto, fim);
      for (int k = 0; k < t->n; k++) {
        DiarioTitulo dt;
        if (!visto[k] && t->p[k].imdb[0] && diario_titulo(pf, t->p[k].imdb, &dt)) v++;
      }
    }
    memset(&cand[nc], 0, sizeof cand[nc]);
    cand[nc].tipo = CACA_TRILHA;
    snprintf(cand[nc].lista, sizeof cand[nc].lista, "%s", t->id);
    snprintf(cand[nc].chave, sizeof cand[nc].chave, "trilha:%s", t->id);
    snprintf(cand[nc].nome, sizeof cand[nc].nome, "%s",
             i == 0 ? "Os vencedores do Oscar de Melhor Filme" : t->nome);
    if (t->lema) snprintf(cand[nc].lema, sizeof cand[nc].lema, "%s", t->lema);
    cand[nc].vistos = v;
    cand[nc].total = t->n;
    cand[nc].familia = CQ_FAM_PREMIO;
    nc++;
  }

  int nt = caca_n_trilhas();
  int nd = diario_n_titulos(pf);
  for (i = 0; i < nt && nc < 32; i++) {
    CacaTrilha ct;
    char ch[88];
    int dup = 0, v = 0;
    if (!caca_trilha(i, &ct)) continue;
    if (ct.tipo != CACA_TRILHA && ct.tipo != CACA_SAGA) continue;
    if (caca_achar(ct.tipo, ct.alvo, ct.lista) >= 0) continue;
    caca_chave(ct.tipo, ct.alvo, ct.lista, ch, sizeof ch);
    for (j = 0; j < nc; j++) if (!strcmp(cand[j].chave, ch)) { dup = 1; break; }
    if (dup) continue;

    const char *needle = ct.nome;
    if (!strncasecmp(needle, "The ", 4) && needle[4]) needle += 4;
    for (j = 0; j < nd; j++) {
      DiarioTitulo dt;
      char tit[128] = "";
      if (!diario_titulo_i(pf, j, &dt)) continue;
      if (diario_nome(dt.id, tit, sizeof tit, NULL, NULL, 0) && contemSemCaso(tit, needle)) v++;
    }
    memset(&cand[nc], 0, sizeof cand[nc]);
    cand[nc].tipo = ct.tipo;
    cand[nc].alvo = ct.alvo;
    snprintf(cand[nc].lista, sizeof cand[nc].lista, "%s", ct.lista);
    snprintf(cand[nc].chave, sizeof cand[nc].chave, "%s", ch);
    snprintf(cand[nc].nome, sizeof cand[nc].nome, "%s", ct.nome);
    cand[nc].vistos = v;
    cand[nc].total = 0;
    cand[nc].familia = cacaFamiliaDe(ct.tipo, ch);
    nc++;
  }

  for (i = 1; i < nc; i++) {
    CqSugestao tmp = cand[i];
    int scTmp = (tmp.vistos > 0) ? (tmp.total > 0 ? (tmp.vistos * 1000) / tmp.total + tmp.vistos : tmp.vistos * 10) : -1;
    for (j = i; j > 0; j--) {
      const CqSugestao *prev = &cand[j - 1];
      int scPrev = (prev->vistos > 0) ? (prev->total > 0 ? (prev->vistos * 1000) / prev->total + prev->vistos : prev->vistos * 10) : -1;
      if (scPrev > scTmp) break;
      if (scPrev == scTmp) {
        if (prev->vistos > tmp.vistos) break;
        if (prev->vistos == tmp.vistos && prev->tipo >= tmp.tipo) break;
      }
      cand[j] = cand[j - 1];
    }
    cand[j] = tmp;
  }

  int out = nc < max ? nc : max;
  for (i = 0; i < out; i++) dst[i] = cand[i];
  return out;
}

// ------------------------------- trilhas locais -----------------------------
int cqd_trilha_n(void) { return TRILHAS_G_N; }

const CqTrilha *cqd_trilha(int i) { return i >= 0 && i < TRILHAS_G_N ? &TRILHAS_G[i] : NULL; }

const CqTrilha *cqd_trilha_buscar(const char *chave) {
  if (!chave) return NULL;
  if (!strncmp(chave, "trilha:", 7)) chave += 7;
  for (int i = 0; i < TRILHAS_G_N; i++) if (!strcmp(chave, TRILHAS_G[i].id)) return &TRILHAS_G[i];
  return NULL;
}

int cqd_trilha_vistos(const CqTrilha *t, unsigned char *visto, int max) {
  long long fim[CQ_TRILHA_MAX];
  if (!t || !visto || t->n > CQ_TRILHA_MAX || t->n > max) return 0;
  ler_passos(t, visto, fim);
  return t->n;
}

int cqd_trilha_proximo(const CqTrilha *t, unsigned char *visto, int n) {
  if (!t || !visto) return -1;
  for (int i = 0; i < n; i++) if (!visto[i]) return i;
  return -1;
}

int cqd_trilhas_de(const char *imdb, const char *tipo, const CqTrilha **dst, int max) {
  int n = 0;
  if (!imdb || !*imdb || !tipo || strcmp(tipo, "movie")) return 0;
  for (int i = 0; i < TRILHAS_G_N && n < max; i++) {
    const CqTrilha *t = &TRILHAS_G[i];
    for (int j = 0; j < t->n; j++)
      if (!strcmp(t->p[j].imdb, imdb)) { dst[n++] = t; break; }
  }
  return n;
}
