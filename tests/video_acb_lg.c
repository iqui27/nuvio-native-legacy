/* Compile the actual webOS path; no bus, decoder or TV is contacted. */
#include <time.h>
#include <assert.h>
#include <unistd.h>
#include <pthread.h>
// Antes do #undef __APPLE__: gl_compat.h (via ajustes.h) escolhe o GL do Mac.
#include "ajustes.h"
#undef __APPLE__
#include "tbqueima.h" /* Keep the host stubs for remote subtitle rendering. */
#ifndef NV_WEBOS
#define NV_WEBOS 1
#endif
static int fake_sleep(const struct timespec *, struct timespec *);
static int fake_lock(pthread_mutex_t *mutex);
#include <SDL2/SDL.h>
static Uint32 relogioTeste;
static Uint32 ticksTeste(void) { return relogioTeste ? relogioTeste : SDL_GetTicks(); }
#define SDL_GetTicks ticksTeste
#define pthread_mutex_lock fake_lock
#define nanosleep fake_sleep
#define NV_DTS_EDID_PENDING_TEST   // deixa o teste dizer a versao da TV (candidato a DV)
#include "../src/video.c"
#undef pthread_mutex_lock
#undef SDL_GetTicks
/* DTS-HD detection reads the MKV probe (mkv.c, not linked here): unknown. */
int mkv_dts_kind(int numero) { (void)numero; return 0; }
#include "video_servicos_webos.h"
#undef nanosleep

static int pararAntesDePublicar;
static int fake_lock(pthread_mutex_t *mutex) {
  if (mutex == &vidDimTrava && pararAntesDePublicar) {
    pararAntesDePublicar = 0;
    pararSessao();
  }
  return pthread_mutex_lock(mutex);
}

static void conferirVideoData(int largura, int altura) {
  char dados[2048];
  montarVideoData(dados, sizeof dados, "rect-media", "none", 2, 2, 2);
  assert(js_num(dados, NULL, "width", -1) == largura);
  assert(js_num(dados, NULL, "height", -1) == altura);
}

/* The official native HTTP payload reads device buffering preferences. */
static int test_buffer_preset;
int ajustes_buffer_preset(void) { return test_buffer_preset; }
int ajustes_buffer_native_connections(void) { return 1; }
int ajustes_buffer_conversion_connections(void) { return 1; }
long memlog_livre_mb(void) { return 4096; }
void dts_engine_set_source_workers(int n) { (void)n; }
void dts_engine_set_http_workers(int n) { (void)n; }
void dts_engine_set_ahead_mib(int mib) { (void)mib; }
/* B's recovered-row track choice links converter startup (iniciarDts);
 * these fixtures never start a converter session. */
int ajustes_audio_normalizar(void) { return 0; }
int ajustes_dts_ac3(void) { return 0; }
int ajustes_dts_desligado(void) { return 0; }
int ajustes_dts_original(void) { return 0; }
static int dvNaTv;   // O30: liga o DV so no bloco do arquivo do aparelho
int ajustes_dv7(void) { return dvNaTv; }
int ajustes_dv_mkv(void) { return dvNaTv; }
void ilha_avisar(const char *chave, int tipo, const char *icone, const char *texto, unsigned ms, int tecla) { (void)chave;(void)tipo;(void)icone;(void)texto;(void)ms;(void)tecla; }
int ajustes_dv7_mapping(void) { return 0; }
int ajustes_dv_audio(void) { return 0; }
int ajustes_hdr10p_strip(void) { return 0; }
int ajustes_farol_hdr_off_ativo(void) { return 0; }
void dts_engine_set_ac3(int on) { (void)on; }
void dts_engine_set_normalize(int on) { (void)on; }
void dts_engine_set_hdr10p_strip(int on) { (void)on; }
void dts_playback_next_dv(int on) { (void)on; }
void dts_playback_next_p7(int on) { (void)on; }
void dts_playback_next_p7_mapping(int on) { (void)on; }
void dts_playback_next_seamless(int on) { (void)on; }
void dts_playback_next_audio_route(int t,int f,int o) { (void)t;(void)f;(void)o; }
/* D's external-audio controller is linked by converter startup and failure
 * paths; these fixtures never request another version (extAtivo stays 0). */
int dts_playback_enabled(void) { return dvNaTv; }
int ajustes_audio_externo_auto(void) { return 0; }
int ajustes_audio_externo_seguir(void) { return 0; }
int audioext_pedido(const char *u) { (void)u; return 0; }
void audioext_inicio_reproducao(const char *u) { (void)u; }
unsigned audioext_pedido_geracao(void) { return 0; }
int video_modo_live_consumir(void) { return 0; }
const char *audioext_url(void) { return ""; }
const char *audioext_cabecalhos(void) { return ""; }
const char *audioext_nome(void) { return ""; }
const char *audioext_idioma(void) { return ""; }
int audioext_offset_ms(void) { return 0; }
unsigned audioext_offset_geracao(void) { return 0; }
int audioext_so_audio(void) { return 0; }
int audioext_faixa(void) { return -1; }
int audioext_faixa_dica(AudioExtFaixa *o) { (void)o; return 0; }
int audioext_velocidade(void) { return 0; }
int audioext_tocando(void) { return 0; }
void audioext_tocando_definir(int s) { (void)s; }
void audioext_carregando_definir(int s) { (void)s; }
void audioext_definir_sonda_segura(int (*fn)(const char *,const char *,AudioExtFaixa *,int,const int *)) { (void)fn; }
void audioext_diferenca(int c,int v) { (void)c;(void)v; }
void audioext_escolher_faixa(int s) { (void)s; }
void audioext_falhou(const char *m) { (void)m; }
void audioext_lembrar_faixa_serie(const AudioExtFaixa *f) { (void)f; }
void audioext_reconexao_marcar(void) { }
void audioext_seguir_evento(int t,int ms) { (void)t;(void)ms; }
void audioext_sonda_cancelar(void) { }
void doaw_fontes_abertas(void *m, void *d, int hls) { (void)m; (void)d; (void)hls; }
void doaw_limpar(void) { }
void dts_engine_set_external_open_hook(void (*fn)(void *, void *, int)) { (void)fn; }
void dts_playback_next_receiver_core(int (*probe)(void)) { (void)probe; }
int dts_engine_probe_audio_cancelled(const char *u,const char *h,DtsTrack *o,int m,const int *c) {
  (void)u;(void)h;(void)o;(void)m;(void)c; assert(0); return -1;
}
void dts_engine_set_external_dts_off(int on) { (void)on; }
void dts_engine_set_lang_match(int (*m)(const char *,const char *)) { (void)m; }
void dts_playback_next_external_audio(const char *u,const char *h,const char *l,int o) { (void)u;(void)h;(void)l;(void)o; }
void dts_playback_next_external_audio_only(int on) { (void)on; }
void dts_playback_next_external_automatch(int on) { (void)on; }
void dts_playback_next_external_follow(int on) { (void)on; }
void dts_playback_next_external_hint(int s,const char *l,const char *c,int ch,const char *t) { (void)s;(void)l;(void)c;(void)ch;(void)t; }
void dts_playback_next_external_speed(int r) { (void)r; }
void dts_playback_next_external_track(int s) { (void)s; }
DtsPlayback *dts_playback_start(const char *url,const char *headers,int audio_stream,double position,
                               int paused,const char *window,int major,const DtsTrack *selected,
                               int ordinal,int count, int ordinal_confirmed,int subtype_exact) {
  (void)url;(void)headers;(void)audio_stream;(void)position;(void)paused;(void)window;
  (void)major;(void)selected;(void)ordinal;(void)count;(void)ordinal_confirmed;(void)subtype_exact;assert(0);return NULL;
}
/* No HTTP or decoder is started by native dispatcher fixtures. */
static DtsBufferInfo movie_snapshot;
static int movie_active, movie_stops;
static unsigned movie_stop_session;
static int movie_direct=-1;
int moviebuffer_url(const char *s,const char *h,int m,char *o,size_t n) {
  (void)s;(void)h;(void)m;(void)o;(void)n;movie_direct=0;return 0;
}
int moviebuffer_url_inicio(const char *s,const char *h,int m,char *o,size_t n,int d) {
  (void)s;(void)h;(void)m;(void)o;(void)n;movie_direct=d;return 0;
}
int moviebuffer_info(DtsBufferInfo *out) { *out=movie_snapshot;return movie_active; }
void moviebuffer_stop(void) { movie_stops++;movie_stop_session=sessao;movie_active=0; }
static DtsPlaybackStatus pump_status;
static const char *pump_events[8];
static int pump_read, pump_count;
void dts_playback_status(DtsPlayback *p, DtsPlaybackStatus *out) { (void)p;*out=pump_status; }
int dts_playback_event(DtsPlayback *p,char *out,size_t n) { (void)p;if (pump_read==pump_count)return 0;snprintf(out,n,"%s",pump_events[pump_read++]);return 1; }
/* Unused source-changing paths remain linked by the real event dispatcher. */
void dts_playback_close(DtsPlayback *p) { (void)p;assert(0); }
void dts_playback_pause(DtsPlayback *p,int paused) { (void)p;(void)paused;assert(0); }
void mkvass_aceitar_imagem(int sim) { (void)sim; }
void capmkv_zerar(void) { }
static int dts_seek_calls;
void dts_playback_seek(DtsPlayback *p,double t) { (void)p;(void)t;dts_seek_calls++; }
void dts_playback_seek_internal(DtsPlayback *p,double t) { (void)p;(void)t;assert(0); }
void dts_playback_audio(DtsPlayback *p,int stream) { (void)p;(void)stream;assert(0); }
void dts_playback_audio_at(DtsPlayback *p,int stream,double seconds) { (void)p;(void)stream;(void)seconds;assert(0); }
void dts_playback_subtitle(DtsPlayback *p,int stream) { (void)p;(void)stream;assert(0); }
/* video.c calls into trailer.c, which is not linked in this fixture. */
int trailer_preview_home(void) { return 0; }
int dts_overlay_draw(DtsPlayback *p,double t,float x,float y,float w,float h,int vw,int vh,float a) {
  (void)p;(void)t;(void)x;(void)y;(void)w;(void)h;(void)vw;(void)vh;(void)a;assert(0);return 0;
}
void legenda_carregar(const char *url) { (void)url;assert(0); }
int esmaecer_segura_protetor_tv(void) { return 0; }
void esmaecer_protetor_publicador(void (*publicar)(void)) { publicar(); }
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int dados_gravar(const char *nome, const char *conteudo) { (void)nome; (void)conteudo; return 1; }
void marco(const char *name) { (void)name; }
const char *i18n(const char *s) { return s; }
const char *rede_url_publica(const char *url,char *dst,unsigned n) { snprintf(dst,n,"%s",url);return dst; }
static int exported_windows;
static int fake_exported_window(const char *id,SDL_Rect *src,SDL_Rect *dst) {
  assert(!strcmp(id,"webos6-window") && src->w==1920 && src->h==1080 && dst->w && dst->h);
  exported_windows++;return 1;
}
static int creates, destroys, finalizes, inits, media_calls, state_calls, windows, connects;
static int init_type, init_ok = 1, change_at_sleep, sleeps;
static long next_handle = 100;
static char bound_media[64];
static int fake_sleep(const struct timespec *a, struct timespec *b) {
  (void)a;(void)b;sleeps++;
  if (change_at_sleep && sleeps==change_at_sleep) {
    __atomic_add_fetch(&sessao,1,__ATOMIC_ACQ_REL);
    snprintf(midia,sizeof midia,"new-media");
  }
  return 0;
}
static long fake_create(void) { creates++;return next_handle++; }
static int fake_init(long h,int type,const char *app,void *cb) {
  assert(h && app && cb);inits++;init_type=type;return init_ok;
}
static void fake_destroy(long h) { assert(h);assert(!bindAtivo());destroys++; }
static int fake_finalize(long h) { assert(h);assert(!bindAtivo());finalizes++;return 1; }
static int fake_sink(long h,int type) { assert(h && type==0);return 1; }
static int fake_media(long h,const char *id) { assert(h==acb);media_calls++;snprintf(bound_media,sizeof bound_media,"%s",id);return 1; }
static int fake_state(long h,int app,int play,long *task) { assert(h==acb && app==1 && play>=1 && task);state_calls++;return 1; }
static int fake_window(long h,long x,long y,long w,long height,int full,long *task) {
  (void)x;(void)y;(void)full;assert(h==acb && w && height && task);windows++;return 1;
}
static int custom_windows, custom_falha;
static long cw_sx,cw_sy,cw_sw,cw_sh,cw_dx,cw_dy,cw_dw,cw_dh;
static int fake_window_custom(long h,long sx,long sy,long sw,long sh,
                              long dx,long dy,long dw,long dh,int full,long *task) {
  (void)full;assert(h==acb && sw && sh && dw && dh && task);
  cw_sx=sx;cw_sy=sy;cw_sw=sw;cw_sh=sh;cw_dx=dx;cw_dy=dy;cw_dw=dw;cw_dh=dh;
  custom_windows++;return !custom_falha;
}
static int fake_connect(long h,int sink,long *task) { assert(h==acb && !sink && task);connects++;return 1; }
static int fake_data(long h,const char *data,long *task) { assert(h==acb && data && task);return 1; }
static AcbBind *snapshot(void) {
  AcbBind *b=malloc(sizeof *b);assert(b);b->sessao=sessao;b->acb=acb;b->tipo=acbTipoAtual;snprintf(b->midia,sizeof b->midia,"%s",midia);return b;
}
static void reset_calls(void) { media_calls=state_calls=windows=connects=sleeps=0;change_at_sleep=0; }
static int native_audio_calls, native_audio_index = -1;
static int native_seek_calls, native_seek_ms = -1, native_play_calls;
static int fake_native_audio(LSHandle *h,const char *uri,const char *payload,
                             Filtro cb,void *ctx,unsigned long *token,void *error) {
  const char *ix;
  (void)h;(void)cb;(void)ctx;(void)token;(void)error;
  if (!strcmp(uri,"luna://com.webos.media/play")) { native_play_calls++;return 1; }
  if (!strcmp(uri,"luna://com.webos.media/seek")) {
    ix = strstr(payload,"\"position\":");
    native_seek_ms = ix ? atoi(ix + 11) : -1;
    native_seek_calls++;return 1;
  }
  if (strcmp(uri,"luna://com.webos.media/selectTrack")) return 1;
  assert(strstr(payload,"\"type\":\"audio\""));
  ix = strstr(payload,"\"index\":");
  native_audio_index = ix ? atoi(ix + 8) : -1;
  native_audio_calls++;return 1;
}
static int startup_selects, startup_plays, startup_subscribes;
static const char *fake_load_payload(LSMessage *m) { (void)m;return "{\"returnValue\":true,\"mediaId\":\"live-test\"}"; }
static int fake_startup_call(LSHandle *h,const char *uri,const char *payload,
                             Filtro cb,void *ctx,unsigned long *token,void *error) {
  (void)h;(void)payload;(void)cb;(void)ctx;(void)token;(void)error;
  if (strstr(uri,"/selectTrack")) startup_selects++;
  if (strstr(uri,"/subscribe")) startup_subscribes++;
  if (strstr(uri,"/play")) {
    assert(startup_subscribes == 1);
    startup_plays++;
  }
  return 1;
}
static char carga_load[8192];
static int cargas_load;
static int fake_captura_load(LSHandle *h,const char *uri,const char *payload,
                             Filtro cb,void *ctx,unsigned long *token,void *error) {
  (void)h;(void)cb;(void)ctx;(void)token;(void)error;
  if (strstr(uri,"/load")) {
    snprintf(carga_load,sizeof carga_load,"%s",payload);
    cargas_load++;
  }
  return 1;
}
static char leg_payloads[8][192];
static int leg_calls;
static int fake_leg_call(LSHandle *h,const char *uri,const char *payload,
                         Filtro cb,void *ctx,unsigned long *token,void *error) {
  (void)h;(void)cb;(void)ctx;(void)token;(void)error;
  if (leg_calls < 8) {
    const char *s=strchr(uri,'/');
    snprintf(leg_payloads[leg_calls],sizeof leg_payloads[0],"%s|%s",
             s ? strrchr(s,'/')+1 : uri, payload);
  }
  leg_calls++;return 1;
}
static void *escritorDimensoes(void *arg) {
  uintptr_t qual = (uintptr_t)arg;
  int i;
  for (i = 0; i < 12000; i++) {
    unsigned origem = __atomic_load_n(&sessao, __ATOMIC_ACQUIRE);
    if (qual) dimensoesPublicar(origem, 1920, 1080, 1);
    else dimensoesPublicar(origem, 3840, 1606, 1);
    if ((i & 127) == 0) dimensoesInvalidar();
  }
  return NULL;
}
static void *leitorDimensoes(void *arg) {
  int i;
  (void)arg;
  for (i = 0; i < 60000; i++) {
    int w, h, decoder = video_decoder_dimensoes(&w, &h);
    if (decoder)
      assert((w == 3840 && h == 1606) || (w == 1920 && h == 1080));
    else
      assert(w == 0 && h == 0);
  }
  return NULL;
}

static void abrirRetomada(double alvo) {
  lsCall=fake_captura_load;
  assert(video_tocar_retomada("http://fixture.invalid/movie.mkv",alvo,0.0));
  snprintf(midia,sizeof midia,"resume-test");
  lsCall=fake_native_audio;
  native_seek_calls=native_play_calls=0;native_seek_ms=-1;
}

static void testarRetomada(void) {
  /* playing may arrive before the first timestamp. The fallback is pending
   * for 350 ms, and should be released as soon as uMS confirms playTime. */
  abrirRetomada(122.25);
  eventoPayload("{\"loadCompleted\":{},\"playing\":{}}",sessao);
  eventoPayload("{\"currentTime\":200}",sessao);
  eventoPayload("{\"currentTime\":400}",sessao);
  assert(!video_webos_avancou());
  video_pausar(1);
  video_buscar(122.25);
  video_pausar(0);
  assert(playPendEm && !native_play_calls);
  Uint32 prazo=seekEm;
  assert(prazo && posSeg==122.25 && posAmostra==0.4);
  reconProgresso();
  assert(!reconIniciou && !video_fonte_tocou());
  enviarSeekPendente(prazo-310);
  enviarPlayPendente(playPendEm+40);
  assert(seekEm && !native_seek_calls && playPendEm && !native_play_calls);
  eventoPayload("{\"currentTime\":122250}",sessao);
  enviarSeekPendente(prazo-200);
  enviarPlayPendente(playPendEm+150);
  assert(!seekEm && !seekEnvEm && !native_seek_calls && !playPendEm && native_play_calls==1);
  assert(recorteInicial && !video_webos_avancou());
  reconProgresso();
  assert(!reconIniciou && !video_fonte_tocou());
  eventoPayload("{\"currentTime\":122250}",sessao);
  assert(!video_webos_avancou());
  eventoPayload("{\"currentTime\":122450}",sessao);
  assert(video_webos_avancou());
  reconProgresso();
  assert(reconIniciou && video_fonte_tocou());
  recon.tentativa=1;recon.alvo=122.45;
  video_buscar(500.0);
  reconProgresso();
  assert(recon.tentativa==1 && !video_webos_avancou());
  eventoPayload("{\"currentTime\":122650}",sessao);
  enviarSeekPendente(seekEm);
  eventoPayload("{\"currentTime\":122850}",sessao);
  assert(!video_webos_avancou());
  eventoPayload("{\"seekDone\":{}}",sessao);
  eventoPayload("{\"currentTime\":123050}",sessao);
  eventoPayload("{\"currentTime\":123250}",sessao);
  assert(!video_webos_avancou());
  eventoPayload("{\"currentTime\":500000}",sessao);
  assert(!video_webos_avancou());
  eventoPayload("{\"currentTime\":500200}",sessao);
  assert(video_webos_avancou());

  /* C9: the first clock sample only comes after the initial buffer. Do not
   * seek while it fills, nor right after it; the sample confirms the load even
   * on the keyframe before the target (403.8 s for 413 s). */
#define CARGA "{\"loadCompleted\":{}}"
#define ENCHE "{\"bufferingStart\":{}}"
#define CHEIO "{\"bufferingEnd\":{}}"
  inicioIgnorado=0;
  abrirRetomada(413.0);
  eventoPayload(CARGA,sessao);eventoPayload(ENCHE,sessao);
  video_buscar(413.0);
  Uint32 base=seekEm;
  enviarSeekPendente(base+4000);
  assert(seekEm && !native_seek_calls);
  eventoPayload(CHEIO,sessao);eventoPayload("{\"playing\":{}}",sessao);
  enviarSeekPendente(base+5000);
  assert(seekEm && !native_seek_calls);
  eventoPayload("{\"currentTime\":403835}",sessao);
  enviarSeekPendente(base+5100);
  assert(!seekEm && !native_seek_calls);
  /* The clock counts from that keyframe, not only 3 s before the target. */
  assert(!video_webos_avancou());
  eventoPayload("{\"currentTime\":404035}",sessao);
  assert(video_webos_avancou());
  /* Once a seek is sent, the old point is stale again. */
  video_buscar(413.0);enviarSeekPendente(seekEm);
  assert(native_seek_calls==1);
  eventoPayload("{\"seekDone\":{}}",sessao);
  eventoPayload("{\"currentTime\":404435}",sessao);
  eventoPayload("{\"currentTime\":404635}",sessao);
  assert(!video_webos_avancou());

  /* Paused at the resume question before the clock moves: the position the TV
   * reported proves the source, the optimistic target does not. */
  abrirRetomada(413.0);
  eventoPayload(CARGA,sessao);
  video_buscar(413.0);video_pausar(1);
  reconProgresso();
  assert(!reconIniciou && !video_fonte_tocou());
  eventoPayload("{\"currentTime\":200}",sessao);
  reconProgresso();
  assert(!reconIniciou && !video_fonte_tocou());
  eventoPayload("{\"currentTime\":403835}",sessao);
  reconProgresso();
  assert(reconIniciou && video_fonte_tocou() && !video_webos_avancou());
  inicioIgnorado=0;

  /* Through the proxy the clock starts at the resume offset. Zero there is
   * still zero: nothing was delivered yet. */
  abrirRetomada(413.0);
  proxytsDeslocamento=403.0;
  eventoPayload(CARGA,sessao);
  video_pausar(1);
  eventoPayload("{\"currentTime\":0}",sessao);
  reconProgresso();
  assert(!reconIniciou && !video_fonte_tocou());
  eventoPayload("{\"currentTime\":900}",sessao);
  reconProgresso();
  assert(reconIniciou && video_fonte_tocou());
  proxytsDeslocamento=0.0;
  inicioIgnorado=0;

  /* Both waits are bounded. */
  abrirRetomada(413.0);
  eventoPayload(CARGA,sessao);eventoPayload(ENCHE,sessao);
  video_buscar(413.0);base=seekEm;
  enviarSeekPendente(base+9999);
  assert(seekEm && !native_seek_calls);
  enviarSeekPendente(base+10000);
  assert(native_seek_calls==1 && native_seek_ms==413000);
  abrirRetomada(413.0);
  eventoPayload(CARGA,sessao);
  video_buscar(413.0);base=seekEm;
  enviarSeekPendente(base+1499);
  assert(seekEm && !native_seek_calls);
  enviarSeekPendente(base+1500);
  assert(native_seek_calls==1 && native_seek_ms==413000 && !inicioIgnorado);

  /* A TV that ignores the start point: seek at the first sample, and do not
   * wait on the next open. */
  abrirRetomada(413.0);
  eventoPayload(CARGA,sessao);eventoPayload(ENCHE,sessao);
  video_buscar(413.0);base=seekEm;
  eventoPayload("{\"currentTime\":200}",sessao);
  enviarSeekPendente(base);
  assert(native_seek_calls==1 && native_seek_ms==413000 && inicioIgnorado);
  abrirRetomada(413.0);
  eventoPayload(CARGA,sessao);eventoPayload(ENCHE,sessao);
  video_buscar(413.0);
  enviarSeekPendente(seekEm);
  assert(native_seek_calls==1);
  inicioIgnorado=0;
#undef CARGA
#undef ENCHE
#undef CHEIO

  /* A stale clock, an optimistic UI position or an unrelated timestamp
   * cannot acknowledge a new pipeline. Unknown duration still needs seek. */
  abrirRetomada(122.25);
  assert(!video_webos_avancou());
  posSeg=posAoCarregar=122.25;
  eventoPayload("{\"loadCompleted\":{}}",sessao);
  assert(seekEm && !native_seek_calls);
  eventoPayload("{\"currentTime\":122250}",sessao-1);
  enviarSeekPendente(seekEm-1);
  assert(seekEm);
  eventoPayload("{\"currentTime\":3500}",sessao);
  enviarSeekPendente(seekEm);
  assert(native_seek_calls==1 && native_seek_ms==122250);

  abrirRetomada(0);
  eventoPayload("{\"loadCompleted\":{}}",sessao);
  video_buscar(122.25);
  eventoPayload("{\"currentTime\":122250}",sessao);
  enviarSeekPendente(seekEm);
  assert(native_seek_calls==1 && native_seek_ms==122250);

  /* A replacement user action wins even within the 3 s tolerance. */
  abrirRetomada(122.25);
  eventoPayload("{\"loadCompleted\":{}}",sessao);
  video_buscar(122.25);
  video_buscar(123.25);
  eventoPayload("{\"currentTime\":122250}",sessao);
  enviarSeekPendente(seekEm);
  assert(native_seek_calls==1 && native_seek_ms==123250);

  /* A seek at a later time cannot be mistaken for the initial fallback. */
  abrirRetomada(122.25);
  eventoPayload("{\"loadCompleted\":{}}",sessao);
  inicioPendente.ate=0;
  video_buscar(122.25);
  eventoPayload("{\"currentTime\":122250}",sessao);
  enviarSeekPendente(seekEm);
  assert(native_seek_calls==1 && native_seek_ms==122250);

  /* Immediate pause restoration must consult the native sample. */
  abrirRetomada(122.25);
  recarregarPausa=0;posSeg=posAoCarregar=122.25;
  eventoPayload("{\"loadCompleted\":{}}",sessao);
  assert(native_seek_calls==1 && native_seek_ms==122250);
  abrirRetomada(122.25);
  recarregarPausa=0;posAoCarregar=122.25;
  eventoPayload("{\"currentTime\":122250}",sessao);
  eventoPayload("{\"loadCompleted\":{}}",sessao);
  assert(!native_seek_calls && !seekEm);

  /* A positive clock, pause, seek jump or stale callback isn't progress. */
  abrirRetomada(0);
  eventoPayload("{\"loadCompleted\":{},\"playing\":{}}",sessao);
  eventoPayload("{\"currentTime\":500}",sessao);
  eventoPayload("{\"currentTime\":185000}",sessao);
  pausaPedida=1;
  eventoPayload("{\"currentTime\":185100}",sessao);
  pausaPedida=0;
  eventoPayload("{\"currentTime\":185200}",sessao-1);
  assert(!cronAvanco);
  eventoPayload("{\"currentTime\":185300}",sessao);
  assert(cronAvanco);
}

/* Relogio controlado. O uMS nao identifica a busca em currentTime. */
static void procurarLonge(void) {
  abrirRetomada(0);
  eventoPayload("{\"loadCompleted\":{},\"playing\":{},\"duration\":1200000}",sessao);
  eventoPayload("{\"currentTime\":120000}",sessao);
  video_buscar(500.0);
  enviarSeekPendente(seekEm);
  assert(native_seek_calls==1 && native_seek_ms==500000);
}

static void testarBuscaLonge(void) {
  int falhas = 0;
  relogioTeste=10001;
  procurarLonge();
  eventoPayload("{\"seekDone\":{}}",sessao-1);
  assert(seekEnvEm);
  relogioTeste+=2999;
  eventoPayload("{\"currentTime\":503600}",sessao);
  eventoPayload("{\"currentTime\":503800}",sessao);
  assert(!video_webos_avancou());
  relogioTeste+=2;
  /* Nem o relogio anterior, nem o par de outra sessao confirmam o salto. */
  eventoPayload("{\"currentTime\":123000}",sessao);
  eventoPayload("{\"currentTime\":123200}",sessao);
  eventoPayload("{\"currentTime\":503800}",sessao-1);
  eventoPayload("{\"currentTime\":504000}",sessao);
  assert(!video_webos_avancou());
  eventoPayload("{\"currentTime\":504200}",sessao);
  reconProgresso();
  if (!video_webos_avancou() || !reconIniciou || !video_fonte_tocou()) {
    fprintf(stderr,"LG: sem seekDone, avanco nao reconhecido apos 3 s\n");
    falhas++;
  }

  procurarLonge();
  eventoPayload("{\"seekDone\":{}}",sessao);
  relogioTeste+=3100;
  eventoPayload("{\"currentTime\":122600}",sessao);
  eventoPayload("{\"currentTime\":122800}",sessao);
  assert(!video_webos_avancou());
  eventoPayload("{\"duration\":400000}",sessao);
  eventoPayload("{\"currentTime\":397000}",sessao);
  pausaPedida=1;
  eventoPayload("{\"currentTime\":397200}",sessao);
  pausaPedida=0;
  eventoPayload("{\"currentTime\":397400}",sessao);
  assert(!video_webos_avancou());
  eventoPayload("{\"currentTime\":397600}",sessao);
  if (!video_webos_avancou()) {
    fprintf(stderr,"LG: destino alem da nova duracao, avanco nao reconhecido\n");
    falhas++;
  }

  procurarLonge();
  for (int i=0; i<=NV_SEEK_MAX; ++i) {
    eventoPayload("{\"errorCode\":700,\"errorText\":\"seek Failure\"}",sessao);
    if (i==NV_SEEK_MAX) break;
    assert(seekRetryEm);
    relogioTeste=seekRetryEm;
    eventoPayload("{\"currentTime\":120500}",sessao);
    eventoPayload("{\"currentTime\":120700}",sessao);
    assert(!video_webos_avancou());
    seekRetryEm=0;
    seekAgora(seekAlvo);
  }
  assert(video_seek_desistiu() && !seekEnvEm && !seekRetryEm);
  eventoPayload("{\"currentTime\":125000}",sessao);
  assert(!video_webos_avancou());
  eventoPayload("{\"currentTime\":125200}",sessao);
  if (!video_webos_avancou()) {
    fprintf(stderr,"LG: substituicao do destino apos recusa definitiva nao reconhecida\n");
    falhas++;
  }
  /* Outra ancora da mesma carga nao herda a recusa do destino anterior. */
  pthread_mutex_lock(&travaAmostra);
  cronNovoPonto(800.0);
  pthread_mutex_unlock(&travaAmostra);
  eventoPayload("{\"currentTime\":125400}",sessao);
  eventoPayload("{\"currentTime\":125600}",sessao);
  assert(!video_webos_avancou());
  /* Uma nova busca invalida a desistência anterior. */
  video_buscar(800.0);
  enviarSeekPendente(seekEm);
  eventoPayload("{\"currentTime\":125400}",sessao);
  eventoPayload("{\"currentTime\":125600}",sessao);
  assert(!video_webos_avancou());
  relogioTeste=0;

  /* O primeiro fallback do capitulo e a unica busca que pode ser poupada. */
  abrirRetomada(5.0);
  assert(strstr(carga_load,"\"playTime\":{\"start\":5000}"));
  eventoPayload("{\"loadCompleted\":{},\"playing\":{}}",sessao);
  video_buscar(5.0);
  eventoPayload("{\"currentTime\":5200}",sessao);
  enviarSeekPendente(seekEm);
  if (native_seek_calls) {
    fprintf(stderr,"LG: capitulo de 5 s confirmado sofreu outro seek\n");
    falhas++;
  }
  abrirRetomada(5.0);
  eventoPayload("{\"loadCompleted\":{},\"playing\":{}}",sessao);
  video_buscar(5.0);
  eventoPayload("{\"currentTime\":2100}",sessao);
  enviarSeekPendente(seekEm);
  assert(native_seek_calls==1 && native_seek_ms==5000);
  abrirRetomada(5.0);
  eventoPayload("{\"loadCompleted\":{},\"playing\":{}}",sessao);
  video_buscar(5.0);
  video_buscar(5.25);
  eventoPayload("{\"currentTime\":5000}",sessao);
  enviarSeekPendente(seekEm);
  assert(native_seek_calls==1 && native_seek_ms==5250);
  abrirRetomada(5.0);
  eventoPayload("{\"loadCompleted\":{},\"playing\":{}}",sessao);
  eventoPayload("{\"currentTime\":2100}",sessao);
  eventoPayload("{\"currentTime\":2300}",sessao);
  if (video_webos_avancou()) {
    fprintf(stderr,"LG: origem aceita como capitulo de 5 s\n");
    falhas++;
  }
  assert(!falhas);
}

static const char *fake_load_recusado(LSMessage *m) {
  (void)m;return "{\"returnValue\":false,\"errorCode\":7,\"errorText\":\"cannot open file:///media/usb/Filme.Secreto.mkv\"}";
}
int main(void) {
  /* Saved exact seconds go in the native load as milliseconds, inside the
   * measured transmission object and after the add-on headers. A plain open
   * keeps the old payload, and reconnects reuse the same direct-start shape. */
  bus=(LSHandle *)(uintptr_t)1;ligado=1;protetorLigado=1;modoLoad=0;
  lsCall=fake_captura_load;cargas_load=0;carga_load[0]=0;
  video_definir_cabecalhos("Referer: https://fixture.invalid/\nUser-Agent: FixturePlayer");
  assert(video_tocar_retomada("http://fixture.invalid/movie.mkv",1420.5,0.0));
  assert(cargas_load==1);
  assert(strstr(carga_load,"\"transmission\":{\"httpHeader\":{\"referer\":\"https://fixture.invalid/\",\"userAgent\":\"FixturePlayer\"},\"playTime\":{\"start\":1420500}},"));
  assert(movie_direct==1);
  carga_load[0]=0;
  assert(video_tocar("http://fixture.invalid/movie.mkv"));
  assert(!strstr(carga_load,"\"playTime\""));
  assert(movie_direct==0);
  carga_load[0]=0;
  assert(recarregarMesmaFonte(900.25,-1,-1,""));
  assert(strstr(carga_load,"\"playTime\":{\"start\":900250}"));
  video_definir_cabecalhos(NULL);
  carga_load[0]=0;
  assert(video_tocar_retomada("http://fixture.invalid/movie.mkv",122.25,0.0));
  assert(strstr(carga_load,"\"transmission\":{\"playTime\":{\"start\":122250}},"));
  testarRetomada();
  testarBuscaLonge();
  ligado=0;midia[0]=0;lsCall=NULL;pararSessao();

  /* #773: old webOS omits trackNum. Every entry must still be selectable:
   * numero -1 maps to setSubtitleEnable(false) in video_escolher_legenda,
   * which is the "Subtitles 0, all disabled" report. And the key search must
   * stay inside the entry object, never borrowing a sibling's trackNum. */
  lsCall=fake_leg_call;
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"subtitleTrackInfo\":[{\"language\":\"(null)\"},{\"language\":\"(null)\"}]}]}}",sessao);
  assert(nLeg==2 && faixaLeg[0].numero==0 && faixaLeg[1].numero==1);
  assert(!strcmp(faixaLeg[0].rotulo,"Legenda 1") && !strcmp(faixaLeg[1].rotulo,"Legenda 2"));
  /* Explicit ordinals are preserved exactly (and need no renumbering). */
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"subtitleTrackInfo\":[{\"trackNum\":3},{\"trackNum\":5}]}]}}",sessao);
  assert(nLeg==2 && faixaLeg[0].numero==3 && faixaLeg[1].numero==5);
  /* Mixed: an entry without the key must NOT inherit the sibling's 5. */
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"subtitleTrackInfo\":[{\"language\":\"x\"},{\"trackNum\":5}]}]}}",sessao);
  assert(nLeg==2 && faixaLeg[0].numero==-1 && faixaLeg[1].numero==5);
  /* Every invalid shape is refused; with none valid, positions apply. */
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"subtitleTrackInfo\":[{\"trackNum\":null},{\"trackNum\":\"x\"},{\"trackNum\":1.5},{\"trackNum\":-2},{\"trackNum\":99999999999}]}]}}",sessao);
  assert(nLeg==5 && faixaLeg[0].numero==0 && faixaLeg[1].numero==1 &&
         faixaLeg[2].numero==2 && faixaLeg[3].numero==3 && faixaLeg[4].numero==4);
  /* Mixed valid+invalid keeps the invalid at -1 (no guessed collision). */
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"subtitleTrackInfo\":[{\"trackNum\":2},{\"trackNum\":1.5},{\"trackNum\":7}]}]}}",sessao);
  assert(nLeg==3 && faixaLeg[0].numero==2 && faixaLeg[1].numero==-1 && faixaLeg[2].numero==7);
  /* Single entry and valid audio alongside subtitle numbering unchanged. */
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"audioTrackInfo\":[{\"codec\":\"aac\",\"channels\":2}],\"subtitleTrackInfo\":[{\"trackNum\":4}]}]}}",sessao);
  assert(nAudio==1 && !strcmp(faixaAudio[0].codec,"aac") && faixaAudio[0].numero==0);
  assert(nLeg==1 && faixaLeg[0].numero==4);
  /* Fallback ordinals are selectable: selectTrack index 1, no enable:false. */
  nLeg=0;
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"subtitleTrackInfo\":[{\"language\":\"(null)\"},{\"language\":\"(null)\"}]}]}}",sessao);
  bus=(LSHandle *)(uintptr_t)1;
  ligado=1;snprintf(midia,sizeof midia,"leg773-media");leg_calls=0;
  video_escolher_legenda(1);
  assert(legAtual==1 && leg_calls==2);
  assert(strstr(leg_payloads[0],"setSubtitleEnable|") && strstr(leg_payloads[0],"\"enable\":true"));
  assert(strstr(leg_payloads[1],"selectTrack|") && strstr(leg_payloads[1],"\"index\":1"));
  /* A still-invalid entry selects nothing; it disables instead. */
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"subtitleTrackInfo\":[{\"trackNum\":2},{\"language\":\"x\"}]}]}}",sessao);
  leg_calls=0;video_escolher_legenda(1);
  assert(legAtual==-1 && leg_calls==1);
  assert(strstr(leg_payloads[0],"setSubtitleEnable|") && strstr(leg_payloads[0],"\"enable\":false"));
  ligado=0;midia[0]=0;nLeg=0;lsCall=NULL;

  /* #625: successful load must start playback before track discovery.
   * TS and HLS both use this callback; native default tracks need no selection. */
  lsPayload=fake_load_payload;lsCall=fake_startup_call;
  bus=(LSHandle *)(uintptr_t)1;protetorLigado=1;
  for (int mode=0;mode<=2;mode++) {
    modoLoad=mode;midia[0]=0;
    startup_selects=startup_plays=startup_subscribes=0;
    aoCarregar(NULL,NULL,(void *)(uintptr_t)sessao);
    assert(startup_selects == 0);
    assert(startup_plays == 1 && startup_subscribes == 1);
  }
  midia[0]=0;

  /* #701: a reload can reach loadCompleted before sourceInfo. The saved audio
   * row must survive that ordering and be applied when the track list arrives,
   * exactly once; otherwise the new pipeline silently stays on its default. The
   * seek already sent at loadCompleted is repeated after that late selectTrack,
   * because changing tracks restarts decoding. */
  ligado=1;snprintf(midia,sizeof midia,"late-audio-media");
  nAudio=nLeg=0;audioAtual=0;audioAoCarregar=1;audioInfoVisto=0;legAoCarregar=-1;legUrlAoCarregar[0]=0;
  recarregarPausa=0;posAoCarregar=1800.0;audioPosDepoisSeg=-1.0;
  native_audio_calls=0;native_audio_index=-1;native_seek_calls=0;native_seek_ms=-1;lsCall=fake_native_audio;
  eventoPayload("{\"loadCompleted\":{}}",sessao);
  assert(audioAoCarregar==1 && native_audio_calls==0);
  assert(native_seek_calls==1 && native_seek_ms==1800000);
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"audioTrackInfo\":[{\"language\":\"en\",\"codec\":\"aac\",\"channels\":2},{\"language\":\"pt\",\"codec\":\"ac3\",\"channels\":6}],\"subtitleTrackInfo\":[]}]}}",sessao);
  assert(audioAoCarregar==-1 && audioAtual==1);
  assert(native_audio_calls==1 && native_audio_index==1);
  assert(native_seek_calls==2 && native_seek_ms==1800000);
  assert(audioPosDepoisSeg==-1.0);
  /* When the reload seek is only scheduled, the late selectTrack cancels that
   * timer and sends the same command once, after the track change. */
  nAudio=nLeg=0;audioAtual=0;audioAoCarregar=1;audioInfoVisto=0;
  recarregarPausa=-1;posAoCarregar=1800.0;audioPosDepoisSeg=-1.0;
  seekEm=seekEnvEm=seekRetryEm=0;seekAlvo=0.0;
  native_audio_calls=0;native_audio_index=-1;native_seek_calls=0;native_seek_ms=-1;
  eventoPayload("{\"loadCompleted\":{}}",sessao);
  assert(native_seek_calls==0 && seekEm && seekAlvo==1800.0);
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"audioTrackInfo\":[{\"language\":\"en\",\"codec\":\"aac\",\"channels\":2},{\"language\":\"pt\",\"codec\":\"ac3\",\"channels\":6}],\"subtitleTrackInfo\":[]}]}}",sessao);
  assert(native_audio_calls==1 && native_audio_index==1);
  assert(native_seek_calls==1 && native_seek_ms==1800000);
  assert(!seekEm && !seekRetryEm && audioPosDepoisSeg==-1.0);
  /* The ordering that already worked (list first, loadCompleted second) still
   * selects the same row once, not twice, and does not repeat the seek. */
  nAudio=nLeg=0;audioAtual=0;audioAoCarregar=1;audioInfoVisto=0;
  recarregarPausa=0;posAoCarregar=1800.0;audioPosDepoisSeg=-1.0;
  native_audio_calls=0;native_audio_index=-1;native_seek_calls=0;native_seek_ms=-1;
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"audioTrackInfo\":[{\"language\":\"en\",\"codec\":\"aac\",\"channels\":2},{\"language\":\"pt\",\"codec\":\"ac3\",\"channels\":6}],\"subtitleTrackInfo\":[]}]}}",sessao);
  eventoPayload("{\"loadCompleted\":{}}",sessao);
  assert(audioAoCarregar==-1 && audioAtual==1);
  assert(native_audio_calls==1 && native_audio_index==1);
  assert(native_seek_calls==1 && native_seek_ms==1800000);
  /* A seek the user makes before the late list wins over replaying the reload
   * target after selectTrack. */
  nAudio=nLeg=0;audioAtual=0;audioAoCarregar=1;audioInfoVisto=0;
  recarregarPausa=0;posAoCarregar=1800.0;audioPosDepoisSeg=-1.0;
  native_audio_calls=0;native_audio_index=-1;native_seek_calls=0;native_seek_ms=-1;
  eventoPayload("{\"loadCompleted\":{}}",sessao);
  assert(native_seek_calls==1 && native_seek_ms==1800000 && audioPosDepoisSeg==1800.0);
  video_buscar(1900.0);
  assert(audioPosDepoisSeg==-1.0);
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"audioTrackInfo\":[{\"language\":\"en\",\"codec\":\"aac\",\"channels\":2},{\"language\":\"pt\",\"codec\":\"ac3\",\"channels\":6}],\"subtitleTrackInfo\":[]}]}}",sessao);
  assert(native_audio_calls==1 && native_audio_index==1);
  assert(native_seek_calls==1 && native_seek_ms==1800000);
  seekEm=seekEnvEm=seekRetryEm=0;
  audioAoCarregar=-1;ligado=0;midia[0]=0;nAudio=0;native_audio_calls=0;native_seek_calls=0;lsCall=NULL;

  /* OLED A1: LG rejects DTS and returns an empty string, followed by a video
   * array. That video must never become a fake H264 audio track. */
  eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"numAudioTracks\":0,\"audioTrackInfo\":\"\",\"videoTrackInfo\":[{\"codec\":\"H264\"}],\"subtitleTrackInfo\":\"\"}]}}",sessao);
  assert(nAudio == 0 && nLeg == 0);
  MkvFaixa tracks[3] = {
    {.numero=1,.tipo=1,.codec="V_MPEG4/ISO/AVC"},
    {.numero=2,.tipo=2,.codec="A_DTS",.nome="DTS-HD Master Audio",.canais=6},
    {.numero=3,.tipo=17,.codec="S_HDMV/PGS"}
  };
  eventoPayload("{\"error\":{\"errorCode\":200,\"errorText\":\"Audio Codec Not Supported\"}}",sessao);
  assert(audioNaoSup && !video_faixa_dts(video_audio(audioAtual)));
  completarAudioMkv(tracks,3);
  assert(nAudio == 1 && audioAtual == 0 && video_faixa_dts(video_audio(0)) > 0);
  assert(audioNaoSup && video_faixa_dts(video_audio(audioAtual))); /* fallback trigger */
  assert(!strcmp(faixaAudio[0].codec,"dts") && faixaAudio[0].canais == 6);
  assert(faixaAudio[0].stream_index == -1 && faixaAudio[0].stream_id == -1);
  /* Empty arrays also stay empty; multiple hidden tracks are ambiguous. */
  eventoPayload("{\"sourceInfo\":{\"audioTrackInfo\":[],\"videoTrackInfo\":[{\"codec\":\"H264\"}],\"subtitleTrackInfo\":[]}}",sessao);
  assert(nAudio == 0 && nLeg == 0);
  tracks[2] = (MkvFaixa){.tipo=2,.codec="A_DTS"};
  completarAudioMkv(tracks,3);assert(nAudio == 0);
  /* Error 200 also covers TrueHD; it must not trigger a DTS conversion. */
  snprintf(tracks[1].codec,sizeof tracks[1].codec,"A_TRUEHD");
  snprintf(tracks[1].nome,sizeof tracks[1].nome,"TrueHD");
  completarAudioMkv(tracks,2);assert(nAudio == 1 && !video_faixa_dts(video_audio(0)));
  /* Real native audio remains authoritative; iteration stops at the array. */
  eventoPayload("{\"sourceInfo\":{\"audioTrackInfo\":[{\"codec\":\"aac\",\"channels\":2}],\"videoTrackInfo\":[{\"codec\":\"H264\"}],\"subtitleTrackInfo\":[]}}",sessao);
  assert(nAudio == 1 && !strcmp(faixaAudio[0].codec,"aac"));
  completarAudioMkv(tracks,2);assert(!strcmp(faixaAudio[0].codec,"aac"));
  nAudio = nLeg = 0; audioNaoSup = 0;

  /* Native DTS is preferred even with fallback enabled. An unsupported error
   * from another track must not follow the user onto a compatible DTS track. */
  ligado=1;snprintf(midia,sizeof midia,"native-media");nAudio=2;audioAtual=0;
  snprintf(faixaAudio[0].codec,sizeof faixaAudio[0].codec,"eac3");
  snprintf(faixaAudio[1].codec,sizeof faixaAudio[1].codec,"dts");
  faixaAudio[0].numero=0;faixaAudio[1].numero=1;dtsHabilitado=1;
  lsCall=fake_native_audio;
  eventoPayload("{\"errorCode\":200,\"errorText\":\"Audio Codec Not Supported\"}",sessao);
  assert(audioNaoSup && !dtsSessao);
  video_escolher_audio(0);assert(audioNaoSup); /* same rejected track */
  video_escolher_audio(1);
  assert(audioAtual==1 && !audioNaoSup && !dtsSessao && native_audio_calls==2);
  eventoPayload("{\"playing\":{},\"currentTime\":1000,\"errorCode\":0,\"errorText\":\"No Error\"}",sessao);
  assert(video_tocando() && !audioNaoSup && !dtsSessao);
  eventoPayload("{\"errorCode\":200,\"errorText\":\"Audio Codec Not Supported\"}",sessao);
  assert(audioNaoSup); /* a fresh DTS failure still permits fallback */
  audioNaoSup=0;dtsHabilitado=0;ligado=0;nAudio=0;midia[0]=0;posSeg=0;tocando=0;lsCall=NULL;

  /* Source stages have no detail field. Logging them must not read or print
   * uninitialized stack data, as seen in the full TV startup log. */
  FILE *stage_log=tmpfile();assert(stage_log);
  fflush(stdout);int saved_stdout=dup(fileno(stdout));assert(saved_stdout>=0);
  assert(dup2(fileno(stage_log),fileno(stdout))>=0);
  assert(logDtsStage("{\"dtsStage\":{\"name\":\"worker-rate\",\"detail\":\"ready=1\"}}"));
  assert(logDtsStage("{\"dtsStage\":{\"name\":\"source-open-requested\"}}"));
  assert(logDtsStage("{\"dtsStage\":{\"name\":\"source-opened\"}}"));
  fflush(stdout);rewind(stage_log);char stage_text[256]={0};
  assert(fread(stage_text,1,sizeof stage_text-1,stage_log)>0);
  assert(dup2(saved_stdout,fileno(stdout))>=0);close(saved_stdout);fclose(stage_log);
  assert(!strcmp(stage_text,"[dts] stage=worker-rate ready=1\n[dts] stage=source-open-requested \n[dts] stage=source-opened \n"));
  acbCriar=fake_create;acbIniciar=fake_init;acbDestruir=fake_destroy;acbFinalizar=fake_finalize;
  acbSink=fake_sink;acbMidia=fake_media;acbEstado=fake_state;acbJanela=fake_window;acbConectar=fake_connect;
  acbVideoData=acbAudioData=fake_data;
  assert(acbConfigurarTipo(dtsSessao != NULL) && init_type==0 && creates==1);long original=acb;
  dtsSessao=(DtsPlayback *)(uintptr_t)1;bindVivo=1;
  assert(!acbConfigurarTipo(dtsSessao != NULL) && acb==original && creates==1 && destroys==0);
  bindVivo=0;assert(acbConfigurarTipo(dtsSessao != NULL) && init_type==10 && creates==2 && finalizes==1 && destroys==1);
  assert(acbConfigurarTipo(dtsSessao != NULL) && creates==2); // stable playback must not recreate each frame
  dtsSessao=NULL;assert(acbConfigurarTipo(dtsSessao != NULL) && init_type==0 && creates==3);
  tipoJogadorManual=1;tipoJogador=4;dtsSessao=(DtsPlayback *)(uintptr_t)1;
  assert(acbConfigurarTipo(dtsSessao != NULL) && init_type==4);dtsSessao=NULL;assert(acbConfigurarTipo(dtsSessao != NULL) && init_type==4);
  tipoJogadorManual=0;tipoJogador=0;assert(acbConfigurarTipo(dtsSessao != NULL));
  init_ok=0;dtsSessao=(DtsPlayback *)(uintptr_t)1;
  assert(!acbConfigurarTipo(dtsSessao != NULL) && !acb);int before=creates;
  assert(!acbConfigurarTipo(dtsSessao != NULL) && creates==before); // no 60Hz failure/recreation loop
  init_ok=1;dtsSessao=NULL;assert(acbConfigurarTipo(dtsSessao != NULL));

  sessao=7;snprintf(midia,sizeof midia,"old-media");AcbBind *b=snapshot();
  sessao=8;snprintf(midia,sizeof midia,"new-media");bindVivo=1;prenderPlano(b);
  assert(!bindAtivo() && !media_calls && !state_calls && !windows && !connects);
  // A new native ID can also appear within the same source session.
  reset_calls();b=snapshot();snprintf(midia,sizeof midia,"replacement-id");bindVivo=1;prenderPlano(b);
  assert(!media_calls && !state_calls);
  // Changing generation during a sleep must stop before the next native stage.
  reset_calls();b=snapshot();change_at_sleep=1;bindVivo=1;prenderPlano(b);
  assert(media_calls==1 && !state_calls && !connects && !windows);
  // A current snapshot binds normally and retains the captured identity.
  reset_calls();b=snapshot();bindVivo=1;prenderPlano(b);
  assert(media_calls==1 && !strcmp(bound_media,"new-media") && state_calls==2 && connects==1 && windows==1);
  assert(!bindAtivo());

  /* loadCompleted may be drained in a pump which sampled prepared=false.
   * The next pump resets readiness for revision 1; there is no second event.
   * The durable native-loaded snapshot must still schedule the video bind. */
  DtsPlaybackStatus st = {.prepared=1, .revision=1, .native_loaded=1};
  snprintf(st.media_id,sizeof st.media_id,"dts-media");
  snprintf(midia,sizeof midia,"dts-media");
  pronto=0;bindPendente=0;
  sincronizarPlanoDts(&st);
  assert(pronto && bindPendente);
  reset_calls();b=snapshot();bindPendente=0;bindVivo=1;prenderPlano(b);
  assert(media_calls==1 && connects==1 && windows==1);
  sincronizarPlanoDts(&st);
  assert(pronto && !bindPendente); // stable pumps do not continually rebind

  /* Late native ID, after load readiness, must also bind exactly once. */
  midia[0]=st.media_id[0]=0;pronto=0;bindPendente=0;
  sincronizarPlanoDts(&st);assert(pronto && !bindPendente);
  snprintf(st.media_id,sizeof st.media_id,"late-dts-media");
  sincronizarPlanoDts(&st);assert(pronto && bindPendente);
  assert(!strcmp(midia,"late-dts-media"));

  /* A replacement Load must not bind until its own completion is observed. */
  st.native_loaded=0;
  snprintf(st.media_id,sizeof st.media_id,"replacement-dts-media");
  sincronizarPlanoDts(&st);assert(!pronto && !bindPendente);
  st.native_loaded=1;
  sincronizarPlanoDts(&st);assert(pronto && bindPendente);
  /* webOS 6 uses an exported window without ACB. Native callbacks may all
   * arrive while Load is executing, before prepared metadata is published. */
  acb=0;snprintf(expWin,sizeof expWin,"webos6-window");sdlExpJanela=fake_exported_window;
  dtsSessao=(DtsPlayback *)(uintptr_t)1;dtsRevisao=0;dtsLegAntes=-1;
  pronto=tocando=0;dimensoesInvalidar();midia[0]=0;bindPendente=0;
  memset(&pump_status,0,sizeof pump_status);
  pump_events[0]="{\"videoInfo\":{\"width\":1920,\"height\":1080,\"hdrType\":\"HDR10\"}}";
  pump_events[1]="{\"loadCompleted\":{}}";
  pump_events[2]="{\"playing\":{}}";
  pump_count=3;pump_read=0;
  bombearDts();assert(pump_read==0 && !video_pronto() && !video_decoder_anunciou());
  pump_status.prepared=pump_status.native_loaded=pump_status.revision=1;
  pump_status.info.width=1920;pump_status.info.height=1080;
  snprintf(pump_status.media_id,sizeof pump_status.media_id,"exported-dts-media");
  bombearDts();
  assert(pump_read==3 && video_pronto() && video_tocando() && video_decoder_anunciou());
  assert(!strcmp(vidHdr,"HDR10") && exported_windows>0 && !bindPendente);
  assert(video_webos_hdr_observado() && !strcmp(video_webos_hdr_observado(),"HDR10"));
  bombearDts();
  assert(video_pronto() && video_tocando() && video_decoder_anunciou());
  assert(!strcmp(vidHdr,"HDR10"));
  /* A stall recovery publishes a new native generation in the same source
   * session. Its early events must survive the metadata reset too. */
  pump_status.prepared=pump_status.native_loaded=0;
  pump_status.media_id[0]=0;pump_read=0;
  int old_windows=exported_windows;
  bombearDts();assert(pump_read==0 && exported_windows==old_windows);
  pump_status.prepared=pump_status.native_loaded=1;pump_status.revision=2;
  snprintf(pump_status.media_id,sizeof pump_status.media_id,"recovered-dts-media");
  bombearDts();
  assert(pump_read==3 && dtsRevisao==2 && !strcmp(midia,"recovered-dts-media"));
  assert(video_pronto() && video_tocando() && video_decoder_anunciou());
  assert(!strcmp(vidHdr,"HDR10") && exported_windows>old_windows);
  old_windows=exported_windows;bombearDts();assert(exported_windows==old_windows);
  /* DV audio memory keeps the whole source URL, tail included (upstream
   * c83c81d4 regression, adapted to this fixture's pump). */
  pump_count=pump_read=0;dtsModoDv=1;
  memset(urlAtual,'a',NV_MEDIA_URL_MAX-1);memcpy(urlAtual,"https://fixture.invalid/",24);
  urlAtual[NV_MEDIA_URL_MAX-2]='z';urlAtual[NV_MEDIA_URL_MAX-1]=0;
  snprintf(vidHdr,sizeof vidHdr,"DolbyVision");
  pump_status.revision=3;pump_status.load_revision=3;
  pump_status.info.n_tracks=1;pump_status.info.audio_stream=9;
  pump_status.info.tracks[0]=(DtsTrack){.kind=DTS_AUDIO,.stream_index=9,.channels=6};
  strcpy(pump_status.info.tracks[0].codec,"ac3");
  bombearDts();
  assert(nAudio==1 && audioAtual==0 && faixaAudio[0].stream_index==9);
  assert(strlen(dvMemUrl)==NV_MEDIA_URL_MAX-1 && !strcmp(dvMemUrl,urlAtual));
  assert(dvMemOrd==0);
  urlAtual[NV_MEDIA_URL_MAX-2]='y';assert(strcmp(dvMemUrl,urlAtual));
  urlAtual[NV_MEDIA_URL_MAX-2]='z';dtsModoDv=0;

  assert(!video_webos_hdr_observado());
  eventoPayload("{\"sourceInfo\":{\"hdrType\":\"DolbyVision\"}}",sessao);
  assert(!video_webos_hdr_observado());
  eventoPayload("{\"videoInfo\":{\"hdrType\":\"DolbyVision\"}}",sessao-1);
  assert(!video_webos_hdr_observado());
  eventoPayload("{\"videoInfo\":{\"other\":{\"hdrType\":\"DolbyVision\"}}}",sessao);
  assert(!video_webos_hdr_observado());
  eventoPayload("{\"videoInfo\": { \"hdrType\": \"DolbyVision\" }}",sessao);
  assert(video_webos_hdr_observado() && !strcmp(video_webos_hdr_observado(),"Dolby Vision"));
  dvPedido=1;
  eventoPayload("{\"videoInfo\":{\"hdrType\":\"HDR10\"}}",sessao);
  assert(video_webos_hdr_observado() && !strcmp(video_webos_hdr_observado(),"HDR10"));
  eventoPayload("{\"videoInfo\":{\"hdrType\":\"none\"}}",sessao);
  assert(!video_webos_hdr_observado());
  eventoPayload("{\"videoInfo\":{\"hdrType\":\"HDR10\"}}",sessao);
  eventoPayload("{\"endOfStream\":{}}",sessao);
  assert(!video_webos_hdr_observado());
  terminou=0;
  dtsSessao=NULL;
  pararSessao();
  assert(!video_webos_hdr_observado());

  expWin[0] = 0;
  pararAntesDePublicar = 1;
  eventoPayload("{\"videoInfo\":{\"width\":3840,\"height\":1606}}", sessao);
  assert(!pararAntesDePublicar);
  assert(!video_decoder_anunciou() && video_largura()==0 && video_altura()==0);
  conferirVideoData(1920, 1080);

  /* #701 bench boundary: video_janela_fonte passes source+destination through
   * to AcbAPI_setCustomDisplayWindow without knowing whether the source size
   * belongs to the current decoder. A stale 1920x1080 "full frame" is thus
   * passed verbatim even when the real new frame will be 3840x1606. */
  acb=777;snprintf(midia,sizeof midia,"rect-media");ligado=1;semUms=0;
  fonX=-1;dstX=-1;janX=janY=janW=janH=0;dimensoesPublicar(sessao,3840,1606,1);
  acbJanela=fake_window;acbJanelaCustom=fake_window_custom;
  windows=custom_windows=0;
  video_janela_fonte(0,0,1920,1080,0,139,1920,803);
  assert(custom_windows==1 && cw_sx==0 && cw_sy==0 && cw_sw==1920 && cw_sh==1080);
  assert(cw_dx==0 && cw_dy==139 && cw_dw==1920 && cw_dh==803);
  assert(fonX==0 && fonW==1920 && fonH==1080 && dstY==139 && dstH==803);
  /* A simple window is a different backend call: it carries only destination
   * and clears the module's custom source/destination cache. Existing TV
   * measurements in this file's production comments say this simple window
   * over a crop restores the whole frame; this bench proves the boundary and
   * cache transition, not the physical scaler. */
  video_janela(0,139,1920,803);
  assert(windows==1 && custom_windows==1 && fonX<0 && dstX<0);
  assert(janX==0 && janY==139 && janW==1920 && janH==803);

  /* #701 review race: a new playback session invalidates the dimensions of
   * the previous decoder. Even if a reader still sees the old decoder flag in
   * flight, width/height are invalid and cannot be mistaken for the old frame. */
  dimensoesPublicar(sessao,3840,1606,1);
  assert(video_largura()==3840 && video_altura()==1606 && video_decoder_anunciou());
  dimensoesInvalidar();
  assert(video_largura()==0 && video_altura()==0 && !video_decoder_anunciou());
  /* The next normal videoInfo publishes the complete new pair before opening
   * the decoder flag consumed by the player. */
  eventoPayload("{\"videoInfo\":{\"width\":3840,\"height\":1606,\"hdrType\":\"none\"}}",sessao);
  assert(video_decoder_anunciou() && video_largura()==3840 && video_altura()==1606);
  conferirVideoData(3840, 1606);
  eventoPayload("{\"videoInfo\":{\"hdrType\":\"HDR10\"}}",sessao);
  assert(video_decoder_anunciou() && video_largura()==3840 && video_altura()==1606);
  /* A metadata-only videoInfo does not resurrect dimensions from the previous
   * title: without both current dimensions the player stays on simple window. */
  dimensoesInvalidar();
  eventoPayload("{\"videoInfo\":{\"hdrType\":\"HDR10\"}}",sessao);
  assert(video_decoder_anunciou() && video_largura()==0 && video_altura()==0);
  conferirVideoData(1920, 1080);
  eventoPayload("{\"videoInfo\":{\"width\":3840}}", sessao);
  conferirVideoData(3840, 1080);
  dimensoesInvalidar();
  eventoPayload("{\"videoInfo\":{\"height\":1606}}", sessao);
  conferirVideoData(1920, 1606);

  /* Two writers stand for the Luna callback thread and the DTS pump touching
   * the same publication path. The coherent snapshot must never mix one
   * writer's width with the other's height, nor report decoder=1 on the zeroed
   * invalidation state. */
  dimensoesInvalidar();
  { pthread_t e1, e2, leitor;
    assert(pthread_create(&e1, NULL, escritorDimensoes, (void *)(uintptr_t)0) == 0);
    assert(pthread_create(&e2, NULL, escritorDimensoes, (void *)(uintptr_t)1) == 0);
    assert(pthread_create(&leitor, NULL, leitorDimensoes, NULL) == 0);
    assert(pthread_join(e1, NULL) == 0);
    assert(pthread_join(e2, NULL) == 0);
    assert(pthread_join(leitor, NULL) == 0); }
  dimensoesInvalidar();

  /* If the backend rejects the crop, this session stops retrying crop: the
   * first failure falls back to a simple window and later crop requests do not
   * reach AcbAPI_setCustomDisplayWindow again. */
  fonX=-1;dstX=-1;janX=janY=janW=janH=0;semUms=0;
  windows=custom_windows=0;custom_falha=1;
  video_janela_fonte(0,0,1920,1080,0,139,1920,803);
  assert(custom_windows==1 && windows==1 && semUms==1);
  custom_falha=0;
  video_janela_fonte(0,0,960,540,0,139,1920,803);
  assert(custom_windows==1 && semUms==1);
  acbJanelaCustom=NULL;acb=0;ligado=0;midia[0]=0;

  /* O30: um arquivo do aparelho nao agenda sonda de rede, nao e candidato a DV e o
   * que o uMS repete dele nao vai para o registro. http e o controle. */
  { static const char *const fontes[]={"http://fixture.invalid/movie.mkv","file:///media/usb/Filme.Secreto.mkv","/media/usb/Filme.Secreto.mkv"};
    char linha[512];
    for (int i=0;i<3;i++) {
      snprintf(urlAtual,sizeof urlAtual,"%s",fontes[i]);
      fonteMp4=0;mkvPendente=0;fioMkvVivo=0;dtsSessao=0;
      eventoPayload("{\"sourceInfo\":{\"programInfo\":[{\"subtitleTrackInfo\":[{\"trackNum\":3}]}]}}",sessao);
      assert(mkvPendente==(i==0));
      mkvPendente=1;assert((video_mkv_sondado()==2)==(i!=0));mkvPendente=0;
    }
    dvPedido=1;dvNaTv=1;nv_dts_edid_test_webos_major=6;
    assert(video_dv_candidato(fontes[0]));
    assert(!video_dv_candidato(fontes[1]) && !video_dv_candidato(fontes[2]));
    dvPedido=0;dvNaTv=0;
    snprintf(urlAtual,sizeof urlAtual,"%s",fontes[1]);
    FILE *cap=tmpfile();assert(cap);fflush(stdout);
    int antes=dup(1);assert(antes>=0 && dup2(fileno(cap),1)==1);
    eventoPayload("{\"error\":{\"errorText\":\"cannot open file:///media/usb/Filme.Secreto.mkv\",\"errorCode\":7}}",sessao);
    lsPayload=fake_load_recusado;
    aoCarregar(NULL,NULL,(void *)(uintptr_t)(sessao+1));   /* ja trocado */
    aoCarregar(NULL,NULL,(void *)(uintptr_t)sessao);
    fflush(stdout);dup2(antes,1);close(antes);rewind(cap);
    while (fgets(linha,sizeof linha,cap)) { fputs(linha,stdout); assert(!strstr(linha,"Secreto")); }
    fclose(cap);
    assert(!strstr(video_erro_texto(),"Secreto"));
    urlAtual[0]=0; }

  puts("webOS ACB dispatch snapshot, stale generations, deferred VIDEO/MSE transitions, overrides and failed-init retry, early webOS 6 exported-window events and replacement pipeline tests passed");
  return 0;
}
