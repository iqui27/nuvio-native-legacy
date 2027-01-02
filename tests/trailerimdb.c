// Resolve o trailer de um titulo pelo caminho REAL do src (GraphQL do IMDb,
// escolha por definicao, validade pela assinatura), com a rede TROCADA por um
// duble de link: respostas sinteticas, nenhum byte sai do processo. A fixture
// reproduz a recusa atual do CloudFront: sem x-imdb-client-name ela devolve
// 403; o nome precisa ser o proprio app, nunca o cliente web de terceiros.
#include "../src/trailerimdb.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
static char dirTeste[512];
char *dados_caminho(char *dst, unsigned tam, const char *nome) {
  if (!dirTeste[0] || !dst || !nome) return NULL;
  snprintf(dst, tam, "%s/%s", dirTeste, nome);
  return dst;
}
void dados_marcar_sujo(int leve) { (void)leve; }
const char *dados_dir(void) { return dirTeste[0] ? dirTeste : NULL; }
void tex_orcamento_info(int *mb, long *memTotal, int *fixo, int *slots) { (void)mb; (void)fixo; (void)slots; if (memTotal) *memTotal = 0; }
int qualidade = 0;
int ajustes_trailer_qualidade(void) { return qualidade; }
int memlog_android_fraco(void) { return 0; }

// --- TRANSPORTE DUBLE ------------------------------------------------------
// O corpo e o formato GraphQL medido (node.name.value + playbackURLs[]), com
// URLs sinteticas: ".mp4" e "Expires=" bem no futuro para o filtro de
// validade. Nenhuma delas e pedida — um fetch de midia cairia em rede real,
// que nao existe neste teste.
enum { MODO_SUCESSO, MODO_AUSENTE, MODO_HTTP403, MODO_TRANSPORTE, MODO_ERR_GRAPHQL, MODO_INCOMPLETO, MODO_ILEGIVEL, MODO_SEM_TITULO, MODO_SEM_PLAYBACK, MODO_PLAYBACK_INCOMPLETO };
static int modo = MODO_SUCESSO;
static int fora = 0, clienteAusente = 0, clienteTerceiro = 0, pedidos = 0;
static char corpoFixture[3000];

static char *fixtureImdb(void) {
  long exp = (long)time(NULL) + 86400;
  snprintf(corpoFixture, sizeof corpoFixture,
    "{\"data\":{\"title\":{\"primaryVideos\":{\"edges\":[{"
    "\"node\":{\"name\":{\"value\":\"Fixture Trailer\"},"
    "\"playbackURLs\":["
    "{\"url\":\"http://127.0.0.1:9/imdb/1080p/v.mp4?Expires=%ld&sig=x\",\"videoMimeType\":\"MP4\",\"videoDefinition\":\"DEF_1080p\"},"
    "{\"url\":\"http://127.0.0.1:9/imdb/720p/v.mp4?Expires=%ld&sig=x\",\"videoMimeType\":\"MP4\",\"videoDefinition\":\"DEF_720p\"},"
    "{\"url\":\"http://127.0.0.1:9/imdb/480p/v.mp4?Expires=%ld&sig=x\",\"videoMimeType\":\"MP4\",\"videoDefinition\":\"DEF_480p\"},"
    "{\"url\":\"http://127.0.0.1:9/imdb/hls/master.m3u8\",\"videoMimeType\":\"HLS\",\"videoDefinition\":\"DEF_AUTO\"}"
    "]}}]}}}}", exp, exp, exp);
  return corpoFixture;
}

static char *fixtureVazio(void) {
  snprintf(corpoFixture, sizeof corpoFixture,
    "{\"data\":{\"title\":{\"primaryVideos\":{\"edges\":[]}}}}");
  return corpoFixture;
}

static char *fixtureErroGraphql(void) {
  snprintf(corpoFixture, sizeof corpoFixture,
    "{\"errors\":[{\"message\":\"fixture logical error\"}],\"data\":null}");
  return corpoFixture;
}

static char *fixtureIncompleto(void) {
  snprintf(corpoFixture, sizeof corpoFixture,
    "{\"data\":{\"title\":{\"primaryVideos\":{\"edges\":[");
  return corpoFixture;
}

static char *fixtureIlegivel(void) {
  snprintf(corpoFixture, sizeof corpoFixture, "isto nao e json");
  return corpoFixture;
}

static char *fixtureSemTitulo(void) {
  snprintf(corpoFixture, sizeof corpoFixture,
    "{\"data\":{\"title\":null}}");
  return corpoFixture;
}

static char *fixtureSemPlayback(void) {
  snprintf(corpoFixture, sizeof corpoFixture,
    "{\"data\":{\"title\":{\"primaryVideos\":{\"edges\":[{\"node\":{\"name\":{\"value\":\"Fixture\"}}}]}}}}");
  return corpoFixture;
}

static char *fixturePlaybackIncompleto(void) {
  snprintf(corpoFixture, sizeof corpoFixture,
    "{\"data\":{\"title\":{\"primaryVideos\":{\"edges\":[{\"node\":{\"playbackURLs\":[{\"url\":\"http://127.0.0.1:9/v.mp4\",\"videoMimeType\":\"MP4\"}]}}]}}}}");
  return corpoFixture;
}

static int modoPorNome(const char *nome) {
  if (!nome) return MODO_SUCESSO;
  if (!strcmp(nome, "ausente")) return MODO_AUSENTE;
  if (!strcmp(nome, "http403")) return MODO_HTTP403;
  if (!strcmp(nome, "transporte")) return MODO_TRANSPORTE;
  if (!strcmp(nome, "erro-graphql")) return MODO_ERR_GRAPHQL;
  if (!strcmp(nome, "incompleto")) return MODO_INCOMPLETO;
  if (!strcmp(nome, "ilegivel")) return MODO_ILEGIVEL;
  if (!strcmp(nome, "sem-titulo")) return MODO_SEM_TITULO;
  if (!strcmp(nome, "sem-playback")) return MODO_SEM_PLAYBACK;
  if (!strcmp(nome, "playback-incompleto")) return MODO_PLAYBACK_INCOMPLETO;
  return MODO_SUCESSO;
}

static int modoInvalido(int m) {
  return m == MODO_HTTP403 || m == MODO_TRANSPORTE || m == MODO_ERR_GRAPHQL ||
         m == MODO_INCOMPLETO || m == MODO_ILEGIVEL || m == MODO_SEM_TITULO ||
         m == MODO_SEM_PLAYBACK || m == MODO_PLAYBACK_INCOMPLETO;
}

char *rede_baixar_st(const char *u, int t, const char *const *c, int *status) {
  int i;
  (void)t;
  if (status) *status = 0;
  if (!u || !strstr(u, "api.graphql.imdb.com")) {
    fora++;
    printf("FALHOU: pedido fora da fixture: %.200s\n", u ? u : "(nula)");
    return NULL;
  }
  { int nomeNuvio = 0, nomeTerceiro = 0;
    for (i = 0; c && c[i]; i++)
      if (!strncasecmp(c[i], "x-imdb-client-name:", 19)) {
        if (!strcasecmp(c[i], "x-imdb-client-name: nuvio")) nomeNuvio = 1;
        else nomeTerceiro = 1;
      }
    if (!nomeNuvio) clienteAusente++;
    if (nomeTerceiro) clienteTerceiro++;
    if (!nomeNuvio || nomeTerceiro) {
      if (status) *status = 403;
      return strdup("fixture http error");
    } }
  pedidos++;
  if (modo == MODO_TRANSPORTE) return NULL;
  if (modo == MODO_HTTP403) {
    if (status) *status = 403;
    return strdup("fixture http error");
  }
  if (status) *status = 200;
  if (modo == MODO_AUSENTE) return strdup(fixtureVazio());
  if (modo == MODO_ERR_GRAPHQL) return strdup(fixtureErroGraphql());
  if (modo == MODO_INCOMPLETO) return strdup(fixtureIncompleto());
  if (modo == MODO_ILEGIVEL) return strdup(fixtureIlegivel());
  if (modo == MODO_SEM_TITULO) return strdup(fixtureSemTitulo());
  if (modo == MODO_SEM_PLAYBACK) return strdup(fixtureSemPlayback());
  if (modo == MODO_PLAYBACK_INCOMPLETO) return strdup(fixturePlaybackIncompleto());
  return strdup(fixtureImdb());
}
// ---------------------------------------------------------------------------

static int esperar(const char *id) {
  int i;
  for (i = 0; i < 200 && !trailerimdb_respondeu(id); i++) usleep(10000);
  return trailerimdb_respondeu(id);
}

static void navegaSemRepetir(const char *id, int esperado, const char *rotulo) {
  int i;
  for (i = 0; i < 6; i++) {
    trailerimdb_pedir(id);   // Home -> detalhe -> Home: so consulta cache/estado
    usleep(5000);
  }
  if (pedidos != esperado) {
    printf("FALHOU: %s repetiu pedido (%d != %d)\n", rotulo, pedidos, esperado);
    exit(1);
  }
  printf("ok  %s nao repete ao navegar\n", rotulo);
}

static void prepararDir(void) {
  const char *env = getenv("TRAILER_TEST_DIR");
  if (env && env[0]) {
    snprintf(dirTeste, sizeof dirTeste, "%s", env);
    mkdir(dirTeste, 0755);
    return;
  }
  { char molde[] = "/tmp/trailerimdbXXXXXX";
    if (!mkdtemp(molde)) { perror("mkdtemp"); exit(1); }
    snprintf(dirTeste, sizeof dirTeste, "%s", molde); }
}

static int executarUmaVez(void) {
  const char *id = getenv("TRAILER_TEST_ID");
  const char *u;
  modo = modoPorNome(getenv("TRAILER_TEST_MODE"));
  if (!id || !id[0]) id = "tt2020001";
  trailerimdb_pedir(id);
  if (!esperar(id)) { printf("FALHOU: oneshot sem resposta\n"); return 1; }
  u = trailerimdb_url(id, NULL);
  printf("ONESHOT id=%s modo=%s pedidos=%d url=%s\n", id,
         getenv("TRAILER_TEST_MODE") ? getenv("TRAILER_TEST_MODE") : "sucesso",
         pedidos, u ? "sim" : "nao");
  if (modoInvalido(modo) && u) { printf("FALHOU: resposta inconclusiva virou trailer\n"); return 1; }
  if (modo == MODO_AUSENTE && u) { printf("FALHOU: ausencia virou trailer\n"); return 1; }
  if (modo == MODO_SUCESSO && !u) { printf("FALHOU: sucesso sem trailer\n"); return 1; }
  return 0;
}

void rede_preparar(void);
int main(int argc, char **argv) {
  const char *id = argc > 1 ? argv[1] : "tt2012616";
  const char *idAusente = "tt2012617";
  const char *idErro = "tt2012618";
  const char *idTransporte = "tt2012619";
  const char *u, *nome = NULL;

  prepararDir();
  if (getenv("TRAILER_TEST_ONESHOT")) return executarUmaVez();

  // Sucesso 2xx: escolhe MP4, aplica o teto e navega sem pedir de novo.
  modo = MODO_SUCESSO; pedidos = 0;
  trailerimdb_pedir(id);
  if (!esperar(id)) { printf("FALHOU: sem resposta da fixture de sucesso\n"); return 1; }
  u = trailerimdb_url(id, &nome);
  if (!u) { printf("FALHOU: sem url para %s\n", id); return 1; }
  if (!strstr(u, ".mp4") || !strstr(u, "Expires=")) { printf("FALHOU: url estranha %s\n", u); return 1; }
  printf("ok  sucesso %s -> \"%s\" %.70s...\n", id, nome ? nome : "", u);
  qualidade = 720;
  { const char *u7 = trailerimdb_url(id, NULL);
    if (!u7 || (strstr(u, "1080p") && strstr(u7, "1080p"))) { printf("FALHOU: teto 720 devolveu %s\n", u7 ? u7 : "nada"); return 1; }
    printf("ok  teto 720p -> %.70s...\n", u7); }
  qualidade = 0;
  navegaSemRepetir(id, 1, "sucesso");

  // Ausencia externa real: 2xx sem videos. Nao oferece trailer e nao repete.
  modo = MODO_AUSENTE; pedidos = 0;
  trailerimdb_pedir(idAusente);
  if (!esperar(idAusente)) { printf("FALHOU: sem resposta da fixture vazia\n"); return 1; }
  if (trailerimdb_url(idAusente, NULL)) { printf("FALHOU: fixture vazia virou trailer\n"); return 1; }
  printf("ok  ausencia 2xx fica sem trailer\n");
  navegaSemRepetir(idAusente, 1, "ausencia");

  // Recusa HTTP: nao oferece trailer, nao vira ausencia permanente e nao
  // repete na navegacao imediata. Com a espera de teste de 2 s, a tentativa
  // posterior volta a acontecer — prova de que nao foi cacheada como ausencia.
  modo = MODO_HTTP403; pedidos = 0;
  trailerimdb_pedir(idErro);
  if (!esperar(idErro)) { printf("FALHOU: sem resposta da fixture 403\n"); return 1; }
  if (trailerimdb_url(idErro, NULL)) { printf("FALHOU: HTTP 403 virou trailer\n"); return 1; }
  printf("ok  erro HTTP 403 fica sem trailer e fora do cache de ausencia\n");
  navegaSemRepetir(idErro, 1, "erro HTTP");
  usleep(2200000);
  modo = MODO_SUCESSO;
  trailerimdb_pedir(idErro);
  if (!esperar(idErro) || !trailerimdb_url(idErro, NULL) || pedidos != 2) {
    printf("FALHOU: erro HTTP ficou guardado como ausencia (pedidos=%d)\n", pedidos);
    return 1;
  }
  printf("ok  erro HTTP permite nova tentativa depois da espera\n");

  // Falha de transporte: mesmo comportamento de navegacao sem repeticao.
  modo = MODO_TRANSPORTE; pedidos = 0;
  trailerimdb_pedir(idTransporte);
  if (!esperar(idTransporte)) { printf("FALHOU: sem retorno da fixture de transporte\n"); return 1; }
  if (trailerimdb_url(idTransporte, NULL)) { printf("FALHOU: falha de transporte virou trailer\n"); return 1; }
  printf("ok  transporte falho fica sem trailer\n");
  navegaSemRepetir(idTransporte, 1, "transporte");

  if (clienteAusente) { printf("FALHOU: consulta sem x-imdb-client-name: nuvio (%d)\n", clienteAusente); return 1; }
  if (clienteTerceiro) { printf("FALHOU: consulta identificou cliente web de terceiros (%d)\n", clienteTerceiro); return 1; }
  if (fora) { printf("FALHOU: %d pedido(s) fora da fixture\n", fora); return 1; }
  printf("trailerimdb: tudo ok\n");
  return 0;
}
