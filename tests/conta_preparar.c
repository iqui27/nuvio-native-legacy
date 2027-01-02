// LER NO FIO DO SYNC == LER NO DESENHO. Colecoes, biblioteca e vistos da conta
// passaram a ser interpretados quando o corpo chega (preparar, outro fio) e
// publicados depois (adotar, desenho). Aqui o corpo chega num instante e e
// aplicado em outro, e no meio acontece de tudo: troca de perfil e de conta, addon
// que sai e volta, escolha na TV, ordem nova, idioma, jornal pendente, corpo
// cortado, vazio, repetido, acima do teto. O estado inteiro e cada retorno entram
// na soma. OURO foi anotado com o codigo ANTERIOR (8c9a0bbe0, -DANTIGO, que le o
// corpo na hora de aplicar). NV_SEMENTE=n roda outro sorteio e so imprime a soma.
#define main equiv_main
#include "colfileiras_equiv.c"
#undef main
#undef OURO
#include "contalib.h"
#include "catalogo.h"
#include <pthread.h>
#include <unistd.h>

#define OURO UINT64_C(0xd658a3a18eda5903)

// ---- o que contalib.c pede do app
static int ingles;
const char *i18n(const char *s) {
  if (!ingles) return s;
  return !strcmp(s, "Filme") ? "Movie" : !strcmp(s, "Programa de TV") ? "TV Show" : s;
}
static unsigned pendentes;   // jornal: um bit por final de id
int contapend_lista_pendente(const char *id) { return (pendentes >> (atoi(id + 2) % 32)) & 1; }
void salvos_remover_remoto(const char *id) { s_("salvo-"); s_(id); }
void cat_remover_conta(const char *id) { s_("cat-"); s_(id); }
int ajustes_fonte_biblioteca(void) { return 0; }
int cat_n(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
int cat_indice_por_imdb(const char *i) { (void)i; return -1; }
void cat_marcar_fonte(int i, int f) { (void)i; (void)f; }
int cat_marcar_fonte_lote(const char *const *a, int b, int c, int *d) { (void)a; (void)b; (void)c; (void)d; return 0; }
int cat_acrescentar_lote(const CatItem *v, int n, int *s) { (void)v; (void)n; (void)s; return 0; }
void cat_historico_definir_tempo(const char *i, const char *t, int v, long long m) { (void)i; (void)t; (void)v; (void)m; }
int contapend_estado(const char *i, const char *t, int a, int b, long long m, int v) { (void)i; (void)t; (void)a; (void)b; (void)m; (void)v; return 1; }

// ---- corpos
static char *corpo;
static size_t cn, cc;
static void p_(const char *f, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void p_(const char *f, ...) {
  va_list a;
  if (cc - cn < 4096) corpo = realloc(corpo, cc = cc ? cc * 2 : 1 << 16);
  va_start(a, f); cn += (size_t)vsnprintf(corpo + cn, cc - cn, f, a); va_end(a);
}
static char *fechar(void) {
  char *r = strdup(corpo);
  int d = sorte(24);
  if (d == 0) r[strlen(r) - (size_t)sorte((int)(strlen(r) / 2) + 1)] = 0;   // cortado
  if (d == 1) { free(r); r = strdup(sorte(2) ? "[]" : sorte(2) ? "null" : "{\"message\":\"x\"}"); }
  return r;
}
static void url(const char *chave, const char *nome, int i) {
  static char longa[2400];
  int t = sorte(30);
  if (t < 6) return;
  if (t == 6) { p_("\"%s\":null,", chave); return; }
  memset(longa, 'x', sizeof longa); longa[t == 7 ? 505 + sorte(12) : t == 8 ? 2000 + sorte(80) : sorte(20)] = 0;
  p_("\"%s\":\"https://cdn.xperience-app.com/covers/%s/%s%d.backdrop.webp?%s\",", chave,
     sorte(3) ? "default" : "neon", nome, i, longa);
}
static char *corpoColecoes(void) {
  int forma = sorte(4), nc = sorte(14), pasta = sorte(6), muitas = !sorte(60);
  cn = 0;
  p_(forma == 0 ? "[" : forma == 1 ? "{\"collections\":[" : "[{\"collections_json\":%s", forma == 2 ? "[" : forma == 3 ? "{\"collections\":[" : "");
  if (muitas) nc = 40;
  for (int c = 0; c < nc; c++) {
    int id = sorte(9);
    p_("%s{\"id\":\"c%d\",\"title\":\"%s %d\",", c ? "," : "", id, sorte(6) ? "Grupo" : "Outro \\u00e7", id);
    url("backdropImageUrl", "g", id);
    p_("\"folders\":[");
    for (int f = 0, nf = muitas ? 70 : sorte(12); f < nf; f++, pasta++) {
      p_("%s{\"id\":\"p%d\",\"title\":\"%s\",", f ? "," : "", pasta, sorte(40) ? "Pasta" : " ");
      url("coverImageUrl", "c", pasta); url("heroBackdropUrl", "h", pasta);
      url("titleLogoUrl", "l", pasta); url("focusGifUrl", "f", pasta);
      if (!sorte(5)) p_("\"focusGifEnabled\":false,");
      if (!sorte(5)) p_("\"hideTitle\":true,");
      if (sorte(2)) p_("\"%s\":\"%s\",", sorte(3) ? "tileShape" : "posterShape", (const char *[]){ "poster", "LANDSCAPE", "wide", "SQUARE", "?" }[sorte(5)]);
      p_("\"%s\":[", sorte(5) ? "sources" : "catalogSources");
      for (int s = 0, ns = muitas ? 3 : sorte(6); s < ns; s++) {
        int a = sorte(NA), q = sorte(12);
        if (s) p_(",");
        if (q == 0) p_("{\"provider\":\"tmdb\",\"title\":\"%s\",\"tmdbSourceType\":\"LIST\",\"tmdbId\":%d,\"mediaType\":\"MOVIE\",\"filters\":{\"a\":[1,2]}}", sorte(2) ? "T" : "", sorte(99));
        else if (q == 1) p_("{\"provider\":\"trakt\",\"traktListId\":%d,\"sortHow\":\"asc\"}", sorte(3));
        else if (q == 2) p_("{\"provider\":\"outro\"}");
        else {
          p_("{\"provider\":\"addon\",\"addonId\":\"%s\",", sorte(5) ? IDS[a] : "");
          if (!sorte(20)) { p_("\"addonBaseUrl\":\"https://"); for (int k = 0; k < 40; k++) p_("aaaaaaaaaaaaaaaaaaaa"); p_("\","); }
          else if (sorte(2)) p_("\"%s\":\"https://a%d.example/chave/manifest.json\",", sorte(3) ? "addonBaseUrl" : "addon_base_url", a);
          p_("\"type\":\"%s\",\"catalogId\":\"%s%d\",\"genre\":\"%s\"%s}", sorte(2) ? "movie" : "series", sorte(20) ? "k" : "", sorte(9),
             sorte(3) ? "None" : "Drama", sorte(3) ? ",\"title\":\"Nome\"" : "");
        }
      }
      p_("]}");
    }
    p_("]}");
  }
  p_(forma == 0 ? "]" : forma == 1 ? "]}" : forma == 2 ? "]}]" : "]}}]");
  if (forma == 2 && sorte(2)) {   // collections_json como TEXTO
    char *d = malloc(strlen(corpo) * 2 + 64), *w = d;
    const char *de = strchr(corpo + 2, '['), *ate = corpo + strlen(corpo) - 2;
    w += sprintf(w, "[{\"collections_json\":\"");
    for (; de < ate; de++) { if (*de == '"' || *de == '\\') *w++ = '\\'; *w++ = *de; }
    strcpy(w, "\"}]");
    cn = 0; p_("%s", ""); 
    if (strlen(d) + 1 > cc) corpo = realloc(corpo, cc = strlen(d) + 1);
    strcpy(corpo, d); free(d);
  }
  return fechar();
}
static void data(const char *chave) {
  int d = sorte(5), v = sorte(400);
  if (d == 0) return;
  if (d == 1) p_("\"%s\":\"2026-%02d-%02dT10:%02d:00.%d+00:00\",", chave, 1 + v % 12, 1 + v % 28, v % 60, v);
  else if (d == 2) p_("\"%s\":%d,", chave, 1700000000 + v);
  else p_("\"%s\":%lld,", chave, 1700000000000LL + v);
}
static char *corpoBiblioteca(void) {
  int t = sorte(12), n = t == 0 ? 0 : t == 1 ? 480 + sorte(600) : t == 2 ? 2001 + sorte(40) : sorte(60);
  cn = 0; p_("[");
  for (int i = 0; i < n; i++) {
    int id = sorte(n > 100 ? 1500 : 80);
    p_("%s{", i ? "," : "");
    if (sorte(30)) p_("\"content_id\":\"tt%07d\",", id);
    if (sorte(9)) p_("\"content_type\":\"%s\",", (const char *[]){ "movie", "series", "show", "tv", "anime" }[sorte(5)]);
    p_("\"%s\":\"T\\u00edtulo %d\",", sorte(4) ? "name" : "title", id);
    url("poster", "p", id); url("background", "b", id);
    if (sorte(2)) p_("\"release_info\":\"19%d\",", 10 + sorte(80));
    if (sorte(3)) { p_("\"genres\":["); for (int g = 0, ng = sorte(n > 100 ? 4 : 16); g < ng; g++) p_("%s\"G\\u00eanero longo %d\"", g ? "," : "", g); p_("],"); }
    if (sorte(3)) p_(sorte(2) ? "\"imdb_rating\":%d.%d," : "\"imdb_rating\":\"%d.%d\",", sorte(12), sorte(10));
    data("added_at");
    p_("\"x\":0}");
  }
  p_("]");
  return fechar();
}
static char *corpoVistos(void) {
  int n = !sorte(15) ? 2690 + sorte(40) : sorte(40);
  cn = 0; p_("[");
  for (int i = 0; i < n; i++) {
    p_("%s{", i ? "," : "");
    if (sorte(30)) p_("\"content_id\":\"tt%07d\",", sorte(50));
    if (sorte(4)) p_("\"content_type\":\"%s\",", (const char *[]){ "movie", "series", "tv", "anime" }[sorte(4)]);
    if (sorte(3)) p_("\"season\":%d,\"episode\":%d,", sorte(4), sorte(12)); else p_("\"season\":null,");
    data("watched_at");
    p_("\"title\":\"x\"}");
  }
  p_("]");
  return fechar();
}

// ---- um corpo que chegou e espera a vez
enum { COLECOES, BIBLIOTECA, VISTOS, TIPOS };
static struct { char *txt, *ultimo; int modo, noAr; pthread_t fio; void *pronto; } caixa[TIPOS];
#ifndef ANTIGO
static void *preparar(void *u) {
  int t = (int)(intptr_t)u;
  caixa[t].pronto = t == COLECOES ? (void *)colfileiras_preparar(caixa[t].txt)
                  : t == BIBLIOTECA ? (void *)contalib_preparar_biblioteca(caixa[t].txt)
                                    : (void *)contalib_preparar_vistos(caixa[t].txt);
  return NULL;
}
#endif
static void chegou(int t) {
  if (caixa[t].txt) return;
  caixa[t].txt = caixa[t].ultimo && !sorte(3) ? strdup(caixa[t].ultimo)
               : t == COLECOES ? corpoColecoes() : t == BIBLIOTECA ? corpoBiblioteca() : corpoVistos();
  free(caixa[t].ultimo); caixa[t].ultimo = strdup(caixa[t].txt);
  caixa[t].modo = sorte(5);
#ifndef ANTIGO
  caixa[t].noAr = !pthread_create(&caixa[t].fio, NULL, preparar, (void *)(intptr_t)t);
#endif
}
static double gasto;   // CPU do fio de desenho so na aplicacao
static double cpu(void) { struct timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void aplicar(int t) {
  char *j = caixa[t].txt;
#ifndef ANTIGO
  void *p = NULL;
#endif
  int descarta = !sorte(12), semMemoria = !sorte(12);
  if (!j) return;
#ifndef ANTIGO
  if (caixa[t].noAr) pthread_join(caixa[t].fio, NULL);
  p = caixa[t].pronto; caixa[t].pronto = NULL; caixa[t].noAr = 0;
  if (p && (descarta || semMemoria)) {   // ciclo jogado fora, ou o caminho antigo
    if (t == COLECOES) colfileiras_soltar(p);
    else if (t == BIBLIOTECA) contalib_soltar_biblioteca(p);
    else contalib_soltar_vistos(p);
    p = NULL;
  }
#endif
  (void)semMemoria;
  double t0 = cpu();
  if (!descarta) switch (t) {
    case COLECOES: {
      unsigned rev = col_revisao();
#ifndef ANTIGO
      if (p) n_(colfileiras_adotar(p, caixa[t].modo > 1, caixa[t].modo == 0)); else
#endif
      n_(caixa[t].modo == 0 ? colfileiras_receber_semente(j) : caixa[t].modo == 1 ? colfileiras_receber_cache(j) : colfileiras_receber(j));
      n_(rev != col_revisao());
      break; }
    case BIBLIOTECA:
#ifndef ANTIGO
      if (p) { n_(contalib_mantidos_prontos(p, j)); n_(contalib_adotar_biblioteca(p, j)); } else
#endif
      { n_(contalib_mantidos_contar(j)); n_(contalib_ler_biblioteca(j)); }
      break;
    default:
#ifndef ANTIGO
      if (p) n_(contalib_adotar_vistos(p)); else
#endif
      n_(contalib_ler_vistos(j));
  }
  gasto += cpu() - t0;
  free(j); caixa[t].txt = NULL;
}

static void retratoTudo(void) {
  retrato();
  n_(col_bases_revisao()); n_(col_tem_conta()); n_(col_conta_fresca()); n_(col_hash_estrutura()); n_(colfileiras_perfil_vazio());
  for (int i = 0; i < col_n(); i++) {
    const ColFolder *f = col_folder(i);
    s_(f->title); s_(f->group); s_(f->cover); s_(f->hero); s_(f->logo); s_(f->groupBackdrop); s_(f->focusGif); s_(f->detailHero);
    n_(f->editorial * 1000 + f->local * 100 + f->extra * 10 + f->hideTitle); n_(f->frames); n_(f->forma);
    for (int j = 0; j < f->nSources; j++) {
      const ColSource *s = &f->sources[j];
      s_(s->title); s_(s->type); s_(s->genre); s_(s->addonId); s_(s->prov); s_(s->tmdbTipo); s_(s->midia); s_(s->ordenar); s_(s->ordem); s_(s->filtros);
      n_(s->tmdbId); n_(s->traktLista);
    }
    // Quem guardou o endereco e le alem da pasta tem de achar zeros.
    if (i == col_n() - 1) n_(f->sources[f->nSources].title[0]);
  }
  n_(catordem_revisao()); n_(catordem_tem_ordem()); n_(catordem_tem_ocultar_nao_lancados() * 2 + catordem_ocultar_nao_lancados());
  for (int i = 0; i < catordem_n(); i++) { s_(catordem_chave(i)); n_(catordem_oculta(catordem_chave(i), "")); }
  n_(contalib_n()); n_(contalib_tem_conta());
  for (int i = 0; i < contalib_n(); i++) {
    const ContaLibItem *c = contalib_item(i);
    s_(c->id); s_(c->tipo); s_(c->titulo); s_(c->poster); s_(c->backdrop); s_(c->meta); s_(c->genero); n_((long)(c->addedMs % 1000000007)); n_(c->nota);
  }
  n_(contalib_n_vistos()); n_(contalib_vistos_revisao());
  for (int i = 0; i < contalib_n_vistos(); i++) {
    const ContaVisto *v = contalib_visto(i);
    s_(v->id); s_(v->tipo); n_(v->temporada * 1000 + v->episodio); n_((long)(v->vistoMs % 1000000007));
  }
}

int main(void) {
  char dir[] = "/tmp/nv-conta-preparar.XXXXXX", arq[96];
  const char *s = getenv("NV_SEMENTE"), *v = getenv("NV_PASSOS");
  int passos = v ? atoi(v) : 1500;
  if (s) semente = (unsigned)atoi(s);
  // O pacote com pastas de mesmo id: o casamento de arte entra na conta.
  if (!mkdtemp(dir)) return 2;
  snprintf(arq, sizeof arq, "%s/collections.json", dir);
  { FILE *f = fopen(arq, "w");
    fprintf(f, "{\"groups\":[{\"title\":\"Pacote\",\"id\":\"g\",\"folders\":[");
    for (int i = 0; i < 24; i++) fprintf(f, "%s{\"id\":\"p%d\",\"title\":\"Local %d\",\"cover\":\"https://l/%d.jpg\",\"hero\":\"https://l/h%d.jpg\",\"frames\":%d,"
      "\"sources\":[{\"title\":\"a\",\"base\":\"https://a1.example/chave\",\"type\":\"movie\",\"catId\":\"k%d\"}]}", i ? "," : "", i * 2, i, i, i, i % 3 ? 0 : 12, i);
    fprintf(f, "]}]}"); fclose(f); }
  fil_definir_perfil(perfil);
  refazerLista(perfil);
  int comPacote = s ? sorte(2) : 1;
  if (comPacote) col_carregar(dir);
  for (int i = 0; i < passos; i++) {
    for (int t = 0; t < TIPOS; t++) if (!sorte(2)) chegou(t);
    for (int j = sorte(4); j > 0; j--) passo(5 + sorte(27));   // de 5 em diante: tudo menos receber
    if (!sorte(9)) { contalib_esquecer(); s_("esqueceu"); }
    if (!sorte(9)) ingles = !ingles;
    if (!sorte(3)) {                       // a ordem, muitas vezes a mesma de novo
      static char ordem[16 << 10];
      if (!ordem[0] || !sorte(3)) {
        snprintf(ordem, sizeof ordem, "%s", ordemConta());
        if (sorte(2)) snprintf(strrchr(ordem, '}'), 64, ",\"hide_unreleased_content\":%s}", sorte(2) ? "true" : "false");
        if (!sorte(9)) snprintf(ordem, sizeof ordem, "[]");
      }
      n_(catordem_ler(ordem));
    }
    if (!sorte(3)) pendentes = (unsigned)sorte(65536) * (unsigned)sorte(65536);
    if (!sorte(25)) col_arte_conta(sorte(2));
    for (int t = 0; t < TIPOS; t++) if (!sorte(3)) aplicar(t);
    if (sorte(3)) colfileiras_sincronizar();
    retratoTudo();
  }
  for (int t = 0; t < TIPOS; t++) { aplicar(t); free(caixa[t].ultimo); }
  retratoTudo();
  remove(arq); rmdir(dir);
  free(corpo); contalib_esquecer();
  if (getenv("NV_OURO") || s) { fprintf(stderr, "OURO 0x%016llx  aplicar=%.0f ms\n", (unsigned long long)soma, gasto); return 0; }
  if (soma != OURO) { fprintf(stderr, "FALHOU: soma 0x%016llx\n", (unsigned long long)soma); return 1; }
  fprintf(stderr, "ok: %d passos sorteados dao o mesmo resultado de antes da mudanca\n", passos);
  return 0;
}
