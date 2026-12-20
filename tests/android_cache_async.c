// A blocked directory walk must not stop a cache writer or the UI. Use the
// real rename hook, a sparse file over the cap and the production worker.
#define _POSIX_C_SOURCE 200809L
#define NV_ANDROID 1
#include "../src/androidcache.c"
#include <assert.h>

int __real_rename(const char *a, const char *b) { return rename(a, b); }
int __real_fclose(FILE *f) { return fclose(f); }

int main(int argc, char **argv) {
  assert(argc == 2);
  assert(!setenv("NUVIO_CACHE", argv[1], 1));
  assert(!setenv("NUVIO_CACHE_ROOT", argv[1], 1));
  assert(!chdir(argv[1]));
  char final[1200];
  snprintf(final, sizeof final, "%s/big", argv[1]);
  for (int i = 0; i < 257; ++i) {
    char name[32];
    snprintf(name, sizeof name, "small-%d", i);
    FILE *f = fopen(name, "wb");
    assert(f && fputc('x', f) != EOF && !fclose(f));
    struct utimbuf hot = {200, 200};
    assert(!utime(name, &hot));
  }
  FILE *f = fopen("pending", "wb");
  assert(f && !ftruncate(fileno(f), NV_ANDROID_CACHE_BYTES + 1) && !fclose(f));
  struct utimbuf cold = {100, 100};
  assert(!utime("pending", &cold));
  alarm(8);
  pthread_mutex_lock(&lock);
  assert(!__wrap_rename("pending", final));
  uint64_t bytes = 0;
  assert(!nv_android_cache_estimate(&bytes, 1));
  const struct timespec wait = {0, 10000000};
  for (int i = 0; i < 300; ++i) {
    pthread_mutex_lock(&queueLock);
    int scanning = !pending;
    pthread_mutex_unlock(&queueLock);
    if (scanning) break;
    nanosleep(&wait, NULL);
  }
  pthread_mutex_lock(&queueLock);
  assert(running && !pending);
  pthread_mutex_unlock(&queueLock);
  // Queue a second burst while the worker is waiting for the scan lock.
  for (int i = 0; i < 100; ++i) scheduleCache(TRIM);
  pthread_mutex_lock(&queueLock);
  assert(pending == TRIM);
  pthread_mutex_unlock(&queueLock);
  pthread_mutex_unlock(&lock);
  while (!nv_android_cache_estimate(&bytes, 0)) nanosleep(&wait, NULL);
  assert(bytes == 257 && access(final, F_OK) != 0);
  assert(nv_android_cache_size() == 257);
  puts("Android cache: nonblocking writer and UI, coalescing, LRU and refresh PASS");
  return 0;
}
