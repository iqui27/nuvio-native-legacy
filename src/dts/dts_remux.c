#ifdef NV_TPK
/* DTS / TrueHD -> Dolby Digital remux for the Samsung .tpk. See dts_remux.h and
 * docs/features/dts/README.md.
 *
 * What the PC prototype proved on the host, kept here:
 *  - VIDEO is never decoded: packets go to the muxer byte for byte. Matroska
 *    stores PTS only and there is no software video decoder to learn the
 *    reorder depth, so DTS = min(pts[n..n+LOOK]) - LOOK*frame, from an 8-packet
 *    lookahead. It depends only on the packets themselves, so a segment made
 *    alone and the same span of a continuous run get the same DTS.
 *  - Segments are cut in DECODE order at keyframes of the container index
 *    (open GOP: leading pictures after a CRA belong to the CRA's segment).
 *  - AUDIO is placed sample-exactly: container ticks are coarse (Matroska 1 ms)
 *    and the first frames after a seek can carry a stale timestamp (TrueHD), so
 *    each frame only narrows a window for the offset; the window is snapped to
 *    the codec frame grid and LOCKED, and from there the position is offset +
 *    samples counted. Only a jump > 100 ms resyncs.
 *  - AC3 frames sit on ONE global grid (n * 1536 samples from t = 0), so the
 *    audio cut at a segment boundary is the same in every run.
 *  - One fixed timeline: +10 s output offset, the muxer's own negative-time
 *    shift disabled (it shifted each run by a different amount).
 *
 * New here: a generator CONTINUES from segment N to N+1 without seeking. The
 * packets read past a boundary stay queued, tagged with their segment, and the
 * codec state carries on, so consecutive HLS segments cost no extra download.
 * A fresh start (first segment, seek, parallel request) seeks straight to the
 * segment's keyframe; its first audio frames are silence until the decoder
 * has real samples (~0.1 s), which is fine at a seek. */
#include "dts_remux.h"
#include "dts_engine.h"
#include "dts_qcap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Real code only in the Samsung .tpk build with FFmpeg (and the host smoke
 * test). webOS also defines NV_DTS_FFMPEG but never remuxes: stubs there keep
 * its binary as it was. */
#include "../audiooffset.h"
#include <stdatomic.h>
static atomic_int audioOffsetMs;
void dts_remux_set_audio_offset_ms(int ms) { atomic_store(&audioOffsetMs, audio_offset_ms(ms)); }

#if !defined(NV_DTS_FFMPEG) || !(defined(NV_TPK) || defined(NV_DTS_REMUX_TEST))
int dts_remux_available(void) { return 0; }
DtsRemux *dts_remux_open(const char *u, const char *h, int t, int s, double g, volatile int *c, char *err, size_t n) {
  (void)u; (void)h; (void)t; (void)s; (void)g; (void)c;
  if (err && n) snprintf(err, n, "converter not built");
  return NULL;
}
DtsRemux *dts_remux_new(volatile int *c) { (void)c; return NULL; }
int dts_remux_probe(DtsRemux *r, const char *u, const char *h, int t, int s, double g, char *err, size_t n) {
  (void)r; (void)u; (void)h; (void)t; (void)s; (void)g;
  if (err && n) snprintf(err, n, "converter not built");
  return -1;
}
const DtsRemuxInfo *dts_remux_info(const DtsRemux *r) { (void)r; return NULL; }
double dts_remux_segment_start(const DtsRemux *r, int s) { (void)r; (void)s; return 0; }
double dts_remux_segment_duration(const DtsRemux *r, int s) { (void)r; (void)s; return 0; }
int dts_remux_segment_at(const DtsRemux *r, double t) { (void)r; (void)t; return -1; }
double dts_remux_keyframe_before(const DtsRemux *r, double t) { (void)r; return t; }
void dts_remux_cancel(DtsRemux *r) { (void)r; }
void dts_remux_close(DtsRemux *r) { (void)r; }
DtsRemuxGen *dts_remux_gen_new(DtsRemux *r, char *err, size_t n) {
  (void)r; if (err && n) snprintf(err, n, "converter not built"); return NULL;
}
int dts_remux_gen_next(const DtsRemuxGen *g) { (void)g; return -1; }
int dts_remux_gen_run(DtsRemuxGen *g, int s, double t, const char *f, DtsRemuxWrite w, void *o,
                      volatile int *stop, DtsRemuxStats *st, char *err, size_t n) {
  (void)g; (void)s; (void)t; (void)f; (void)w; (void)o; (void)stop; (void)st;
  if (err && n) snprintf(err, n, "converter not built");
  return -1;
}
void dts_remux_gen_free(DtsRemuxGen *g) { (void)g; }
void dts_remux_gen_interrupt(DtsRemuxGen *g) { (void)g; }
double dts_remux_gen_start_s(const DtsRemuxGen *g) { (void)g; return 0; }
void dts_remux_set_queue_budget_mib(int mib) { (void)mib; }
void dts_remux_set_tap(DtsRemuxTap fn, void *op, int stream) { (void)fn; (void)op; (void)stream; }
void dts_remux_set_tap2(DtsRemuxTap fn, void *op, int stream, int stream2) { (void)fn; (void)op; (void)stream; (void)stream2; }
size_t dts_remux_queued_bytes(void) { return 0; }
int dts_remux_queue_budget_mib(void) { return 0; }
#else

#include <math.h>
#include "dts_grade.h"
#include <time.h>
#include <stdarg.h>
#include <pthread.h>
#include <stdatomic.h>
#include <sys/resource.h>
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/audio_fifo.h>
#include <libavutil/channel_layout.h>
#include <libavutil/opt.h>
#include <libavutil/dovi_meta.h>
#include <libswresample/swresample.h>

#define LOOK 8                   /* video DTS lookahead (>= reorder depth) */
#define PREROLL 2                /* encoder frames before the first one sent */
#define WIN_MIN_SRC 2048         /* source samples seen before the anchor locks */
#define MAX_GAP_S 5              /* longer audio holes skip ahead instead of padding */
#define TS_OFFSET_S DTS_REMUX_TS_OFFSET_S /* fixed output offset (design 2.2-4) */
#define VQ_MAX_BYTES (192u << 20)
#define AQ_MAX_BYTES (16u << 20)
#define AQ_MAX_PKTS 16384
#define VQ_MAX_PKTS (1 << 18)
#define QUEUE_BUDGET_MIB 192
/* Encoded audio waiting for its video: in a sane file well under a segment.
 * Audio interleaved this far ahead of its video (or video gone while the audio
 * goes on) fails the run instead of growing until the TV runs out of memory:
 * 60 s is 4.8 MB of AC3 640k. */
#define AQ_MAX_S 60
#define ENGINES_MAX 8
#define UNSET INT64_MIN
#define GRID_LAZY (INT64_MIN + 1) /* b48: the grid starts at the first audio (seek by time) */

static double now_s(clockid_t c) {
  struct timespec t;
  if (clock_gettime(c, &t)) return 0;
  return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

/* FFmpeg's own errors reach the app log, a few per source, with anything that
 * looks like an address cut (the URL never reaches FFmpeg: custom I/O only,
 * but container metadata could still carry one). */
static atomic_int logBudget;
static void avLog(void *avcl, int level, const char *fmt, va_list vl) {
  char line[200], *h;
  (void)avcl;
  if (level > AV_LOG_ERROR || atomic_fetch_sub(&logBudget, 1) <= 0) return;
  vsnprintf(line, sizeof line, fmt, vl);
  if ((h = strstr(line, "://")) != NULL) snprintf(h, sizeof line - (size_t)(h - line), "<cut>\n");
  h = line + strlen(line);
  while (h > line && (h[-1] == '\n' || h[-1] == '\r')) *--h = 0;
  printf("[dts-tpk] ffmpeg: %s\n", line);
  fflush(stdout);
}
static pthread_once_t logOnce = PTHREAD_ONCE_INIT;
static void logInit(void) { av_log_set_callback(avLog); }

typedef struct { AVPacket *p; int seg; } QPkt;
typedef struct { QPkt *v; int n, cap; size_t bytes; } Q;

static atomic_size_t gQueued;
static atomic_size_t gBudget = (size_t)QUEUE_BUDGET_MIB << 20;
void dts_remux_set_queue_budget_mib(int mib) {
  if (mib >= 32 && mib <= 512) atomic_store(&gBudget, (size_t)mib << 20);
}
size_t dts_remux_queued_bytes(void) { return atomic_load(&gQueued); }
int dts_remux_queue_budget_mib(void) { return (int)(atomic_load(&gBudget) >> 20); }
static const char *qFull(const Q *q, size_t add, int video) {
  switch (dtsQcapAdmit(q->bytes, q->n, add, video ? VQ_MAX_BYTES : AQ_MAX_BYTES,
                       video ? VQ_MAX_PKTS : AQ_MAX_PKTS, &gQueued, atomic_load(&gBudget))) {
    case DTS_QCAP_BYTES: return video ? "Video queue full (audio missing?)" : "Audio queue full (video missing?)";
    case DTS_QCAP_PKTS: return "Queue packet limit reached";
    case DTS_QCAP_BUDGET: return "Queue memory budget reached";
    default: return NULL;
  }
}
static int qPush(Q *q, AVPacket *p, int seg, int video) {
  if (qFull(q, (size_t)p->size, video)) return -1;
  /* Reserve atomically: parallel generators must not both admit the last bytes. */
  size_t total = atomic_load(&gQueued), add = (size_t)p->size;
  do {
    size_t budget = atomic_load(&gBudget);
    if (total > budget || add > budget - total) return -1;
  } while (!atomic_compare_exchange_weak(&gQueued, &total, total + add));
  if (q->n == q->cap) {
    int cap = q->cap ? q->cap * 2 : 64;
    QPkt *v = realloc(q->v, (size_t)cap * sizeof *v);
    if (!v) { atomic_fetch_sub(&gQueued, add); return -1; }
    q->v = v; q->cap = cap;
  }
  q->v[q->n].p = p; q->v[q->n].seg = seg; q->n++;
  q->bytes += (size_t)p->size;
  return 0;
}
static AVPacket *qPop(Q *q) {
  AVPacket *p = q->v[0].p;
  q->bytes -= (size_t)p->size;
  atomic_fetch_sub(&gQueued, (size_t)p->size);
  memmove(q->v, q->v + 1, (size_t)(q->n - 1) * sizeof *q->v);
  q->n--;
  return p;
}
static void qClear(Q *q) {
  while (q->n) { AVPacket *p = qPop(q); av_packet_free(&p); }
  q->bytes = 0;
}

struct DtsRemux {
  DtsRemuxInfo info;
  char *url, *headers;
  DtsEngine *probe;                 /* reader of dts_remux_open, handed to the 1st generator */
  int vs, as, mov, stereo;
  int audio_offset_ms;             /* stable across this source's segments and seeks */
  AVCodecParameters *vpar, *apar;
  AVRational vtb, atb, vfps;
  char lang[16];
  int64_t *kf; int nkf;             /* keyframe index (video time base), sorted */
  /* HEVC from Matroska/MP4 (hvcC): its NAL arrays in Annex B and the NAL
   * length size, for dts_remux_hevc_annexb. */
  uint8_t *hvccB; int hvccBN, hvccLen;
  atomic_int gopLogged;             /* GOP line already printed for this source */
  int64_t *segTs, *segB48; double *segS; int nseg;
  double endS;
  pthread_mutex_t lock;
  DtsEngine *engines[ENGINES_MAX]; int nEngines;
  volatile int *extCancel;
  int idxCapped;                    /* the index read hit IDX_BUDGET: no index */
  int cancelled;
};

struct DtsRemuxGen {
  DtsRemux *src;
  DtsEngine *eng;
  atomic_int interrupted;           /* dts_remux_gen_interrupt during this run */
  AVFormatContext *ic;
  AVStream *V, *A;
  AVCodecContext *dec, *enc;
  SwrContext *swr;
  AVChannelLayout swrIn, target; int swrRate, swrFmt;
  AVAudioFifo *fifo;
  AVFrame *fr, *ef;
  AVPacket *pk, *op;
  int frame;                        /* encoder frame size (1536 for AC3) */
  int64_t grid;                     /* 48 kHz position of the next fifo sample */
  int gridLazy;                     /* grid not known yet: set by the first audio placed */
  int64_t lo, hi, cum, off, win;    /* audio anchor, source-rate samples */
  int warm, decoderLogged, layoutWarned;
  long badAudio;
  Q vq, aq;
  int vseg, vstarted;
  int64_t vdur, lastDts;
  int64_t pend[2 * LOOK + 2]; int npend; int64_t lastPop;   /* video DTS: emitted PTS not yet popped */
  int gopKey, gopRasl, gopRadl, gopPkts;   /* GOP diagnostics of this generator's first run (log only) */
  double lastDemuxV;                /* source seconds of the last video packet read */
  int demuxEof, encEof;
  int nextSeg;
  int prog; int64_t progKf, progB48; double progStartS;
  /* muxer kept across consecutive segments (continuity counters run on) */
  AVFormatContext *oc; AVStream *ov, *oa;
  int hevcFix;                      /* this muxer is MPEG-TS and the video is HEVC with hvcC */
  DtsRemuxWrite w; void *wop; int wfail; int64_t bytes;
  /* rolling log, every 30 s of media */
  double logMedia, logCpu, logAudio, logWall, logProc, logBlocked, mediaTotal;
  /* CPU of this generator's work. Requests run on different connection
   * threads, so thread CPU is summed per run, never compared across threads. */
  double audioCpu, cpuAcc, runCpu0;
  int inRun;
};

static void fail(char *err, size_t n, const char *what, int code) {
  char d[64] = "";
  if (!err || !n) return;
  if (code < 0) av_strerror(code, d, sizeof d);
  snprintf(err, n, "%s%s%s", what, d[0] ? ": " : "", d);
}

/* VIDEO CODECS THE CONVERTER TAKES: HEVC and H.264 only. VC-1 and MPEG-2 do
 * not play from the converted TS/HLS on the TV (tested on the S95C), so those
 * files stay on the original, as on master. */
// The automatic match's tap (dts_remux.h).
static pthread_mutex_t tapLock = PTHREAD_MUTEX_INITIALIZER;
static DtsRemuxTap tapFn;
static void *tapOp;
static atomic_int tapStream = -1, tapStream2 = -1;
void dts_remux_set_tap2(DtsRemuxTap fn, void *op, int stream, int stream2) {
  pthread_mutex_lock(&tapLock);
  if (fn || !op || op == tapOp) {   // clearing: only the tap `op` set (another session's stays)
    tapFn = fn; tapOp = fn ? op : NULL;
    atomic_store(&tapStream, fn ? stream : -1);
    atomic_store(&tapStream2, fn ? stream2 : -1);
  }
  pthread_mutex_unlock(&tapLock);
}
void dts_remux_set_tap(DtsRemuxTap fn, void *op, int stream) { dts_remux_set_tap2(fn, op, stream, -1); }
// Video-only reader: the tapped stream is read (not discarded) while the tap
// is on, and discarded again after. Then its packets go to the tap.
static void tapDiscard(AVFormatContext *ic, int vs, int as) {
  int t = atomic_load(&tapStream), t2 = atomic_load(&tapStream2);
  for (unsigned i = 0; i < ic->nb_streams; i++) {
    enum AVDiscard d = ((int)i == vs || (int)i == as || (as < 0 && ((int)i == t || (int)i == t2))) ? AVDISCARD_DEFAULT : AVDISCARD_ALL;
    if (ic->streams[i]->discard != d) ic->streams[i]->discard = d;
  }
}
static void tapPacket(AVFormatContext *ic, const AVPacket *p) {
  pthread_mutex_lock(&tapLock);
  if (tapFn && (p->stream_index == atomic_load(&tapStream) || p->stream_index == atomic_load(&tapStream2)) &&
      (unsigned)p->stream_index < ic->nb_streams)
    tapFn(tapOp, p, ic->streams[p->stream_index]);
  pthread_mutex_unlock(&tapLock);
}
static int videoOk(enum AVCodecID id) { return id == AV_CODEC_ID_HEVC || id == AV_CODEC_ID_H264; }

/* HEVC NAL types of one packet (hvcC length prefix or Annex B), for the GOP
 * line of the log. Bit k of the result = NAL type k seen (types 0..31 only). */
static uint32_t hevcTipos(const uint8_t *d, int n, int lenSize) {
  uint32_t m = 0;
  if (n >= 4 && !d[0] && !d[1] && (d[2] == 1 || (!d[2] && d[3] == 1))) {
    for (int i = 0; i + 3 < n; i++)
      if (!d[i] && !d[i + 1] && d[i + 2] == 1) { int t = (d[i + 3] >> 1) & 0x3F; if (t < 32) m |= 1u << t; i += 2; }
    return m;
  }
  for (int i = 0; lenSize > 0 && i + lenSize < n;) {
    uint32_t l = 0;
    for (int k = 0; k < lenSize; k++) l = (l << 8) | d[i + k];
    i += lenSize;
    if (l == 0 || l > (uint32_t)(n - i)) break;
    { int t = (d[i] >> 1) & 0x3F; if (t < 32) m |= 1u << t; }
    i += (int)l;
  }
  return m;
}

/* HEVC TO ANNEX B FOR THE TS, keeping the stream's own parameter sets.
 * FFmpeg's hevc_mp4toannexb (which the TS muxer would insert by itself) puts
 * the hvcC parameter sets in front of EVERY keyframe, right before the IRAP
 * slice, so AFTER any VPS/SPS/PPS the packet already carries. A film whose
 * parameter sets change along the way (encoded in parts; Interstellar, all
 * three releases, Round 2) then decodes the later parts with the PPS of the
 * first one: blocks of garbage and frozen half frames that come and go with
 * the keyframes. Here the hvcC sets go in only when the keyframe packet does
 * not bring all of VPS, SPS and PPS itself; otherwise the output is what the
 * filter writes (4-byte start codes, NALs untouched).
 * Exported for the host check. Returns the size written to *out (allocated
 * here), 0 when the packet is left as is (already Annex B), -1 on a malformed
 * packet (also left as is: the muxer's filter takes it, as before). */
static int dts_remux_hevc_annexb(const uint8_t *hvccB, int hvccBN, int lenSize,
                          const uint8_t *d, int n, uint8_t **out) {
  int i, have = 0, irap = -1, total = 0, k = 0;
  *out = NULL;
  if (lenSize < 1 || lenSize > 4 || n < lenSize) return 0;
  if (n >= 4 && !d[0] && !d[1] && (d[2] == 1 || (!d[2] && d[3] == 1))) return 0;
  for (i = 0; i < n;) {   /* pass 1: sizes, the first IRAP, the sets before it */
    uint32_t l = 0; int t;
    if (n - i < lenSize) return -1;
    for (int b = 0; b < lenSize; b++) l = (l << 8) | d[i + b];
    i += lenSize;
    if (l < 2 || l > (uint32_t)(n - i)) return -1;
    t = (d[i] >> 1) & 0x3F;
    if (irap < 0 && t >= 16 && t <= 23) irap = i;
    if (irap < 0 && t >= 32 && t <= 34) have |= 1 << (t - 32);
    total += 4 + (int)l;
    i += (int)l;
  }
  if (irap >= 0 && have != 7) total += hvccBN; else irap = -1;
  if (!(*out = av_malloc((size_t)total + AV_INPUT_BUFFER_PADDING_SIZE))) return -1;
  for (i = 0; i < n;) {   /* pass 2: write */
    uint32_t l = 0;
    for (int b = 0; b < lenSize; b++) l = (l << 8) | d[i + b];
    i += lenSize;
    if (i == irap && hvccBN > 0) { memcpy(*out + k, hvccB, (size_t)hvccBN); k += hvccBN; }
    (*out)[k++] = 0; (*out)[k++] = 0; (*out)[k++] = 0; (*out)[k++] = 1;
    memcpy(*out + k, d + i, l); k += (int)l;
    i += (int)l;
  }
  memset(*out + k, 0, AV_INPUT_BUFFER_PADDING_SIZE);
  return k;
}
/* hvcC -> its NAL arrays in Annex B (what hevc_mp4toannexb prepends).
 * 1 done, 0 not an hvcC, -1 malformed. */
static int hvccAnnexB(const uint8_t *x, int xn, uint8_t **out, int *outN, int *lenSize) {
  int arrays, cap = 0, k = 0;
  *out = NULL; *outN = 0;
  if (!x || xn < 23 || x[0] != 1) return 0;
  *lenSize = (x[21] & 3) + 1;
  arrays = x[22];
  for (int pass = 0; pass < 2; pass++) {
    int i = 23;
    k = 0;
    for (int a = 0; a < arrays; a++) {
      int cnt;
      if (xn - i < 3) return -1;
      cnt = (x[i + 1] << 8) | x[i + 2]; i += 3;
      for (int c = 0; c < cnt; c++) {
        int l;
        if (xn - i < 2) return -1;
        l = (x[i] << 8) | x[i + 1]; i += 2;
        if (l > xn - i) return -1;
        if (pass) { (*out)[k] = 0; (*out)[k + 1] = 0; (*out)[k + 2] = 0; (*out)[k + 3] = 1; memcpy(*out + k + 4, x + i, (size_t)l); }
        k += 4 + l; i += l;
      }
    }
    if (!pass) {
      cap = k;
      if (!cap) return 0;
      if (!(*out = malloc((size_t)cap))) return -1;
    }
  }
  *outN = k;
  return 1;
}

static int isConvertible(enum AVCodecID id) {
  return id == AV_CODEC_ID_DTS || id == AV_CODEC_ID_TRUEHD || id == AV_CODEC_ID_MLP;
}

int dts_remux_available(void) {
  return avcodec_find_decoder(AV_CODEC_ID_DTS) && avcodec_find_decoder(AV_CODEC_ID_TRUEHD) &&
         avcodec_find_encoder(AV_CODEC_ID_AC3) && av_guess_format("mpegts", NULL, NULL);
}

static void registerEngine(DtsRemux *r, DtsEngine *e) {
  pthread_mutex_lock(&r->lock);
  if (r->nEngines < ENGINES_MAX) r->engines[r->nEngines++] = e;
  if (r->cancelled) dts_engine_cancel(e);
  pthread_mutex_unlock(&r->lock);
}
static void unregisterEngine(DtsRemux *r, DtsEngine *e) {
  pthread_mutex_lock(&r->lock);
  for (int i = 0; i < r->nEngines; i++)
    if (r->engines[i] == e) { r->engines[i] = r->engines[--r->nEngines]; break; }
  pthread_mutex_unlock(&r->lock);
}

static int cmpI64(const void *a, const void *b) {
  int64_t x = *(const int64_t *)a, y = *(const int64_t *)b;
  return x < y ? -1 : x > y;
}

/* Largest k with t[k] <= v (t sorted), -1 when v < t[0]. */
static int floorIdx(const int64_t *t, int n, int64_t v) {
  int lo = 0, hi = n - 1, r = -1;
  while (lo <= hi) {
    int m = lo + (hi - lo) / 2;
    if (t[m] <= v) { r = m; lo = m + 1; } else hi = m - 1;
  }
  return r;
}

/* Thumbnail keyframes start a segment (dts_grade.h, owner 28/11/2026). */
static unsigned char *gradeCortes(const DtsRemux *r, double tb) {
  unsigned char *c = r->nkf > 0 ? calloc((size_t)r->nkf, 1) : NULL;
  if (c) dts_grade_cortes(r->kf, r->nkf, tb, c);
  return c;
}

static void buildSegments(DtsRemux *r, double target) {
  double tb = av_q2d(r->vtb);
  r->nseg = 0;
  if (r->nkf < 1) return;
  r->segTs = malloc((size_t)r->nkf * sizeof *r->segTs);
  r->segB48 = malloc((size_t)r->nkf * sizeof *r->segB48);
  r->segS = malloc((size_t)r->nkf * sizeof *r->segS);
  if (!r->segTs || !r->segB48 || !r->segS) return;
  int64_t cur = r->kf[0];
  unsigned char *corte = gradeCortes(r, tb);
  r->segTs[r->nseg++] = cur;
  for (int i = 1; i < r->nkf; i++) {
    double t = r->kf[i] * tb;
    if ((corte && corte[i] && r->endS - t >= 0.5) ||
        ((r->kf[i] - cur) * tb >= target && r->endS - t >= (target < 2.0 ? target : 2.0))) {
      cur = r->kf[i];
      r->segTs[r->nseg++] = cur;
    }
  }
  free(corte);
  r->info.max_segment_s = 0;
  for (int k = 0; k < r->nseg; k++) {
    r->segS[k] = k ? r->segTs[k] * tb : 0.0;
    /* Segment 0 takes every audio frame before the second boundary. */
    r->segB48[k] = k ? llround(r->segTs[k] * tb * 48000.0) : UNSET;
  }
  for (int k = 0; k < r->nseg; k++) {
    double d = dts_remux_segment_duration(r, k);
    if (d > r->info.max_segment_s) r->info.max_segment_s = d;
  }
}

DtsRemux *dts_remux_new(volatile int *cancel) {
  DtsRemux *r = calloc(1, sizeof *r);
  if (!r) return NULL;
  pthread_mutex_init(&r->lock, NULL);
  r->vs = r->as = -1;
  r->extCancel = cancel;
  r->audio_offset_ms = atomic_load(&audioOffsetMs);
  return r;
}

/* The probe's index read, counted (see IDX_BUDGET). */
#define IDX_BUDGET (12 << 20)
typedef struct { int (*fn)(void *, uint8_t *, int); int64_t (*sk)(void *, int64_t, int); void *op; int64_t n; } IdxCap;
static int idxCapRead(void *o, uint8_t *b, int n) {
  IdxCap *c = o;
  if (c->n > IDX_BUDGET) return AVERROR_EXIT;
  int k = c->fn(c->op, b, n);
  if (k > 0) c->n += k;
  return k;
}
static int64_t idxCapSeek(void *o, int64_t off, int whence) { IdxCap *c = o; return c->sk(c->op, off, whence); }
static int isCancelled(DtsRemux *r) {
  int c;
  pthread_mutex_lock(&r->lock);
  c = r->cancelled || (r->extCancel && *r->extCancel);
  pthread_mutex_unlock(&r->lock);
  return c;
}

DtsRemux *dts_remux_open(const char *url, const char *headers, int ordinal, int stereo,
                         double segTarget, volatile int *cancel, char *err, size_t errn) {
  DtsRemux *r = dts_remux_new(cancel);
  if (!r) { fail(err, errn, "Out of memory", 0); return NULL; }
  if (dts_remux_probe(r, url, headers, ordinal, stereo, segTarget, err, errn) < 0) { dts_remux_close(r); return NULL; }
  return r;
}

int dts_remux_probe(DtsRemux *r, const char *url, const char *headers, int ordinal, int stereo,
                    double segTarget, char *err, size_t errn) {
  AVFormatContext *ic;
  int nAudio = 0, ordAs = -1, ordPedido = -1, primeiro = -1, primeiroOrd = -1;
  pthread_once(&logOnce, logInit);
  atomic_store(&logBudget, 40);
  if (err && errn) err[0] = 0;
  if (!r) { fail(err, errn, "No converter", 0); return -1; }
  if (!url || !*url) { fail(err, errn, "No source", 0); return -1; }
  r->stereo = stereo;
  r->url = strdup(url); r->headers = strdup(headers ? headers : "");
  r->probe = dts_engine_create();
  if (!r->url || !r->headers || !r->probe) { fail(err, errn, "Out of memory", 0); goto bad; }
  registerEngine(r, r->probe);   /* cancelled already: cancels it at once */
  if (isCancelled(r)) { fail(err, errn, "Cancelled", 0); goto bad; }
  if (dts_engine_open_demux(r->probe, r->url, r->headers) < 0) {
    if (isCancelled(r)) fail(err, errn, "Cancelled", 0);
    else fail(err, errn, dts_engine_error(r->probe), 0);
    goto bad;
  }
  ic = dts_engine_avformat(r->probe);
  r->mov = ic->iformat && strstr(ic->iformat->name, "mov") != NULL;
  for (unsigned i = 0; i < ic->nb_streams; i++) {
    AVStream *s = ic->streams[i];
    AVCodecParameters *p = s->codecpar;
    if (av_packet_side_data_get(p->coded_side_data, p->nb_coded_side_data, AV_PKT_DATA_ENCRYPTION_INIT_INFO) ||
        p->codec_tag == MKTAG('e','n','c','a') || p->codec_tag == MKTAG('e','n','c','v')) {
      fail(err, errn, "Encrypted media", 0); goto bad;
    }
    if (p->codec_type == AVMEDIA_TYPE_VIDEO && r->vs < 0 && !(s->disposition & AV_DISPOSITION_ATTACHED_PIC)) r->vs = (int)i;
    if (p->codec_type == AVMEDIA_TYPE_AUDIO) {
      if (isConvertible(p->codec_id) && primeiro < 0) { primeiro = (int)i; primeiroOrd = nAudio; }
      if (nAudio == ordinal) { ordPedido = (int)i; if (isConvertible(p->codec_id)) ordAs = (int)i; }
      nAudio++;
    }
  }
  if (r->vs < 0) { fail(err, errn, "No video stream", 0); goto bad; }
  if (ordinal >= 0 && ordAs < 0) {
    /* The k-th audio of the app's MKV reader is not DTS/TrueHD here (FFmpeg
     * skipped a track it could not parse?): the first convertible one. */
    printf("[dts-tpk] audio %d pedido nao e DTS/TrueHD no FFmpeg (%s, %d faixas de audio); usando a %d\n", ordinal,
           ordPedido >= 0 ? avcodec_get_name(ic->streams[ordPedido]->codecpar->codec_id) : "ausente", nAudio, primeiroOrd);
    fflush(stdout);
  }
  r->as = ordinal == DTS_REMUX_NO_AUDIO ? -1 : ordAs >= 0 ? ordAs : primeiro;
  if (r->as < 0 && ordinal != DTS_REMUX_NO_AUDIO) { fail(err, errn, "No DTS/TrueHD track", 0); goto bad; }
  if (r->as < 0) r->info.audio_ordinal = -1;
  else { int k = 0;
    for (unsigned i = 0; i < ic->nb_streams && (int)i < r->as; i++) if (ic->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) k++;
    r->info.audio_ordinal = k; }
  {
    AVStream *V = ic->streams[r->vs], *A = r->as >= 0 ? ic->streams[r->as] : NULL;
    if (!videoOk(V->codecpar->codec_id)) {
      fail(err, errn, "Video codec not HEVC/H.264", 0); goto bad;
    }
    if (V->codecpar->codec_id == AV_CODEC_ID_HEVC &&
        hvccAnnexB(V->codecpar->extradata, V->codecpar->extradata_size, &r->hvccB, &r->hvccBN, &r->hvccLen) < 0) {
      free(r->hvccB); r->hvccB = NULL; r->hvccBN = 0;   /* unreadable hvcC: FFmpeg's filter does it, as before */
    }
    for (unsigned i = 0; i < ic->nb_streams; i++)
      if ((int)i != r->vs && (int)i != r->as) ic->streams[i]->discard = AVDISCARD_ALL;
    r->vpar = avcodec_parameters_alloc(); r->apar = A ? avcodec_parameters_alloc() : NULL;
    if (!r->vpar || (A && !r->apar) || avcodec_parameters_copy(r->vpar, V->codecpar) < 0 ||
        (A && avcodec_parameters_copy(r->apar, A->codecpar) < 0)) { fail(err, errn, "Out of memory", 0); goto bad; }
    r->vtb = V->time_base; r->atb = A ? A->time_base : (AVRational){1, 48000};
    r->vfps = V->avg_frame_rate.num > 0 ? V->avg_frame_rate : V->r_frame_rate;
    { AVDictionaryEntry *l = A ? av_dict_get(A->metadata, "language", NULL, 0) : NULL;
      snprintf(r->lang, sizeof r->lang, "%s", l ? l->value : ""); }
    DtsRemuxInfo *in = &r->info;
    in->duration_s = ic->duration / (double)AV_TIME_BASE;
    r->endS = (ic->start_time == AV_NOPTS_VALUE ? 0 : ic->start_time / (double)AV_TIME_BASE) + in->duration_s;
    in->width = V->codecpar->width; in->height = V->codecpar->height;
    in->fps = r->vfps.num > 0 && r->vfps.den > 0 ? av_q2d(r->vfps) : 0;
    { const AVPacketSideData *dv = av_packet_side_data_get(V->codecpar->coded_side_data, V->codecpar->nb_coded_side_data,
                                                           AV_PKT_DATA_DOVI_CONF);
      const AVDOVIDecoderConfigurationRecord *c = dv && dv->size >= (int)sizeof *c ? (const void *)dv->data : NULL;
      in->dv_profile = c ? c->dv_profile : -1;
      in->dv_el = c ? c->el_present_flag : 0; in->dv_compat = c ? c->dv_bl_signal_compatibility_id : 0; }
    snprintf(in->video_codec, sizeof in->video_codec, "%s", avcodec_get_name(V->codecpar->codec_id));
    snprintf(in->audio_codec, sizeof in->audio_codec, "%s", A ? avcodec_get_name(A->codecpar->codec_id) : "none");
    /* Container flag only (no probe): many MKVs leave it to the bitstream. */
    snprintf(in->hdr, sizeof in->hdr, "%s", V->codecpar->color_trc == AVCOL_TRC_SMPTE2084 ? "PQ" :
             V->codecpar->color_trc == AVCOL_TRC_ARIB_STD_B67 ? "HLG" :
             V->codecpar->color_trc != AVCOL_TRC_UNSPECIFIED ? "SDR" :
             av_packet_side_data_get(V->codecpar->coded_side_data, V->codecpar->nb_coded_side_data,
                                     AV_PKT_DATA_MASTERING_DISPLAY_METADATA) ? "PQ (HDR10 metadata)" :
             "not in the container (bitstream decides)");
    in->stream_index = r->as;
    in->in_channels = A ? A->codecpar->ch_layout.nb_channels : 0; in->in_rate = A ? A->codecpar->sample_rate : 0;
    int ic2 = in->in_channels;
    in->out_channels = !A ? 0 : stereo ? 2 : ic2 == 1 ? 1 : ic2 == 2 ? 2 : 6;
    snprintf(in->out_codec, sizeof in->out_codec, "%s", !A ? "none" : "ac3");
    /* 2.0 at 384 kb/s: at 192 FFmpeg's AC3 encoder couples L and R above ~12.5 kHz
     * (ac3enc.c coupling table); from 320 up it keeps them apart. Same CPU. */
    in->out_bitrate = !A ? 0 : in->out_channels > 2 ? 640000 : in->out_channels == 2 ? 384000 : 96000;
    if (!A) snprintf(in->decoder_path, sizeof in->decoder_path, "video only");
    else if (A->codecpar->codec_id == AV_CODEC_ID_DTS) snprintf(in->decoder_path, sizeof in->decoder_path, "DTS core only");
    else if (ic2 > in->out_channels || ic2 == 0)
      snprintf(in->decoder_path, sizeof in->decoder_path, "TrueHD %s presentation", in->out_channels == 6 ? "5.1" : "2.0");
    else snprintf(in->decoder_path, sizeof in->decoder_path, "TrueHD full decode");
    in->mp4 = r->mov;
    /* Matroska parses Cues only on the first seek (design 2.2-6). */
    int64_t t0 = V->start_time != AV_NOPTS_VALUE ? V->start_time : 0;
    /* Capped at IDX_BUDGET of reads (as stremio-origin/tizen does): Cues at
     * the end come through the SeekHead in a few MiB, but with no Cues at all
     * Matroska's seek reads the WHOLE file collecting keyframes (a 40 GB
     * remux). Past the cap the seek stops; the file then counts as having no
     * index (continuous TS; its seeks find a Cluster by bytes). */
    { IdxCap cap = { ic->pb->read_packet, ic->pb->seek, ic->pb->opaque, 0 };
      int mkv = !r->mov && ic->pb->read_packet && ic->pb->seek;
      if (mkv) { ic->pb->read_packet = idxCapRead; ic->pb->seek = idxCapSeek; ic->pb->opaque = &cap; }
      avformat_seek_file(ic, r->vs, INT64_MIN, t0, t0, AVSEEK_FLAG_BACKWARD);
      if (mkv) {
        ic->pb->read_packet = cap.fn; ic->pb->seek = cap.sk; ic->pb->opaque = cap.op;
        if (cap.n > IDX_BUDGET) {
          ic->pb->error = 0; ic->pb->eof_reached = 0;
          r->idxCapped = 1;
          printf("[dts-tpk] no Cues found within %d MiB of reads: the file counts as having no index\n", IDX_BUDGET >> 20);
          fflush(stdout);
        }
      } }
    if (isCancelled(r)) { fail(err, errn, "Cancelled", 0); goto bad; }
    int n = avformat_index_get_entries_count(V);
    r->kf = n > 0 ? malloc((size_t)n * sizeof *r->kf) : NULL;
    for (int i = 0; i < n && r->kf; i++) {
      const AVIndexEntry *e = avformat_index_get_entry(V, i);
      if (e && (e->flags & AVINDEX_KEYFRAME)) r->kf[r->nkf++] = e->timestamp;
    }
    if (r->nkf > 1) {
      int u = 1;
      qsort(r->kf, (size_t)r->nkf, sizeof *r->kf, cmpI64);
      for (int i = 1; i < r->nkf; i++) if (r->kf[i] != r->kf[u - 1]) r->kf[u++] = r->kf[i];
      r->nkf = u;
    }
    in->n_keyframes = r->nkf;
    /* A GOP is seconds long: an index whose last keyframe is a minute before
     * the end does not cover the file (partial Cues, fragmented MP4 indexed
     * only as far as the probe read). The playlist would end there. */
    in->index_complete = !r->idxCapped && r->nkf > 0 && r->kf[r->nkf - 1] * av_q2d(r->vtb) >= r->endS - 60.0;
    buildSegments(r, segTarget > 0.5 ? segTarget : 6.0);
    in->n_segments = r->nseg;
    in->size_bytes = dts_engine_size(r->probe);
  }
  return 0;
bad:
  /* The reader goes now (its connection with it); the caller closes r. */
  if (r->probe) {
    DtsEngine *e = r->probe;
    r->probe = NULL;
    dts_engine_cancel(e); unregisterEngine(r, e); dts_engine_destroy(e);
  }
  return -1;
}

const DtsRemuxInfo *dts_remux_info(const DtsRemux *r) { return r ? &r->info : NULL; }
double dts_remux_segment_start(const DtsRemux *r, int k) {
  return r && k >= 0 && k < r->nseg ? r->segS[k] : 0.0;
}
double dts_remux_segment_duration(const DtsRemux *r, int k) {
  if (!r || k < 0 || k >= r->nseg) return 0.0;
  double end = k + 1 < r->nseg ? r->segS[k + 1] : r->endS;
  return end > r->segS[k] ? end - r->segS[k] : 0.001;
}
int dts_remux_segment_at(const DtsRemux *r, double t) {
  if (!r || r->nseg < 1) return -1;
  int k = 0;
  while (k + 1 < r->nseg && r->segS[k + 1] <= t) k++;
  return k;
}

double dts_remux_keyframe_before(const DtsRemux *r, double t) {
  if (!r || r->nkf < 1) return t;
  int64_t want = av_rescale_q((int64_t)llround(t * 1000.0), (AVRational){1, 1000}, r->vtb);
  if (!r->info.index_complete && want > r->kf[r->nkf - 1]) return t;   /* seek by time (gen_run) */
  int k = floorIdx(r->kf, r->nkf, want);
  double s = (k >= 0 ? r->kf[k] : r->kf[0]) * av_q2d(r->vtb);
  return s < 0 ? 0 : s;
}

void dts_remux_cancel(DtsRemux *r) {
  if (!r) return;
  pthread_mutex_lock(&r->lock);
  r->cancelled = 1;
  for (int i = 0; i < r->nEngines; i++) dts_engine_cancel(r->engines[i]);
  pthread_mutex_unlock(&r->lock);
}

void dts_remux_close(DtsRemux *r) {
  if (!r) return;
  if (r->probe) { dts_engine_cancel(r->probe); unregisterEngine(r, r->probe); dts_engine_destroy(r->probe); }
  avcodec_parameters_free(&r->vpar); avcodec_parameters_free(&r->apar);
  free(r->kf); free(r->hvccB); free(r->segTs); free(r->segB48); free(r->segS);
  free(r->url); free(r->headers);
  pthread_mutex_destroy(&r->lock);
  free(r);
}

/* ---------------------------------------------------------------- generator */

static int openAudio(DtsRemuxGen *g, char *err, size_t errn) {
  DtsRemux *r = g->src;
  const AVCodec *dc = avcodec_find_decoder(r->apar->codec_id);
  const AVCodec *ec = avcodec_find_encoder(AV_CODEC_ID_AC3);
  int rr;
  avcodec_free_context(&g->dec); avcodec_free_context(&g->enc);
  if (!dc || !ec) { fail(err, errn, "Decoder or encoder not in this build", 0); return -1; }
  g->dec = avcodec_alloc_context3(dc);
  if (!g->dec) { fail(err, errn, "Out of memory", 0); return -1; }
  avcodec_parameters_to_context(g->dec, r->apar);
  g->dec->pkt_timebase = r->atb;
  av_channel_layout_uninit(&g->target);
  av_channel_layout_default(&g->target, r->info.out_channels);
  /* DTS: the core is the backward-compatible 5.1/2.0 mix and already holds more
   * than AC3 640k carries; XLL would cost CPU for nothing (design 2.3).
   * TrueHD/MLP: ask for the presentation the studio authored at that width. */
  if (r->apar->codec_id == AV_CODEC_ID_DTS) av_opt_set_int(g->dec->priv_data, "core_only", 1, 0);
  else if (r->info.in_channels == 0 || r->info.in_channels > r->info.out_channels)
    av_opt_set_chlayout(g->dec->priv_data, "downmix", &g->target, 0);
  if ((rr = avcodec_open2(g->dec, dc, NULL)) < 0) { fail(err, errn, "Audio decoder open", rr); return -1; }
  g->enc = avcodec_alloc_context3(ec);
  if (!g->enc) { fail(err, errn, "Out of memory", 0); return -1; }
  av_channel_layout_copy(&g->enc->ch_layout, &g->target);
  g->enc->sample_rate = 48000; g->enc->time_base = (AVRational){1, 48000};
  g->enc->sample_fmt = AV_SAMPLE_FMT_FLTP;
  g->enc->bit_rate = r->info.out_bitrate;
  if ((rr = avcodec_open2(g->enc, ec, NULL)) < 0) { fail(err, errn, "Audio encoder open", rr); return -1; }
  g->frame = g->enc->frame_size > 0 ? g->enc->frame_size : 1536;
  av_audio_fifo_free(g->fifo);
  g->fifo = av_audio_fifo_alloc(AV_SAMPLE_FMT_FLTP, r->info.out_channels, 8192);
  if (!g->fifo) { fail(err, errn, "Out of memory", 0); return -1; }
  swr_free(&g->swr); av_channel_layout_uninit(&g->swrIn);
  return 0;
}

DtsRemuxGen *dts_remux_gen_new(DtsRemux *r, char *err, size_t errn) {
  DtsRemuxGen *g;
  if (!r) return NULL;
  g = calloc(1, sizeof *g);
  if (!g) { fail(err, errn, "Out of memory", 0); return NULL; }
  g->src = r; g->nextSeg = -1;
  pthread_mutex_lock(&r->lock);
  g->eng = r->probe; r->probe = NULL;
  pthread_mutex_unlock(&r->lock);
  if (!g->eng) {
    double t0 = now_s(CLOCK_MONOTONIC);
    g->eng = dts_engine_create();
    if (!g->eng) { fail(err, errn, "Out of memory", 0); free(g); return NULL; }
    registerEngine(r, g->eng);
    if (dts_engine_open_demux(g->eng, r->url, r->headers) < 0) {
      fail(err, errn, dts_engine_error(g->eng), 0); dts_remux_gen_free(g); return NULL;
    }
    AVFormatContext *ic = dts_engine_avformat(g->eng);
    if ((unsigned)r->vs >= ic->nb_streams || (r->as >= 0 && (unsigned)r->as >= ic->nb_streams)) {
      fail(err, errn, "Source changed between opens", 0); dts_remux_gen_free(g); return NULL;
    }
    for (unsigned i = 0; i < ic->nb_streams; i++)
      if ((int)i != r->vs && (int)i != r->as) ic->streams[i]->discard = AVDISCARD_ALL;
    printf("[dts-tpk] generator: own reader opened in %.0f ms (the first one reuses the probe's)\n",
           (now_s(CLOCK_MONOTONIC) - t0) * 1000.0);
    fflush(stdout);
  }
  g->ic = dts_engine_avformat(g->eng);
  g->V = g->ic->streams[r->vs]; g->A = r->as >= 0 ? g->ic->streams[r->as] : NULL;
  g->pk = av_packet_alloc(); g->op = av_packet_alloc(); g->fr = av_frame_alloc(); g->ef = av_frame_alloc();
  if (!g->pk || !g->op || !g->fr || !g->ef) { fail(err, errn, "Out of memory", 0); dts_remux_gen_free(g); return NULL; }
  if (g->A && openAudio(g, err, errn) < 0) { dts_remux_gen_free(g); return NULL; }
  if (!g->A) g->frame = 1536;   /* video only: the audio grid below is never used */
  g->vdur = r->vfps.num > 0 ? av_rescale_q(1, av_inv_q(r->vfps), r->vtb) : 0;
  if (g->vdur <= 0) g->vdur = av_rescale_q(40, (AVRational){1, 1000}, r->vtb);
  if (g->vdur <= 0) g->vdur = 1;
  return g;
}

static void closeMux(DtsRemuxGen *g, int trailer) {
  if (!g->oc) return;
  if (trailer && !g->wfail) av_write_trailer(g->oc);
  if (g->oc->pb) { avio_flush(g->oc->pb); av_freep(&g->oc->pb->buffer); avio_context_free(&g->oc->pb); }
  avformat_free_context(g->oc);
  g->oc = NULL; g->ov = g->oa = NULL;
}

void dts_remux_gen_free(DtsRemuxGen *g) {
  if (!g) return;
  closeMux(g, 0);
  qClear(&g->vq); qClear(&g->aq); free(g->vq.v); free(g->aq.v);
  av_packet_free(&g->pk); av_packet_free(&g->op); av_frame_free(&g->fr); av_frame_free(&g->ef);
  avcodec_free_context(&g->dec); avcodec_free_context(&g->enc);
  swr_free(&g->swr); av_audio_fifo_free(g->fifo);
  av_channel_layout_uninit(&g->swrIn); av_channel_layout_uninit(&g->target);
  if (g->eng) {
    dts_engine_cancel(g->eng);
    unregisterEngine(g->src, g->eng);
    dts_engine_destroy(g->eng);
  }
  free(g);
}

int dts_remux_gen_next(const DtsRemuxGen *g) { return g ? g->nextSeg : -1; }
void dts_remux_gen_interrupt(DtsRemuxGen *g) {
  if (!g) return;
  atomic_store(&g->interrupted, 1);
  dts_engine_interrupt(g->eng, 1);
}
double dts_remux_gen_start_s(const DtsRemuxGen *g) { return g ? g->progStartS : 0.0; }

static int sinkWrite(void *o, const uint8_t *b, int n) {
  DtsRemuxGen *g = o;
  if (g->wfail) return AVERROR(EPIPE);
  if (!g->w) return n;
  if (g->w(g->wop, b, n) < 0) { g->wfail = 1; return AVERROR(EPIPE); }
  g->bytes += n;
  return n;
}

static int openMux(DtsRemuxGen *g, const char *fmt, char *err, size_t errn) {
  DtsRemux *r = g->src;
  AVDictionary *o = NULL;
  unsigned char *buf;
  int rr;
  closeMux(g, 0);
  if ((rr = avformat_alloc_output_context2(&g->oc, NULL, fmt, NULL)) < 0 || !g->oc) {
    fail(err, errn, "Muxer not in this build", rr); return -1;
  }
  g->ov = avformat_new_stream(g->oc, NULL); g->oa = g->A ? avformat_new_stream(g->oc, NULL) : NULL;
  if (!g->ov || (g->A && !g->oa)) { fail(err, errn, "Out of memory", 0); return -1; }
  avcodec_parameters_copy(g->ov->codecpar, r->vpar);
  g->ov->codecpar->codec_tag = 0;
  /* Only HDR10 static metadata goes along. No Dolby Vision configuration: the
   * S95C has no Dolby Vision, and the base layer plays as HDR10 like today. */
  av_packet_side_data_free(&g->ov->codecpar->coded_side_data, &g->ov->codecpar->nb_coded_side_data);
  for (int i = 0; i < r->vpar->nb_coded_side_data; i++) {
    const AVPacketSideData *sd = &r->vpar->coded_side_data[i];
    if (sd->type != AV_PKT_DATA_MASTERING_DISPLAY_METADATA && sd->type != AV_PKT_DATA_CONTENT_LIGHT_LEVEL) continue;
    uint8_t *c = av_memdup(sd->data, sd->size);
    if (c && !av_packet_side_data_add(&g->ov->codecpar->coded_side_data, &g->ov->codecpar->nb_coded_side_data,
                                      sd->type, c, sd->size, 0)) av_free(c);
  }
  g->ov->time_base = r->vtb;
  if (g->oa) {
    avcodec_parameters_from_context(g->oa->codecpar, g->enc);
    g->oa->time_base = (AVRational){1, 48000};
    if (r->lang[0]) av_dict_set(&g->oa->metadata, "language", r->lang, 0);
  }
  buf = av_malloc(65536);
  g->oc->pb = buf ? avio_alloc_context(buf, 65536, 1, g, NULL, sinkWrite, NULL) : NULL;
  if (!g->oc->pb) { av_free(buf); fail(err, errn, "Out of memory", 0); return -1; }
  g->oc->avoid_negative_ts = AVFMT_AVOID_NEG_TS_DISABLED;
  g->oc->output_ts_offset = (int64_t)TS_OFFSET_S * AV_TIME_BASE;
  g->hevcFix = !strcmp(fmt, "mpegts") && r->hvccBN > 0;
  if (!strcmp(fmt, "mp4")) av_dict_set(&o, "movflags", "frag_keyframe+empty_moov+default_base_moof+delay_moov", 0);
  rr = avformat_write_header(g->oc, &o);
  av_dict_free(&o);
  if (rr < 0) { fail(err, errn, g->wfail ? "Client closed" : "Muxer header", rr); return -1; }
  return 0;
}

/* Segment tags. HLS: the segment whose boundary is the last one at or before
 * the timestamp. Progressive: 0 from the start keyframe on, -1 before. */
static int tagVideo(DtsRemuxGen *g, int64_t kfts) {
  if (g->prog) return kfts >= g->progKf ? 0 : -1;
  return floorIdx(g->src->segTs, g->src->nseg, kfts);
}
static int tagAudio(DtsRemuxGen *g, int64_t pts48) {
  DtsRemux *r = g->src;
  if (g->prog) return pts48 >= g->progB48 ? 0 : -1;
  int k = floorIdx(r->segB48 + 1, r->nseg - 1, pts48);   /* segB48[0] = -inf */
  return k + 1;
}

static int resetAudio(DtsRemuxGen *g, char *err, size_t errn) {
  /* Fresh decoder and encoder: the AC3 encoder cannot flush. */
  if (!g->A) { g->encEof = 1; return 0; }   /* video only: the audio side is done before it starts */
  if (openAudio(g, err, errn) < 0) return -1;
  g->lo = INT64_MIN; g->hi = INT64_MAX; g->cum = 0; g->off = UNSET; g->win = 0;
  g->warm = 0; g->encEof = 0;
  return 0;
}

static int encodeReady(DtsRemuxGen *g, int final, char *err, size_t errn);

static int drainEncoder(DtsRemuxGen *g, char *err, size_t errn) {
  for (;;) {
    int rr = avcodec_receive_packet(g->enc, g->op);
    if (rr == AVERROR(EAGAIN)) return 0;
    if (rr == AVERROR_EOF) { g->encEof = 1; return 0; }
    if (rr < 0) { fail(err, errn, "Audio encode", rr); return -1; }
    if ((int64_t)(g->aq.n + 1) * g->frame > (int64_t)AQ_MAX_S * 48000) {
      av_packet_unref(g->op); fail(err, errn, "Audio queue over 60 s (video missing?)", 0); return -1;
    }
    { const char *why = qFull(&g->aq, (size_t)g->op->size, 0);
      if (why) { fail(err, errn, why, 0); return -1; } }
    AVPacket *p = av_packet_clone(g->op);
    av_packet_unref(g->op);
    if (!p || qPush(&g->aq, p, tagAudio(g, p->pts), 0) < 0) { av_packet_free(&p); fail(err, errn, "Out of memory", 0); return -1; }
  }
}

/* Encodes every full frame in the fifo (and, when final, the partial rest
 * padded with silence) on the global grid. */
static int encodeReady(DtsRemuxGen *g, int final, char *err, size_t errn) {
  int ch = g->src->info.out_channels;
  while (av_audio_fifo_size(g->fifo) >= g->frame || (final && av_audio_fifo_size(g->fifo) > 0)) {
    int have = av_audio_fifo_size(g->fifo), take = have < g->frame ? have : g->frame, rr;
    av_frame_unref(g->ef);
    g->ef->format = AV_SAMPLE_FMT_FLTP; g->ef->sample_rate = 48000;
    av_channel_layout_copy(&g->ef->ch_layout, &g->target);
    g->ef->nb_samples = g->frame;
    if ((rr = av_frame_get_buffer(g->ef, 0)) < 0) { fail(err, errn, "Audio buffer", rr); return -1; }
    av_samples_set_silence(g->ef->extended_data, 0, g->frame, ch, AV_SAMPLE_FMT_FLTP);
    if (av_audio_fifo_read(g->fifo, (void **)g->ef->extended_data, take) != take) { fail(err, errn, "Audio queue", 0); return -1; }
    g->ef->pts = g->grid; g->grid += g->frame;
    if ((rr = avcodec_send_frame(g->enc, g->ef)) < 0) { fail(err, errn, "Audio encode", rr); return -1; }
    av_frame_unref(g->ef);
    if (drainEncoder(g, err, errn) < 0) return -1;
  }
  return 0;
}

static int fifoSilence(DtsRemuxGen *g, int64_t n) {
  int ch = g->src->info.out_channels;
  while (n > 0) {
    int k = n > 4096 ? 4096 : (int)n;
    uint8_t **z = NULL;
    if (av_samples_alloc_array_and_samples(&z, NULL, ch, k, AV_SAMPLE_FMT_FLTP, 0) < 0) return -1;
    av_samples_set_silence(z, 0, k, ch, AV_SAMPLE_FMT_FLTP);
    int w = av_audio_fifo_write(g->fifo, (void **)z, k);
    av_freep(&z[0]); av_freep(&z);
    if (w != k) return -1;
    n -= k;
  }
  return 0;
}

/* Puts n converted samples that start at 48 kHz position p into the fifo:
 * overlap trimmed, holes padded (a long hole skips ahead on the grid). */
static int place(DtsRemuxGen *g, uint8_t **buf, int n, int64_t p, char *err, size_t errn) {
  int ch = g->src->info.out_channels, skip = 0;
  if (g->gridLazy) {
    /* Seek by time (no index there): the keyframe the demuxer found is not
     * known in advance, so the grid starts on the first audio after it. */
    g->gridLazy = 0;
    g->grid = (p / g->frame) * g->frame;
    if (g->grid < 0) g->grid = 0;
  }
  int64_t end = g->grid + av_audio_fifo_size(g->fifo);
  if (p + n <= end) return 0;
  if (p < end) skip = (int)(end - p);
  else if (p > end) {
    int64_t gap = p - end;
    if (gap > (int64_t)MAX_GAP_S * 48000) {
      printf("[dts-tpk] audio: hole of %.1f s in the source, skipping ahead\n", gap / 48000.0);
      fflush(stdout);
      if (encodeReady(g, 1, err, errn) < 0) return -1;
      g->grid = (p / g->frame) * g->frame;
      gap = p - g->grid;
    }
    if (fifoSilence(g, gap) < 0) { fail(err, errn, "Out of memory", 0); return -1; }
  }
  if (n > skip) {
    uint8_t *planes[8];
    for (int c = 0; c < ch && c < 8; c++) planes[c] = buf[c] + (size_t)skip * sizeof(float);
    if (av_audio_fifo_write(g->fifo, (void **)planes, n - skip) != n - skip) { fail(err, errn, "Out of memory", 0); return -1; }
  }
  return 0;
}

static int frameIn(DtsRemuxGen *g, AVFrame *f, char *err, size_t errn) {
  DtsRemux *r = g->src;
  int rate = f->sample_rate > 0 ? f->sample_rate : 48000, rr;
  if (!g->swr || g->swrRate != rate || g->swrFmt != f->format || av_channel_layout_compare(&g->swrIn, &f->ch_layout)) {
    char d[64] = "?";
    av_channel_layout_describe(&f->ch_layout, d, sizeof d);
    if (g->swr && !g->layoutWarned++) {
      printf("[dts-tpk] audio: layout changed midstream to %s %d Hz (resampler reset)\n", d, rate);
      fflush(stdout);
    }
    swr_free(&g->swr);
    if ((rr = swr_alloc_set_opts2(&g->swr, &g->target, AV_SAMPLE_FMT_FLTP, 48000, &f->ch_layout, f->format, rate, 0, NULL)) < 0 ||
        (rr = swr_init(g->swr)) < 0) { fail(err, errn, "Audio resampler", rr); return -1; }
    av_channel_layout_uninit(&g->swrIn); av_channel_layout_copy(&g->swrIn, &f->ch_layout);
    g->swrRate = rate; g->swrFmt = f->format;
    if (!g->decoderLogged) {
      const char *prof = avcodec_profile_name(r->apar->codec_id, g->dec->profile);
      g->decoderLogged = 1;
      printf("[dts-tpk] decoder: %s %s -> %s %d ch %d Hz%s%s (path: %s)\n", r->info.audio_codec, d,
             r->info.out_codec, r->info.out_channels, rate, prof ? ", profile " : "", prof ? prof : "",
             r->info.decoder_path);
      fflush(stdout);
    }
  }
  /* Anchor in source-rate samples (see the top of this file). */
  int64_t half = av_rescale_q(1, g->A->time_base, (AVRational){1, rate}) / 2 + 1;
  int64_t praw = av_rescale_q(f->best_effort_timestamp, g->A->time_base, (AVRational){1, rate});
  int64_t psrc;
  if (g->off == UNSET) {
    int64_t l = praw - half - g->cum, h = praw + half - g->cum;
    if (l > g->hi || h < g->lo) { g->lo = l; g->hi = h; g->win = 0; }
    else { if (l > g->lo) g->lo = l; if (h < g->hi) g->hi = h; }
    g->win += f->nb_samples;
    if (g->win >= WIN_MIN_SRC) {
      int64_t fs = f->nb_samples > 0 ? f->nb_samples : 1, mid = g->lo + (g->hi - g->lo) / 2;
      int64_t snap = (int64_t)floor(((double)mid + fs / 2.0) / (double)fs) * fs;
      g->off = (snap >= g->lo && snap <= g->hi) ? snap : mid;
    }
    psrc = g->off != UNSET ? g->off + g->cum : praw;
  } else if (llabs(praw - (g->off + g->cum)) > rate / 10) {
    printf("[dts-tpk] audio: timestamp jump %+.3f s, resync\n", (praw - (g->off + g->cum)) / (double)rate);
    fflush(stdout);
    g->off = UNSET; g->cum = 0; g->lo = praw - half; g->hi = praw + half; g->win = f->nb_samples;
    psrc = praw;
  } else psrc = g->off + g->cum;
  g->cum += f->nb_samples;
  int64_t p48 = av_rescale_rnd(psrc, 48000, rate, AV_ROUND_NEAR_INF) - swr_get_delay(g->swr, 48000);
  int cap = (int)av_rescale_rnd(f->nb_samples, 48000, rate, AV_ROUND_UP) + 256;
  uint8_t **buf = NULL;
  if ((rr = av_samples_alloc_array_and_samples(&buf, NULL, r->info.out_channels, cap, AV_SAMPLE_FMT_FLTP, 0)) < 0) {
    fail(err, errn, "Audio buffer", rr); return -1;
  }
  int n = swr_convert(g->swr, buf, cap, (const uint8_t **)f->extended_data, f->nb_samples);
  rr = n < 0 ? (fail(err, errn, "Audio resample", n), -1) : place(g, buf, n, p48, err, errn);
  av_freep(&buf[0]); av_freep(&buf);
  if (rr < 0) return -1;
  return encodeReady(g, 0, err, errn);
}

static int receiveFrames(DtsRemuxGen *g, char *err, size_t errn) {
  int bad = 0;
  for (;;) {
    int rr = avcodec_receive_frame(g->dec, g->fr);
    if (rr == AVERROR(EAGAIN) || rr == AVERROR_EOF) return 0;
    if (rr < 0) { g->badAudio++; if (++bad > 64) return 0; continue; }   /* corrupt unit while syncing */
    /* The first frames after open/seek can carry the timestamp of a packet the
     * decoder skipped while hunting for a sync (TrueHD: 13 ms early). */
    if (g->warm < 2 || g->fr->best_effort_timestamp == AV_NOPTS_VALUE) { g->warm++; av_frame_unref(g->fr); continue; }
    rr = frameIn(g, g->fr, err, errn);
    av_frame_unref(g->fr);
    if (rr < 0) return -1;
  }
}

static int audioPacket(DtsRemuxGen *g, AVPacket *p, char *err, size_t errn) {
  double c0 = now_s(CLOCK_THREAD_CPUTIME_ID);
  int rr = avcodec_send_packet(g->dec, p);
  if (rr == AVERROR(EAGAIN)) {            /* output pending: take it, then retry */
    if (receiveFrames(g, err, errn) < 0) return -1;
    rr = avcodec_send_packet(g->dec, p);
  }
  if (rr < 0) g->badAudio++;
  rr = receiveFrames(g, err, errn);
  g->audioCpu += now_s(CLOCK_THREAD_CPUTIME_ID) - c0;
  return rr;
}

/* End of the source: decoder, resampler and encoder drained into the queue. */
static int audioEof(DtsRemuxGen *g, char *err, size_t errn) {
  double c0 = now_s(CLOCK_THREAD_CPUTIME_ID);
  int rr = 0;
  avcodec_send_packet(g->dec, NULL);
  if (receiveFrames(g, err, errn) < 0) rr = -1;
  if (!rr && g->swr) {
    uint8_t **buf = NULL;
    int ch = g->src->info.out_channels;
    int64_t pos = g->grid + av_audio_fifo_size(g->fifo);
    if (av_samples_alloc_array_and_samples(&buf, NULL, ch, 4096, AV_SAMPLE_FMT_FLTP, 0) >= 0) {
      int n = swr_convert(g->swr, buf, 4096, NULL, 0);
      if (n > 0) rr = place(g, buf, n, pos, err, errn);
      av_freep(&buf[0]); av_freep(&buf);
    }
  }
  if (!rr) rr = encodeReady(g, 1, err, errn);
  if (!rr) { avcodec_send_frame(g->enc, NULL); rr = drainEncoder(g, err, errn); }
  g->encEof = 1;
  g->audioCpu += now_s(CLOCK_THREAD_CPUTIME_ID) - c0;
  return rr;
}

static int64_t kfTs(DtsRemuxGen *g, const AVPacket *p) {
  /* MP4/MOV index entries are DTS; Matroska Cues are block timecodes (PTS). */
  if (g->src->mov && p->dts != AV_NOPTS_VALUE) return p->dts;
  return p->pts != AV_NOPTS_VALUE ? p->pts : p->dts;
}

static int videoPacket(DtsRemuxGen *g, AVPacket *p, char *err, size_t errn) {
  int key = (p->flags & AV_PKT_FLAG_KEY) != 0;
  if (p->pts == AV_NOPTS_VALUE) p->pts = p->dts;
  if (p->pts == AV_NOPTS_VALUE) return 0;
  if (!g->vstarted) {
    if (!key) return 0;          /* nothing before the first keyframe decodes */
    g->vstarted = 1;
  }
  if (key) {
    int t = tagVideo(g, kfTs(g, p));
    if (t > g->vseg) g->vseg = t;
  }
  if (p->duration <= 0) p->duration = g->vdur;
  g->lastDemuxV = p->pts * av_q2d(g->src->vtb);
  /* GOP of the first keyframe of the session: IDR (closed) or CRA (open, with
   * RASL pictures that need the previous GOP). One log line per source; it is
   * the first suspect when one file lags on HLS and plays smooth on the TS. */
  { DtsRemux *r = g->src;
    if (!atomic_load(&r->gopLogged) && g->gopPkts < 48 && r->vpar->codec_id == AV_CODEC_ID_HEVC) {
      int ls = r->vpar->extradata_size > 22 && r->vpar->extradata[0] == 1 ? (r->vpar->extradata[21] & 3) + 1 : 0;
      uint32_t m = hevcTipos(p->data, p->size, ls);
      if (key && !g->gopKey) g->gopKey = (m & (3u << 19)) ? 19 : (m & (1u << 21)) ? 21 : (m & (7u << 16)) ? 16 : -1;
      if (g->gopKey) {
        if (m & (3u << 8)) g->gopRasl++;
        if (m & (3u << 6)) g->gopRadl++;
        if (++g->gopPkts >= 48 && !atomic_exchange(&r->gopLogged, 1)) {
          printf("[dts-tpk] gop: quadro-chave %s, %d RASL e %d RADL nos 48 pacotes seguintes%s\n",
                 g->gopKey == 19 ? "IDR (GOP fechado)" : g->gopKey == 21 ? "CRA (GOP aberto)" : g->gopKey == 16 ? "BLA" : "?",
                 g->gopRasl, g->gopRadl, g->gopRasl ? ": quadros que dependem do GOP anterior" : "");
          fflush(stdout);
        }
      }
    } }
  { const char *why = qFull(&g->vq, (size_t)p->size, 1);
    if (why) { fail(err, errn, why, 0); return -1; } }
  AVPacket *c = av_packet_alloc();
  if (!c) { fail(err, errn, "Out of memory", 0); return -1; }
  av_packet_move_ref(c, p);
  if (qPush(&g->vq, c, g->vseg, 1) < 0) { av_packet_free(&c); fail(err, errn, "Out of memory", 0); return -1; }
  return 0;
}

/* First VCL NAL type of a video packet (seek diagnostics, owner 28/11/2026):
 * Annex B or length-prefixed (avcC/hvcC). -1 unknown. */
static int nalPrimeiroVcl(const AVCodecParameters *par, const uint8_t *d, int n) {
  int hevc = par && par->codec_id == AV_CODEC_ID_HEVC, ls = 4, i;
  if (!d || n < 5) return -1;
  if (d[0] == 0 && d[1] == 0 && (d[2] == 1 || (d[2] == 0 && d[3] == 1))) {
    for (i = 0; i + 3 < n; i++)
      if (d[i] == 0 && d[i + 1] == 0 && d[i + 2] == 1) {
        int t = hevc ? (d[i + 3] >> 1) & 63 : d[i + 3] & 31;
        if (hevc ? t < 32 : (t >= 1 && t <= 5)) return t;
        i += 2;
      }
    return -1;
  }
  if (par && par->extradata && par->extradata[0] == 1) {
    if (hevc && par->extradata_size > 22) ls = (par->extradata[21] & 3) + 1;
    else if (!hevc && par->extradata_size >= 5) ls = (par->extradata[4] & 3) + 1;
  }
  for (i = 0; i + ls < n;) {
    int len = 0, k, t;
    for (k = 0; k < ls; k++) len = (len << 8) | d[i + k];
    i += ls;
    if (len <= 0 || i + len > n) return -1;
    t = hevc ? (d[i] >> 1) & 63 : d[i] & 31;
    if (hevc ? t < 32 : (t >= 1 && t <= 5)) return t;
    i += len;
  }
  return -1;
}
/* The seek diagnostics of one packet, in its own time base, before the rescale. */
static void statsPkt(DtsRemuxGen *g, const AVPacket *p, AVRational tb, DtsRemuxStats *st, int video) {
  double s0;
  if (!st) return;
  s0 = p->pts != AV_NOPTS_VALUE ? p->pts * av_q2d(tb) : -1.0;
  if (video) {
    if (st->video_pkts == 0) {
      st->first_key = (p->flags & AV_PKT_FLAG_KEY) != 0;
      st->first_nal = nalPrimeiroVcl(g->src->vpar, p->data, p->size);
      st->first_dts_s = p->dts != AV_NOPTS_VALUE ? p->dts * av_q2d(tb) : -1.0;
      st->min_vpts_s = s0;
    } else if (s0 >= 0.0 && (st->min_vpts_s < 0.0 || s0 < st->min_vpts_s)) st->min_vpts_s = s0;
  } else if (st->audio_pkts == 0) st->first_audio_s = s0;
}

static int writePkt(DtsRemuxGen *g, AVPacket *p, AVRational tb, AVStream *os, DtsRemuxStats *st, int video) {
  int rr;
  statsPkt(g, p, tb, st, video);
  av_packet_rescale_ts(p, tb, os->time_base);
  if (!video && g->src->audio_offset_ms) {
    int64_t shift = av_rescale_q(g->src->audio_offset_ms, (AVRational){1, 1000}, os->time_base);
    if (p->pts != AV_NOPTS_VALUE) p->pts += shift;
    if (p->dts != AV_NOPTS_VALUE) p->dts += shift;
  }
  p->stream_index = os->index;
  rr = av_interleaved_write_frame(g->oc, p);
  av_packet_free(&p);
  if (rr >= 0 && st) { if (video) st->video_pkts++; else st->audio_pkts++; }
  return rr;
}

/* Video of segment `target` whose lookahead is complete. */
static int emitVideo(DtsRemuxGen *g, int target, DtsRemuxStats *st, char *err, size_t errn) {
  double tb = av_q2d(g->src->vtb);
  while (g->vq.n > 0) {
    QPkt *h = &g->vq.v[0];
    if (h->seg < target) { AVPacket *p = qPop(&g->vq); av_packet_free(&p); continue; }
    if (h->seg > target) break;
    if (!g->demuxEof && g->vq.n <= LOOK) break;
    int64_t d;
    if (g->src->mov && h->p->dts != AV_NOPTS_VALUE) d = h->p->dts;
    else {
      /* The n-th packet in decode order gets the n-th SMALLEST pts (the
       * presentation timeline, one frame per step), minus LOOK frames. The
       * first version took min(pts[n..n+LOOK]), which with B-pyramids stalls
       * and jumps: DTS came out in pairs 1 tick apart, then +2 frames (seen in
       * every TS made here). Popping the smallest pending pts keeps them one
       * frame apart and still depends only on the packets: a segment made
       * alone pops the same values as the same span of a continuous run. */
      int64_t mn = INT64_MAX;
      for (int i = 0; i <= LOOK && i < g->vq.n; i++) {
        int64_t q = g->vq.v[i].p->pts;
        if ((g->lastPop == UNSET || q > g->lastPop) && q < mn) mn = q;
      }
      for (int i = 0; i < g->npend; i++)
        if ((g->lastPop == UNSET || g->pend[i] > g->lastPop) && g->pend[i] < mn) mn = g->pend[i];
      if (mn == INT64_MAX) mn = h->p->pts;
      g->lastPop = mn;
      { int k = 0;   /* drop the popped; keep this packet's pts if still pending */
        for (int i = 0; i < g->npend; i++) if (g->pend[i] > mn) g->pend[k++] = g->pend[i];
        g->npend = k;
        if (h->p->pts > mn && g->npend < (int)(sizeof g->pend / sizeof *g->pend)) g->pend[g->npend++] = h->p->pts; }
      d = mn - LOOK * g->vdur;
    }
    if (g->lastDts != UNSET && d <= g->lastDts) d = g->lastDts + 1;
    if (d > h->p->pts) d = h->p->pts;
    g->lastDts = d;
    AVPacket *p = qPop(&g->vq);
    p->dts = d;
    double ps = p->pts * tb, dur = p->duration * tb;
    if (st) {
      if (st->video_pkts == 0) st->first_pts_s = ps;
      if (ps > st->last_pts_s) st->last_pts_s = ps;
    }
    g->logMedia += dur; g->mediaTotal += dur;
    if (g->hevcFix) {
      uint8_t *nb = NULL;
      int nn = dts_remux_hevc_annexb(g->src->hvccB, g->src->hvccBN, g->src->hvccLen, p->data, p->size, &nb);
      if (nn > 0) {
        AVBufferRef *b = av_buffer_create(nb, (size_t)nn + AV_INPUT_BUFFER_PADDING_SIZE, av_buffer_default_free, NULL, 0);
        if (!b) { av_free(nb); av_packet_free(&p); fail(err, errn, "Out of memory", 0); return -1; }
        av_buffer_unref(&p->buf);
        p->buf = b; p->data = b->data; p->size = nn;
      }
      /* nn <= 0: left as is; the muxer's own filter converts it, as before */
    }
    int rr = writePkt(g, p, g->src->vtb, g->ov, st, 1);
    if (rr < 0) { fail(err, errn, g->wfail ? "Client closed" : "Mux video", rr); return g->wfail ? -2 : -1; }
  }
  return 0;
}

static int emitAudio(DtsRemuxGen *g, int target, DtsRemuxStats *st, char *err, size_t errn) {
  while (g->aq.n > 0) {
    QPkt *h = &g->aq.v[0];
    if (h->seg < target) { AVPacket *p = qPop(&g->aq); av_packet_free(&p); continue; }
    if (h->seg > target) break;
    int rr = writePkt(g, qPop(&g->aq), (AVRational){1, 48000}, g->oa, st, 0);
    if (rr < 0) { fail(err, errn, g->wfail ? "Client closed" : "Mux audio", rr); return g->wfail ? -2 : -1; }
  }
  return 0;
}

/* MATROSKA WITHOUT CUES: a time past the index, found by bytes (adapted from
 * stremio-origin/tizen, tools/dts/sbdts.c). FFmpeg's own seek by time reads
 * the file from the last keyframe it knows up to the target, so a jump an
 * hour into a remux without Cues read gigabytes. Here: guess the byte from
 * the time, scan 1 MiB there for a Cluster (its ID 1F 43 B6 75, its size, an
 * optional CRC-32, then its Timestamp E7), correct the guess from the time
 * found a few times, and hand the demuxer that Cluster as a one-entry index:
 * its seek then starts there and reads on only to the next keyframe (Cluster
 * timestamps are in the track time base, TimestampScale). 1 found (entry
 * added), 0 not (the seek goes on by time, as before). */
#define LOC_SCAN (1 << 20)
static int clusterAt(AVIOContext *pb, uint8_t *b, int64_t from, int64_t *pos, int64_t *ts) {
  if (from < 0) from = 0;
  if (avio_seek(pb, from, SEEK_SET) < 0) return 0;
  int got = 0;
  while (got < LOC_SCAN) { int k = avio_read(pb, b + got, LOC_SCAN - got); if (k <= 0) break; got += k; }
  for (int i = 0; i + 16 < got; i++) {
    if (b[i] != 0x1F || b[i + 1] != 0x43 || b[i + 2] != 0xB6 || b[i + 3] != 0x75) continue;
    int o = i + 4, l = 1; unsigned m = 0x80;
    while (l <= 8 && !(b[o] & m)) { l++; m >>= 1; }
    if (l > 8) continue;
    o += l;                                                     /* the Cluster's size */
    if (o + 6 < got && b[o] == 0xBF && b[o + 1] == 0x84) o += 6; /* a CRC-32 first */
    if (o + 2 >= got || b[o] != 0xE7) continue;
    int n = b[o + 1] & 0x7F;
    if (!(b[o + 1] & 0x80) || n < 1 || n > 8 || o + 2 + n > got) continue;
    uint64_t v = 0;
    for (int j = 0; j < n; j++) v = v << 8 | b[o + 2 + j];
    *pos = from + i; *ts = (int64_t)v;
    return 1;
  }
  return 0;
}
static int locateCluster(DtsRemuxGen *g, int64_t want) {
  DtsRemux *r = g->src;
  AVIOContext *pb = g->ic->pb;
  AVStream *V = g->ic->streams[r->vs];
  double tb = av_q2d(r->vtb), at = want * tb, dur = r->endS > 0 ? r->endS : 0;
  int64_t size = pb ? avio_size(pb) : -1, cp = 0, ct = 0, pos = -1, pts = 0;
  if (size <= 0) size = dts_engine_size(g->eng);
  if (size <= 0) size = r->info.size_bytes;
  if (r->mov || !pb || size <= (8 << 20) || dur <= 1 || at <= 1) {
    printf("[dts-tpk] no-Cues seek to %.0f s: by time (%s)\n", at, r->mov ? "MP4" : size <= (8 << 20) ? "size unknown" : "no duration");
    fflush(stdout);
    return 0;
  }
  uint8_t *b = av_malloc(LOC_SCAN);
  if (!b) return 0;
  double t0 = now_s(CLOCK_MONOTONIC);
  int64_t guess = (int64_t)(at / dur * (double)size);
  int tries = 0;
  for (; tries < 6; tries++) {
    if (guess > size - (2 << 20)) guess = size - (2 << 20);
    if (guess < 0) guess = 0;
    if (!clusterAt(pb, b, guess, &cp, &ct)) { guess -= LOC_SCAN; if (guess < 0) break; continue; }
    double t = ct * tb;
    if (t <= at) { pos = cp; pts = ct; }                       /* at or before: its keyframes follow */
    if (t <= at && at - t < 6) break;
    int64_t np = guess + (int64_t)((at - t - 2) / dur * (double)size);
    if (llabs(np - guess) < (256 << 10)) { if (t > at && guess > LOC_SCAN) np = guess - LOC_SCAN; else break; }
    guess = np;
  }
  av_free(b);
  if (pos < 0) {
    printf("[dts-tpk] no-Cues seek to %.0f s: no Cluster found in %d look(s), seeking by time\n", at, tries + 1);
    fflush(stdout);
    return 0;
  }
  av_add_index_entry(V, pos, pts, 0, 0, AVINDEX_KEYFRAME);
  printf("[dts-tpk] no-Cues seek to %.0f s: Cluster at %.1f s (byte %lld MiB) in %d look(s), %.0f ms\n",
         at, pts * tb, (long long)(pos >> 20), tries + 1, (now_s(CLOCK_MONOTONIC) - t0) * 1000.0);
  fflush(stdout);
  return 1;
}

/* Seek to the keyframe `kf` (video time base); audio grid from b48. */
static int freshStart(DtsRemuxGen *g, int64_t kf, int64_t b48, char *err, size_t errn) {
  int rr;
  qClear(&g->vq); qClear(&g->aq);
  closeMux(g, 0);
  if (resetAudio(g, err, errn) < 0) return -1;
  g->demuxEof = 0; g->vseg = -1; g->vstarted = 0; g->lastDts = UNSET; g->nextSeg = -1;
  g->npend = 0; g->lastPop = UNSET;
  g->gridLazy = b48 == GRID_LAZY;
  if (b48 == UNSET || b48 <= 0) g->grid = 0;
  else {
    int64_t g0 = (b48 / g->frame) * g->frame - (int64_t)PREROLL * g->frame;
    g->grid = g0 < 0 ? 0 : g0;
  }
  /* A stopped or interrupted run leaves the read error sticky in the AVIO
   * context; the seek below starts clean. */
  if (g->ic->pb) { g->ic->pb->error = 0; g->ic->pb->eof_reached = 0; }
  rr = avformat_seek_file(g->ic, g->src->vs, INT64_MIN, kf, kf, AVSEEK_FLAG_BACKWARD);
  if (rr < 0) {
    /* No index entry: seek by time on any stream. */
    int64_t t = av_rescale_q(kf, g->src->vtb, AV_TIME_BASE_Q);
    rr = avformat_seek_file(g->ic, -1, INT64_MIN, t, t, AVSEEK_FLAG_BACKWARD);
  }
  if (rr < 0) { fail(err, errn, "Container seek", rr); return -1; }
  return 0;
}

static double genCpu(DtsRemuxGen *g) {
  return g->cpuAcc + (g->inRun ? now_s(CLOCK_THREAD_CPUTIME_ID) - g->runCpu0 : 0.0);
}

static void rollingLog(DtsRemuxGen *g, int force) {
  if (g->logWall > 0 && g->logMedia < 30.0 && !(force && g->logMedia > 1.0)) return;
  struct rusage ru;
  double cpu = genCpu(g), wall = now_s(CLOCK_MONOTONIC), proc = 0;
  DtsEngineMetrics m;
  if (!getrusage(RUSAGE_SELF, &ru))
    proc = ru.ru_utime.tv_sec + ru.ru_utime.tv_usec / 1e6 + ru.ru_stime.tv_sec + ru.ru_stime.tv_usec / 1e6;
  dts_engine_metrics(g->eng, &m);
  double blocked = m.range_blocked_ns / 1e9;
  if (g->logWall > 0) {
    double media = g->logMedia, dw = wall - g->logWall;
    printf("[dts-tpk] cpu: converter %.1f%% of one core (audio %.1f%%), app total %.1f%% over %.0f s of media; "
           "made in %.1f s (%.1fx realtime), waited %.1f s for the network\n",
           100.0 * (cpu - g->logCpu) / media, 100.0 * (g->audioCpu - g->logAudio) / media,
           dw > 0 ? 100.0 * (proc - g->logProc) / dw : 0.0, media, dw, dw > 0 ? media / dw : 0.0,
           blocked - g->logBlocked);
    fflush(stdout);
  }
  g->logCpu = cpu; g->logAudio = g->audioCpu; g->logWall = wall; g->logProc = proc;
  g->logBlocked = blocked; g->logMedia = 0;
}

int dts_remux_gen_run(DtsRemuxGen *g, int seg, double startS, const char *fmt,
                      DtsRemuxWrite w, void *opaque, volatile int *stop,
                      DtsRemuxStats *st, char *err, size_t errn) {
  DtsRemux *r;
  DtsRemuxStats local;
  int target, rr = 0, fresh;
  double c0, w0;
  DtsEngineMetrics m0, m1;
  if (err && errn) err[0] = 0;
  if (!g) { fail(err, errn, "No generator", 0); return -1; }
  r = g->src;
  if (!st) st = &local;
  memset(st, 0, sizeof *st);
  c0 = now_s(CLOCK_THREAD_CPUTIME_ID); w0 = now_s(CLOCK_MONOTONIC);
  double a0 = g->audioCpu;
  g->runCpu0 = c0; g->inRun = 1;
  dts_engine_metrics(g->eng, &m0);
  if (g->logWall <= 0) rollingLog(g, 0);   /* starts the 30 s window */
  g->w = w; g->wop = opaque; g->wfail = 0; g->bytes = 0;
  /* A previous interrupt is over: this run reads again. Cleared BEFORE *stop
   * is read, so an interrupt racing with the start is never lost (the caller
   * sets *stop first, then interrupts). */
  atomic_store(&g->interrupted, 0);
  dts_engine_interrupt(g->eng, 0);
  if (stop && *stop) { rr = -2; goto out; }
  if (seg >= 0) {
    if (seg >= r->nseg) { fail(err, errn, "No such segment", 0); rr = -1; goto out; }
    fresh = g->nextSeg != seg || !g->oc;
    st->fresh = fresh;
    g->prog = 0; target = seg;
    if (fresh && freshStart(g, r->segTs[seg], r->segB48[seg], err, errn) < 0) { rr = -1; goto out; }
    if (fresh) { if (openMux(g, "mpegts", err, errn) < 0) { rr = g->wfail ? -2 : -1; goto out; } }
    else av_opt_set(g->oc->priv_data, "mpegts_flags", "resend_headers", 0);  /* PAT/PMT open the segment */
  } else {
    int64_t want = av_rescale_q((int64_t)llround(startS * 1000.0), (AVRational){1, 1000}, r->vtb);
    int k = r->nkf > 0 ? floorIdx(r->kf, r->nkf, want) : -1;
    /* Past the end of an incomplete index (MKV without Cues): seek by time; the
     * demuxer reads on to the keyframe at or before `want`. */
    int pastIdx = !r->info.index_complete && (r->nkf < 1 || want > r->kf[r->nkf - 1]);
    int64_t kf = pastIdx ? want : k >= 0 ? r->kf[k] : (r->nkf > 0 ? r->kf[0] : want);
    fresh = 1; g->prog = 1; target = 0;
    st->fresh = 1;
    /* By time, the keyframe the demuxer lands on (at or before `want`) is
     * not known here: every one after the seek counts. */
    g->progKf = pastIdx ? INT64_MIN : kf; g->progStartS = kf * av_q2d(r->vtb);
    g->progB48 = startS <= 0.05 ? UNSET : pastIdx ? GRID_LAZY : llround(g->progStartS * 48000.0);
    if (g->progStartS < 0) g->progStartS = 0;
    if (pastIdx && startS > 1) locateCluster(g, want);   /* MKV without Cues: by bytes, not by reading on */
    if (freshStart(g, kf, g->progB48, err, errn) < 0) { rr = -1; goto out; }
    if (openMux(g, fmt && *fmt ? fmt : "mpegts", err, errn) < 0) { rr = g->wfail ? -2 : -1; goto out; }
  }
  for (;;) {
    if ((stop && *stop) || (r->extCancel && *r->extCancel)) { fail(err, errn, "Stopped", 0); rr = -2; break; }
    if ((rr = emitVideo(g, target, st, err, errn)) < 0) break;
    if ((rr = emitAudio(g, target, st, err, errn)) < 0) break;
    rollingLog(g, 0);
    int vDone = (g->vq.n > 0 && g->vq.v[0].seg > target) || (g->demuxEof && g->vq.n == 0);
    int aDone = (g->aq.n > 0 && g->aq.v[0].seg > target) || (g->encEof && g->aq.n == 0);
    /* No audio past the boundary although the video is 4 s beyond it: the
     * track ended or has a hole. The segment goes out without it. */
    if (vDone && !aDone && !g->prog && seg + 1 < r->nseg && g->lastDemuxV > r->segS[seg + 1] + 4.0) aDone = 1;
    if (vDone && aDone) break;
    if (g->demuxEof) {
      if (!g->encEof) { if ((rr = audioEof(g, err, errn)) < 0) break; continue; }
      break;
    }
    rr = av_read_frame(g->ic, g->pk);
    if (rr == AVERROR_EOF) { g->demuxEof = 1; rr = 0; continue; }
    if (rr < 0) {
      if (rr == AVERROR_EXIT || (r->extCancel && *r->extCancel)) { fail(err, errn, "Stopped", 0); rr = -2; }
      else { fail(err, errn, "Container read", rr); rr = -1; }
      break;
    }
    if (g->pk->stream_index == r->vs) rr = videoPacket(g, g->pk, err, errn);
    else if (g->pk->stream_index == r->as) rr = audioPacket(g, g->pk, err, errn);
    else if (r->as < 0) tapPacket(g->ic, g->pk);
    av_packet_unref(g->pk);
    if (r->as < 0) tapDiscard(g->ic, r->vs, r->as);
    if (rr < 0) break;
  }
  if (rr >= 0) {
    /* End of segment: interleaving queue and the TS muxer's PES buffers out. */
    av_interleaved_write_frame(g->oc, NULL);
    av_write_frame(g->oc, NULL);
    if (g->oc->pb) avio_flush(g->oc->pb);
    if (g->wfail) { fail(err, errn, "Client closed", 0); rr = -2; }
  }
out:
  /* Whatever failed while the player had already given up on this run (its
   * reads were cut by the interrupt, a seek among them) is a stop, not an
   * error: no 500 for a client that is gone, no error in the summary. */
  if (rr == -1 && ((stop && *stop) || atomic_load(&g->interrupted) || (r->extCancel && *r->extCancel))) rr = -2;
  if (rr == -2) fail(err, errn, "Stopped", 0);
  if (rr >= 0 && !g->prog && seg + 1 < r->nseg && !g->demuxEof) {
    g->nextSeg = seg + 1;           /* continuation: muxer and queues stay */
  } else {
    closeMux(g, rr >= 0);
    g->nextSeg = -1;
  }
  st->bytes_out = g->bytes;
  st->wall_s = now_s(CLOCK_MONOTONIC) - w0;
  st->cpu_s = now_s(CLOCK_THREAD_CPUTIME_ID) - c0;
  g->cpuAcc += st->cpu_s; g->inRun = 0;
  st->audio_cpu_s = g->audioCpu - a0;
  dts_engine_metrics(g->eng, &m1);
  st->range_wait_s = (m1.range_blocked_ns - m0.range_blocked_ns) / 1e9;
  if (g->badAudio) {
    printf("[dts-tpk] audio: %ld corrupt unit(s) skipped by the decoder\n", g->badAudio);
    fflush(stdout);
    g->badAudio = 0;
  }
  if (g->prog || rr < 0) rollingLog(g, 1);
  g->w = NULL; g->wop = NULL;
  return rr < 0 ? rr : 0;
}

#endif
#else
/* DTS / TrueHD -> Dolby Digital remux for the Samsung .tpk. See dts_remux.h and
 * docs/features/dts/README.md.
 *
 * What the PC prototype proved on the host, kept here:
 *  - VIDEO is never decoded: packets go to the muxer byte for byte. Matroska
 *    stores PTS only and there is no software video decoder to learn the
 *    reorder depth, so DTS = min(pts[n..n+LOOK]) - LOOK*frame, from an 8-packet
 *    lookahead. It depends only on the packets themselves, so a segment made
 *    alone and the same span of a continuous run get the same DTS.
 *  - Segments are cut in DECODE order at keyframes of the container index
 *    (open GOP: leading pictures after a CRA belong to the CRA's segment).
 *  - AUDIO is placed sample-exactly: container ticks are coarse (Matroska 1 ms)
 *    and the first frames after a seek can carry a stale timestamp (TrueHD), so
 *    each frame only narrows a window for the offset; the window is snapped to
 *    the codec frame grid and LOCKED, and from there the position is offset +
 *    samples counted. Only a jump > 100 ms resyncs.
 *  - AC3 frames sit on ONE global grid (n * 1536 samples from t = 0), so the
 *    audio cut at a segment boundary is the same in every run.
 *  - One fixed timeline: +10 s output offset, the muxer's own negative-time
 *    shift disabled (it shifted each run by a different amount).
 *
 * New here: a generator CONTINUES from segment N to N+1 without seeking. The
 * packets read past a boundary stay queued, tagged with their segment, and the
 * codec state carries on, so consecutive HLS segments cost no extra download.
 * A fresh start (first segment, seek, parallel request) seeks straight to the
 * segment's keyframe; its first audio frames are silence until the decoder
 * has real samples (~0.1 s), which is fine at a seek. */
#include "dts_remux.h"
#include "dts_engine.h"
#include "dts_qcap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Shared by the Samsung player, the webOS HLS experiment and host tests. */
#include "../audiooffset.h"
#include <stdatomic.h>
static atomic_int audioOffsetMs;
void dts_remux_set_audio_offset_ms(int ms) { atomic_store(&audioOffsetMs, audio_offset_ms(ms)); }

#if !defined(NV_DTS_FFMPEG) || !(defined(NV_TPK) || defined(NV_DTS_REMUX_TEST) || defined(NV_WEBOS_HLS_TEST))
int dts_remux_available(void) { return 0; }
DtsRemux *dts_remux_open(const char *u, const char *h, int t, int s, double g, volatile int *c, char *err, size_t n) {
  (void)u; (void)h; (void)t; (void)s; (void)g; (void)c;
  if (err && n) snprintf(err, n, "converter not built");
  return NULL;
}
DtsRemux *dts_remux_new(volatile int *c) { (void)c; return NULL; }
int dts_remux_probe(DtsRemux *r, const char *u, const char *h, int t, int s, double g, char *err, size_t n) {
  (void)r; (void)u; (void)h; (void)t; (void)s; (void)g;
  if (err && n) snprintf(err, n, "converter not built");
  return -1;
}
const DtsRemuxInfo *dts_remux_info(const DtsRemux *r) { (void)r; return NULL; }
double dts_remux_segment_start(const DtsRemux *r, int s) { (void)r; (void)s; return 0; }
double dts_remux_segment_duration(const DtsRemux *r, int s) { (void)r; (void)s; return 0; }
int dts_remux_segment_at(const DtsRemux *r, double t) { (void)r; (void)t; return -1; }
double dts_remux_keyframe_before(const DtsRemux *r, double t) { (void)r; return t; }
void dts_remux_cancel(DtsRemux *r) { (void)r; }
void dts_remux_close(DtsRemux *r) { (void)r; }
DtsRemuxGen *dts_remux_gen_new(DtsRemux *r, char *err, size_t n) {
  (void)r; if (err && n) snprintf(err, n, "converter not built"); return NULL;
}
int dts_remux_gen_next(const DtsRemuxGen *g) { (void)g; return -1; }
int dts_remux_gen_run(DtsRemuxGen *g, int s, double t, const char *f, DtsRemuxWrite w, void *o,
                      volatile int *stop, DtsRemuxStats *st, char *err, size_t n) {
  (void)g; (void)s; (void)t; (void)f; (void)w; (void)o; (void)stop; (void)st;
  if (err && n) snprintf(err, n, "converter not built");
  return -1;
}
void dts_remux_gen_free(DtsRemuxGen *g) { (void)g; }
void dts_remux_gen_interrupt(DtsRemuxGen *g) { (void)g; }
double dts_remux_gen_start_s(const DtsRemuxGen *g) { (void)g; return 0; }
void dts_remux_set_queue_budget_mib(int mib) { (void)mib; }
#ifdef NV_WEBOS_HLS_TEST
void dts_remux_set_webos(DtsRemux *r, const DtsWebosHls *o) { (void)r; (void)o; }
int dts_remux_webos_audio_tracks(const DtsRemux *r, DtsHlsAudioTrack *out, int max, int *selected) {
  (void)r; (void)out; (void)max; *selected = -1; return 0;
}
void dts_remux_gen_buffer_info(const DtsRemuxGen *g, DtsBufferInfo *b) { (void)g; *b = (DtsBufferInfo){0}; }
int dts_remux_webos_select_audio(DtsRemux *r, int ordinal) { (void)r; (void)ordinal; return 0; }
#endif
#else

#include <math.h>
#include "dts_grade.h"
#include <time.h>
#include <stdarg.h>
#include <pthread.h>
#include <stdatomic.h>
#include <sys/resource.h>
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/audio_fifo.h>
#include <libavutil/channel_layout.h>
#include <libavutil/opt.h>
#include <libavutil/dovi_meta.h>
#include <libavutil/intreadwrite.h>
#ifdef NV_WEBOS_HLS_TEST
#include <libavutil/parseutils.h>
#endif
#include "dv7.h"
#include <libswresample/swresample.h>

#define LOOK 8                   /* video DTS lookahead (>= reorder depth) */
#define PREROLL 2                /* encoder frames before the first one sent */
#define WIN_MIN_SRC 2048         /* source samples seen before the anchor locks */
#define MAX_GAP_S 5              /* longer audio holes skip ahead instead of padding */
#define TS_OFFSET_S 10           /* fixed output offset (design 2.2-4) */
#define VQ_MAX_BYTES (192u << 20)
#define AQ_MAX_BYTES (16u << 20)
#define AQ_MAX_PKTS 16384
#define VQ_MAX_PKTS (1 << 18)
#define QUEUE_BUDGET_MIB 192
/* Encoded audio waiting for its video: in a sane file well under a segment.
 * Audio interleaved this far ahead of its video (or video gone while the audio
 * goes on) fails the run instead of growing until the TV runs out of memory:
 * 60 s is 4.8 MB of AC3 640k. */
#define AQ_MAX_S 60
#define ENGINES_MAX 8
#define UNSET INT64_MIN
#define GRID_LAZY (INT64_MIN + 1) /* b48: the grid starts at the first audio (seek by time) */

static double now_s(clockid_t c) {
  struct timespec t;
  if (clock_gettime(c, &t)) return 0;
  return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

/* FFmpeg's own errors reach the app log, a few per source, with anything that
 * looks like an address cut (the URL never reaches FFmpeg: custom I/O only,
 * but container metadata could still carry one). */
static atomic_int logBudget;
static void avLog(void *avcl, int level, const char *fmt, va_list vl) {
  char line[200], *h;
  (void)avcl;
  if (level > AV_LOG_ERROR || atomic_fetch_sub(&logBudget, 1) <= 0) return;
  vsnprintf(line, sizeof line, fmt, vl);
  if ((h = strstr(line, "://")) != NULL) snprintf(h, sizeof line - (size_t)(h - line), "<cut>\n");
  h = line + strlen(line);
  while (h > line && (h[-1] == '\n' || h[-1] == '\r')) *--h = 0;
  printf("[dts-tpk] ffmpeg: %s\n", line);
  fflush(stdout);
}
static pthread_once_t logOnce = PTHREAD_ONCE_INIT;
static void logInit(void) { av_log_set_callback(avLog); }

typedef struct { AVPacket *p; int seg; } QPkt;
typedef struct { QPkt *v; int n, cap; size_t bytes; } Q;

static atomic_size_t gQueued;
static atomic_size_t gBudget = (size_t)QUEUE_BUDGET_MIB << 20;
void dts_remux_set_queue_budget_mib(int mib) {
  if (mib >= 32 && mib <= 512) atomic_store(&gBudget, (size_t)mib << 20);
}
static const char *qFull(const Q *q, size_t add, int video) {
  switch (dtsQcapAdmit(q->bytes, q->n, add, video ? VQ_MAX_BYTES : AQ_MAX_BYTES,
                       video ? VQ_MAX_PKTS : AQ_MAX_PKTS, &gQueued, atomic_load(&gBudget))) {
    case DTS_QCAP_BYTES: return video ? "Video queue full (audio missing?)" : "Audio queue full (video missing?)";
    case DTS_QCAP_PKTS: return "Queue packet limit reached";
    case DTS_QCAP_BUDGET: return "Queue memory budget reached";
    default: return NULL;
  }
}
static int qPush(Q *q, AVPacket *p, int seg, int video) {
  if (qFull(q, (size_t)p->size, video)) return -1;
  /* Reserve atomically: parallel generators must not both admit the last bytes. */
  size_t total = atomic_load(&gQueued), add = (size_t)p->size;
  do {
    size_t budget = atomic_load(&gBudget);
    if (total > budget || add > budget - total) return -1;
  } while (!atomic_compare_exchange_weak(&gQueued, &total, total + add));
  if (q->n == q->cap) {
    int cap = q->cap ? q->cap * 2 : 64;
    QPkt *v = realloc(q->v, (size_t)cap * sizeof *v);
    if (!v) { atomic_fetch_sub(&gQueued, add); return -1; }
    q->v = v; q->cap = cap;
  }
  q->v[q->n].p = p; q->v[q->n].seg = seg; q->n++;
  q->bytes += (size_t)p->size;
  return 0;
}
static AVPacket *qPop(Q *q) {
  AVPacket *p = q->v[0].p;
  q->bytes -= (size_t)p->size;
  atomic_fetch_sub(&gQueued, (size_t)p->size);
  memmove(q->v, q->v + 1, (size_t)(q->n - 1) * sizeof *q->v);
  q->n--;
  return p;
}
static void qClear(Q *q) {
  while (q->n) { AVPacket *p = qPop(q); av_packet_free(&p); }
  q->bytes = 0;
}

struct DtsRemux {
  DtsRemuxInfo info;
  char *url, *headers;
  DtsEngine *probe;                 /* readers are handed to the first generator */
  DtsEngine *audioProbe;
  int vs, as, mov, stereo_aac;
  int webos, ts, dv7, preserveMapping, allowDts, videoMib, audioMib;
  int64_t donorBase48, donorStart48;
  double donorRatio;
  int audio_offset_ms;             /* stable across this source's segments and seeks */
  AVCodecParameters *vpar, *apar;
  AVRational vtb, atb, vfps;
  int64_t *kf; int nkf;             /* keyframe index (video time base), sorted */
  /* HEVC from Matroska/MP4 (hvcC): its NAL arrays in Annex B and the NAL
   * length size, for dts_remux_hevc_annexb. */
  uint8_t *hvccB; int hvccBN, hvccLen;
  atomic_int gopLogged;             /* GOP line already printed for this source */
  int64_t *segTs, *segB48; double *segS; int nseg;
  double endS;
  int clipAudioAtVideoEnd;
  int pendingAs;                    /* webOS HLS: next audio stream, -1 = none (under lock) */
  pthread_mutex_t lock;
  DtsEngine *engines[ENGINES_MAX]; int nEngines;
  volatile int *extCancel;
  int cancelled;
#ifdef NV_WEBOS_HLS_TEST
  DtsWebosHls hls;
  DtsHlsAudioTrack audioTracks[DTS_TRACK_MAX];
  int audioTrackCount;
#endif
};

struct DtsRemuxGen {
  DtsRemux *src;
  DtsEngine *eng, *audioEng;
  atomic_int interrupted;           /* dts_remux_gen_interrupt during this run */
  AVFormatContext *ic, *audioFmt;
  AVStream *V, *A;
  int donorEof;
  AVCodecContext *dec, *enc;
  SwrContext *swr;
  AVChannelLayout swrIn, target; int swrRate, swrFmt;
  AVAudioFifo *fifo;
  AVFrame *fr, *ef;
  AVPacket *pk, *op;
  int frame;                        /* encoder frame size (1536 AC3, 1024 AAC) */
  int64_t grid;                     /* 48 kHz position of the next fifo sample */
  int gridLazy;                     /* grid not known yet: set by the first audio placed */
  int64_t lo, hi, cum, off, win;    /* audio anchor, source-rate samples */
  int warm, decoderLogged, layoutWarned;
  long badAudio;
  Q vq, aq;
  int vseg, vstarted;
  int64_t vdur, lastDts;
  int64_t pend[2 * LOOK + 2]; int npend; int64_t lastPop;   /* video DTS: emitted PTS not yet popped */
  int gopKey, gopRasl, gopRadl, gopPkts;   /* GOP diagnostics of this generator's first run (log only) */
  double lastDemuxV;                /* source seconds of the last video packet read */
  int demuxEof, encEof;
  int nextSeg;
  int prog; int64_t progKf, progB48; double progStartS;
  /* muxer kept across consecutive segments (continuity counters run on) */
  AVFormatContext *oc; AVStream *ov, *oa;
  int mp4Hls, dropHeader, sawRpu, hlsHeaderPending;
  uint8_t tsDesc[16]; int tsDescLen;   /* webOS TS: Dolby Vision descriptors for the video's PMT entry */
  size_t fragmentBytes;
  int hevcFix;                      /* this muxer is MPEG-TS and the video is HEVC with hvcC */
  DtsRemuxWrite w; void *wop; int wfail; int64_t bytes;
  /* rolling log, every 30 s of media */
  double logMedia, logCpu, logAudio, logWall, logProc, logBlocked, mediaTotal;
  /* CPU of this generator's work. Requests run on different connection
   * threads, so thread CPU is summed per run, never compared across threads. */
  double audioCpu, cpuAcc, runCpu0;
  int inRun;
};

static void fail(char *err, size_t n, const char *what, int code) {
  char d[64] = "";
  if (!err || !n) return;
  if (code < 0) av_strerror(code, d, sizeof d);
  snprintf(err, n, "%s%s%s", what, d[0] ? ": " : "", d);
}

/* VIDEO CODECS THE CONVERTER TAKES: HEVC and H.264 only. VC-1 and MPEG-2 do
 * not play from the converted TS/HLS on the TV (tested on the S95C), so those
 * files stay on the original, as on master. */
static int videoOk(enum AVCodecID id) { return id == AV_CODEC_ID_HEVC || id == AV_CODEC_ID_H264; }

/* HEVC NAL types of one packet (hvcC length prefix or Annex B), for the GOP
 * line of the log. Bit k of the result = NAL type k seen (types 0..31 only). */
static uint32_t hevcTipos(const uint8_t *d, int n, int lenSize) {
  uint32_t m = 0;
  if (n >= 4 && !d[0] && !d[1] && (d[2] == 1 || (!d[2] && d[3] == 1))) {
    for (int i = 0; i + 3 < n; i++)
      if (!d[i] && !d[i + 1] && d[i + 2] == 1) { int t = (d[i + 3] >> 1) & 0x3F; if (t < 32) m |= 1u << t; i += 2; }
    return m;
  }
  for (int i = 0; lenSize > 0 && i + lenSize < n;) {
    uint32_t l = 0;
    for (int k = 0; k < lenSize; k++) l = (l << 8) | d[i + k];
    i += lenSize;
    if (l == 0 || l > (uint32_t)(n - i)) break;
    { int t = (d[i] >> 1) & 0x3F; if (t < 32) m |= 1u << t; }
    i += (int)l;
  }
  return m;
}

/* HEVC TO ANNEX B FOR THE TS, keeping the stream's own parameter sets.
 * FFmpeg's hevc_mp4toannexb (which the TS muxer would insert by itself) puts
 * the hvcC parameter sets in front of EVERY keyframe, right before the IRAP
 * slice, so AFTER any VPS/SPS/PPS the packet already carries. A film whose
 * parameter sets change along the way (encoded in parts; Interstellar, all
 * three releases, Round 2) then decodes the later parts with the PPS of the
 * first one: blocks of garbage and frozen half frames that come and go with
 * the keyframes. Here the hvcC sets go in only when the keyframe packet does
 * not bring all of VPS, SPS and PPS itself; otherwise the output is what the
 * filter writes (4-byte start codes, NALs untouched).
 * Exported for the host check. Returns the size written to *out (allocated
 * here), 0 when the packet is left as is (already Annex B), -1 on a malformed
 * packet (also left as is: the muxer's filter takes it, as before). */
static int dts_remux_hevc_annexb(const uint8_t *hvccB, int hvccBN, int lenSize, int lengthsKnown,
                          const uint8_t *d, int n, uint8_t **out) {
  int i, have = 0, irap = -1, total = 0, k = 0;
  *out = NULL;
  if (lenSize < 1 || lenSize > 4 || n < lenSize) return 0;
  /* A first NAL of 256-511 bytes with 4-byte lengths also starts 00 00 01:
   * packets this file converted itself are never sniffed. */
  if (!lengthsKnown && n >= 4 && !d[0] && !d[1] && (d[2] == 1 || (!d[2] && d[3] == 1))) return 0;
  for (i = 0; i < n;) {   /* pass 1: sizes, the first IRAP, the sets before it */
    uint32_t l = 0; int t;
    if (n - i < lenSize) return -1;
    for (int b = 0; b < lenSize; b++) l = (l << 8) | d[i + b];
    i += lenSize;
    if (l < 2 || l > (uint32_t)(n - i)) return -1;
    t = (d[i] >> 1) & 0x3F;
    if (irap < 0 && t >= 16 && t <= 23) irap = i;
    if (irap < 0 && t >= 32 && t <= 34) have |= 1 << (t - 32);
    total += 4 + (int)l;
    i += (int)l;
  }
  if (irap >= 0 && have != 7) total += hvccBN; else irap = -1;
  if (!(*out = av_malloc((size_t)total + AV_INPUT_BUFFER_PADDING_SIZE))) return -1;
  for (i = 0; i < n;) {   /* pass 2: write */
    uint32_t l = 0;
    for (int b = 0; b < lenSize; b++) l = (l << 8) | d[i + b];
    i += lenSize;
    if (i == irap && hvccBN > 0) { memcpy(*out + k, hvccB, (size_t)hvccBN); k += hvccBN; }
    (*out)[k++] = 0; (*out)[k++] = 0; (*out)[k++] = 0; (*out)[k++] = 1;
    memcpy(*out + k, d + i, l); k += (int)l;
    i += (int)l;
  }
  memset(*out + k, 0, AV_INPUT_BUFFER_PADDING_SIZE);
  return k;
}
/* hvcC -> its NAL arrays in Annex B (what hevc_mp4toannexb prepends).
 * 1 done, 0 not an hvcC, -1 malformed. */
static int hvccAnnexB(const uint8_t *x, int xn, uint8_t **out, int *outN, int *lenSize) {
  int arrays, cap = 0, k = 0;
  *out = NULL; *outN = 0;
  if (!x || xn < 23 || x[0] != 1) return 0;
  *lenSize = (x[21] & 3) + 1;
  arrays = x[22];
  for (int pass = 0; pass < 2; pass++) {
    int i = 23;
    k = 0;
    for (int a = 0; a < arrays; a++) {
      int cnt;
      if (xn - i < 3) return -1;
      cnt = (x[i + 1] << 8) | x[i + 2]; i += 3;
      for (int c = 0; c < cnt; c++) {
        int l;
        if (xn - i < 2) return -1;
        l = (x[i] << 8) | x[i + 1]; i += 2;
        if (l > xn - i) return -1;
        if (pass) { (*out)[k] = 0; (*out)[k + 1] = 0; (*out)[k + 2] = 0; (*out)[k + 3] = 1; memcpy(*out + k + 4, x + i, (size_t)l); }
        k += 4 + l; i += l;
      }
    }
    if (!pass) {
      cap = k;
      if (!cap) return 0;
      if (!(*out = malloc((size_t)cap))) return -1;
    }
  }
  *outN = k;
  return 1;
}

/* RFC 6381 HEVC name from the base layer's hvcC. The compatibility flags
 * are written as a hex value with the first profile flag in the low bit. */
static void hlsHevcCodec(char *out, size_t n, const uint8_t *hvcc) {
  unsigned space = hvcc[1] >> 6;
  const char *const prefixes[] = { "", "A", "B", "C" };
  uint32_t flags = AV_RB32(hvcc + 2), compat = 0;
  for (int i = 0; i < 32; i++, flags >>= 1) compat = (compat << 1) | (flags & 1);
  size_t used = (size_t)snprintf(out, n, "hvc1.%s%u.%X.%c%u", prefixes[space], hvcc[1] & 31u,
                                 (unsigned)compat, hvcc[1] & 32 ? 'H' : 'L', (unsigned)hvcc[12]);
  int last = 11;
  while (last >= 6 && !hvcc[last]) last--;
  for (int i = 6; i <= last && used < n; i++)
    used += (size_t)snprintf(out + used, n - used, ".%02X", (unsigned)hvcc[i]);
}

static int isConvertible(enum AVCodecID id) {
  return id == AV_CODEC_ID_DTS || id == AV_CODEC_ID_TRUEHD || id == AV_CODEC_ID_MLP;
}

int dts_remux_available(void) {
#ifdef NV_WEBOS_HLS_TEST
  return avcodec_find_decoder(AV_CODEC_ID_DTS) && avcodec_find_encoder(AV_CODEC_ID_AC3) &&
         av_guess_format("mpegts", NULL, NULL) && av_guess_format("mp4", NULL, NULL);
#else
  return avcodec_find_decoder(AV_CODEC_ID_DTS) && avcodec_find_decoder(AV_CODEC_ID_TRUEHD) &&
         avcodec_find_encoder(AV_CODEC_ID_AC3) && av_guess_format("mpegts", NULL, NULL);
#endif
}

static void registerEngine(DtsRemux *r, DtsEngine *e) {
  pthread_mutex_lock(&r->lock);
  if (r->nEngines < ENGINES_MAX) r->engines[r->nEngines++] = e;
  if (r->cancelled) dts_engine_cancel(e);
  pthread_mutex_unlock(&r->lock);
}
static void unregisterEngine(DtsRemux *r, DtsEngine *e) {
  pthread_mutex_lock(&r->lock);
  for (int i = 0; i < r->nEngines; i++)
    if (r->engines[i] == e) { r->engines[i] = r->engines[--r->nEngines]; break; }
  pthread_mutex_unlock(&r->lock);
}

static int cmpI64(const void *a, const void *b) {
  int64_t x = *(const int64_t *)a, y = *(const int64_t *)b;
  return x < y ? -1 : x > y;
}

/* Largest k with t[k] <= v (t sorted), -1 when v < t[0]. */
static int floorIdx(const int64_t *t, int n, int64_t v) {
  int lo = 0, hi = n - 1, r = -1;
  while (lo <= hi) {
    int m = lo + (hi - lo) / 2;
    if (t[m] <= v) { r = m; lo = m + 1; } else hi = m - 1;
  }
  return r;
}

/* Thumbnail keyframes start a segment (dts_grade.h, owner 28/11/2026). */
static unsigned char *gradeCortes(const DtsRemux *r, double tb) {
  unsigned char *c = r->nkf > 0 ? calloc((size_t)r->nkf, 1) : NULL;
  if (c) dts_grade_cortes(r->kf, r->nkf, tb, c);
  return c;
}


static void buildSegments(DtsRemux *r, double target) {
  double tb = av_q2d(r->vtb);
  r->nseg = 0;
  if (r->nkf < 1) return;
  r->segTs = malloc((size_t)r->nkf * sizeof *r->segTs);
  r->segB48 = malloc((size_t)r->nkf * sizeof *r->segB48);
  r->segS = malloc((size_t)r->nkf * sizeof *r->segS);
  if (!r->segTs || !r->segB48 || !r->segS) return;
  int64_t cur = r->kf[0];
  unsigned char *corte = gradeCortes(r, tb);
  r->segTs[r->nseg++] = cur;
  for (int i = 1; i < r->nkf; i++) {
    double t = r->kf[i] * tb;
    if ((corte && corte[i] && r->endS - t >= 0.5) ||
        ((r->kf[i] - cur) * tb >= target && r->endS - t >= (target < 2.0 ? target : 2.0))) {
      cur = r->kf[i];
      r->segTs[r->nseg++] = cur;
    }
  }
  free(corte);
  r->info.max_segment_s = 0;
  for (int k = 0; k < r->nseg; k++) {
    r->segS[k] = k ? r->segTs[k] * tb : 0.0;
    /* Segment 0 takes every audio frame before the second boundary. */
    r->segB48[k] = k ? llround(r->segTs[k] * tb * 48000.0) : UNSET;
  }
  for (int k = 0; k < r->nseg; k++) {
    double d = dts_remux_segment_duration(r, k);
    if (d > r->info.max_segment_s) r->info.max_segment_s = d;
  }
}

DtsRemux *dts_remux_new(volatile int *cancel) {
  DtsRemux *r = calloc(1, sizeof *r);
  if (!r) return NULL;
  pthread_mutex_init(&r->lock, NULL);
  r->vs = r->as = r->pendingAs = -1;
  r->donorRatio = 1;
  r->extCancel = cancel;
  r->audio_offset_ms = atomic_load(&audioOffsetMs);
  return r;
}

#ifdef NV_WEBOS_HLS_TEST
void dts_remux_set_webos(DtsRemux *r, const DtsWebosHls *o) {
  r->webos = 1;
  r->ts = o->ts;
  r->hls = *o;
  r->preserveMapping = o->preserve_mapping;
  r->dv7 = o->dv7;
  r->allowDts = o->allow_dts;
  int total = o->buffer_mib >= 16 && o->buffer_mib <= 256 ? o->buffer_mib : 16;
  if (o->external_url) {
    int requested = o->external_buffer_mib == 16 || o->external_buffer_mib == 32 ? o->external_buffer_mib : 8;
    r->audioMib = requested < total / 2 ? requested : total / 2;
    if (o->external_speed_ppm >= -200000 && o->external_speed_ppm <= 200000)
      r->donorRatio = 1.0 + o->external_speed_ppm / 1e6;
  }
  r->videoMib = total - r->audioMib;
}
#endif

static int audioSupported(const DtsRemux *r, enum AVCodecID codec) {
#ifdef NV_WEBOS_HLS_TEST
  if (r->webos)
    return (codec != AV_CODEC_ID_DTS || r->allowDts) && avcodec_find_decoder(codec);
#endif
  (void)r;
  return isConvertible(codec);
}

static int audioRank(const DtsRemux *r, enum AVCodecID codec) {
  if (!audioSupported(r, codec)) return 0;
  if (r->dv7 && codec == AV_CODEC_ID_AC3) return 2;
  if (r->webos && !r->dv7 && codec == AV_CODEC_ID_DTS) return 2;
  return 1;
}

static int isCancelled(DtsRemux *r) {
  int c;
  pthread_mutex_lock(&r->lock);
  c = r->cancelled || (r->extCancel && *r->extCancel);
  pthread_mutex_unlock(&r->lock);
  return c;
}

DtsRemux *dts_remux_open(const char *url, const char *headers, int ordinal, int stereoAac,
                         double segTarget, volatile int *cancel, char *err, size_t errn) {
  DtsRemux *r = dts_remux_new(cancel);
  if (!r) { fail(err, errn, "Out of memory", 0); return NULL; }
  if (dts_remux_probe(r, url, headers, ordinal, stereoAac, segTarget, err, errn) < 0) { dts_remux_close(r); return NULL; }
  return r;
}

#ifdef NV_WEBOS_HLS_TEST
static void webosAudioTracks(DtsRemux *r, const AVFormatContext *fmt) {
  int ordinal = 0;
  for (unsigned i = 0; i < fmt->nb_streams; i++) {
    const AVStream *stream = fmt->streams[i];
    const AVCodecParameters *p = stream->codecpar;
    if (p->codec_type != AVMEDIA_TYPE_AUDIO) continue;
    int n = ordinal++;
    if (!audioSupported(r, p->codec_id) || p->codec_tag == MKTAG('e','n','c','a') ||
        av_packet_side_data_get(p->coded_side_data, p->nb_coded_side_data,
                                AV_PKT_DATA_ENCRYPTION_INIT_INFO)) continue;
    int row = r->audioTrackCount;
    if (row == DTS_TRACK_MAX) {
      if ((int)i != r->as) continue;
      row--;
    } else r->audioTrackCount++;
    DtsHlsAudioTrack *audio = &r->audioTracks[row];
    *audio = (DtsHlsAudioTrack){.ordinal = n,
      .track = {.stream_index = (int)i, .stream_id = stream->id,
                .kind = DTS_AUDIO, .channels = p->ch_layout.nb_channels}};
    snprintf(audio->track.codec, sizeof audio->track.codec, "%s", avcodec_get_name(p->codec_id));
    const AVDictionaryEntry *lang = av_dict_get(stream->metadata, "language", NULL, 0);
    const AVDictionaryEntry *title = av_dict_get(stream->metadata, "title", NULL, 0);
    if (lang) snprintf(audio->track.language, sizeof audio->track.language, "%s", lang->value);
    if (title) snprintf(audio->track.title, sizeof audio->track.title, "%s", title->value);
  }
}

int dts_remux_webos_audio_tracks(const DtsRemux *r, DtsHlsAudioTrack *out, int max, int *selected) {
  int count = r->audioTrackCount < max ? r->audioTrackCount : max;
  pthread_mutex_t *lock = (pthread_mutex_t *)&r->lock;
  pthread_mutex_lock(lock);
  int current = r->pendingAs >= 0 ? r->pendingAs : r->as;   /* a chosen track shows at once */
  pthread_mutex_unlock(lock);
  *selected = -1;
  for (int i = 0; i < count; i++) {
    out[i] = r->audioTracks[i];
    if (out[i].track.stream_index == current) *selected = i;
  }
  return count;
}

int dts_remux_webos_select_audio(DtsRemux *r, int ordinal) {
  int stream = -1;
  if (!r || !r->webos || r->audioMib) return 0;   /* audio from another source reopens */
  for (int i = 0; i < r->audioTrackCount; i++)
    if (r->audioTracks[i].ordinal == ordinal) stream = r->audioTracks[i].track.stream_index;
  if (stream < 0) return 0;
  pthread_mutex_lock(&r->lock);
  r->pendingAs = stream == r->as ? -1 : stream;
  pthread_mutex_unlock(&r->lock);
  return 1;
}

static double mkvTrackEnd(const AVStream *stream) {
  if (!stream) return -1.0;
  if (stream->duration != AV_NOPTS_VALUE) {
    int64_t start = stream->start_time == AV_NOPTS_VALUE ? 0 : stream->start_time;
    return ((double)start + (double)stream->duration) * av_q2d(stream->time_base);
  }
  /* Matroska muxers can store the track's final timestamp in this tag. */
  const AVDictionaryEntry *tag = av_dict_get(stream->metadata, "DURATION", NULL, 0);
  int64_t duration;
  if (tag && av_parse_time(&duration, tag->value, 1) == 0) return duration / (double)AV_TIME_BASE;
  return -1.0;
}

void dts_remux_webos_video_end(const DtsRemux *r, DtsHlsVideoEnd *out) {
  *out = r->hls.video_end;
}

static void useVerifiedVideoEnd(DtsRemux *r, double end) {
  r->info.duration_s += end - r->endS;
  r->endS = end;
  r->clipAudioAtVideoEnd = 1;
}

static int reuseMkvTail(DtsRemux *r, AVFormatContext *ic) {
  const DtsHlsVideoEnd *end = &r->hls.video_end;
  return end->verified_end > 0 && end->size_bytes == dts_engine_size(r->probe) &&
         end->keyframes == r->nkf && end->last_keyframe == r->kf[r->nkf - 1] &&
         end->time_base_num == r->vtb.num && end->time_base_den == r->vtb.den &&
         fabs(end->declared_end - r->endS) < 0.001 &&
         fabs(end->track_end - mkvTrackEnd(ic->streams[r->vs])) < 0.001;
}

/* Check a suspect Matroska tail by reading from its last indexed keyframe.
 * The credits can have a long GOP. A partial index can also omit later
 * keyframes, which this read adds. Keep probing bounded for remote sources. */
static int verifyMkvTail(DtsRemux *r, AVFormatContext *ic) {
  const int64_t scanLimit = INT64_C(256) << 20;
  DtsEngineMetrics before, after;
  dts_engine_metrics(r->probe, &before);
  const double started = now_s(CLOCK_MONOTONIC), deadline = started + 12.0;
  const double tb = av_q2d(r->vtb);
  const double expectedEnd = r->endS, tolerance = 2.0;
  const double videoTrackEnd = mkvTrackEnd(ic->streams[r->vs]);
  const int64_t size = dts_engine_size(r->probe);
  AVPacket *packet = NULL;
  const char *stop = "seek-error";
  int64_t lastKey = r->kf[r->nkf - 1];
  int64_t start = -1;
  double videoEnd = -1.0;
  int capacity = r->nkf, result = 0;
  int readRc = 0;
  int seekRc = avformat_seek_file(ic, r->vs, INT64_MIN, lastKey, lastKey, AVSEEK_FLAG_BACKWARD);
  if (seekRc < 0) goto done;
  start = avio_tell(ic->pb);
  packet = av_packet_alloc();
  if (!packet) {
    stop = "packet-allocation";
    goto done;
  }
  for (;;) {
    if (isCancelled(r)) { stop = "cancelled"; break; }
    if (now_s(CLOCK_MONOTONIC) >= deadline) { stop = "time-limit"; break; }
    if (avio_tell(ic->pb) - start >= scanLimit) { stop = "byte-limit"; break; }
    readRc = av_read_frame(ic, packet);
    if (readRc < 0) {
      if (readRc == AVERROR_EOF && !ic->pb->error) {
        stop = "demux-eof";
        result = videoEnd >= expectedEnd - tolerance;
        /* At the physical EOF, require the last video packet and the
         * video track's declared end to agree. Audio can end on either
         * side of the picture, or be absent from this part of the file. */
        double mediaStart = expectedEnd - r->info.duration_s;
        if (!result && size > 0 && ic->pb->eof_reached && avio_tell(ic->pb) == size &&
            videoEnd > mediaStart && videoTrackEnd > mediaStart &&
            fabs(videoEnd - videoTrackEnd) <= tolerance) {
          r->hls.video_end = (DtsHlsVideoEnd){
            .size_bytes = size, .last_keyframe = lastKey, .keyframes = r->nkf,
            .time_base_num = r->vtb.num, .time_base_den = r->vtb.den,
            .declared_end = expectedEnd, .track_end = videoTrackEnd, .verified_end = videoEnd,
          };
          useVerifiedVideoEnd(r, videoEnd);
          result = 1;
        }
      } else {
        stop = isCancelled(r) ? "cancelled" : "read-error";
      }
      break;
    }
    if (packet->stream_index == r->vs) {
      int64_t pts = packet->pts != AV_NOPTS_VALUE ? packet->pts : packet->dts;
      if (pts != AV_NOPTS_VALUE) {
        double end = (double)pts * tb + (double)packet->duration * tb;
        if (end > videoEnd) videoEnd = end;
        if ((packet->flags & AV_PKT_FLAG_KEY) && pts > lastKey) {
          if (r->nkf == capacity) {
            if (capacity > INT_MAX / 2) { stop = "index-overflow"; break; }
            capacity *= 2;
            int64_t *keys = realloc(r->kf, (size_t)capacity * sizeof *keys);
            if (!keys) { stop = "index-allocation"; break; }
            r->kf = keys;
          }
          r->kf[r->nkf++] = lastKey = pts;
          if ((double)lastKey * tb >= r->endS - 60.0) {
            stop = "keyframe-near-end";
            result = 1;
            break;
          }
        }
      }
    }
    av_packet_unref(packet);
  }
done:
  av_packet_free(&packet);
  dts_engine_metrics(r->probe, &after);
  printf("[webos-hls] MKV tail: %s, stop=%s, elapsed_ms=%.0f, "
         "seek_rc=%d, read_rc=%d, io_error=%d, io_eof=%d, "
         "scan_start=%lld, scan_end=%lld, file_bytes=%lld, fetched_bytes=%llu, "
         "last keyframe %.3f s, video reached %.3f s, expected end %.3f s, "
         "video_track_end=%.3f s, hls_end=%.3f s\n",
         result ? "verified" : "unverified", stop, (now_s(CLOCK_MONOTONIC) - started) * 1000.0,
         seekRc, readRc, ic->pb->error, ic->pb->eof_reached,
         (long long)start, (long long)avio_tell(ic->pb), (long long)size,
         (unsigned long long)(after.range_bytes - before.range_bytes),
         (double)lastKey * tb, videoEnd, expectedEnd, videoTrackEnd, r->endS);
  fflush(stdout);
  return result;
}
#endif

int dts_remux_probe(DtsRemux *r, const char *url, const char *headers, int ordinal, int stereoAac,
                    double segTarget, char *err, size_t errn) {
  AVFormatContext *ic, *audioFmt;
  int nAudio = 0, ordAs = -1, ordPedido = -1, primeiro = -1, primeiroOrd = -1, bestAudio = 0;
  pthread_once(&logOnce, logInit);
  atomic_store(&logBudget, 40);
  if (err && errn) err[0] = 0;
  if (!r) { fail(err, errn, "No converter", 0); return -1; }
  if (!url || !*url) { fail(err, errn, "No source", 0); return -1; }
  r->stereo_aac = stereoAac;
  r->url = strdup(url); r->headers = strdup(headers ? headers : "");
  r->probe = dts_engine_create();
  if (!r->url || !r->headers || !r->probe) { fail(err, errn, "Out of memory", 0); goto bad; }
  registerEngine(r, r->probe);   /* cancelled already: cancels it at once */
#ifdef NV_WEBOS_HLS_TEST
  if (r->webos) dts_engine_hls_read_ahead(r->probe, r->videoMib);
#endif
  if (isCancelled(r)) { fail(err, errn, "Cancelled", 0); goto bad; }
  if (dts_engine_open_demux(r->probe, r->url, r->headers) < 0) {
    if (isCancelled(r)) fail(err, errn, "Cancelled", 0);
    else fail(err, errn, dts_engine_error(r->probe), 0);
    goto bad;
  }
  ic = dts_engine_avformat(r->probe);
  audioFmt = ic;
#ifdef NV_WEBOS_HLS_TEST
  if (r->hls.external_url) {
    r->audioProbe = dts_engine_create();
    if (!r->audioProbe) { fail(err, errn, "External audio reader allocation", 0); goto bad; }
    registerEngine(r, r->audioProbe);
    dts_engine_hls_read_ahead(r->audioProbe, r->audioMib);
    if (dts_engine_open_demux(r->audioProbe, r->hls.external_url, r->hls.external_headers) < 0) {
      fail(err, errn, "Cannot open the external audio source", 0); goto bad;
    }
    audioFmt = dts_engine_avformat(r->audioProbe);
    if (audioFmt->duration < ic->duration / 2) {
      fail(err, errn, "External audio source is shorter than half the video", 0); goto bad;
    }
    r->as = dts_engine_hls_audio(r->audioProbe, r->hls.external_stream, r->hls.external_langs,
                                 r->hls.external_hint, r->hls.external_only, r->allowDts);
    if (r->as < 0) { fail(err, errn, "No usable external audio track", 0); goto bad; }
    AVStream *donor = audioFmt->streams[r->as];
    if (av_packet_side_data_get(donor->codecpar->coded_side_data, donor->codecpar->nb_coded_side_data,
                                AV_PKT_DATA_ENCRYPTION_INIT_INFO) ||
        donor->codecpar->codec_tag == MKTAG('e','n','c','a')) {
      fail(err, errn, "Encrypted external audio", 0); goto bad;
    }
    double mainStart = ic->start_time == AV_NOPTS_VALUE ? 0 : ic->start_time / (double)AV_TIME_BASE;
    double donorStart = audioFmt->start_time == AV_NOPTS_VALUE ? 0 : audioFmt->start_time / (double)AV_TIME_BASE;
    int offset = r->hls.external_offset_ms;
    if (offset < -DTS_ENGINE_EXTERNAL_OFFSET_MAX_MS) offset = -DTS_ENGINE_EXTERNAL_OFFSET_MAX_MS;
    if (offset > DTS_ENGINE_EXTERNAL_OFFSET_MAX_MS) offset = DTS_ENGINE_EXTERNAL_OFFSET_MAX_MS;
    r->donorStart48 = llround(mainStart * 48000) + (int64_t)offset * 48;
    r->donorBase48 = r->donorStart48 - llround(donorStart * r->donorRatio * 48000);
    printf("[webos-hls] input rings: video=%d MiB external=%d MiB, external track=%d offset=%d ms speed=%.6f\n",
           r->videoMib, r->audioMib, r->as, offset, r->donorRatio);
    fflush(stdout);
    // The subtitle match reads both indexes (doador_webos.c, owner 26/11).
    dts_engine_external_open_notify(ic, audioFmt, 1);
  } else if (r->webos) {
    printf("[webos-hls] input ring: video=%d MiB\n", r->videoMib);
    fflush(stdout);
  }
#endif
  r->mov = ic->iformat && strstr(ic->iformat->name, "mov") != NULL;
  for (unsigned i = 0; i < ic->nb_streams; i++) {
    AVStream *s = ic->streams[i];
    AVCodecParameters *p = s->codecpar;
    if (av_packet_side_data_get(p->coded_side_data, p->nb_coded_side_data, AV_PKT_DATA_ENCRYPTION_INIT_INFO) ||
        p->codec_tag == MKTAG('e','n','c','a') || p->codec_tag == MKTAG('e','n','c','v')) {
      fail(err, errn, "Encrypted media", 0); goto bad;
    }
    if (p->codec_type == AVMEDIA_TYPE_VIDEO && r->vs < 0 && !(s->disposition & AV_DISPOSITION_ATTACHED_PIC)) r->vs = (int)i;
    if (audioFmt == ic && p->codec_type == AVMEDIA_TYPE_AUDIO) {
      int rank = audioRank(r, p->codec_id);
      if (rank > bestAudio) { primeiro = (int)i; primeiroOrd = nAudio; bestAudio = rank; }
      if (nAudio == ordinal) { ordPedido = (int)i; if (rank) ordAs = (int)i; }
      nAudio++;
    }
  }
  if (r->vs < 0) { fail(err, errn, "No video stream", 0); goto bad; }
  if (audioFmt == ic && ordinal >= 0 && ordAs < 0) {
    if (r->webos) { fail(err, errn, "Selected audio cannot use this HLS mode", 0); goto bad; }
    /* The k-th audio of the app's MKV reader is not DTS/TrueHD here (FFmpeg
     * skipped a track it could not parse?): the first convertible one. */
    printf("[dts-tpk] audio %d pedido nao e DTS/TrueHD no FFmpeg (%s, %d faixas de audio); usando a %d\n", ordinal,
           ordPedido >= 0 ? avcodec_get_name(ic->streams[ordPedido]->codecpar->codec_id) : "ausente", nAudio, primeiroOrd);
    fflush(stdout);
  }
  if (audioFmt == ic) r->as = ordAs >= 0 ? ordAs : primeiro;
  if (r->as < 0) { fail(err, errn, r->webos ? "No supported audio track" : "No DTS/TrueHD track", 0); goto bad; }
  { int k = 0;
    for (unsigned i = 0; i < audioFmt->nb_streams && (int)i < r->as; i++)
      if (audioFmt->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) k++;
    r->info.audio_ordinal = k; }
  {
    AVStream *V = ic->streams[r->vs], *A = audioFmt->streams[r->as];
    if (!videoOk(V->codecpar->codec_id)) {
      fail(err, errn, "Video codec not HEVC/H.264", 0); goto bad;
    }
    if (V->codecpar->codec_id == AV_CODEC_ID_HEVC &&
        hvccAnnexB(V->codecpar->extradata, V->codecpar->extradata_size, &r->hvccB, &r->hvccBN, &r->hvccLen) < 0) {
      free(r->hvccB); r->hvccB = NULL; r->hvccBN = 0;   /* unreadable hvcC: FFmpeg's filter does it, as before */
    }
    for (unsigned i = 0; i < ic->nb_streams; i++)
      if ((int)i != r->vs && (audioFmt != ic || (int)i != r->as)) ic->streams[i]->discard = AVDISCARD_ALL;
    r->vpar = avcodec_parameters_alloc(); r->apar = avcodec_parameters_alloc();
    if (!r->vpar || !r->apar || avcodec_parameters_copy(r->vpar, V->codecpar) < 0 ||
        avcodec_parameters_copy(r->apar, A->codecpar) < 0) { fail(err, errn, "Out of memory", 0); goto bad; }
    r->vtb = V->time_base; r->atb = A->time_base;
    r->vfps = V->avg_frame_rate.num > 0 ? V->avg_frame_rate : V->r_frame_rate;
    DtsRemuxInfo *in = &r->info;
    const AVDictionaryEntry *lang = av_dict_get(A->metadata, "language", NULL, 0);
    const AVDictionaryEntry *title = av_dict_get(A->metadata, "title", NULL, 0);
    if (lang) snprintf(in->audio_language, sizeof in->audio_language, "%s", lang->value);
    if (title) snprintf(in->audio_title, sizeof in->audio_title, "%s", title->value);
    in->duration_s = ic->duration / (double)AV_TIME_BASE;
    r->endS = (ic->start_time == AV_NOPTS_VALUE ? 0 : ic->start_time / (double)AV_TIME_BASE) + in->duration_s;
    in->width = V->codecpar->width; in->height = V->codecpar->height;
    in->fps = r->vfps.num > 0 && r->vfps.den > 0 ? av_q2d(r->vfps) : 0;
    { const AVPacketSideData *dv = av_packet_side_data_get(V->codecpar->coded_side_data, V->codecpar->nb_coded_side_data,
                                                           AV_PKT_DATA_DOVI_CONF);
      const AVDOVIDecoderConfigurationRecord *c = dv && dv->size >= (int)sizeof *c ? (const void *)dv->data : NULL;
      in->dv_profile = c ? c->dv_profile : -1;
      in->dv_level = c ? c->dv_level : 0;
      in->dv_el = c ? c->el_present_flag : 0; in->dv_compat = c ? c->dv_bl_signal_compatibility_id : 0;
      if (r->dv7 && (!nv_dv7_available() || r->mov || V->codecpar->codec_id != AV_CODEC_ID_HEVC ||
                     !c || c->dv_profile != 7 || !c->bl_present_flag || !c->rpu_present_flag ||
                     !r->hvccLen || !r->hvccBN)) {
        fail(err, errn, "DV7 HLS requires interleaved profile 7 in Matroska", 0); goto bad;
      }
      if (r->webos && !r->dv7 && c) {
        fail(err, errn, "This Dolby Vision source cannot use HLS without P7 conversion", 0);
        goto bad;
      }
    }
    snprintf(in->video_codec, sizeof in->video_codec, "%s", avcodec_get_name(V->codecpar->codec_id));
    if (r->dv7) {
      hlsHevcCodec(in->hls_codec, sizeof in->hls_codec, V->codecpar->extradata);
    } else if (r->webos && V->codecpar->codec_id == AV_CODEC_ID_H264 &&
               V->codecpar->extradata_size >= 4 && V->codecpar->extradata[0] == 1) {
      const uint8_t *avcc = V->codecpar->extradata;
      snprintf(in->hls_codec, sizeof in->hls_codec, "avc1.%02x%02x%02x", avcc[1], avcc[2], avcc[3]);
    }
    snprintf(in->audio_codec, sizeof in->audio_codec, "%s", avcodec_get_name(A->codecpar->codec_id));
    /* Container flag only (no probe): many MKVs leave it to the bitstream. */
    snprintf(in->hdr, sizeof in->hdr, "%s", V->codecpar->color_trc == AVCOL_TRC_SMPTE2084 ? "PQ" :
             V->codecpar->color_trc == AVCOL_TRC_ARIB_STD_B67 ? "HLG" :
             V->codecpar->color_trc != AVCOL_TRC_UNSPECIFIED ? "SDR" :
             av_packet_side_data_get(V->codecpar->coded_side_data, V->codecpar->nb_coded_side_data,
                                     AV_PKT_DATA_MASTERING_DISPLAY_METADATA) ? "PQ (HDR10 metadata)" :
             "not in the container (bitstream decides)");
    in->stream_index = r->as;
    in->in_channels = A->codecpar->ch_layout.nb_channels; in->in_rate = A->codecpar->sample_rate;
    int ic2 = in->in_channels;
    in->out_channels = stereoAac ? 2 : ic2 == 1 ? 1 : ic2 == 2 ? 2 : 6;
    /* webOS HLS: one AC-3 layout for every track, so a track change keeps
     * the init segment. Mono and stereo fill the front channels. */
    if (r->webos) in->out_channels = 6;
    snprintf(in->out_codec, sizeof in->out_codec, "%s", stereoAac ? "aac" : "ac3");
    in->out_bitrate = in->out_channels > 2 ? 640000 : in->out_channels == 2 ? 192000 : 96000;
    if (A->codecpar->codec_id == AV_CODEC_ID_DTS) snprintf(in->decoder_path, sizeof in->decoder_path, "DTS core only");
    else if (!isConvertible(A->codecpar->codec_id))
      snprintf(in->decoder_path, sizeof in->decoder_path, "%s decode", in->audio_codec);
    else if (ic2 > in->out_channels || ic2 == 0)
      snprintf(in->decoder_path, sizeof in->decoder_path, "TrueHD %s presentation", in->out_channels == 6 ? "5.1" : "2.0");
    else snprintf(in->decoder_path, sizeof in->decoder_path, "TrueHD full decode");
    in->mp4 = r->mov;
    /* Matroska parses Cues only on the first seek (design 2.2-6). */
    int64_t t0 = V->start_time != AV_NOPTS_VALUE ? V->start_time : 0;
    avformat_seek_file(ic, r->vs, INT64_MIN, t0, t0, AVSEEK_FLAG_BACKWARD);
    if (isCancelled(r)) { fail(err, errn, "Cancelled", 0); goto bad; }
    int n = avformat_index_get_entries_count(V);
    r->kf = n > 0 ? malloc((size_t)n * sizeof *r->kf) : NULL;
    for (int i = 0; i < n && r->kf; i++) {
      const AVIndexEntry *e = avformat_index_get_entry(V, i);
      if (e && (e->flags & AVINDEX_KEYFRAME)) r->kf[r->nkf++] = e->timestamp;
    }
    if (r->nkf > 1) {
      int u = 1;
      qsort(r->kf, (size_t)r->nkf, sizeof *r->kf, cmpI64);
      for (int i = 1; i < r->nkf; i++) if (r->kf[i] != r->kf[u - 1]) r->kf[u++] = r->kf[i];
      r->nkf = u;
    }
    /* A keyframe far from the reported end can mean a partial index. */
    in->index_complete = r->nkf > 0 && r->kf[r->nkf - 1] * av_q2d(r->vtb) >= r->endS - 60.0;
#ifdef NV_WEBOS_HLS_TEST
    if (r->webos) webosAudioTracks(r, audioFmt);
    if (!in->index_complete && r->webos && !r->mov && r->nkf > 1 &&
        ic->iformat && !strcmp(ic->iformat->name, "matroska,webm")) {
      if (reuseMkvTail(r, ic)) {
        useVerifiedVideoEnd(r, r->hls.video_end.verified_end);
        in->index_complete = 1;
        printf("[webos-hls] MKV tail: reused verified video end %.3f s\n", r->endS);
      } else {
        r->hls.video_end = (DtsHlsVideoEnd){0};
        in->index_complete = verifyMkvTail(r, ic);
      }
      if (isCancelled(r)) { fail(err, errn, "Cancelled", 0); goto bad; }
    } else r->hls.video_end = (DtsHlsVideoEnd){0};
#endif
    in->n_keyframes = r->nkf;
    buildSegments(r, segTarget > 0.5 ? segTarget : 6.0);
    in->n_segments = r->nseg;
    in->size_bytes = dts_engine_size(r->probe);
  }
  return 0;
bad:
  /* The reader goes now (its connection with it); the caller closes r. */
  if (r->probe) {
    DtsEngine *e = r->probe;
    r->probe = NULL;
    dts_engine_cancel(e); unregisterEngine(r, e); dts_engine_destroy(e);
  }
  return -1;
}

const DtsRemuxInfo *dts_remux_info(const DtsRemux *r) { return r ? &r->info : NULL; }
double dts_remux_segment_start(const DtsRemux *r, int k) {
  return r && k >= 0 && k < r->nseg ? r->segS[k] : 0.0;
}
double dts_remux_segment_duration(const DtsRemux *r, int k) {
  if (!r || k < 0 || k >= r->nseg) return 0.0;
  double end = k + 1 < r->nseg ? r->segS[k + 1] : r->endS;
  return end > r->segS[k] ? end - r->segS[k] : 0.001;
}
int dts_remux_segment_at(const DtsRemux *r, double t) {
  if (!r || r->nseg < 1) return -1;
  int k = 0;
  while (k + 1 < r->nseg && r->segS[k + 1] <= t) k++;
  return k;
}

double dts_remux_keyframe_before(const DtsRemux *r, double t) {
  if (!r || r->nkf < 1) return t;
  int64_t want = av_rescale_q((int64_t)llround(t * 1000.0), (AVRational){1, 1000}, r->vtb);
  if (!r->info.index_complete && want > r->kf[r->nkf - 1]) return t;   /* seek by time (gen_run) */
  int k = floorIdx(r->kf, r->nkf, want);
  double s = (k >= 0 ? r->kf[k] : r->kf[0]) * av_q2d(r->vtb);
  return s < 0 ? 0 : s;
}

void dts_remux_cancel(DtsRemux *r) {
  if (!r) return;
  pthread_mutex_lock(&r->lock);
  r->cancelled = 1;
  for (int i = 0; i < r->nEngines; i++) dts_engine_cancel(r->engines[i]);
  pthread_mutex_unlock(&r->lock);
}

void dts_remux_close(DtsRemux *r) {
  if (!r) return;
  if (r->probe) { dts_engine_cancel(r->probe); unregisterEngine(r, r->probe); dts_engine_destroy(r->probe); }
  avcodec_parameters_free(&r->vpar); avcodec_parameters_free(&r->apar);
  free(r->kf); free(r->hvccB); free(r->segTs); free(r->segB48); free(r->segS);
  if (r->audioProbe) {
    dts_engine_cancel(r->audioProbe);
    unregisterEngine(r, r->audioProbe);
    dts_engine_destroy(r->audioProbe);
  }
  free(r->url); free(r->headers);
  pthread_mutex_destroy(&r->lock);
  free(r);
}

/* ---------------------------------------------------------------- generator */

static int openAudio(DtsRemuxGen *g, char *err, size_t errn) {
  DtsRemux *r = g->src;
  const AVCodec *dc = avcodec_find_decoder(r->apar->codec_id);
  const AVCodec *ec = avcodec_find_encoder(r->stereo_aac ? AV_CODEC_ID_AAC : AV_CODEC_ID_AC3);
  int rr;
  avcodec_free_context(&g->dec); avcodec_free_context(&g->enc);
  if (!dc || !ec) { fail(err, errn, "Decoder or encoder not in this build", 0); return -1; }
  g->dec = avcodec_alloc_context3(dc);
  if (!g->dec) { fail(err, errn, "Out of memory", 0); return -1; }
  avcodec_parameters_to_context(g->dec, r->apar);
  g->dec->pkt_timebase = r->atb;
  av_channel_layout_uninit(&g->target);
  av_channel_layout_default(&g->target, r->info.out_channels);
  /* DTS: the core is the backward-compatible 5.1/2.0 mix and already holds more
   * than AC3 640k carries; XLL would cost CPU for nothing (design 2.3).
   * TrueHD/MLP: ask for the presentation the studio authored at that width. */
  if (r->apar->codec_id == AV_CODEC_ID_DTS) av_opt_set_int(g->dec->priv_data, "core_only", 1, 0);
  else if (isConvertible(r->apar->codec_id) &&
           (r->info.in_channels == 0 || r->info.in_channels > r->info.out_channels))
    av_opt_set_chlayout(g->dec->priv_data, "downmix", &g->target, 0);
  if ((rr = avcodec_open2(g->dec, dc, NULL)) < 0) { fail(err, errn, "Audio decoder open", rr); return -1; }
  g->enc = avcodec_alloc_context3(ec);
  if (!g->enc) { fail(err, errn, "Out of memory", 0); return -1; }
  av_channel_layout_copy(&g->enc->ch_layout, &g->target);
  g->enc->sample_rate = 48000; g->enc->time_base = (AVRational){1, 48000};
  g->enc->sample_fmt = AV_SAMPLE_FMT_FLTP;
  g->enc->bit_rate = r->info.out_bitrate;
  if (r->stereo_aac) { g->enc->profile = AV_PROFILE_AAC_LOW; g->enc->flags |= AV_CODEC_FLAG_GLOBAL_HEADER; }
  if ((rr = avcodec_open2(g->enc, ec, NULL)) < 0) { fail(err, errn, "Audio encoder open", rr); return -1; }
  g->frame = g->enc->frame_size > 0 ? g->enc->frame_size : 1536;
  av_audio_fifo_free(g->fifo);
  g->fifo = av_audio_fifo_alloc(AV_SAMPLE_FMT_FLTP, r->info.out_channels, 8192);
  if (!g->fifo) { fail(err, errn, "Out of memory", 0); return -1; }
  swr_free(&g->swr); av_channel_layout_uninit(&g->swrIn);
  return 0;
}

DtsRemuxGen *dts_remux_gen_new(DtsRemux *r, char *err, size_t errn) {
  DtsRemuxGen *g;
  if (!r) return NULL;
  g = calloc(1, sizeof *g);
  if (!g) { fail(err, errn, "Out of memory", 0); return NULL; }
  g->src = r; g->nextSeg = -1;
  pthread_mutex_lock(&r->lock);
  g->eng = r->probe; r->probe = NULL;
  g->audioEng = r->audioProbe; r->audioProbe = NULL;
  pthread_mutex_unlock(&r->lock);
  if (!g->eng) {
    double t0 = now_s(CLOCK_MONOTONIC);
    g->eng = dts_engine_create();
    if (!g->eng) { fail(err, errn, "Out of memory", 0); free(g); return NULL; }
    registerEngine(r, g->eng);
#ifdef NV_WEBOS_HLS_TEST
    if (r->webos) dts_engine_hls_read_ahead(g->eng, r->videoMib);
#endif
    if (dts_engine_open_demux(g->eng, r->url, r->headers) < 0) {
      fail(err, errn, dts_engine_error(g->eng), 0); dts_remux_gen_free(g); return NULL;
    }
    AVFormatContext *ic = dts_engine_avformat(g->eng);
    if ((unsigned)r->vs >= ic->nb_streams || (!r->audioMib && (unsigned)r->as >= ic->nb_streams)) {
      fail(err, errn, "Source changed between opens", 0); dts_remux_gen_free(g); return NULL;
    }
    for (unsigned i = 0; i < ic->nb_streams; i++)
      if ((int)i != r->vs && (r->audioMib || (int)i != r->as)) ic->streams[i]->discard = AVDISCARD_ALL;
    printf("[dts-tpk] generator: own reader opened in %.0f ms (the first one reuses the probe's)\n",
           (now_s(CLOCK_MONOTONIC) - t0) * 1000.0);
    fflush(stdout);
  }
  g->ic = dts_engine_avformat(g->eng);
#ifdef NV_WEBOS_HLS_TEST
  if (r->audioMib && !g->audioEng) {
    g->audioEng = dts_engine_create();
    if (!g->audioEng) { fail(err, errn, "External audio reader allocation", 0); dts_remux_gen_free(g); return NULL; }
    registerEngine(r, g->audioEng);
    dts_engine_hls_read_ahead(g->audioEng, r->audioMib);
    if (dts_engine_open_demux(g->audioEng, r->hls.external_url, r->hls.external_headers) < 0 ||
        dts_engine_hls_audio(g->audioEng, r->as, NULL, NULL, r->hls.external_only, r->allowDts) != r->as) {
      fail(err, errn, "External audio source changed between opens", 0); dts_remux_gen_free(g); return NULL;
    }
  }
#endif
  g->audioFmt = g->audioEng ? dts_engine_avformat(g->audioEng) : g->ic;
  g->V = g->ic->streams[r->vs]; g->A = g->audioFmt->streams[r->as];
  g->pk = av_packet_alloc(); g->op = av_packet_alloc(); g->fr = av_frame_alloc(); g->ef = av_frame_alloc();
  if (!g->pk || !g->op || !g->fr || !g->ef) { fail(err, errn, "Out of memory", 0); dts_remux_gen_free(g); return NULL; }
  if (openAudio(g, err, errn) < 0) { dts_remux_gen_free(g); return NULL; }
  g->vdur = r->vfps.num > 0 ? av_rescale_q(1, av_inv_q(r->vfps), r->vtb) : 0;
  if (g->vdur <= 0) g->vdur = av_rescale_q(40, (AVRational){1, 1000}, r->vtb);
  if (g->vdur <= 0) g->vdur = 1;
  return g;
}

static void closeMux(DtsRemuxGen *g, int trailer) {
  if (!g->oc) return;
  if (trailer && !g->wfail) av_write_trailer(g->oc);
  if (g->oc->pb) { avio_flush(g->oc->pb); av_freep(&g->oc->pb->buffer); avio_context_free(&g->oc->pb); }
  avformat_free_context(g->oc);
  g->oc = NULL; g->ov = g->oa = NULL;
}

void dts_remux_gen_free(DtsRemuxGen *g) {
  if (!g) return;
  closeMux(g, 0);
  qClear(&g->vq); qClear(&g->aq); free(g->vq.v); free(g->aq.v);
  av_packet_free(&g->pk); av_packet_free(&g->op); av_frame_free(&g->fr); av_frame_free(&g->ef);
  avcodec_free_context(&g->dec); avcodec_free_context(&g->enc);
  swr_free(&g->swr); av_audio_fifo_free(g->fifo);
  av_channel_layout_uninit(&g->swrIn); av_channel_layout_uninit(&g->target);
  if (g->eng) {
    dts_engine_cancel(g->eng);
    unregisterEngine(g->src, g->eng);
    dts_engine_destroy(g->eng);
  }
  if (g->audioEng) {
    dts_engine_cancel(g->audioEng);
    unregisterEngine(g->src, g->audioEng);
    dts_engine_destroy(g->audioEng);
  }
  free(g);
}

int dts_remux_gen_next(const DtsRemuxGen *g) { return g ? g->nextSeg : -1; }
void dts_remux_gen_interrupt(DtsRemuxGen *g) {
  if (!g) return;
  atomic_store(&g->interrupted, 1);
  dts_engine_interrupt(g->eng, 1);
  if (g->audioEng) dts_engine_interrupt(g->audioEng, 1);
}
double dts_remux_gen_start_s(const DtsRemuxGen *g) { return g ? g->progStartS : 0.0; }

#ifdef NV_WEBOS_HLS_TEST
void dts_remux_gen_buffer_info(const DtsRemuxGen *g, DtsBufferInfo *b) {
  DtsBufferInfo audio;
  dts_engine_buffer_info(g->eng, b);
  dts_engine_buffer_info(g->audioEng, &audio);
  // Each HLS ring uses one sequential HTTP reader.
  b->http_workers = (b->capacity_bytes > 0) + (audio.capacity_bytes > 0);
  b->capacity_bytes += audio.capacity_bytes;
  b->ready_bytes += audio.ready_bytes;
  b->contiguous_bytes += audio.contiguous_bytes;
  b->received_bytes += audio.received_bytes;
}
#endif

/* MPEG-TS for webOS: FFmpeg's TS writer has no Dolby Vision signalling, so
 * each PMT gets the DOVI registration and the Dolby Vision video stream
 * descriptor in its HEVC entry (section and CRC rewritten). */
#define TS_PACKET 188
#define TS_PMT_PID 0x1000              /* FFmpeg's first PMT */
static uint32_t crcMpeg(const uint8_t *p, int n) {
  uint32_t c = 0xFFFFFFFFu;
  while (n--) {
    c ^= (uint32_t)*p++ << 24;
    for (int i = 0; i < 8; i++) c = c & 0x80000000u ? c << 1 ^ 0x04C11DB7u : c << 1;
  }
  return c;
}
static int pmtAddDovi(uint8_t *t, const uint8_t *desc, int len) {
  if (t[0] != 0x47 || !(t[1] & 0x40) || (((t[1] & 0x1f) << 8) | t[2]) != TS_PMT_PID || (t[3] & 0x30) != 0x10) return 0;
  uint8_t *sec = t + 5 + t[4];
  if (sec + 12 > t + TS_PACKET || sec[0] != 0x02) return 0;
  int sl = ((sec[1] & 0x0f) << 8) | sec[2], end = 3 + sl;
  if (sl < 13 || sec + end + len > t + TS_PACKET) return 0;
  int at = 12 + (((sec[10] & 0x0f) << 8) | sec[11]);
  while (at + 5 <= end - 4) {
    int type = sec[at], info = ((sec[at + 3] & 0x0f) << 8) | sec[at + 4], next = at + 5 + info;
    if (next > end - 4) return 0;
    if (type == 0x24) {   /* HEVC */
      for (int i = at + 5; i + 1 < next; i += 2 + sec[i + 1]) if (sec[i] == 0xB0) return 0;
      memmove(sec + next + len, sec + next, (size_t)(end - next));
      memcpy(sec + next, desc, (size_t)len);
      info += len; sl += len; end += len;
      sec[at + 3] = (uint8_t)(0xf0 | info >> 8); sec[at + 4] = (uint8_t)info;
      sec[1] = (uint8_t)((sec[1] & 0xf0) | sl >> 8); sec[2] = (uint8_t)sl;
      AV_WB32(sec + end - 4, crcMpeg(sec, end - 4));
      return 1;
    }
    at = next;
  }
  return 0;
}
static int sinkWrite(void *o, const uint8_t *b, int n) {
  DtsRemuxGen *g = o;
  if (g->wfail) return AVERROR(EPIPE);
  if (!g->w || g->dropHeader) return n;
  int from = 0;
  if (g->tsDescLen && n % TS_PACKET == 0) {   /* whole packets: the AVIO buffer is a multiple of 188 */
    for (int at = 0; at < n; at += TS_PACKET) {
      uint8_t pk[TS_PACKET];
      if (b[at] != 0x47 || !(b[at + 1] & 0x40) || (((b[at + 1] & 0x1f) << 8) | b[at + 2]) != TS_PMT_PID) continue;
      memcpy(pk, b + at, TS_PACKET);
      if (!pmtAddDovi(pk, g->tsDesc, g->tsDescLen)) continue;
      if ((at > from && g->w(g->wop, b + from, at - from) < 0) || g->w(g->wop, pk, TS_PACKET) < 0) {
        g->wfail = 1; return AVERROR(EPIPE);
      }
      from = at + TS_PACKET;
    }
  }
  if (n > from && g->w(g->wop, b + from, n - from) < 0) { g->wfail = 1; return AVERROR(EPIPE); }
  g->bytes += n;
  return n;
}

static int openMux(DtsRemuxGen *g, const char *fmt, int seg, char *err, size_t errn) {
  DtsRemux *r = g->src;
  AVDictionary *o = NULL;
  unsigned char *buf;
  int rr;
  closeMux(g, 0);
  if ((rr = avformat_alloc_output_context2(&g->oc, NULL, fmt, NULL)) < 0 || !g->oc) {
    fail(err, errn, "Muxer not in this build", rr); return -1;
  }
  g->ov = avformat_new_stream(g->oc, NULL); g->oa = avformat_new_stream(g->oc, NULL);
  if (!g->ov || !g->oa) { fail(err, errn, "Out of memory", 0); return -1; }
  if (avcodec_parameters_copy(g->ov->codecpar, r->vpar) < 0 ||
      avcodec_parameters_from_context(g->oa->codecpar, g->enc) < 0) {
    fail(err, errn, "Muxer codec parameters", AVERROR(ENOMEM)); return -1;
  }
  g->ov->codecpar->codec_tag = 0;
  /* Only HDR10 static metadata goes along. No Dolby Vision configuration: the
   * S95C has no Dolby Vision, and the base layer plays as HDR10 like today. */
  av_packet_side_data_free(&g->ov->codecpar->coded_side_data, &g->ov->codecpar->nb_coded_side_data);
  for (int i = 0; i < r->vpar->nb_coded_side_data; i++) {
    const AVPacketSideData *sd = &r->vpar->coded_side_data[i];
    if (sd->type != AV_PKT_DATA_MASTERING_DISPLAY_METADATA && sd->type != AV_PKT_DATA_CONTENT_LIGHT_LEVEL) continue;
    uint8_t *c = av_memdup(sd->data, sd->size);
    if (c && !av_packet_side_data_add(&g->ov->codecpar->coded_side_data, &g->ov->codecpar->nb_coded_side_data,
                                      sd->type, c, sd->size, 0)) av_free(c);
  }
  g->ov->time_base = r->vtb;
  g->oa->time_base = (AVRational){1, 48000};
  g->tsDescLen = 0;
  if (r->dv7 && !g->mp4Hls && !strcmp(fmt, "mpegts")) {
    /* DOVI registration, then the Dolby Vision video stream descriptor 1.0:
     * profile 8, the source's level, RPU and base layer present, no
     * enhancement layer, base layer compatibility 1 (HDR10). */
    unsigned v = 8u << 9 | (unsigned)(r->info.dv_level & 0x3f) << 3 | 1u << 2 | 1u;
    const uint8_t d[] = { 0x05, 4, 'D', 'O', 'V', 'I', 0xB0, 5, 1, 0, (uint8_t)(v >> 8), (uint8_t)v, 1u << 4 };
    memcpy(g->tsDesc, d, sizeof d);
    g->tsDescLen = (int)sizeof d;
  }
  if (r->dv7 && g->mp4Hls) {
    const AVPacketSideData *dv = av_packet_side_data_get(r->vpar->coded_side_data, r->vpar->nb_coded_side_data,
                                                        AV_PKT_DATA_DOVI_CONF);
    AVPacketSideData *out = av_packet_side_data_new(&g->ov->codecpar->coded_side_data,
                                                    &g->ov->codecpar->nb_coded_side_data,
                                                    AV_PKT_DATA_DOVI_CONF, dv->size, 0);
    if (!out) { fail(err, errn, "Dolby Vision configuration allocation", 0); return -1; }
    memcpy(out->data, dv->data, dv->size);
    AVDOVIDecoderConfigurationRecord *c = (void *)out->data;
    c->dv_profile = 8;
    c->el_present_flag = 0;
    c->dv_bl_signal_compatibility_id = 1;
    // webOS can recognize the P8.1 configuration on the compatible HEVC entry.
    g->ov->codecpar->codec_tag = MKTAG('h','v','c','1');
    g->ov->codecpar->extradata[21] |= 3;   /* converted packets use four-byte NAL lengths */
    g->oc->strict_std_compliance = FF_COMPLIANCE_UNOFFICIAL;
  }
  if (r->info.audio_language[0]) av_dict_set(&g->oa->metadata, "language", r->info.audio_language, 0);
  if (r->webos && r->info.audio_title[0]) av_dict_set(&g->oa->metadata, "handler_name", r->info.audio_title, 0);
  { int size = g->tsDescLen ? TS_PACKET * 348 : 65536;   /* TS: writes of whole packets */
    buf = av_malloc(size);
    g->oc->pb = buf ? avio_alloc_context(buf, size, 1, g, NULL, sinkWrite, NULL) : NULL; }
  if (!g->oc->pb) { av_free(buf); fail(err, errn, "Out of memory", 0); return -1; }
  g->oc->avoid_negative_ts = AVFMT_AVOID_NEG_TS_DISABLED;
  g->oc->output_ts_offset = (int64_t)(g->mp4Hls ? 1 : TS_OFFSET_S) * AV_TIME_BASE;
  g->hevcFix = !strcmp(fmt, "mpegts") && r->hvccBN > 0;
  if (g->mp4Hls) {
    g->hlsHeaderPending = 1;
    av_dict_set(&o, "movflags", "frag_custom+empty_moov+default_base_moof+delay_moov+frag_discont+skip_trailer", 0);
    av_dict_set(&o, "use_editlist", "0", 0);
    av_dict_set_int(&o, "fragment_index", seg + 1, 0);
  } else if (!strcmp(fmt, "mp4"))
    av_dict_set(&o, "movflags", "frag_keyframe+empty_moov+default_base_moof+delay_moov", 0);
  rr = avformat_write_header(g->oc, &o);
  av_dict_free(&o);
  if (rr < 0) { fail(err, errn, g->wfail ? "Client closed" : "Muxer header", rr); return -1; }
  return 0;
}

/* Segment tags. HLS: the segment whose boundary is the last one at or before
 * the timestamp. Progressive: 0 from the start keyframe on, -1 before. */
static int tagVideo(DtsRemuxGen *g, int64_t kfts) {
  if (g->prog) return kfts >= g->progKf ? 0 : -1;
  return floorIdx(g->src->segTs, g->src->nseg, kfts);
}
static int tagAudio(DtsRemuxGen *g, int64_t pts48) {
  DtsRemux *r = g->src;
  if (g->prog) return pts48 >= g->progB48 ? 0 : -1;
  int k = floorIdx(r->segB48 + 1, r->nseg - 1, pts48);   /* segB48[0] = -inf */
  return k + 1;
}

static int resetAudio(DtsRemuxGen *g, char *err, size_t errn) {
  /* Fresh decoder and encoder: AC3/AAC encoders cannot flush. */
  if (openAudio(g, err, errn) < 0) return -1;
  g->lo = INT64_MIN; g->hi = INT64_MAX; g->cum = 0; g->off = UNSET; g->win = 0;
  g->warm = 0; g->encEof = 0;
  return 0;
}

static int encodeReady(DtsRemuxGen *g, int final, char *err, size_t errn);

static int drainEncoder(DtsRemuxGen *g, char *err, size_t errn) {
  for (;;) {
    int rr = avcodec_receive_packet(g->enc, g->op);
    if (rr == AVERROR(EAGAIN)) return 0;
    if (rr == AVERROR_EOF) { g->encEof = 1; return 0; }
    if (rr < 0) { fail(err, errn, "Audio encode", rr); return -1; }
    if ((int64_t)(g->aq.n + 1) * g->frame > (int64_t)AQ_MAX_S * 48000) {
      av_packet_unref(g->op); fail(err, errn, "Audio queue over 60 s (video missing?)", 0); return -1;
    }
    { const char *why = qFull(&g->aq, (size_t)g->op->size, 0);
      if (why) { fail(err, errn, why, 0); return -1; } }
    AVPacket *p = av_packet_clone(g->op);
    av_packet_unref(g->op);
    if (!p || qPush(&g->aq, p, tagAudio(g, p->pts), 0) < 0) { av_packet_free(&p); fail(err, errn, "Out of memory", 0); return -1; }
  }
}

/* Encodes every full frame in the fifo (and, when final, the partial rest
 * padded with silence) on the global grid. */
static int encodeReady(DtsRemuxGen *g, int final, char *err, size_t errn) {
  int ch = g->src->info.out_channels;
  while (av_audio_fifo_size(g->fifo) >= g->frame || (final && av_audio_fifo_size(g->fifo) > 0)) {
    int have = av_audio_fifo_size(g->fifo), take = have < g->frame ? have : g->frame, rr;
    av_frame_unref(g->ef);
    g->ef->format = AV_SAMPLE_FMT_FLTP; g->ef->sample_rate = 48000;
    av_channel_layout_copy(&g->ef->ch_layout, &g->target);
    g->ef->nb_samples = g->frame;
    if ((rr = av_frame_get_buffer(g->ef, 0)) < 0) { fail(err, errn, "Audio buffer", rr); return -1; }
    av_samples_set_silence(g->ef->extended_data, 0, g->frame, ch, AV_SAMPLE_FMT_FLTP);
    if (av_audio_fifo_read(g->fifo, (void **)g->ef->extended_data, take) != take) { fail(err, errn, "Audio queue", 0); return -1; }
    g->ef->pts = g->grid; g->grid += g->frame;
    if ((rr = avcodec_send_frame(g->enc, g->ef)) < 0) { fail(err, errn, "Audio encode", rr); return -1; }
    av_frame_unref(g->ef);
    if (drainEncoder(g, err, errn) < 0) return -1;
  }
  return 0;
}

static int fifoSilence(DtsRemuxGen *g, int64_t n) {
  int ch = g->src->info.out_channels;
  while (n > 0) {
    int k = n > 4096 ? 4096 : (int)n;
    uint8_t **z = NULL;
    if (av_samples_alloc_array_and_samples(&z, NULL, ch, k, AV_SAMPLE_FMT_FLTP, 0) < 0) return -1;
    av_samples_set_silence(z, 0, k, ch, AV_SAMPLE_FMT_FLTP);
    int w = av_audio_fifo_write(g->fifo, (void **)z, k);
    av_freep(&z[0]); av_freep(&z);
    if (w != k) return -1;
    n -= k;
  }
  return 0;
}

/* Puts n converted samples that start at 48 kHz position p into the fifo:
 * overlap trimmed, holes padded (a long hole skips ahead on the grid). */
static int place(DtsRemuxGen *g, uint8_t **buf, int n, int64_t p, char *err, size_t errn) {
  if (g->src->clipAudioAtVideoEnd || g->audioEng) {
    int64_t remaining = llround(g->src->endS * 48000) - p;
    if (remaining <= 0) return 0;
    if (remaining < n) n = (int)remaining;
  }
  int ch = g->src->info.out_channels, skip = 0;
  if (g->gridLazy) {
    /* Seek by time (no index there): the keyframe the demuxer found is not
     * known in advance, so the grid starts on the first audio after it. */
    g->gridLazy = 0;
    g->grid = (p / g->frame) * g->frame;
    if (g->grid < 0) g->grid = 0;
  }
  int64_t end = g->grid + av_audio_fifo_size(g->fifo);
  if (p + n <= end) return 0;
  if (p < end) skip = (int)(end - p);
  else if (p > end) {
    int64_t gap = p - end;
    if (gap > (int64_t)MAX_GAP_S * 48000) {
      printf("[dts-tpk] audio: hole of %.1f s in the source, skipping ahead\n", gap / 48000.0);
      fflush(stdout);
      if (encodeReady(g, 1, err, errn) < 0) return -1;
      g->grid = (p / g->frame) * g->frame;
      gap = p - g->grid;
    }
    if (fifoSilence(g, gap) < 0) { fail(err, errn, "Out of memory", 0); return -1; }
  }
  if (n > skip) {
    uint8_t *planes[8];
    for (int c = 0; c < ch && c < 8; c++) planes[c] = buf[c] + (size_t)skip * sizeof(float);
    if (av_audio_fifo_write(g->fifo, (void **)planes, n - skip) != n - skip) { fail(err, errn, "Out of memory", 0); return -1; }
  }
  return 0;
}

static int frameIn(DtsRemuxGen *g, AVFrame *f, char *err, size_t errn) {
  DtsRemux *r = g->src;
  int rate = f->sample_rate > 0 ? f->sample_rate : 48000, rr;
  int resampleRate = (int)lround(rate / r->donorRatio);
  if (!g->swr || g->swrRate != rate || g->swrFmt != f->format || av_channel_layout_compare(&g->swrIn, &f->ch_layout)) {
    char d[64] = "?";
    av_channel_layout_describe(&f->ch_layout, d, sizeof d);
    if (g->swr && !g->layoutWarned++) {
      printf("[dts-tpk] audio: layout changed midstream to %s %d Hz (resampler reset)\n", d, rate);
      fflush(stdout);
    }
    swr_free(&g->swr);
    if ((rr = swr_alloc_set_opts2(&g->swr, &g->target, AV_SAMPLE_FMT_FLTP, 48000, &f->ch_layout, f->format, resampleRate, 0, NULL)) < 0 ||
        (rr = swr_init(g->swr)) < 0) { fail(err, errn, "Audio resampler", rr); return -1; }
    av_channel_layout_uninit(&g->swrIn); av_channel_layout_copy(&g->swrIn, &f->ch_layout);
    g->swrRate = rate; g->swrFmt = f->format;
    if (!g->decoderLogged) {
      const char *prof = avcodec_profile_name(r->apar->codec_id, g->dec->profile);
      g->decoderLogged = 1;
      printf("[dts-tpk] decoder: %s %s -> %s %d ch %d Hz%s%s (path: %s)\n", r->info.audio_codec, d,
             r->info.out_codec, r->info.out_channels, rate, prof ? ", profile " : "", prof ? prof : "",
             r->info.decoder_path);
      fflush(stdout);
    }
  }
  /* Anchor in source-rate samples (see the top of this file). */
  int64_t half = av_rescale_q(1, g->A->time_base, (AVRational){1, rate}) / 2 + 1;
  int64_t praw = av_rescale_q(f->best_effort_timestamp, g->A->time_base, (AVRational){1, rate});
  int64_t psrc;
  if (g->off == UNSET) {
    int64_t l = praw - half - g->cum, h = praw + half - g->cum;
    if (l > g->hi || h < g->lo) { g->lo = l; g->hi = h; g->win = 0; }
    else { if (l > g->lo) g->lo = l; if (h < g->hi) g->hi = h; }
    g->win += f->nb_samples;
    if (g->win >= WIN_MIN_SRC) {
      int64_t fs = f->nb_samples > 0 ? f->nb_samples : 1, mid = g->lo + (g->hi - g->lo) / 2;
      int64_t snap = (int64_t)floor(((double)mid + fs / 2.0) / (double)fs) * fs;
      g->off = (snap >= g->lo && snap <= g->hi) ? snap : mid;
    }
    psrc = g->off != UNSET ? g->off + g->cum : praw;
  } else if (llabs(praw - (g->off + g->cum)) > rate / 10) {
    printf("[dts-tpk] audio: timestamp jump %+.3f s, resync\n", (praw - (g->off + g->cum)) / (double)rate);
    fflush(stdout);
    g->off = UNSET; g->cum = 0; g->lo = praw - half; g->hi = praw + half; g->win = f->nb_samples;
    psrc = praw;
  } else psrc = g->off + g->cum;
  g->cum += f->nb_samples;
  int64_t p48 = av_rescale_rnd(psrc, 48000, resampleRate, AV_ROUND_NEAR_INF) +
                r->donorBase48 - swr_get_delay(g->swr, 48000);
  int cap = (int)av_rescale_rnd(f->nb_samples, 48000, resampleRate, AV_ROUND_UP) + 256;
  uint8_t **buf = NULL;
  if ((rr = av_samples_alloc_array_and_samples(&buf, NULL, r->info.out_channels, cap, AV_SAMPLE_FMT_FLTP, 0)) < 0) {
    fail(err, errn, "Audio buffer", rr); return -1;
  }
  int n = swr_convert(g->swr, buf, cap, (const uint8_t **)f->extended_data, f->nb_samples);
  rr = n < 0 ? (fail(err, errn, "Audio resample", n), -1) : n > 0 ? place(g, buf, n, p48, err, errn) : 0;
  av_freep(&buf[0]); av_freep(&buf);
  if (rr < 0) return -1;
  return encodeReady(g, 0, err, errn);
}

static int receiveFrames(DtsRemuxGen *g, char *err, size_t errn) {
  int bad = 0;
  for (;;) {
    int rr = avcodec_receive_frame(g->dec, g->fr);
    if (rr == AVERROR(EAGAIN) || rr == AVERROR_EOF) return 0;
    if (rr < 0) { g->badAudio++; if (++bad > 64) return 0; continue; }   /* corrupt unit while syncing */
    /* The first frames after open/seek can carry the timestamp of a packet the
     * decoder skipped while hunting for a sync (TrueHD: 13 ms early). */
    if (g->warm < 2 || g->fr->best_effort_timestamp == AV_NOPTS_VALUE) { g->warm++; av_frame_unref(g->fr); continue; }
    rr = frameIn(g, g->fr, err, errn);
    av_frame_unref(g->fr);
    if (rr < 0) return -1;
  }
}

static int audioPacket(DtsRemuxGen *g, AVPacket *p, char *err, size_t errn) {
  double c0 = now_s(CLOCK_THREAD_CPUTIME_ID);
  int rr = avcodec_send_packet(g->dec, p);
  if (rr == AVERROR(EAGAIN)) {            /* output pending: take it, then retry */
    if (receiveFrames(g, err, errn) < 0) return -1;
    rr = avcodec_send_packet(g->dec, p);
  }
  if (rr < 0) g->badAudio++;
  rr = receiveFrames(g, err, errn);
  g->audioCpu += now_s(CLOCK_THREAD_CPUTIME_ID) - c0;
  return rr;
}

/* End of the source: decoder, resampler and encoder drained into the queue. */
static int audioEof(DtsRemuxGen *g, int finish, char *err, size_t errn) {
  double c0 = now_s(CLOCK_THREAD_CPUTIME_ID);
  int rr = 0;
  avcodec_send_packet(g->dec, NULL);
  if (receiveFrames(g, err, errn) < 0) rr = -1;
  if (!rr && g->swr) {
    uint8_t **buf = NULL;
    int ch = g->src->info.out_channels;
    int64_t pos = g->grid + av_audio_fifo_size(g->fifo);
    if (av_samples_alloc_array_and_samples(&buf, NULL, ch, 4096, AV_SAMPLE_FMT_FLTP, 0) >= 0) {
      int n = swr_convert(g->swr, buf, 4096, NULL, 0);
      if (n > 0) rr = place(g, buf, n, pos, err, errn);
      av_freep(&buf[0]); av_freep(&buf);
    }
  }
  if (finish) {
    if (!rr) rr = encodeReady(g, 1, err, errn);
    if (!rr) { avcodec_send_frame(g->enc, NULL); rr = drainEncoder(g, err, errn); }
    g->encEof = 1;
  }
  g->audioCpu += now_s(CLOCK_THREAD_CPUTIME_ID) - c0;
  return rr;
}

static int64_t kfTs(DtsRemuxGen *g, const AVPacket *p) {
  /* MP4/MOV index entries are DTS; Matroska Cues are block timecodes (PTS). */
  if (g->src->mov && p->dts != AV_NOPTS_VALUE) return p->dts;
  return p->pts != AV_NOPTS_VALUE ? p->pts : p->dts;
}

static int videoPacket(DtsRemuxGen *g, AVPacket *p, char *err, size_t errn) {
  int key = (p->flags & AV_PKT_FLAG_KEY) != 0;
  if (p->pts == AV_NOPTS_VALUE) p->pts = p->dts;
  if (p->pts == AV_NOPTS_VALUE) return 0;
  if (!g->vstarted) {
    if (!key) return 0;          /* nothing before the first keyframe decodes */
    g->vstarted = 1;
  }
  if (key) {
    int t = tagVideo(g, kfTs(g, p));
    if (t > g->vseg) g->vseg = t;
  }
  if (p->duration <= 0) p->duration = g->vdur;
  g->lastDemuxV = p->pts * av_q2d(g->src->vtb);
  /* GOP of the first keyframe of the session: IDR (closed) or CRA (open, with
   * RASL pictures that need the previous GOP). One log line per source; it is
   * the first suspect when one file lags on HLS and plays smooth on the TS. */
  { DtsRemux *r = g->src;
    if (!atomic_load(&r->gopLogged) && g->gopPkts < 48 && r->vpar->codec_id == AV_CODEC_ID_HEVC) {
      int ls = r->vpar->extradata_size > 22 && r->vpar->extradata[0] == 1 ? (r->vpar->extradata[21] & 3) + 1 : 0;
      uint32_t m = hevcTipos(p->data, p->size, ls);
      if (key && !g->gopKey) g->gopKey = (m & (3u << 19)) ? 19 : (m & (1u << 21)) ? 21 : (m & (7u << 16)) ? 16 : -1;
      if (g->gopKey) {
        if (m & (3u << 8)) g->gopRasl++;
        if (m & (3u << 6)) g->gopRadl++;
        if (++g->gopPkts >= 48 && !atomic_exchange(&r->gopLogged, 1)) {
          printf("[dts-tpk] gop: quadro-chave %s, %d RASL e %d RADL nos 48 pacotes seguintes%s\n",
                 g->gopKey == 19 ? "IDR (GOP fechado)" : g->gopKey == 21 ? "CRA (GOP aberto)" : g->gopKey == 16 ? "BLA" : "?",
                 g->gopRasl, g->gopRadl, g->gopRasl ? ": quadros que dependem do GOP anterior" : "");
          fflush(stdout);
        }
      }
    } }
  { const char *why = qFull(&g->vq, (size_t)p->size, 1);
    if (why) { fail(err, errn, why, 0); return -1; } }
  AVPacket *c = av_packet_alloc();
  if (!c) { fail(err, errn, "Out of memory", 0); return -1; }
  av_packet_move_ref(c, p);
  if (qPush(&g->vq, c, g->vseg, 1) < 0) { av_packet_free(&c); fail(err, errn, "Out of memory", 0); return -1; }
  return 0;
}

static int flushHlsFragment(DtsRemuxGen *g, int initOnly) {
  int ret = av_interleaved_write_frame(g->oc, NULL);
  if (ret >= 0 && g->hlsHeaderPending) {
    /* delay_moov needs the first audio packet to build dac3. Flush just the
     * initialization boxes before sending media from a fresh muxer. */
    ret = av_write_frame(g->oc, NULL);
    avio_flush(g->oc->pb);
    g->hlsHeaderPending = g->dropHeader = 0;
  }
  if (ret >= 0 && !initOnly && g->fragmentBytes)
    ret = av_write_frame(g->oc, NULL);
  avio_flush(g->oc->pb);
  g->fragmentBytes = 0;
  return g->wfail ? AVERROR(EPIPE) : ret;
}

/* First VCL NAL type of a video packet (seek diagnostics, owner 28/11/2026):
 * Annex B or length-prefixed (avcC/hvcC). -1 unknown. */
static int nalPrimeiroVcl(const AVCodecParameters *par, const uint8_t *d, int n) {
  int hevc = par && par->codec_id == AV_CODEC_ID_HEVC, ls = 4, i;
  if (!d || n < 5) return -1;
  if (d[0] == 0 && d[1] == 0 && (d[2] == 1 || (d[2] == 0 && d[3] == 1))) {
    for (i = 0; i + 3 < n; i++)
      if (d[i] == 0 && d[i + 1] == 0 && d[i + 2] == 1) {
        int t = hevc ? (d[i + 3] >> 1) & 63 : d[i + 3] & 31;
        if (hevc ? t < 32 : (t >= 1 && t <= 5)) return t;
        i += 2;
      }
    return -1;
  }
  if (par && par->extradata && par->extradata[0] == 1) {
    if (hevc && par->extradata_size > 22) ls = (par->extradata[21] & 3) + 1;
    else if (!hevc && par->extradata_size >= 5) ls = (par->extradata[4] & 3) + 1;
  }
  for (i = 0; i + ls < n;) {
    int len = 0, k, t;
    for (k = 0; k < ls; k++) len = (len << 8) | d[i + k];
    i += ls;
    if (len <= 0 || i + len > n) return -1;
    t = hevc ? (d[i] >> 1) & 63 : d[i] & 31;
    if (hevc ? t < 32 : (t >= 1 && t <= 5)) return t;
    i += len;
  }
  return -1;
}
/* The seek diagnostics of one packet, in its own time base, before the rescale. */
static void statsPkt(DtsRemuxGen *g, const AVPacket *p, AVRational tb, DtsRemuxStats *st, int video) {
  double s0;
  if (!st) return;
  s0 = p->pts != AV_NOPTS_VALUE ? p->pts * av_q2d(tb) : -1.0;
  if (video) {
    if (st->video_pkts == 0) {
      st->first_key = (p->flags & AV_PKT_FLAG_KEY) != 0;
      st->first_nal = nalPrimeiroVcl(g->src->vpar, p->data, p->size);
      st->first_dts_s = p->dts != AV_NOPTS_VALUE ? p->dts * av_q2d(tb) : -1.0;
      st->min_vpts_s = s0;
    } else if (s0 >= 0.0 && (st->min_vpts_s < 0.0 || s0 < st->min_vpts_s)) st->min_vpts_s = s0;
  } else if (st->audio_pkts == 0) st->first_audio_s = s0;
}

static int writePkt(DtsRemuxGen *g, AVPacket *p, AVRational tb, AVStream *os, DtsRemuxStats *st, int video) {
  int rr;
  statsPkt(g, p, tb, st, video);
  if (g->mp4Hls) {
    /* movenc stages each fragment in RAM. A single HLS segment can contain
     * several fMP4 fragments while retaining its original seek boundary.
     * 8 MiB, not a whole segment: the source is read while a fragment is
     * staged, and only sending it is paced, so a 30 MB segment was pulled
     * from the network in one burst of about a second every segment (1 s
     * peaks of 250-300 Mb/s). Under a second of 4K per fragment keeps the
     * source reads at the paced rate too, and the staging RAM small. */
    size_t incoming = (size_t)p->size;
    if (g->fragmentBytes && g->fragmentBytes + incoming > (8u << 20) &&
        (!g->hlsHeaderPending || (st->audio_pkts && st->video_pkts))) {
      rr = flushHlsFragment(g, 0);
      if (rr < 0) { av_packet_free(&p); return rr; }
    }
    g->fragmentBytes += incoming;
    if (g->fragmentBytes > (48u << 20)) { av_packet_free(&p); return AVERROR(ENOMEM); }
  }
  av_packet_rescale_ts(p, tb, os->time_base);
  if (!video && g->src->audio_offset_ms) {
    int64_t shift = av_rescale_q(g->src->audio_offset_ms, (AVRational){1, 1000}, os->time_base);
    if (p->pts != AV_NOPTS_VALUE) p->pts += shift;
    if (p->dts != AV_NOPTS_VALUE) p->dts += shift;
  }
  p->stream_index = os->index;
  rr = av_interleaved_write_frame(g->oc, p);
  av_packet_free(&p);
  if (rr >= 0 && st) { if (video) st->video_pkts++; else st->audio_pkts++; }
  return rr;
}

/* Use the same P7 conversion as the native packet path. Matroska supplies
 * length-prefixed NALs; the converter takes Annex B and emits four-byte
 * start codes, which become the four-byte lengths used by the MP4 muxer. */
static int convertDv7(DtsRemuxGen *g, AVPacket *p) {
  size_t n = (size_t)p->size;
  int len = g->src->hvccLen;
  size_t expansion = len == 4 ? 1 : 4;
  if (n > (INT_MAX - 8192) / expansion) return AVERROR_INVALIDDATA;
  size_t cap = n * expansion + 8192, inSize = 0, outSize = 0;
  uint8_t *annexb = av_malloc(cap);
  AVPacket *out = av_packet_alloc();
  int ret = AVERROR(ENOMEM);
  if (!annexb || !out || av_new_packet(out, (int)cap) < 0) goto done;
  for (size_t i = 0; i < n;) {
    uint32_t bytes = 0;
    ret = AVERROR_INVALIDDATA;
    if (n - i < (size_t)len) goto done;
    for (int j = 0; j < len; j++) bytes = (bytes << 8) | p->data[i++];
    if (bytes < 2 || bytes > n - i) goto done;
    AV_WB32(annexb + inSize, 1);
    memcpy(annexb + inSize + 4, p->data + i, bytes);
    inSize += 4 + bytes;
    i += bytes;
  }
  ret = AVERROR_INVALIDDATA;
  if (nv_dv7_packet_mode(annexb, inSize, out->data, cap, &outSize, g->src->preserveMapping) < 0) goto done;
  if (!outSize) { ret = 0; goto done; }  /* enhancement-only packet */
  for (size_t at = 0; at < outSize;) {
    size_t prefix, next = nv_dv7_start(out->data, outSize, at + 4, &prefix);
    if ((out->data[at + 4] >> 1 & 63) == 62) g->sawRpu = 1;
    AV_WB32(out->data + at, next - at - 4);
    at = next;
  }
  av_shrink_packet(out, (int)outSize);
  ret = av_packet_copy_props(out, p);
  if (ret < 0) goto done;
  av_packet_unref(p);
  av_packet_move_ref(p, out);
  ret = 1;
done:
  av_free(annexb);
  av_packet_free(&out);
  return ret;
}

/* Video of segment `target` whose lookahead is complete. */
static int emitVideo(DtsRemuxGen *g, int target, DtsRemuxStats *st, char *err, size_t errn) {
  double tb = av_q2d(g->src->vtb);
  while (g->vq.n > 0) {
    QPkt *h = &g->vq.v[0];
    if (h->seg < target) { AVPacket *p = qPop(&g->vq); av_packet_free(&p); continue; }
    if (h->seg > target) break;
    if (!g->demuxEof && g->vq.n <= LOOK) break;
    int64_t d;
    if (g->src->mov && h->p->dts != AV_NOPTS_VALUE) d = h->p->dts;
    else {
      /* The n-th packet in decode order gets the n-th SMALLEST pts (the
       * presentation timeline, one frame per step), minus LOOK frames. The
       * first version took min(pts[n..n+LOOK]), which with B-pyramids stalls
       * and jumps: DTS came out in pairs 1 tick apart, then +2 frames (seen in
       * every TS made here). Popping the smallest pending pts keeps them one
       * frame apart and still depends only on the packets: a segment made
       * alone pops the same values as the same span of a continuous run. */
      int64_t mn = INT64_MAX;
      for (int i = 0; i <= LOOK && i < g->vq.n; i++) {
        int64_t q = g->vq.v[i].p->pts;
        if ((g->lastPop == UNSET || q > g->lastPop) && q < mn) mn = q;
      }
      for (int i = 0; i < g->npend; i++)
        if ((g->lastPop == UNSET || g->pend[i] > g->lastPop) && g->pend[i] < mn) mn = g->pend[i];
      if (mn == INT64_MAX) mn = h->p->pts;
      g->lastPop = mn;
      { int k = 0;   /* drop the popped; keep this packet's pts if still pending */
        for (int i = 0; i < g->npend; i++) if (g->pend[i] > mn) g->pend[k++] = g->pend[i];
        g->npend = k;
        if (h->p->pts > mn && g->npend < (int)(sizeof g->pend / sizeof *g->pend)) g->pend[g->npend++] = h->p->pts; }
      d = mn - LOOK * g->vdur;
    }
    if (g->lastDts != UNSET && d <= g->lastDts) d = g->lastDts + 1;
    if (d > h->p->pts) d = h->p->pts;
    g->lastDts = d;
    AVPacket *p = qPop(&g->vq);
    p->dts = d;
    if (g->src->dv7) {
      int converted = convertDv7(g, p);
      if (converted <= 0) {
        av_packet_free(&p);
        if (converted == 0) continue;
        fail(err, errn, "DV7 RPU conversion failed", converted);
        return -1;
      }
    }
    double ps = p->pts * tb, dur = p->duration * tb;
    if (st) {
      if (st->video_pkts == 0) st->first_pts_s = ps;
      if (ps > st->last_pts_s) st->last_pts_s = ps;
    }
    g->logMedia += dur; g->mediaTotal += dur;
    if (g->hevcFix) {
      uint8_t *nb = NULL;
      /* a converted P7 packet already has four-byte lengths (convertDv7) */
      int nn = dts_remux_hevc_annexb(g->src->hvccB, g->src->hvccBN, g->src->dv7 ? 4 : g->src->hvccLen,
                                     g->src->dv7, p->data, p->size, &nb);
      if (nn > 0) {
        AVBufferRef *b = av_buffer_create(nb, (size_t)nn + AV_INPUT_BUFFER_PADDING_SIZE, av_buffer_default_free, NULL, 0);
        if (!b) { av_free(nb); av_packet_free(&p); fail(err, errn, "Out of memory", 0); return -1; }
        av_buffer_unref(&p->buf);
        p->buf = b; p->data = b->data; p->size = nn;
      }
      /* nn <= 0: left as is; the muxer's own filter converts it, as before */
    }
    int rr = writePkt(g, p, g->src->vtb, g->ov, st, 1);
    if (rr < 0) { fail(err, errn, g->wfail ? "Client closed" : "Mux video", rr); return g->wfail ? -2 : -1; }
  }
  return 0;
}

static int emitAudio(DtsRemuxGen *g, int target, DtsRemuxStats *st, char *err, size_t errn) {
  while (g->aq.n > 0) {
    QPkt *h = &g->aq.v[0];
    if (h->seg < target) { AVPacket *p = qPop(&g->aq); av_packet_free(&p); continue; }
    if (h->seg > target) break;
    int rr = writePkt(g, qPop(&g->aq), (AVRational){1, 48000}, g->oa, st, 0);
    if (rr < 0) { fail(err, errn, g->wfail ? "Client closed" : "Mux audio", rr); return g->wfail ? -2 : -1; }
  }
  return 0;
}

static int seekDonor(DtsRemuxGen *g, int64_t start48, char *err, size_t errn) {
  DtsRemux *r = g->src;
  AVFormatContext *ic = g->audioFmt;
  double seconds = (start48 - r->donorBase48) / (48000.0 * r->donorRatio) - 0.20;
  int64_t origin = ic->start_time == AV_NOPTS_VALUE ? 0 : ic->start_time;
  int64_t ts = llround(seconds * AV_TIME_BASE);
  int seekStream = r->as;
  if (ic->iformat && strstr(ic->iformat->name, "matroska")) {
    // Cues index the donor's video, even when only its audio is read out.
    for (unsigned i = 0; i < ic->nb_streams; i++) {
      AVStream *stream = ic->streams[i];
      if (stream->codecpar->codec_type == AVMEDIA_TYPE_VIDEO && !(stream->disposition & AV_DISPOSITION_ATTACHED_PIC)) {
        seekStream = (int)i;
        break;
      }
    }
  }
  if (ic->pb) { ic->pb->error = 0; ic->pb->eof_reached = 0; }
  g->donorEof = ts >= origin + ic->duration;
  if (g->donorEof) return 0;
  if (ts < origin) ts = origin;
  int64_t ticks = av_rescale_q(ts, AV_TIME_BASE_Q, ic->streams[seekStream]->time_base);
  int rr = avformat_seek_file(ic, seekStream, INT64_MIN, ticks, ticks, AVSEEK_FLAG_BACKWARD);
  if (rr < 0) rr = avformat_seek_file(ic, -1, INT64_MIN, ts, ts, AVSEEK_FLAG_BACKWARD);
  if (rr < 0) { fail(err, errn, "External audio seek", rr); return -1; }
  return 0;
}

static int donorSilence(DtsRemuxGen *g, int64_t until, char *err, size_t errn) {
  while (g->grid + av_audio_fifo_size(g->fifo) < until) {
    int64_t remain = until - g->grid - av_audio_fifo_size(g->fifo);
    if (fifoSilence(g, remain > 4096 ? 4096 : remain) < 0) {
      fail(err, errn, "External audio silence buffer", AVERROR(ENOMEM)); return -1;
    }
    if (encodeReady(g, 0, err, errn) < 0) return -1;
  }
  return 0;
}

static int readDonor(DtsRemuxGen *g, int seg, char *err, size_t errn) {
  DtsRemux *r = g->src;
  int last = seg + 1 >= r->nseg;
  int64_t end = last ? llround(r->endS * 48000) : r->segB48[seg + 1] + 2 * g->frame;
  if (g->donorEof || end < r->donorStart48) {
    if (donorSilence(g, end, err, errn) < 0) return -1;
    if (last) {
      if (encodeReady(g, 1, err, errn) < 0) return -1;
      avcodec_send_frame(g->enc, NULL);
      if (drainEncoder(g, err, errn) < 0) return -1;
      g->encEof = 1;
    }
    return 0;
  }
  if (donorSilence(g, r->donorStart48, err, errn) < 0) return -1;
  int rr = av_read_frame(g->audioFmt, g->pk);
  if (rr >= 0) {
    if (g->pk->stream_index == r->as) {
      int64_t pts = g->pk->pts == AV_NOPTS_VALUE ? g->pk->dts : g->pk->pts;
      double mapped = pts == AV_NOPTS_VALUE ? 0 : pts * av_q2d(r->atb) * r->donorRatio + r->donorBase48 / 48000.0;
      if (mapped > r->endS + 0.1) rr = AVERROR_EOF;
      else rr = audioPacket(g, g->pk, err, errn);
    }
    av_packet_unref(g->pk);
  }
  if (rr == AVERROR_EOF) {
    g->donorEof = 1;
    return audioEof(g, 0, err, errn);
  }
  if (rr < 0 && (!err || !errn || !err[0])) fail(err, errn, "External audio read", rr);
  return rr < 0 ? -1 : 0;
}

/* Seek to the keyframe `kf` (video time base); audio grid from b48. */
static int freshStart(DtsRemuxGen *g, int64_t kf, int64_t b48, char *err, size_t errn) {
  int rr;
  qClear(&g->vq); qClear(&g->aq);
  closeMux(g, 0);
  if (resetAudio(g, err, errn) < 0) return -1;
  g->demuxEof = 0; g->vseg = -1; g->vstarted = 0; g->lastDts = UNSET; g->nextSeg = -1;
  g->npend = 0; g->lastPop = UNSET;
  g->gridLazy = b48 == GRID_LAZY;
  if (b48 == UNSET || b48 <= 0) g->grid = 0;
  else {
    int64_t g0 = (b48 / g->frame) * g->frame - (int64_t)PREROLL * g->frame;
    g->grid = g0 < 0 ? 0 : g0;
  }
  /* A stopped or interrupted run leaves the read error sticky in the AVIO
   * context; the seek below starts clean. */
  if (g->ic->pb) { g->ic->pb->error = 0; g->ic->pb->eof_reached = 0; }
  rr = avformat_seek_file(g->ic, g->src->vs, INT64_MIN, kf, kf, AVSEEK_FLAG_BACKWARD);
  if (rr < 0) {
    /* No index entry: seek by time on any stream. */
    int64_t t = av_rescale_q(kf, g->src->vtb, AV_TIME_BASE_Q);
    rr = avformat_seek_file(g->ic, -1, INT64_MIN, t, t, AVSEEK_FLAG_BACKWARD);
  }
  if (rr < 0) { fail(err, errn, "Container seek", rr); return -1; }
  if (g->audioEng && seekDonor(g, b48 < 0 ? 0 : b48, err, errn) < 0) return -1;
  return 0;
}

static double genCpu(DtsRemuxGen *g) {
  return g->cpuAcc + (g->inRun ? now_s(CLOCK_THREAD_CPUTIME_ID) - g->runCpu0 : 0.0);
}

static void rollingLog(DtsRemuxGen *g, int force) {
  if (g->src->webos) return;
  if (g->logWall > 0 && g->logMedia < 30.0 && !(force && g->logMedia > 1.0)) return;
  struct rusage ru;
  double cpu = genCpu(g), wall = now_s(CLOCK_MONOTONIC), proc = 0;
  DtsEngineMetrics m;
  if (!getrusage(RUSAGE_SELF, &ru))
    proc = ru.ru_utime.tv_sec + ru.ru_utime.tv_usec / 1e6 + ru.ru_stime.tv_sec + ru.ru_stime.tv_usec / 1e6;
  dts_engine_metrics(g->eng, &m);
  double blocked = m.range_blocked_ns / 1e9;
  if (g->logWall > 0) {
    double media = g->logMedia, dw = wall - g->logWall;
    printf("[dts-tpk] cpu: converter %.1f%% of one core (audio %.1f%%), app total %.1f%% over %.0f s of media; "
           "made in %.1f s (%.1fx realtime), waited %.1f s for the network\n",
           100.0 * (cpu - g->logCpu) / media, 100.0 * (g->audioCpu - g->logAudio) / media,
           dw > 0 ? 100.0 * (proc - g->logProc) / dw : 0.0, media, dw, dw > 0 ? media / dw : 0.0,
           blocked - g->logBlocked);
    fflush(stdout);
  }
  g->logCpu = cpu; g->logAudio = g->audioCpu; g->logWall = wall; g->logProc = proc;
  g->logBlocked = blocked; g->logMedia = 0;
}

#ifdef NV_WEBOS_HLS_TEST
/* Generator thread, before a segment: take a track chosen during playback.
 * The next run starts fresh, and freshStart opens the decoder for it. */
static int applyAudioSwitch(DtsRemuxGen *g, char *err, size_t errn) {
  DtsRemux *r = g->src;
  pthread_mutex_lock(&r->lock);
  int next = r->pendingAs;
  r->pendingAs = -1;
  pthread_mutex_unlock(&r->lock);
  if (next < 0 || next == r->as || g->audioEng || (unsigned)next >= g->ic->nb_streams) return 0;
  AVStream *A = g->ic->streams[next];
  if (avcodec_parameters_copy(r->apar, A->codecpar) < 0) { fail(err, errn, "Out of memory", 0); return -1; }
  g->ic->streams[r->as]->discard = AVDISCARD_ALL;
  A->discard = AVDISCARD_DEFAULT;
  pthread_mutex_lock(&r->lock);
  r->as = next;
  pthread_mutex_unlock(&r->lock);
  r->atb = A->time_base;
  g->A = A;
  g->nextSeg = -1;
  DtsRemuxInfo *in = &r->info;
  enum AVCodecID id = A->codecpar->codec_id;
  in->stream_index = next;
  in->in_channels = A->codecpar->ch_layout.nb_channels;
  in->in_rate = A->codecpar->sample_rate;
  snprintf(in->audio_codec, sizeof in->audio_codec, "%s", avcodec_get_name(id));
  in->audio_language[0] = in->audio_title[0] = 0;
  for (int i = 0; i < r->audioTrackCount; i++) {
    const DtsHlsAudioTrack *t = &r->audioTracks[i];
    if (t->track.stream_index != next) continue;
    in->audio_ordinal = t->ordinal;
    snprintf(in->audio_language, sizeof in->audio_language, "%s", t->track.language);
    snprintf(in->audio_title, sizeof in->audio_title, "%s", t->track.title);
  }
  if (id == AV_CODEC_ID_DTS) snprintf(in->decoder_path, sizeof in->decoder_path, "DTS core only");
  else if (!isConvertible(id)) snprintf(in->decoder_path, sizeof in->decoder_path, "%s decode", in->audio_codec);
  else snprintf(in->decoder_path, sizeof in->decoder_path, "%s",
                in->in_channels > 6 || in->in_channels == 0 ? "TrueHD 5.1 presentation" : "TrueHD full decode");
  printf("[webos-hls] audio switched in place: ordinal %d, stream %d, %s %d ch\n",
         in->audio_ordinal, next, in->audio_codec, in->in_channels);
  fflush(stdout);
  return 0;
}
#endif

int dts_remux_gen_run(DtsRemuxGen *g, int seg, double startS, const char *fmt,
                      DtsRemuxWrite w, void *opaque, volatile int *stop,
                      DtsRemuxStats *st, char *err, size_t errn) {
  DtsRemux *r;
  DtsRemuxStats local;
  int target, rr = 0, fresh;
  int initOnly = fmt && !strcmp(fmt, "hls-init");
  double c0, w0;
  DtsEngineMetrics m0, m1;
  if (err && errn) err[0] = 0;
  if (!g) { fail(err, errn, "No generator", 0); return -1; }
  r = g->src;
  if (!st) st = &local;
  memset(st, 0, sizeof *st);
  c0 = now_s(CLOCK_THREAD_CPUTIME_ID); w0 = now_s(CLOCK_MONOTONIC);
  double a0 = g->audioCpu;
  g->runCpu0 = c0; g->inRun = 1;
  dts_engine_metrics(g->eng, &m0);
  if (g->logWall <= 0) rollingLog(g, 0);   /* starts the 30 s window */
  g->w = w; g->wop = opaque; g->wfail = 0; g->bytes = 0;
  g->mp4Hls = r->webos && !r->ts && seg >= 0;
  g->fragmentBytes = 0;
  g->sawRpu = 0;
  g->dropHeader = 0;
  /* A previous interrupt is over: this run reads again. Cleared BEFORE *stop
   * is read, so an interrupt racing with the start is never lost (the caller
   * sets *stop first, then interrupts). */
  atomic_store(&g->interrupted, 0);
  dts_engine_interrupt(g->eng, 0);
  if (g->audioEng) dts_engine_interrupt(g->audioEng, 0);
  if (stop && *stop) { rr = -2; goto out; }
#ifdef NV_WEBOS_HLS_TEST
  if (seg >= 0 && r->webos && !initOnly && applyAudioSwitch(g, err, errn) < 0) { rr = -1; goto out; }
#endif
  if (seg >= 0) {
    if (seg >= r->nseg) { fail(err, errn, "No such segment", 0); rr = -1; goto out; }
    fresh = initOnly || g->nextSeg != seg || !g->oc;
    g->dropHeader = g->mp4Hls && fresh && !initOnly;
    st->fresh = fresh;
    g->prog = 0; target = seg;
    if (fresh && freshStart(g, r->segTs[seg], r->segB48[seg], err, errn) < 0) { rr = -1; goto out; }
    if (fresh) { if (openMux(g, g->mp4Hls ? "mp4" : "mpegts", seg, err, errn) < 0) { rr = g->wfail ? -2 : -1; goto out; } }
    else if (!g->mp4Hls) av_opt_set(g->oc->priv_data, "mpegts_flags", "resend_headers", 0);  /* PAT/PMT open the segment */
  } else {
    int64_t want = av_rescale_q((int64_t)llround(startS * 1000.0), (AVRational){1, 1000}, r->vtb);
    int k = r->nkf > 0 ? floorIdx(r->kf, r->nkf, want) : -1;
    /* Past the end of an incomplete index (MKV without Cues): seek by time; the
     * demuxer reads on to the keyframe at or before `want`. */
    int pastIdx = !r->info.index_complete && (r->nkf < 1 || want > r->kf[r->nkf - 1]);
    int64_t kf = pastIdx ? want : k >= 0 ? r->kf[k] : (r->nkf > 0 ? r->kf[0] : want);
    fresh = 1; g->prog = 1; target = 0;
    st->fresh = 1;
    /* By time, the keyframe the demuxer lands on (at or before `want`) is
     * not known here: every one after the seek counts. */
    g->progKf = pastIdx ? INT64_MIN : kf; g->progStartS = kf * av_q2d(r->vtb);
    g->progB48 = startS <= 0.05 ? UNSET : pastIdx ? GRID_LAZY : llround(g->progStartS * 48000.0);
    if (g->progStartS < 0) g->progStartS = 0;
    if (freshStart(g, kf, g->progB48, err, errn) < 0) { rr = -1; goto out; }
    if (openMux(g, fmt && *fmt ? fmt : "mpegts", -1, err, errn) < 0) { rr = g->wfail ? -2 : -1; goto out; }
  }
  for (;;) {
    if ((stop && *stop) || (r->extCancel && *r->extCancel)) { fail(err, errn, "Stopped", 0); rr = -2; break; }
    if ((rr = emitVideo(g, target, st, err, errn)) < 0) break;
    if ((rr = emitAudio(g, target, st, err, errn)) < 0) break;
    if (initOnly && st->audio_pkts && st->video_pkts && (!r->dv7 || g->sawRpu)) break;
    rollingLog(g, 0);
    int vDone = (g->vq.n > 0 && g->vq.v[0].seg > target) || (g->demuxEof && g->vq.n == 0);
    int aDone = (g->aq.n > 0 && g->aq.v[0].seg > target) || (g->encEof && g->aq.n == 0);
    /* No audio past the boundary although the video is 4 s beyond it: the
     * track ended or has a hole. The segment goes out without it. */
    if (!g->audioEng && vDone && !aDone && !g->prog && seg + 1 < r->nseg && g->lastDemuxV > r->segS[seg + 1] + 4.0) aDone = 1;
    if (vDone && aDone) break;
    if (g->audioEng && !aDone && (rr = readDonor(g, target, err, errn)) < 0) break;
    if (g->audioEng && vDone) continue;
    if (g->demuxEof) {
      if (!g->encEof) { if ((rr = audioEof(g, 1, err, errn)) < 0) break; continue; }
      break;
    }
    rr = av_read_frame(g->ic, g->pk);
    if (rr == AVERROR_EOF) { g->demuxEof = 1; rr = 0; continue; }
    if (rr < 0) {
      if (rr == AVERROR_EXIT || (r->extCancel && *r->extCancel)) { fail(err, errn, "Stopped", 0); rr = -2; }
      else { fail(err, errn, "Container read", rr); rr = -1; }
      break;
    }
    if (g->pk->stream_index == r->vs) rr = videoPacket(g, g->pk, err, errn);
    else if (!g->audioEng && g->pk->stream_index == r->as) rr = audioPacket(g, g->pk, err, errn);
    av_packet_unref(g->pk);
    if (rr < 0) break;
  }
  if (rr >= 0) {
    if (g->mp4Hls) {
      if (fresh && (!st->audio_pkts || !st->video_pkts || (initOnly && r->dv7 && !g->sawRpu))) {
        fail(err, errn, "Incomplete HLS initialization (video, AC-3 or Dolby Vision metadata)", 0);
        rr = -1;
        goto out;
      }
      rr = flushHlsFragment(g, initOnly);
    } else {
      rr = av_interleaved_write_frame(g->oc, NULL);
      if (rr >= 0) rr = av_write_frame(g->oc, NULL);
      if (g->oc->pb) avio_flush(g->oc->pb);
    }
    if (g->wfail) { fail(err, errn, "Client closed", 0); rr = -2; }
    else if (rr < 0) fail(err, errn, "Muxer flush", rr);
    else if (r->webos && !g->bytes) { fail(err, errn, "Empty HLS segment", 0); rr = -1; }
  }
out:
  /* Whatever failed while the player had already given up on this run (its
   * reads were cut by the interrupt, a seek among them) is a stop, not an
   * error: no 500 for a client that is gone, no error in the summary. */
  if (rr == -1 && ((stop && *stop) || atomic_load(&g->interrupted) || (r->extCancel && *r->extCancel))) rr = -2;
  if (rr == -2) fail(err, errn, "Stopped", 0);
  if (rr >= 0 && !initOnly && !g->prog && seg + 1 < r->nseg && (!g->demuxEof || g->audioEng)) {
    g->nextSeg = seg + 1;           /* continuation: muxer and queues stay */
  } else {
    closeMux(g, rr >= 0 && !initOnly);
    g->nextSeg = -1;
  }
  st->bytes_out = g->bytes;
  st->wall_s = now_s(CLOCK_MONOTONIC) - w0;
  st->cpu_s = now_s(CLOCK_THREAD_CPUTIME_ID) - c0;
  g->cpuAcc += st->cpu_s; g->inRun = 0;
  st->audio_cpu_s = g->audioCpu - a0;
  dts_engine_metrics(g->eng, &m1);
  st->range_wait_s = (m1.range_blocked_ns - m0.range_blocked_ns) / 1e9;
  if (g->badAudio) {
    printf("[dts-tpk] audio: %ld corrupt unit(s) skipped by the decoder\n", g->badAudio);
    fflush(stdout);
    g->badAudio = 0;
  }
  if (g->prog || rr < 0) rollingLog(g, 1);
  g->w = NULL; g->wop = NULL;
  return rr < 0 ? rr : 0;
}

#endif
#endif
