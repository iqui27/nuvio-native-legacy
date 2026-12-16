/* Regression checks for low-spec webOS smart-monitor optimizations
 * (perfiltv.c weak-GPU detection & flash cache tiers, espaco.inc secondary
 * cache pruning limits), portable across macOS and Linux without SDL/GL. */
#include <assert.h>
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utime.h>

#include "perfiltv.h"

static char testDadosDir[512];
const char *dados_dir(void) { return testDadosDir; }

#include "espaco.inc"

static int count_prefix(const char *dir, const char *prefix) {
  DIR *d = opendir(dir);
  struct dirent *e;
  int n = 0;
  size_t plen = strlen(prefix);
  assert(d != NULL);
  while ((e = readdir(d)) != NULL) {
    if (e->d_name[0] == '.') continue;
    if (!prefix[0] || !strncmp(e->d_name, prefix, plen)) n++;
  }
  closedir(d);
  return n;
}

static long dir_bytes(const char *dir) {
  DIR *d = opendir(dir);
  struct dirent *e;
  long total = 0;
  assert(d != NULL);
  while ((e = readdir(d)) != NULL) {
    char p[1024];
    struct stat st;
    if (e->d_name[0] == '.') continue;
    snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
    if (lstat(p, &st) == 0 && S_ISREG(st.st_mode)) total += (long)st.st_size;
  }
  closedir(d);
  return total;
}

static void write_sized_file(const char *path, size_t bytes, time_t mtime) {
  FILE *f = fopen(path, "wb");
  char buf[4096];
  size_t left = bytes;
  assert(f != NULL);
  memset(buf, 'A', sizeof buf);
  while (left > 0) {
    size_t chunk = left < sizeof buf ? left : sizeof buf;
    assert(fwrite(buf, 1, chunk, f) == chunk);
    left -= chunk;
  }
  fclose(f);
  struct utimbuf tb = { mtime, mtime };
  assert(utime(path, &tb) == 0);
}

static void test_weak_gpu_and_disk_tiers(void) {
  /* Weak GPUs used in low-spec smart monitors / embedded TVs */
  assert(ptv_gpu_fraca("Mali-G31"));
  assert(ptv_gpu_fraca("ARM Mali-G31 MP2"));
  assert(ptv_gpu_fraca("PowerVR Rogue GE8320"));
  assert(ptv_gpu_fraca("Vivante GC7000"));
  assert(ptv_gpu_fraca("Mali-450 MP"));
  assert(ptv_gpu_fraca("Mali-T830"));
  assert(ptv_gpu_fraca("Mali-TDVX"));

  /* Stronger / unaffected renderers must stay non-weak */
  assert(!ptv_gpu_fraca("Mali-G52"));
  assert(!ptv_gpu_fraca("Mali-G71"));
  assert(!ptv_gpu_fraca("Apple M4 Pro"));
  assert(!ptv_gpu_fraca(NULL));

  /* Compact disk cache ceilings on LG webOS (keeping 1 MiB upload stripe) */
  PtvCache c_low = ptv_cache(PTV_LG, 1024);
  PtvCache c_15g = ptv_cache(PTV_LG, 1500);
  PtvCache c_c9  = ptv_cache(PTV_LG, 2245);
  assert(c_low.discoMb == 32 && c_low.fileiras == 1 && c_low.decodeMb == 64 && c_low.uploadKiB == 1024);
  assert(c_15g.discoMb == 48 && c_15g.fileiras == 2 && c_15g.decodeMb == 96 && c_15g.uploadKiB == 1024);
  assert(c_c9.discoMb == 128 && c_c9.fileiras == 2 && c_c9.decodeMb == 96 && c_c9.uploadKiB == 1024);
  assert(ptv_cache(PTV_ANDROID, 2000).discoMb == 64);
  assert(ptv_cache(PTV_TIZEN, 2000).discoMb == 48);
  puts("ok  ptv_gpu_fraca + compact PtvCache disk tiers");
}

static void test_espaco_webos_pruning(const char *root) {
  char trailerDir[768], extrasDir[768], path[1024];
  snprintf(testDadosDir, sizeof testDadosDir, "%s", root);
  snprintf(trailerDir, sizeof trailerDir, "%s/trailer", root);
  snprintf(extrasDir, sizeof extrasDir, "%s/extras", root);
  assert(mkdir(trailerDir, 0755) == 0);
  assert(mkdir(extrasDir, 0755) == 0);

  /* 80 mkvass-* files must prune down to ESPACO_MAX_ARQS (64), keeping newest. */
  for (int i = 0; i < 80; i++) {
    snprintf(path, sizeof path, "%s/mkvass-%02d.ass", root, i);
    write_sized_file(path, 64, (time_t)(1700000000 + i));
  }

  /* 6 x 1 MiB trailer files (> 4 MiB ESPACO_CACHE) must prune below 4 MiB. */
  for (int i = 0; i < 6; i++) {
    snprintf(path, sizeof path, "%s/clip-%02d.mp4", trailerDir, i);
    write_sized_file(path, 1024 * 1024, (time_t)(1700001000 + i));
  }

  /* 5 x 1 MiB extras files must also stay <= 4 MiB. */
  for (int i = 0; i < 5; i++) {
    snprintf(path, sizeof path, "%s/ex-%02d.bin", extrasDir, i);
    write_sized_file(path, 1024 * 1024, (time_t)(1700002000 + i));
  }

  espacoLimpar(root, "2.0.8");

  int mkvLeft = count_prefix(root, "mkvass-");
  long trBytes = dir_bytes(trailerDir);
  long exBytes = dir_bytes(extrasDir);
  assert(mkvLeft <= 64 && mkvLeft > 0);
  /* Oldest files removed, newest preserved */
  snprintf(path, sizeof path, "%s/mkvass-00.ass", root);
  assert(access(path, F_OK) != 0);
  snprintf(path, sizeof path, "%s/mkvass-79.ass", root);
  assert(access(path, F_OK) == 0);

  assert(trBytes <= 4L * 1024L * 1024L);
  assert(exBytes <= 4L * 1024L * 1024L);
  printf("ok  espacoLimpar NV_WEBOS caps (mkvass=%d<=64, trailer=%.1fMB<=4MB, extras=%.1fMB<=4MB)\n",
         mkvLeft, trBytes / 1048576.0, exBytes / 1048576.0);
}

int main(int argc, char **argv) {
  assert(argc > 1);
  test_weak_gpu_and_disk_tiers();
  test_espaco_webos_pruning(argv[1]);
  return 0;
}
