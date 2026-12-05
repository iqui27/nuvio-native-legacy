#include "importarfluxo.h"
#include "importar.h"
#include "celbotao.h"
#include "js.h"
#include "rede.h"
#include "salvos.h"
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TITULOS_MAX 300
#define ESPERA_S 300

// UMA TENTATIVA POR WORKER: cada importacao aloca o proprio buffer e o fio
// so escreve nele. Publicar (codigo, estado, resultado) e consumir passam pelo
// mutex e conferem a geracao: um fio obsoleto (cancelado, ou trocado de
// Stremio para AIO no meio) descarta o que trouxe e nunca toca no app.
typedef struct {
  int g, fonte;
  char corpo[NV_ADDON_URL_MAX];   // AIOManager: o link vindo do celular
  int nAddons, nTitulos;          // recebidos do servidor
  AddonRemoto addons[ADDONS_MAX];
  ImpTitulo titulos[TITULOS_MAX];
} Tentativa;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static ImpfEstado estado = IMPF_PARADO;
static int fonte, geracao;
static Tentativa *resultado;       // pronto para aplicar (dono: thread principal)
static char codigo[24], link[200], host[64];   // publicados (com a trava)
static char codigoUi[24], linkUi[200];         // copia da thread principal
static int entrouA, entrouT;       // o que de fato entrou (sem duplicatas nem falhas)
static char corpoAiom[NV_ADDON_URL_MAX];
static char base[160] = "https://api.strem.io/api/";
static const char *const JSON[] = { "Content-Type: application/json", "Accept: application/json", NULL };

static int vivo(int g) {
  pthread_mutex_lock(&trava);
  int v = g == geracao;
  pthread_mutex_unlock(&trava);
  return v;
}
// Muda o estado so se a tentativa ainda e a corrente.
static int publicar_estado(int g, ImpfEstado e) {
  pthread_mutex_lock(&trava);
  int v = g == geracao;
  if (v) estado = e;
  pthread_mutex_unlock(&trava);
  return v;
}
// Entrega o resultado ou, obsoleto, descarta. Depois disto o fio nao toca em t.
static void publicar_resultado(Tentativa *t) {
  pthread_mutex_lock(&trava);
  if (t->g == geracao && !resultado) { resultado = t; t = NULL; }
  pthread_mutex_unlock(&trava);
  free(t);
}
static void falhar(Tentativa *t) {
  publicar_estado(t->g, IMPF_ERRO);
  free(t);
}

static char *stremio(const char *rota, const char *corpo, int *st) {
  char u[256];
  snprintf(u, sizeof u, "%s%s", base, rota);
  return rede_postar_st(u, 20, JSON, corpo, st);
}

static void *stremio_fio(void *arg) {
  Tentativa *t = arg;
  int st = 0;
  char chave[200] = "", cod[24] = "", lnk[200] = "", corpo[320];
  char *r = stremio("linkCreate", "{}", &st);
  if (r && js_texto(r, NULL, "code", cod, sizeof cod) && js_texto(r, NULL, "link", lnk, sizeof lnk)) {
    pthread_mutex_lock(&trava);
    if (t->g == geracao) {
      memcpy(codigo, cod, sizeof codigo);
      memcpy(link, lnk, sizeof link);
      estado = IMPF_ESPERA;
    }
    pthread_mutex_unlock(&trava);
  }
  free(r);
  if (!cod[0]) { falhar(t); return NULL; }
  for (time_t fim = time(NULL) + ESPERA_S; vivo(t->g) && time(NULL) < fim;) {
    char u[256];
    struct timespec dorme = { 2, 0 };
    nanosleep(&dorme, NULL);
    if (!vivo(t->g)) break;
    snprintf(u, sizeof u, "%slinkReadData?code=%s", base, cod);
    r = rede_baixar_st(u, 15, JSON, &st);
    if (r && js_texto(r, NULL, "authKey", chave, sizeof chave)) { free(r); break; }
    free(r);
  }
  if (!vivo(t->g)) { memset(chave, 0, sizeof chave); free(t); return NULL; }
  if (!chave[0]) { falhar(t); return NULL; }
  publicar_estado(t->g, IMPF_TRABALHA);
  snprintf(corpo, sizeof corpo, "{\"type\":\"AddonCollectionGet\",\"authKey\":\"%s\",\"update\":true}", chave);
  r = stremio("addonCollectionGet", corpo, &st);
  t->nAddons = r ? importar_stremio_addons(r, t->addons, ADDONS_MAX) : 0;
  free(r);
  snprintf(corpo, sizeof corpo, "{\"authKey\":\"%s\",\"collection\":\"libraryItem\",\"ids\":[],\"all\":true}", chave);
  r = stremio("datastoreGet", corpo, &st);
  t->nTitulos = r ? importar_stremio_biblioteca(r, t->titulos, TITULOS_MAX) : 0;
  free(r);
  memset(corpo, 0, sizeof corpo);
  memset(chave, 0, sizeof chave);
  if (!t->nAddons && !t->nTitulos) { falhar(t); return NULL; }
  publicar_resultado(t);
  return NULL;
}

static void *aiom_fio(void *arg) {
  Tentativa *t = arg;
  char *r = rede_baixar(t->corpo, 20);
  memset(t->corpo, 0, sizeof t->corpo);
  t->nAddons = r ? importar_aiom_addons(r, t->addons, ADDONS_MAX) : 0;
  free(r);
  if (!t->nAddons) { falhar(t); return NULL; }
  publicar_resultado(t);
  return NULL;
}

// Chamado com a trava: a tentativa nasce com a geracao corrente.
static Tentativa *nova(void) {
  Tentativa *t = calloc(1, sizeof *t);
  if (t) { t->g = geracao; t->fonte = fonte; }
  return t;
}
static void lancar(void *(*f)(void *), Tentativa *t) {
  pthread_t fio;
  if (!t || pthread_create(&fio, NULL, f, t)) {
    if (t) publicar_estado(t->g, IMPF_ERRO);
    else estado = IMPF_ERRO;
    free(t);
    return;
  }
  pthread_detach(fio);
}

void importarfluxo_cancelar(void) {
  Tentativa *velho;
  pthread_mutex_lock(&trava);
  geracao++;
  velho = resultado;
  resultado = NULL;
  estado = IMPF_PARADO;
  pthread_mutex_unlock(&trava);
  free(velho);
  memset(corpoAiom, 0, sizeof corpoAiom);
  celb_fechar_dono(CELB_IMPORTAR);
}

void importarfluxo_comecar(int f) {
  Tentativa *t = NULL;
  importarfluxo_cancelar();
  pthread_mutex_lock(&trava);
  fonte = f;
  codigo[0] = link[0] = host[0] = codigoUi[0] = linkUi[0] = 0;
  entrouA = entrouT = 0;
  if (f == IMPF_STREMIO) { estado = IMPF_TRABALHA; t = nova(); }
  pthread_mutex_unlock(&trava);
  if (f == IMPF_STREMIO) lancar(stremio_fio, t);
  else if (f == IMPF_AIOM) {
    int ok = celb_disponivel() && celb_abrir_embutido(CELB_IMPORTAR, "Link do AIOManager");
    pthread_mutex_lock(&trava);
    estado = ok ? IMPF_ESPERA : IMPF_ERRO;
    pthread_mutex_unlock(&trava);
  }
}

// O link da AIO chegou (do celular): vira uma tentativa com o proprio buffer.
static void aiom_link(const char *corpo) {
  Tentativa *t;
  pthread_mutex_lock(&trava);
  importar_host(corpo, host, sizeof host);
  if (!host[0]) { estado = IMPF_ERRO; pthread_mutex_unlock(&trava); return; }
  estado = IMPF_TRABALHA;
  t = nova();
  if (t) snprintf(t->corpo, sizeof t->corpo, "%s", corpo);
  pthread_mutex_unlock(&trava);
  lancar(aiom_fio, t);
}

void importarfluxo_passo(void) {
  Tentativa *t;
  ImpfEstado e;
  pthread_mutex_lock(&trava);
  e = estado;
  pthread_mutex_unlock(&trava);
  if (fonte == IMPF_AIOM && e == IMPF_ESPERA && celb_pegar(CELB_IMPORTAR, corpoAiom, sizeof corpoAiom)) {
    aiom_link(corpoAiom);
    memset(corpoAiom, 0, sizeof corpoAiom);
  }
  // O QR da AIO e hospedado (celb embutido): o Back que o fecha cancela a
  // espera, e OK na opcao abre de novo.
  pthread_mutex_lock(&trava);
  if (fonte == IMPF_AIOM && estado == IMPF_ESPERA && !celb_embutido(CELB_IMPORTAR)) { geracao++; estado = IMPF_PARADO; }
  t = resultado;
  resultado = NULL;
  memcpy(codigoUi, codigo, sizeof codigoUi);
  memcpy(linkUi, link, sizeof linkUi);
  pthread_mutex_unlock(&trava);
  if (!t) return;
  entrouA = entrouT = 0;
  for (int i = 0; i < t->nAddons; i++) entrouA += addons_adicionar(t->addons[i].nome, t->addons[i].url) == 1;
  for (int i = 0; i < t->nTitulos; i++) {
    CatItem ci = {0};
    snprintf(ci.imdb, sizeof ci.imdb, "%s", t->titulos[i].imdb);
    snprintf(ci.tipo, sizeof ci.tipo, "%s", !strcmp(t->titulos[i].tipo, "series") ? "series" : "movie");
    snprintf(ci.titulo, sizeof ci.titulo, "%s", t->titulos[i].nome);
    entrouT += salvos_definir(&ci, 1) == 1;
  }
  free(t);
  celb_fechar_dono(CELB_IMPORTAR);
  pthread_mutex_lock(&trava);
  estado = IMPF_OK;
  pthread_mutex_unlock(&trava);
}

ImpfEstado importarfluxo_estado(void) {
  pthread_mutex_lock(&trava);
  ImpfEstado e = estado;
  pthread_mutex_unlock(&trava);
  return e;
}
int         importarfluxo_fonte(void) { return fonte; }
const char *importarfluxo_codigo(void) { return codigoUi; }
const char *importarfluxo_link(void) { return linkUi; }
const char *importarfluxo_host(void) { return host; }
int         importarfluxo_addons(void) { return entrouA; }
int         importarfluxo_titulos(void) { return entrouT; }

#ifdef AJUSTES_TESTE
// Screenshot hook: forces a state without network.
void importarfluxo_teste(int f, ImpfEstado e, const char *cod, const char *lnk, int na, int nt) {
  importarfluxo_cancelar();
  pthread_mutex_lock(&trava);
  fonte = f; estado = e; entrouA = na; entrouT = nt;
  snprintf(codigo, sizeof codigo, "%s", cod);
  snprintf(link, sizeof link, "%s", lnk);
  memcpy(codigoUi, codigo, sizeof codigoUi);
  memcpy(linkUi, link, sizeof linkUi);
  pthread_mutex_unlock(&trava);
}
// Resposta do servidor ja recebida: o proximo importarfluxo_passo aplica pelo
// caminho real (addons_adicionar, salvos_definir) e conta o que entrou.
void importarfluxo_teste_chegou(int f, const char *const *urls, int na, const char *const *imdbs, int nt) {
  Tentativa *t;
  importarfluxo_cancelar();
  pthread_mutex_lock(&trava);
  fonte = f; estado = IMPF_TRABALHA;
  t = nova();
  if (t) {
    t->nAddons = na < ADDONS_MAX ? na : ADDONS_MAX;
    t->nTitulos = nt < TITULOS_MAX ? nt : TITULOS_MAX;
    for (int i = 0; i < t->nAddons; i++) {
      snprintf(t->addons[i].nome, sizeof t->addons[i].nome, "Addon %d", i + 1);
      snprintf(t->addons[i].url, sizeof t->addons[i].url, "%s", urls[i]);
    }
    for (int i = 0; i < t->nTitulos; i++) {
      snprintf(t->titulos[i].imdb, sizeof t->titulos[i].imdb, "%s", imdbs[i]);
      snprintf(t->titulos[i].tipo, sizeof t->titulos[i].tipo, "movie");
      snprintf(t->titulos[i].nome, sizeof t->titulos[i].nome, "%s", imdbs[i]);
    }
    resultado = t;
  }
  pthread_mutex_unlock(&trava);
}
// Servidor do Stremio (base com / no fim): o teste aponta para um servidor local.
void importarfluxo_teste_base(const char *url) { snprintf(base, sizeof base, "%s", url); }
// O link da AIO como se viesse do celular (o mesmo caminho do celb_pegar).
void importarfluxo_teste_link_aiom(const char *url) {
  int ok;
  pthread_mutex_lock(&trava);
  ok = fonte == IMPF_AIOM && estado == IMPF_ESPERA;
  pthread_mutex_unlock(&trava);
  if (ok) aiom_link(url);
}
#endif
