/* Samsung DTS converter (#1791): how far the converted AC3 is from the
 * original audio, in samples. Both are decoded to PCM and placed on a 48 kHz
 * line by their own timestamps (the original's DTS/TrueHD track; the
 * converter's MPEG-TS minus the fixed +10 s), then cross-correlated window by
 * window. The audio is white noise, so the correlation has one sharp peak.
 * Positive lag = the converted audio plays LATE. Video packets are compared
 * too. Run through tests/dts_tpk_sincronia.sh.
 *
 * test <url> <local copy> <mode> <arg> [audio ordinal]; prints one line per
 * window and "max <ms> med <ms> n <windows> video <ms>". SYNC_SKIP="t1 t2"
 * (output seconds) leaves out the windows around a step in the source's
 * timestamps, where the converter is still confirming it. */
#include "dts/dts_remux.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>

#define RATE 48000
#define SECS 60
#define N (RATE * SECS)
#define WIN 4096
#define MAXLAG 9600   /* 200 ms */

typedef struct { uint8_t *d; size_t n, cap, pos; } Mem;
typedef struct { float *x; unsigned char *has; double v0; } Line;

static int memRead(void *o, uint8_t *b, int n) {
  Mem *m = o;
  if (m->pos >= m->n) return AVERROR_EOF;
  if ((size_t)n > m->n - m->pos) n = (int)(m->n - m->pos);
  memcpy(b, m->d + m->pos, (size_t)n); m->pos += (size_t)n;
  return n;
}
static int64_t memSeek(void *o, int64_t off, int whence) {
  Mem *m = o;
  if (whence == AVSEEK_SIZE) return (int64_t)m->n;
  whence &= ~AVSEEK_FORCE;
  if (whence == SEEK_CUR) off += (int64_t)m->pos; else if (whence == SEEK_END) off += (int64_t)m->n;
  if (off < 0) return -1;
  m->pos = (size_t)off;
  return off;
}
static int memWrite(void *o, const unsigned char *b, int n) {
  Mem *m = o;
  if (m->n + (size_t)n > m->cap) {
    m->cap = (m->n + (size_t)n) * 2;
    m->d = realloc(m->d, m->cap);
    assert(m->d);
  }
  memcpy(m->d + m->n, b, (size_t)n); m->n += (size_t)n;
  return n;
}

static AVFormatContext *openMem(Mem *m) {
  AVFormatContext *ic = avformat_alloc_context();
  m->pos = 0;
  ic->pb = avio_alloc_context(av_malloc(32768), 32768, 0, m, memRead, NULL, memSeek);
  assert(avformat_open_input(&ic, NULL, NULL, NULL) == 0);
  return ic;
}
static void closeMem(AVFormatContext **ic) {
  AVIOContext *pb = (*ic)->pb;
  avformat_close_input(ic);
  av_freep(&pb->buffer); avio_context_free(&pb);
}

/* Decodes the `ord`-th audio track of the container into `l` (first channel),
 * and notes the video's first pts. `off` is subtracted from every timestamp.
 * The original is placed by its first timestamp plus samples counted, moving to
 * the container's timestamp only when it is more than 5 ms away (a real hole);
 * the converted stream is placed packet by packet, as a player would. */
static void decode(Mem *m, int ord, double off, int counted, Line *l) {
  AVFormatContext *ic = openMem(m);
  int as = -1, vs = 0;
  AVPacket *p = av_packet_alloc();
  AVFrame *f = av_frame_alloc();
  AVCodecContext *dec = NULL;
  SwrContext *swr = NULL;
  int64_t next = INT64_MIN;
  for (int eof = 0; !eof;) {
    if (av_read_frame(ic, p) < 0) eof = 1;
    if (!eof) {
      AVStream *s = ic->streams[p->stream_index];
      if (s->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
        double t = p->pts * av_q2d(s->time_base) - off;
        if (!vs++ || t < l->v0) l->v0 = t;
        av_packet_unref(p); continue;
      }
      if (as < 0) {
        int k = 0;
        for (unsigned i = 0; i < ic->nb_streams; i++)
          if (ic->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO && k++ == ord) { as = (int)i; break; }
      }
      if (p->stream_index != as) { av_packet_unref(p); continue; }
      if (!dec) {
        const AVCodec *c = avcodec_find_decoder(s->codecpar->codec_id);
        dec = avcodec_alloc_context3(c);
        avcodec_parameters_to_context(dec, s->codecpar);
        dec->pkt_timebase = s->time_base;
        if (s->codecpar->codec_id == AV_CODEC_ID_DTS) av_opt_set_int(dec->priv_data, "core_only", 1, 0);
        assert(avcodec_open2(dec, c, NULL) == 0);
      }
    }
    if (!dec) continue;
    avcodec_send_packet(dec, eof ? NULL : p);
    av_packet_unref(p);
    while (avcodec_receive_frame(dec, f) == 0) {
      if (!swr) {
        AVChannelLayout mono = f->ch_layout;
        assert(swr_alloc_set_opts2(&swr, &mono, AV_SAMPLE_FMT_FLTP, RATE, &f->ch_layout, f->format, f->sample_rate, 0, NULL) == 0);
        assert(swr_init(swr) == 0);
      }
      float pl[8][16384];
      uint8_t *out[8];
      for (int c = 0; c < 8; c++) out[c] = (uint8_t *)pl[c];
      int64_t delay = swr_get_delay(swr, RATE);
      int n = swr_convert(swr, out, 16384, (const uint8_t **)f->extended_data, f->nb_samples);
      int64_t ts = f->best_effort_timestamp;
      int64_t at = next;
      if (ts != AV_NOPTS_VALUE) {
        int64_t stamped = llround((ts * av_q2d(dec->pkt_timebase) - off) * RATE) - delay;
        if (!counted || next == INT64_MIN || llabs(stamped - next) > RATE / 200) at = stamped;
      }
      if (at != INT64_MIN) {
        for (int i = 0; i < n; i++)
          if (at + i >= 0 && at + i < N) { l->x[at + i] = pl[0][i]; l->has[at + i] = 1; }
        next = at + n;
      }
      av_frame_unref(f);
    }
  }
  swr_free(&swr); avcodec_free_context(&dec); av_frame_free(&f); av_packet_free(&p);
  closeMem(&ic);
}

static int cmpD(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }

static void compare(const Line *ref, const Line *out) {
  double all[SECS * 4];
  int n = 0;
  double worst = 0;
  /* Four windows per second, wherever both lines have audio. */
  for (int64_t at = MAXLAG; at + WIN + MAXLAG < N; at += RATE / 4) {
    int full = 1;
    double eo = 0;
    for (int i = 0; i < WIN; i++) { full &= out->has[at + i]; eo += (double)out->x[at + i] * out->x[at + i]; }
    for (int i = -MAXLAG; full && i < WIN + MAXLAG; i++) full &= ref->has[at + i];
    if (!full || eo / WIN < 1e-4) continue;
    int skip = 0;
    for (const char *q = getenv("SYNC_SKIP"); q && *q;) {
      char *end;
      double h = strtod(q, &end), t = (double)at / RATE;
      if (end == q) break;
      if (t > h - 0.1 && t < h + 0.2) skip = 1;
      q = end;
    }
    if (skip) continue;
    double best = -2;
    int lag = 0;
    for (int d = -MAXLAG; d <= MAXLAG; d++) {
      double s = 0, er = 0;
      for (int i = 0; i < WIN; i += 2) {
        double r = ref->x[at + i - d];
        s += r * out->x[at + i]; er += r * r;
      }
      double c = er > 0 ? s / sqrt(er) : -2;
      if (c > best) { best = c; lag = d; }
    }
    double s = 0, er = 0;
    eo = 0;
    for (int i = 0; i < WIN; i++) {
      double r = ref->x[at + i - lag], o = out->x[at + i];
      s += r * o; er += r * r; eo += o * o;
    }
    double c = s / sqrt(er * eo);
    if (c < 0.6) continue;   /* no match in this window (silence pad, cut) */
    double ms = lag * 1000.0 / RATE;
    printf("at %6.2f s lag %+6d samples %+8.2f ms corr %.3f\n", (double)at / RATE, lag, ms, c);
    all[n++] = ms;
    if (fabs(ms) > fabs(worst)) worst = ms;
  }
  qsort(all, (size_t)n, sizeof *all, cmpD);
  printf("max %+.2f med %+.2f n %d video %+.2f\n", worst, n ? all[n / 2] : 0.0, n, (out->v0 - ref->v0) * 1000.0);
}

static void run(DtsRemuxGen *g, int seg, double start, Mem *out) {
  char err[160] = "";
  int rr = dts_remux_gen_run(g, seg, start, "mpegts", memWrite, out, NULL, NULL, err, sizeof err);
  if (rr) { fprintf(stderr, "run: %s\n", err); exit(1); }
}

int main(int argc, char **argv) {
  assert(argc >= 4);
  av_log_set_level(AV_LOG_ERROR);
  const char *url = argv[1], *mode = argv[3];
  int ord = argc > 5 ? atoi(argv[5]) : 0;
  Mem src = {0}, out = {0};
  FILE *fp = fopen(argv[2], "rb");
  assert(fp);
  unsigned char b[65536];
  size_t got;
  while ((got = fread(b, 1, sizeof b, fp)) > 0) memWrite(&src, b, (int)got);
  fclose(fp);

  char err[160] = "";
  DtsRemux *r = dts_remux_open(url, "", ord, 0, 2.0, NULL, err, sizeof err);
  if (!r) { fprintf(stderr, "open: %s\n", err); return 1; }
  DtsRemuxGen *g = dts_remux_gen_new(r, err, sizeof err);
  if (!g) { fprintf(stderr, "gen: %s\n", err); return 1; }
  const DtsRemuxInfo *in = dts_remux_info(r);
  if (!strcmp(mode, "hls")) {          /* segments from `first` to the end, continuing */
    for (int k = argc > 4 ? atoi(argv[4]) : 0; k < in->n_segments; k++) run(g, k, 0, &out);
  } else if (!strcmp(mode, "jump")) {  /* player seeks: 0-1, then `to`.., then back */
    int to = atoi(argv[4]);
    run(g, 0, 0, &out); run(g, 1, 0, &out);
    out.n = 0;                          /* keep only what follows the seek */
    for (int k = to; k < in->n_segments; k++) run(g, k, 0, &out);
  } else if (!strcmp(mode, "prog")) {  /* continuous TS from `start` seconds */
    run(g, -1, atof(argv[4]), &out);
  } else return 2;

  Line a = {calloc(N, sizeof(float)), calloc(N, 1), 0}, c = {calloc(N, sizeof(float)), calloc(N, 1), 0};
  decode(&src, ord, 0, 1, &a);
  decode(&out, 0, DTS_REMUX_TS_OFFSET_S, 0, &c);
  /* The video the output starts with, against the same picture of the source. */
  AVFormatContext *ic = openMem(&src);
  AVPacket *p = av_packet_alloc();
  double first = c.v0, nearest = 1e9;
  while (av_read_frame(ic, p) >= 0) {
    AVStream *s = ic->streams[p->stream_index];
    double t = p->pts * av_q2d(s->time_base);
    if (s->codecpar->codec_type == AVMEDIA_TYPE_VIDEO && fabs(t - first) < fabs(nearest - first)) nearest = t;
    av_packet_unref(p);
  }
  a.v0 = nearest;
  compare(&a, &c);
  av_packet_free(&p);
  closeMem(&ic);
  free(a.x); free(a.has); free(c.x); free(c.has); free(src.d); free(out.d);
  dts_remux_gen_free(g);
  dts_remux_close(r);
  return 0;
}
