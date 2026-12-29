#include "mdblist_sync.h"
#include "mdbimport.h"
#include "dados.h"
#include <assert.h>
#include <stdatomic.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define DATA "2026-11-01T12:34:56.123+00:00"
#define APIKEY "mock-key+&secret"

static _Atomic uint64_t sessaoAtiva;
uint64_t perfis_sessao_geracao(void) { return atomic_load(&sessaoAtiva); }
int perfis_sessao_atual(uint64_t sessao) { return sessao == perfis_sessao_geracao(); }
int perfis_sessao_travar(uint64_t sessao) { return perfis_sessao_atual(sessao); }
void perfis_sessao_destravar(void) {}

static unsigned long long abrir(const char *conta, int perfil, unsigned long long sessao) {
  atomic_store(&sessaoAtiva, sessao);
  unsigned long long ger = mdblist_sync_contexto(conta, perfil, sessao);
  assert(ger);
  assert(mdblist_sync_apikey(ger, APIKEY).estado == MDB_OK);
  return ger;
}

static void ler(unsigned long long ger, MdbLeitura tipo, const char *desde,
                const char *cursor, unsigned limite, const char *trecho, const char *proximo) {
  MdbPagina pagina;
  assert(mdblist_sync_ler(ger, tipo, desde, cursor, limite, &pagina).estado == MDB_OK);
  assert(strstr(pagina.json, trecho) && !strcmp(pagina.cursor, proximo));
  mdblist_pagina_limpar(&pagina);
}

static void push(unsigned long long ger, const MdbEvento *evento) {
  assert(mdblist_sync_enfileirar(ger, evento).estado == MDB_OK);
  assert(mdblist_sync_enviar(ger).estado == MDB_OK);
}

typedef struct { unsigned long long ger; MdbResultado resultado; } EmVoo;
static void *envio_lento(void *p) {
  EmVoo *e = p;
  e->resultado = mdblist_sync_enviar(e->ger);
  return NULL;
}

static void *trocar_sessao(void *marcador) {
  // O servidor segura a resposta ate a troca do perfil ativo.
  for (int i = 0; i < 250 && access(marcador, F_OK); i++) usleep(20000);
  atomic_store(&sessaoAtiva, 101);
  assert(unlink(marcador) == 0);
  return NULL;
}

static void importar_retomadas(char *marcador) {
  unsigned long long ger = abrir("nuvio-account-one", 1, 99);
  MdbRegistro itens[3] = {{.tipo = MDB_LE_PLAYBACK, .midia = MDB_FILME,
                           .ids = {.imdb = "tt0111161"}, .valor = 800}};
  MdbSnapshot local = {.geracao = ger, .itens = itens, .total = 1, .capacidade = 3};
  MdbMudanca mudancas[3] = {0};
  unsigned char antes[sizeof mudancas];
  memcpy(antes, mudancas, sizeof antes);
  MdbPrevia previa = {.itens = mudancas, .capacidade = 2};

  MdbResultado r = mdbimport_retomadas(MDB_FONTE_MDBLIST, ger, &local, &previa);
  assert(r.estado == MDB_CHEIO && !previa.total && !previa.geracao);
  assert(!memcmp(antes, mudancas, sizeof antes));

  previa.capacidade = 3;
  r = mdbimport_retomadas(MDB_FONTE_MDBLIST, ger, &local, &previa);
  assert(r.estado == MDB_HTTP && r.http == 503 && !previa.total && !previa.geracao);
  assert(!memcmp(antes, mudancas, sizeof antes));

  r = mdbimport_retomadas(MDB_FONTE_MDBLIST, ger, &local, &previa);
  assert(r.estado == MDB_OK && previa.geracao == ger && previa.total == 3);
  assert(previa.conflitos == 2 && previa.repetidos == 1 && !previa.ignorados);
  assert(local.total == 1 && itens[0].valor == 800 && mudancas[0].anterior == 800);
  assert(mdbimport_aplicar(&previa, 0, 0, &local) == MDB_RECUSADO && itens[0].valor == 800);
  assert(mdbimport_aplicar(&previa, 0, 1, &local) == MDB_OK && itens[0].valor == 1350);
  assert(mdbimport_aplicar(&previa, 1, 0, &local) == MDB_OK && local.total == 2);
  assert(itens[1].tipo == MDB_LE_PLAYBACK && itens[1].midia == MDB_EPISODIO);
  assert(!strcmp(itens[1].ids.imdb, "tt0903747") && itens[1].valor == 4401);
  assert(itens[1].temporada == 2 && itens[1].episodio == 4);
  assert(mudancas[2].ambiguo && mdbimport_aplicar(&previa, 2, 1, &local) == MDB_RECUSADO);

  memcpy(antes, mudancas, sizeof antes);
  pthread_t fio;
  assert(pthread_create(&fio, NULL, trocar_sessao, marcador) == 0);
  r = mdbimport_retomadas(MDB_FONTE_MDBLIST, ger, &local, &previa);
  assert(pthread_join(fio, NULL) == 0);
  assert(r.estado == MDB_SESSAO && !previa.total && !previa.geracao);
  assert(!previa.conflitos && !previa.repetidos && !memcmp(antes, mudancas, sizeof antes));
  assert(local.total == 2 && itens[0].valor == 1350 && itens[1].valor == 4401);
}

static void importar_watchlist(char *marcador) {
  unsigned long long ger = abrir("nuvio-account-one", 1, 100);
  MdbRegistro itens[3] = {0};
  MdbSnapshot local = {.geracao = ger, .itens = itens, .capacidade = 3};
  MdbMudanca mudancas[3];
  unsigned char antes[sizeof mudancas];
  memset(mudancas, 0x5a, sizeof mudancas);
  memcpy(antes, mudancas, sizeof antes);
  MdbPrevia previa = {.itens = mudancas, .capacidade = 3};

  MdbResultado r = mdbimport_watchlist(MDB_FONTE_MDBLIST, ger, &local, &previa);
  assert(r.estado == MDB_HTTP && r.http == 503);
  assert(!previa.total && !previa.geracao && !local.total);
  assert(!memcmp(antes, mudancas, sizeof antes));

  r = mdbimport_watchlist(MDB_FONTE_MDBLIST, ger, &local, &previa);
  assert(r.estado == MDB_OK && previa.geracao == ger && !local.total);
  assert(previa.total == 3 && previa.repetidos == 1 && !previa.ignorados && !previa.conflitos);
  assert(mudancas[0].remoto.midia == MDB_FILME && !strcmp(mudancas[0].remoto.ids.imdb, "tt0111161"));
  assert(mudancas[1].remoto.midia == MDB_SERIE && !strcmp(mudancas[1].remoto.ids.imdb, "tt0903747"));
  assert(mudancas[2].remoto.midia == MDB_FILME && !strcmp(mudancas[2].remoto.ids.imdb, "tt0133093"));

  memcpy(antes, mudancas, sizeof antes);
  pthread_t fio;
  assert(pthread_create(&fio, NULL, trocar_sessao, marcador) == 0);
  r = mdbimport_watchlist(MDB_FONTE_MDBLIST, ger, &local, &previa);
  assert(pthread_join(fio, NULL) == 0);
  assert(r.estado == MDB_SESSAO && !previa.total && !previa.geracao && !previa.repetidos);
  assert(!local.total && !memcmp(antes, mudancas, sizeof antes));
}

int main(int argc, char **argv) {
  MdbAtividades atividades;
  MdbPagina pagina;
  char desafio[44], url[4096], state[44], antes[44];
  MdbEvento filme = {.operacao = MDB_MARCAR_VISTO, .midia = MDB_FILME,
                      .ids = {.imdb = "tt0111161", .tmdb = 278}, .quando = DATA};
  MdbEvento serie = {.operacao = MDB_MARCAR_VISTO, .midia = MDB_SERIE,
                      .ids = {.tvdb = 81189, .kitsu = 440}, .quando = DATA};
  assert(argc == 5);
  assert(setenv("NUVIO_DADOS", argv[2], 1) == 0);
  dados_iniciar(argv[2]);
  assert(!mdblist_sync_teste_base("http://localhost:80"));
  assert(!mdblist_sync_teste_base("http://127.0.0.10:80"));
  assert(!mdblist_sync_teste_base("http://127.0.0.1:1234@remote.test"));
  assert(!mdblist_sync_teste_base("http://127.0.0.1:65536"));
  assert(!mdblist_sync_teste_base("http://127.0.0.1:1234/"));
  assert(mdblist_sync_teste_base(argv[1]));
  assert(mdblist_pkce_desafio("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk", desafio));
  assert(!strcmp(desafio, "E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM"));
  assert(!mdblist_pkce_desafio("short", desafio));

  importar_retomadas(argv[3]);
  importar_watchlist(argv[3]);
  unsigned long long ger = abrir("nuvio-account-one", 1, 1);
  assert(mdblist_sync_atividades(ger, &atividades).estado == MDB_OK);
  assert(!strcmp(atividades.watchlisted_at, DATA) && !strcmp(atividades.watched_at, DATA));
  assert(!strcmp(atividades.season_watched_at, DATA) && !strcmp(atividades.episode_watched_at, DATA));
  assert(!strcmp(atividades.server_time, DATA) && !atividades.rated_at[0]);
  ler(ger, MDB_LE_WATCHED, DATA, NULL, 2, "last_watched_at", "next+/=");
  ler(ger, MDB_LE_WATCHED, DATA, "next+/=", 2, "episodes", "");
  ler(ger, MDB_LE_DROPPED, DATA, NULL, 2, "dropped_at", "");
  ler(ger, MDB_LE_WATCHLIST, NULL, NULL, 2, "shows", "watch+/=");
  ler(ger, MDB_LE_WATCHLIST, NULL, "watch+/=", 2, "shows", "");
  ler(ger, MDB_LE_PLAYBACK, NULL, NULL, 0, "progress", "");
  assert(mdblist_sync_ler(ger, MDB_LE_WATCHED, "2026-02-30", NULL, 2, &pagina).estado == MDB_INVALIDO);
  assert(mdblist_sync_ler(ger, MDB_LE_WATCHED, NULL, NULL, 1001, &pagina).estado == MDB_INVALIDO);
  assert(mdblist_sync_ler(ger, MDB_LE_WATCHED, NULL, "malformed", 2, &pagina).estado == MDB_FORMATO);
  assert(mdblist_sync_ler(ger, MDB_LE_WATCHED, NULL, "missing", 2, &pagina).estado == MDB_FORMATO);
  assert(mdblist_sync_ler(ger, MDB_LE_WATCHED, NULL, "bad-id", 2, &pagina).estado == MDB_FORMATO);
  assert(mdblist_sync_ler(ger, MDB_LE_WATCHED, NULL, "loop", 2, &pagina).estado == MDB_FORMATO);
  assert(mdblist_sync_ler(ger, MDB_LE_WATCHED, NULL, "big", 2, &pagina).estado == MDB_FORMATO);
  assert(mdblist_sync_ler(ger, MDB_LE_WATCHED, NULL, "redirect", 2, &pagina).http == 302);
  assert(mdblist_sync_ler(ger, MDB_LE_WATCHED, NULL, "echo", 2, &pagina).http == 403);

  push(ger, &filme);
  push(ger, &serie);
  serie.midia = MDB_TEMPORADA; serie.temporada = 0;
  push(ger, &serie);
  serie.midia = MDB_EPISODIO; serie.episodio = 3;
  push(ger, &serie);
  MdbEvento direto = {.operacao = MDB_MARCAR_VISTO, .midia = MDB_EPISODIO_ID,
                       .ids = {.tmdb = 62085}, .quando = DATA};
  push(ger, &direto);
  serie.operacao = MDB_REMOVER_VISTO; serie.quando[0] = 0;
  push(ger, &serie);
  serie.midia = MDB_SERIE; serie.episodio = 0;
  serie.operacao = MDB_MARCAR_DROPPED; strcpy(serie.quando, DATA);
  push(ger, &serie);
  serie.operacao = MDB_REMOVER_DROPPED; serie.quando[0] = 0;
  push(ger, &serie);
  filme.operacao = MDB_ADD_WATCHLIST; filme.quando[0] = 0;
  push(ger, &filme);
  filme.operacao = MDB_REMOVER_WATCHLIST;
  push(ger, &filme);
  filme.operacao = MDB_SCROBBLE_START; filme.progresso = 1250;
  push(ger, &filme);
  serie.operacao = MDB_SCROBBLE_PAUSE; serie.midia = MDB_EPISODIO;
  serie.temporada = 2; serie.episodio = 4; serie.progresso = 4401;
  push(ger, &serie);
  serie.operacao = MDB_SCROBBLE_STOP; serie.progresso = 9200;
  push(ger, &serie);
  serie.progresso = 10001;
  assert(mdblist_sync_enfileirar(ger, &serie).estado == MDB_INVALIDO);

  filme.operacao = MDB_ADD_WATCHLIST; filme.progresso = 0;
  strcpy(filme.ids.imdb, "tt0000042"); filme.ids.tmdb = 42;
  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_OK);
  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_DUPLICADO);
  filme.ids.tmdb = 43; strcpy(filme.ids.imdb, "tt0000043");
  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_OK);
  filme.ids.tmdb = 42; strcpy(filme.ids.imdb, "tt0000042");
  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_DUPLICADO);
  MdbResultado freio = mdblist_sync_enviar(ger);
  assert(freio.estado == MDB_AGUARDAR && freio.http == 429 && freio.tentar_em > 0);
  char *diario = dados_ler("mdblist-fila-p1.json");
  assert(diario && strstr(diario, "tt0000042") && !strstr(diario, APIKEY));
  free(diario);
  assert(mdblist_sync_atividades(ger, &atividades).estado == MDB_AGUARDAR);
  unsigned long long outro = abrir("nuvio-account-one", 2, 2);
  assert(mdblist_sync_enviar(ger).estado == MDB_SESSAO);
  assert(mdblist_sync_enviar(outro).estado == MDB_VAZIO);
  ger = abrir("nuvio-account-one", 1, 3);
  MdbResultado espera = mdblist_sync_enviar(ger);
  assert(espera.estado == MDB_AGUARDAR && espera.http == 0 && espera.tentar_em == freio.tentar_em);
  while ((long long)time(NULL) < espera.tentar_em) sleep(1);
  assert(mdblist_sync_enviar(ger).estado == MDB_OK);
  assert(mdblist_sync_enviar(ger).estado == MDB_OK);
  assert(mdblist_sync_enviar(ger).estado == MDB_VAZIO);

  filme.ids.tmdb = 44; strcpy(filme.ids.imdb, "tt0000044");
  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_OK);
  EmVoo job = { .ger = ger };
  pthread_t fio;
  assert(pthread_create(&fio, NULL, envio_lento, &job) == 0);
  for (int i = 0; i < 150 && access(argv[3], F_OK); i++) usleep(20000);
  assert(access(argv[3], F_OK) == 0);
  assert(mdblist_sync_enviar(ger).estado == MDB_OCUPADO);
  outro = abrir("nuvio-account-one", 2, 4);
  pthread_join(fio, NULL);
  assert(job.resultado.estado == MDB_SESSAO);
  assert(mdblist_sync_enviar(outro).estado == MDB_VAZIO);
  ger = abrir("nuvio-account-other", 1, 5);
  assert(mdblist_sync_enviar(ger).estado == MDB_VAZIO);
  ger = abrir("nuvio-account-one", 1, 6);
  assert(mdblist_sync_enviar(ger).estado == MDB_OK);

  const char *redirect = "http://127.0.0.1:9898/callback";
  assert(mdblist_oauth_iniciar(ger, "mock-client", "http://remote.test/callback", url, sizeof url).estado == MDB_INVALIDO);
  assert(mdblist_oauth_iniciar(ger, "mock-client", redirect, url, sizeof url).estado == MDB_OK);
  assert(!strncmp(url, "https://mdblist.com/oauth/authorize/?", sizeof "https://mdblist.com/oauth/authorize/?" - 1));
  assert(strstr(url, "redirect_uri=http%3A%2F%2F127.0.0.1%3A9898%2Fcallback"));
  assert(strstr(url, "response_type=code") && strstr(url, "scope=write"));
  assert(strstr(url, "code_challenge_method=S256") && !strstr(url, "code_verifier="));
  memcpy(antes, strstr(url, "&state=") + 7, 43); antes[43] = 0;
  assert(mdblist_oauth_iniciar(ger, "mock-client", redirect, url, sizeof url).estado == MDB_OK);
  memcpy(state, strstr(url, "&state=") + 7, 43); state[43] = 0;
  assert(strcmp(antes, state));
  FILE *pkce = fopen(argv[4], "w");
  assert(pkce && fprintf(pkce, "%s", strstr(url, "&code_challenge=") + sizeof "&code_challenge=" - 1) == 43);
  assert(fclose(pkce) == 0);
  assert(mdblist_oauth_trocar_codigo(ger, "mock-code+&secret", antes).estado == MDB_INVALIDO);
  assert(mdblist_oauth_trocar_codigo(ger, "bad-token", state).estado == MDB_FORMATO);
  assert(mdblist_oauth_trocar_codigo(ger, "mock-code+&secret", state).estado == MDB_OK);
  char nome[1024];
  struct stat cred;
  assert(dados_caminho(nome, sizeof nome, "mdblist-oauth-p1.json"));
  assert(stat(nome, &cred) == 0 && (cred.st_mode & 077) == 0);
  assert(mdblist_oauth_trocar_codigo(ger, "mock-code+&secret", state).estado == MDB_INVALIDO);
  assert(mdblist_sync_atividades(ger, &atividades).estado == MDB_OK);
  assert(mdblist_oauth_renovar(ger).estado == MDB_OK);
  int ativo = 0;
  assert(mdblist_oauth_introspectar(ger, &ativo).estado == MDB_OK && ativo);
  assert(mdblist_sync_atividades(ger, &atividades).estado == MDB_OK);
  ger = abrir("nuvio-account-one", 1, 7);
  assert(mdblist_sync_atividades(ger, &atividades).estado == MDB_OK);
  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_OK);
  assert(mdblist_sync_enviar(ger).estado == MDB_OK);
  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_OK);
  assert(mdblist_oauth_revogar(ger).estado == MDB_OK);
  assert(mdblist_sync_enviar(ger).estado == MDB_VAZIO);
  assert(mdblist_oauth_renovar(ger).estado == MDB_SEM_CREDENCIAL);
  assert(mdblist_sync_atividades(ger, &atividades).estado == MDB_OK);

  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_OK);
  assert(mdblist_sync_apikey(ger, "mock-new-key-secret").estado == MDB_OK);
  assert(mdblist_sync_enviar(ger).estado == MDB_SESSAO);
  ger = mdblist_sync_geracao();
  assert(mdblist_sync_enviar(ger).estado == MDB_VAZIO);
  assert(mdblist_sync_apikey(ger, APIKEY).estado == MDB_OK);
  ger = mdblist_sync_geracao();

  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_OK);
  assert(mdblist_sync_contexto(NULL, 0, 7) == 0);
  assert(mdblist_sync_enviar(ger).estado == MDB_SESSAO);
  ger = abrir("nuvio-account-one", 1, 7);
  mdblist_sync_logout();
  assert(access(nome, F_OK) != 0);
  assert(mdblist_sync_enviar(ger).estado == MDB_SESSAO);
  ger = abrir("nuvio-account-one", 1, 8);
  assert(mdblist_sync_enviar(ger).estado == MDB_VAZIO);
  assert(dados_gravar("mdblist-fila-p1.json", "{\"versao\":1,\"versao\":1}"));
  ger = abrir("nuvio-account-one", 1, 9);
  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_DISCO);
  assert(mdblist_sync_apikey(ger, "repaired-apikey-test").estado == MDB_OK);
  ger = mdblist_sync_geracao();
  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_OK);
  assert(mdblist_sync_apikey(ger, APIKEY).estado == MDB_OK);
  ger = mdblist_sync_geracao();

  MdbEvento sc = {.operacao = MDB_SCROBBLE_START, .midia = MDB_EPISODIO,
                  .ids = {.tvdb = 81189, .tmdb = 45}, .temporada = 1, .episodio = 2, .progresso = 1000};
  assert(mdblist_sync_enfileirar(ger, &sc).estado == MDB_OK);
  sc.operacao = MDB_SCROBBLE_PAUSE; sc.progresso = 4500;
  assert(mdblist_sync_enfileirar(ger, &sc).estado == MDB_OK);
  sc.operacao = MDB_SCROBBLE_STOP; sc.progresso = 9500;
  assert(mdblist_sync_enfileirar(ger, &sc).estado == MDB_OK);
  assert(mdblist_sync_enviar(ger).estado == MDB_OK);
  assert(mdblist_sync_enviar(ger).estado == MDB_VAZIO);

  /* Queue full (255 watchlist + 1 scrobble) still coalesces that media's scrobble. */
  MdbEvento fill = {.operacao = MDB_ADD_WATCHLIST, .midia = MDB_FILME};
  for (int i = 1; i < MDB_FILA_MAX; i++) {
    fill.ids = (MdbIds){.tmdb = 1000 + i};
    assert(mdblist_sync_enfileirar(ger, &fill).estado == MDB_OK);
  }
  sc.operacao = MDB_SCROBBLE_START; sc.progresso = 2000;
  assert(mdblist_sync_enfileirar(ger, &sc).estado == MDB_OK);
  sc.operacao = MDB_SCROBBLE_PAUSE; sc.progresso = 5000;
  assert(mdblist_sync_enfileirar(ger, &sc).estado == MDB_OK);
  fill.ids = (MdbIds){.tmdb = 9999};
  assert(mdblist_sync_enfileirar(ger, &fill).estado == MDB_CHEIO);
  mdblist_sync_logout();
  ger = abrir("nuvio-account-one", 1, 10);

  filme.operacao = MDB_ADD_WATCHLIST; filme.quando[0] = 0;
  filme.ids = (MdbIds){.tmdb = 410};
  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_OK);
  MdbResultado gone = mdblist_sync_enviar(ger);
  assert(gone.estado == MDB_HTTP && gone.http == 410);
  assert(mdblist_sync_enviar(ger).estado == MDB_VAZIO);

  /* In-flight head scrobble must not be dropped or displace follow-up items. */
  assert(unlink(argv[3]) == 0);
  MdbEvento st777 = {.operacao = MDB_SCROBBLE_START, .midia = MDB_FILME,
                     .ids = {.tmdb = 777}, .progresso = 1000};
  MdbEvento wl778 = {.operacao = MDB_ADD_WATCHLIST, .midia = MDB_FILME, .ids = {.tmdb = 778}};
  assert(mdblist_sync_enfileirar(ger, &st777).estado == MDB_OK);
  assert(mdblist_sync_enfileirar(ger, &wl778).estado == MDB_OK);
  EmVoo job777 = { .ger = ger };
  pthread_t fio777;
  assert(pthread_create(&fio777, NULL, envio_lento, &job777) == 0);
  for (int i = 0; i < 150 && access(argv[3], F_OK); i++) usleep(20000);
  assert(access(argv[3], F_OK) == 0);
  st777.operacao = MDB_SCROBBLE_PAUSE; st777.progresso = 5000;
  assert(mdblist_sync_enfileirar(ger, &st777).estado == MDB_OK);
  st777.operacao = MDB_SCROBBLE_STOP; st777.progresso = 9500;
  assert(mdblist_sync_enfileirar(ger, &st777).estado == MDB_OK);
  pthread_join(fio777, NULL);
  assert(job777.resultado.estado == MDB_OK);
  assert(mdblist_sync_enviar(ger).estado == MDB_OK);
  assert(mdblist_sync_enviar(ger).estado == MDB_OK);
  assert(mdblist_sync_enviar(ger).estado == MDB_VAZIO);

  filme.ids = (MdbIds){.tmdb = 42900};
  assert(mdblist_sync_enfileirar(ger, &filme).estado == MDB_OK);
  MdbResultado cap = mdblist_sync_enviar(ger);
  assert(cap.estado == MDB_AGUARDAR && cap.http == 429);
  assert(cap.tentar_em <= (long long)time(NULL) + 86405);

  mdblist_sync_logout();
  puts("mdblist_sync: ok");
  return 0;
}
