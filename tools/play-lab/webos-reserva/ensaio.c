/* Link the real event dispatcher and load/stop paths from video_acb_lg.
 * Only the three mock entry points in a private fixture copy are wrapped. */
#include <SDL2/SDL.h>
#include <pthread.h>
#include <errno.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
static _Atomic Uint32 ticks;
static Uint32 labTicks(void) { return atomic_load(&ticks); }
static void labBeforeLock(pthread_mutex_t *);
#define SDL_GetTicks labTicks
#define main acb_fixture_main
#include "reserva-harness.c"
#undef main
#undef SDL_GetTicks

static pthread_t owner;
static int native, reads, span, duringRead;
static void event(const char *payload);
static pthread_mutex_t gate = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
static _Atomic int suspendCallback;
static int entered, resumeCallback;

/* Hold an old callback after eventoPayload's initial check, before it enters
 * the diagnostic lock. The owner can now replace the source deterministically. */
static void labBeforeLock(pthread_mutex_t *m) {
  if (m != &reservaLock || !atomic_exchange(&suspendCallback, 0)) return;
  pthread_mutex_lock(&gate);
  entered = 1;
  pthread_cond_broadcast(&cond);
  while (!resumeCallback) pthread_cond_wait(&cond, &gate);
  pthread_mutex_unlock(&gate);
}
int moviebuffer_info(DtsBufferInfo *out) {
  assert(pthread_equal(pthread_self(), owner));
  assert(!dtsSessao && reserva.active && reserva.native && reserva.generation == sessao);
  assert(pthread_mutex_trylock(&reservaVida) == EBUSY);
  assert(pthread_mutex_trylock(&reservaLock) == 0);
  pthread_mutex_unlock(&reservaLock);
  reads++;
  if (duringRead) {
    duringRead=0;
    event("{\"bufferingStart\":{}}");
  }
  ticks += span;
  return fixture_moviebuffer_info(out);
}
int moviebuffer_url(const char *s, const char *h, int mib, char *out, size_t n) {
  fixture_moviebuffer_url(s, h, mib, out, n);
  snprintf(out, n, "fixture-cache");
  return native;
}
int moviebuffer_url_inicio(const char *s, const char *h, int mib, char *out, size_t n, int direct) {
  fixture_moviebuffer_url_inicio(s, h, mib, out, n, direct);
  snprintf(out, n, "fixture-cache");
  return native;
}

static void openLoad(int withCache) {
  native = withCache;
  span = 0;
  abrirRetomada(0);
  assert(reserva.active && reserva.native == withCache);
  movie_active = 1;
  movie_snapshot = (DtsBufferInfo){
    .position=5000000000LL, .contiguous_bytes=780001, .ready_bytes=6291456,
    .capacity_bytes=67108864, .total=11999999999LL, .http_workers=3
  };
}
typedef struct { const char *json; unsigned generation; } Event;
static void *dispatch(void *arg) {
  const Event *e = arg;
  assert(!pthread_equal(pthread_self(),owner));
  /* A wrong-thread attempt cannot update the snapshot. */
  reservaBombear();
  assert(eventoPayload(e->json,e->generation)==1);
  return NULL;
}
static void sendAt(const char *payload, unsigned generation) {
  Event e = {payload,generation};
  pthread_t callback;
  int count=reads;
  assert(!pthread_create(&callback,NULL,dispatch,&e));
  assert(!pthread_join(callback,NULL));
  assert(reads==count);
}
static void event(const char *payload) { sendAt(payload,sessao); }
static const char start[]="{\"bufferingStart\":{}}";
static const char end[]="{\"bufferingEnd\":{}}";
static void sample(void) { reservaBombear(); }

static pthread_t hold(Event *pending) {
  pthread_t callback;
  entered=resumeCallback=0;
  suspendCallback=1;
  assert(!pthread_create(&callback,NULL,dispatch,pending));
  pthread_mutex_lock(&gate);
  while (!entered) pthread_cond_wait(&cond,&gate);
  pthread_mutex_unlock(&gate);
  return callback;
}
static void release(pthread_t callback) {
  pthread_mutex_lock(&gate); resumeCallback=1;
  pthread_cond_broadcast(&cond); pthread_mutex_unlock(&gate);
  assert(!pthread_join(callback,NULL));
}

int main(void) {
  alarm(30);
  owner=pthread_self();
  bus=(LSHandle *)(uintptr_t)1;
  ligado=protetorLigado=1;
  modoLoad=0;

  /* The first observation crosses tick zero. An optimistic UI seek, other
   * payload keys, missing ranges and a callback repeat cannot change it. */
  ticks=UINT32_MAX-39u;
  openLoad(1);
  span=3; sample(); span=0;
  assert(reads==1);
  ticks=UINT32_MAX-29u;
  event("{\"unrelated\":{\"endTime\":77},\"bufferRange\":{\"endTime\":3.000}}");
  ticks=UINT32_MAX-19u;
  event("{\"currentTime\":{\"currentTime\":2749}}");
  posSeg=42.5;
  event("{\"trackSelected\":{\"type\":\"audio\",\"index\":0}}");
  event("{\"trackSelected\":{\"type\":\"audio\",\"index\":0}}");
  event("{\"trackSelected\":{\"type\":\"audio\",\"index\":1}}");
  event("{\"bufferRange\":{\"endTime\":null},\"other\":{\"endTime\":76}}");
  event("{\"nested\":{\"bufferingStart\":{}}}");
  movie_snapshot.position=9876543210LL;
  ticks=0;
  event(start); event(start);
  ticks=15; event(start); event(end);
  ticks=50; sample(); assert(reads==1);
  ticks=60; movie_snapshot.contiguous_bytes=0; sample(); assert(reads==2);
  ticks=75;
  event("{\"currentTime\":3101}");
  event("{\"trackSelected\":{\"type\":\"text\",\"index\":1}}");
  event("{\"trackSelected\":{\"type\":\"text\",\"index\":4}}");
  ticks=80; event(start); event(end);
  ticks=310; event(start); event(end);
  ticks=311; event(start); event(end);

  /* Missing, fallback, inconsistent and unmeasured are different. */
  unsigned old=sessao;
  ticks=500; openLoad(1);
  sendAt("{\"currentTime\":9999,\"bufferRange\":{\"endTime\":88},\"bufferingStart\":{}}",old);
  event(start); event(end);
  movie_active=0; sample(); event(start); event(end);
  ticks=600; movie_active=-1; sample(); event(start); event(end);
  ticks=700; movie_active=1; movie_snapshot.capacity_bytes=0; sample();
  event(start); event(end);
  assert(reads==5);

  /* No native cache in this load. The mock still exposes old bytes. */
  ticks=800; openLoad(0); sample();
  event("{\"currentTime\":2679,\"bufferRange\":{\"endTime\":3},\"bufferingStart\":{}}");
  event("{\"playing\":{}}");
  ticks=805; event(start); event(end);
  assert(reads==5);

  /* No sample after stop, when entering DTS or while exiting. */
  ticks=900; openLoad(1); sample(); assert(reads==6);
  old=sessao; pararSessao(); sample(); sendAt(start,old);
  dtsSessao=(DtsPlayback *)(uintptr_t)1; sample(); event(start);
  dtsSessao=NULL;
  ticks=1000; openLoad(1);
  dtsSessao=(DtsPlayback *)(uintptr_t)1; sample(); event(start);
  dtsSessao=NULL;
  openLoad(1); __atomic_store_n(&encerrando,1,__ATOMIC_RELEASE);
  sample(); event(start);
  __atomic_store_n(&encerrando,0,__ATOMIC_RELEASE);
  openLoad(1); falhou=1; event(start); sample(); falhou=0;
  openLoad(1); terminou=1; event(start); sample(); terminou=0;
  assert(reads==6);

  /* The event passed the first generation check before cancellation. */
  ticks=1100; openLoad(1); sample();
  pthread_t callback;
  Event late={"{\"currentTime\":888,\"bufferRange\":{\"endTime\":99},\"bufferingStart\":{}}",sessao};
  callback=hold(&late);
  openLoad(0);
  release(callback);
  assert(!reserva.open && reserva.pos==-1 && reserva.end==-1);
  event(start); event(end);
  /* Zero is a valid timestamp and a real position, not a missing sample. */
  ticks=1200; openLoad(1); span=260; sample(); span=0;
  event("{\"currentTime\":0,\"bufferRange\":{\"endTime\":0},\"bufferingStart\":{}}");
  event(end);
  assert(reads==8);
  /* The callback observes only a previously completed snapshot. */
  ticks=1500; openLoad(1); duringRead=1; sample(); event(end);
  ticks=1600; movie_snapshot.position=6000000001LL; duringRead=1; span=8; sample();
  event(end); event(start); event(end);
  assert(reads==10 && !duringRead);

  /* One-sided, malformed and sibling fields never fill in missing data. */
  ticks=1800; openLoad(0);
  event("{\"bufferRange\":{\"endTime\":3.1251}}");
  ticks=1804; event("{\"bufferRange\":{\"endTime\":1e999}}");
  event("{\"trackSelected\":{\"type\":\"audio\",\"index\":2}}");
  event("{\"trackSelected\":{\"type\":\"audio\",\"other\":{\"index\":3}}}");
  event("{\"trackSelected\":{\"type\":\"audio\",\"index\":2.7}}");
  ticks=1820; event(start); event(end);
  ticks=1900; openLoad(0);
  event("{\"currentTime\":105}");
  ticks=1925; event(start); event(end);

  /* The real clock-recovery path may rearm even without bufferingEnd. */
  ticks=2000; openLoad(0);
  event("{\"loadCompleted\":{},\"playing\":{}}");
  event("{\"currentTime\":100,\"bufferRange\":{\"endTime\":3.0}}");
  event(start); assert(reserva.open);
  ticks=2100; event("{\"currentTime\":200}");
  assert(reserva.open); event(start);
  ticks=2200; event("{\"currentTime\":300}");
  assert(!reserva.open);
  event(start); event(end);
  /* A newer snapshot arrives while an earlier callback waits for the lock.
   * The older event cannot be attributed to future bytes. */
  ticks=2300; openLoad(1); late=(Event){start,sessao}; callback=hold(&late);
  ticks=2310; sample(); release(callback);
  assert(reserva.open);
  /* Likewise the old session's late end must not rearm the new source. */
  late=(Event){end,sessao}; callback=hold(&late);
  ticks=2400; openLoad(0); event(start);
  release(callback); assert(reserva.open);
  event(start); event(end);
  pararSessao(); sample(); assert(reads==11);
  puts("RESERVA_PASS");
  return 0;
}
