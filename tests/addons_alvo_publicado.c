// R4 (Astra, SN04 temporal e sincronizacao): addons_alvo_atual devolve id, tipo
// e motivo do MESMO resultado ja publicado. addons.c REAL, com o worker real de
// addons_buscar e a rede trocada por um duble com barreira: a resposta so sai
// quando o teste solta. O fio publica `resumo` e `alvoId` antes do
// atomic_store de `estado`; a UI so le depois do join (addons_estado) e com
// addons_ocupado() == 0.
//   - nada sai com a busca no ar (a publicada anterior foi substituida);
//   - terminada e ainda nao colhida, a leitura colhe e devolve o par certo;
//   - B substituida por A em andamento: so A e publicada, nunca B;
//   - serie "tmdb:4321:1:2"/"show" publicada depois: identidade e motivo dela.
#define rede_baixar_st fixture_download_st
#define rede_baixar fixture_download
#define NV_TEST_REDE_PEDIR_OVERLAY 1
#define NV_TEST_REDE_BAIXAR_ST_OVERLAY 1
#define NV_TEST_REDE_BAIXAR_MEDIDO_OVERLAY 1
#define main addonslista_fixture_main
#include "addonslista.c"
#undef main
#undef rede_baixar
#undef rede_baixar_st
char *rede_baixar(const char *url, int seconds);
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *status);
#include "rede.h"
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  memset(r, 0, sizeof *r);
  r->corpo = rede_baixar(p->url, (int)(p->prazo_ms / 1000u));
  r->n_corpo = r->corpo ? strlen(r->corpo) : 0;
  r->status = r->corpo ? 200 : 0;
  r->erro = r->corpo ? REDE_OK : REDE_TRANSPORTE;
  return 0;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); r->corpo = NULL; }
char *rede_baixar_medido(const char *url, int seconds, const char *const *headers, RedeMedida *m) {
  int st = 0; char *r = rede_baixar_st(url, seconds, headers, &st);
  *m = (RedeMedida){ .status = st };
  return r;
}
#include "../src/addons.c"
#include <assert.h>
#include "farolacao_addon.h"
#include "ilhaacao.h"

char *dados_ler(const char *nome) { (void)nome; return NULL; }
void debrid_contexto_capturar(DebridContexto *k) { if (k) memset(k, 0, sizeof *k); }
void debrid_contexto_entrar(const DebridContexto *k) { (void)k; }
void debrid_contexto_sair(void) {}
int stream_fonte_disponivel(const Stream *f) { return f && f->url[0]; }
int player_carregando(void) { return 0; }
int dados_gravar(const char *nome, const char *conteudo) { (void)nome; (void)conteudo; return 1; }
void fontecache_encerrar(void) {}
void fontecache_abrir_sessao(void) {}
void farol_registrar_acao(int acao) { (void)acao; }
void farol_registrar_resultado(int acao, int ok) { (void)acao; (void)ok; }
void ilhaacao_feita(const IlhaAcao *a) { (void)a; }
char *desc_manifesto_cache_obter(const char *url, unsigned versao) { (void)url; (void)versao; return NULL; }
void desc_manifesto_cache_guardar(const char *url, unsigned versao, const char *json) { (void)url; (void)versao; (void)json; }
char *rede_baixar_trecho_st(const char *url, int segundos, long long ini, long long fim,
                            long *tam, int *status, int *erro,
                            char *final, unsigned tamFinal) {
  (void)url; (void)segundos; (void)ini; (void)fim; (void)final; (void)tamFinal;
  if (tam) *tam = 0;
  if (status) *status = 0;
  if (erro) *erro = 0;
  return NULL;
}

// A rede: o pedido de stream so volta quando `soltar` sobe; o add-on responde
// {"streams":[]} (a obra nao existe nele).
static _Atomic int soltar, noAr;
static char *rede_resposta(const char *url) {
  if (strstr(url, "/manifest.json"))
    return strdup("{\"resources\":[{\"name\":\"stream\",\"types\":[\"movie\",\"series\"],\"idPrefixes\":[\"tt\",\"tmdb\"]}]}");
  atomic_fetch_add(&noAr, 1);
  for (int k = 0; k < 8000 && !atomic_load(&soltar); k++) usleep(1000);
  return strdup("{\"streams\":[]}");
}
char *rede_baixar(const char *url, int seconds) { (void)seconds; return rede_resposta(url); }
char *rede_baixar_medido_controle(const char *url, int segundos, const char *const *cabecalhos,
                                  const RedeControle *controle, RedeMedida *medida) {
  (void)segundos; (void)cabecalhos; (void)controle;
  memset(medida, 0, sizeof *medida);
  medida->status = 200;
  return rede_resposta(url);
}
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *status) {
  (void)seconds; (void)headers;
  *status = 200;
  return rede_resposta(url);
}

static void lista(void) {
  AddonRemoto a;
  memset(&a, 0, sizeof a);
  snprintf(a.nome, sizeof a.nome, "Add-on Vazio");
  snprintf(a.url, sizeof a.url, "https://host0.test/manifest.json");
  a.ativo = 1;
  assert(addons_definir_lista(&a, 1));
  addons_manifesto_lido(0, "{\"resources\":[{\"name\":\"stream\",\"types\":[\"movie\",\"series\"],\"idPrefixes\":[\"tt\",\"tmdb\"]}]}");
}

static void esperar_no_ar(int n) {
  for (int k = 0; k < 5000 && atomic_load(&noAr) < n; k++) usleep(1000);
  assert(atomic_load(&noAr) >= n);
}
// O fio terminou (fioTerminou) mas a UI ainda nao colheu: addons_ocupado segue 1.
static void esperar_fio_terminado(void) {
  for (int k = 0; k < 5000 && !atomic_load_explicit(&fioTerminou, memory_order_acquire); k++) usleep(1000);
  assert(atomic_load_explicit(&fioTerminou, memory_order_acquire));
}
static void r4_drenar(void) {
  for (int k = 0; k < 5000 && addons_estado() == ADD_BUSCANDO; k++) usleep(1000);
  assert(!addons_ocupado());
}

static void r4_conferir(const char *rotulo, const char *id, const char *tipo) {
  char i[64] = "?", t[16] = "?", m[160] = "?";
  assert(addons_alvo_atual(i, sizeof i, t, sizeof t, m, sizeof m) == 1);
  printf("  %s: %s/%s \"%s\"\n", rotulo, i, t, m);
  assert(!strcmp(i, id) && !strcmp(t, tipo));
  assert(strstr(m, "não tem este título"));
}
static void r4_ausente(const char *rotulo) {
  char i[64], t[16], m[160];
  printf("  %s: sem resultado publicado\n", rotulo);
  assert(addons_alvo_atual(i, sizeof i, t, sizeof t, m, sizeof m) == 0);
}

int main(void) {
  lista();

  // 1. B publicada: a leitura devolve B com o motivo da busca de B.
  atomic_store(&soltar, 0); atomic_store(&noAr, 0);
  addons_buscar("tt6100004", "movie");
  esperar_no_ar(1);
  r4_ausente("B no ar");
  atomic_store(&soltar, 1);
  esperar_fio_terminado();
  assert(addons_ocupado());                    // terminou mas ninguem colheu ainda
  r4_conferir("B terminada, nao colhida (a leitura colhe)", "tt6100004", "movie");
  assert(!addons_ocupado());

  // 2. A pedida com B ja publicada: com A no ar a de B foi substituida.
  atomic_store(&soltar, 0); atomic_store(&noAr, 0);
  addons_buscar("tt6100003", "movie");
  esperar_no_ar(1);
  r4_ausente("A no ar, B substituida");
  atomic_store(&soltar, 1);
  r4_drenar();
  r4_conferir("A concluida", "tt6100003", "movie");

  // 3. B em andamento substituida por A: so A e publicada, nunca B.
  atomic_store(&soltar, 0); atomic_store(&noAr, 0);
  addons_buscar("tt6100004", "movie");
  esperar_no_ar(1);
  addons_buscar("tt6100003", "movie");
  r4_ausente("B no ar, A pedida por cima");
  atomic_store(&soltar, 1);
  r4_drenar();
  for (int k = 0; k < 5000 && addons_estado() != ADD_VAZIO; k++) usleep(1000);
  r4_drenar();
  r4_conferir("A concluiu por cima de B", "tt6100003", "movie");

  // 4. Serie B publicada depois: identidade e motivo dela.
  atomic_store(&soltar, 0); atomic_store(&noAr, 0);
  addons_buscar("tt6100005:1:2", "series");
  esperar_no_ar(1);
  r4_ausente("serie B no ar");
  atomic_store(&soltar, 1);
  r4_drenar();
  r4_conferir("serie B publicada", "tt6100005:1:2", "series");

  // 5. Leitura concorrente com o worker terminando: nada e lido ate o join
  //    (addons_estado dentro da leitura); depois e sempre o par de B.
  atomic_store(&soltar, 0); atomic_store(&noAr, 0);
  addons_buscar("tt6100004", "movie");
  esperar_no_ar(1);
  atomic_store(&soltar, 1);
  {
    char i[64], t[16], m[160];
    int k, lido = 0;
    for (k = 0; k < 20000 && !lido; k++) {
      lido = addons_alvo_atual(i, sizeof i, t, sizeof t, m, sizeof m);
      if (!lido) usleep(100);
    }
    assert(lido && !strcmp(i, "tt6100004") && !strcmp(t, "movie") && strstr(m, "não tem este título"));
    printf("  leitura concorrente: %s/%s apos %d tentativas\n", i, t, k);
  }

  addons_encerrar();
  puts("addons_alvo_publicado: PASSA");
  return 0;
}
