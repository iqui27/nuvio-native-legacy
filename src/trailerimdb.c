#include "trailerimdb.h"
#include "rede.h"
#include "js.h"
#include "dados.h"
#include "ajustes.h"
#include "perfiltv.h"
#include "tex_cache.h"
#include "memlog.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>

#include "nvbackend.h"
#ifndef NV_REC_URL
#define NV_REC_URL ""
#endif

#ifndef NV_TRAILERIMDB_ERRO_S
#define NV_TRAILERIMDB_ERRO_S 600
#endif
#define TR_MAX 32
// Ate quatro definicoes por titulo (o IMDb serve 1080p, 720p, 480p e SD);
// quem le escolhe pelo teto dos Ajustes.
#define DEF_MAX 4
typedef struct {
  char imdb[16];
  int  n;
  int  alt[DEF_MAX];
  char url[DEF_MAX][1024];
  char nome[64];
  long expira;        // epoch; 0 = sem resposta 2xx utilizavel
  long erroAte;       // so memoria: recusa/transporte nao vira ausencia nem repete a cada navegacao
  int  emVoo, respondeu;
} Entrada;
static Entrada tab[TR_MAX];
static int nTab, prox;
static SDL_mutex *mtx;

static void trancar(void)   { if (!mtx) mtx = SDL_CreateMutex(); SDL_LockMutex(mtx); }
static void destrancar(void){ SDL_UnlockMutex(mtx); }

static Entrada *achar(const char *imdb) {
  int i;
  for (i = 0; i < nTab; i++) if (!strcmp(tab[i].imdb, imdb)) return &tab[i];
  return NULL;
}
static Entrada *reservar(const char *imdb) {
  Entrada *e = achar(imdb);
  if (e) return e;
  if (nTab < TR_MAX) e = &tab[nTab++];
  else { e = &tab[prox]; prox = (prox + 1) % TR_MAX; }
  memset(e, 0, sizeof *e);
  snprintf(e->imdb, sizeof e->imdb, "%s", imdb);
  return e;
}

// "Expires=1790035589" dentro da URL assinada.
static long expiraDe(const char *url) {
  const char *p = strstr(url, "Expires=");
  return p ? atol(p + 8) : 0;
}

static void caminhoDisco(const char *imdb, char *dst, unsigned tam) {
  char pasta[512];
  dst[0] = 0;
  if (!dados_caminho(pasta, sizeof pasta, "trailer")) return;
  mkdir(pasta, 0755);
  snprintf(dst, tam, "%s/%s", pasta, imdb);
}

// Formato: linha 1 "expira nome", depois uma linha "altura url" por definicao.
static int lerDisco(Entrada *e) {
  char c[600], linha[1200];
  FILE *f;
  caminhoDisco(e->imdb, c, sizeof c);
  if (!c[0] || !(f = fopen(c, "r"))) return 0;
  if (!fgets(linha, sizeof linha, f)) { fclose(f); return 0; }
  linha[strcspn(linha, "\r\n")] = 0;
  e->expira = atol(linha);
  { const char *sp = strchr(linha, ' ');
    snprintf(e->nome, sizeof e->nome, "%s", sp ? sp + 1 : ""); }
  e->n = 0;
  while (e->n < DEF_MAX && fgets(linha, sizeof linha, f)) {
    const char *sp;
    linha[strcspn(linha, "\r\n")] = 0;
    sp = strchr(linha, ' ');
    if (!sp || atoi(linha) <= 0) continue;
    e->alt[e->n] = atoi(linha);
    snprintf(e->url[e->n], sizeof e->url[e->n], "%s", sp + 1);
    e->n++;
  }
  fclose(f);
  return 1;
}
static void gravarDisco(const Entrada *e) {
  char c[600], tmp[620];
  FILE *f;
  int i, ok = 0;
  caminhoDisco(e->imdb, c, sizeof c);
  if (!c[0]) return;
  snprintf(tmp, sizeof tmp, "%s.tmp", c);
  f = fopen(tmp, "w");
  if (f) {
    fprintf(f, "%ld %s\n", e->expira, e->nome);
    for (i = 0; i < e->n; i++) fprintf(f, "%d %s\n", e->alt[i], e->url[i]);
    ok = !ferror(f);
    if (fclose(f)) ok = 0;
    if (ok && rename(tmp, c)) ok = 0;
    if (!ok) remove(tmp);
  }
  if (ok) dados_marcar_sujo(1);   // IDBFS (Samsung): cache re-obtivel, descarga leve
}

static int valido(const Entrada *e) {
  // Uma hora de folga: a URL nao pode vencer no meio do trailer.
  return e->respondeu && e->expira > (long)time(NULL) + 3600;
}
#ifdef NV_SHOT_HOOKS
// Capturas: a resposta do IMDb para `imdb` (um MP4 de `alt` linhas), sem rede.
void trailerimdb_shot_definir(const char *imdb, const char *nome, const char *url, int alt) {
  Entrada *e;
  trancar();
  e = reservar(imdb);
  e->n = 1; e->alt[0] = alt;
  snprintf(e->url[0], sizeof e->url[0], "%s", url ? url : "");
  snprintf(e->nome, sizeof e->nome, "%s", nome ? nome : "");
  e->respondeu = 1; e->emVoo = 0; e->expira = (long)time(NULL) + 7200;
  destrancar();
}
#endif

static const char *pulaEspaco(const char *p) {
  while (*p && (unsigned char)*p <= ' ') p++;
  return p;
}

// Objeto JSON fechado. js_fim tambem devolve o NUL de um documento truncado;
// exigir '}' no final separa resposta completa de texto cortado.
static int objetoJson(const char *p, const char **fim) {
  const char *f;
  if (!p) return 0;
  p = pulaEspaco(p);
  if (*p != '{') return 0;
  f = js_fim(p);
  if (!f || f <= p || f[-1] != '}') return 0;
  if (fim) *fim = f;
  return 1;
}

static int documentoJson(const char *p, const char **fim) {
  const char *f;
  if (!objetoJson(p, &f)) return 0;
  if (*pulaEspaco(f)) return 0;   // lixo depois da raiz: documento invalido
  if (fim) *fim = f;
  return 1;
}

// GraphQL pode responder HTTP 200 com `errors`. Um array vazio/null nao e
// erro; qualquer outro conteudo torna a resposta inconclusiva.
static int temErroLogico(const char *doc, const char *fimDoc) {
  const char *erros = js_valor_raiz_em(doc, fimDoc, "errors");
  const char *f, *q;
  if (!erros) return 0;
  erros = pulaEspaco(erros);
  if (!strncmp(erros, "null", 4) && (erros[4] <= ' ' || erros[4] == ',' || erros[4] == '}')) return 0;
  if (*erros != '[') return 1;
  f = js_fim(erros);
  if (!f || f <= erros || f[-1] != ']') return 1;
  q = pulaEspaco(erros + 1);
  return q < f - 1 && *q != ']';
}

typedef int (*ValidaObjeto)(const char *, const char *);

// Percorre um array fechado exigindo objeto JSON valido em todos os elementos.
// Diferente de js_array_presente, rejeita elemento truncado, virgula errada ou
// lixo antes do ']': esses corpos nao podem provar ausencia.
static int arrayCadaObjeto(const char *arr, const char *fimArr, ValidaObjeto valida) {
  const char *q;
  if (!arr || !fimArr) return 0;
  arr = pulaEspaco(arr);
  if (*arr != '[' || fimArr <= arr || fimArr[-1] != ']') return 0;
  q = pulaEspaco(arr + 1);
  if (*q == ']') return q + 1 == fimArr;
  for (;;) {
    const char *fimObj;
    if (!objetoJson(q, &fimObj) || fimObj > fimArr) return 0;
    if (!valida(q, fimObj)) return 0;
    q = pulaEspaco(fimObj);
    if (*q == ',') { q = pulaEspaco(q + 1); continue; }
    if (*q == ']') return q + 1 == fimArr;
    return 0;
  }
}

static int playbackCompleto(const char *obj, const char *fim) {
  char url[1024], mime[16], def[16];
  return js_texto(obj, fim, "url", url, sizeof url) &&
         js_texto(obj, fim, "videoMimeType", mime, sizeof mime) &&
         js_texto(obj, fim, "videoDefinition", def, sizeof def);
}

static int arrayFechado(const char *arr, const char **fimArr) {
  const char *f;
  if (!arr) return 0;
  arr = pulaEspaco(arr);
  if (*arr != '[') return 0;
  f = js_fim(arr);
  if (!f || f <= arr || f[-1] != ']') return 0;
  if (fimArr) *fimArr = f;
  return 1;
}

static int edgeCompleto(const char *obj, const char *fim) {
  const char *node, *fimNode, *urls, *fimUrls;
  node = js_valor_raiz_em(obj, fim, "node");
  if (!objetoJson(node, &fimNode) || fimNode > fim) return 0;
  urls = js_valor_raiz_em(node, fimNode, "playbackURLs");
  if (!arrayFechado(urls, &fimUrls) || fimUrls > fimNode) return 0;
  return arrayCadaObjeto(urls, fimUrls, playbackCompleto);
}

static int edgesCompleto(const char *videos, const char *fimVideos) {
  const char *edges, *fimEdges;
  edges = js_valor_raiz_em(videos, fimVideos, "edges");
  if (!arrayFechado(edges, &fimEdges) || fimEdges > fimVideos) return 0;
  return arrayCadaObjeto(edges, fimEdges, edgeCompleto);
}

// Ausencia so pode ser persistida quando a resposta e COMPLETA para o titulo:
// raiz fechada, sem erro GraphQL, data.title.primaryVideos.edges presente e
// cada edge com node.playbackURLs fechado e campos de midia legiveis. Um 200
// truncado, ilegivel ou com erro logico nao prova que o titulo nao tem trailer.
static int respostaCompleta(const char *json) {
  const char *fimDoc, *fimData, *fimTitulo, *fimVideos;
  const char *data, *titulo, *videos;
  if (!documentoJson(json, &fimDoc) || temErroLogico(json, fimDoc)) return 0;
  data = js_valor_raiz_em(json, fimDoc, "data");
  if (!objetoJson(data, &fimData) || fimData > fimDoc) return 0;
  titulo = js_valor_raiz_em(data, fimData, "title");
  if (!objetoJson(titulo, &fimTitulo) || fimTitulo > fimData) return 0;
  videos = js_valor_raiz_em(titulo, fimTitulo, "primaryVideos");
  if (!objetoJson(videos, &fimVideos) || fimVideos > fimTitulo) return 0;
  return edgesCompleto(videos, fimVideos);
}

// Recolhe todos os MP4 de playbackURLs (uma URL por definicao) em `e`, em
// ordem decrescente de altura. Devolve a maior altura, 0 sem MP4.
static int escolher(const char *json, Entrada *e) {
  const char *no = strstr(json, "\"node\"");
  const char *fim = json + strlen(json);
  const char *p;
  e->n = 0;
  if (!no) return 0;
  { const char *n2 = strstr(no, "\"name\"");
    if (n2 && n2 < fim) js_texto(n2, fim, "value", e->nome, sizeof e->nome); }
  p = js_array(no, fim, "playbackURLs");
  for (; p; p = js_prox(js_fim(p))) {
    const char *pe = js_fim(p);
    char mime[16], def[16], u[1024];
    int alt, i, j;
    js_texto(p, pe, "videoMimeType", mime, sizeof mime);
    js_texto(p, pe, "videoDefinition", def, sizeof def);
    if (strcmp(mime, "MP4")) continue;
    // "DEF_1080p", "DEF_720p", "DEF_480p"; "DEF_SD" conta como 360.
    alt = !strcmp(def, "DEF_SD") ? 360 : atoi(def + (strncmp(def, "DEF_", 4) ? 0 : 4));
    if (alt <= 0) continue;
    if (!js_texto(p, pe, "url", u, sizeof u)) continue;
    for (i = 0; i < e->n && e->alt[i] > alt; i++) ;
    if (i < e->n && e->alt[i] == alt) continue;
    if (e->n >= DEF_MAX) { if (i >= DEF_MAX) continue; e->n = DEF_MAX - 1; }
    for (j = e->n; j > i; j--) { e->alt[j] = e->alt[j - 1]; memcpy(e->url[j], e->url[j - 1], sizeof e->url[j]); }
    e->alt[i] = alt;
    snprintf(e->url[i], sizeof e->url[i], "%s", u);
    e->n++;
  }
  return e->n ? e->alt[0] : 0;
}

static void *buscar(void *arg) {
  char imdb[16];
  char consulta[512];
  char *corpo;
  int statusHttp = 0, respostaOk, respostaCompletaOk;
  Entrada lida;
  static const char *const cabs[] = {
    "Accept: application/json",
    "Content-Type: application/json",
    "Referer: https://www.imdb.com/",
    // A API passou a responder 403 no CloudFront sem este nome. "nuvio" e a
    // identificacao verdadeira do app, nao a do cliente web do IMDb.
    "x-imdb-client-name: nuvio",
    NULL };
  Entrada *e;
  snprintf(imdb, sizeof imdb, "%s", (const char *)arg);
  free(arg);
  // %7B = {  %22 = "  %28 = (  %29 = )  %3A = :  %7D = }
  snprintf(consulta, sizeof consulta,
    "https://api.graphql.imdb.com/?query=%%7Btitle%%28id%%3A%%22%s%%22%%29%%7BprimaryVideos%%28first%%3A1%%29%%7Bedges%%7Bnode%%7Bname%%7Bvalue%%7DplaybackURLs%%7Burl%%20videoMimeType%%20videoDefinition%%7D%%7D%%7D%%7D%%7D%%7D",
    imdb);
#ifdef __EMSCRIPTEN__
  // SAMSUNG (#136): o navegador nao deixa por o Referer e a API nao manda
  // CORS a um wgt — a mesma consulta vai pelo servico de recomendacoes, que
  // devolve a resposta crua. Sem ele na build nao ha por onde (e
  // trailerfonte_imdb_tizen ja tirou o IMDb da ordem).
  (void)cabs;
  if (NV_REC_URL[0]) snprintf(consulta, sizeof consulta, "%s/v1/trailer/imdb?id=%s", NV_REC_URL, imdb);
  else consulta[0] = 0;
  corpo = consulta[0] ? rede_baixar(consulta, 15) : NULL;
  if (corpo) statusHttp = 200;   // o servico de recomendacoes nao expoe status
#else
  corpo = rede_baixar_st(consulta, 15, cabs, &statusHttp);
#endif
  // Respeita a resposta da fonte: so um corpo 2xx prova trailer ou ausencia.
  // Recusa HTTP/erro de transporte fica fora do cache persistente e gera so
  // uma espera em memoria, para navegar pela Home/detalhe nao repetir pedido.
  respostaOk = corpo && statusHttp >= 200 && statusHttp < 300;
  respostaCompletaOk = respostaOk && respostaCompleta(corpo);
  memset(&lida, 0, sizeof lida);
  snprintf(lida.nome, sizeof lida.nome, "Trailer");
  { int alt = respostaCompletaOk ? escolher(corpo, &lida) : 0;
    if (!corpo || !statusHttp)
      printf("[trailer] imdb %s: sem resposta 0p (0 definicoes)\n", imdb);
    else if (!respostaOk)
      printf("[trailer] imdb %s: HTTP %d 0p (0 definicoes)\n", imdb, statusHttp);
    else if (!respostaCompletaOk)
      printf("[trailer] imdb %s: resposta invalida 0p (0 definicoes)\n", imdb);
    else
      printf("[trailer] imdb %s: %s%dp (%d definicoes)\n", imdb,
             alt ? "MP4 ate " : "sem trailer ", alt, lida.n);
    fflush(stdout); }
  trancar();
  e = reservar(imdb);
  e->emVoo = 0; e->respondeu = 1;
  e->n = lida.n;
  memcpy(e->alt, lida.alt, sizeof e->alt);
  memcpy(e->url, lida.url, sizeof e->url);
  snprintf(e->nome, sizeof e->nome, "%s", lida.nome);
  // Ausencia comprovada (2xx completo sem MP4): vale um dia. Sucesso: vale ate a assinatura
  // vencer. Erro/recusa: nao grava; uma espera curta em memoria evita martelar
  // a fonte quando a pessoa apenas continua navegando.
  if (respostaCompletaOk) {
    e->erroAte = 0;
    e->expira = e->n ? expiraDe(e->url[0]) : (long)time(NULL) + 86400;
    gravarDisco(e);
  } else {
    e->expira = 0;
    e->erroAte = (long)time(NULL) + NV_TRAILERIMDB_ERRO_S;
  }
  destrancar();
  free(corpo);
  return NULL;
}

void trailerimdb_pedir(const char *imdb) {
  Entrada *e;
  pthread_t f;
  char *arg;
  if (!imdb || strncmp(imdb, "tt", 2)) return;
  trancar();
  e = reservar(imdb);
  if (!e->respondeu && !e->emVoo && lerDisco(e)) e->respondeu = 1;
  if (e->emVoo || valido(e) || e->erroAte > (long)time(NULL)) { destrancar(); return; }
  e->emVoo = 1; e->respondeu = 0;
  destrancar();
  arg = strdup(imdb);
  if (!arg) { trancar(); e->emVoo = 0; destrancar(); return; }
  if (pthread_create(&f, NULL, buscar, arg) == 0) pthread_detach(f);
  else { free(arg); trancar(); e->emVoo = 0; destrancar(); }
}

const char *trailerimdb_url(const char *imdb, const char **nome) {
  Entrada *e;
  const char *r = NULL;
  if (!imdb || !imdb[0]) return NULL;
  trancar();
  e = achar(imdb);
  if (e && valido(e) && e->n) {
    // O teto dos Ajustes: a maior definicao que nao passa dele; sem nenhuma
    // abaixo do teto, a menor que ha. Automatico: ver ptv_trailer_indice.
    long mem = 0;
    int k;
    tex_orcamento_info(NULL, &mem, NULL, NULL);
    // Android fraco: o teto de 720p e duro, 1080p unico nao toca.
    k = (memlog_android_fraco() ? ptv_trailer_indice_duro : ptv_trailer_indice)(
        ptv_plataforma(), mem, ajustes_trailer_qualidade(), e->alt, e->n);
    if (k >= 0) {
      r = e->url[k];
      if (nome) *nome = e->nome;
    }
  }
  destrancar();
  return r;
}

int trailerimdb_respondeu(const char *imdb) {
  Entrada *e;
  int r;
  if (!imdb || !imdb[0]) return 1;
  trancar();
  e = achar(imdb);
  r = !e || !e->emVoo || e->respondeu;
  destrancar();
  return r;
}
