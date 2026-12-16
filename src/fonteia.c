// FONTEIA — ver src/fonteia.h. A parte pura nao toca em rede, SDL nem disco;
// a assincrona dispara um fio por conjunto e nunca bloqueia o play.
#include "fonteia.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Ganchos fracos dos modulos do app: na build completa as definicoes fortes
// vencem; nos testes os padroes seguros deixam a unidade isolada. O padrao de
// consentimento e DESLIGADO — sem o modulo real nenhum byte sai.
__attribute__((weak)) size_t nv_rec_url_copiar(char *dst, size_t tam) {
  (void)dst; (void)tam; return 0;
}
__attribute__((weak)) int recomenda_cabecalhos(const char **cab, char *aut,
                                               size_t na, char *via, size_t nv,
                                               char *perfil, size_t np) {
  (void)cab; (void)aut; (void)na; (void)via; (void)nv; (void)perfil; (void)np;
  return 0;
}
__attribute__((weak)) int farolconsent_llm_ativo(void) { return 0; }
__attribute__((weak)) int rede_saude_offline(void) { return 0; }
// rede_postar_st e o POST com status da biblioteca de rede do app; fraco aqui
// para os testes linkarem sem rede.c (fonteia_teste_postar cobre o caminho).
__attribute__((weak)) char *rede_postar_st(const char *url, int segundos,
                                           const char *const *cabecalhos, const char *corpo,
                                           int *status) {
  (void)url; (void)segundos; (void)cabecalhos; (void)corpo; (void)status;
  return NULL;
}

// --------------------------------------------------------------------------
// parte pura: nome limpo, CSV de idiomas, JSON do pedido
// --------------------------------------------------------------------------

// Limpa o nome da fonte ANTES de sair da TV: fora tokens com cara de URL ou
// email (o worker recusa o pedido inteiro se sobrar algum) e sequencias
// longas de hex (hash de credencial/caminho). O que sobra e qualidade,
// codec e edicao — o que o julgamento precisa.
static void nomeLimpo(char *dst, size_t cap, const char *src) {
  size_t o = 0;
  const char *p = src ? src : "";
  if (!cap) return;
  while (*p && o + 1 < cap) {
    while (*p == ' ' || *p == '\t') p++;
    if (!*p) break;
    const char *ini = p;
    while (*p && *p != ' ' && *p != '\t') p++;
    size_t n = (size_t)(p - ini), i;
    int ruim = 0, hexRun = 0, hexMax = 0;
    for (i = 0; i < n; i++) {
      char c = ini[i];
      int hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
      hexRun = hex ? hexRun + 1 : 0;
      if (hexRun > hexMax) hexMax = hexRun;
      if (c == '@') ruim = 1;
      if (c == ':' && i + 2 < n && ini[i+1] == '/' && ini[i+2] == '/') ruim = 1;
    }
    if (n >= 4 && !strncmp(ini, "www.", 4)) ruim = 1;
    if (hexMax >= 24) ruim = 1;
    if (!ruim) {
      if (o && o + 1 < cap) dst[o++] = ' ';
      if (o + n >= cap) n = cap - o - 1;
      memcpy(dst + o, ini, n); o += n;
    }
  }
  dst[o] = 0;
}

// byte de controle nunca entra no JSON; valida idioma "pt"/"pt-BR".
static int idiomaOk(const char *s, size_t n) {
  size_t i, hifens = 0;
  if (n < 2 || n > 10) return 0;
  for (i = 0; i < n; i++) {
    char c = s[i];
    if (c == '-') { if (++hifens > 1 || i == 0 || i + 1 == n) return 0; continue; }
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) return 0;
  }
  return 1;
}

// Acrescenta `s` em JSON (com aspas e escape) ao buffer cursorado.
static size_t jsStr(char *dst, size_t cap, size_t o, const char *s) {
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  if (o + 1 < cap) dst[o++] = '"';
  for (; *p && o + 1 < cap; p++) {
    unsigned char c = *p;
    if (c == '"' || c == '\\') {
      if (o + 2 >= cap) break;
      dst[o++] = '\\'; dst[o++] = (char)c;
    } else if (c >= 32 && c != 127) {
      dst[o++] = (char)c;
    }   // controles e 127 simplesmente nao entram
  }
  if (o + 1 < cap) dst[o++] = '"';
  dst[o < cap ? o : cap - 1] = 0;
  return o;
}

static size_t jsRaw(char *dst, size_t cap, size_t o, const char *s) {
  size_t n = strlen(s);
  if (o + n >= cap) n = cap - o - 1;
  memcpy(dst + o, s, n); o += n;
  dst[o] = 0;
  return o;
}

static size_t jsNum(char *dst, size_t cap, size_t o, double v) {
  char t[32];
  snprintf(t, sizeof t, "%.2f", v);
  // o JSON do worker e numerico com ponto, independente de locale
  return jsRaw(dst, cap, o, t);
}

static size_t jsCsvIdiomas(char *dst, size_t cap, size_t o, const char *csv, int max) {
  int k = 0;
  const char *p = csv;
  o = jsRaw(dst, cap, o, "[");
  if (p) while (*p && k < max) {
    const char *ini = p;
    while (*p && *p != ',') p++;
    if (idiomaOk(ini, (size_t)(p - ini))) {
      if (k) o = jsRaw(dst, cap, o, ",");
      dst[o < cap ? o : cap - 1] = 0;
      { char tmp[12]; size_t n = (size_t)(p - ini) < sizeof tmp - 1 ? (size_t)(p - ini) : sizeof tmp - 1;
        memcpy(tmp, ini, n); tmp[n] = 0;
        o = jsStr(dst, cap, o, tmp); }
      k++;
    }
    while (*p == ',') p++;
  }
  o = jsRaw(dst, cap, o, "]");
  return o;
}

size_t fonteia_pedido_json(char *dst, size_t cap, const FonteiaPedido *p,
                           const FonteiaCand *c, int n) {
  size_t o = 0;
  int i;
  char num[64];
  if (!dst || cap < 256 || !p || !c || n < 1 || n > FONTEIA_MAX) return 0;
  if (p->vazaoMbps <= 0.0) return 0;   // a API exige a medida; sem ela, sem consulta
  dst[0] = 0;
  o = jsRaw(dst, cap, o, "{\"conjunto\":");
  o = jsStr(dst, cap, o, p->conjunto);
  o = jsRaw(dst, cap, o, ",\"titulo\":");
  o = jsStr(dst, cap, o, p->titulo ? p->titulo : "");
  snprintf(num, sizeof num, ",\"tipo\":\"%s\"", p->tipo == FONTEIA_EPISODIO ? "episodio" : "filme");
  o = jsRaw(dst, cap, o, num);
  if (p->tipo == FONTEIA_EPISODIO) {
    snprintf(num, sizeof num, ",\"temporada\":%d,\"episodio\":%d", p->temporada, p->episodio);
    o = jsRaw(dst, cap, o, num);
  }
  if (p->idiomasPreferidos && *p->idiomasPreferidos) {
    o = jsRaw(dst, cap, o, ",\"idiomas_preferidos\":");
    o = jsCsvIdiomas(dst, cap, o, p->idiomasPreferidos, 6);
  }
  o = jsRaw(dst, cap, o, ",\"capacidades\":{");
  if (p->resolucaoMax > 0) {
    snprintf(num, sizeof num, "\"resolucao_max\":%d,", p->resolucaoMax);
    o = jsRaw(dst, cap, o, num);
  }
  snprintf(num, sizeof num, "\"hdr\":%s,\"dolby_vision\":%s,\"hlg\":%s",
           p->hdrCap ? "true" : "false", p->dvCap ? "true" : "false", p->hlgCap ? "true" : "false");
  o = jsRaw(dst, cap, o, num);
  if (p->codecsHw && *p->codecsHw) {
    o = jsRaw(dst, cap, o, ",\"codecs_hw\":");
    o = jsCsvIdiomas(dst, cap, o, p->codecsHw, 12);   // mesmo formato de lista curta
  }
  o = jsRaw(dst, cap, o, "},\"rede\":{\"vazao_mbps\":");
  o = jsNum(dst, cap, o, p->vazaoMbps);
  snprintf(num, sizeof num, ",\"estavel\":%s}", p->redeEstavel ? "true" : "false");
  o = jsRaw(dst, cap, o, num);
  o = jsRaw(dst, cap, o, ",\"restricoes\":{},\"candidatas\":[");
  for (i = 0; i < n; i++) {
    char limpo[240], id[8];
    if (i) o = jsRaw(dst, cap, o, ",");
    snprintf(id, sizeof id, "f%d", i);
    o = jsRaw(dst, cap, o, "{\"id\":");
    o = jsStr(dst, cap, o, id);
    o = jsRaw(dst, cap, o, ",\"nome\":");
    nomeLimpo(limpo, sizeof limpo, c[i].nome);
    if (!limpo[0]) snprintf(limpo, sizeof limpo, "f%d", i);         // o worker exige nome nao vazio: cai no proprio id
    o = jsStr(dst, cap, o, limpo);
    if (c[i].resolucao > 0) {
      snprintf(num, sizeof num, ",\"resolucao\":%d", c[i].resolucao);
      o = jsRaw(dst, cap, o, num);
    }
    if (c[i].codec[0]) {
      o = jsRaw(dst, cap, o, ",\"codec\":");
      o = jsStr(dst, cap, o, c[i].codec);
    }
    snprintf(num, sizeof num, ",\"hdr\":%s", (c[i].hdr || c[i].dolbyVision) ? "true" : "false");
    o = jsRaw(dst, cap, o, num);
    if (c[i].bitrateMbps > 0.0) {
      o = jsRaw(dst, cap, o, ",\"bitrate_mbps\":");
      o = jsNum(dst, cap, o, c[i].bitrateMbps);
    }
    if (c[i].tamanhoMb > 0.0) {
      o = jsRaw(dst, cap, o, ",\"tamanho_mb\":");
      o = jsNum(dst, cap, o, c[i].tamanhoMb);
    }
    snprintf(num, sizeof num, ",\"tipo_fonte\":\"%s\"",
             c[i].tipoFonte == FONTEIA_TF_DEBRID ? "debrid" :
             c[i].tipoFonte == FONTEIA_TF_DIRETO ? "direto" :
             c[i].tipoFonte == FONTEIA_TF_P2P ? "p2p" : "desconhecido");
    o = jsRaw(dst, cap, o, num);
    if (c[i].seeders >= 0) {
      snprintf(num, sizeof num, ",\"seeders\":%d", c[i].seeders);
      o = jsRaw(dst, cap, o, num);
    }
    if (c[i].audioIdiomas[0]) {
      o = jsRaw(dst, cap, o, ",\"audio_idiomas\":");
      o = jsCsvIdiomas(dst, cap, o, c[i].audioIdiomas, 8);
    }
    if (c[i].multipartes) o = jsRaw(dst, cap, o, ",\"multipartes\":true");
    if (c[i].provedor[0]) {
      o = jsRaw(dst, cap, o, ",\"provedor\":");
      o = jsStr(dst, cap, o, c[i].provedor);
    }
    o = jsRaw(dst, cap, o, "}");
  }
  snprintf(num, sizeof num, "],\"modo\":\"automatico\",\"consentiu\":%s}", p->consentiu ? "true" : "false");
  o = jsRaw(dst, cap, o, num);
  return o + 1 >= cap ? 0 : o;
}

// --------------------------------------------------------------------------
// parte pura: validacao da resposta
// --------------------------------------------------------------------------

// Le uma string JSON em *pp (posicionado na aspa), devolve em dst e avanca.
// Estrito: qualquer escape fora de \" \\ devolve 0 — a resposta do worker
// nao precisa de unicode escapado para ids, e rigidez e seguranca aqui.
static int leStr(const char **pp, char *dst, size_t cap) {
  const char *p = *pp;
  size_t o = 0;
  if (*p != '"') return 0;
  p++;
  while (*p && *p != '"') {
    char c = *p;
    if (c == '\\') {
      p++;
      if (*p != '"' && *p != '\\' && *p != '/') return 0;
      c = *p;
    }
    if ((unsigned char)c < 32) return 0;
    if (o + 1 < cap) dst[o++] = c;
    p++;
  }
  if (*p != '"') return 0;
  dst[o] = 0;
  *pp = p + 1;
  return 1;
}

static void pulaEspaco(const char **pp) {
  while (**pp == ' ' || **pp == '\t' || **pp == '\n' || **pp == '\r') (*pp)++;
}

// Procura "chave" no nivel raso do objeto e deixa *pp depois dos dois pontos.
// Implementacao deliberadamente simples: o envelope do worker e gerado pelo
// proprio servidor, sem objetos aninhados antes das chaves de interesse.
static int achaChave(const char *json, const char *chave, const char **pp) {
  char padrao[40];
  const char *h;
  snprintf(padrao, sizeof padrao, "\"%s\"", chave);
  h = strstr(json, padrao);
  if (!h) return 0;
  h += strlen(padrao);
  pulaEspaco(&h);
  if (*h != ':') return 0;
  h++;
  pulaEspaco(&h);
  *pp = h;
  return 1;
}

int fonteia_resposta_validar(const char *json, const char *conjunto, int nCands,
                             int *rank, int nRank) {
  const char *p;
  char t[64];
  int i, n = 0;
  if (!json || !conjunto || !rank || nCands < 1 || nCands > FONTEIA_MAX || nRank < nCands)
    return 0;
  for (i = 0; i < nRank; i++) rank[i] = -1;
  // conjunto exato: resposta de outro conjunto nao vale nada
  if (!achaChave(json, "conjunto", &p) || !leStr(&p, t, sizeof t)) return 0;
  if (strcmp(t, conjunto)) return 0;
  if (!achaChave(json, "ordem", &p) || *p != '[') return 0;
  p++;
  pulaEspaco(&p);
  if (*p == ']') return 0;   // ordem vazia nao ordena nada
  while (*p && *p != ']') {
    char id[8];
    long idx;
    if (!leStr(&p, id, sizeof id)) return 0;
    if (id[0] != 'f' || !id[1]) return 0;
    for (i = 1; id[i]; i++) if (id[i] < '0' || id[i] > '9') return 0;
    idx = atol(id + 1);
    if (idx < 0 || idx >= nCands) return 0;      // id inventado pelo modelo
    if (rank[idx] != -1) return 0;               // repeticao
    rank[idx] = n++;
    pulaEspaco(&p);
    if (*p == ',') { p++; pulaEspaco(&p); continue; }
    if (*p == ']') break;
    return 0;
  }
  if (*p != ']') return 0;
  return n > 0 ? n : 0;
}

// --------------------------------------------------------------------------
// parte pura: permutacao da fila
// --------------------------------------------------------------------------

// rank por CANDIDATA do conjunto; a fila carrega numeros de candidata (o
// chamador traduz de/para o indice da lista). Ordenacao por insercao,
// estavel: as ranqueadas sobem na ordem do worker, as ausentes ficam no fim
// na ordem relativa de sempre, e com pinPrimeiro a primeira — a escolha
// lembrada da pessoa — nao sai do lugar.
void fonteia_permutar(int *fila, int nf, const int *rank, int pinPrimeiro) {
  int inicio = pinPrimeiro ? 1 : 0, i, j;
  if (!fila || nf < 2 || !rank) return;
  for (i = inicio + 1; i < nf; i++) {
    int v = fila[i];
    int rv = rank[v] >= 0 ? rank[v] : (1 << 30);
    for (j = i - 1; j >= inicio; j--) {
      int rj = rank[fila[j]] >= 0 ? rank[fila[j]] : (1 << 30);
      if (rj <= rv) break;   // empate e ausentes: ordem original preservada
      fila[j + 1] = fila[j];
    }
    fila[j + 1] = v;
  }
}

// A costura completa de aplicacao, na forma exata em que o caminho real do
// automatico (stream_primeira_boa_sessao) a usa: a ordem so entra se estiver
// PRONTA e validada para este conjunto; a traducao de candidata para indice
// da lista usa o mapa gravado no disparo; a preferida pregada nunca cai.
int fonteia_aplicar(const char *conjunto, const int *mapa, int mapaN,
                    int *fila, int nf, int pin, int total) {
  int rank[FONTEIA_MAX], rankLista[512], i;
  if (!conjunto || !mapa || !fila || nf < 2 || mapaN < 1 ||
      total > (int)(sizeof rankLista / sizeof rankLista[0])) return 0;
  if (!fonteia_ordem_pronta(conjunto, mapaN, rank, FONTEIA_MAX)) return 0;
  for (i = 0; i < total; i++) rankLista[i] = -1;
  for (i = 0; i < mapaN; i++) {
    int li = mapa[i];
    if (li >= 0 && li < total) rankLista[li] = rank[i];
  }
  fonteia_permutar(fila, nf, rankLista, pin);
  return 1;
}

// --------------------------------------------------------------------------
// parte assincrona
// --------------------------------------------------------------------------

#define FONTEIA_CORPO_CAP (24 * 1024)
#define FONTEIA_TIMEOUT_S 9   // o teto do LLM no worker e 4,5 s + folga de rede

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static char  conjuntoVisto[24];   // ultimo conjunto disparado (qualquer desfecho)
static int   estadoAtual;         // 0 ocioso, 1 em voo, 2 pronta, 3 falha/invalida
static int   rankAtual[FONTEIA_MAX];
static int   nCandsAtual;
static unsigned geracaoAtual;
static char *(*postarFn)(const char *, int, const char *const *, const char *, int *);

typedef struct {
  FonteiaPedido p;
  FonteiaCand   c[FONTEIA_MAX];
  int           n;
  unsigned      geracao;
  char          titulo[160];
  char          idiomasPref[64];
  char          codecsHw[96];
} FonteiaJob;

static char *postar(const char *url, int segs, const char *const *cab, const char *corpo, int *status) {
  if (postarFn) return postarFn(url, segs, cab, corpo, status);
  if (rede_postar_st) return rede_postar_st(url, segs, cab, corpo, status);
  if (status) *status = 0;
  return NULL;
}

static void *fioConsulta(void *ud) {
  FonteiaJob *j = ud;
  char base[384], url[512], aut[512], via[64], perfil[64];
  const char *cab[4];
  char *corpo, *resp = NULL;
  int status = 0, rank[FONTEIA_MAX], ok = 0, i;
  size_t nbase;
  for (i = 0; i < FONTEIA_MAX; i++) rank[i] = -1;
  corpo = malloc(FONTEIA_CORPO_CAP);
  if (!corpo) goto fim;
  if (!fonteia_pedido_json(corpo, FONTEIA_CORPO_CAP, &j->p, j->c, j->n)) goto fim;
  nbase = nv_rec_url_copiar(base, sizeof base);
  if (!nbase) goto fim;
  snprintf(url, sizeof url, "%s/v1/ia/fontes", base);
  if (!recomenda_cabecalhos(cab, aut, sizeof aut, via, sizeof via, perfil, sizeof perfil)) goto fim;
  resp = postar(url, FONTEIA_TIMEOUT_S, cab, corpo, &status);
  if (!resp) goto fim;
  ok = fonteia_resposta_validar(resp, j->p.conjunto, j->n, rank, FONTEIA_MAX) > 0;
fim:
  pthread_mutex_lock(&trava);
  if (j->geracao == geracaoAtual && !strcmp(j->p.conjunto, conjuntoVisto) && estadoAtual == 1) {
    if (ok) {
      memcpy(rankAtual, rank, sizeof rankAtual);
      nCandsAtual = j->n;
      estadoAtual = 2;
    } else {
      estadoAtual = 3;
    }
  }
  pthread_mutex_unlock(&trava);
  free(resp);
  free(corpo);
  free(j);
  return NULL;
}

void fonteia_consultar(const FonteiaPedido *p, const FonteiaCand *c, int n) {
  FonteiaJob *j;
  pthread_t th;
  if (!p || !c || n < 1 || n > FONTEIA_MAX) return;
  if (p->vazaoMbps <= 0.0) return;                    // sem medida, sem consulta
  if (!p->consentiu || !farolconsent_llm_ativo()) return;   // consentimento e o portao
  if (rede_saude_offline()) return;
  pthread_mutex_lock(&trava);
  if (!strcmp(conjuntoVisto, p->conjunto)) {
    pthread_mutex_unlock(&trava);
    return;   // uma chamada por conjunto: em voo, pronta ou falha, nao repete
  }
  snprintf(conjuntoVisto, sizeof conjuntoVisto, "%s", p->conjunto);
  estadoAtual = 1;
  geracaoAtual++;
  { unsigned g = geracaoAtual;
    pthread_mutex_unlock(&trava);
    j = calloc(1, sizeof *j);
    if (!j) {
      pthread_mutex_lock(&trava);
      estadoAtual = 3;
      pthread_mutex_unlock(&trava);
      return;
    }
    j->geracao = g;
  }
  j->p = *p;
  snprintf(j->titulo, sizeof j->titulo, "%s", p->titulo ? p->titulo : "");
  j->p.titulo = j->titulo;
  snprintf(j->idiomasPref, sizeof j->idiomasPref, "%s", p->idiomasPreferidos ? p->idiomasPreferidos : "");
  j->p.idiomasPreferidos = j->idiomasPref[0] ? j->idiomasPref : NULL;
  snprintf(j->codecsHw, sizeof j->codecsHw, "%s", p->codecsHw ? p->codecsHw : "");
  j->p.codecsHw = j->codecsHw[0] ? j->codecsHw : NULL;
  memcpy(j->c, c, sizeof *c * (size_t)n);
  j->n = n;
  if (pthread_create(&th, NULL, fioConsulta, j)) {
    free(j);
    pthread_mutex_lock(&trava);
    estadoAtual = 3;
    pthread_mutex_unlock(&trava);
    return;
  }
  pthread_detach(th);
}

int fonteia_ordem_pronta(const char *conjunto, int nCands, int *rank, int nRank) {
  int ok = 0;
  if (!conjunto || !rank) return 0;
  pthread_mutex_lock(&trava);
  if (estadoAtual == 2 && !strcmp(conjunto, conjuntoVisto) &&
      nCands == nCandsAtual && nRank >= nCands) {
    memcpy(rank, rankAtual, sizeof *rank * FONTEIA_MAX);
    ok = 1;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int fonteia_estado(const char *conjunto) {
  int e;
  pthread_mutex_lock(&trava);
  e = conjunto && !strcmp(conjunto, conjuntoVisto) ? estadoAtual : 0;
  pthread_mutex_unlock(&trava);
  return e;
}

void fonteia_teste_postar(char *(*fn)(const char *, int, const char *const *, const char *, int *)) {
  postarFn = fn;
}

void fonteia_teste_zera(void) {
  pthread_mutex_lock(&trava);
  conjuntoVisto[0] = 0;
  estadoAtual = 0;
  nCandsAtual = 0;
  memset(rankAtual, 0, sizeof rankAtual);
  geracaoAtual++;
  pthread_mutex_unlock(&trava);
}
