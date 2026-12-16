// IALEGENDA — cliente assincrono das operacoes de legenda do worker.
// Ver ialegenda.h para o contrato. Plano "IA via worker": zero inferencia
// na TV, play nunca espera, escolha manual prevalece, texto so sai com
// consentimento.
//
// TRANSPORTE: por padrao POST real via rede_postar_st, autenticado como o
// farol. Na bancada o teste injeta um poster simulado — nenhum teste toca
// rede de verdade, muito menos producao.
//
// VALIDACAO ESPELHADA no worker: id desconhecido, faltante ou duplicado na
// resposta derruba a resposta INTEIRA. A ordem nao precisa cobrir todas as
// candidatas (o worker pode recusar empate), mas todo id devolvido tem de
// ser do lote enviado.

#include "ialegenda.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aiojson.h"

#ifndef NV_TESTE_IALEGENDA
#include "rede.h"
#endif

#define IALEG_MAX_CANDIDATAS 32
#define IALEG_MAX_FALAS     48
#define IALEG_TIMEOUT_SEG   20
#define IALEG_RESP_MAX      (256 * 1024)

/* ------------------------------ estado ---------------------------------- */

static int cfgAtivo = 1;
static int cfgConsentimento = 0;
static int cfgSemAuth = 0;
static char urlOverride[384];

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

// Desempate.
static unsigned desGeracao;
static int      desEstado = IALEG_DESOCUPADO;
static char     desIds[IALEG_MAX_CANDIDATAS][24];
static int      desN;
static unsigned desGenResposta;

// Traducao.
static unsigned traGeracao;
static int      traEstado = IALEG_DESOCUPADO;
static char     traIds[IALEG_MAX_FALAS][24];
static char    *traTextos[IALEG_MAX_FALAS];   // malloc cada, NULL = sem traducao
static int      traN;
static unsigned traGenResposta;

/* ------------------------------ helpers --------------------------------- */

void ialegenda_definir_ativo(int ativo) { cfgAtivo = ativo != 0; }
int  ialegenda_ativo(void) { return cfgAtivo; }
void ialegenda_definir_consentimento(int c) { cfgConsentimento = c != 0; }
int  ialegenda_consentimento(void) { return cfgConsentimento; }
void ialegenda_definir_sem_auth(int s) { cfgSemAuth = s != 0; }

void ialegenda_definir_url(const char *base) {
  if (!base) { urlOverride[0] = 0; return; }
  snprintf(urlOverride, sizeof urlOverride, "%s", base);
  size_t n = strlen(urlOverride);
  while (n > 0 && urlOverride[n - 1] == '/') urlOverride[--n] = 0;
}

// Escape JSON minimo para strings de metadados/falas.
static size_t jsEscape(char *dst, size_t cap, const char *s) {
  size_t n = 0;
  for (; *s && n + 7 < cap; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\') { dst[n++] = '\\'; dst[n++] = (char)c; }
    else if (c == '\n') { dst[n++] = '\\'; dst[n++] = 'n'; }
    else if (c == '\r') { dst[n++] = '\\'; dst[n++] = 'r'; }
    else if (c == '\t') { dst[n++] = '\\'; dst[n++] = 't'; }
    else if (c < 32) { n += (size_t)snprintf(dst + n, cap - n, "\\u%04x", c); }
    else dst[n++] = (char)c;
  }
  dst[n] = 0;
  return n;
}

/* ---------------------------- transporte -------------------------------- */

static char *posterReal(const char *url, int segundos, const char *const *cab,
                        const char *corpo, int *http) {
#ifdef NV_TESTE_IALEGENDA
  (void)url; (void)segundos; (void)cab; (void)corpo; (void)http;
  return NULL;
#else
  return rede_postar_st(url, segundos, cab, corpo, http);
#endif
}

static IaLegPoster posterAtual = posterReal;
void ialegenda_definir_poster(IaLegPoster p) { posterAtual = p ? p : posterReal; }

// Auth do worker: o mesmo vinculo de dispositivo do farol. Fraco para o
// teste nao precisar do aparelho inteiro.
__attribute__((weak)) int recomenda_cabecalhos(const char **cab, char *aut, size_t na,
                                               char *via, size_t nv, char *perfil, size_t np) {
  (void)cab; (void)aut; (void)na; (void)via; (void)nv; (void)perfil; (void)np;
  return 0;
}

// obterBaseUrl do farol: fraco pelo mesmo motivo.
__attribute__((weak)) int obterBaseUrl(char *dst, size_t cap) {
  (void)dst; (void)cap;
  return 0;
}

static int montarAuth(const char **cab, char *aut, size_t na, char *via, size_t nv,
                      char *perfil, size_t np) {
  if (cfgSemAuth) return 1;   // bancada: o worker simulado nao pede vinculo
  return recomenda_cabecalhos(cab, aut, na, via, nv, perfil, np);
}

/* ----------------------------- desempate -------------------------------- */

typedef struct {
  unsigned gen;
  char url[448];
  char *corpo;
  int n;
  char ids[IALEG_MAX_CANDIDATAS][24];
} DesJob;

static void *desempateFio(void *u) {
  DesJob *j = (DesJob *)u;
  const char *cab[6] = {0};
  char aut[512], via[64], perfil[128];
  int nc = 0, http = 0, ok = 0;
  char *resp = NULL;

  cab[nc++] = "Content-Type: application/json";
  if (!montarAuth(cab + 1, aut, sizeof aut, via, sizeof via, perfil, sizeof perfil)) {
    // Sem vinculo nao tem chamada: falha silenciosa, a regra local decide.
  } else {
    int total = nc + 4;
    int k = 1;
    // recomenda_cabecalhos preenche a partir de cab[1]; quantos vieram?
    for (; k < 4 && cab[k]; k++) nc++;
    (void)total;
    cab[nc] = NULL;
    resp = posterAtual(j->url, IALEG_TIMEOUT_SEG, cab, j->corpo, &http);
  }

  if (resp && http >= 200 && http < 300) {
    AioJsonArena arena;
    AioJsonDoc doc;
    if (aiojson_arena_init(&arena, IALEG_RESP_MAX) &&
        aiojson_parse(&arena, resp, strlen(resp), &doc) == AIOJSON_OK) {
      const AioJsonNode *raiz = doc.root;
      const AioJsonNode *ordem = raiz ? aiojson_obj_get(raiz, "ordem") : NULL;
      if (ordem && ordem->type == AIOJSON_ARRAY && ordem->u.arr.count <= IALEG_MAX_CANDIDATAS) {
        char ids[IALEG_MAX_CANDIDATAS][24];
        int n = 0, valido = 1;
        for (AioJsonElem *e = ordem->u.arr.first; e && valido; e = e->next) {
          if (!e->val || e->val->type != AIOJSON_STRING || e->val->u.str.len >= 24 || !e->val->u.str.len) { valido = 0; break; }
          // todo id devolvido tem de ser do lote enviado, sem repetir
          int pertence = 0, repete = 0;
          for (int q = 0; q < j->n; q++)
            if ((size_t)strlen(j->ids[q]) == e->val->u.str.len &&
                !memcmp(j->ids[q], e->val->u.str.text, e->val->u.str.len)) pertence = 1;
          for (int q = 0; q < n; q++)
            if ((size_t)strlen(ids[q]) == e->val->u.str.len &&
                !memcmp(ids[q], e->val->u.str.text, e->val->u.str.len)) repete = 1;
          if (!pertence || repete) { valido = 0; break; }
          memcpy(ids[n], e->val->u.str.text, e->val->u.str.len);
          ids[n][e->val->u.str.len] = 0;
          n++;
        }
        if (valido && n > 0) {
          pthread_mutex_lock(&trava);
          if (j->gen == desGeracao) {
            memcpy(desIds, ids, sizeof ids);
            desN = n;
            desGenResposta = j->gen;
            desEstado = IALEG_PRONTO;
            ok = 1;
          }
          pthread_mutex_unlock(&trava);
        }
      }
    }
    aiojson_arena_free(&arena);
  }
  if (!ok) {
    pthread_mutex_lock(&trava);
    if (j->gen == desGeracao) desEstado = IALEG_FALHOU;
    pthread_mutex_unlock(&trava);
  }
  free(resp);
  free(j->corpo);
  free(j);
  return NULL;
}

int ialegenda_desempate_pedir(const char *conjunto, const char *idiomaPref,
                              const IaLegCandidata *cand, int n) {
  if (!cfgAtivo || !conjunto || !conjunto[0] || !cand || n < 1 || n > IALEG_MAX_CANDIDATAS) return 0;
  char base[384];
  if (urlOverride[0]) snprintf(base, sizeof base, "%s", urlOverride);
  else if (!obterBaseUrl(base, sizeof base)) return 0;

  DesJob *j = (DesJob *)calloc(1, sizeof *j);
  if (!j) return 0;
  // Corpo: metadados de candidatas, nunca conteudo nem url.
  size_t cap = 1024 + (size_t)n * 320;
  j->corpo = (char *)malloc(cap);
  if (!j->corpo) { free(j); return 0; }
  size_t o = 0;
  o += (size_t)snprintf(j->corpo + o, cap - o, "{\"conjunto\":\"");
  o += jsEscape(j->corpo + o, cap - o, conjunto);
  o += (size_t)snprintf(j->corpo + o, cap - o, "\",\"tipo\":\"outro\",\"idioma_alvo\":\"");
  o += jsEscape(j->corpo + o, cap - o, idiomaPref && idiomaPref[0] ? idiomaPref : "pt-BR");
  o += (size_t)snprintf(j->corpo + o, cap - o, "\",\"consentiu\":true,\"candidatas\":[");
  for (int i = 0; i < n; i++) {
    if (i) j->corpo[o++] = ',';
    o += (size_t)snprintf(j->corpo + o, cap - o, "{\"id\":\"");
    o += jsEscape(j->corpo + o, cap - o, cand[i].id);
    o += (size_t)snprintf(j->corpo + o, cap - o, "\",\"idioma\":\"");
    o += jsEscape(j->corpo + o, cap - o, cand[i].idioma);
    o += (size_t)snprintf(j->corpo + o, cap - o, "\",\"sdh\":%s,\"forcada\":false",
                          cand[i].sdh ? "true" : "false");
    if (cand[i].rotulo[0]) {
      o += (size_t)snprintf(j->corpo + o, cap - o, ",\"versao\":\"");
      o += jsEscape(j->corpo + o, cap - o, cand[i].rotulo);
      o += (size_t)snprintf(j->corpo + o, cap - o, "\"");
    }
    o += (size_t)snprintf(j->corpo + o, cap - o, "}");
    if (o + 400 > cap) break;
  }
  o += (size_t)snprintf(j->corpo + o, cap - o, "]}");
  j->corpo[o] = 0;

  snprintf(j->url, sizeof j->url, "%s/v1/ia/legenda", base);
  for (int i = 0; i < n; i++) snprintf(j->ids[i], 24, "%s", cand[i].id);
  j->n = n;

  pthread_mutex_lock(&trava);
  desGeracao++;
  j->gen = desGeracao;
  desEstado = IALEG_PENDENTE;
  desN = 0;
  pthread_mutex_unlock(&trava);

  pthread_t t;
  pthread_attr_t attr;
  if (pthread_attr_init(&attr) ||
      pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED) ||
      pthread_create(&t, &attr, desempateFio, j)) {
    pthread_mutex_lock(&trava);
    if (j->gen == desGeracao) desEstado = IALEG_FALHOU;
    pthread_mutex_unlock(&trava);
    free(j->corpo);
    free(j);
    return 0;
  }
  pthread_attr_destroy(&attr);
  return 1;
}

int ialegenda_desempate_estado(unsigned *geracao) {
  pthread_mutex_lock(&trava);
  int e = desEstado;
  if (geracao) *geracao = desGenResposta;
  pthread_mutex_unlock(&trava);
  return e;
}

int ialegenda_desempate_resultado(unsigned geracao, char ids[][24], int max) {
  pthread_mutex_lock(&trava);
  int n = 0;
  if (desEstado == IALEG_PRONTO && geracao == desGenResposta) {
    n = desN < max ? desN : max;
    for (int i = 0; i < n; i++) snprintf(ids[i], 24, "%s", desIds[i]);
  }
  pthread_mutex_unlock(&trava);
  return n;
}

void ialegenda_desempate_cancelar(void) {
  pthread_mutex_lock(&trava);
  desGeracao++;
  desEstado = IALEG_DESOCUPADO;
  desN = 0;
  pthread_mutex_unlock(&trava);
}

/* ----------------------------- traducao --------------------------------- */

typedef struct {
  unsigned gen;
  char url[448];
  char *corpo;
  int n;
  char ids[IALEG_MAX_FALAS][24];
} TraJob;

static void *traducaoFio(void *u) {
  TraJob *j = (TraJob *)u;
  const char *cab[6] = {0};
  char aut[512], via[64], perfil[128];
  int nc = 0, http = 0, ok = 0;
  char *resp = NULL;

  cab[nc++] = "Content-Type: application/json";
  if (montarAuth(cab + 1, aut, sizeof aut, via, sizeof via, perfil, sizeof perfil)) {
    int k = 1;
    for (; k < 4 && cab[k]; k++) nc++;
    cab[nc] = NULL;
    resp = posterAtual(j->url, IALEG_TIMEOUT_SEG, cab, j->corpo, &http);
  }

  if (resp && http >= 200 && http < 300) {
    AioJsonArena arena;
    AioJsonDoc doc;
    if (aiojson_arena_init(&arena, IALEG_RESP_MAX) &&
        aiojson_parse(&arena, resp, strlen(resp), &doc) == AIOJSON_OK) {
      const AioJsonNode *raiz = doc.root;
      const AioJsonNode *falas = raiz ? aiojson_obj_get(raiz, "falas") : NULL;
      if (falas && falas->type == AIOJSON_OBJECT) {
        // Estrito: toda chave tem de ser id do lote, sem duplicata — e cada
        // id do lote tem de ter traducao. Resposta incompleta nao se aplica.
        int valido = 1;
        int cobertos[IALEG_MAX_FALAS] = {0};
        int nFalas = 0;
        for (AioJsonMember *m = falas->u.obj.first; m && valido; m = m->next) {
          int idx = -1;
          for (int q = 0; q < j->n; q++)
            if ((size_t)strlen(j->ids[q]) == m->keyLen &&
                !memcmp(j->ids[q], m->key, m->keyLen)) { idx = q; break; }
          if (idx < 0 || cobertos[idx] || !m->val || m->val->type != AIOJSON_STRING) { valido = 0; break; }
          cobertos[idx] = 1;
          nFalas++;
        }
        if (valido && nFalas == j->n) {
          pthread_mutex_lock(&trava);
          if (j->gen == traGeracao) {
            for (AioJsonMember *m = falas->u.obj.first; m; m = m->next) {
              int idx = -1;
              for (int q = 0; q < j->n; q++)
                if ((size_t)strlen(j->ids[q]) == m->keyLen &&
                    !memcmp(j->ids[q], m->key, m->keyLen)) { idx = q; break; }
              if (idx < 0) continue;
              free(traTextos[idx]);
              traTextos[idx] = (char *)malloc(m->val->u.str.len + 1);
              if (traTextos[idx]) {
                memcpy(traTextos[idx], m->val->u.str.text, m->val->u.str.len);
                traTextos[idx][m->val->u.str.len] = 0;
              }
            }
            traGenResposta = j->gen;
            traEstado = IALEG_PRONTO;
            ok = 1;
          }
          pthread_mutex_unlock(&trava);
        }
      }
    }
    aiojson_arena_free(&arena);
  }
  if (!ok) {
    pthread_mutex_lock(&trava);
    if (j->gen == traGeracao) traEstado = IALEG_FALHOU;
    pthread_mutex_unlock(&trava);
  }
  free(resp);
  free(j->corpo);
  free(j);
  return NULL;
}

int ialegenda_traducao_pedir(const char *conjunto, const IaLegFala *falas, int n) {
  // Sem consentimento NADA sai: nem pedido se monta.
  if (!cfgAtivo || !cfgConsentimento) return 0;
  if (!conjunto || !conjunto[0] || !falas || n < 1 || n > IALEG_MAX_FALAS) return 0;
  char base[384];
  if (urlOverride[0]) snprintf(base, sizeof base, "%s", urlOverride);
  else if (!obterBaseUrl(base, sizeof base)) return 0;

  TraJob *j = (TraJob *)calloc(1, sizeof *j);
  if (!j) return 0;
  size_t cap = 1024;
  for (int i = 0; i < n; i++) cap += strlen(falas[i].texto) * 2 + 96;
  j->corpo = (char *)malloc(cap);
  if (!j->corpo) { free(j); return 0; }
  size_t o = 0;
  o += (size_t)snprintf(j->corpo + o, cap - o, "{\"conjunto\":\"");
  o += jsEscape(j->corpo + o, cap - o, conjunto);
  // Piloto travado no worker: en -> pt-BR. Tempos NUNCA sao enviados.
  o += (size_t)snprintf(j->corpo + o, cap - o,
      "\",\"idioma_origem\":\"en\",\"idioma_alvo\":\"pt-BR\",\"consentiu\":true,\"blocos\":[");
  for (int i = 0; i < n; i++) {
    if (i) j->corpo[o++] = ',';
    o += (size_t)snprintf(j->corpo + o, cap - o, "{\"id\":\"");
    o += jsEscape(j->corpo + o, cap - o, falas[i].id);
    o += (size_t)snprintf(j->corpo + o, cap - o, "\",\"texto\":\"");
    o += jsEscape(j->corpo + o, cap - o, falas[i].texto);
    o += (size_t)snprintf(j->corpo + o, cap - o, "\"}");
  }
  o += (size_t)snprintf(j->corpo + o, cap - o, "]}");
  j->corpo[o] = 0;

  snprintf(j->url, sizeof j->url, "%s/v1/ia/traduzir", base);
  for (int i = 0; i < n; i++) snprintf(j->ids[i], 24, "%s", falas[i].id);
  j->n = n;

  pthread_mutex_lock(&trava);
  traGeracao++;
  j->gen = traGeracao;
  traEstado = IALEG_PENDENTE;
  for (int i = 0; i < IALEG_MAX_FALAS; i++) { free(traTextos[i]); traTextos[i] = NULL; }
  traN = n;
  memcpy(traIds, j->ids, sizeof j->ids);
  pthread_mutex_unlock(&trava);

  pthread_t t;
  pthread_attr_t attr;
  if (pthread_attr_init(&attr) ||
      pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED) ||
      pthread_create(&t, &attr, traducaoFio, j)) {
    pthread_mutex_lock(&trava);
    if (j->gen == traGeracao) traEstado = IALEG_FALHOU;
    pthread_mutex_unlock(&trava);
    free(j->corpo);
    free(j);
    return 0;
  }
  pthread_attr_destroy(&attr);
  return 1;
}

int ialegenda_traducao_estado(unsigned *geracao) {
  pthread_mutex_lock(&trava);
  int e = traEstado;
  if (geracao) *geracao = traGenResposta;
  pthread_mutex_unlock(&trava);
  return e;
}

int ialegenda_traducao_texto(unsigned geracao, const char *id, char *dst, size_t tam) {
  if (!id || !dst || !tam) return 0;
  int achou = 0;
  pthread_mutex_lock(&trava);
  if (traEstado == IALEG_PRONTO && geracao == traGenResposta) {
    for (int i = 0; i < traN; i++) {
      if (!strcmp(traIds[i], id) && traTextos[i]) {
        snprintf(dst, tam, "%s", traTextos[i]);
        achou = 1;
        break;
      }
    }
  }
  pthread_mutex_unlock(&trava);
  return achou;
}

void ialegenda_traducao_cancelar(void) {
  pthread_mutex_lock(&trava);
  traGeracao++;
  traEstado = IALEG_DESOCUPADO;
  for (int i = 0; i < IALEG_MAX_FALAS; i++) { free(traTextos[i]); traTextos[i] = NULL; }
  traN = 0;
  pthread_mutex_unlock(&trava);
}
