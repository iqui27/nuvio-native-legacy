// Sob travaTrad. 12 faixas de ate 512 KiB (6 MiB por TV, entre perfis).
// Substitui a menos recente no primeiro lote novo. Diario local em ordem
// nativa: chave da faixa, depois (chave da fala, soma, traducao com NUL).
// Uma escrita interrompida preserva o prefixo valido.
#include <sys/stat.h>
#include <utime.h>
#include "dados.h"
#include "perfis.h"
#include "player.h"
#include "layout.h"

#define TRAD_BYTES (512 * 1024)

typedef struct {
  uint64_t id;
  const char *texto;
} TradRegistro;

static struct {
  char caminho[1024], modelo[448];
  uint64_t chave;
  unsigned geracao;
  size_t bytes, n;
  char *dados;
  TradRegistro *indice;
} cacheTrad;

static void cacheFechar(void) {
  free(cacheTrad.indice);
  free(cacheTrad.dados);
  memset(&cacheTrad, 0, sizeof cacheTrad);
}

static uint64_t cacheHash(uint64_t h, const void *dados, size_t n) {
  const unsigned char *p = dados;
  while (n--) h = (h ^ *p++) * UINT64_C(1099511628211);
  return h;
}

static uint64_t cacheTexto(uint64_t h, const char *texto) {
  return cacheHash(h, texto, strlen(texto) + 1);
}

static uint64_t cacheFala(uint64_t h, const LegendaCue *c) {
  h = cacheHash(h, &c->inicio, sizeof c->inicio);
  h = cacheHash(h, &c->fim, sizeof c->fim);
  return cacheTexto(h, c->texto);
}

static int cacheComparar(const void *a, const void *b) {
  const TradRegistro *x = a, *y = b;
  return (x->id > y->id) - (x->id < y->id);
}

static void cacheLer(FILE *f, size_t tam) {
  cacheTrad.dados = malloc(tam);
  cacheTrad.indice = calloc(tam / 17 + 1, sizeof *cacheTrad.indice);
  if (!cacheTrad.dados || !cacheTrad.indice ||
      fread(cacheTrad.dados, 1, tam, f) != tam) {
    cacheFechar();
    return;
  }
  const char *p = cacheTrad.dados, *fim = p + tam;
  while (fim - p >= 17) {
    uint64_t id, soma;
    memcpy(&id, p, 8);
    memcpy(&soma, p + 8, 8);
    const char *texto = p + 16;
    const char *zero = memchr(texto, 0, fim - texto);
    if (!zero || zero == texto || zero - texto >= (int)sizeof ativo.cues[0].texto ||
        soma != cacheTexto(id, texto)) break;
    cacheTrad.indice[cacheTrad.n++] = (TradRegistro){id, texto};
    p = zero + 1;
  }
  cacheTrad.bytes = 8 + (size_t)(p - cacheTrad.dados);
  qsort(cacheTrad.indice, cacheTrad.n, sizeof *cacheTrad.indice, cacheComparar);
}

// A externa e completa. Na embutida o indice pode mudar a cada captura:
// conservar o indice em memoria para falas que so chegarem depois.
static void cacheAbrir(const char *idioma) {
#ifdef NV_ANDROID
  if (!layout_tv_ativo()) return;
#endif
  cacheTrad.geracao = ialegtrad_cache_geracao();
  const CatItem *item = cat_item(player_indice());
  if (!item || !item->imdb[0]) return;
  const char *pasta = dados_dir();
  int perfil = perfis_ativo(), t, e;
  player_episodio_atual(&t, &e);
  uint64_t conta = farolconsent_identidade(NULL, NULL);
  if (!pasta || !*pasta || !conta || perfil <= 0) return;
  if (!ialegenda_traducao_modelo(cacheTrad.modelo, sizeof cacheTrad.modelo) ||
      !tradAutorizada()) return;
  uint64_t h = cacheTexto(UINT64_C(14695981039346656037), "trad-v1:tv-srt-v1:pt-BR");
  h = cacheHash(h, &conta, sizeof conta);
  h = cacheHash(h, &perfil, sizeof perfil);
  h = cacheTexto(h, item->imdb);
  h = cacheHash(h, &t, sizeof t);
  h = cacheHash(h, &e, sizeof e);
  h = cacheTexto(cacheTexto(h, cacheTrad.modelo), idioma);
  if (ativo.original)
    h = cacheTexto(cacheTexto(h, "embutida"), legenda_documento_info(ativo.original)->identidade);
  else {
    h = cacheTexto(h, "externa");
    for (int i = 0; i < ativo.n; i++) h = cacheFala(h, &ativo.cues[i]);
  }
  cacheTrad.chave = h;
  time_t maisAntigo = 0;
  for (int i = 0; i < TRAD_SLOTS; i++) {
    char nome[sizeof cacheTrad.caminho];
    int n = snprintf(nome, sizeof nome, "%s/" TRAD_ARQUIVO, pasta, i);
    if (n < 0 || (size_t)n >= sizeof nome) return;
    struct stat st = {0};
    if (stat(nome, &st) == 0 && st.st_size > 8 && st.st_size <= TRAD_BYTES) {
      FILE *f = fopen(nome, "rb");
      uint64_t chave;
      if (f && fread(&chave, 8, 1, f) == 1 && chave == h) {
        strcpy(cacheTrad.caminho, nome);
        cacheLer(f, (size_t)st.st_size - 8);
        fclose(f);
        utime(nome, NULL);
        return;
      }
      if (f) fclose(f);
    }
    if (!i || st.st_mtime < maisAntigo) {
      maisAntigo = st.st_mtime;
      strcpy(cacheTrad.caminho, nome);
    }
  }
}

static int cacheAplicar(void) {
  if (!cacheTrad.n || cacheTrad.geracao != ialegtrad_cache_geracao()) return 1;
  int antes = traduzidoN;
  for (int i = 0; i < ativo.n; i++) {
    if (ativo.traduzido[i]) continue;
    TradRegistro busca = {.id = cacheFala(cacheTrad.chave, &ativo.cues[i])};
    TradRegistro *r = bsearch(&busca, cacheTrad.indice, cacheTrad.n,
                              sizeof busca, cacheComparar);
    if (!r) continue;
    strcpy(ativo.cues[i].texto, r->texto);
    ativo.traduzido[i] = (unsigned short)++traduzidoN;
  }
  if (!ativo.original) {
    free(cacheTrad.indice);
    free(cacheTrad.dados);
    cacheTrad.indice = NULL;
    cacheTrad.dados = NULL;
    cacheTrad.n = 0;
  }
  return antes == traduzidoN || publicar();
}

static void cacheGravarLote(const uint64_t *ids) {
  FILE *f = fopen(cacheTrad.caminho, cacheTrad.bytes ? "r+b" : "wb");
  if (!f) return;
  if (!cacheTrad.bytes) {
    if (fwrite(&cacheTrad.chave, 8, 1, f) != 1) goto fim;
    cacheTrad.bytes = 8;
  }
  if (fseek(f, (long)cacheTrad.bytes, SEEK_SET)) goto fim;
  for (int q = 0; q < pendN; q++) {
    const char *texto = ativo.cues[pendentes[q]].texto;
    size_t tam = strlen(texto) + 1;
    if (cacheTrad.bytes + 16 + tam > TRAD_BYTES) break;
    uint64_t soma = cacheTexto(ids[q], texto);
    if (fwrite(&ids[q], 8, 1, f) != 1 || fwrite(&soma, 8, 1, f) != 1 ||
        fwrite(texto, 1, tam, f) != tam) break;
    cacheTrad.bytes += 16 + tam;
  }
fim:
  if (fclose(f)) cacheFechar();
}

static void cacheGravar(const uint64_t *ids) {
  if (!cacheTrad.caminho[0] || cacheTrad.bytes >= TRAD_BYTES || !tradAutorizada()) return;
  if (!ialegenda_traducao_mesmo_modelo(cacheTrad.modelo)) return;
  if (!ialegtrad_cache_travar(cacheTrad.geracao)) return;
  cacheGravarLote(ids);
  ialegtrad_cache_destravar();
}
