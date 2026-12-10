#include "torboxbib_ui.h"
#include "torboxbib.h"
#include "debrid.h"
#include "partes.h"
#include "js.h"
#include <ctype.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
extern __attribute__((weak)) const char *i18n(const char *s);
static const char *tbTr(const char *s) { return i18n ? i18n(s) : s; }
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TBUI_MAX 200

static struct {
  int itemId;
  int arquivoId;         // o video principal do item (maior "files".id)
  int usenet;
  int airlock;
  char nome[160];
  char hash[48];
} itens[TBUI_MAX];
static int nItens, nAirlock, pagina;
static char status[96];
// A lista chega num fio proprio: debrid_tb_mylist pode custar 20 s e a aba
// atualiza a cada quadro (biblioteca.c chama atualizar() sem esperar). O fio
// publica o corpo; parseData roda no fio da UI, uma vez por resposta.
static pthread_t fio;
static int fioVivo;
static _Atomic int respostaPronta;   // 0 nada, 1 ha corpo para recolher
static char *respostaJson;
static int respostaSt;
static void *fioCarregar(void *u) {
  int st = 0, pag = *(int *)u;
  char *json;
  free(u);
  json = torboxbib_carregar_json(pag, &st);
  respostaJson = json; respostaSt = st;
  atomic_store_explicit(&respostaPronta, 1, memory_order_release);
  return NULL;
}
static void disparar(void) {
  int *pag;
  if (fioVivo) return;
  pag = malloc(sizeof *pag);
  if (!pag) return;
  *pag = pagina;
  atomic_store_explicit(&respostaPronta, 0, memory_order_release);
  respostaJson = NULL;
  if (pthread_create(&fio, NULL, fioCarregar, pag) != 0) { free(pag); return; }
  fioVivo = 1;
}

static void limpar(void) {
  nItens = 0;
  nAirlock = 0;
  status[0] = 0;
}

// Valor de `chave` estritamente na raiz do objeto [ob, fim) (profundidade 1),
// respeitando strings e escapes para nao ler campos aninhados em files[].
static const char *tbRaiz(const char *ob, const char *fim, const char *chave) {
  size_t L = strlen(chave);
  int prof = 0;
  const char *p = ob;
  if (!p || *p != '{') return NULL;
  if (!fim) fim = p + strlen(p);
  for (; p < fim && *p; p++) {
    char c = *p;
    if (c == '"') {
      const char *ini = p + 1, *q = ini;
      while (q < fim && *q && *q != '"') { if (*q == '\\' && q + 1 < fim && q[1]) q++; q++; }
      if (q >= fim || !*q) return NULL;
      if (prof == 1 && (size_t)(q - ini) == L && !memcmp(ini, chave, L)) {
        const char *v = q + 1;
        while (v < fim && isspace((unsigned char)*v)) v++;
        if (v < fim && *v == ':') {
          v++;
          while (v < fim && isspace((unsigned char)*v)) v++;
          return v < fim ? v : NULL;
        }
      }
      p = q;
      continue;
    }
    if (c == '{' || c == '[') prof++;
    else if (c == '}' || c == ']') { if (--prof <= 0) return NULL; }
  }
  return NULL;
}

static double tbNumRaiz(const char *ob, const char *fim, const char *chave, double padrao) {
  const char *v = tbRaiz(ob, fim, chave);
  char *e;
  double d;
  if (!v || !(*v == '-' || isdigit((unsigned char)*v))) return padrao;
  d = strtod(v, &e);
  return e != v && isfinite(d) ? d : padrao;
}

static int tbFlagRaiz(const char *ob, const char *fim, const char *chave) {
  const char *v = tbRaiz(ob, fim, chave);
  if (!v) return 0;
  if (!strncmp(v, "true", 4) && !(isalnum((unsigned char)v[4]) || v[4] == '_')) return 1;
  if (!strncmp(v, "false", 5) && !(isalnum((unsigned char)v[5]) || v[5] == '_')) return 0;
  if (*v == '"') {
    char b[16];
    return js_cadeia(v, b, sizeof b) && (!strcmp(b, "true") || !strcmp(b, "1"));
  }
  if (*v == '-' || isdigit((unsigned char)*v)) {
    char *e;
    double d = strtod(v, &e);
    return e != v && isfinite(d) && d == 1.0;
  }
  return 0;
}

static int tbVideo(const char *nome) {
  static const char *ext[] = { ".mkv", ".mp4", ".m4v", ".avi", ".mov", ".ts", ".m2ts", ".webm", ".wmv", NULL };
  size_t L = strlen(nome);
  for (int i = 0; ext[i]; i++) {
    size_t e = strlen(ext[i]);
    if (L > e && !strcasecmp(nome + L - e, ext[i])) return 1;
  }
  return 0;
}

// O arquivo que o item vai tocar: o MAIOR video de "files" (mesmo criterio do
// item de um video so — o partes.c exige o id real; 0 nao existe como id).
static int arquivoPrincipal(const char *item, const char *fim) {
  const char *fa, *el;
  int id = 0;
  double maior = -1;
  fa = strstr(item, "\"files\"");
  if (!fa || fa >= fim) return 0;
  fa = strchr(fa, '[');
  if (!fa || fa >= fim) return 0;
  el = fa + 1;
  while (el < fim && (*el == ' ' || *el == '\t' || *el == '\n' || *el == '\r')) el++;
  for (; el && el < fim && *el == '{'; el = js_prox(js_fim(el))) {
    const char *ef = js_fim(el);
    char nome[512];
    double tam;
    if (!ef || ef > fim) break;
    nome[0] = 0;
    if (!js_texto_raiz_em(el, ef, "short_name", nome, sizeof nome) || !nome[0])
      js_texto_raiz_em(el, ef, "name", nome, sizeof nome);
    if (!tbVideo(nome)) continue;
    tam = js_num(el, ef, "size", 0);
    if (tam > maior) { maior = tam; id = (int)js_num(el, ef, "id", 0); }
  }
  return id;
}

static void parseData(const char *json) {
  const char *p, *f;
  limpar();
  if (!json) return;
  p = strstr(json, "\"data\"");
  if (!p) return;
  p = strchr(p, '[');
  if (!p) return;
  p++;
  while (*p && *p != ']' && nItens < TBUI_MAX) {
    while (*p && *p != '{' && *p != ']') p++;
    if (*p != '{') break;
    f = js_fim(p);
    if (!f) break;
    {
      char idb[24], nome[160], hash[48];
      int id = 0, usenet = 0, airlock = 0;
      nome[0] = hash[0] = idb[0] = 0;
      js_texto_raiz_em(p, f, "name", nome, sizeof nome);
      js_texto_raiz_em(p, f, "hash", hash, sizeof hash);
      id = (int)tbNumRaiz(p, f, "id", 0);
      usenet = tbFlagRaiz(p, f, "usenet");
      airlock = tbFlagRaiz(p, f, "airlocked");
      if (!nome[0]) snprintf(nome, sizeof nome, "Item %d", id);
      itens[nItens].itemId = id;
      itens[nItens].arquivoId = arquivoPrincipal(p, f);
      itens[nItens].usenet = usenet;
      itens[nItens].airlock = airlock;
      if (airlock) nAirlock++;
      snprintf(itens[nItens].nome, sizeof itens[nItens].nome, "%s", nome);
      snprintf(itens[nItens].hash, sizeof itens[nItens].hash, "%s", hash);
      nItens++;
    }
    p = f;
  }
}

void torboxbib_ui_atualizar(void) {
  if (!torboxbib_disponivel()) {
    limpar();
    snprintf(status, sizeof status, "%s", tbTr("TorBox não configurado"));
    return;
  }
  if (fioVivo && atomic_load_explicit(&respostaPronta, memory_order_acquire)) {
    char *json = respostaJson;
    int st = respostaSt;
    pthread_join(fio, NULL);
    fioVivo = 0;
    respostaJson = NULL;
    atomic_store_explicit(&respostaPronta, 0, memory_order_release);
    if (!json) {
      limpar();
      if (st) snprintf(status, sizeof status, tbTr("Erro HTTP %d"), st);
      else snprintf(status, sizeof status, "%s", tbTr("Falha na lista"));
    } else {
      parseData(json);
      free(json);
      if (nItens == 0) snprintf(status, sizeof status, "%s", tbTr("Lista vazia"));
      else if (nAirlock > 0) snprintf(status, sizeof status, tbTr("%d itens · %d no Airlock"), nItens, nAirlock);
      else snprintf(status, sizeof status, tbTr("%d itens"), nItens);
    }
    return;
  }
  if (!fioVivo && nItens == 0 && !status[0]) disparar();
}

int torboxbib_ui_visivel(void) { return torboxbib_disponivel(); }
int torboxbib_ui_carregando(void) { return fioVivo; }
int torboxbib_ui_n(void) { return nItens; }
int torboxbib_ui_pagina(void) { return pagina; }

const char *torboxbib_ui_nome(int i) {
  return i >= 0 && i < nItens ? itens[i].nome : "";
}

const char *torboxbib_ui_status(void) { return status; }

void torboxbib_ui_pagina_set(int p) {
  if (p < 0) p = 0;
  pagina = p;
  limpar();
  disparar();
}

int torboxbib_ui_item_id(int i) {
  return i >= 0 && i < nItens ? itens[i].itemId : 0;
}

int torboxbib_ui_usenet(int i) {
  return i >= 0 && i < nItens ? itens[i].usenet : 0;
}

int torboxbib_ui_escolher(int i, int *usenet, int *item, int *arquivo) {
  if (i < 0 || i >= nItens || itens[i].itemId <= 0) return 0;
  partes_arquivo_definir("torbox:bib", itens[i].usenet, itens[i].itemId, itens[i].arquivoId);
  if (usenet) *usenet = itens[i].usenet;
  if (item) *item = itens[i].itemId;
  if (arquivo) *arquivo = itens[i].arquivoId;
  return 1;
}

void torboxbib_ui_entrar(void) {
  pagina = 0;
  limpar();
  disparar();
}
