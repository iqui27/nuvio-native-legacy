// SEEK-BAR THUMBNAILS MADE ON THE DEVICE (Samsung .tpk, LG webOS, Android;
// miniplat.h). Replaces the Seekr API there: it serves the same seekr_* calls
// player.c and ajustes.c already make (seekr.h), so the drawing code stays as
// it is. seekr.c and seekrquota.c are not built into those targets.
//
// While a title plays, a low-priority thread makes 320x180 JPEGs from the
// nearest keyframes (miniatura_motor.c). One picture every 10 s for every file
// (owner 25/11: the 5 s grid is gone; slots stay 5 s wide so sets saved
// before still load, and only every second one is made).
// Order: scrub point +-30 s -> chapter starts -> +-1 min around the playhead ->
// one every 5 min -> +-5% of the runtime -> one every 60 s -> every 10 s.
// Every step goes outwards from its centre, ahead first at equal distance.
// A keyframe that serves several slots is decoded once.
// While a slot is not made yet, the seek bar shows the nearest made tile
// (up to 5 min away) with ITS own time, dimmed as "still loading".
//
// BLACK BARS (owner 27/11, every title): each tile finds the bars painted into
// its own frame (miniatura_motor.c barEixo), cuts them and fills the 16:9 box;
// a frame that fills the picture is left whole. Sets are saved as "-c" files.
//
// MEMORY (owner: never run out of memory, at all costs). Before every frame
// MemAvailable must cover a 120 MB floor (owner 26/11) plus what the next
// frame costs. That cost comes from what the decoder really holds
// (mini_motor_memoria: a warm decoder needs only a few MB more; opening it
// costs what it held last time), not from MemAvailable before -> after a tile:
// with DTS converting, that swing is the converter's segments, and it grew the
// "cost" to 122 MB in the owner's log (26/11) for tiles that took ~1 MB.
// One decoded frame at a time, one decoding thread; the decoder stays open
// between frames (TV tests 22/10: ~20% faster) and through a low-memory pause
// while MemAvailable is above the floor; under the floor it is closed and its
// memory goes back to the TV. The tiles stay compressed in RAM (~8 KB each);
// only the few on screen become textures.
//
// The player first: nothing is made while it opens, buffers, reconnects or
// reopens the same source, and for 8 s after a reconnect or reopen (owner's
// log 26/11: the TV player froze twice right after reopening while 4K tiles
// were decoding back to back).
//
// KEPT ON THIS TV (owner 25/11, replaces the Google Drive copy): one file per
// video in <data>/miniaturas, named by the content fingerprint (size + hash of
// the first and last 64 KiB: the same file through any link), at most 50 MB
// for all of them, the least recently watched deleted first; none with under
// 200 MB free. Written when the title stops and every 120 new tiles.
//
// SLOW TVs (idea from stremio-origin/tizen; rules owner 25/11): one limit
// only. When the last 8 tiles timed WITHOUT the DTS converter running average
// over 1.5 s, the TV makes the scrub point, the chapter starts, +-1 min around
// the playhead and one every 5 min, and stops there; every other TV makes the
// whole film. Tiles made while DTS converts are never timed (a fast TV that is
// busy converting is not slow), and the limit lifts by itself when recent
// tiles get faster. Never while the player's buffer is short (under 8 s
// ahead, where the player says).
//
// Logs `[miniatura]`, never URLs or keys.
#include "seekr.h"
#include "miniplat.h"
#include "mediaurl.h"

#ifdef NV_MINIATURAS
#include "miniatura_motor.h"
#include "rede.h"
#include "streams.h"
#include "partes.h"
#include "video.h"
#include "gfx.h"
#include "jpegrapido.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <pthread.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <dirent.h>
#include <utime.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include "dados.h"

#define BASE_MS 5000L              // one slot every 5 s; the 10 s grid uses every second one
#define DEZ 2                      // slots per 10 s
// MEMORY GATE: MemAvailable must cover the floor plus the next tile's cost
// (mini_motor_memoria). The DTS converter alone took a Tizen 9 / 1774 MB TV
// down to 122 MB (owner's log 26/11).
#define PISO_KB (120L * 1024)
#define PAUSA_MEM_MS 1500          // memory re-check while paused
#define ASSENTAR_MS 8000           // after a reconnect / reopen of the player
#define INTERVALO_MS 30            // between tiles
#define SCRUB_SLOTS 6              // +-30 s around the scrub point
#define PERTO_SLOTS 12             // +-1 min around the playhead
#define GROSSO_SLOTS 60            // one every 5 min
#define MINUTO_SLOTS 12            // one every 60 s
#define FATIA 0.05                 // +-5% of the runtime around the playhead
#define SLOTS 48                   // textures (320x180, ~11 MB): the reel's 7 + the landing + the next landing
                                   // + the chapter row's 13 + the held frame, and the tiles around the next
                                   // landing loaded ahead (owner 28/11, log 4: 20 ran out while a key was held)
// UPLOAD BUDGET (owner 28/11, log 4: frames of 30-67 ms while the reel jumped
// 4-5 cards a press, every new tile decoded and uploaded in that one frame).
// Per frame: the landing always; beyond it at most SUBIR_MAX in all while the
// frame has spent under SUBIR_MS on tiles. A card past the budget draws the
// plain card for a frame or two, never another card's picture.
#define SUBIR_MAX 3
#define SUBIR_MS  6.0
// One scrub's uploads, logged by seekr_ocioso: count, total and worst ms, past the budget, no slot free.
static int estN, estAdiadas, estCheio; static double estMs, estPior;
#define CAP_MAX 64                 // chapters taken from the file (seekr_capitulos)
#define CAP_DENTRO_MS 2000         // a chapter's picture: the first grid slot 2 s or more past its start

typedef struct { unsigned char *jpg; int n; long pts; } Tile;

// One title. The display and the worker both hold a reference; the worker
// keeps its own after the title is switched off, so it can still save the set
// to Drive, and frees it last.
typedef struct {
  unsigned g;
  int refs;
  Tile *tiles; unsigned char *falhas; int n;   // n slots of BASE_MS
  int passo;                 // DEZ = 10 s grid (the only one now), 0 = not decided yet
  int feitos, novos;
  long dur;
  volatile int parar;
  int vivo;                  // the worker thread is running
} Job;

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static int estado = SEEKR_DESLIGADO;
static unsigned geracao;
static Job *job;                 // the title being shown (NULL = none)
static char urlAtual[NV_MEDIA_URL_MAX];      // its link (identity: video_url_atual)
static long durAtual;
static Uint32 batida;            // last seekr_pedir: the player still shows this title

static long alvoScrub = -1; static Uint32 alvoTick;
#ifdef NV_ANDROID
#include "ajustes.h"
// THUMBNAIL QUALITY (Android, 27/11/2026): Settings > Thumbnail quality. Automatic = Low (320 px) on a TV with up to
// 2 GB of RAM, Medium (480) otherwise; High = 576 (the largest seek preview drawn: 384x216 at the 150 % interface
// size). The CPU route pays for size in the shrink step (measured 08/11: ~23 ms a tile at 320 wide, ~70 at 640;
// 27/11: a 480 set took 28 % longer than a 320 one), so Automatic never picks High here.
static long memTotalMB(void);
static int larguraCpu(void) {
  switch (ajustes_miniatura_qualidade()) {
    case 1: return 576;
    case 2: return 480;
    case 3: return 320;
    default: { long mb = memTotalMB(); return mb > 0 && mb <= 2048 ? 320 : 480; }
  }
}
#endif
#ifdef NV_ANDROID
// HARDWARE ENGINE HAND-OFF (test build 27/11/2026). miniatura_hw.c is obadevyh's on-device engine (hardware decoder
// + GPU, batched keyframe reads, copy-first), dropped by the 2.0.9 merge and brought back for its hardware path
// only. A title whose hardware decoder was created during the opening load (miniatura_preaquecer, player.c) goes to
// it; every other title stays on this file's CPU route, unchanged. hwTitulo/hwUrl are touched by the render thread only.
#include "miniatura_android.h"
static void desligarCpu(void);
static int hwTitulo;
static char hwUrl[NV_MEDIA_URL_MAX];
static long hwPosMs = -1; static Uint32 hwPosTick;
#define HW_DECIDIR_MS 15000u      // longest wait for a pre-warm still opening the file before the CPU route
static void hwSoltar(void) {
  miniatura_preaquecer_cancelar();
  if (!hwTitulo) return;
  miniatura_provedor()->desligar();
  hwTitulo = 0; hwUrl[0] = 0; hwPosMs = -1;
}
static void hwPedir(const char *imdb, int t, int e, long durMs, const char *url) {
  const Stream *st = stream_item(stream_atual());
  long ph = (long)(video_pos() * 1000.0);
  int scrub = hwPosMs >= 0 && SDL_GetTicks() - hwPosTick < 1500;
  SeekrFonte f = { imdb ? imdb : "", t, e, durMs, url, video_cabecalhos() ? video_cabecalhos() : "",
                   st ? st->tamanhoBytes : 0, st ? st->videoHash : "", st ? st->arquivo : "",
                   scrub ? hwPosMs : ph, ph, scrub };
  miniatura_provedor()->pedir(&f);
}
#endif
// CHAPTER STARTS (seekr_capitulos): made right after the scrub point, before
// everything else, so the chapter row has its pictures within the first ~50 s
// of playback. capFim[i] is where chapter i ends (the next start, or the end).
static long capIni[CAP_MAX], capFim[CAP_MAX]; static int nCap;

// Caller holds mu.
static void soltarJob(Job *j) {
  if (!j || --j->refs > 0) return;
  for (int k = 0; k < j->n; k++) free(j->tiles[k].jpg);
  free(j->tiles); free(j->falhas); free(j);
}

// ------------------------------------------------------------------ helpers
static long memDisponivelKB(void) {
  FILE *f = fopen("/proc/meminfo", "r");
  char l[128]; long v = -1;
  if (!f) return -1;
  while (fgets(l, sizeof l, f)) if (!strncmp(l, "MemAvailable:", 13)) { v = atol(l + 13); break; }
  fclose(f);
  return v;
}
static long memTotalMB(void) {
  FILE *f = fopen("/proc/meminfo", "r");
  char l[128]; long v = -1;
  if (!f) return -1;
  while (fgets(l, sizeof l, f)) if (!strncmp(l, "MemTotal:", 9)) { v = atol(l + 9) / 1024; break; }
  fclose(f);
  return v;
}
static int nucleos(void) { long n = sysconf(_SC_NPROCESSORS_ONLN); return n > 0 ? (int)n : 1; }
static long rssKB(void) {
  FILE *f = fopen("/proc/self/status", "r");
  char l[128]; long v = -1;
  if (!f) return -1;
  while (fgets(l, sizeof l, f)) if (!strncmp(l, "VmRSS:", 6)) { v = atol(l + 6); break; }
  fclose(f);
  return v;
}
static void dormirJ(Job *j, int ms) { while (ms > 0 && !j->parar) { int p = ms < 100 ? ms : 100; usleep((useconds_t)p * 1000); ms -= p; } }

#if defined(NV_DTS_FFMPEG) || defined(NV_MINI_FFMPEG)
// ------------------------------------------------------------------ pack (the set kept on this TV)
// "NVMT" u32 version=1, u32 grid ms, u32 n slots, u32 count, then per tile
// u32 slot, i32 pts ms, u32 len, JPEG bytes. Little-endian. The grid is the
// title's own (5000 or 10000) and slots count in it, so sets saved by the
// first 10 s-only builds read the same way.
static void put32(unsigned char *p, uint32_t v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
static uint32_t get32(const unsigned char *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

static unsigned char *empacotar(Job *j, size_t *n, int *conta) {
  size_t tam = 20;
  int c = 0;
  pthread_mutex_lock(&mu);
  int ps = j->passo > 0 ? j->passo : DEZ;
  for (int k = 0; k < j->n; k += ps) if (j->tiles[k].jpg) { tam += 12 + (size_t)j->tiles[k].n; c++; }
  unsigned char *b = c ? malloc(tam) : NULL;
  if (b) {
    unsigned char *p = b;
    memcpy(p, "NVMT", 4); put32(p + 4, 1); put32(p + 8, (uint32_t)(ps * BASE_MS));
    put32(p + 12, (uint32_t)((j->n + ps - 1) / ps)); put32(p + 16, (uint32_t)c);
    p += 20;
    for (int k = 0; k < j->n; k += ps) if (j->tiles[k].jpg) {
      put32(p, (uint32_t)(k / ps)); put32(p + 4, (uint32_t)j->tiles[k].pts); put32(p + 8, (uint32_t)j->tiles[k].n);
      memcpy(p + 12, j->tiles[k].jpg, (size_t)j->tiles[k].n); p += 12 + j->tiles[k].n;
    }
  }
  pthread_mutex_unlock(&mu);
  *n = b ? tam : 0; *conta = c;
  return b;
}

// Adds the tiles of a pack to the set (never replaces one already made).
// Count added; *grade = the pack's grid in ms (0 = not a pack).
static int desempacotar(Job *jb, const unsigned char *b, size_t n, long *grade) {
  if (grade) *grade = 0;
  if (n < 20 || memcmp(b, "NVMT", 4) || get32(b + 4) != 1) return 0;
  uint32_t g = get32(b + 8);
  if (g != BASE_MS && g != DEZ * BASE_MS) return 0;
  int mult = (int)(g / BASE_MS);
  if (grade) *grade = (long)g;
  uint32_t c = get32(b + 16);
  size_t pos = 20;
  int add = 0;
  pthread_mutex_lock(&mu);
  for (uint32_t i = 0; i < c && pos + 12 <= n; i++) {
    uint32_t k = get32(b + pos) * (uint32_t)mult, len = get32(b + pos + 8);
    long pts = (long)(int32_t)get32(b + pos + 4);
    if (pos + 12 + len > n || len < 125 || len > 200000) break;
    if (k < (uint32_t)jb->n && !jb->tiles[k].jpg) {   // unsigned: a damaged slot never indexes out
      unsigned char *j = malloc(len);
      if (j) { memcpy(j, b + pos + 12, len); jb->tiles[k] = (Tile){ j, (int)len, pts }; jb->feitos++; add++; }
    }
    pos += 12 + len;
  }
  if (add && jb == job) estado = SEEKR_PRONTO;
  pthread_mutex_unlock(&mu);
  return add;
}

// ------------------------------------------------------------------ the sets kept on this TV
#define CACHE_MAX (50LL << 20)
#define CACHE_LIVRE_MIN (200LL << 20)
static int cacheDir(char *out, size_t n) {
  const char *d = dados_dir();
  if (!d || !*d) return 0;
  snprintf(out, n, "%s/miniaturas", d);
  mkdir(out, 0700);
  return 1;
}
static int cacheNome(const char *fp, char *out, size_t n) {
  char d[600];
  if (!fp[0] || !cacheDir(d, sizeof d)) return 0;
#ifdef NV_ANDROID
  { int w = larguraCpu();                         // sets of another size never mix: 320 keeps the old name
    if (w != 320) { snprintf(out, n, "%s/%.32s-w%d-c.nvmt", d, fp, w); return 1; } }
#endif
  // "-c": tiles with black bars cut (owner 27/11); sets saved before are never mixed in and age out (cacheAparar).
  snprintf(out, n, "%s/%.32s-c.nvmt", d, fp);
  return 1;
}
// The least recently used sets go until all fit in CACHE_MAX.
static void cacheAparar(void) {
  char d[600];
  if (!cacheDir(d, sizeof d)) return;
  for (int volta = 0; volta < 200; volta++) {
    DIR *dd = opendir(d); struct dirent *e; long long tot = 0; time_t velho = 0; char nv[300] = "";
    if (!dd) return;
    while ((e = readdir(dd))) {
      char f[900]; struct stat st;
      if (!strstr(e->d_name, ".nvmt")) continue;
      snprintf(f, sizeof f, "%s/%s", d, e->d_name);
      if (stat(f, &st)) continue;
      tot += st.st_size;
      if (!nv[0] || st.st_mtime < velho) { velho = st.st_mtime; snprintf(nv, sizeof nv, "%s", e->d_name); }
    }
    closedir(dd);
    if (tot <= CACHE_MAX || !nv[0]) return;
    { char f[900]; snprintf(f, sizeof f, "%s/%s", d, nv); unlink(f);
      printf("[miniatura] kept sets over 50 MB: dropped the oldest\n"); fflush(stdout); }
  }
}
static int cacheCarregar(Job *j, const char *fp) {
  char fn[700]; FILE *f; long n; unsigned char *b; int add = 0; long grade = 0;
  if (!cacheNome(fp, fn, sizeof fn) || !(f = fopen(fn, "rb"))) return 0;
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  b = n > 20 && n < (64L << 20) ? malloc((size_t)n) : NULL;
  if (b && fread(b, 1, (size_t)n, f) == (size_t)n) add = desempacotar(j, b, (size_t)n, &grade);
  fclose(f); free(b);
  if (add) { utime(fn, NULL); printf("[miniatura] %d tile(s) kept on this TV (%ld s grid)\n", add, grade / 1000); fflush(stdout); }
  return add;
}
static void cacheSalvar(Job *j, const char *fp) {
  char fn[700], tmp[720], d[600]; size_t n; int c; unsigned char *b; FILE *f;
  struct statvfs v;
  pthread_mutex_lock(&mu); int ha = j->novos; pthread_mutex_unlock(&mu);
  if (!ha || !cacheNome(fp, fn, sizeof fn) || !cacheDir(d, sizeof d)) return;
  if (!statvfs(d, &v) && (long long)v.f_bavail * (long long)v.f_frsize < CACHE_LIVRE_MIN) return;
  if (!(b = empacotar(j, &n, &c))) return;
  snprintf(tmp, sizeof tmp, "%s.tmp", fn);
  if ((f = fopen(tmp, "wb"))) {
    int ok = fwrite(b, 1, n, f) == n;
    ok = fclose(f) == 0 && ok;
    if (ok && !rename(tmp, fn)) {
      pthread_mutex_lock(&mu); j->novos = 0; pthread_mutex_unlock(&mu);
      printf("[miniatura] kept %d tile(s) on this TV (%zu KB)\n", c, n / 1024); fflush(stdout);
    } else unlink(tmp);
  }
  free(b);
  cacheAparar();
}

#endif

// ------------------------------------------------------------------ order of work
static int pronto(const Job *j, int k) { return k >= 0 && k < j->n && j->tiles[k].jpg; }
static int livre(const Job *j, int k) {
  return k >= 0 && k < j->n && j->passo > 0 && k % j->passo == 0 && !j->tiles[k].jpg && j->falhas[k] < 2;
}
// Nearest free slot on the `passo` grid within `raio` slots of `c`, ahead first.
static int perto(const Job *j, int c, int raio, int passo) {
  for (int d = 0; d <= raio; d++) {
    if ((c + d) % passo == 0 && livre(j, c + d)) return c + d;
    if (d && c - d >= 0 && (c - d) % passo == 0 && livre(j, c - d)) return c - d;
  }
  return -1;
}

// The grid slot that stands for chapter i: the first slot on the title's grid
// at least CAP_DENTRO_MS past its start, still inside the chapter (else the
// slot at its start). -1 when the grid is not known yet.
static int capSlot(const Job *j, int i) {
  int ps = j->passo;
  if (ps <= 0 || i < 0 || i >= nCap) return -1;
  long g = (long)ps * BASE_MS, t = capIni[i] + CAP_DENTRO_MS;
  long k = (t + g - 1) / g * ps;
  if ((k * BASE_MS) >= capFim[i]) k = capIni[i] / g * ps;
  if (k >= j->n) k = (j->n - 1) / ps * ps;
  return k < 0 ? 0 : (int)k;
}

// The made tile that shows chapter i: its own slot, else the nearest made
// slot inside the same chapter (any grid). -1 = none yet. Caller holds mu.
static int capTile(const Job *j, int i) {
  int k = capSlot(j, i), lo, hi;
  if (k < 0) return -1;
  if (pronto(j, k)) return k;
  lo = (int)(capIni[i] / BASE_MS); hi = (int)((capFim[i] - 1) / BASE_MS);
  for (int d = 1; k - d >= lo || k + d <= hi; d++) {
    if (k + d <= hi && pronto(j, k + d)) return k + d;
    if (k - d >= lo && pronto(j, k - d)) return k - d;
  }
  return -1;
}

enum { E_SCRUB, E_CAP, E_PERTO, E_FATIA, E_TODO };
typedef struct { int tipo, passo; } Etapa;
// 10 s grid: scrub +-30 s, +-1 min, every 5 min, +-5%, every 60 s, every 10 s.
static const Etapa ORDEM_10[] = {
  { E_SCRUB, DEZ }, { E_CAP, 0 }, { E_PERTO, DEZ }, { E_TODO, GROSSO_SLOTS }, { E_FATIA, DEZ },
  { E_TODO, MINUTO_SLOTS }, { E_TODO, DEZ } };

// Next slot to make (-1 = none left). *classe = the step (1-based). Caller holds mu.
static int nivel;   // 0 the whole film; 1 slow TV: scrub, chapters, +-1 min, every 5 min (top of the file)
static int proximo(const Job *j, long phMs, int *classe) {
  const Etapa *o = ORDEM_10;
  int no = (int)(sizeof ORDEM_10 / sizeof *ORDEM_10);
  if (nivel && no > 4) no = 4;             // the first four stages: SCRUB, CAP, PERTO, every 5 min
  int ph = (int)((phMs + BASE_MS / 2) / BASE_MS), fatia = (int)(j->dur * FATIA / BASE_MS) + 1;
  int scrub = alvoScrub >= 0 && (Sint32)(SDL_GetTicks() - alvoTick) < 4000;
  int k0 = (int)((alvoScrub + BASE_MS / 2) / BASE_MS);
  if (j->passo <= 0) return -1;
  if (ph >= j->n) ph = j->n - 1;
  if (ph < 0) ph = 0;
  for (int e = 0; e < no; e++) {
    int k = -1;
    switch (o[e].tipo) {
      case E_SCRUB: if (scrub) k = perto(j, k0, SCRUB_SLOTS, o[e].passo); break;
      case E_CAP:   // the chapter nearest the playhead first, then outwards
        for (int d = 0, c0 = 0; d < 2 * nCap && k < 0; d++) {
          if (!d) while (c0 + 1 < nCap && capIni[c0 + 1] <= phMs) c0++;
          int a = c0 + (d + 1) / 2 * ((d & 1) ? 1 : -1);
          if (a >= 0 && a < nCap) { int ks = capSlot(j, a); if (livre(j, ks)) k = ks; }
        }
        break;
      case E_PERTO: k = perto(j, ph, PERTO_SLOTS, o[e].passo); break;
      case E_FATIA: k = perto(j, ph, fatia, o[e].passo); break;
      default:      k = perto(j, ph, j->n, o[e].passo); break;
    }
    if (k >= 0) { *classe = e + 1; return k; }
  }
  return -1;
}

// The grid for this file (see the top of the file).
static int gradeDe(const MiniInfo *i, long durMs, const char **porque) {
  (void)i; (void)durMs;
  *porque = "10 s for every file";
  return DEZ;
}

typedef struct {
  Job *j;
  char url[NV_MEDIA_URL_MAX], cab[2048];
} Trabalho;

// The engine needs FFmpeg: the .tpk 6+ and LG link it for the DTS converter
// (NV_DTS_FFMPEG), Android links a thumbnail-only build (NV_MINI_FFMPEG,
// tools/android/ffmpeg-miniaturas.sh). NuvioTpk40 has none.
#if defined(NV_DTS_FFMPEG) || defined(NV_MINI_FFMPEG)
// ------------------------------------------------------------------ source reader
typedef struct {
  char url[NV_MEDIA_URL_MAX], cab[2048], final[NV_MEDIA_URL_MAX];
  int cruzou;                    // the redirect left the original origin: no headers
  int64_t total;
  int falhas;
  Job *j;
} Leitor;

static long lerFonte(void *u, int64_t ini, int64_t fim, unsigned char *dst) {
  Leitor *l = u;
  for (int tent = 0; tent < 3 && !l->j->parar; tent++) {
    long n = 0; int64_t total = -1; int st = 0, cross = 0;
    char fin[NV_MEDIA_URL_MAX] = "";
    const char *url = l->final[0] ? l->final : l->url;
    const char *cab = l->final[0] && l->cruzou ? "" : l->cab;
    char *b = rede_baixar_trecho64_final(url, cab, ini, fim, &n, &total, &st, &l->j->parar, fin, &cross);
    if (b && n > 0) {
      if (!l->final[0] && fin[0]) { snprintf(l->final, sizeof l->final, "%s", fin); l->cruzou = cross; }
      if (total > 0) l->total = total;
      long k = n < (long)(fim - ini + 1) ? n : (long)(fim - ini + 1);
      memcpy(dst, b, (size_t)k);
      free(b);
      l->falhas = 0;
      return k;
    }
    free(b);
    // A CDN link that expired: resolve the original link again.
    if (l->final[0] && (st == 401 || st == 403 || st == 404 || st == 410)) { l->final[0] = 0; continue; }
    if (st == 0) dormirJ(l->j, 500 * (tent + 1));
  }
  l->falhas++;
  return -1;
}

// The player reconnecting or reopening the same source (reconnect, CDN link
// renewal, DTS converter reopen, resume after Home).
static int playerReabrindo(void) {
  if (video_reconectando()) return 1;
#ifdef NV_TPK
  if (video_tpk_reabrindo()) return 1;
#endif
  return 0;
}

static void *trabalhar(void *u) {
  Trabalho *w = u;
  Job *j = w->j;
  Leitor *l = calloc(1, sizeof *l);
  MiniMotor *m = NULL;
  char erro[128] = "", fp[65] = "";
  int novosSalvos = 0;
  // One decoding thread: on the TV 2-3 threads were no faster while the player
  // decodes 4K (tests 22/10) and cost more memory.
  const int threads = 1;
  int seguidas = 0, feitosAqui = 0;
  unsigned long somaMs = 0;
  unsigned janela[8]; int nJanela = 0, iJanela = 0;   // last tiles timed without DTS
  Uint32 ultimaPausaLog = 0; int pausasCaladas = 0;
  Uint32 reabriuEm = 0;            // last time the player was reconnecting / reopening
  long decLogKB = 0;               // decoder size last logged
  int corteN[5] = {0}, corteLog[4] = {-1, -1, -1, -1}, corteTiles = 0;   // black bars: tiles per MiniQuadro.corteFonte
  if (!l) goto fim;
  rede_lateral(1);   // #385: thumbnails are a side read; a host that refused a connection is left alone
  l->j = j;
  snprintf(l->url, sizeof l->url, "%s", w->url);
  snprintf(l->cab, sizeof l->cab, "%s", w->cab);

  // Let the player settle first.
  for (int k = 0; k < 30 && !j->parar && !video_pronto(); k++) dormirJ(j, 500);
  dormirJ(j, 500);
  if (j->parar) goto fim;

  // The source's size: one small read at the head (the demuxer reads it next anyway).
  {
    unsigned char *cab = malloc(65536);
    unsigned char *cau = cab ? malloc(65536) : NULL;
    long a = cau ? lerFonte(l, 0, 65535, cab) : -1, b = -1;
    // The content fingerprint names the set kept on this TV (same file, any link).
    if (a > 0 && l->total > 65536) b = lerFonte(l, l->total - 65536, l->total - 1, cau);
    else if (a > 0) { memcpy(cau, cab, (size_t)a); b = a; }
    if (a > 0 && b > 0 && l->total > 0) mini_impressao((uint64_t)l->total, cab, (size_t)a, cau, (size_t)b, fp);
    free(cab); free(cau);
    printf("[miniatura] source: %lld MB, fingerprint %s\n", (long long)(l->total / 1048576), fp[0] ? "read" : "unreadable");
    fflush(stdout);
    if (fp[0] && !j->parar) cacheCarregar(j, fp);
  }
  if (j->parar) goto fim;
  if (l->total <= 0) { printf("[miniatura] stopped: source size unknown\n"); goto semPrevia; }

  m = mini_motor_abrir(lerFonte, l, l->total, erro, sizeof erro);
  if (!m) { printf("[miniatura] not made for this file: %s\n", erro); goto semPrevia; }
  { MiniConfig cfg; mini_motor_config_padrao(&cfg);
    cfg.corte = 1;   // black bars cut, every tile fills the 16:9 box (owner 27/11, all titles)
#ifdef NV_ANDROID
    cfg.largura = larguraCpu();
    printf("[miniatura] CPU route, %dx%d thumbnails\n", cfg.largura, cfg.largura * 9 / 16); fflush(stdout);
#endif
    mini_motor_config(m, &cfg); }
  {
    const MiniInfo *i = mini_motor_info(m);
    const char *porque = "";
    int ps = gradeDe(i, j->dur, &porque);
    pthread_mutex_lock(&mu);
    j->passo = ps;
    pthread_mutex_unlock(&mu);
    printf("[miniatura] %s %s %dx%d %d-bit%s, %d keyframes; %s, %d slots\n",
           i->formato, i->codec, i->largura, i->altura, i->bits, i->hdr ? " HDR" : "", i->chaves,
           porque, (j->n + ps - 1) / ps);
    fflush(stdout);
  }

  while (!j->parar) {
    // Pauses: the player is not showing this title, or is buffering / opening.
    if ((Sint32)(SDL_GetTicks() - batida) > 6000) { mini_motor_soltar_decoder(m); dormirJ(j, 500); continue; }
    if (video_bufferando_ms() > 0 || !video_pronto() || playerReabrindo()) {
      if (playerReabrindo()) reabriuEm = SDL_GetTicks() | 1u;
      mini_motor_soltar_decoder(m); dormirJ(j, 700); continue;
    }
    if (reabriuEm && SDL_GetTicks() - reabriuEm < ASSENTAR_MS) { dormirJ(j, 500); continue; }
    reabriuEm = 0;
    // Memory before every frame.
    long disp = memDisponivelKB();
    long precisa = (long)(mini_motor_memoria(m, threads) / 1024);
    if (disp >= 0 && disp < PISO_KB + precisa) {
      int dts = video_dts_estado() == VIDEO_DTS_PREPARANDO || video_dts_estado() == VIDEO_DTS_CONVERTIDO;
      // Under the floor itself the decoder's memory goes back to the TV; above
      // it the decoder stays open (reopening costs its whole set again).
      MiniDecMem dm; mini_motor_decoder_mem(m, &dm);
      int fecha = disp < PISO_KB && dm.aberto;
      if (fecha) mini_motor_soltar_decoder(m);
      // One line when it starts, then at most one every 30 s.
      if (!ultimaPausaLog || SDL_GetTicks() - ultimaPausaLog > 30000) {
        printf("[miniatura] paused: low memory (free %ld MB, next tile needs %ld MB + floor %ld MB, decoder %s%s)%s\n",
               disp / 1024, precisa / 1024, PISO_KB / 1024,
               fecha ? "closed" : dm.aberto ? "kept open" : "not open",
               dts ? ", DTS converting" : "", pausasCaladas ? ", still waiting" : "");
        fflush(stdout);
        ultimaPausaLog = SDL_GetTicks(); pausasCaladas = 0;
      } else pausasCaladas++;
      dormirJ(j, PAUSA_MEM_MS);
      continue;
    }
    ultimaPausaLog = 0; pausasCaladas = 0;

    // Speed tier from what tiles cost here (top of the file).
    if (nJanela >= 3) {
      unsigned long med = 0;
      for (int q = 0; q < nJanela; q++) med += janela[q];
      med /= (unsigned long)nJanela;
      int nv = med > 1500;
      if (nv != nivel) {
        printf("[miniatura] %lu ms a tile (no DTS): %s\n", med,
               nv ? "slow TV, scrub point, chapters, near the playhead, every 5 min" : "the whole film");
        fflush(stdout);
        pthread_mutex_lock(&mu); nivel = nv; pthread_mutex_unlock(&mu);
      }
    }
    // The film first: a short buffer (where the player tells it) waits,
    // unless someone is scrubbing and waiting for that picture.
    { double bf = video_buffer_fim(), pos = video_pos();
      int scrub;
      pthread_mutex_lock(&mu); scrub = alvoScrub >= 0 && (Sint32)(SDL_GetTicks() - alvoTick) < 4000; pthread_mutex_unlock(&mu);
      if (bf > 0.5 && bf - pos < 8.0 && !scrub) { dormirJ(j, 500); continue; } }
    // Kept on this TV as it fills, so a closed app or a Home does not lose it.
    { int nv; pthread_mutex_lock(&mu); nv = j->novos; pthread_mutex_unlock(&mu);
      if (nv < novosSalvos) novosSalvos = 0;          // a save went through: j->novos was zeroed
      if (nv - novosSalvos >= 120 && fp[0]) { cacheSalvar(j, fp); novosSalvos = nv; } }   // failed: next try 120 tiles on

    int classe = 0, k, k2 = -1, c2 = 0;
    long ph = (long)(video_pos() * 1000.0);
    pthread_mutex_lock(&mu);
    k = proximo(j, ph, &classe);
    if (k >= 0) {
      // The slot after this one, for the prefetch: same order, this one taken.
      unsigned char f0 = j->falhas[k];
      j->falhas[k] = 99;
      k2 = proximo(j, ph, &c2);
      j->falhas[k] = f0;
    }
    long tol = (long)j->passo * BASE_MS / 2;
    int limitado = nivel > 0;
    pthread_mutex_unlock(&mu);
    // Nothing to make now: done, or (a slow device) waiting for a scrub point
    // or a chapter list; the decoder's memory is let go meanwhile.
    if (k < 0) { if (!limitado) break; mini_motor_soltar_decoder(m); dormirJ(j, 700); continue; }
    long alvo = k * BASE_MS;
    if (alvo > j->dur - 1) alvo = j->dur - 1;
    {
      long alvo2 = k2 >= 0 ? k2 * BASE_MS : -1;
      if (alvo2 > j->dur - 1) alvo2 = j->dur - 1;
      mini_motor_proximo(m, alvo2, tol);
    }

    // Keyframe shared with a slot already made: copy it, no decode.
    long kf = mini_motor_chave(m, alvo, tol);
    int irmao = -1;
    if (kf >= 0) {
      pthread_mutex_lock(&mu);
      for (int d = 1; d <= 6 && irmao < 0; d++) {
        if (pronto(j, k - d) && labs(j->tiles[k - d].pts - kf) < 50) irmao = k - d;
        else if (pronto(j, k + d) && labs(j->tiles[k + d].pts - kf) < 50) irmao = k + d;
      }
      if (irmao >= 0) {
        unsigned char *c = malloc((size_t)j->tiles[irmao].n);
        if (c) { memcpy(c, j->tiles[irmao].jpg, (size_t)j->tiles[irmao].n);
                 j->tiles[k] = (Tile){ c, j->tiles[irmao].n, j->tiles[irmao].pts }; j->feitos++; j->novos++; }
        else irmao = -1;
      }
      pthread_mutex_unlock(&mu);
      if (irmao >= 0) continue;
    }

    unsigned char *jpg = NULL; int nj = 0; MiniQuadro q;
    long antes = memDisponivelKB();
    if (mini_motor_quadro(m, alvo, tol, threads, &j->parar, &jpg, &nj, &q, erro, sizeof erro) < 0) {
      if (j->parar) break;
      printf("[miniatura] slot %d (%lds) failed: %s\n", k, alvo / 1000, erro); fflush(stdout);
      pthread_mutex_lock(&mu); j->falhas[k]++; pthread_mutex_unlock(&mu);
      if (++seguidas >= 3) {
        printf("[miniatura] 3 failures in a row: waiting 30 s\n"); fflush(stdout);
        mini_motor_soltar_decoder(m); dormirJ(j, 30000); seguidas = 0;
      }
      if (l->falhas >= 6) { printf("[miniatura] source unreachable: stopped\n"); break; }
      continue;
    }
    seguidas = 0;
    long depois = memDisponivelKB();
    pthread_mutex_lock(&mu);
    if (!j->tiles[k].jpg) {
      j->tiles[k] = (Tile){ jpg, nj, q.ptsMs }; jpg = NULL; j->feitos++; j->novos++;
      if (j == job) estado = SEEKR_PRONTO;
    }
    int f = j->feitos, n = (j->n + j->passo - 1) / j->passo;
    pthread_mutex_unlock(&mu);
    free(jpg);
    feitosAqui++; somaMs += q.totalMs;
    { int de = video_dts_estado();   // timed only when DTS is not converting
      if (de != VIDEO_DTS_PREPARANDO && de != VIDEO_DTS_CONVERTIDO) {
        janela[iJanela] = q.totalMs; iJanela = (iJanela + 1) % 8; if (nJanela < 8) nJanela++; } }
    // One line per tile while the first window fills, then one every 20.
    if (feitosAqui <= 20 || feitosAqui % 20 == 0) {
      printf("[miniatura] slot %ld s (step %d) frame %lds decode %ums total %ums, read %ld KB in %d request(s)",
             alvo / 1000, classe, q.ptsMs / 1000, q.decodMs, q.totalMs, q.bytesLidos / 1024, q.pedidos);
      if (q.adiantadoKB) printf(" + %ld KB ahead", q.adiantadoKB);
      printf(", free %ld->%ld MB, rss %ld MB, %d/%d done\n", antes / 1024, depois / 1024, rssKB() / 1024, f, n);
    }
    // Black bars: a line when the bars seen change (a new scene ratio), and a count every 60 tiles.
    if (q.corteFonte >= 0 && q.corteFonte <= 4) corteN[q.corteFonte]++;
    corteTiles++;
    { int muda = 0, tol = q.srcH / 50 > 4 ? q.srcH / 50 : 4;
      for (int b = 0; b < 4; b++) if (abs(q.barras[b] - corteLog[b]) > tol) muda = 1;
      if (muda && (q.corteFonte == 1 || q.corteFonte == 2)) {
        int cw = q.srcW - q.barras[2] - q.barras[3], ch = q.srcH - q.barras[0] - q.barras[1];
        printf("[miniatura] crop: frame %lds bars %d/%d/%d/%d of %dx%d (%.2f:1)%s, filled to 16:9\n", q.ptsMs / 1000,
               q.barras[0], q.barras[1], q.barras[2], q.barras[3], q.srcW, q.srcH, ch > 0 ? (double)cw / ch : 0.0,
               q.corteFonte == 2 ? ", uneven: the larger on both sides" : "");
        memcpy(corteLog, q.barras, sizeof corteLog);
      }
      if (corteTiles % 60 == 0)
        printf("[miniatura] crop: %d tiles, seen %d, uneven %d, dark kept usual bars %d, dark not cut %d\n",
               corteTiles, corteN[1], corteN[2], corteN[3], corteN[4]); }
    fflush(stdout);
    // What the decoder holds, counted (logged when it changes by 1 MB or more).
    { MiniDecMem dm; mini_motor_decoder_mem(m, &dm);
      long t = (long)((dm.quadros + dm.tabelas) / 1024);
      if (dm.aberto && t > 0 && labs(t - decLogKB) >= 1024) {
        printf("[miniatura] decoder holds %ld MB: pictures %ld MB (counted), tables ~%ld MB, %d placeholder reference(s)\n",
               t / 1024, (long)(dm.quadros / 1048576), (long)(dm.tabelas / 1048576), dm.falsas);
        decLogKB = t;
      } }
    dormirJ(j, INTERVALO_MS);
  }
  if (feitosAqui) {
    printf("[miniatura] made %d tile(s), %lu ms average, %lld MB read\n", feitosAqui,
           somaMs / (unsigned long)feitosAqui, mini_motor_lidos(m) / 1048576);
    printf("[miniatura] crop: %d tiles, seen %d, uneven %d, dark kept usual bars %d, dark not cut %d\n",
           corteTiles, corteN[1], corteN[2], corteN[3], corteN[4]);
  }
  goto fim;
semPrevia:
  pthread_mutex_lock(&mu);
  if (j == job && !j->feitos) estado = SEEKR_SEM_PREVIA;
  pthread_mutex_unlock(&mu);
fim:
  if (m) mini_motor_fechar(m);
  if (fp[0]) cacheSalvar(j, fp);
  fflush(stdout);
  free(l);
  pthread_mutex_lock(&mu);
  j->vivo = 0;
  soltarJob(j);
  pthread_mutex_unlock(&mu);
  free(w);
  return NULL;
}
#else
// Built without FFmpeg (NV_TPK40_SEM_FFMPEG=1 / NV_TPK_SEM_DTS=1): nothing can be decoded.
static void *trabalhar(void *u) {
  Trabalho *w = u;
  pthread_mutex_lock(&mu);
  if (w->j == job) estado = SEEKR_SEM_PREVIA;
  w->j->vivo = 0;
  soltarJob(w->j);
  pthread_mutex_unlock(&mu);
  free(w);
  return NULL;
}
#endif

// ------------------------------------------------------------------ title lifecycle
void seekr_pedir(const char *imdb, int t, int e, long durMs) {
  const char *url = video_url_atual();
  Trabalho *w;
  Job *j;
  pthread_t f;
  // Tizen 4-5.5 (NuvioTpk40) makes thumbnails too since 25/11 (owner): those
  // TVs are the ones the slow-TV limit (top of the file) is for.
  if (!url || !*url) return;
#ifdef NV_ANDROID
  if (hwTitulo && strcmp(hwUrl, url)) hwSoltar();          // another title: the hardware engine lets go
  if (hwTitulo && miniatura_provedor()->estado() == SEEKR_SEM_PREVIA) {
    // The playing file was not usable there (codec, Dolby Vision profile, open failed): this file's CPU route.
    printf("[miniatura] hardware engine gave up on this title: CPU route\n"); fflush(stdout);
    hwSoltar();
  }
  if (!hwTitulo && ajustes_miniatura_gpu() && miniatura_provedor() && strcmp(urlAtual, url)) {
    // The pre-warm decides: still running -> wait for the next heartbeat (at most HW_DECIDIR_MS); ended without a
    // decoder (playback had started) -> this file's CPU route at once, never a title idle until a pause.
    static char decidindo[NV_MEDIA_URL_MAX];
    static Uint32 decidindoDesde;
    int a = miniatura_hw_aceita(url);
    if (a < 0) {
      if (strcmp(decidindo, url)) { snprintf(decidindo, sizeof decidindo, "%s", url); decidindoDesde = SDL_GetTicks(); }
      if (SDL_GetTicks() - decidindoDesde < HW_DECIDIR_MS) return;
      a = 0;
    }
    decidindo[0] = 0;
    if (a > 0) {
      desligarCpu();                                      // keep the prewarm for hardware adoption
      hwTitulo = 1; snprintf(hwUrl, sizeof hwUrl, "%s", url);
      printf("[miniatura] title on the hardware engine (decoder created while opening)\n"); fflush(stdout);
    } else {
      printf("[miniatura] no hardware decoder from the opening load: CPU route for this title\n"); fflush(stdout);
    }
  }
  if (hwTitulo) { hwPedir(imdb, t, e, durMs, url); return; }
#endif
  pthread_mutex_lock(&mu);
  batida = SDL_GetTicks();
  // Same title still on screen: only the heartbeat.
  if (urlAtual[0] && !strcmp(urlAtual, url) && labs(durAtual - durMs) < 3000) { pthread_mutex_unlock(&mu); return; }
  pthread_mutex_unlock(&mu);
  seekr_desligar();                        // the previous title's worker saves its set and ends
  pthread_mutex_lock(&mu);
  snprintf(urlAtual, sizeof urlAtual, "%s", url);
  durAtual = durMs;
  batida = SDL_GetTicks();
  if (!strncmp(url, "http://127.0.0.1", 16) || strstr(url, ".m3u8") || durMs < 60000) {
    estado = SEEKR_SEM_PREVIA; pthread_mutex_unlock(&mu); return;
  }
  pthread_mutex_unlock(&mu);
  j = calloc(1, sizeof *j);
  w = calloc(1, sizeof *w);
  int n = (int)((durMs - 1) / BASE_MS + 1);
  if (j) { j->tiles = calloc((size_t)n, sizeof *j->tiles); j->falhas = calloc((size_t)n, 1); }
  if (!j || !w || !j->tiles || !j->falhas) {
    if (j) { free(j->tiles); free(j->falhas); }
    free(j); free(w);
    return;
  }
  j->n = n; j->dur = durMs; j->refs = 2; j->vivo = 1;
  w->j = j;
  snprintf(w->url, sizeof w->url, "%s", url);
  snprintf(w->cab, sizeof w->cab, "%s", video_cabecalhos() ? video_cabecalhos() : "");
  (void)imdb; (void)t; (void)e;
  pthread_mutex_lock(&mu);
  j->g = ++geracao;
  job = j;
  nivel = 0;            // each title measures its own cost per tile
  estado = SEEKR_BUSCANDO;
  alvoScrub = -1;
  pthread_mutex_unlock(&mu);
  {
    static int dispositivo;          // once per run: what this device has
    if (!dispositivo) {
      dispositivo = 1;
      printf("[miniatura] device: RAM %ld MB, %d CPU core(s), MemAvailable %ld MB\n",
             memTotalMB(), nucleos(), memDisponivelKB() / 1024);
    }
  }
  printf("[miniatura] new title: %ld min\n", durMs / 60000);
  fflush(stdout);
  if (pthread_create(&f, NULL, trabalhar, w) == 0) pthread_detach(f);
  else {
    pthread_mutex_lock(&mu);
    j->vivo = 0; soltarJob(j);            // the worker's reference
    estado = SEEKR_SEM_PREVIA;
    pthread_mutex_unlock(&mu);
    free(w);
  }
}

static void desligarCpu(void);
void seekr_desligar(void) {
#ifdef NV_ANDROID
  hwSoltar();
#endif
  desligarCpu();
}

static void desligarCpu(void) {
  // The worker keeps its own reference: it saves the set to Drive and frees it.
  pthread_mutex_lock(&mu);
  if (job) { job->parar = 1; soltarJob(job); job = NULL; }
  geracao++;
  urlAtual[0] = 0; durAtual = 0; nCap = 0;
  estado = SEEKR_DESLIGADO;
  pthread_mutex_unlock(&mu);
}

// ------------------------------------------------------------------ seekr.h surface
int seekr_estado(void) {
  int r;
#ifdef NV_ANDROID
  if (hwTitulo) return miniatura_provedor()->estado();
#endif
  pthread_mutex_lock(&mu); r = estado; pthread_mutex_unlock(&mu); return r;
}
int seekr_tem_chave(void) { return 1; }          // nothing to configure: made on this TV
void seekr_definir_chave(const char *c) { (void)c; }
void seekr_chave_propria(int p) { (void)p; }
int seekr_validar(const char *c) { (void)c; return 1; }
void seekr_tentar_novamente(void) {}
void seekr_definir_ajuste_ms(long ms) { (void)ms; }   // frames of this very file: no sync offset
void seekr_ocioso(void) {
#ifdef NV_ANDROID
  if (hwTitulo) miniatura_provedor()->ocioso();
#endif
  // One line per scrub (owner 28/11, log 4: the lag diagnosis).
  if (estN || estAdiadas > 0 || estCheio) {
    printf("[miniatura] scrub uploads: %d (%.1f ms in all, worst %.1f ms), past the frame budget %d, no free slot %d\n",
           estN, estMs, estPior, estAdiadas > 0 ? estAdiadas : 0, estCheio);
    fflush(stdout);
  }
  estN = estAdiadas = estCheio = 0; estMs = estPior = 0.0;
}
void seekr_uso(SeekrUso *u) { if (u) memset(u, 0, sizeof *u); }
const char *seekr_estado_rotulo(int est) {
#ifdef NV_ANDROID
  if (hwTitulo) return miniatura_provedor()->rotulo(est);
#endif
  switch (est) {
    case SEEKR_BUSCANDO: return "Buscando miniaturas";
    case SEEKR_PRONTO: return "Miniaturas disponíveis";
    case SEEKR_SEM_PREVIA: return "Este título não tem miniaturas";
    default: return "Miniaturas não solicitadas";
  }
}
int seekr_horario_local(long long utc, char *saida, size_t tamanho) {
  struct tm local; time_t t = (time_t)utc;
  if (!saida || !tamanho) return 0;
  saida[0] = 0;
  if (utc <= 0 || !localtime_r(&t, &local)) return 0;
  return strftime(saida, tamanho, "%d/%m %H:%M", &local) != 0;
}

// Display side (draw thread only): a few textures keyed by slot.
// `visto`: when it was last handed out to be drawn. A slot handed out in the last
// SLOT_EM_TELA_MS is on screen (the strip, the chapter row and the held frame all
// ask in one frame) and is never refilled under it: refilling it made one card
// draw another's picture, the chapter row's twitch (owner 27/11).
typedef struct { GLuint tex; int slot, w, h; unsigned g; Uint32 uso, visto; } Slot;
#define SLOT_EM_TELA_MS 250u
static Slot slots[SLOTS];
static Uint32 relogioUso;
static int quadroVelho;
int seekr_quadro_velho(void) {
#ifdef NV_ANDROID
  if (hwTitulo) return miniatura_provedor()->quadro_velho();
#endif
  return quadroVelho;
}

static int slotTex(int k, unsigned g) {
  for (int i = 0; i < SLOTS; i++) if (slots[i].tex && slots[i].slot == k && slots[i].g == g) return i;
  return -1;
}
// Hands slot i out to be drawn this frame.
static GLuint slotUsar(int i) {
  slots[i].uso = ++relogioUso; slots[i].visto = SDL_GetTicks() | 1u;
  return slots[i].tex;
}
// The slot a new tile may fill: an empty one, else the least recently used
// that is neither in `proteger` nor on screen. -1: every slot is in use.
static int slotLivre(unsigned g, const int *proteger, int np) {
  Uint32 agora = SDL_GetTicks();
  int alvo = -1;
  for (int i = 0; i < SLOTS; i++) {
    int prot = 0;
    if (!slots[i].tex) return i;
    for (int q = 0; q < np; q++) if (slots[i].g == g && slots[i].slot == proteger[q]) prot = 1;
    if (prot || (slots[i].visto && agora - slots[i].visto < SLOT_EM_TELA_MS)) continue;
    if (alvo < 0 || slots[i].uso < slots[alvo].uso) alvo = i;
  }
  return alvo;
}

static unsigned subQuadro;          // the frame (gfx_quadro_n) the counts below are for
static int subN; static double subMs;

// Uploads tile k (JPEG -> texture), keeping the slots in `proteger`. Draw thread.
// `urgente`: the landing, past the budget. 1 = uploaded.
static int subir(int k, unsigned g, const int *proteger, int np, int urgente) {
  unsigned char *copia = NULL; int n = 0;
  if (subQuadro != gfx_quadro_n) { subQuadro = gfx_quadro_n; subN = 0; subMs = 0.0; }
  if (!urgente && subN > 0 && (subN >= SUBIR_MAX || subMs >= SUBIR_MS)) { estAdiadas++; return 0; }
  int alvo = slotLivre(g, proteger, np);
  if (alvo < 0) { estCheio++; return 0; }            // all on screen: it waits for a free one
  Uint64 t0 = SDL_GetPerformanceCounter();
  pthread_mutex_lock(&mu);
  if (job && job->g == g && pronto(job, k) && (copia = malloc((size_t)job->tiles[k].n)) != NULL) {
    memcpy(copia, job->tiles[k].jpg, (size_t)job->tiles[k].n); n = job->tiles[k].n;
  }
  pthread_mutex_unlock(&mu);
  if (!copia) return 0;
  int w0 = 0, h0 = 0;
  SDL_Surface *s = jpeg_rapido_carregar_mem(copia, (size_t)n, 1 << 20, &w0, &h0);
  if (!s) { SDL_RWops *rw = SDL_RWFromConstMem(copia, n); s = rw ? IMG_Load_RW(rw, 1) : NULL; }
  free(copia);
  if (!s) return 0;
  if (s->format->format != SDL_PIXELFORMAT_ABGR8888) {
    SDL_Surface *c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);
    SDL_FreeSurface(s); s = c;
    if (!s) return 0;
  }
  int novo = !slots[alvo].tex;
  if (novo) glGenTextures(1, &slots[alvo].tex);
  glBindTexture(GL_TEXTURE_2D, slots[alvo].tex);
  if (SDL_MUSTLOCK(s)) SDL_LockSurface(s);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  // A reused slot of the same size is refilled in place (no reallocation).
  if (!novo && slots[alvo].w == s->w && slots[alvo].h == s->h)
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, s->w, s->h, GL_RGBA, GL_UNSIGNED_BYTE, s->pixels);
  else {
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, s->w, s->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, s->pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    slots[alvo].w = s->w; slots[alvo].h = s->h;
  }
  if (SDL_MUSTLOCK(s)) SDL_UnlockSurface(s);
  gfx_tex_esquecer(0);
  SDL_FreeSurface(s);
  slots[alvo].slot = k; slots[alvo].g = g; slots[alvo].uso = ++relogioUso; slots[alvo].visto = 0;
  { double ms = (double)(SDL_GetPerformanceCounter() - t0) * 1000.0 / (double)SDL_GetPerformanceFrequency();
    subN++; subMs += ms; estN++; estMs += ms; if (ms > estPior) estPior = ms; }
  return 1;
}

// Nearest slot with a tile within `raio` slots of k (-1 none). Caller holds mu.
static int vizinho(const Job *j, int k, int raio) {
  for (int d = 0; d <= raio; d++) {
    if (pronto(j, k + d)) return k + d;
    if (d && pronto(j, k - d)) return k - d;
  }
  return -1;
}

double seekr_encaixe(double posSeg, double de, double ate) {
#ifdef NV_ANDROID
  if (hwTitulo) return miniatura_provedor()->encaixe(posSeg, de, ate);
#endif
  double r = -1.0;
  long pos = (long)(posSeg * 1000.0), lo = (long)(de * 1000.0), hi = (long)(ate * 1000.0);
  pthread_mutex_lock(&mu);
  if (job) {
    int m = -1;
    // Nearest made tile in range (the later one on a tie, as vizinho).
    for (int k = 0; k < job->n; k++) {
      if (!pronto(job, k) || job->tiles[k].pts < lo || job->tiles[k].pts > hi) continue;
      if (m < 0 || labs(job->tiles[k].pts - pos) <= labs(job->tiles[m].pts - pos)) m = k;
    }
    // While tiles are still being made, a far one only stands in for this spot.
    if (m >= 0 && (!job->vivo || labs(job->tiles[m].pts - pos) <= 10000L)) r = job->tiles[m].pts / 1000.0;
  }
  pthread_mutex_unlock(&mu);
  return r;
}

// The made tile whose pts is t (a landing, seekr_encaixe), -1 none. Caller holds mu.
static int exato(const Job *j, long pos) {
  int k = (int)(pos / BASE_MS);
  for (int d = -3; d <= 3; d++)
    if (pronto(j, k + d) && labs(j->tiles[k + d].pts - pos) <= 50L) return k + d;
  return -1;
}

// `lado` (a reel side card, seekr_quadro_lado): within the upload budget, and
// never another card's picture in its place (owner 28/11, log 4).
static int quadrosEm(double posSeg, int n, GLuint *texs, double *cueSeg, int lado) {
#ifdef NV_ANDROID
  if (hwTitulo) {
    if (lado) return miniatura_provedor()->quadro_lado(posSeg, texs, cueSeg);   // the target stays the landing
    hwPosMs = (long)(posSeg * 1000.0); hwPosTick = SDL_GetTicks();   // the scrub point, sent with the next pedir
    return miniatura_provedor()->quadros(posSeg, n, texs, cueSeg);
  }
#endif
  int quer[3], nq = 0, i, achou = 0, atualK = -1, antes = -1, depois = -1, longe = 0;
  unsigned g = 0;
  if (n < 1) return 0;
  if (n > 3) n = 3;
  for (i = 0; i < n; i++) { texs[i] = 0; if (cueSeg) cueSeg[i] = -1.0; }
  long pos = (long)(posSeg * 1000.0);
  pthread_mutex_lock(&mu);
  // The person is looking here: it becomes the first thing to make.
  alvoScrub = pos; alvoTick = SDL_GetTicks();
  if (!job) { pthread_mutex_unlock(&mu); return 0; }
  g = job->g;
  int k = (int)((pos + BASE_MS / 2) / BASE_MS);
  if (k >= job->n) k = job->n - 1;
  if (k < 0) k = 0;
  atualK = exato(job, pos);                        // a landing: its own tile (owner 28/11)
  if (atualK < 0) atualK = vizinho(job, k, job->n); // nearest made tile, however far (owner 27/11)
  // Dimmed when it is not this spot's own slot on the title's grid.
  longe = atualK >= 0 && labs(job->tiles[atualK].pts - pos) > 50L && abs(atualK - k) > (job->passo > 0 ? job->passo : DEZ);
  if (atualK >= 0) {
    // Strip neighbours: the nearest made tile on each side, however far: a
    // made picture is always shown, never the plain card (owner 27/11).
    for (int d = 1; atualK - d >= 0 && antes < 0; d++) if (pronto(job, atualK - d)) antes = atualK - d;
    for (int d = 1; atualK + d < job->n && depois < 0; d++) if (pronto(job, atualK + d)) depois = atualK + d;
    quer[nq++] = atualK;
    if (n > 1 && antes >= 0) quer[nq++] = antes;
    if (n > 1 && depois >= 0) quer[nq++] = depois;
    if (cueSeg) {
      if (n == 1) cueSeg[0] = job->tiles[atualK].pts / 1000.0;
      else {
        cueSeg[0] = antes >= 0 ? job->tiles[antes].pts / 1000.0 : -1.0;
        cueSeg[1] = job->tiles[atualK].pts / 1000.0;
        cueSeg[2] = depois >= 0 ? job->tiles[depois].pts / 1000.0 : -1.0;
      }
    }
  }
  pthread_mutex_unlock(&mu);
  // Every missing one this frame, the current one first (a few ms each). One
  // per frame left the sides on the plain card for as long as the centre kept
  // changing, i.e. for the whole scrub (owner 27/11).
  // The centre past the budget (it is the landing), the sides within it.
  for (i = 0; i < nq; i++) if (slotTex(quer[i], g) < 0) subir(quer[i], g, quer, nq, i == 0 && !lado);
  quadroVelho = longe;                               // not this spot's own tile yet: shown dimmed
  if (atualK >= 0) {
    int ordem[3] = { n == 1 ? atualK : antes, atualK, depois };
    int no = n == 1 ? 1 : 3;
    for (i = 0; i < no; i++) {
      int sl = ordem[i] >= 0 ? slotTex(ordem[i], g) : -1;
      if (sl >= 0) { texs[i] = slotUsar(sl); if (ordem[i] == atualK) achou = 1; }
    }
  }
  if (!achou && !lado) {
    // Not made yet (or still uploading): the last one shown, marked as old.
    int m = -1, c = n == 1 ? 0 : 1;
    for (i = 0; i < SLOTS; i++) if (slots[i].tex && slots[i].g == g && (m < 0 || slots[i].uso > slots[m].uso)) m = i;
    if (m >= 0) { texs[c] = slotUsar(m); achou = 1; quadroVelho = 1; }
  }
  return achou;
}
int seekr_quadros(double posSeg, int n, GLuint *texs, double *cueSeg) { return quadrosEm(posSeg, n, texs, cueSeg, 0); }
int seekr_quadro_lado(double posSeg, GLuint *tex, double *cueSeg) { return quadrosEm(posSeg, 1, tex, cueSeg, 1); }

// Loads the tile seekr_quadros(posSeg) would show, within the budget, without
// drawing it or moving the tile maker's target: the reel asks for the tiles
// around the next landing on frames with budget left (owner 28/11, log 4).
void seekr_preparar(double posSeg) {
#ifdef NV_ANDROID
  if (hwTitulo) { miniatura_provedor()->preparar(posSeg); return; }
#endif
  int k, a = -1; unsigned g = 0;
  long pos = (long)(posSeg * 1000.0);
  if (subQuadro == gfx_quadro_n && (subN >= SUBIR_MAX || subMs >= SUBIR_MS)) return;
  pthread_mutex_lock(&mu);
  if (job && job->n > 0) {
    g = job->g;
    k = (int)((pos + BASE_MS / 2) / BASE_MS);
    if (k >= job->n) k = job->n - 1;
    if (k < 0) k = 0;
    a = exato(job, pos);
    if (a < 0) a = vizinho(job, k, job->n);
  }
  pthread_mutex_unlock(&mu);
  if (a >= 0 && slotTex(a, g) < 0) subir(a, g, NULL, 0, 0);   // the budget was checked above
}

void seekr_capitulos(const double *iniSeg, int n, double durSeg) {
  pthread_mutex_lock(&mu);
  if (n > CAP_MAX) n = CAP_MAX;
  nCap = n < 2 ? 0 : n;
  for (int i = 0; i < nCap; i++) {
    capIni[i] = (long)(iniSeg[i] * 1000.0);
    capFim[i] = i + 1 < nCap ? (long)(iniSeg[i + 1] * 1000.0) : (long)(durSeg * 1000.0);
  }
  pthread_mutex_unlock(&mu);
}

// The chapter row: one texture per chapter in idx[] (0 = its picture is not
// made yet: the row draws a plain tile, never a spinner). The tiles are tiny
// JPEGs already in memory; at most two become textures per call, the ones
// asked first first, so the row is filled within a few frames of opening and
// a slide never waits (the caller asks for one card past each edge).
int seekr_capitulo_quadros(const int *idx, int n, GLuint *texs) {
#ifdef NV_ANDROID
  if (hwTitulo) {
    int i, any = 0;
    if (n > 16) n = 16;
    for (i = 0; i < n; i++) {
      long ms = -1;
      texs[i] = 0;
      pthread_mutex_lock(&mu);
      if (idx[i] >= 0 && idx[i] < nCap) ms = capIni[idx[i]] + CAP_DENTRO_MS;
      pthread_mutex_unlock(&mu);
      // within the upload budget, as the CPU route's row (owner 28/11)
      if (ms >= 0 && miniatura_provedor()->quadro_lado(ms / 1000.0, &texs[i], NULL) && texs[i]) any = 1;
    }
    return any;
  }
#endif
  int kk[16], pro[16], np = 0, i, subidos = 0;
  unsigned g;
  if (n > 16) n = 16;
  for (i = 0; i < n; i++) texs[i] = 0;
  pthread_mutex_lock(&mu);
  if (!job) { pthread_mutex_unlock(&mu); return 0; }
  g = job->g;
  for (i = 0; i < n; i++) { kk[i] = capTile(job, idx[i]); if (kk[i] >= 0) pro[np++] = kk[i]; }
  pthread_mutex_unlock(&mu);
  for (i = 0; i < n; i++) {
    int sl;
    if (kk[i] < 0) continue;
    sl = slotTex(kk[i], g);
    if (sl < 0 && subidos < 2) { subir(kk[i], g, pro, np, 0); subidos++; sl = slotTex(kk[i], g); }
    if (sl >= 0) texs[i] = slotUsar(sl);
  }
  return 1;
}

GLuint seekr_quadro(double posSeg, double *cueSeg) {
  GLuint t = 0;
  seekr_quadros(posSeg, 1, &t, cueSeg);
  return t;
}

#ifdef NV_SHOT_HOOKS
void seekr_shot(int est, const GLuint *t, const double *cue, int velho) { (void)est; (void)t; (void)cue; (void)velho; }
#endif

#endif // NV_MINIATURAS
