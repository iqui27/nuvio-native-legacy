/* Isolated experiment. One process, one prepared item, one Play. No app hooks. */
#include "fonteantecipa.h"
#include "moviebuffer.h"
#include "rede.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Synthetic immutable snapshot. The production source verifier cannot prove
 * this revision. Matching the URL alone must never grant reuse. */
typedef struct {
  uint64_t session, account, network, config, revision, generation;
  int index, workers, approved, cancelled;
  FaAgora now;
  const char *url, *headers;
} Scope;
static Scope saved, play;
static uint64_t prepared;
static char *body;
static int64_t length;
static int consumed;

static uint64_t clock_us(void) {
  struct timespec t;
  assert(!clock_gettime(CLOCK_MONOTONIC, &t));
  return (uint64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000;
}

static int match(const Scope *p, uint64_t age_us) {
  if (age_us > FA_PREPARADA_VALE_MS * 1000ULL) return 0;
  FaPreparada a = {saved.now.alvo, saved.now.lista, saved.now.lembrada,
                   saved.index, (unsigned)(age_us / 1000)};
  return body && !consumed && !saved.cancelled && !p->cancelled && saved.approved && p->approved &&
         saved.revision && saved.revision == p->revision &&
         saved.session && saved.session == p->session && saved.account == p->account &&
         saved.config == p->config && saved.network == p->network &&
         saved.generation == p->generation && saved.index == p->index &&
         saved.workers > 1 && saved.workers == p->workers && fa_preparada_vale(&a, &p->now) &&
         !strcmp(saved.url, p->url) && !strcmp(saved.headers, p->headers);
}

/* Negative controls exercise the guard without issuing any requests. */
static void controls(void) {
  assert(match(&saved, 0) && !match(&saved, FA_PREPARADA_VALE_MS * 1000ULL + 1));
#define MISS(field, value) do { Scope other = saved; other.field = (value); \
                               assert(!match(&other, 0)); } while (0)
  MISS(revision, 0); MISS(revision, 2); MISS(session, 2); MISS(account, 2);
  MISS(network, 2); MISS(config, 2); MISS(generation, 2); MISS(index, 1);
  MISS(workers, 1); MISS(approved, 0); MISS(cancelled, 1);
  MISS(now.alvo, "episode-2"); MISS(now.lista, 2); MISS(now.lembrada, 1);
  MISS(now.idadeListaMs, FA_LINK_VALE_MS + 1); MISS(now.idxDisponivel, 0);
  MISS(url, "http://localhost/other"); MISS(headers, "X-Lab: other");
#undef MISS
}

char *__real_rede_baixar_trecho64_final(const char *,const char *,int64_t,int64_t,
                                         long *,int64_t *,int *,volatile int *,char *,int *);
/* Stand in for transfer of an already validated range, only to the original
 * 0-255 request. The real engine still infers total, checks MIME and playlists,
 * and serves all media through its normal reader. */
char *__wrap_rede_baixar_trecho64_final(const char *url, const char *headers,
    int64_t lo, int64_t hi, long *n, int64_t *total, int *status,
    volatile int *cancel, char *final, int *cross) {
  if (lo == 0 && hi == 255 && n && total && status && final && cross && cancel &&
      !__atomic_load_n(cancel, __ATOMIC_RELAXED) && match(&play, clock_us() - prepared) &&
      !strcmp(play.url, url) && headers && !strcmp(play.headers, headers)) {
    char *result = body;
    body = NULL;
    consumed = 1;
    *n = 256; *total = length; *status = 206; *cross = 0; final[0] = 0;
    return result;
  }
  return __real_rede_baixar_trecho64_final(url, headers, lo, hi, n, total, status,
                                          cancel, final, cross);
}

int main(int argc, char **argv) {
  assert(argc == 4 && !strncmp(argv[1], "http://localhost:", 17));
  const char *scenario = argv[3];
  saved = (Scope){1, 1, 1, 1, 1, 1, 0, 3, 1, 0,
                  {"episode-1", 1, 0, 2, 1, 1}, argv[1], "X-Lab: same"};
  play = saved;
  int status = 0, cross = 0;
  long got = 0;
  char final[8192] = "", mime[96];
  uint64_t begun = clock_us();
  if (!strcmp(argv[2], "A")) {
    const char *cab[] = {saved.headers, NULL};
    assert(rede_url_final_tipo(saved.url, 5, cab, final, sizeof final, &status,
                               mime, sizeof mime, &got));
    assert(status == 206 && got == -1 && !strcmp(mime, "video/mp4"));
  } else if (!strcmp(argv[2], "B")) {
    body = __real_rede_baixar_trecho64_final(saved.url, saved.headers, 0, 255, &got,
                                              &length, &status, NULL, final, &cross);
    if (status != 206 || got != 256 || length < 256 || final[0] || cross) {
      free(body);
      body = NULL;
    }
  } else assert(!strcmp(argv[2], "N"));
  prepared = clock_us();
  if (body) controls();
  if (!strcmp(scenario, "session")) play.session++;
  if (!strcmp(scenario, "unproven")) saved.revision = play.revision = 0;
  if (!strcmp(scenario, "headers")) play.headers = "X-Lab: changed";
  dts_engine_set_source_workers(play.workers);
  char local[512];
  uint64_t start = clock_us();
  int active = moviebuffer_url(play.url, play.headers, 64, local, sizeof local);
  uint64_t opened = clock_us();
  if (consumed) assert(!match(&play, 0));
  free(body); body = NULL;
  int verified = 0;
  if (active || !strcmp(scenario, "slow")) {
    /* When the native cache times out, model only the direct file read.
     * This is not a measurement of the TV's player or its fallback cost. */
    char *data = __real_rede_baixar_trecho64_final(active ? local : play.url,
                                                   active ? "" : play.headers, 0, 65535, &got,
                                                   &length, &status, NULL, final, &cross);
    assert(data && status == 206 && length == 65536 && got == length);
    for (int i = 0; i < 65536; i++) assert((unsigned char)data[i] == i % 251);
    free(data);
    verified = 1;
  }
  uint64_t read = clock_us();
  moviebuffer_stop();
  printf("RESULT %d %d %d %"PRIu64" %"PRIu64" %"PRIu64"\n",
         consumed, active, verified, prepared - begun, opened - start, read - start);
}
