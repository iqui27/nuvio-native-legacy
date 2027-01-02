#include "androidcache.h"
#if defined(NV_ANDROID) || defined(NV_CACHE_TEST)
#include <dirent.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utime.h>
#include <time.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
typedef struct { char path[1200]; uint64_t bytes; time_t used; } Entry;
const char *nv_android_cache_dir(void) {
  const char *p = getenv("NUVIO_CACHE");
  return p ? p : "";
}
int nv_android_cache_name(const char *n) {
  /* Only regenerated file formats belong here; unknown names stay durable. */
  static const char *files[]={"epg-*.xml","epg-*.xml.gz","epg-*.ts","epg-x-*-p[0-9]*.bin",
    "ltv-indice.txt","ltv-indice-p[0-9]*.txt",
    "ltv-xt.bin","ltv-xt-p[0-9]*.bin","ltv-st.bin","ltv-st-p[0-9]*.bin",
    "ltv-[max][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f].bin",
    "ltv-[max][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]-p[0-9]*.bin",
    "m3u-cache-p[0-9]*.txt","plugins-c-*.txt","mkvass-*.ass",
    "noticias-*.txt","noticias2-*.txt","extras-*.txt","meta-*.txt",
    "ficha-*.json","serieaud-*.txt","catalogo-*.bin",
    "anime-fribb.idx","anime-fribb.retry","explorar-mapa.txt","explorar-viz.txt",
    "explorar-climas.txt","frases-*.txt","recomendacoes-feed.json","recomendacoes-amigo.json"};
  if (!n || strstr(n,"..") || n[0]=='/') return 0;
  if (!strcmp(n,"cache") || !strcmp(n,"atualizacao") || !strcmp(n,"trailer") || !strcmp(n,"extras") ||
      !strcmp(n,"fontes") || !strcmp(n,"legendas") || !strcmp(n,"tendencia") ||
      !strcmp(n,"negcache.txt") || !strcmp(n,"corviva.txt") ||
      !strcmp(n,"loc-texto.txt") || !strcmp(n,"queda.txt") ||
      !strcmp(n,"queda-nativa.txt")) return 1;
  const char *subdirs[]={"atualizacao/","trailer/","extras/","fontes/","legendas/","tendencia/"};
  for (unsigned i=0;i<sizeof subdirs/sizeof *subdirs;i++)
    if (!strncmp(n,subdirs[i],strlen(subdirs[i]))) return 1;
  for (unsigned i=0;i<sizeof files/sizeof *files;i++)
    if (!fnmatch(files[i],n,FNM_PATHNAME)) return 1;
  return 0;
}
/* Walk only the dedicated cache tree, never symlinks. Temporary cache
 * writes can be evicted too: a failed rename is a recoverable cache miss. */
static int scan(const char *dir, Entry **list, size_t *n, uint64_t *bytes, int clear, int depth) {
  struct stat st;
  if (depth>24 || lstat(dir,&st) || !S_ISDIR(st.st_mode)) return 0;
  DIR *d=opendir(dir); struct dirent *e; int ok=1;
  if (!d) return 0;
  while ((e=readdir(d))) {
    char p[1200];
    if (!strcmp(e->d_name,".") || !strcmp(e->d_name,"..")) continue;
    if (snprintf(p,sizeof p,"%s/%s",dir,e->d_name)>=(int)sizeof p || lstat(p,&st)) { ok=0; continue; }
    if (S_ISDIR(st.st_mode)) {
      /* Update staging must survive every automatic trim until the installer
       * consumes it. Size reporting and explicit clear still include it. */
      if (list && depth==0 && !strcmp(e->d_name,"atualizacao")) continue;
      if (!scan(p,list,n,bytes,clear,depth+1)) ok=0;
      /* Retain empty cache directories: live writers reuse these paths. */
    } else if (clear) {
      if (unlink(p)) ok=0;
    } else if (S_ISREG(st.st_mode)) {
      *bytes+=(uint64_t)st.st_size;
      if (list) {
        // A single shared count spans all subdirectories. Grow geometrically
        // instead of copying a 1200-byte path array on every cache entry.
        if (!*n || (*n >= 64 && !(*n & (*n-1)))) {
          if (*n > SIZE_MAX / sizeof **list / 2) { ok=0; break; }
          Entry *next=realloc(*list,(*n ? 2 * *n : 64)*sizeof **list);
          if (!next) { ok=0; break; }
          *list=next;
        }
        Entry *entry=&(*list)[(*n)++];
        snprintf(entry->path,sizeof entry->path,"%s",p);
        entry->bytes=(uint64_t)st.st_size;
        entry->used=st.st_mtime;
      }
    }
  }
  closedir(d); return ok;
}
static int oldest(const void *a,const void *b) {
  const Entry *x=a,*y=b;
  if (x->used!=y->used) return x->used<y->used ? -1:1;
  return strcmp(x->path,y->path);
}
uint64_t nv_android_cache_size(void) {
  uint64_t bytes=0; size_t n=0;
  pthread_mutex_lock(&lock);
  scan(nv_android_cache_dir(),NULL,&n,&bytes,0,0);
  pthread_mutex_unlock(&lock); return bytes;
}
uint64_t nv_android_cache_size_all(void) {
  const char *root=getenv("NUVIO_CACHE_ROOT");
  uint64_t bytes=0; size_t n=0;
  if (!root || !*root) return nv_android_cache_size();
  pthread_mutex_lock(&lock);
  scan(root,NULL,&n,&bytes,0,0);
  pthread_mutex_unlock(&lock); return bytes;
}
void nv_android_cache_trim(uint64_t cap) {
  Entry *list=NULL; size_t n=0; uint64_t bytes=0;
  pthread_mutex_lock(&lock);
  scan(nv_android_cache_dir(),&list,&n,&bytes,0,0);
  if (bytes>cap && n>1) qsort(list,n,sizeof *list,oldest);
  for (size_t i=0;i<n && bytes>cap;i++)
    if (!unlink(list[i].path)) bytes-=list[i].bytes;
  free(list); pthread_mutex_unlock(&lock);
}
int nv_android_cache_clear(void) {
  size_t n=0; uint64_t b=0;
  pthread_mutex_lock(&lock);
  int ok=scan(nv_android_cache_dir(),NULL,&n,&b,1,0);
  pthread_mutex_unlock(&lock); return ok;
}
void nv_android_cache_touch(const char *p) { utime(p,NULL); }
void nv_android_cache_migrate(const char *data) {
  /* Discard only known regenerated legacy files, including old subtrees. */
  DIR *d=opendir(data); struct dirent *e;
  if (!d) return;
  while ((e=readdir(d))) if (nv_android_cache_name(e->d_name)) {
    char p[1200]; struct stat st; size_t n=0; uint64_t b=0;
    snprintf(p,sizeof p,"%s/%s",data,e->d_name);
    if (lstat(p,&st)) continue;
    if (S_ISDIR(st.st_mode)) { scan(p,NULL,&n,&b,1,0); rmdir(p); }
    else unlink(p);
  }
  closedir(d);
}
// Never take the directory-walk lock on a writer or the settings render path.
// Writes during a scan set another bit, so even the last write gets a pass.
// Startup trim and explicit clear stay synchronous and share the scan lock.
enum { TRIM = 1, MEASURE = 2 };
static pthread_mutex_t queueLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static int running, pending, measured;
static uint64_t lastSize;

static void *maintain(void *unused) {
  (void)unused;
  for (;;) {
    pthread_mutex_lock(&queueLock);
    while (!pending) pthread_cond_wait(&wake, &queueLock);
    if (pending & TRIM) {
      // Coalesce bursts of fclose + rename without delaying indefinitely.
      pthread_mutex_unlock(&queueLock);
      const struct timespec delay = {0, 200000000};
      nanosleep(&delay, NULL);
      pthread_mutex_lock(&queueLock);
    }
    int jobs = pending;
    pending = 0;
    pthread_mutex_unlock(&queueLock);
    if (jobs & TRIM) nv_android_cache_trim(NV_ANDROID_CACHE_BYTES);
    if (jobs & MEASURE) {
      uint64_t bytes = nv_android_cache_size_all();
      pthread_mutex_lock(&queueLock);
      lastSize = bytes;
      measured = 1;
      pthread_mutex_unlock(&queueLock);
    }
  }
  return NULL;
}

static void scheduleCache(int job) {
  pthread_mutex_lock(&queueLock);
  if (!running) {
    pthread_t thread;
    if (!pthread_create(&thread, NULL, maintain, NULL)) {
      pthread_detach(thread);
      running = 1;
    }
  }
  int started = running;
  if (started) {
    pending |= job;
    pthread_cond_signal(&wake);
  }
  pthread_mutex_unlock(&queueLock);
  if (!started && (job & TRIM)) nv_android_cache_trim(NV_ANDROID_CACHE_BYTES);
}

int nv_android_cache_estimate(uint64_t *bytes, int refresh) {
  if (refresh) scheduleCache(MEASURE);
  pthread_mutex_lock(&queueLock);
  *bytes = lastSize;
  int ready = measured;
  pthread_mutex_unlock(&queueLock);
  return ready;
}
#ifdef NV_ANDROID
/* Native cache writers include direct stdio (EPG/trailers) and atomic
 * rename (images/catalogues). Enforce the same budget at both boundaries. */
int __real_fclose(FILE *f);
int __real_rename(const char *a,const char *b);
static int cachePath(const char *p) {
  const char *root=nv_android_cache_dir(); size_t n=strlen(root);
  return n && !strncmp(p,root,n) && p[n]=='/';
}
int __wrap_fclose(FILE *f) {
  char fd[64],p[1200];
  snprintf(fd,sizeof fd,"/proc/self/fd/%d",fileno(f));
  ssize_t n=readlink(fd,p,sizeof p-1); if(n>=0) p[n]=0;
  int cached=n>=0 && cachePath(p);
  int writing=(fcntl(fileno(f),F_GETFL)&O_ACCMODE)!=O_RDONLY;
  int rc=__real_fclose(f);
  if (cached && !rc) {
    nv_android_cache_touch(p);
    if (writing) scheduleCache(TRIM);
  }
  return rc;
}
int __wrap_rename(const char *a,const char *b) {
  int rc=__real_rename(a,b);
  if (!rc && cachePath(b)) scheduleCache(TRIM);
  return rc;
}
#endif
#else
const char *nv_android_cache_dir(void) { return ""; }
int nv_android_cache_name(const char *n) { (void)n; return 0; }
uint64_t nv_android_cache_size(void) { return 0; }
uint64_t nv_android_cache_size_all(void) { return 0; }
void nv_android_cache_trim(uint64_t cap) { (void)cap; }
int nv_android_cache_clear(void) { return 0; }
void nv_android_cache_touch(const char *p) { (void)p; }
void nv_android_cache_migrate(const char *p) { (void)p; }
#endif
