#include <stdint.h>
static uint64_t identidadeTeste = 1;
uint64_t perfis_identidade_geracao(void) { return identidadeTeste; }
static int consentimentoTeste = 1, perfilTeste = 1;
int ajustes_intro_envio(void) { return consentimentoTeste; }
int perfis_ativo(void) { return perfilTeste; }

// #494: exercita intro_contrib_registrar de verdade (o codigo do player):
// grava a linha do pulo com o tipo recebido do marcador, recusa janela
// invalida (o bug do fim-como-inicio) e gira o arquivo no teto de tamanho.
// intro.c inteiro vem incluso; as dependencias que o registrador nao usa
// viram stubs (mesmo padrao de tests/intro.c).
#include "../src/intro.c"
#include "../src/rede.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

char *dados_caminho(char *d, unsigned n, const char *name) {
  snprintf(d, n, "%s/%s", getenv("NUVIO_DADOS"), name);
  return d;
}
double video_creditos(void) { return 0.0; }  // stub forte: capmkv declara fraco e o linker macOS nao zera
const char *dados_dir(void) { return getenv("NUVIO_DADOS"); }
void dados_fs_travar(void) {}
void dados_fs_liberar(void) {}
void dados_marcar_sujo(int leve) { (void)leve; }
static void caminhoDados(char *d, size_t n, const char *name) {
  snprintf(d, n, "%s/%s", getenv("NUVIO_DADOS"), name);
}
static int dadosFalha;
int dados_gravar(const char *nome, const char *conteudo) {
  char path[256]; FILE *f;
  if (dadosFalha) return 0;
  caminhoDados(path, sizeof path, nome);
  f = fopen(path, "w");
  if (!f) return 0;
  fputs(conteudo ? conteudo : "", f);
  fclose(f);
  return 1;
}
char *dados_ler(const char *nome) {
  char path[256]; FILE *f; long n; char *buf;
  caminhoDados(path, sizeof path, nome);
  f = fopen(path, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  buf = malloc((size_t)n + 1);
  assert(buf);
  assert(fread(buf, 1, (size_t)n, f) == (size_t)n);
  buf[n] = 0;
  fclose(f);
  return buf;
}
int dados_apagar(const char *nome) {
  char path[256]; caminhoDados(path, sizeof path, nome); return remove(path) == 0;
}
void dados_uuid(char *dst, unsigned n) {
  static unsigned seq = 0;
  snprintf(dst, n, "123e4567-e89b-42d3-a456-%012x", seq++ & 0xffffff);
}

static char redeUrl[256], redeMetodo[16], redeCorpo[900], redeCab1[180], redeCab2[180];
static int redeStatus = 200, redeRet = 1;
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  memset(r, 0, sizeof *r);
  snprintf(redeUrl, sizeof redeUrl, "%s", p->url ? p->url : "");
  snprintf(redeMetodo, sizeof redeMetodo, "%s", p->metodo ? p->metodo : "GET");
  if (p->corpo && p->n_corpo < sizeof redeCorpo) {
    memcpy(redeCorpo, p->corpo, p->n_corpo);
    redeCorpo[p->n_corpo] = 0;
  } else redeCorpo[0] = 0;
  redeCab1[0] = redeCab2[0] = 0;
  if (p->cabecalhos && p->cabecalhos[0]) snprintf(redeCab1, sizeof redeCab1, "%s", p->cabecalhos[0]);
  if (p->cabecalhos && p->cabecalhos[1]) snprintf(redeCab2, sizeof redeCab2, "%s", p->cabecalhos[1]);
  r->status = redeStatus;
  r->erro = redeRet ? REDE_OK : REDE_TRANSPORTE;
  return redeRet;
}
void rede_resposta_limpar(RedeResposta *r) { (void)r; }
int mkvass_cabecalho(const char *url, unsigned char **buf, long *n) {
  (void)url; (void)buf; (void)n; return 0;
}
char *rede_baixar_trecho_st(const char *url, int s, long long ini, long long fim,
                           long *tam, int *status, int *erro, char *final, unsigned tamFinal) {
  (void)url; (void)s; (void)ini; (void)fim; (void)status; (void)erro; (void)final; (void)tamFinal;
  *tam = 0; return NULL;
}
char *rede_baixar_trecho(const char *url, int s, long ini, long fim, long *tam) {
  (void)url; (void)s; (void)ini; (void)fim; *tam = 0; return NULL;
}
const char *nuvem_simkl_cliente(void) { return ""; }

static FILE *abrir(char *path, size_t n, const char *dir) {
  snprintf(path, n, "%s/skip-contrib-local.jsonl", dir);
  return fopen(path, "r");
}

typedef struct {
  char url[220], auth[140], corpo[900];
} PostCapt;
static PostCapt posts[24];
static int nPosts, postTransporte = 1, postStatusSeq[24], nStatusSeq;
static pthread_mutex_t postsTrava = PTHREAD_MUTEX_INITIALIZER;
static char *filaDurantePost;
static int postFalso(const char *url, const char *auth, const char *corpo,
                     int *status, int *retryAfter) {
  int ix, ret;
  pthread_mutex_lock(&postsTrava);
  ix = nPosts < 24 ? nPosts++ : 23;
  snprintf(posts[ix].url, sizeof posts[ix].url, "%s", url ? url : "");
  snprintf(posts[ix].auth, sizeof posts[ix].auth, "%s", auth ? auth : "");
  snprintf(posts[ix].corpo, sizeof posts[ix].corpo, "%s", corpo ? corpo : "");
  if (strstr(url, "/vote/")) {
    free(filaDurantePost);
    filaDurantePost = dados_ler("skip-voto-fila.jsonl");
  }
  ret = postTransporte;
  *status = ix < nStatusSeq ? postStatusSeq[ix] : 201;
  *retryAfter = 0;
  pthread_mutex_unlock(&postsTrava);
  return ret;
}
static int filaN(void) {
  int n;
  pthread_mutex_lock(&icqTrava);
  n = nIcq;
  pthread_mutex_unlock(&icqTrava);
  return n;
}
static int postsN(void) {
  int n;
  pthread_mutex_lock(&postsTrava);
  n = nPosts;
  pthread_mutex_unlock(&postsTrava);
  return n;
}
static int votosN(void) {
  int n;
  pthread_mutex_lock(&ivqTrava);
  n = nIvq;
  pthread_mutex_unlock(&ivqTrava);
  return n;
}
static int votoWorkerParado(void) {
  int parado;
  pthread_mutex_lock(&ivqTrava);
  parado = !ivqFio;
  pthread_mutex_unlock(&ivqTrava);
  return parado;
}
static int votosFeitosN(void) {
  int n = 0;
  pthread_mutex_lock(&ivqTrava);
  for (int i = 0; i < nIvq; i++) n += ivq[i].feito != 0;
  pthread_mutex_unlock(&ivqTrava);
  return n;
}
static void votoAlvoTeste(IntroAlvoAni *a, const char *skipId) {
  memset(a, 0, sizeof *a);
  a->mal = 5114;
  a->episodio = 1;
  a->tipo = INTRO_ABERTURA;
  a->inicio = 10.0;
  a->fim = 90.0;
  a->fimPulo = 90.0;
  snprintf(a->skipId, sizeof a->skipId, "%s", skipId);
  snprintf(a->subtipo, sizeof a->subtipo, "op");
}
static void esperar(int (*cond)(void), int alvo, int voltas);
static pthread_mutex_t getTrava = PTHREAD_MUTEX_INITIALIZER;
static int votoGetTransporte = 1, votoGetStatus = 200, votoGets;
static char votoGetSkip[37], votoGetUrl[256];
static void votoConfigGet(const char *skipId, int transporte, int status) {
  pthread_mutex_lock(&getTrava);
  snprintf(votoGetSkip, sizeof votoGetSkip, "%s", skipId ? skipId : "");
  votoGetTransporte = transporte;
  votoGetStatus = status;
  pthread_mutex_unlock(&getTrava);
}
static int votoGetsN(void) {
  int n;
  pthread_mutex_lock(&getTrava);
  n = votoGets;
  pthread_mutex_unlock(&getTrava);
  return n;
}
static const char *sondaResposta;
static int buscaVotoFalsa(const char *url, char **corpo, int *status) {
  char skip[37];
  int transporte, st;
  pthread_mutex_lock(&getTrava);
  votoGets++;
  snprintf(votoGetUrl, sizeof votoGetUrl, "%s", url ? url : "");
  snprintf(skip, sizeof skip, "%s", votoGetSkip);
  transporte = votoGetTransporte;
  st = votoGetStatus;
  pthread_mutex_unlock(&getTrava);
  *corpo = NULL;
  if (!transporte) { *status = 0; return 0; }
  *status = st;
  if (st >= 200 && st <= 299) {
    char corpoTmp[600];
    // Sem o filtro do arquivo, vence outro corte, mais votado e >20 s maior.
    if (!strcmp(skip, "aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa") && !strstr(url, "episodeLength=1433"))
      strcpy(skip, "99999999-9999-9999-9999-999999999999");
    if (skip[0])
      snprintf(corpoTmp, sizeof corpoTmp,
        "{\"statusCode\":200,\"message\":\"ok\",\"found\":true,\"results\":[{\"interval\":{\"startTime\":10.0,\"endTime\":90.0},\"skipType\":\"op\",\"skipId\":\"%s\",\"episodeLength\":1440.0}]}",
        skip);
    else
      snprintf(corpoTmp, sizeof corpoTmp,
        "{\"statusCode\":200,\"message\":\"ok\",\"found\":false,\"results\":[]}");
    *corpo = strdup(sondaResposta ? sondaResposta : corpoTmp);
  }
  return *status;
}
static void votoFilaZerar(void) {
  esperar(votoWorkerParado, 1, 500);
  assert(votoWorkerParado());
  pthread_mutex_lock(&ivqTrava);
  nIvq = 0; ivqCarregada = 1; ivqFio = 1;
  ivqGravar();
  pthread_mutex_unlock(&ivqTrava);
}
static void votoFilaSoltar(void) {
  pthread_mutex_lock(&ivqTrava);
  ivqFio = 0;
  pthread_mutex_unlock(&ivqTrava);
  ivqIniciar();
}
static int votoReagendado(void) {
  pthread_mutex_lock(&ivqTrava);
  int reagendado = nIvq == 1 && !ivq[0].feito && ivq[0].proxima > time(NULL);
  pthread_mutex_unlock(&ivqTrava);
  return reagendado;
}
static void votoForcarAgora(void) {
  pthread_mutex_lock(&ivqTrava);
  for (int i = 0; i < nIvq; i++) if (!ivq[i].feito) ivq[i].proxima = time(NULL);
  ivqGravar();
  pthread_cond_signal(&ivqCond);
  pthread_mutex_unlock(&ivqTrava);
  intro_contrib_processar();
}
static void esperar(int (*cond)(void), int alvo, int voltas) {
  while (voltas-- > 0 && cond() != alvo) usleep(10000);
}
static int contem(const char *txt, const char *parte) { return txt && strstr(txt, parte) != NULL; }

int main(void) {
  char dir[160], path[256], line[512];
  FILE *f;
  struct stat st;

  snprintf(dir, sizeof dir, "%s/nuvio-contrib-XXXXXX",
           getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp");
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);

  // Pulo de resumo: o caller passa o tipo do marcador (INTRO_RESUMO), nunca o
  // fallback "abertura" de quando o botao nao esta visivel no automatico.
  intro_contrib_registrar("tt123", INTRO_RESUMO, 30000, 90000);
  f = abrir(path, sizeof path, dir);
  assert(f && fgets(line, sizeof line, f));
  assert(strstr(line, "\"tt123\"") && strstr(line, "\"tipo\":2") &&
         strstr(line, "\"ini\":30000") && strstr(line, "\"fim\":90000"));
  fclose(f);

  // A janela invertida do bug (ini = fim devolvido por intro_botao_visivel)
  // continua recusada — agora o caller nao a produz mais.
  { long antes = 0, depois = 0;
    stat(path, &st); antes = st.st_size;
    intro_contrib_registrar("tt123", INTRO_ABERTURA, 90000, 90000);
    intro_contrib_registrar("tt123", INTRO_ABERTURA, 95000, 90000);
    stat(path, &st); depois = st.st_size;
    assert(depois == antes); }

  // Teto de tamanho: um arquivo logo abaixo do limite gira ANTES de estoura-
  // lo — a linha que nao cabe cai inteira no diario novo, sem se perder.
  { long resto;
    assert(stat(path, &st) == 0);
    resto = (INTRO_CONTRIB_MAX - 1) - st.st_size;
    f = fopen(path, "a"); assert(f);
    while (resto-- > 0) fputc('.', f);
    fclose(f);
    assert(stat(path, &st) == 0 && st.st_size == INTRO_CONTRIB_MAX - 1); }
  intro_contrib_registrar("tt999", INTRO_ABERTURA, 1000, 2000);
  { char rot[300]; snprintf(rot, sizeof rot, "%s.1", path);
    assert(stat(rot, &st) == 0 && st.st_size <= INTRO_CONTRIB_MAX); // .1 dentro do teto
    assert(stat(path, &st) == 0 && st.st_size <= INTRO_CONTRIB_MAX); }
  f = fopen(path, "r"); assert(f && fgets(line, sizeof line, f));
  assert(strstr(line, "\"tt999\""));
  fclose(f);

  // Payload TheIntroDB: identidade IMDb/Cinemeta sem TMDB, milissegundos,
  // coordenadas de episodio e duracao dentro da faixa aceita.
  { IntroContribEnvio x;
    char corpo[900];
    memset(&x, 0, sizeof x);
    snprintf(x.imdb, sizeof x.imdb, "tt1234567");
    x.tipo = INTRO_ABERTURA;
    x.iniMs = 83000; x.fimMs = 173000; x.durMs = 1420000;
    x.imdbT = 1; x.imdbE = 2; x.episodio = 2;
    assert(introcontrib_payload_introdb(corpo, sizeof corpo, &x));
    assert(contem(corpo, "\"imdb_id\":\"tt1234567\""));
    assert(contem(corpo, "\"type\":\"tv\""));
    assert(contem(corpo, "\"segment\":\"intro\""));
    assert(contem(corpo, "\"season\":1"));
    assert(contem(corpo, "\"episode\":2"));
    assert(contem(corpo, "\"start_ms\":83000"));
    assert(contem(corpo, "\"end_ms\":173000"));
    assert(contem(corpo, "\"video_duration_ms\":1420000"));
    x.fimMs = x.iniMs + 4999;
    assert(!introcontrib_payload_introdb(corpo, sizeof corpo, &x));
    x.fimMs = x.iniMs + 5000;
    snprintf(x.imdb, sizeof x.imdb, "mal:5114");
    assert(!introcontrib_payload_introdb(corpo, sizeof corpo, &x));
    // v4 exige tt + 7-8 digitos; intro aceita no maximo 200 s.
    snprintf(x.imdb, sizeof x.imdb, "tt123");
    assert(!introcontrib_payload_introdb(corpo, sizeof corpo, &x));
    snprintf(x.imdb, sizeof x.imdb, "tt1234567");
    x.iniMs = 10000; x.fimMs = 210000;
    assert(introcontrib_payload_introdb(corpo, sizeof corpo, &x));
    x.fimMs = 210001;
    assert(!introcontrib_payload_introdb(corpo, sizeof corpo, &x));
  }
  // Com TMDB, a identidade preferida e tmdb_id e as coordenadas vao na
  // numeracao do provedor; creditos podem terminar em null.
  { IntroContribEnvio x;
    char corpo[900];
    memset(&x, 0, sizeof x);
    snprintf(x.imdb, sizeof x.imdb, "tt1234567");
    x.tmdb = 1399; x.temporada = 1; x.episodio = 3;
    x.tipo = INTRO_CREDITOS; x.iniMs = 1300000; x.fimMs = 0;
    assert(introcontrib_payload_introdb(corpo, sizeof corpo, &x));
    assert(contem(corpo, "\"tmdb_id\":1399"));
    assert(!contem(corpo, "imdb_id"));
    assert(contem(corpo, "\"end_ms\":null"));
    // Filme omite season/episode (o cliente v4 recusa ate null) e inicio zero
    // de intro vira null, a forma canonica de "comeca no zero".
    x.tipo = INTRO_ABERTURA; x.episodio = 0; x.iniMs = 0; x.fimMs = 90000;
    assert(introcontrib_payload_introdb(corpo, sizeof corpo, &x));
    assert(!contem(corpo, "\"season\""));
    assert(!contem(corpo, "\"episode\""));
    assert(contem(corpo, "\"start_ms\":null"));
  }
  // Payload AniSkip: tipo op/recap/ed, tempos em segundos e UUID obrigatorio.
  { IntroContribEnvio x;
    char corpo[900], sub[48];
    const char *tipo = NULL;
    memset(&x, 0, sizeof x);
    x.tipo = INTRO_ABERTURA; x.iniMs = 10000; x.fimMs = 90000; x.durMs = 1420000;
    introcontrib_aniskip_uuid(sub, sizeof sub);
    assert(introcontrib_payload_aniskip(corpo, sizeof corpo, &x, sub, &tipo));
    assert(tipo && !strcmp(tipo, "op"));
    assert(contem(corpo, "\"skipType\":\"op\""));
    assert(contem(corpo, "\"startTime\":10.000"));
    assert(contem(corpo, "\"endTime\":90.000"));
    assert(contem(corpo, "\"episodeLength\":1420.000"));
    assert(contem(corpo, "\"submitterId\":"));
    x.tipo = INTRO_PREVIA;
    assert(!introcontrib_payload_aniskip(corpo, sizeof corpo, &x, sub, &tipo));
    x.tipo = INTRO_ABERTURA;
    assert(!introcontrib_payload_aniskip(corpo, sizeof corpo, &x, "uuid-invalido", &tipo));
    // episodeLength e campo obrigatorio do POST v2: sem duracao confiavel,
    // nenhum corpo incompleto sai para a API.
    x.durMs = 0;
    assert(!introcontrib_payload_aniskip(corpo, sizeof corpo, &x, sub, &tipo));
  }
  // intro_contrib_pode antecipa a validacao dos dois destinos: sem duracao de
  // episodio nao ha AniSkip, e um trecho curto demais nao habilita TheIntroDB.
  { IntroContribEnvio x;
    memset(&x, 0, sizeof x);
    snprintf(x.imdb, sizeof x.imdb, "mal:5114");
    x.temporada = 1; x.episodio = 1; x.imdbT = 1; x.imdbE = 1;
    x.tipo = INTRO_ABERTURA; x.iniMs = 10000; x.fimMs = 90000;
    assert(!intro_contrib_pode(&x));
    x.durMs = 1420000;
    assert(intro_contrib_pode(&x));
    introcontrib_definir_introdb_local("teste-local");
    snprintf(x.imdb, sizeof x.imdb, "tt1234567");
    x.episodio = 2; x.imdbE = 2;
    x.fimMs = x.iniMs + 4999;
    assert(!intro_contrib_pode(&x));
    x.fimMs = x.iniMs + 5000;
    assert(intro_contrib_pode(&x));
    introcontrib_definir_introdb_local("");
  }

  // POST real monta JSON, Bearer, sem redirect e devolve status; aqui a rede e
  // a bancada, mas o pedido capturado e o contrato exato enviado ao transporte.
  { int st = 0, ra = 0;
    introcontrib_definir_postador(NULL);
    redeStatus = 202; redeRet = 1;
    assert(introcontrib_post_introdb("https://api.theintrodb.org/v4/submit", "teste-local", "{}", &st, &ra));
    assert(st == 202);
    assert(!strcmp(redeMetodo, "POST"));
    assert(!strcmp(redeUrl, "https://api.theintrodb.org/v4/submit"));
    assert(!strcmp(redeCab1, "Content-Type: application/json"));
    assert(!strcmp(redeCab2, "Authorization: Bearer teste-local"));
    assert(!strcmp(redeCorpo, "{}"));
    assert(introcontrib_post_aniskip(5114, 1, "{}", &st, &ra));
    assert(!strcmp(redeUrl, "https://api.aniskip.com/v2/skip-times/5114/1"));
    assert(!strcmp(redeCab1, "Content-Type: application/json"));
    assert(!redeCab2[0]);
    { char voto[64];
      assert(introcontrib_payload_aniskip_voto(voto, sizeof voto, INTRO_VOTO_NEGATIVO));
      assert(!strcmp(voto, "{\"voteType\":\"downvote\"}"));
      assert(!introcontrib_payload_aniskip_voto(voto, sizeof voto, 0));
    }
    assert(introcontrib_post_aniskip_voto("aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa",
                                          INTRO_VOTO_NEGATIVO, &st, &ra));
    assert(!strcmp(redeUrl, "https://api.aniskip.com/v2/skip-times/vote/aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa"));
    assert(!strcmp(redeCorpo, "{\"voteType\":\"downvote\"}"));
    assert(!strcmp(redeCab1, "Content-Type: application/json"));
    assert(!redeCab2[0]);
    assert(!introcontrib_post_aniskip_voto("uuid-invalido", INTRO_VOTO_NEGATIVO, &st, &ra));
  }

  // Fila real: anime com id mal: direto resolve sem conta nem chave e faz POST
  // ao AniSkip. O worker e assincrono; a bancada espera a fila esvaziar.
  introcontrib_carregar();
  introcontrib_definir_postador(postFalso);
  pthread_mutex_lock(&postsTrava);
  nPosts = 0; nStatusSeq = 0; postTransporte = 1;
  pthread_mutex_unlock(&postsTrava);
  { IntroContribEnvio x;
    memset(&x, 0, sizeof x);
    snprintf(x.imdb, sizeof x.imdb, "mal:5114");
    x.temporada = 1; x.episodio = 1; x.imdbT = 1; x.imdbE = 1;
    x.tipo = INTRO_ABERTURA; x.iniMs = 10000; x.fimMs = 90000; x.durMs = 1420000;
    assert(intro_contrib_enviar(&x));
    esperar(filaN, 0, 500);
    assert(filaN() == 0);
    assert(postsN() >= 1);
    pthread_mutex_lock(&postsTrava);
    assert(contem(posts[0].url, "https://api.aniskip.com/v2/skip-times/5114/1"));
    assert(!posts[0].auth[0]);
    assert(contem(posts[0].corpo, "\"skipType\":\"op\""));
    pthread_mutex_unlock(&postsTrava);
  }

  // TheIntroDB faz primeiro o dry-run /v4/map e so depois /v4/submit, ambos
  // com a chave configurada. 2xx no dry-run + 2xx no envio esvaziam a fila.
  introcontrib_definir_introdb_local("teste-local");
  pthread_mutex_lock(&postsTrava);
  nPosts = 0;
  postStatusSeq[0] = 200; postStatusSeq[1] = 201; nStatusSeq = 2;
  pthread_mutex_unlock(&postsTrava);
  { IntroContribEnvio x;
    memset(&x, 0, sizeof x);
    snprintf(x.imdb, sizeof x.imdb, "tt1234567");
    x.temporada = 1; x.episodio = 2; x.imdbT = 1; x.imdbE = 2;
    x.tipo = INTRO_ABERTURA; x.iniMs = 83000; x.fimMs = 173000; x.durMs = 1420000;
    assert(intro_contrib_enviar(&x));
    esperar(filaN, 0, 500);
    assert(filaN() == 0);
    assert(postsN() >= 2);
    pthread_mutex_lock(&postsTrava);
    assert(!strcmp(posts[0].url, "https://api.theintrodb.org/v4/map"));
    assert(!strcmp(posts[1].url, "https://api.theintrodb.org/v4/submit"));
    assert(!strcmp(posts[0].auth, "teste-local"));
    assert(!strcmp(posts[1].auth, "teste-local"));
    assert(!contem(posts[0].corpo, "start_ms"));
    assert(!contem(posts[0].corpo, "segment"));
    assert(contem(posts[0].corpo, "\"season\":1"));
    assert(contem(posts[1].corpo, "\"start_ms\":83000"));
    pthread_mutex_unlock(&postsTrava);
  }

  // Persistencia/offline: transporte fora mantem a entrada em skip-contrib-
  // fila.jsonl; recarregar como num arranque novo preserva destinos e tempos.
  pthread_mutex_lock(&postsTrava);
  nPosts = 0; nStatusSeq = 0; postTransporte = 0;
  pthread_mutex_unlock(&postsTrava);
  { IntroContribEnvio x;
    memset(&x, 0, sizeof x);
    snprintf(x.imdb, sizeof x.imdb, "tt7654321");
    x.temporada = 2; x.episodio = 4; x.imdbT = 2; x.imdbE = 4;
    x.tipo = INTRO_RESUMO; x.iniMs = 20000; x.fimMs = 60000; x.durMs = 1420000;
    assert(intro_contrib_enviar(&x));
    for (int i = 0; i < 300 && postsN() == 0; i++) usleep(10000);
    for (int i = 0; i < 300 && filaN() == 0; i++) usleep(10000);
    assert(postsN() >= 1);
    assert(filaN() == 1);
    assert(!intro_contrib_enviar(&x));  // duplicata da mesma janela nao entra
    pthread_mutex_lock(&icqTrava);
    nIcq = 0; icqCarregada = 0;
    icqCarregar();
    assert(nIcq == 1);
    assert(icq[0].p.iniMs == 20000 && icq[0].p.fimMs == 60000);
    assert(icq[0].destinos & ICQ_INTRODB);
    assert(icq[0].introdbFp[0]);
    pthread_mutex_unlock(&icqTrava);
    { char *filaTxt = dados_ler("skip-contrib-fila.jsonl");
      assert(filaTxt && strstr(filaTxt, "\"fp\":"));
      assert(filaTxt && !strstr(filaTxt, "teste-local"));
      free(filaTxt); }
    // Trocar a chave antes da retentativa nao pode reatribuir a contribuicao:
    // a entrada espera a credencial que existia quando foi confirmada.
    introcontrib_definir_introdb_local("outra-chave-local");
    pthread_mutex_lock(&icqTrava);
    icq[0].proxima = time(NULL);
    icqGravar();
    pthread_mutex_unlock(&icqTrava);
    pthread_mutex_lock(&postsTrava);
    { int antesPosts = nPosts;
      postTransporte = 1; postStatusSeq[0] = 200; postStatusSeq[1] = 201; nStatusSeq = 2;
      pthread_mutex_unlock(&postsTrava);
      icqIniciar();
      usleep(120000);
      pthread_mutex_lock(&postsTrava);
      assert(nPosts == antesPosts);
      pthread_mutex_unlock(&postsTrava);
      assert(filaN() == 1);
    }
    // Confirmar o mesmo marcador depois de trocar a chave nao e duplicata
    // inutil: a reconfirmacao explicita reatribui a entrada a chave nova.
    assert(intro_contrib_enviar(&x) == 1);
    esperar(filaN, 0, 500);
    assert(filaN() == 0);
    pthread_mutex_lock(&postsTrava);
    assert(nPosts >= 3);
    assert(!strcmp(posts[nPosts - 2].auth, "outra-chave-local"));
    assert(!strcmp(posts[nPosts - 1].auth, "outra-chave-local"));
    pthread_mutex_unlock(&postsTrava);
  }

  // Voto/correcao AniSkip: a fila persistente guarda o alvo confirmado. Uma
  // sonda GET idempotente segura a espera offline; depois que o POST mutavel
  // sai, transporte/5xx incerto NAO e repetido porque a API incrementa um
  // contador. 429 e a unica retentativa automatica do POST (o throttler corta
  // antes do handler). `ivqFio=1` e so a tranca da bancada para segurar a
  // largada antes de trocar consentimento/perfil.
  { IntroAlvoAni a;
    intro_definir_buscador(buscaVotoFalsa);
    consentimentoTeste = 1; perfilTeste = 1;

    // Persistencia, dedupe, espera offline sem POST e sucesso unico.
    votoFilaZerar();
    Pedido pedido = {.dur = 1432.6, .g = geracao};
    IntroTrecho trecho[1];
    CacheAni cache = {0};
    int falha;
    votoConfigGet("aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa", 1, 200);
    assert(pedirAniskipIds(&pedido, 5114, 1, trecho, 1, &falha, &cache) == 1);
    publicarRede(&pedido, trecho, 1, trecho, 0, &cache);
    assert(intro_capturar_aniskip(INTRO_ABERTURA, &a));
    assert(!strcmp(a.skipId, "aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa"));
    int getsBusca = votoGetsN();
    votoConfigGet(a.skipId, 0, 200);
    pthread_mutex_lock(&postsTrava);
    nPosts = 0; nStatusSeq = 0; postTransporte = 1;
    pthread_mutex_unlock(&postsTrava);
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 1);
    assert(votosN() == 1);
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 0);
    pthread_mutex_lock(&ivqTrava);
    nIvq = 0; ivqCarregada = 0;
    ivqCarregar();
    assert(nIvq == 1 && !ivq[0].feito && ivq[0].perfil == 1 &&
           !strcmp(ivq[0].alvo.skipId, a.skipId) && ivq[0].alvo.mal == 5114);
    pthread_mutex_unlock(&ivqTrava);
    votoFilaSoltar();
    esperar(votoGetsN, getsBusca + 1, 500);
    assert(votoGetsN() > getsBusca);
    assert(postsN() == 0 && votosN() == 1 && votosFeitosN() == 0);
    votoConfigGet(a.skipId, 1, 200);
    esperar(votoReagendado, 1, 100);
    assert(votoReagendado());
    votoForcarAgora();
    esperar(votosFeitosN, 1, 500);
    pthread_mutex_lock(&getTrava);
    assert(strstr(votoGetUrl, "episodeLength=1433"));
    pthread_mutex_unlock(&getTrava);
    assert(votosFeitosN() == 1);
    esperar(votoWorkerParado, 1, 500);
    assert(postsN() == 1);
    pthread_mutex_lock(&postsTrava);
    assert(!strcmp(posts[0].url, "https://api.aniskip.com/v2/skip-times/vote/aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa"));
    assert(!strcmp(posts[0].corpo, "{\"voteType\":\"downvote\"}"));
    assert(!posts[0].auth[0]);
    pthread_mutex_unlock(&postsTrava);
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 0);
    assert(postsN() == 1);

    // Sem gravar o bloqueio de replay, nem um GET positivo permite o POST.
    votoFilaZerar();
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 1);
    dadosFalha = 1;
    votoFilaSoltar();
    esperar(votoReagendado, 1, 100);
    assert(postsN() == 1 && votoReagendado());
    dadosFalha = 0;
    votoForcarAgora();
    esperar(votoWorkerParado, 1, 500);
    assert(votoWorkerParado() && postsN() == 2 && votosFeitosN() == 1);

    // Mesmo se o processo morrer dentro do POST, o arquivo ja bloqueia replay.
    assert(filaDurantePost);
    nIvq = 0; ivqCarregada = 0;
    assert(dados_gravar("skip-voto-fila.jsonl", filaDurantePost));
    ivqCarregar();
    assert(nIvq == 1 && ivq[0].feito);
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 0);

    // Uma copia pendente antiga nao pode reativar o recibo do mesmo UUID.
    char *recibo = dados_ler("skip-voto-fila.jsonl");
    ivq[0].feito = 0;
    assert(ivqGravar());
    char *pendente = dados_ler("skip-voto-fila.jsonl");
    char duplicado[1024];
    snprintf(duplicado, sizeof duplicado, "%s%s", pendente, recibo);
    free(pendente); free(recibo);
    assert(dados_gravar("skip-voto-fila.jsonl", duplicado));
    nIvq = 0; ivqCarregada = 0;
    ivqCarregar();
    assert(nIvq == 1 && ivq[0].feito);

    // Uma linha sem o estado de envio nao prova que o POST ainda e seguro.
    char *estado = strstr(duplicado, "feito");
    assert(estado);
    estado[0] = 'X';
    IVQEntrada corrompida;
    *strchr(duplicado, '\n') = 0;
    assert(!ivqLinha(duplicado, &corrompida));

    // Apenas results na raiz, com objetos identificaveis, autoriza uma decisao.
    sondaResposta = "{\"erro\":{\"results\":[]}}";
    assert(ivqSondaAniskip(&ivq[0]) == 0);
    sondaResposta = "{\"results\":[\"erro\"]}";
    assert(ivqSondaAniskip(&ivq[0]) == 0);
    sondaResposta = "{\"results\":[{}]}";
    assert(ivqSondaAniskip(&ivq[0]) == 0);
    sondaResposta = NULL;

    // Transporte incerto DEPOIS da sonda: um POST pode ter chegado. A fila
    // termina sem repetir; uma nova confirmacao manual seria outra decisao.
    votoFilaZerar();
    votoAlvoTeste(&a, "bbbbbbbb-bbbb-bbbb-bbbb-bbbbbbbbbbbb");
    votoConfigGet(a.skipId, 1, 200);
    pthread_mutex_lock(&postsTrava);
    nPosts = 0; nStatusSeq = 0; postTransporte = 0;
    pthread_mutex_unlock(&postsTrava);
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 1);
    votoFilaSoltar();
    esperar(postsN, 1, 500);
    esperar(votosN, 0, 500);
    assert(postsN() == 1 && votosN() == 0);
    votoForcarAgora();
    usleep(80000);
    assert(postsN() == 1);

    // Uma falha de transporte nao autentica um status residual 429.
    votoFilaZerar();
    postStatusSeq[0] = 429; nStatusSeq = 1; nPosts = 0;
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 1);
    votoFilaSoltar();
    esperar(votoWorkerParado, 1, 100);
    assert(votoWorkerParado() && postsN() == 1 && votosN() == 0);

    // 429 e seguro para tentar de novo: o VoteThrottlerGuard corta antes do
    // incremento. O segundo POST conclui e vira recibo local de dedupe.
    votoFilaZerar();
    votoAlvoTeste(&a, "cccccccc-cccc-cccc-cccc-cccccccccccc");
    votoConfigGet(a.skipId, 1, 200);
    pthread_mutex_lock(&postsTrava);
    nPosts = 0; postTransporte = 1;
    postStatusSeq[0] = 429; postStatusSeq[1] = 201; nStatusSeq = 2;
    pthread_mutex_unlock(&postsTrava);
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 1);
    votoFilaSoltar();
    esperar(postsN, 1, 500);
    esperar(votoReagendado, 1, 100);
    assert(votoReagendado());
    votoForcarAgora();
    esperar(votosFeitosN, 1, 500);
    assert(votosFeitosN() == 1);
    assert(postsN() == 2);
    esperar(votoWorkerParado, 1, 500);

    free(filaDurantePost);
    filaDurantePost = NULL;

    // Se a sonda mostra que o alvo saiu da lista publica, nada e enviado.
    votoFilaZerar();
    votoAlvoTeste(&a, "dddddddd-dddd-dddd-dddd-dddddddddddd");
    votoConfigGet("eeeeeeee-eeee-eeee-eeee-eeeeeeeeeeee", 1, 200);
    pthread_mutex_lock(&postsTrava);
    nPosts = 0; nStatusSeq = 0; postTransporte = 1;
    pthread_mutex_unlock(&postsTrava);
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 1);
    { int antesGets = votoGetsN();
      votoFilaSoltar();
      esperar(votoGetsN, antesGets + 1, 500);
      esperar(votosN, 0, 500);
      assert(votosN() == 0 && postsN() == 0);
    }

    // Consentimento revogado antes da largada: a entrada pendente e descartada
    // sem GET/POST. O recibo concluido permanece apenas para dedupe.
    votoFilaZerar();
    votoAlvoTeste(&a, "eeeeeeee-eeee-eeee-eeee-eeeeeeeeeeee");
    votoConfigGet(a.skipId, 1, 200);
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 1);
    consentimentoTeste = 0;
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 0);
    { int antesPosts = postsN(), antesGets = votoGetsN();
      votoFilaSoltar();
      esperar(votosN, 0, 500);
      assert(votosN() == 0);
      assert(postsN() == antesPosts && votoGetsN() == antesGets);
    }
    esperar(votoWorkerParado, 1, 500);

    // Troca de perfil antes da largada: tambem zero requests. O voto so poderia
    // sair no perfil local que confirmou; ao voltar, a confirmacao teria de ser nova.
    consentimentoTeste = 1; perfilTeste = 1;
    votoFilaZerar();
    votoAlvoTeste(&a, "ffffffff-ffff-ffff-ffff-ffffffffffff");
    votoConfigGet(a.skipId, 1, 200);
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 1);
    perfilTeste = 2;
    { int antesPosts = postsN(), antesGets = votoGetsN();
      votoFilaSoltar();
      esperar(votosN, 0, 500);
      assert(votosN() == 0);
      assert(postsN() == antesPosts && votoGetsN() == antesGets);
    }
    perfilTeste = 1;
    esperar(votoWorkerParado, 1, 500);

    // Sair e voltar ao mesmo indice antes da proxima tentativa tambem
    // muda a identidade da sessao, mesmo com o mesmo numero de perfil.
    votoFilaZerar();
    votoConfigGet(a.skipId, 1, 200);
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 1);
    identidadeTeste++;
    votoFilaSoltar();
    esperar(votoWorkerParado, 1, 500);
    assert(votoWorkerParado() && votosN() == 0 && postsN() == 0);

    // Marcador local/ambigu nao tem UUID de API; a entrada e recusada antes da fila.
    votoAlvoTeste(&a, "uuid-invalido");
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 0);
    a.skipId[0] = 0;
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 0);

    // Falha de escrita faz rollback da fila de voto tambem: nada fica em
    // memoria como confirmado e uma nova tentativa pode gravar de verdade.
    votoFilaZerar();
    votoAlvoTeste(&a, "aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa");
    dadosFalha = 1;
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == -1);
    dadosFalha = 0;
    assert(votosN() == 0);
    assert(intro_voto_aniskip_enviar(&a, 1, INTRO_VOTO_NEGATIVO) == 1);
    assert(votosN() == 1);
    // Nenhum worker real saiu aqui: a tranca artificial da bancada continuou
    // posta. Limpa direto em vez de confundir essa tranca com um fio vivo.
    pthread_mutex_lock(&ivqTrava);
    nIvq = 0; ivqCarregada = 1; ivqFio = 0;
    ivqGravar();
    pthread_mutex_unlock(&ivqTrava);
    consentimentoTeste = 1;
    intro_definir_buscador(NULL);
  }

  // Falha de escrita da fila persistente nao pode virar confirmacao falsa:
  // a API devolve -1 e a entrada nao permanece em memoria como se estivesse salva.
  { IntroContribEnvio x;
    memset(&x, 0, sizeof x);
    snprintf(x.imdb, sizeof x.imdb, "tt2468101");
    x.temporada = 1; x.episodio = 1; x.imdbT = 1; x.imdbE = 1;
    x.tipo = INTRO_ABERTURA; x.iniMs = 10000; x.fimMs = 90000; x.durMs = 1420000;
    introcontrib_definir_introdb_local("teste-local");
    dadosFalha = 1;
    assert(intro_contrib_enviar(&x) == -1);
    dadosFalha = 0;
    assert(filaN() == 0);
  }

  puts("ok intro_contrib");
  return 0;
}
