// CUSTO DO CICLO DE SYNC NO FIO PRINCIPAL (colecoes da conta), no Mac.
//
// Registros da TCL Smart TV Pro do dono (Android 14, Mali-G52, 04/10/2026):
// a cada cinco minutos um quadro com `upd=59..95 ms` e des ~2 ms, sempre no
// segundo em que o log mostra "[sync] blob de ajustes" -> "[colecoes] 129
// pastas vindas da conta" -> "[contalib] ...". Este teste monta uma resposta
// com o mesmo tamanho (129 pastas em ~20 colecoes, URLs longas, embrulhada em
// collections_json como a RPC manda) e mede, repetido, o que sync_passo faz
// com ela: colfileiras_receber (valida + col_definir_json) e
// colfileiras_sincronizar. A segunda volta e a de todo ciclo: conteudo igual.
//
// A leitura do corpo saiu do desenho: sync_passo so ADOTA o que o fio do sync
// preparou. `ler` e o preco antigo (e o de quem fica sem memoria), `adotar` o que
// sobra no quadro. Biblioteca e vistos entram do porte real da TCL (38 itens, 153
// vistos) e no teto (500 e 2700). O conteudo muda a cada volta (senao a resposta
// repetida e reconhecida pela soma) e a memoria e esfriada antes de cada medida.
// CPU do proprio fio: a maquina de prova vive carregada. -DANTIGO mede so `ler`.
//
//   bash tests/sync_aplicar_perf.sh
#include "colfileiras.h"
#include "colecoes.h"
#include "contalib.h"
#include "catalogo.h"
#include "catordem.h"
#include "fileiras.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "nvtmp.h"

const char *addons_base_por_id(const char *id) { (void)id; return "https://fixture.example"; }
int addons_n(void) { return 1; }
int addons_base_desligada(const char *b) { (void)b; return 0; }   // 203-desligados
const char *addons_base(int i) { (void)i; return "https://fixture.example"; }
const char *addons_id_manifesto(int i) { (void)i; return "addon.demo"; }
const char *sessao_usuario(void) { return "account-A"; }
void addons_catalogo_chave(const char *id, const char *base, const char *tipo, const char *cat, char *dst, unsigned tam) {
  (void)base; snprintf(dst, tam, "%s_%s_%s", id, tipo, cat);
}
char *dados_caminho(char *dst, unsigned n, const char *nome) {
  snprintf(dst, n, "%s/%s", getenv("NV_T_DIR"), nome); return dst;
}
int dados_gravar(const char *nome, const char *texto) {
  char path[1024]; dados_caminho(path, sizeof path, nome);
  FILE *f = fopen(path, "w"); if (!f) return 0;
  int ok = fputs(texto, f) >= 0;
  return fclose(f) == 0 && ok;
}

static int cmpd(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return x < y ? -1 : x > y;
}
static double agoraMs(void) {
  struct timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
  return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}
static void esfriar(void) {
  static char *m; static size_t n = 48u << 20;
  if (!m) m = malloc(n);
  for (size_t i = 0; i < n; i += 64) m[i]++;
}

// ---- o que contalib.c pede do app: catalogo vazio, so a leitura interessa
const char *i18n(const char *s) { return s; }
void salvos_remover_remoto(const char *id) { (void)id; }
int contapend_lista_pendente(const char *id) { (void)id; return 0; }
int contapend_estado(const char *i, const char *t, int a, int b, long long m, int v) { (void)i; (void)t; (void)a; (void)b; (void)m; (void)v; return 1; }
int ajustes_fonte_biblioteca(void) { return 0; }
void cat_remover_conta(const char *id) { (void)id; }
int cat_n(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
int cat_indice_por_imdb(const char *i) { (void)i; return -1; }
void cat_marcar_fonte(int i, int f) { (void)i; (void)f; }
int cat_marcar_fonte_lote(const char *const *a, int b, int c, int *d) { (void)a; (void)b; (void)c; (void)d; return 0; }
int cat_acrescentar_lote(const CatItem *v, int n, int *q) { (void)v; (void)n; (void)q; return 0; }
void cat_historico_definir_tempo(const char *i, const char *t, int v, long long m) { (void)i; (void)t; (void)v; (void)m; }

static char *biblioteca(int n) {
  char *b = malloc((size_t)n * 2048 + 8), *w = b;
  w += sprintf(w, "[");
  for (int i = 0; i < n; i++)
    w += sprintf(w, "%s{\"content_id\":\"tt%07d\",\"content_type\":\"%s\",\"name\":\"Titulo %d\",\"poster\":\"https://images.metahub.space/poster/medium/tt%07d/img\","
      "\"poster_shape\":\"POSTER\",\"background\":\"https://images.metahub.space/background/medium/tt%07d/img\",\"description\":\"%0500d\",\"release_info\":\"2008-2013\","
      "\"imdb_rating\":8.7,\"genres\":[\"Drama\",\"Crime\",\"Thriller\"],\"addon_base_url\":\"https://v3-cinemeta.strem.io\",\"added_at\":%lld}",
      i ? "," : "", 1000 + i, i % 2 ? "series" : "movie", i, 1000 + i, 1000 + i, i, 1700000000000LL + i * 7919 % 1000);
  strcpy(w, "]");
  return b;
}
static char *vistos(int n) {
  char *b = malloc((size_t)n * 256 + 8), *w = b;
  w += sprintf(w, "[");
  for (int i = 0; i < n; i++)
    w += sprintf(w, "%s{\"content_id\":\"tt%07d\",\"content_type\":\"series\",\"title\":\"Titulo %d\",\"season\":%d,\"episode\":%d,\"watched_at\":%lld}",
      i ? "," : "", 1000 + i / 9, i, 1 + i % 5, i % 20, 1700000000000LL + i);
  strcpy(w, "]");
  return b;
}
static double mediana(double *v, int n) { qsort(v, (size_t)n, sizeof *v, cmpd); return v[n / 2]; }
static void medirConta(int nb, int nv, int voltas) {
  char *b = biblioteca(nb), *v = vistos(nv);
  static double ler[4096], preparar[4096], adotar[4096];
  for (int i = 0; i < voltas; i++) {
    double t0;
    esfriar(); t0 = agoraMs();
    contalib_mantidos_contar(b); contalib_ler_biblioteca(b); contalib_ler_vistos(v);
    ler[i] = agoraMs() - t0;
#ifndef ANTIGO
    esfriar(); t0 = agoraMs();
    ContaBibPronta *pb = contalib_preparar_biblioteca(b);
    ContaVistosPronta *pv = contalib_preparar_vistos(v);
    preparar[i] = agoraMs() - t0;
    esfriar(); t0 = agoraMs();
    contalib_mantidos_prontos(pb, b); contalib_adotar_biblioteca(pb, b); contalib_adotar_vistos(pv);
    adotar[i] = agoraMs() - t0;
#endif
  }
  printf("conta %d itens + %d vistos (%zu KB): ler=%.3f ms preparar=%.3f ms adotar=%.3f ms\n", nb, nv,
         (strlen(b) + strlen(v)) / 1024, mediana(ler, voltas), mediana(preparar, voltas), mediana(adotar, voltas));
  free(b); free(v);
}

// Texto JSON escapado para dentro de uma string JSON (collections_json).
static void escapar(char *dst, const char *src) {
  for (; *src; src++) { if (*src == '"' || *src == '\\') *dst++ = '\\'; *dst++ = *src; }
  *dst = 0;
}

int main(void) {
  size_t cap = 4u << 20, k = 0;
  char *in = malloc(cap), *out = malloc(cap * 2 + 64);
  int c, f, s, pasta = 0, i;
  assert(in && out);
  k += (size_t)snprintf(in + k, cap - k, "[");
  for (c = 0; c < 20; c++) {
    k += (size_t)snprintf(in + k, cap - k, "%s{\"id\":\"col-%02d-6f1c2b9e\",\"title\":\"Colecao %d\","
         "\"backdropImageUrl\":\"https://cdn.xperience-app.com/covers/default/colecao-%02d.backdrop.webp?v=1759500000\","
         "\"folders\":[", c ? "," : "", c, c, c);
    for (f = 0; f < 7 && pasta < 129; f++, pasta++) {
      k += (size_t)snprintf(in + k, cap - k, "%s{\"id\":\"folder-%03d-1b2c3d4e\",\"title\":\"Pasta %d\","
           "\"coverImageUrl\":\"https://cdn.xperience-app.com/covers/default/pasta-%03d.cover.webp?v=1759500000&w=640\","
           "\"heroBackdropUrl\":\"https://cdn.xperience-app.com/covers/default/pasta-%03d.backdrop.webp?v=1759500000\","
           "\"titleLogoUrl\":\"https://cdn.xperience-app.com/logos/pasta-%03d.logo.png?v=1759500000\","
           "\"focusGifUrl\":\"%s\",\"focusGifEnabled\":true,\"hideTitle\":false,\"tileShape\":\"poster\","
           "\"sources\":[", f ? "," : "", pasta, pasta, pasta, pasta, pasta,
           pasta % 3 ? "" : "https://media.giphy.com/media/abcdefghijklmnop/giphy.gif");
      for (s = 0; s < 4; s++)
        k += (size_t)snprintf(in + k, cap - k, "%s{\"provider\":\"addon\",\"addonId\":\"addon.demo\","
             "\"addonBaseUrl\":\"https://fixture.example/manifest.json\",\"type\":\"%s\","
             "\"catalogId\":\"cat-%03d-%d\",\"title\":\"Catalogo %d/%d\",\"genre\":\"None\",\"filters\":{\"with_genres\":null,\"%0600d\":null}}",
             s ? "," : "", s % 2 ? "series" : "movie", pasta, s, pasta, s, 0);
      k += (size_t)snprintf(in + k, cap - k, "]}");
    }
    k += (size_t)snprintf(in + k, cap - k, "]}");
  }
  k += (size_t)snprintf(in + k, cap - k, "]");
  strcpy(out, "[{\"collections_json\":\"");
  escapar(out + strlen(out), in);
  strcat(out, "\"}]");
  printf("resposta: %zu bytes (%d pastas)\n", strlen(out), pasta);

  fil_definir_perfil(1); fil_definir_limite(40);
  int voltas = getenv("NV_VOLTAS") ? atoi(getenv("NV_VOLTAS")) : 60;
  static double tl[4096], tp[4096], ta[4096], ts[4096], tm[4096];
  if (voltas > 4096) voltas = 4096;
  char *marca = strstr(out, "Catalogo 64/1");
  assert(marca);
  for (i = 0; i < voltas; i++) {
    double t0;
    marca[8] = (char)('a' + i % 2);          // mudou uma fonte: vale a troca inteira
    esfriar(); t0 = agoraMs();
    int n = colfileiras_receber(out);
    tl[i] = agoraMs() - t0;
    esfriar(); t0 = agoraMs();
    colfileiras_sincronizar();
    ts[i] = agoraMs() - t0;
    assert(n == pasta);
#ifndef ANTIGO
    marca[8] = 'z';
    esfriar(); t0 = agoraMs();
    ColFilPronta *p = colfileiras_preparar(out);
    tp[i] = agoraMs() - t0;
    esfriar(); t0 = agoraMs();
    n = colfileiras_adotar(p, 1, 0);
    ta[i] = agoraMs() - t0;
    assert(n == pasta);
#endif
    esfriar(); t0 = agoraMs();
    colfileiras_receber(out);
    tm[i] = agoraMs() - t0;
  }
  printf("colecoes: ler=%.3f ms preparar=%.3f ms adotar=%.3f ms | a mesma de novo=%.3f ms | sincronizar=%.3f ms\n",
         mediana(tl, voltas), mediana(tp, voltas), mediana(ta, voltas), mediana(tm, voltas), mediana(ts, voltas));
  medirConta(38, 153, voltas);
  medirConta(500, 2700, voltas);
  return 0;
}
