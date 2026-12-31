/* End-to-end integration test of PR #948 DV/DTS audio selection + playback.
 * Compiles REAL webOS src/video.c together with REAL src/dts/dts_playback.c;
 * fakes only the FFmpeg/pipeline/overlay/LS2 boundary. */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <SDL2/SDL.h>
#include "video.h"
#include "dts/dts_audio_codec.h"
#include "dts/dts_engine.h"
#include "dts/dts_overlay.h"
#include "dts/dts_pipeline.h"
#include "dts/dts_playback.h"
#include "mkv.h"
#include "capmkv.h"
#include "faixasmkv.h"
#include "ajustes.h"

/* Configurable app/settings test harness state. */
static int test_dts_original = 0;
static int test_dts_ac3_out = 1;   /* 1 => AC3 5.1 output; 0 => AAC Stereo output */
static int test_dts_off = 0;
static int test_dv_mkv = 1;
static int test_dv_audio = 0;
static int test_dv7 = 0;

/* Configurable fake demuxer/engine container and counters. */
static pthread_mutex_t eng_mu = PTHREAD_MUTEX_INITIALIZER;
static DtsTrack eng_tracks[8];
static int eng_ntracks;
static int eng_dv, eng_truehd, eng_dts_off, eng_fixed, eng_ac3_pref;
static int eng_opens, eng_audio_swaps, eng_last_stream;
static int eng_fail_once;
static int pipe_loads, pipe_audio_stream, pipe_channels, pipe_dovi_profile;
static char pipe_audio_codec[16], pipe_hdr[32];

struct DtsEngine {
  DtsMediaInfo info;
  atomic_int cancelled, interrupted;
  int dv, truehd, fixed_audio, dts_off, ac3_out;
  unsigned char pkt[16];
  int serial;
  double base;
};

struct DtsPipeline {
  void (*event)(void *, const char *);
  void *user;
  int loaded, completed, running;
};

static void nap_ms(int ms) {
  struct timespec t = {ms / 1000, (ms % 1000) * 1000000L};
  nanosleep(&t, NULL);
}

int dts_engine_available(void) { return 1; }
void dts_engine_set_ac3(int on) { pthread_mutex_lock(&eng_mu); eng_ac3_pref = !!on; pthread_mutex_unlock(&eng_mu); }
void dts_engine_set_external_dts_off(int on) { (void)on; }
void dts_engine_set_normalize(int on) { (void)on; }
void dts_engine_set_ahead_mib(int mib) { (void)mib; }
void dts_engine_set_http_workers(int n) { (void)n; }
void dts_engine_set_source_workers(int n) { (void)n; }
void dts_engine_set_hdr10p_strip(int on) { (void)on; }
void dts_engine_set_lang_match(int (*match)(const char *, const char *)) { (void)match; }

DtsEngine *dts_engine_create(void) { return calloc(1, sizeof(DtsEngine)); }
void dts_engine_dv(DtsEngine *e, int on) { e->dv = !!on; }
void dts_engine_allow_p7(DtsEngine *e, int on) { (void)e; (void)on; }
void dts_engine_mp4_test(DtsEngine *e, int on) { (void)e; (void)on; }
void dts_engine_p7_mapping(DtsEngine *e, int on) { (void)e; (void)on; }
void dts_engine_audio_route(DtsEngine *e, int truehd, int fixed, int dts_off) {
  e->truehd = !!truehd;
  e->fixed_audio = fixed;
  e->dts_off = dts_off;
  pthread_mutex_lock(&eng_mu);
  eng_dv = e->dv;
  eng_truehd = e->truehd;
  eng_fixed = e->fixed_audio;
  eng_dts_off = e->dts_off;
  pthread_mutex_unlock(&eng_mu);
}

static void eng_apply_audio(DtsEngine *e, int stream) {
  const DtsTrack *chosen = NULL;
  for (int i = 0; i < e->info.n_tracks; i++) {
    if (e->info.tracks[i].kind == DTS_AUDIO && e->info.tracks[i].stream_index == stream) {
      chosen = &e->info.tracks[i];
      break;
    }
  }
  assert(chosen != NULL);
  e->info.audio_stream = chosen->stream_index;
  e->info.channels = chosen->channels > 0 ? chosen->channels : 6;
  e->info.sample_rate = 48000;
  int is_dts = !strcmp(chosen->codec, "dts");
  int is_thd = !strcmp(chosen->codec, "truehd");
  int dts_native = is_dts && e->dv && e->dts_off == NV_DTS_ROUTE_NATIVE && !e->fixed_audio;
  if ((!is_dts || dts_native) && !is_thd && !e->fixed_audio) {
    snprintf(e->info.audio_codec, sizeof e->info.audio_codec, "%.15s", chosen->codec);
  } else {
    snprintf(e->info.audio_codec, sizeof e->info.audio_codec, "%s", e->ac3_out ? "ac3" : "aac");
  }
}

int dts_engine_open(DtsEngine *e, const char *url, const char *headers, int stream, int core, double target) {
  (void)url; (void)headers; (void)core;
  pthread_mutex_lock(&eng_mu);
  eng_opens++;
  int ac3_out = eng_ac3_pref;
  int n = eng_ntracks;
  DtsTrack local[8];
  memcpy(local, eng_tracks, (size_t)n * sizeof local[0]);
  pthread_mutex_unlock(&eng_mu);
  if (eng_fail_once) { eng_fail_once = 0; return -1; }
  memset(&e->info, 0, sizeof e->info);
  e->ac3_out = ac3_out;
  strcpy(e->info.video_codec, "hevc");
  if (e->dv) {
    strcpy(e->info.hdr, "DolbyVision");
    e->info.dovi_profile = 8;
    e->info.dovi_bl_present = 1;
    e->info.dovi_rpu_present = 1;
  }
  e->info.width = 1920; e->info.height = 1080;
  e->info.n_tracks = n;
  int def_audio = -1;
  for (int i = 0; i < n; i++) {
    e->info.tracks[i] = local[i];
    if (local[i].kind == DTS_AUDIO && def_audio < 0) def_audio = local[i].stream_index;
  }
  int picked = stream >= 0 ? stream : def_audio;
  eng_apply_audio(e, picked);
  pthread_mutex_lock(&eng_mu);
  eng_last_stream = e->info.audio_stream;
  pthread_mutex_unlock(&eng_mu);
  e->base = target;
  e->serial = 0;
  return 0;
}

const DtsMediaInfo *dts_engine_info(DtsEngine *e) { return &e->info; }

int dts_engine_audio(DtsEngine *e, int stream, int core, double target) {
  (void)core;
  if (!nv_dts_audio_feeds(e->info.tracks[0].codec, 0, 0, 0) && stream < 0) return -1;
  const DtsTrack *chosen = NULL;
  for (int i = 0; i < e->info.n_tracks; i++) {
    if (e->info.tracks[i].stream_index == stream) { chosen = &e->info.tracks[i]; break; }
  }
  if (!chosen || !nv_dts_audio_feeds(chosen->codec, e->dv, e->truehd, e->dts_off)) return -1;
  eng_apply_audio(e, stream);
  pthread_mutex_lock(&eng_mu);
  eng_audio_swaps++;
  eng_last_stream = stream;
  pthread_mutex_unlock(&eng_mu);
  e->base = target;
  e->serial = 0;
  return 0;
}

int dts_engine_next(DtsEngine *e, DtsFrame *f) {
  if (atomic_load(&e->cancelled)) return -1;
  nap_ms(1);
  e->serial++;
  e->pkt[0] = (unsigned char)e->serial;
  *f = (DtsFrame){
    .kind = (e->serial % 2) ? DTS_AUDIO : DTS_VIDEO,
    .stream_index = (e->serial % 2) ? e->info.audio_stream : 0,
    .data = e->pkt,
    .size = 4,
    .pts_ns = (int64_t)(e->base * 1e9) + (int64_t)e->serial * 100000000LL
  };
  return 1;
}

int dts_engine_seek(DtsEngine *e, double target) { e->base = target; e->serial = 0; return 0; }
void dts_engine_cancel(DtsEngine *e) { atomic_store(&e->cancelled, 1); }
void dts_engine_interrupt(DtsEngine *e, int on) { atomic_store(&e->interrupted, on); }
void dts_engine_destroy(DtsEngine *e) { free(e); }
const char *dts_engine_error(DtsEngine *e) { (void)e; return "engine fixture error"; }
int dts_engine_has_core(DtsEngine *e) { (void)e; return 0; }
void dts_engine_buffer_info(DtsEngine *e, DtsBufferInfo *out) {
  (void)e;
  *out = (DtsBufferInfo){.ready_bytes = 4 * 1048576LL, .capacity_bytes = 32 * 1048576LL,
                         .position = 0, .total = 64 * 1048576LL, .contiguous_bytes = 4 * 1048576LL};
}
const void *dts_engine_subtitle_parameters(DtsEngine *e, int stream) { (void)e; (void)stream; return NULL; }
static char extUrlSeen[512];
void dts_engine_external_audio(DtsEngine *e, const char *u, const char *h, const char *l, int o) {
  (void)e; (void)h; (void)l; (void)o;
  snprintf(extUrlSeen, sizeof extUrlSeen, "%s", u ? u : "");
}
void dts_engine_external_audio_only(DtsEngine *e, int on) { (void)e; (void)on; }
void dts_engine_external_automatch(DtsEngine *e, int on) { (void)e; (void)on; }
void dts_engine_external_follow(DtsEngine *e, int on) { (void)e; (void)on; }
int dts_engine_external_follow_poll(DtsEngine *e, int *s, int *ms) { (void)e; (void)s; (void)ms; return 0; }
int dts_engine_external_match_arm(DtsEngine *e) { (void)e; return 0; }
int dts_engine_external_match_poll(DtsEngine *e, DtsMatchInfo *o) { (void)e; (void)o; return 0; }
void dts_engine_external_mismatch(DtsEngine *e, int *c, int *s) { (void)e; if (c) *c = 0; if (s) *s = 0; }
void dts_engine_external_offset(DtsEngine *e, int o) { (void)e; (void)o; }
int dts_engine_external_replace(DtsEngine *e, const char *u, const char *h, const char *l, int o, int t, int a, double p) {
  (void)e; (void)u; (void)h; (void)l; (void)o; (void)t; (void)a; (void)p; return -1;
}
int dts_engine_external_shift(DtsEngine *e, int o) { (void)e; (void)o; return 0; }
void dts_engine_external_speed(DtsEngine *e, int p) { (void)e; (void)p; }
void dts_engine_external_track(DtsEngine *e, int s) { (void)e; (void)s; }
void dts_engine_external_track_hint(DtsEngine *e, int s, const char *l, const char *c, int ch, const char *t) {
  (void)e; (void)s; (void)l; (void)c; (void)ch; (void)t;
}
int dts_engine_prefetch(DtsEngine *e, double s) { (void)e; (void)s; return 0; }
void dts_engine_prefetch_tidy(DtsEngine *e) { (void)e; }
void dts_engine_reconnect(DtsEngine *e) { (void)e; }
int dts_engine_probe_audio_cancelled(const char *u, const char *h, DtsTrack *o, int m, const int *c) {
  (void)u; (void)h; (void)o; (void)m; (void)c; return 0;
}

typedef struct DtsSubtitles { int unused; } DtsSubtitles;
DtsSubtitles *dts_subtitles_create(const void *p) { (void)p; return NULL; }
int dts_subtitles_decode(DtsSubtitles *s, const DtsFrame *f, DtsSubtitle *o) { (void)s; (void)f; (void)o; return 0; }
void dts_subtitles_flush(DtsSubtitles *s) { (void)s; }
void dts_subtitles_destroy(DtsSubtitles *s) { (void)s; }

int dts_pipeline_available(int major) { (void)major; return 1; }
int dts_pipeline_resume_requires_reload(void) { return 0; }
DtsPipeline *dts_pipeline_create(const char *a, const char *w, int m, void (*cb)(void *, const char *), void *u) {
  (void)a; (void)w; (void)m;
  DtsPipeline *p = calloc(1, sizeof *p);
  p->event = cb; p->user = u;
  return p;
}
int dts_pipeline_load(DtsPipeline *p, const DtsMediaInfo *m, double t) {
  (void)t;
  if (p->loaded) return 0;
  pthread_mutex_lock(&eng_mu);
  pipe_loads++;
  if (m) {
    pipe_audio_stream = m->audio_stream;
    pipe_channels = m->channels;
    pipe_dovi_profile = m->dovi_profile;
    snprintf(pipe_audio_codec, sizeof pipe_audio_codec, "%s", m->audio_codec);
    snprintf(pipe_hdr, sizeof pipe_hdr, "%s", m->hdr);
  }
  pthread_mutex_unlock(&eng_mu);
  p->loaded = 1;
  return 1;
}
int dts_pipeline_feed(DtsPipeline *p, const DtsFrame *f) {
  (void)f;
  if (!p->completed) {
    p->completed = 1;
    p->event(p->user, "{\"loadCompleted\":{}}");
    p->event(p->user, "{\"videoInfo\":{\"width\":1920,\"height\":1080}}");
  }
  return 1;
}
int dts_pipeline_play(DtsPipeline *p) {
  p->running = 1;
  if (!p->completed) {
    p->completed = 1;
    p->event(p->user, "{\"loadCompleted\":{}}");
  }
  p->event(p->user, "{\"videoInfo\":{\"width\":1920,\"height\":1080}}");
  p->event(p->user, "{\"playing\":{}}");
  return 1;
}
int dts_pipeline_pause(DtsPipeline *p) { p->running = 0; return 1; }
int dts_pipeline_flush(DtsPipeline *p, double t) { (void)t; p->running = 0; return 1; }
int dts_pipeline_eos(DtsPipeline *p) { (void)p; return 1; }
int dts_pipeline_volume(DtsPipeline *p, int pct) { (void)p; (void)pct; return 1; }
void dts_pipeline_destroy(DtsPipeline *p) { free(p); }
const char *dts_pipeline_media_id(DtsPipeline *p) { (void)p; return "fixture-media-id"; }
const char *dts_pipeline_error(DtsPipeline *p) { (void)p; return "pipeline fixture error"; }

int dts_overlay_draw(DtsPlayback *p, double t, float x, float y, float w, float h, int vw, int vh, float a) {
  (void)p; (void)t; (void)x; (void)y; (void)w; (void)h; (void)vw; (void)vh; (void)a; return 0;
}

/* App stubs required by src/video.c (unrelated subsystems). */
int ajustes_audio_normalizar(void) { return 0; }
int ajustes_hdr10p_strip(void) { return 0; }
int ajustes_audio_externo_auto(void) { return 0; }
int ajustes_audio_externo_seguir(void) { return 0; }
int ajustes_buffer_preset(void) { return 0; }
int ajustes_buffer_conversion_connections(void) { return 1; }
int ajustes_buffer_native_connections(void) { return 1; }
int ajustes_dts_ac3(void) { return test_dts_ac3_out; }
int ajustes_dts_desligado(void) { return test_dts_off; }
int ajustes_dts_original(void) { return test_dts_original; }
int ajustes_dv_mkv(void) { return test_dv_mkv; }
int ajustes_dv7(void) { return test_dv7; }
int ajustes_dv7_mapping(void) { return 0; }
int ajustes_dv_audio(void) { return test_dv_audio; }
int ajustes_farol_hdr_off_ativo(void) { return 0; }
int modonoite_nivel(void) { return 0; }
int trailer_preview_home(void) { return 0; }
int video_taxa_efetiva(void) { return 1000; }
unsigned capmkv_geracao(void) { return 0; }
long memlog_livre_mb(void) { return -1; }
int moviebuffer_url(const char *s, const char *h, int m, char *o, size_t n) {
  (void)s; (void)h; (void)m; (void)o; (void)n; return 0;
}
int moviebuffer_url_inicio(const char *s, const char *h, int m, char *o, size_t n, int direct) {
  (void)direct; return moviebuffer_url(s,h,m,o,n);
}
void moviebuffer_stop(void) {}
const char *rede_url_publica(const char *u, char *d, unsigned t) { (void)d; (void)t; return u; }
void vel_log(int c, const char *e) { (void)c; (void)e; }
void legenda_carregar(const char *u) { (void)u; }
void capmkv_aplicar(const MkvCap *c, int n) { (void)c; (void)n; }
int faixasmkv_acrescentar_imagem(VideoFaixa *l, int nl, int m, const MkvFaixa *f, int n) {
  (void)l; (void)m; (void)f; (void)n; return nl;
}
int faixasmkv_acrescentar_texto(VideoFaixa *l, int nl, int m, const MkvFaixa *f, int n) {
  (void)l; (void)m; (void)f; (void)n; return nl;
}
int faixasmkv_idiomas_coerentes(const VideoFaixa *l, int nl, const MkvFaixa *f, const int *idx) {
  (void)l; (void)nl; (void)f; (void)idx; return 0;
}
int faixasmkv_legendas_por_idioma(const VideoFaixa *l, int nl, const MkvFaixa *f, int n, int *m) {
  (void)l; (void)nl; (void)f; (void)n; (void)m; return 0;
}
int mkv_capitulos_alem(const char *u, const unsigned char *b, long bn, MkvCap *c, int mc, int *st) {
  (void)u; (void)b; (void)bn; (void)c; (void)mc; (void)st; return 0;
}
int mkv_casar_legendas(const MkvFaixa *f, int n, const int *tv, int ntv, int *idx) {
  (void)f; (void)n; (void)tv; (void)ntv; (void)idx; return 0;
}
int mkv_contentor_definitivo(int c) { (void)c; return 0; }
const char *mkv_contentor_nome(int c) { (void)c; return ""; }
double mkv_creditos_nomeados(const MkvCap *c, int n) { (void)c; (void)n; return 0; }
double mkv_creditos_ultimo(const MkvCap *c, int n) { (void)c; (void)n; return 0; }
const MkvDiag *mkv_diag(void) { return NULL; }
int mkv_faixas_do_trecho(const unsigned char *b, long n, MkvFaixa *s, int m, MkvCap *c, int mc, int *nc) {
  (void)b; (void)n; (void)s; (void)m; (void)c; (void)mc; (void)nc; return 0;
}
int mkv_faixas_e_caps(const char *u, MkvFaixa *s, int m, MkvCap *c, int mc, int *nc) {
  (void)u; (void)s; (void)m; (void)c; (void)mc; (void)nc; return 0;
}
int mkv_rpu_alem(const char *u, int nt, long t) { (void)u; (void)nt; (void)t; return 0; }
int mkv_tracks_alem(const char *u, MkvFaixa *s, int m, int *st) {
  (void)u; (void)s; (void)m; (void)st; return 0;
}
int mkv_ultimo_contentor(void) { return 0; }
void mkvass_aceitar_imagem(int sim) { (void)sim; }
int mkvass_cabecalho(const char *u, unsigned char **b, long *n) { (void)u; (void)b; (void)n; return 0; }
int esmaecer_segura_protetor_tv(void) { return 0; }
void esmaecer_protetor_publicador(void (*p)(void)) { (void)p; }
void marco(const char *name) { (void)name; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 1; }
const char *i18n(const char *s) { return s ? s : ""; }

#include "../src/video.c"
#include "video_servicos_webos.h"

// The LG donor (doador_webos.c, doadorleg.c): no other version opens here.
void doaw_fontes_abertas(void *m, void *d, int hls) { (void)m; (void)d; (void)hls; }
unsigned doaw_geracao(void) { return 0; }
void doaw_limpar(void) {}
int doaw_ms(double k, double d, int *ms) { (void)k; (void)d; (void)ms; return 0; }
int doaw_faixa_si(const char *l, const char *c, int ch) { (void)l; (void)c; (void)ch; return -1; }
void dts_engine_set_external_open_hook(void (*fn)(void *, void *, int)) { (void)fn; }
void doadorleg_iniciar(double pos) { (void)pos; }
void doadorleg_cancelar(void) {}
int doadorleg_resultado(double *k, double *d, double *c, char *m, size_t n) { (void)k; (void)d; (void)c; (void)m; (void)n; return 0; }
int doadorleg_mapa_resultado(DoaMapa *o, char *m, size_t n) { (void)o; (void)m; (void)n; return 0; }

static int fake_call(LSHandle *h, const char *uri, const char *payload, Filtro cb,
                     void *ctx, unsigned long *tok, void *err) {
  (void)h; (void)uri; (void)payload; (void)cb; (void)ctx; (void)tok; (void)err;
  return 1;
}
static const char *fake_payload(LSMessage *m) { return (const char *)m; }

typedef struct { const char *codec, *idioma, *nome; const char *eng_codec; int ch; int dts_kind; } FixTrack;

static void setup_fixture(int edid, int orig, int ac3_out,
                          const FixTrack *mkv, int nm,
                          const FixTrack *tv, int nt, int tv_atual) {
  if (dtsSessao) { dts_playback_close(dtsSessao); dtsSessao = NULL; }
  pthread_mutex_lock(&eng_mu);
  eng_opens = 0; eng_audio_swaps = 0; eng_last_stream = -1;
  eng_dv = 0; eng_truehd = 0; eng_dts_off = 0; eng_fixed = 0;
  pipe_loads = 0; pipe_audio_stream = -1; pipe_channels = 0; pipe_dovi_profile = 0;
  pipe_audio_codec[0] = 0; pipe_hdr[0] = 0;
  extUrlSeen[0] = 0;
  eng_ntracks = 1 + nm;
  memset(eng_tracks, 0, sizeof eng_tracks);
  eng_tracks[0] = (DtsTrack){.stream_index = 0, .kind = DTS_VIDEO};
  for (int i = 0; i < nm; i++) {
    eng_tracks[1 + i] = (DtsTrack){
      .stream_index = 10 + i, .kind = DTS_AUDIO, .channels = mkv[i].ch
    };
    snprintf(eng_tracks[1 + i].codec, sizeof eng_tracks[1 + i].codec, "%s", mkv[i].eng_codec);
    snprintf(eng_tracks[1 + i].language, sizeof eng_tracks[1 + i].language, "%s", mkv[i].idioma);
  }
  pthread_mutex_unlock(&eng_mu);

  test_dts_original = orig;
  test_dts_ac3_out = ac3_out;
  test_dts_off = 0;
  test_dv_mkv = 1;
  test_dv_audio = 0;
  test_dv7 = 0;

  lsCall = fake_call;
  lsPayload = fake_payload;
  bus = (LSHandle *)(uintptr_t)1;
  sessao = 77;
  snprintf(expWin, sizeof expWin, "webos6-window");
  __atomic_store_n(&edidDts, edid, __ATOMIC_RELEASE);

  dtsTentou = 0; dtsModoDv = 0; dtsEstado = 0; dtsSaida[0] = 0;
  dtsNativePending = 0; dtsRotaOff = 0; dtsRotaTruehd = 0;
  dvAudioMkvOrd = -1; dvTruehd = 0; dvAudioDe[0] = 0;
  dvMemOrd = -1; dvSegurar = 0; dvNao = 0;
  ligado = pronto = tocando = 1; modoLoad = 0; falhou = 0;
  pausaPedida = 0; pausaConfirmada = 0; recarregarPausa = -1;
  posSeg = 12.0; dvEntradaSeg = 12.0; posAoCarregar = 0.0; seekEm = seekEnvEm = seekRetryEm = 0;
  snprintf(midia, sizeof midia, "fixture-hdr10");
  snprintf(urlAtual, sizeof urlAtual, "http://fixture/movie.dv.mkv");
  dvHabilitado = 1; dvSondado = 1;
  dvMkvPerfil = 8; dvMkvBl = 1; dvMkvRpu = 1; dvMkvEl = 0;

  for (int i = 0; i < nm; i++) {
    snprintf(dvAudioCodec[i], sizeof dvAudioCodec[0], "%s", mkv[i].codec);
    snprintf(dvAudioIdioma[i], sizeof dvAudioIdioma[0], "%s", mkv[i].idioma);
    snprintf(dvAudioNome[i], sizeof dvAudioNome[0], "%s", mkv[i].nome);
    dvAudioCanais[i] = mkv[i].ch;
    dvAudioDtsKind[i] = dvAudioDtsKindExato[i] = mkv[i].dts_kind;
  }
  dvAudios = nm;

  memset(faixaAudio, 0, sizeof faixaAudio);
  for (int i = 0; i < nt; i++) {
    snprintf(faixaAudio[i].idioma, sizeof faixaAudio[i].idioma, "%s", tv[i].idioma);
    snprintf(faixaAudio[i].codec, sizeof faixaAudio[i].codec, "%s", tv[i].codec);
    faixaAudio[i].canais = tv[i].ch;
    faixaAudio[i].stream_index = faixaAudio[i].stream_id = -1;
    faixaAudio[i].numero = i;
  }
  nAudio = nt;
  audioAtual = tv_atual;
}

static void pump_until_ready(int expect_stream) {
  int ok = 0;
  for (int i = 0; i < 400; i++) {
    video_bombear();
    if (dtsSessao) {
      DtsPlaybackStatus st;
      dts_playback_status(dtsSessao, &st);
      if (st.failed) {
        fprintf(stderr, "unexpected playback failure: %s\n", st.error);
        abort();
      }
      if (st.prepared && st.native_loaded && st.info.audio_stream == expect_stream && pronto) {
        ok = 1;
        break;
      }
    }
    nap_ms(5);
  }
  assert(ok);
}

static void pump_until_failed(void) {
  int failed = 0;
  for (int i = 0; i < 400; i++) {
    if (dtsSessao) {
      DtsPlaybackStatus st;
      dts_playback_status(dtsSessao, &st);
      if (st.failed) { failed = 1; break; }
    }
    nap_ms(5);
  }
  assert(failed);
}

int main(void) {
  /* 1. Poke fixture: EDID DTS+, Converter, TV en/dts, MKV en A_DTS/LOSSLESS + eng A_AC3.
   * Selection maps generic "dts" -> ordinal 0 (A_DTS/LOSSLESS), picks AC-3 ordinal 1,
   * playback opens stream 11 ("ac3" passthrough, zero DTS conversion at startup),
   * and manual switch to DTS inside active DV converts cleanly. */
  {
    const FixTrack mkv[] = {
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA 5.1", "dts", 6},
      {"A_AC3", "eng", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv[] = {{"dts", "en", "DTS 5.1", "dts", 6}};
    setup_fixture(1, 0, 1, mkv, 2, tv, 1, 0);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvAudioMkvOrd == 1);
    assert(!strcmp(dvAudioDe, "A_DTS/LOSSLESS"));
    pump_until_ready(11);
    assert(dtsEstado == 0 && !strcmp(video_dts_saida(), ""));
    assert(eng_last_stream == 11 && eng_opens == 1);

    /* Manual selection of DTS inside active DV converts to AC3 5.1 (not Native). */
    assert(nAudio == 2);
    video_escolher_audio(0);
    pump_until_ready(10);
    assert(dtsEstado == VIDEO_DTS_CONVERTIDO);
    assert(!strcmp(video_dts_saida(), "DTS \xe2\x86\x92 AC3 5.1"));
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 1 (Poke A_DTS/LOSSLESS + A_AC3 + manual DV DTS switch) ok");
  }

  /* 2. Control: changing only A_DTS/LOSSLESS -> A_DTS behaves identically. */
  {
    const FixTrack mkv[] = {
      {"A_DTS", "en", "DTS 5.1", "dts", 6},
      {"A_AC3", "eng", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv[] = {{"dts", "en", "DTS 5.1", "dts", 6}};
    setup_fixture(1, 0, 1, mkv, 2, tv, 1, 0);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvAudioMkvOrd == 1);
    pump_until_ready(11);
    assert(dtsEstado == 0 && !strcmp(video_dts_saida(), ""));
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 2 (control A_DTS) ok");
  }

  /* 3. Without compatible AC-3 alternative: no worker started, TV keeps native DTS. */
  {
    const FixTrack mkv_only_dts[] = {
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA 5.1", "dts", 6},
    };
    const FixTrack tv[] = {{"dts", "en", "DTS 5.1", "dts", 6}};
    setup_fixture(1, 0, 1, mkv_only_dts, 1, tv, 1, 0);
    video_bombear();
    assert(dtsSessao == NULL && dvHabilitado == 0 && dvNao == VIDEO_DV_NAO_AUDIO && eng_opens == 0);

    const FixTrack mkv_diff_lang[] = {
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA 5.1", "dts", 6},
      {"A_AC3", "por", "DD 5.1", "ac3", 6},
    };
    setup_fixture(1, 0, 1, mkv_diff_lang, 2, tv, 1, 0);
    video_bombear();
    assert(dtsSessao == NULL && dvHabilitado == 0 && dvNao == VIDEO_DV_NAO_AUDIO && eng_opens == 0);
    puts("dvaudio_dts_dv_lg: case 3 (no compatible AC-3 keeps native DTS) ok");
  }

  /* 4. Multiple/ambiguous tracks: never switches ambiguously to AC-3 nor converts DTS. */
  {
    /* 4a: TV [en/dts], MKV [en A_DTS/LOSSLESS, eng A_DTS, eng A_AC3]. */
    const FixTrack mkv_multi_dts[] = {
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA", "dts", 6},
      {"A_DTS", "eng", "DTS Commentary", "dts", 6},
      {"A_AC3", "eng", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_dts[] = {{"dts", "en", "DTS", "dts", 6}};
    setup_fixture(1, 0, 1, mkv_multi_dts, 3, tv_dts, 1, 0);
    video_bombear();
    assert(dtsSessao == NULL && dvAudioMkvOrd == -1 && dvHabilitado == 0 && dvNao == VIDEO_DV_NAO_AUDIO);
    assert(eng_opens == 0);

    /* 4b: TV [en/""] (missing TV codec) with [en A_DTS/LOSSLESS, eng A_AC3]:
     * no ambiguous switch to AC-3, startup refuses instead of guessing AC-3 or DTS. */
    const FixTrack mkv_dts_ac3[] = {
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA", "dts", 6},
      {"A_AC3", "eng", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_blank[] = {{"", "en", "", "", 6}};
    setup_fixture(1, 0, 1, mkv_dts_ac3, 2, tv_blank, 1, 0);
    video_bombear();
    assert(dtsSessao != NULL && dvAudioMkvOrd == -1);
    pump_until_failed();
    assert(eng_audio_swaps == 0);
    dts_playback_close(dtsSessao); dtsSessao = NULL;

    /* 4c: TV [en/""] with 0 channels reported vs [en A_DTS/LOSSLESS 6ch, eng A_TRUEHD 8ch]:
     * dvPronto sees m == -1, starts worker with NV_DTS_ROUTE_NO_STARTUP, and playback blocks DTS. */
    const FixTrack mkv_dts_thd[] = {
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA", "dts", 6},
      {"A_TRUEHD", "eng", "TrueHD", "truehd", 8},
    };
    const FixTrack tv_blank_noch[] = {{"", "en", "", "", 0}};
    setup_fixture(1, 0, 1, mkv_dts_thd, 2, tv_blank_noch, 1, 0);
    video_bombear();
    assert(dtsSessao != NULL && dvAudioMkvOrd == -1);
    pump_until_failed();
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 4 (no ambiguous multi-track switch or DTS startup conversion) ok");
  }

  /* 5. Preserve "Original" + output format distinction (Native vs AC3 5.1 vs AAC Stereo). */
  {
    const FixTrack mkv[] = {
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA 5.1", "dts", 6},
      {"A_AC3", "eng", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv[] = {{"dts", "en", "DTS 5.1", "dts", 6}};
    /* 5a: Original + EDID+ keeps DTS ordinal 0, passthrough native DTS in DV. */
    setup_fixture(1, 1, 1, mkv, 2, tv, 1, 0);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dtsRotaOff == NV_DTS_ROUTE_NATIVE);
    assert(dvAudioDe[0] == 0);
    pump_until_ready(10);
    assert(dtsEstado == VIDEO_DTS_NATIVO && !strcmp(video_dts_saida(), "DTS \xc2\xb7 Dolby Vision"));
    dts_playback_close(dtsSessao); dtsSessao = NULL;

    /* 5b: Converter + EDID=0 converts DTS and reports AAC Stereo when ac3_out=0. */
    setup_fixture(0, 0, 0, mkv, 2, tv, 1, 0);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dtsRotaOff == 0);
    pump_until_ready(10);
    assert(dtsEstado == VIDEO_DTS_CONVERTIDO && !strcmp(video_dts_saida(), "DTS \xe2\x86\x92 AAC Stereo"));
    dts_playback_close(dtsSessao); dtsSessao = NULL;

    /* 5c: Converter + EDID=0 converts DTS and reports AC3 5.1 when ac3_out=1. */
    setup_fixture(0, 0, 1, mkv, 2, tv, 1, 0);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dtsRotaOff == 0);
    pump_until_ready(10);
    assert(dtsEstado == VIDEO_DTS_CONVERTIDO && !strcmp(video_dts_saida(), "DTS \xe2\x86\x92 AC3 5.1"));
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 5 (Original preserved + DTS Native/AC3/AAC output distinction) ok");
  }

  /* 6. Real physical C9 ordinal 40 item 1 control: MKV only en/A_DTS, TV en/dts ordinal 0,
   * EDID TrueHD (no DTS) via edidResposta(), Converter dtsLgLocal=2, active DV ->
   * converted AC-3 5.1 output (explicitly distinct from original AC-3 passthrough). */
  {
    const FixTrack mkv[] = {
      {"A_DTS", "en", "DTS 5.1", "dts", 6},
    };
    const FixTrack tv[] = {{"dts", "en", "DTS 5.1", "dts", 6}};
    setup_fixture(-1, 0, 1, mkv, 1, tv, 1, 0);
    assert(ajustes_dts_original() == 0 && ajustes_dts_ac3() == 1 && ajustes_dts_desligado() == 0);
    edidResposta(NULL, (LSMessage *)"{\"configs\":{\"tv.model.edidType\":\"TrueHD\",\"tv.model.modelname\":\"OLED55C9PSA\"}}", NULL);
    assert(__atomic_load_n(&edidDts, __ATOMIC_ACQUIRE) == 0);
    assert(!strcmp(video_tv_modelo(), "OLED55C9PSA"));

    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvAudioMkvOrd == -1 && dvAudioDe[0] == 0);
    assert(dtsRotaOff == 0 && eng_dv == 1 && eng_dts_off == 0 && eng_fixed == 0);

    pump_until_ready(10);
    DtsPlaybackStatus st;
    dts_playback_status(dtsSessao, &st);
    pthread_mutex_lock(&eng_mu);
    int pl = pipe_loads, pas = pipe_audio_stream, pch = pipe_channels, pdv = pipe_dovi_profile;
    char pcodec[16], phdr[32];
    snprintf(pcodec, sizeof pcodec, "%s", pipe_audio_codec);
    snprintf(phdr, sizeof phdr, "%s", pipe_hdr);
    pthread_mutex_unlock(&eng_mu);

    assert(video_dv_ativo() == 1 && vidDV == 1);
    assert(!strcmp(st.info.hdr, "DolbyVision") && st.info.dovi_profile == 8);
    assert(pl == 1 && !strcmp(phdr, "DolbyVision") && pdv == 8);
    assert(nAudio == 1 && audioAtual == 0);
    assert(!strcmp(faixaAudio[0].codec, "dts") && faixaAudio[0].stream_index == 10);
    assert(st.info.audio_stream == 10 && pas == 10);
    assert(!strcmp(st.info.audio_codec, "ac3") && st.info.channels == 6);
    assert(!strcmp(pcodec, "ac3") && pch == 6);
    assert(strcmp(st.info.audio_codec, faixaAudio[audioAtual].codec) != 0);
    assert(dtsEstado == VIDEO_DTS_CONVERTIDO);
    assert(!strcmp(video_dts_saida(), "DTS \xe2\x86\x92 AC3 5.1"));
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 6 (C9 ordinal 40 item 1: only en/A_DTS + TrueHD EDID + dtsLgLocal=2 -> converted AC-3 5.1 + DV) ok");
  }

  /* 7. Distinct control: original AC-3 track passthrough (both filtered nAudio=1 and equal nAudio=2)
   * keeps input AC-3 untouched without DTS conversion. */
  {
    const FixTrack mkv[] = {
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA 5.1", "dts", 6},
      {"A_AC3", "eng", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_filtered[] = {{"ac3", "en", "DD 5.1", "ac3", 6}};
    setup_fixture(1, 0, 1, mkv, 2, tv_filtered, 1, 0);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvAudioDe[0] == 0 && dvAudioMkvOrd == 1);
    pump_until_ready(11);
    DtsPlaybackStatus st;
    dts_playback_status(dtsSessao, &st);
    pthread_mutex_lock(&eng_mu);
    int pl = pipe_loads, pas = pipe_audio_stream;
    char pcodec[16];
    snprintf(pcodec, sizeof pcodec, "%s", pipe_audio_codec);
    pthread_mutex_unlock(&eng_mu);
    assert(video_dv_ativo() == 1);
    assert(!strcmp(faixaAudio[audioAtual].codec, "ac3") && faixaAudio[audioAtual].stream_index == 11);
    assert(!strcmp(st.info.audio_codec, "ac3") && !strcmp(st.info.audio_codec, faixaAudio[audioAtual].codec));
    assert(pl == 1 && pas == 11 && !strcmp(pcodec, "ac3"));
    assert(dtsEstado == 0 && !strcmp(video_dts_saida(), ""));
    dts_playback_close(dtsSessao); dtsSessao = NULL;

    const FixTrack tv_full[] = {
      {"dts", "en", "DTS 5.1", "dts", 6},
      {"ac3", "en", "DD 5.1", "ac3", 6},
    };
    setup_fixture(1, 0, 1, mkv, 2, tv_full, 2, 1);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvAudioDe[0] == 0);
    pump_until_ready(11);
    dts_playback_status(dtsSessao, &st);
    pthread_mutex_lock(&eng_mu);
    pl = pipe_loads; pas = pipe_audio_stream;
    snprintf(pcodec, sizeof pcodec, "%s", pipe_audio_codec);
    pthread_mutex_unlock(&eng_mu);
    assert(video_dv_ativo() == 1 && audioAtual == 1);
    assert(!strcmp(faixaAudio[audioAtual].codec, "ac3") && faixaAudio[audioAtual].stream_index == 11);
    assert(!strcmp(st.info.audio_codec, "ac3") && !strcmp(st.info.audio_codec, faixaAudio[audioAtual].codec));
    assert(pl == 1 && pas == 11 && !strcmp(pcodec, "ac3"));
    assert(dtsEstado == 0 && !strcmp(video_dts_saida(), ""));
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 7 (original AC-3 passthrough control, distinct from C9 ordinal 40 item 1) ok");
  }

  /* 8. DTS Off does not block Dolby Vision when an external audio donor replaces
   * the file's own ambiguous/unmatched DTS track. */
  {
    const FixTrack mkv_multi_dts[] = {
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA", "dts", 6},
      {"A_DTS", "eng", "DTS Commentary", "dts", 6},
      {"A_AC3", "eng", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_dts[] = {{"dts", "en", "DTS", "dts", 6}};
    setup_fixture(1, 0, 1, mkv_multi_dts, 3, tv_dts, 1, 0);
    test_dts_off = 1;
    audioext_alternar("http://fixture/external.ac3", "", "external");
    assert(audioext_pedido(urlAtual));
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvNao != VIDEO_DV_NAO_AUDIO);
    pump_until_ready(10);

    /* Product decision: returning to the file's own audio keeps the pause even
     * when DTS Off makes the fallback converter session fail. The native reload
     * does not complete in this harness, so recarregarPausa proves what the
     * loadCompleted path will apply. */
    video_pausar(1);
    assert(pausaPedida == 1);
    audioext_original();
    for (int i = 0; i < 160; i++) { video_bombear(); nap_ms(5); }
    assert(dtsSessao == NULL && dvNao == VIDEO_DV_NAO_FALHOU);
    assert(pausaPedida == 1 && recarregarPausa == 1);

    /* Playing control: the fallback reload must not arm the reload/pause path,
     * which would disable an automatically chosen embedded subtitle. */
    setup_fixture(1, 0, 1, mkv_multi_dts, 3, tv_dts, 1, 0);
    test_dts_off = 1;
    audioext_alternar("http://fixture/external.ac3", "", "external");
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL);
    pump_until_ready(10);
    assert(pausaPedida == 0);
    audioext_original();
    for (int i = 0; i < 160; i++) { video_bombear(); nap_ms(5); }
    assert(dtsSessao == NULL && dvNao == VIDEO_DV_NAO_FALHOU);
    assert(pausaPedida == 0 && recarregarPausa == -1);
    puts("dvaudio_dts_dv_lg: case 8 (DTS Off + external audio keeps DV and pause) ok");
  }

  /* 8a. DTS Off must not block Dolby Vision when an external AC-3 donor
   * replaces a uniquely identified DTS-HD track. This is not ambiguity: the
   * TV's explicit subtype and the single MKV track identify the same row. */
  {
    const FixTrack mkv_one_dtshd[] = {
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA", "dts-hd ma", 6},
    };
    const FixTrack tv_dtshd[] = {{"dts-hd ma", "en", "DTS-HD MA", "dts-hd ma", 6}};
    setup_fixture(1, 0, 1, mkv_one_dtshd, 1, tv_dtshd, 1, 0);
    test_dts_off = 1;
    audioext_alternar("http://fixture/external-dtshd.ac3", "", "external-dtshd");
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvNao != VIDEO_DV_NAO_AUDIO);
    assert(!strcmp(extUrlSeen, "http://fixture/external-dtshd.ac3"));
    puts("dvaudio_dts_dv_lg: case 8a (DTS Off + identified DTS-HD keeps DV with external AC-3) ok");
  }

  /* 8b. With the same external donor, still prepare the compatible internal
   * AC-3 fallback for a later return to the file's own audio. */
  {
    const FixTrack mkv_dtshd_ac3[] = {
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA", "dts-hd ma", 6},
      {"A_AC3", "en", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_dtshd[] = {{"dts-hd ma", "en", "DTS-HD MA", "dts-hd ma", 6}};
    setup_fixture(1, 0, 1, mkv_dtshd_ac3, 2, tv_dtshd, 1, 0);
    test_dts_off = 1;
    audioext_alternar("http://fixture/external-dtshd-fallback.ac3", "", "external-fallback");
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvNao != VIDEO_DV_NAO_AUDIO);
    assert(!strcmp(extUrlSeen, "http://fixture/external-dtshd-fallback.ac3"));
    assert(dvAudioMkvOrd == 1);
    puts("dvaudio_dts_dv_lg: case 8b (external audio preserves internal AC-3 fallback choice) ok");
  }

  /* 9. An explicit DTS-HD MA label is not family ambiguity: it selects the
   * unique lossless MKV row and the worker starts that exact stream. FFmpeg
   * still reports both source rows as generic "dts" here, as in production. */
  {
    audioext_limpar();
    const FixTrack mkv_dts_variants[] = {
      {"A_DTS", "en", "DTS core", "dts", 6, NV_DTS_KIND_CORE},
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA", "dts", 6},
      {"A_AC3", "en", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_dtshd[] = {{"dts-hd ma", "en", "DTS-HD MA", "dts-hd ma", 6}};
    setup_fixture(1, 1, 1, mkv_dts_variants, 3, tv_dtshd, 1, 0);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvAudioMkvOrd == 1);
    assert(dtsRotaOff == NV_DTS_ROUTE_NATIVE);
    pump_until_ready(11);
    assert(eng_last_stream == 11 && eng_audio_swaps == 1);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 9 (explicit DTS-HD MA selects the unique lossless row end-to-end) ok");
  }

  /* 10. Same file, but a generic TV DTS label: two possible DTS rows are real
   * ambiguity. Neither controller nor worker may guess one of them. */
  {
    const FixTrack mkv_dts_variants[] = {
      {"A_DTS", "en", "DTS core", "dts", 6, NV_DTS_KIND_CORE},
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA", "dts", 6},
      {"A_AC3", "en", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_generic[] = {{"dts", "en", "DTS", "dts", 6}};
    setup_fixture(1, 1, 1, mkv_dts_variants, 3, tv_generic, 1, 0);
    video_bombear();
    assert(dtsSessao != NULL && dvAudioMkvOrd == -1);
    pump_until_failed();
    assert(eng_audio_swaps == 0);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 10 (generic DTS stays fail-closed with multiple DTS variants) ok");
  }

  /* 11. The motivating explicit-subtype case: Converter with DTS-positive
   * EDID, plain DTS + DTS-HD MA + AC-3 in the same language/channels. The
   * explicit DTS-HD MA label identifies the lossless row, so the AC-3 row can
   * preserve DV instead of falling back to HDR10. */
  {
    const FixTrack mkv_dts_ac3_same_lang[] = {
      {"A_DTS", "en", "DTS core", "dts", 6, NV_DTS_KIND_CORE},
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA", "dts", 6},
      {"A_AC3", "en", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_dtshd[] = {{"dts-hd ma", "en", "DTS-HD MA", "dts-hd ma", 6}};
    setup_fixture(1, 0, 1, mkv_dts_ac3_same_lang, 3, tv_dtshd, 1, 0);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvAudioMkvOrd == 2);
    pump_until_ready(12);
    assert(eng_last_stream == 12 && eng_audio_swaps == 1);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 11 (Converter + EDID DTS uses AC-3 after explicit DTS-HD MA match) ok");
  }

  /* 12. Generic control for case 11: the same filtered file with TV label
   * "dts" remains genuinely ambiguous and must not guess or reach AC-3. */
  {
    const FixTrack mkv_dts_ac3_same_lang[] = {
      {"A_DTS", "en", "DTS core", "dts", 6, NV_DTS_KIND_CORE},
      {"A_DTS/LOSSLESS", "en", "DTS-HD MA", "dts", 6},
      {"A_AC3", "en", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_generic[] = {{"dts", "en", "DTS", "dts", 6}};
    setup_fixture(1, 0, 1, mkv_dts_ac3_same_lang, 3, tv_generic, 1, 0);
    video_bombear();
    assert(dtsSessao == NULL && dvHabilitado == 0 && dvNao == VIDEO_DV_NAO_AUDIO);
    assert(dvAudioMkvOrd == -1 && eng_opens == 0);
    puts("dvaudio_dts_dv_lg: case 12 (generic DTS control does not guess AC-3) ok");
  }

  /* 13. DTS-HD MA is often stored as plain A_DTS. When the frame probe proves
   * the subtype, the explicit TV label still identifies that row; in Converter
   * the compatible AC-3 preserves DV. Without the probe this remains closed. */
  {
    const FixTrack mkv_frame_probed_ma[] = {
      {"A_DTS", "en", "DTS core", "dts", 6, NV_DTS_KIND_CORE},
      {"A_DTS", "en", "English 5.1", "dts", 6, NV_DTS_KIND_MA},
      {"A_AC3", "en", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_dtshd[] = {{"dts-hd ma", "en", "DTS-HD MA", "dts-hd ma", 6}};
    setup_fixture(1, 0, 1, mkv_frame_probed_ma, 3, tv_dtshd, 1, 0);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvAudioMkvOrd == 2);
    pump_until_ready(12);
    assert(eng_last_stream == 12 && eng_audio_swaps == 1);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 13 (frame-probed DTS-HD MA stored as A_DTS keeps DV through AC-3) ok");
  }

  /* 14. Even when the TV exposes the full list in another order, the MKV
   * ordinal found by the explicit subtype must reach the worker. Otherwise the
   * positional mapping would play the plain DTS row at the TV index. */
  {
    const FixTrack mkv_reordered[] = {
      {"A_DTS", "en", "DTS core", "dts", 6, NV_DTS_KIND_CORE},
      {"A_DTS", "en", "English 5.1", "dts", 6, NV_DTS_KIND_MA},
      {"A_AC3", "en", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_reordered[] = {
      {"dts-hd ma", "en", "DTS-HD MA", "dts-hd ma", 6},
      {"dts", "en", "DTS", "dts", 6},
      {"ac3", "en", "DD 5.1", "ac3", 6},
    };
    setup_fixture(1, 1, 1, mkv_reordered, 3, tv_reordered, 3, 0);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvAudioMkvOrd == 1);
    assert(dtsRotaOff == NV_DTS_ROUTE_NATIVE);
    pump_until_ready(11);
    assert(eng_last_stream == 11 && eng_audio_swaps == 1);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 14 (reordered complete TV list keeps the explicit MKV ordinal) ok");
  }


  /* 15. A sole DTS:X track is still Master Audio evidence even when the TV
   * exposes only the umbrella label "dts-hd". The exact MKV subtype must reach
   * the worker; otherwise the DTS:X title is rejected as not plain DTS-HD. */
  {
    const FixTrack mkv_dtsx_only[] = {
      {"A_DTS", "en", "DTS:X 7.1", "dts", 6, NV_DTS_KIND_MA},
    };
    const FixTrack tv_umbrella[] = {{"dts-hd", "en", "DTS-HD", "dts-hd", 6}};
    setup_fixture(1, 1, 1, mkv_dtsx_only, 1, tv_umbrella, 1, 0);
    pthread_mutex_lock(&eng_mu);
    snprintf(eng_tracks[1].title, sizeof eng_tracks[1].title, "DTS:X 7.1");
    pthread_mutex_unlock(&eng_mu);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL);
    pump_until_ready(10);
    assert(eng_last_stream == 10 && eng_audio_swaps == 0);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 15 (single DTS:X survives umbrella DTS-HD label) ok");
  }

  /* 16. Matroska's explicit/default "und" is the absence of a language, not a
   * discriminating one. FFmpeg exposes that row without a language tag, so the
   * worker must not reject the exact DTS-HD evidence as a language mismatch. */
  {
    const FixTrack mkv_und_ma[] = {
      {"A_DTS", "und", "DTS-HD MA 7.1", "dts", 6, NV_DTS_KIND_MA},
    };
    const FixTrack tv_no_lang[] = {{"dts-hd", "", "DTS-HD", "dts-hd", 6}};
    setup_fixture(1, 1, 1, mkv_und_ma, 1, tv_no_lang, 1, 0);
    pthread_mutex_lock(&eng_mu);
    eng_tracks[1].language[0] = 0;
    pthread_mutex_unlock(&eng_mu);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL);
    pump_until_ready(10);
    assert(eng_last_stream == 10 && eng_audio_swaps == 0);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 16 (und language does not reject exact DTS-HD evidence) ok");
  }

  /* 17. A weak title note about the DTS core must not contradict stronger
   * frame/CodecID evidence that the selected row is Master Audio, even when
   * the TV exposes only the generic DTS label. */
  {
    const FixTrack mkv_core_note_ma[] = {
      {"A_DTS", "en", "English 5.1", "dts", 6, NV_DTS_KIND_MA},
    };
    const FixTrack tv_generic[] = {{"dts", "en", "DTS", "dts", 6}};
    setup_fixture(1, 1, 1, mkv_core_note_ma, 1, tv_generic, 1, 0);
    pthread_mutex_lock(&eng_mu);
    snprintf(eng_tracks[1].title, sizeof eng_tracks[1].title, "English 5.1 (DTS core)");
    pthread_mutex_unlock(&eng_mu);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL);
    pump_until_ready(10);
    assert(eng_last_stream == 10 && eng_audio_swaps == 0);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 17 (core title note does not veto proven Master Audio) ok");
  }

  /* 18. The same evidence precedence applies to frame-proven non-MA DTS-HD:
   * a weak parenthetical core note must not turn the confirmed file ordinal
   * into a startup refusal. */
  {
    const FixTrack mkv_core_note_hd[] = {
      {"A_DTS", "en", "English 5.1", "dts", 6, NV_DTS_KIND_HD},
    };
    const FixTrack tv_generic[] = {{"dts", "en", "DTS", "dts", 6}};
    setup_fixture(1, 1, 1, mkv_core_note_hd, 1, tv_generic, 1, 0);
    pthread_mutex_lock(&eng_mu);
    snprintf(eng_tracks[1].title, sizeof eng_tracks[1].title, "English 5.1 (DTS core)");
    pthread_mutex_unlock(&eng_mu);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL);
    pump_until_ready(10);
    assert(eng_last_stream == 10 && eng_audio_swaps == 0);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 18 (core title note does not veto proven DTS-HD) ok");
  }

  /* 19. Rows rebuilt by the converter are already in file order. On return
   * from the Home screen that ordinal must remain confirmed MKV provenance;
   * two otherwise equivalent DTS rows must not become ambiguous. */
  {
    const FixTrack mkv_two_dts[] = {
      {"A_DTS", "en", "DTS 5.1", "dts", 6},
      {"A_DTS", "en", "DTS 5.1", "dts", 6},
    };
    const FixTrack tv_one[] = {{"dts", "en", "DTS 5.1", "dts", 6}};
    setup_fixture(1, 0, 1, mkv_two_dts, 2, tv_one, 1, 0);
    dvHabilitado = 0; dtsModoDv = 0; extSoAudio = 0;
    faixaAudio[0].numero = -1;
    faixaAudio[0].stream_index = -1;
    faixaAudio[0].ordinalMkv = 1;
    audioAtual = 0;
    assert(iniciarDts(-1));
    pump_until_ready(11);
    assert(nAudio == 2 && audioAtual == 1);
    assert(faixaAudio[1].ordinalMkv == 1 && faixaAudio[1].ordinalMkvConfirmado);

    reconPermitida = 1;
    assert(video_webos_fundo(posSeg, "test") == 1);
    assert(dtsSessao == NULL);
    video_webos_voltou("test");
    pump_until_ready(11);
    assert(eng_last_stream == 11);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 19 (resume keeps converter file ordinal) ok");
  }

  /* 20. An absent TV language is an unconstrained field, not a veto. With
   * exactly one feedable AC-3 candidate, codec and channels identify it. */
  {
    const FixTrack mkv_dts_ac3[] = {
      {"A_DTS", "en", "DTS 5.1", "dts", 6},
      {"A_AC3", "en", "DD 5.1", "ac3", 6},
    };
    const FixTrack tv_full[] = {
      {"dts", "en", "DTS 5.1", "dts", 6},
      {"ac3", "", "DD 5.1", "ac3", 6},
    };
    setup_fixture(1, 0, 1, mkv_dts_ac3, 2, tv_full, 2, 1);
    video_bombear();
    assert(dtsSessao != NULL && dvAudioMkvOrd == -1);
    pump_until_ready(11);
    assert(eng_last_stream == 11);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 20 (unique AC-3 without language) ok");
  }

  /* 21. The same absent language must not become positional trust: two
   * equivalent AC-3 rows remain ambiguous and the worker fails closed. */
  {
    const FixTrack mkv_dts_two_ac3[] = {
      {"A_DTS", "en", "DTS 5.1", "dts", 6},
      {"A_AC3", "en", "DD 5.1", "ac3", 6},
      {"A_AC3", "en", "DD 5.1 commentary", "ac3", 6},
    };
    const FixTrack tv_full[] = {
      {"dts", "en", "DTS 5.1", "dts", 6},
      {"ac3", "", "DD 5.1", "ac3", 6},
      {"ac3", "", "DD 5.1 commentary", "ac3", 6},
    };
    setup_fixture(1, 0, 1, mkv_dts_two_ac3, 3, tv_full, 3, 1);
    video_bombear();
    assert(dtsSessao != NULL && dvAudioMkvOrd == -1);
    pump_until_failed();
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 21 (ambiguous AC-3 without language fails closed) ok");
  }

  /* 22. Exact non-MA DTS-HD evidence must survive the trip into the worker
   * even when the engine's count differs and positional validation cannot be
   * used. The umbrella reading would accept both HRA and MA and fail closed;
   * the exact bit keeps HRA strict without trusting a TV position. */
  {
    const FixTrack mkv_hd_ma[] = {
      {"A_DTS", "en", "DTS-HD HRA 5.1", "dts", 6, NV_DTS_KIND_HD},
      {"A_DTS", "en", "DTS-HD MA 7.1", "dts", 8, NV_DTS_KIND_MA},
    };
    const FixTrack tv_hd_ma[] = {
      {"dts-hd", "en", "DTS-HD", "dts-hd", 6},
      {"dts-hd ma", "en", "DTS-HD MA", "dts-hd ma", 8},
    };
    setup_fixture(1, 1, 1, mkv_hd_ma, 2, tv_hd_ma, 2, 0);
    pthread_mutex_lock(&eng_mu);
    snprintf(eng_tracks[1].title, sizeof eng_tracks[1].title, "DTS-HD HRA 5.1");
    snprintf(eng_tracks[2].title, sizeof eng_tracks[2].title, "DTS-HD MA 7.1");
    eng_tracks[3] = (DtsTrack){.stream_index = 12, .kind = DTS_AUDIO, .channels = 2};
    snprintf(eng_tracks[3].codec, sizeof eng_tracks[3].codec, "aac");
    snprintf(eng_tracks[3].language, sizeof eng_tracks[3].language, "en");
    eng_ntracks = 4;
    pthread_mutex_unlock(&eng_mu);
    video_bombear();
    assert(dtsModoDv == 1 && dtsSessao != NULL && dvAudioMkvOrd == 0);
    pump_until_ready(10);
    dts_playback_close(dtsSessao); dtsSessao = NULL;
    puts("dvaudio_dts_dv_lg: case 22 (exact non-MA DTS-HD survives count mismatch) ok");
  }

  puts("dvaudio_dts_dv_lg ok");
  return 0;
}
