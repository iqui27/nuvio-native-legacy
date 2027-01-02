#define _POSIX_C_SOURCE 200809L
#include "dts/dts_playback.h"
#include "dts/dts_audio_codec.h"
#include "dts/dts_engine.h"
#include "dts/dts_pipeline.h"
#include "dts/dts_iec61937.h"
#include "mediaurl.h"
#include <assert.h>
#include <stdatomic.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
/* Real controller, fake engine/native boundary. No HTTP, TV or UV/uMS.
 * NV_DTS_REAL_SUBTITLES links the production FFmpeg subtitle decoder. */
#ifdef NV_DTS_REAL_SUBTITLES
#include <libavcodec/avcodec.h>
#include "dts_pgs_packet.h"
static atomic_int pgs_ready;
#endif
static pthread_mutex_t fixture = PTHREAD_MUTEX_INITIALIZER;
static int scenario, subtype_title_mode, opens, loads, creates, destroys, nexts, accepted, feeds, plays, pauses, seeks, flushes, eoses, audio_swaps;
static int last_stream, backpressure_left, pending_serial, bad_retry, last_audio_stream;
static int resume_requires_reload;
static double last_seek, last_open_target, last_audio_target;
static int core_opens, volumes, last_volume, sub_decoded, sub_created, sub_destroyed, seek_rendered;
static int64_t last_sub_pts;
static atomic_int allow_decode_failure, transport_stalled, release_transport, stall_transport;
static atomic_int jam_native, native_full, seek_failure, refill_block, refill_blocked, refill_eof, no_clocks;
static atomic_int timestamp_fault, timestamp_fail_open, timestamp_block_open, timestamp_open_entered;
static atomic_int refill_info_barrier, refill_info_entered, refill_timestamp;
static atomic_int recovery_barrier, recovery_entered, refill_decode, freeze_fast_clock;
static atomic_int change_format, reposition_barrier, reposition_entered;
static int last_dv, late_dv_fixture;
static const char *hdr10_audio;
static atomic_int receiver_active;
static int receiver_probe(void) { return atomic_load(&receiver_active); }
static atomic_int last_audio_route_off;
static const char *expected_url="fixture://movie";
static int last_p7;
static int ext_swaps, ext_reject;
static double ext_position;
static int ext_offset, ext_track, ext_only, ext_speed;
static char ext_url[128], ext_lang[64];
static atomic_llong buffer_ready = 21*1048576LL, buffer_contiguous = 20*1048576LL;
void dts_engine_buffer_info(DtsEngine *e,DtsBufferInfo *out) {
 (void)e;
 *out=(DtsBufferInfo){.ready_bytes=atomic_load(&buffer_ready),.capacity_bytes=68*1048576LL,
                     .position=1048576,.total=300*1048576LL,.contiguous_bytes=atomic_load(&buffer_contiguous)};
}
static atomic_llong stall_wall_ns, refill_wall_ns;
static int third_load_playback_packets = 4;
static int64_t stall_tick_ns = INT64_C(100000000);
static int64_t frozen_clock, original_stall_clock;
static int64_t stall_audio_pts, stall_video_pts;
static int64_t fed_audio_pts, fed_video_pts;
static long fake_wall=100, fake_thread_cpu;
static void (*native_event)(void *,const char *);
static void *native_user;
enum { NORMAL, OPEN_FAIL, BACKPRESSURE, BLOCK_READ, EOF_MODE, MAPPING, MAPPING_BAD, SUBTITLES, CORE_RECOVERY, NO_CORE_FAIL, CPU_BUDGET, DELAYED_ID, PACING, SUSTAINED, SEEK_PREROLL, SEEK_SEGMENT, TIMESTAMP_ONCE, TIMESTAMP_REPEAT, TIMESTAMP_PAUSED, TIMESTAMP_CANCEL, NATIVE_STALL, NATIVE_REPEAT, NATIVE_NO_CLOCK, NATIVE_TRANSIENT, NATIVE_RECOVERY_NO_CLOCK, NATIVE_RECOVERY_UNLOADED, SUB_FLOOD, PGS_REAL, SEAMLESS, DV_STARTUP_NO_DTS, DV_SUBTYPE };
static atomic_int flush_failure;
static int timestampScenario(void) { return scenario>=TIMESTAMP_ONCE && scenario<=TIMESTAMP_CANCEL; }
struct DtsEngine { DtsMediaInfo info; atomic_int cancelled, interrupted; unsigned char packet[98304]; int serial, core, external, follow, automatch; double base; };
struct DtsPipeline { void (*event)(void *,const char *); void *user; int loaded, completed, running, flushed, audio_ready, video_ready, generation, packets, broken_segment; double target; };
static void nap(void) { struct timespec t={0,1000000};nanosleep(&t,NULL); }
void dts_test_refill_entry(void) {
 if(!atomic_load(&refill_info_barrier)) return;
 atomic_store(&refill_info_entered,1);
 while(atomic_load(&refill_info_barrier)) nap();
}
void dts_test_recovery_entry(void) {
 if(!atomic_load(&recovery_barrier)) return;
 atomic_store(&recovery_entered,1);
 while(atomic_load(&recovery_barrier)) nap();
}
static void emit(const char *json) {
 void (*cb)(void *,const char *);void *u;
 pthread_mutex_lock(&fixture);cb=native_event;u=native_user;pthread_mutex_unlock(&fixture);
 assert(cb);cb(u,json);
}
int dts_engine_available(void) { return 1; }
void dts_engine_p7_mapping(DtsEngine *e,int on) { (void)e; (void)on; }
void dts_engine_mp4_test(DtsEngine *e,int on) { (void)e;assert(on==!!hdr10_audio); }
int dts_engine_hdr10_base(DtsEngine *e) { (void)e;return !!hdr10_audio; }
void dts_engine_audio_route(DtsEngine *e,int t,int f,int o) { (void)e;(void)t;(void)f;atomic_store(&last_audio_route_off,o); }
int dts_engine_receiver_core(DtsEngine *e, int (*probe)(void), int core, double target) {
  (void)core; (void)target;
  if (probe) strcpy(e->info.audio_codec,probe()?NV_DTS_CORE_PCM:"aac");
  return 0;
}
void dts_engine_allow_p7(DtsEngine *e,int on) { (void)e; (void)on;
 last_p7=on;
}
void dts_engine_dv(DtsEngine *e,int on) { (void)e; last_dv=on; }
DtsEngine *dts_engine_create(void) { return calloc(1,sizeof(DtsEngine)); }
int dts_engine_open(DtsEngine *e,const char *url,const char *headers,int stream,int core,double target) {
 (void)headers;assert(!strcmp(url,expected_url));
 pthread_mutex_lock(&fixture);opens++;last_stream=stream;last_open_target=target;if(core)core_opens++;pthread_mutex_unlock(&fixture);
 if(scenario==OPEN_FAIL || atomic_load(&timestamp_fail_open) || atomic_load(&e->interrupted)) return -1;
 if(atomic_load(&timestamp_block_open)) {
  atomic_store(&timestamp_open_entered,1);
  while(!atomic_load(&e->cancelled)) nap();
  return -1;
 }
 memset(&e->info,0,sizeof e->info);strcpy(e->info.video_codec,"hevc");strcpy(e->info.audio_codec,"aac");
 e->info.width=1920;e->info.height=1080;e->info.audio_stream=stream<0?4:stream;e->info.channels=2;e->info.sample_rate=48000;
 if(hdr10_audio) {
  e->info.audio_stream=1;strcpy(e->info.audio_codec,hdr10_audio);strcpy(e->info.hdr,"PQ");
 } else if(late_dv_fixture) { e->info.dovi_profile=8;e->info.dovi_bl_present=e->info.dovi_rpu_present=1; }
 else if(last_dv) { e->info.dovi_profile=8;e->info.dovi_bl_present=e->info.dovi_rpu_present=1;strcpy(e->info.hdr,"DolbyVision"); }
 e->info.n_tracks=4;
 e->info.tracks[0]=(DtsTrack){.stream_index=0,.kind=DTS_VIDEO};
 e->info.tracks[1]=(DtsTrack){.stream_index=1,.kind=DTS_AUDIO,.channels=2};strcpy(e->info.tracks[1].codec,"aac");strcpy(e->info.tracks[1].language,"en");
 e->info.tracks[2]=(DtsTrack){.stream_index=4,.kind=DTS_AUDIO,.channels=6};strcpy(e->info.tracks[2].codec,"dts");strcpy(e->info.tracks[2].language,"pt");
 e->info.tracks[3]=(DtsTrack){.stream_index=9,.kind=DTS_AUDIO,.channels=2};strcpy(e->info.tracks[3].codec,"dts");strcpy(e->info.tracks[3].language,"ja");
 if(hdr10_audio)strcpy(e->info.tracks[1].codec,hdr10_audio);
 if(scenario==MAPPING_BAD) { e->info.tracks[4]=e->info.tracks[3];e->info.tracks[4].stream_index=10;e->info.n_tracks=5; }
 if(scenario==DV_STARTUP_NO_DTS) {
  e->info.n_tracks=3;
  e->info.tracks[0]=(DtsTrack){.stream_index=0,.kind=DTS_VIDEO};
  e->info.tracks[1]=(DtsTrack){.stream_index=1,.kind=DTS_AUDIO,.channels=6};strcpy(e->info.tracks[1].codec,"dts");strcpy(e->info.tracks[1].language,"en");
  e->info.tracks[2]=(DtsTrack){.stream_index=2,.kind=DTS_AUDIO,.channels=6};strcpy(e->info.tracks[2].codec,"ac3");strcpy(e->info.tracks[2].language,"en");
  e->info.audio_stream=stream<0?1:stream;
  strcpy(e->info.audio_codec,e->info.audio_stream==2?"ac3":"dts");
 }
 if(scenario==DV_SUBTYPE) {
  e->info.tracks[0]=(DtsTrack){.stream_index=0,.kind=DTS_VIDEO};
  if(subtype_title_mode==4 || subtype_title_mode==6 || subtype_title_mode==7 || subtype_title_mode==10 || subtype_title_mode==14 || subtype_title_mode==16) {
   e->info.n_tracks=3;
   e->info.tracks[1]=(DtsTrack){.stream_index=2,.kind=DTS_AUDIO,.channels=6};strcpy(e->info.tracks[1].codec,"dts");strcpy(e->info.tracks[1].language,"en");if(subtype_title_mode==6) strcpy(e->info.tracks[1].title,"DTS-HD MA (DTS core 5.1)"); else if(subtype_title_mode==7) strcpy(e->info.tracks[1].title,"DTS-HD 5.1"); else if(subtype_title_mode==10) strcpy(e->info.tracks[1].title,"DTS-HD 5.1 (high bitrate, 24-bit resolution)"); else if(subtype_title_mode==14) strcpy(e->info.tracks[1].title,"English 5.1 (DTS core)"); else if(subtype_title_mode==16) strcpy(e->info.tracks[1].title,"DTS-HD HRA 5.1"); else strcpy(e->info.tracks[1].title,"DTS 5.1");
   e->info.tracks[2]=(DtsTrack){.stream_index=3,.kind=DTS_AUDIO,.channels=6};strcpy(e->info.tracks[2].codec,"ac3");strcpy(e->info.tracks[2].language,"en");
   e->info.audio_stream=stream<0?2:stream;
  } else {
   e->info.n_tracks=4;
   e->info.tracks[1]=(DtsTrack){.stream_index=1,.kind=DTS_AUDIO,.channels=6};strcpy(e->info.tracks[1].codec,"dts");strcpy(e->info.tracks[1].language,"en");if(subtype_title_mode==15) strcpy(e->info.tracks[1].title,"DTS-HD HRA 5.1"); else if(subtype_title_mode==0) strcpy(e->info.tracks[1].title,""); else if(subtype_title_mode==2 || subtype_title_mode==3) strcpy(e->info.tracks[1].title,"English 5.1"); else if(subtype_title_mode==5 || subtype_title_mode==8) strcpy(e->info.tracks[1].title,"DTS 5.1"); else if(subtype_title_mode==9) strcpy(e->info.tracks[1].title,"DTS-HD HRA 5.1"); else if(subtype_title_mode==11) strcpy(e->info.tracks[1].title,"DTS-HD High  Resolution 5.1"); else if(subtype_title_mode==12) strcpy(e->info.tracks[1].title,"DTS 5.1"); else strcpy(e->info.tracks[1].title,"DTS core");
   e->info.tracks[2]=(DtsTrack){.stream_index=2,.kind=DTS_AUDIO,.channels=6};strcpy(e->info.tracks[2].codec,"dts");strcpy(e->info.tracks[2].language,"en");if(subtype_title_mode==15) strcpy(e->info.tracks[2].title,"DTS-HD MA 5.1"); else if(subtype_title_mode==0) strcpy(e->info.tracks[2].title,""); else if(subtype_title_mode==2) strcpy(e->info.tracks[2].title,"English 5.1"); else if(subtype_title_mode==5) strcpy(e->info.tracks[2].title,"DTS 5.1"); else if(subtype_title_mode==8) strcpy(e->info.tracks[2].title,"DTS-HD MA (DTS core 5.1)"); else if(subtype_title_mode==9 || subtype_title_mode==11) strcpy(e->info.tracks[2].title,"DTS 5.1"); else if(subtype_title_mode==12 || subtype_title_mode==13) strcpy(e->info.tracks[2].title,"DTS:X 7.1 (DTS core)"); else strcpy(e->info.tracks[2].title,"DTS-HD MA 5.1");
   e->info.tracks[3]=(DtsTrack){.stream_index=3,.kind=DTS_AUDIO,.channels=6};strcpy(e->info.tracks[3].codec,"ac3");strcpy(e->info.tracks[3].language,"en");
   e->info.audio_stream=stream<0?1:stream;
  }
  strcpy(e->info.audio_codec,"dts");
 }
 if(scenario==SUBTITLES || scenario==SUB_FLOOD || scenario==PGS_REAL || scenario==SEEK_SEGMENT || timestampScenario()) {
  e->info.tracks[4]=(DtsTrack){.stream_index=20,.kind=DTS_SUBTITLE};strcpy(e->info.tracks[4].codec,"srt");e->info.n_tracks=5;
 }
 e->core=core;e->base=target;e->serial=0;return 0;
}
const DtsMediaInfo *dts_engine_info(DtsEngine *e) { return &e->info; }
const void *dts_engine_subtitle_parameters(DtsEngine *e,int stream) {
 (void)e;
#ifdef NV_DTS_REAL_SUBTITLES
 static AVCodecParameters params;
 params.codec_type=AVMEDIA_TYPE_SUBTITLE;params.codec_id=AV_CODEC_ID_HDMV_PGS_SUBTITLE;
 e->serial=0;atomic_store(&pgs_ready,1);
#else
 static int params;
#endif
 return stream==20?&params:NULL;
}
int dts_engine_has_core(DtsEngine *e) { (void)e;return scenario==CORE_RECOVERY || scenario==CPU_BUDGET || atomic_load(&refill_decode); }
#ifndef NV_DTS_REAL_SUBTITLES
struct DtsSubtitles { int unused; };
DtsSubtitles *dts_subtitles_create(const void *params) {
 assert(params);pthread_mutex_lock(&fixture);sub_created++;pthread_mutex_unlock(&fixture);return calloc(1,sizeof(DtsSubtitles));
}
int dts_subtitles_decode(DtsSubtitles *s,const DtsFrame *f,DtsSubtitle *out) {
 static uint8_t pixels[16]={3,4,5,255};assert(s);
 out->rgba=pixels;out->w=2;out->h=2;
 out->canvas_w=1920;out->canvas_h=1080;out->start_ns=f->pts_ns;out->end_ns=f->pts_ns+1000000000;
 if(scenario==SUB_FLOOD) {
  /* 4K PGS-sized bitmaps nobody reads back: ~8 MB each, every 7th larger than
   * the whole 16 MB budget. */
  static uint8_t *big;static int n;
  if(!big) { big=calloc(1,2100u*2100u*4u);assert(big);big[0]=9; }
  out->rgba=big;out->canvas_w=3840;out->canvas_h=2160;
  if(++n%7) { out->w=1920;out->h=1100; } else { out->w=2100;out->h=2100; }
 }
 strcpy(out->text,"fixture cue");pthread_mutex_lock(&fixture);sub_decoded++;last_sub_pts=f->pts_ns;pthread_mutex_unlock(&fixture);return 1;
}
void dts_subtitles_flush(DtsSubtitles *s) { (void)s; }
void dts_subtitles_destroy(DtsSubtitles *s) {
 if(!s) return;
 pthread_mutex_lock(&fixture);sub_destroyed++;pthread_mutex_unlock(&fixture);free(s);
}
#endif
int dts_engine_next(DtsEngine *e,DtsFrame *f) {
#ifdef NV_DTS_REAL_SUBTITLES
 if(scenario==PGS_REAL && atomic_load(&pgs_ready) && e->serial==12) return 0;
#endif
 if(scenario==CPU_BUDGET) { fake_wall++;fake_thread_cpu++; }
 pthread_mutex_lock(&fixture);nexts++;pthread_mutex_unlock(&fixture);
 if(timestampScenario()) {
  if(scenario==TIMESTAMP_PAUSED && !e->serial && opens==1)
   while(!atomic_load(&timestamp_fault) && !atomic_load(&e->cancelled)) nap();
  if(atomic_exchange(&timestamp_fault,0)) return -1;
 }
 if(scenario==BLOCK_READ) { while(!atomic_load(&e->cancelled)) nap();return -1; }
 pthread_mutex_lock(&fixture);int already_paused=pauses>0;pthread_mutex_unlock(&fixture);
 if(scenario==SUSTAINED && already_paused && atomic_exchange(&timestamp_fault,0)) return -1;
 if(scenario==SUSTAINED && already_paused && atomic_exchange(&refill_eof,0)) return 0;
 if(scenario==SUSTAINED && atomic_load(&refill_block) && already_paused) {
  atomic_store(&refill_blocked,1);
  while(!atomic_load(&e->cancelled) && !atomic_load(&e->interrupted)) nap();
  atomic_store(&refill_block,0);
  return -1;
 }
 if(scenario==CORE_RECOVERY && !e->core)
  while(!atomic_load(&allow_decode_failure) && !atomic_load(&e->cancelled)) nap();
 if((scenario==CORE_RECOVERY && !e->core) ||
    scenario==NO_CORE_FAIL) return -1;
 if(scenario==EOF_MODE && e->serial==3) return 0;
 if(atomic_load(&e->cancelled)) return -1;
 if(scenario==SUSTAINED && atomic_load(&stall_transport)) {
  atomic_store(&transport_stalled,1);
  while(!atomic_load(&release_transport) && !atomic_load(&e->cancelled)) nap();
 }
 nap();e->serial++;e->packet[0]=(unsigned char)e->serial;
 if(scenario==SEAMLESS && !atomic_load(&freeze_fast_clock)) atomic_fetch_add(&stall_wall_ns,INT64_C(100000000));
 *f=(DtsFrame){.kind=DTS_AUDIO,.stream_index=e->info.audio_stream,.data=e->packet,.size=4,.pts_ns=(int64_t)(e->base*1000000000.0)+(int64_t)e->serial*100000000};
 if(scenario==NATIVE_STALL && e->base==0) f->pts_ns=INT64_C(303381000000)+(int64_t)e->serial*5000000;
 if(scenario==SUSTAINED) {
  f->kind=e->serial%2?DTS_AUDIO:DTS_VIDEO;
  f->pts_ns=((e->serial+1)/2)*INT64_C(100000000);
 }
 if(scenario==SEEK_PREROLL || scenario>=NATIVE_STALL) f->kind=e->serial%2?DTS_AUDIO:DTS_VIDEO;
 if(scenario==SEEK_SEGMENT) {
  f->kind=e->serial%2?DTS_VIDEO:DTS_AUDIO;
  if(f->kind==DTS_VIDEO) { f->size=95000;f->stream_index=0; }
  if(e->base==546.05 && e->serial==1) f->pts_ns=INT64_C(545503000000);
 }
 if(scenario==PACING && e->serial>70) {
  /* A clustered container puts 7 seconds of audio before the first video.
   * A per-stream cap on the sole pending packet would never reach that video. */
  if(e->serial<=131) { f->kind=DTS_VIDEO;f->pts_ns=(e->serial-70)*INT64_C(100000000); }
  else {
   f->kind=e->serial%2?DTS_AUDIO:DTS_VIDEO;
   f->pts_ns=(f->kind==DTS_AUDIO?INT64_C(7000000000):INT64_C(6100000000))+(e->serial-131)*INT64_C(100000000);
  }
 }
 if((scenario==SUBTITLES || scenario==SUB_FLOOD) && !(e->serial%2)) { f->kind=DTS_SUBTITLE;f->stream_index=20; }
#ifdef NV_DTS_REAL_SUBTITLES
 if(scenario==PGS_REAL && atomic_load(&pgs_ready) && !(e->serial%2)) {
  f->kind=DTS_SUBTITLE;f->stream_index=20;
  unsigned w=e->serial%4?3840:2,h=e->serial%4?2160:2;
  f->size=pgs_packet(e->packet,sizeof e->packet,w,h);
 }
#endif
 return 1;
}
int dts_engine_seek(DtsEngine *e,double target) {
 pthread_mutex_lock(&fixture);seeks++;last_seek=target;pthread_mutex_unlock(&fixture);
 if(atomic_load(&seek_failure)) return -1;
 e->base=target;e->serial=0;return 0;
}
int dts_engine_audio(DtsEngine *e,int stream,int core,double target) {
 pthread_mutex_lock(&fixture);audio_swaps++;last_audio_stream=stream;last_stream=stream;last_audio_target=target;if(core)core_opens++;pthread_mutex_unlock(&fixture);
 if(atomic_load(&seek_failure) || atomic_load(&e->interrupted)) return -1;
 if(atomic_load(&reposition_barrier)) {
  atomic_store(&reposition_entered,1);
  while(atomic_load(&reposition_barrier) && !atomic_load(&e->cancelled)) nap();
  if(atomic_load(&e->cancelled)) return -1;
 }
 e->info.audio_stream=stream;e->info.channels=2;
 snprintf(e->info.audio_codec,sizeof e->info.audio_codec,"%s",atomic_load(&change_format) && stream==9?"ac3":"aac");
 e->core=core;e->base=target;e->serial=0;return 0;
}
void dts_engine_cancel(DtsEngine *e) { atomic_store(&e->cancelled,1); }
void dts_engine_interrupt(DtsEngine *e,int on) { atomic_store(&e->interrupted,on); }
void dts_engine_destroy(DtsEngine *e) { free(e); }
/* Real controller, fake donor demux/native boundary. */
void dts_engine_external_audio(DtsEngine *e,const char *u,const char *h,const char *l,int o) { (void)h;(void)l;(void)o; e->external=u && u[0]; }
void dts_engine_external_audio_only(DtsEngine *e,int on) { (void)e;(void)on; }
void dts_engine_external_automatch(DtsEngine *e,int on) { e->automatch=on; }
void dts_engine_external_follow(DtsEngine *e,int on) { e->follow=on; }
int dts_engine_external_follow_poll(DtsEngine *e,int *s,int *ms) { (void)e;(void)s;(void)ms; return 0; }
static int ext_match_arms, ext_match_stops, ext_match_seq, ext_last_arm_seq, ext_last_stop_seq;
static int ext_relieve_calls, ext_relieve_ret, ext_relieve_jump_65;
int dts_engine_external_match_arm(DtsEngine *e) {
 (void)e; pthread_mutex_lock(&fixture); ext_match_arms++; ext_last_arm_seq=++ext_match_seq; pthread_mutex_unlock(&fixture); return 0;
}
void dts_engine_external_match_stop(DtsEngine *e) {
 (void)e; pthread_mutex_lock(&fixture); ext_match_stops++; ext_last_stop_seq=++ext_match_seq; pthread_mutex_unlock(&fixture);
}
int dts_engine_external_relieve(DtsEngine *e) {
 (void)e; pthread_mutex_lock(&fixture); ext_relieve_calls++; int r=ext_relieve_ret;
 if(r && ext_relieve_jump_65) { fake_wall+=65; ext_relieve_jump_65=0; }
 pthread_mutex_unlock(&fixture); return r;
}
int dts_engine_external_match_poll(DtsEngine *e,DtsMatchInfo *o) { (void)e;(void)o; return 0; }
int64_t dts_engine_external_bytes(DtsEngine *e,int64_t *t) { (void)e; if(t) *t=-1; return 0; }
int dts_engine_external_stream(DtsEngine *e) { (void)e; return -1; }
void dts_engine_subtitle_only(DtsEngine *e,int s) { (void)e; (void)s; }
static int ext_wakes, ext_failed_fixture;
int dts_engine_external_wake(DtsEngine *e) { (void)e; pthread_mutex_lock(&fixture); ext_wakes++; pthread_mutex_unlock(&fixture); return 1; }
int dts_engine_external_woken(DtsEngine *e) { (void)e; return 0; }
int dts_engine_external_failed(DtsEngine *e) { (void)e; pthread_mutex_lock(&fixture); int f=ext_failed_fixture; pthread_mutex_unlock(&fixture); return f; }
void dts_engine_external_mismatch(DtsEngine *e,int *c,int *s) { (void)e; *c=26; *s=0; }
int dts_engine_external_ratio_ppm(DtsEngine *e) { (void)e; return 0; }
int dts_engine_external_match_fine(DtsEngine *e) { (void)e; return 0; }
void dts_engine_external_match_track(DtsEngine *e,int s) { (void)e; (void)s; }
void dts_engine_external_map(DtsEngine *e,int n,const int64_t *i,const int *m) { (void)e; (void)n; (void)i; (void)m; }
static int ext_quiet_shifts;
int dts_engine_external_shift_quiet(DtsEngine *e,int o) { (void)e; pthread_mutex_lock(&fixture); ext_quiet_shifts++; ext_offset=o; pthread_mutex_unlock(&fixture); return 0; }
void dts_engine_external_offset(DtsEngine *e,int o) { (void)e;(void)o; }
int dts_engine_external_replace(DtsEngine *e,const char *u,const char *h,const char *l,int o,int t,int a,double p) {
 (void)h;assert(e->external && e->follow && e->automatch);
 pthread_mutex_lock(&fixture);ext_swaps++;ext_position=p;ext_offset=o;ext_track=t;ext_only=a;
 snprintf(ext_url,sizeof ext_url,"%s",u);snprintf(ext_lang,sizeof ext_lang,"%s",l);
 pthread_mutex_unlock(&fixture);
 if(ext_reject) return -1;
 e->base=p;e->serial=0;return 0;
}
int dts_engine_external_shift(DtsEngine *e,int o) { (void)e;(void)o; return 0; }
void dts_engine_external_speed(DtsEngine *e,int p) { (void)e;pthread_mutex_lock(&fixture);ext_speed=p;pthread_mutex_unlock(&fixture); }
void dts_engine_external_track(DtsEngine *e,int s) { (void)e;(void)s; }
void dts_engine_external_track_hint(DtsEngine *e,int s,const char *l,const char *c,int ch,const char *t) { (void)e;(void)s;(void)l;(void)c;(void)ch;(void)t; }
int dts_engine_prefetch(DtsEngine *e,double s) { (void)e;(void)s; return 0; }
void dts_engine_prefetch_tidy(DtsEngine *e) { (void)e; }
void dts_engine_reconnect(DtsEngine *e) { (void)e; }
const char *dts_engine_error(DtsEngine *e) {
 (void)e;if(atomic_load(&refill_timestamp)) return DTS_ENGINE_TIMESTAMP_DISCONTINUITY;
 if(timestampScenario()) return (opens>1 && atomic_load(&timestamp_fail_open)) ? "fixture reopen failure" : DTS_ENGINE_TIMESTAMP_DISCONTINUITY;
return scenario==CORE_RECOVERY || scenario==NO_CORE_FAIL || atomic_load(&refill_decode) ? "DTS decode fixture failure" : "fixture engine failure";
}
int dts_pipeline_available(int major) { (void)major;return 1; }
int dts_pipeline_resume_requires_reload(void) { return resume_requires_reload; }
DtsPipeline *dts_pipeline_create(const char *a,const char *w,int m,void (*cb)(void *,const char *),void *u) {
 (void)a;(void)w;(void)m;DtsPipeline *p=calloc(1,sizeof *p);p->event=cb;p->user=u;
 pthread_mutex_lock(&fixture);creates++;p->generation=creates;p->flushed=creates>1;native_event=cb;native_user=u;pthread_mutex_unlock(&fixture);return p;
}
int dts_pipeline_load(DtsPipeline *p,const DtsMediaInfo *m,double t) {
 (void)m; if(p->loaded) return 0;p->loaded=1;p->target=t;
 pthread_mutex_lock(&fixture);loads++;last_open_target=scenario==SEAMLESS?t:last_open_target;pthread_mutex_unlock(&fixture);return 1;
}
int dts_pipeline_feed(DtsPipeline *p,const DtsFrame *f) {
 assert(p->loaded);int refused=0;
 if(scenario==SEEK_SEGMENT && p->broken_segment && f->kind==DTS_VIDEO) return 0;
 if(scenario>=NATIVE_STALL &&
    ((scenario==NATIVE_REPEAT && p->packets >= (p->generation == 3 ? third_load_playback_packets : 4)) ||
     (scenario==NATIVE_RECOVERY_NO_CLOCK && p->generation>1 && p->packets>=1) ||
     (scenario==NATIVE_RECOVERY_UNLOADED && p->generation>1) ||
     (atomic_load(&jam_native) && p->generation==1))) {
  int full=atomic_fetch_add(&native_full,1)+1;
  if(scenario!=NATIVE_TRANSIENT || full<=30) {
   pthread_mutex_lock(&fixture);
   if(!original_stall_clock) { original_stall_clock=frozen_clock;stall_audio_pts=fed_audio_pts;stall_video_pts=fed_video_pts; }
   pthread_mutex_unlock(&fixture);
   atomic_fetch_add(&stall_wall_ns,stall_tick_ns);
   pthread_mutex_lock(&fixture);feeds++;pthread_mutex_unlock(&fixture);return 0;
  }
 }
 if(scenario==SUSTAINED && atomic_load(&jam_native)) {
  atomic_fetch_add(&native_full,1);
  pthread_mutex_lock(&fixture);feeds++;pthread_mutex_unlock(&fixture);return 0;
 }
 pthread_mutex_lock(&fixture);feeds++;
 if(backpressure_left) {
  if(pending_serial && pending_serial!=f->data[0]) bad_retry=1;
  pending_serial=f->data[0];backpressure_left--;refused=1;
 } else { accepted++;pending_serial=0;
  if(f->kind==DTS_AUDIO) fed_audio_pts=f->pts_ns;else fed_video_pts=f->pts_ns;
 }
 pthread_mutex_unlock(&fixture);
 if(refused) return 0;
 if(scenario==SEEK_PREROLL && p->flushed) {
  if(f->kind==DTS_AUDIO) p->audio_ready=1;else if(f->kind==DTS_VIDEO) p->video_ready=1;
  if(p->running && p->audio_ready && p->video_ready) {
   pthread_mutex_lock(&fixture);seek_rendered++;pthread_mutex_unlock(&fixture);
  }
 }
 if(!p->completed) { p->completed=1;p->event(p->user,"{\"loadCompleted\":{}}"); }
 if(scenario==SEEK_SEGMENT) {
  char clock[96];snprintf(clock,sizeof clock,"{\"currentTime\":{\"currentTime\":%lld}}",(long long)(f->pts_ns/1000000));
  pthread_mutex_lock(&fixture);frozen_clock=f->pts_ns;pthread_mutex_unlock(&fixture);
  p->event(p->user,clock);
 }
 if(scenario==SEAMLESS && !atomic_load(&no_clocks)) {
  char clock[96];snprintf(clock,sizeof clock,"{\"currentTime\":{\"currentTime\":%lld}}",(long long)(f->pts_ns/1000000));
  p->event(p->user,clock);
 }
 if(scenario>=NATIVE_STALL && scenario!=SEAMLESS) {
  p->packets++;
  if(!atomic_load(&no_clocks) && scenario!=NATIVE_NO_CLOCK &&
     !(scenario==NATIVE_RECOVERY_NO_CLOCK && p->generation>1)) {
   int64_t presented=f->pts_ns;
   if(scenario==NATIVE_STALL && p->generation==1) presented=p->packets==1?INT64_C(298000000000):INT64_C(298381000000);
   char clock[96];snprintf(clock,sizeof clock,"{\"currentTime\":{\"currentTime\":%lld}}",(long long)(presented/1000000));
   pthread_mutex_lock(&fixture);frozen_clock=presented;pthread_mutex_unlock(&fixture);
   p->event(p->user,clock);
  }
 }
 return 1;
}
int dts_pipeline_play(DtsPipeline *p) {
 p->running=1;pthread_mutex_lock(&fixture);plays++;
 if(scenario==SEEK_PREROLL && p->flushed && p->audio_ready && p->video_ready) seek_rendered++;
 pthread_mutex_unlock(&fixture);return 1;
}
int dts_pipeline_pause(DtsPipeline *p) { p->running=0;pthread_mutex_lock(&fixture);pauses++;pthread_mutex_unlock(&fixture);return 1; }
int dts_pipeline_flush(DtsPipeline *p,double t) {
 if(atomic_load(&flush_failure)) return 0;
 if(scenario==SEEK_SEGMENT) {
  /* Captured failure: flush emits one old-segment keyframe clock, then a
   * normal 95KB video packet fills the decoder forever. Fresh Load clears it. */
  p->broken_segment=1;p->event(p->user,"{\"currentTime\":{\"currentTime\":545503}}");
 }
 if(scenario==NATIVE_STALL && atomic_load(&jam_native) && p->generation==1) return 0;
 (void)t;p->running=0;p->flushed=1;p->audio_ready=p->video_ready=0;
 /* Firmware keeps the Load complete state but flushes its stopped decoder
  * queues. Presentation requires fresh A/V preroll and a new Play. */
 if(scenario==SEEK_PREROLL) p->event(p->user,"{\"currentTime\":{\"currentTime\":1697863}}");
 pthread_mutex_lock(&fixture);flushes++;pthread_mutex_unlock(&fixture);return 1;
}
int dts_pipeline_eos(DtsPipeline *p) { (void)p;pthread_mutex_lock(&fixture);eoses++;pthread_mutex_unlock(&fixture);return 1; }
void dts_pipeline_destroy(DtsPipeline *p) {
 if(!p)return;
 if(scenario==SEEK_PREROLL || scenario==SEEK_SEGMENT || timestampScenario()) p->event(p->user,"{\"currentTime\":{\"currentTime\":1697863}}");
 pthread_mutex_lock(&fixture);destroys++;native_event=NULL;pthread_mutex_unlock(&fixture);free(p);
}
const char *dts_pipeline_media_id(DtsPipeline *p) { return scenario==DELAYED_ID && !p->completed ? "" : "fixture-media"; }
const char *dts_pipeline_error(DtsPipeline *p) { (void)p;return "fixture pipeline failure/repeated Load"; }
static int count(int *v) { int n;pthread_mutex_lock(&fixture);n=*v;pthread_mutex_unlock(&fixture);return n; }
static void wait_count_at(int *v,int expected,int line) {
 int n;for(n=0;n<1500 && count(v)<expected;n++)nap();
 if(count(v)<expected) { fprintf(stderr,"wait_count line %d: %d < %d\n",line,count(v),expected);abort(); }
}
#define wait_count(v,e) wait_count_at(v,e,__LINE__)
/* Flush is counted before the worker publishes the repositioned status. */
static void wait_start(DtsPlayback *p,double target,DtsPlaybackStatus *s) {
 for(int n=0;n<1500;n++) { dts_playback_status(p,s);if(s->start_position==target)return;nap(); }
 assert(s->start_position==target);
}
static void wait_settled(void) {
 int previous=count(&accepted),stable=0;
 for(int i=0;i<1500 && stable<30;i++) {
  nap();int current=count(&accepted);
  stable=current==previous?stable+1:0;previous=current;
 }
 assert(stable==30);
}
static DtsPlaybackStatus wait_status(DtsPlayback *p,int fail,int eof) {
 DtsPlaybackStatus s={0};int i;
 for(i=0;i<1500;i++) { dts_playback_status(p,&s);if((fail?s.failed:s.prepared) && (!eof || s.eof))return s;nap(); }
 fprintf(stderr,"status prepared=%d failed=%d eof=%d error=%s\n",s.prepared,s.failed,s.eof,s.error);assert(0);return s;
}
static DtsPlayback *startx(int paused,int stream,const DtsTrack *selected,int ordinal,int total,int confirmed,int exact) {
 dts_playback_next_p7(!getenv("DV7_OFF"));
 DtsPlayback *p=dts_playback_start("fixture://movie","X-Token: fixture",stream,0,paused,"window",0,selected,ordinal,total,confirmed,exact);assert(p);return p;
}
static DtsPlayback *startp(int paused,int stream,const DtsTrack *selected,int ordinal,int total,int confirmed) {
 return startx(paused,stream,selected,ordinal,total,confirmed,0);
}
static DtsPlayback *start(int paused,int stream,const DtsTrack *selected,int ordinal,int total) {
 return startp(paused,stream,selected,ordinal,total,1);
}
int main(int argc,char **argv) {
 assert(argc==2);assert(!dts_playback_enabled());DtsPlayback *p;DtsPlaybackStatus s;
 if(!strcmp(argv[1],"mp4-hdr10-ac3") || !strcmp(argv[1],"mp4-hdr10-eac3")) {
  hdr10_audio=argv[1]+strlen("mp4-hdr10-");
  dts_playback_next_mp4_test(1);dts_playback_next_dv(1);dts_playback_next_p7(0);
  p=dts_playback_start(expected_url,"",-1,0,0,"window",0,NULL,0,0,0,0);assert(p);
  s=wait_status(p,0,0);
  assert(!s.failed && s.mp4_hdr10_base && s.info.audio_stream==1 && !s.info.dovi_profile);
  assert(!strcmp(s.info.audio_codec,hdr10_audio) && last_dv && !last_p7 && count(&loads)==1);
  dts_playback_close(p);return 0;
 }
 if(!strcmp(argv[1],"receiver-optin")) {
  atomic_store(&receiver_active,1);
  dts_playback_next_receiver_core(receiver_probe);
  p=start(1,4,NULL,0,0);s=wait_status(p,0,0);
  assert(!strcmp(s.info.audio_codec,NV_DTS_CORE_PCM));
  dts_playback_close(p);
  /* The probe is one-shot: the next session without it keeps conversion. */
  p=start(1,4,NULL,0,0);s=wait_status(p,0,0);
  assert(!strcmp(s.info.audio_codec,"aac"));
  dts_playback_close(p);
  puts("PASS receiver-core probe opt-in is one-shot");return 0;
 }
 if(!strcmp(argv[1],"ext-quiet")) {
  dts_playback_next_external_audio("fixture:donor-a","","en",0);
  p=start(1,DTS_ENGINE_EXTERNAL_STREAM,NULL,0,0);wait_status(p,0,0);
  dts_playback_external_offset_quiet(p,500);
  wait_count(&ext_quiet_shifts,1);
  pthread_mutex_lock(&fixture);assert(ext_offset==500);ext_failed_fixture=1;pthread_mutex_unlock(&fixture);
  for(int idx=0;idx<1500;idx++) { dts_playback_status(p,&s);if(s.ext_failures)break;nap(); }
  assert(s.ext_failures==1 && !s.failed);
  dts_playback_seek(p,3);
  assert(count(&ext_wakes)>0);
  dts_playback_close(p);
  puts("PASS external quiet shift, failure notification and seek wake");return 0;
 }
 if(!strcmp(argv[1],"ext-match-stop")) {
  dts_playback_next_external_audio("fixture:donor-a","","en",0);
  p=start(1,DTS_ENGINE_EXTERNAL_STREAM,NULL,0,0);wait_status(p,0,0);
  assert(dts_playback_external_match(p)==0);
  wait_count(&ext_match_arms,1);
  dts_playback_external_match_stop(p);
  wait_count(&ext_match_stops,1);
  DtsMatchInfo mi;
  assert(dts_playback_external_match_result(p,&mi)==0);
  /* Stop followed immediately by a new match in the same tick: stop runs first. */
  dts_playback_external_match_stop(p);
  assert(dts_playback_external_match(p)==0);
  wait_count(&ext_match_arms,2);
  pthread_mutex_lock(&fixture);
  assert(ext_match_stops==2 && ext_last_stop_seq<ext_last_arm_seq);
  pthread_mutex_unlock(&fixture);
  dts_playback_close(p);
  puts("PASS external match stop and same-tick stop-before-arm ordering");return 0;
 }
 if(!strcmp(argv[1],"ext-relieve")) {
  /* 1) First CPU overrun within 60 s relieves searches; 2nd within 60 s stops conversion. */
  scenario=CPU_BUDGET; fake_wall=0; fake_thread_cpu=0;
  pthread_mutex_lock(&fixture); ext_relieve_calls=0; ext_relieve_ret=1; ext_relieve_jump_65=0; pthread_mutex_unlock(&fixture);
  dts_playback_next_external_audio("fixture:donor-a","","en",0);
  p=start(0,DTS_ENGINE_EXTERNAL_STREAM,NULL,0,0);
  s=wait_status(p,1,0);
  assert(strstr(s.error,"CPU budget"));
  pthread_mutex_lock(&fixture); int c1=ext_relieve_calls; pthread_mutex_unlock(&fixture);
  assert(c1==1);
  dts_playback_close(p);
  /* 2) After >60 s cooldown, relief is allowed again before a subsequent overrun fails. */
  fake_wall=0; fake_thread_cpu=0;
  pthread_mutex_lock(&fixture); ext_relieve_calls=0; ext_relieve_ret=1; ext_relieve_jump_65=1; pthread_mutex_unlock(&fixture);
  dts_playback_next_external_audio("fixture:donor-a","","en",0);
  p=start(0,DTS_ENGINE_EXTERNAL_STREAM,NULL,0,0);
  s=wait_status(p,1,0);
  assert(strstr(s.error,"CPU budget"));
  pthread_mutex_lock(&fixture); int c2=ext_relieve_calls; pthread_mutex_unlock(&fixture);
  assert(c2==2);
  dts_playback_close(p);
  /* 3) If engine has nothing to relieve (returns 0), last_relief stays unset and overrun falls back / fails immediately. */
  fake_wall=0; fake_thread_cpu=0;
  pthread_mutex_lock(&fixture); ext_relieve_calls=0; ext_relieve_ret=0; ext_relieve_jump_65=0;
  int nexts_before=nexts; pthread_mutex_unlock(&fixture);
  dts_playback_next_external_audio("fixture:donor-a","","en",0);
  p=start(0,DTS_ENGINE_EXTERNAL_STREAM,NULL,0,0);
  s=wait_status(p,1,0);
  assert(strstr(s.error,"CPU budget"));
  pthread_mutex_lock(&fixture); int c3=ext_relieve_calls, n3=nexts-nexts_before; pthread_mutex_unlock(&fixture);
  /* Two overruns (initial + core fallback), both probe relieve (returns 0), no 5-packet relief window in between. */
  assert(c3==2 && n3<15);
  dts_playback_close(p);
  puts("PASS external CPU budget relief cooldown and fallback");return 0;
 }
 if(!strcmp(argv[1],"ext-swap") || !strcmp(argv[1],"ext-reject")) {
  ext_reject=!strcmp(argv[1],"ext-reject");
  dts_playback_next_external_audio("fixture:donor-a","","en",-2300);
  dts_playback_next_external_track(7);
  dts_playback_next_external_follow(1);dts_playback_next_external_automatch(1);
  p=start(1,DTS_ENGINE_EXTERNAL_STREAM,NULL,0,0);wait_status(p,0,0);
  assert(dts_playback_external(p));
  dts_playback_external_speed(p,41708);
  assert(dts_playback_external_swap(p,"fixture:donor-b","","pl",-2300,3,1,65.25));
  if(ext_reject) { s=wait_status(p,1,0);assert(s.failed); }
  else { wait_count(&loads,2);s=wait_status(p,0,0);assert(!s.failed && count(&plays)==0); }
  wait_count(&ext_swaps,1);
  assert(count(&ext_swaps)==1 && count(&opens)==1); // no retry of a rejected donor
  pthread_mutex_lock(&fixture);
  assert(!strcmp(ext_url,"fixture:donor-b") && !strcmp(ext_lang,"pl"));
  assert(ext_position==65.25 && ext_offset==-2300 && ext_track==3 && ext_only==1 && ext_speed==41708);
  pthread_mutex_unlock(&fixture);
  dts_playback_close(p);
  puts("PASS external candidate swap: position/track/timing/mode retained; refusal is attempted once");return 0;
 }
 if(!strcmp(argv[1],"ext-seamless")) {
  /* Combined C+D: C's seamless seek keeps D's donor session on engine_seek
   * (never the main file's engine_audio); a donor swap is D's own reuse
   * path with a real new Load, and does not disable later seamless seeks. */
  dts_playback_next_external_audio("fixture:donor-a","","en",-2300);
  dts_playback_next_external_follow(1);dts_playback_next_external_automatch(1);
  scenario=SEAMLESS;dts_playback_next_seamless(1);
  p=start(0,DTS_ENGINE_EXTERNAL_STREAM,NULL,0,0);wait_count(&accepted,4);
  assert(dts_playback_external(p));
  emit("{\"currentTime\":{\"currentTime\":1000}}");
  int before_loads=count(&loads),before_opens=count(&opens);
  dts_playback_seek(p,20);wait_count(&flushes,1);
  for(int i=0;i<1500;i++) { dts_playback_status(p,&s);if(s.start_position==20)break;nap(); }
  assert(s.start_position==20 && !s.failed && s.load_revision==1);
  assert(count(&seeks)==1 && count(&audio_swaps)==0 && count(&loads)==before_loads);
  assert(dts_playback_external_swap(p,"fixture:donor-b","","pl",-2300,3,1,65.25));
  wait_count(&ext_swaps,1);wait_count(&loads,before_loads+1);
  for(int i=0;i<1500;i++) { dts_playback_status(p,&s);if(s.load_revision==2 && s.prepared)break;nap(); }
  assert(!s.failed && s.load_revision==2 && count(&audio_swaps)==0 && count(&opens)==before_opens);
  wait_count(&accepted,8);
  emit("{\"currentTime\":{\"currentTime\":66000}}");
  int loads_after_swap=count(&loads);
  dts_playback_seek(p,90);wait_count(&flushes,2);
  for(int i=0;i<1500;i++) { dts_playback_status(p,&s);if(s.start_position==90)break;nap(); }
  assert(s.start_position==90 && !s.failed && s.load_revision==2);
  assert(count(&audio_swaps)==0 && count(&loads)==loads_after_swap && count(&opens)==before_opens);
  dts_playback_close(p);
  puts("PASS external seamless: donor seek on engine_seek, swap is one new Load, seamless kept");return 0;
 }
#ifdef NV_DTS_REAL_SUBTITLES
 if(!strcmp(argv[1],"realpgs")) {
  scenario=PGS_REAL;p=start(0,4,NULL,0,0);wait_status(p,0,0);
  dts_playback_subtitle(p,20);s=wait_status(p,0,1);
  assert(!s.failed && count(&accepted)>=6 && count(&eoses)==1);
  DtsSubtitle cue;unsigned revision=0;
  assert(dts_playback_subtitle_bitmap(p,1.2,0,&cue,&revision));
  assert(cue.rgba && cue.w==2 && cue.h==2 && cue.rgba[3]==255);free(cue.rgba);
  dts_playback_close(p);
  puts("PASS real PGS playback: three oversized cues skipped, later cues and A/V reach EOF");return 0;
 }
#endif
 if(!strcmp(argv[1],"url-limit") || !strcmp(argv[1],"url-limit-dv")) {
  char url[NV_MEDIA_URL_MAX+2];
  const size_t lengths[]={1024,4095,4096,NV_MEDIA_URL_MAX-1};
  int dv=!strcmp(argv[1],"url-limit-dv");
  for(size_t i=0;i<sizeof lengths/sizeof *lengths;i++) {
   size_t n=lengths[i];memset(url,'a',n);memcpy(url,"https://fixture.invalid/",24);url[n-1]='z';url[n]=0;
   expected_url=url;int before=count(&opens);
   dts_playback_next_dv(dv);
   p=dts_playback_start(url,"",4,0,1,"window",0,NULL,0,0,1,0);assert(p);
   s=wait_status(p,0,0);assert(!s.failed && count(&opens)==before+1);
   assert((s.info.dovi_profile!=0)==dv);dts_playback_close(p);
  }
  int before=count(&creates);memset(url,'b',sizeof url);url[NV_MEDIA_URL_MAX]=0;
  assert(!dts_playback_start(url,"",4,0,0,"window",0,NULL,0,0,1,0));
  url[NV_MEDIA_URL_MAX]='b';url[NV_MEDIA_URL_MAX+1]=0;
  assert(!dts_playback_start(url,"",4,0,0,"window",0,NULL,0,0,1,0));
  assert(count(&creates)==before);
  puts("PASS: full converter URL reaches engine at 1024/4095/4096/8191 bytes; oversize rejected before native creation");return 0;
 }
 if(!strcmp(argv[1],"refillrace") || !strcmp(argv[1],"refillracepause") || !strcmp(argv[1],"refillraceaudio")) {
  scenario=SUSTAINED;p=start(0,4,NULL,0,0);wait_count(&accepted,10);
  atomic_store(&refill_info_barrier,1);atomic_store(&buffer_contiguous,0);
  emit("{\"currentTime\":{\"currentTime\":1000}}");
  for(int i=0;i<1500 && !atomic_load(&refill_info_entered);i++) nap();
  assert(atomic_load(&refill_info_entered));atomic_store(&refill_block,1);
  int pause=!strcmp(argv[1],"refillracepause"), audio=!strcmp(argv[1],"refillraceaudio");
  if(pause) dts_playback_pause(p,1);
  else if(audio) dts_playback_audio(p,9);
  else dts_playback_seek(p,20);
  atomic_store(&refill_info_barrier,0);
  if(pause) wait_count(&pauses,1);else wait_count(&loads,2);
  if(audio) assert(last_stream==9);
  dts_playback_close(p);return 0;
 }
 if(!strcmp(argv[1],"refillrecoverrace") || !strcmp(argv[1],"refilldecoderace")) {
  int decode=!strcmp(argv[1],"refilldecoderace");
  scenario=SUSTAINED;p=start(0,4,NULL,0,0);wait_count(&accepted,10);
  emit("{\"currentTime\":{\"currentTime\":1000}}");atomic_store(&buffer_contiguous,0);
  wait_count(&pauses,1);atomic_store(&recovery_barrier,1);
  atomic_store(&refill_decode,decode);atomic_store(&refill_timestamp,!decode);
  atomic_store(&timestamp_fault,1);
  for(int i=0;i<1500 && !atomic_load(&recovery_entered);i++) nap();
  assert(atomic_load(&recovery_entered));dts_playback_seek(p,20);
  atomic_store(&buffer_contiguous,20*1048576LL);atomic_store(&recovery_barrier,0);
  wait_count(&loads,2);dts_playback_status(p,&s);
  assert(!s.failed && last_open_target==20);dts_playback_close(p);return 0;
 }
 if(!strcmp(argv[1],"refillrecovery")) {
  atomic_store(&refill_wall_ns,100000000000LL);scenario=SUSTAINED;
  p=start(0,4,NULL,0,0);wait_count(&accepted,10);
  emit("{\"currentTime\":{\"currentTime\":1000}}");atomic_store(&buffer_contiguous,0);
  wait_count(&pauses,1);atomic_store(&timestamp_block_open,1);
  atomic_store(&refill_timestamp,1);atomic_store(&timestamp_fault,1);
  for(int i=0;i<1500 && !atomic_load(&timestamp_open_entered);i++) nap();
  assert(atomic_load(&timestamp_open_entered));atomic_store(&refill_wall_ns,121000000000LL);
  for(int i=0;i<300;i++) nap();
  dts_playback_status(p,&s);
  assert(!s.failed);dts_playback_close(p);return 0;
 }
 if(!strcmp(argv[1],"refilleof")) {
  scenario=SUSTAINED;p=start(0,4,NULL,0,0);wait_count(&accepted,10);
  emit("{\"currentTime\":{\"currentTime\":1000}}");
  atomic_store(&refill_eof,1);atomic_store(&buffer_contiguous,0);
  wait_count(&pauses,1);wait_count(&eoses,1);wait_count(&plays,2);
  dts_playback_status(p,&s);assert(s.eof && !s.failed);dts_playback_close(p);return 0;
 }
 if(!strcmp(argv[1],"refillpause") || !strcmp(argv[1],"refillseek") ||
    !strcmp(argv[1],"refillaudio") || !strcmp(argv[1],"refillcancel")) {
  scenario=SUSTAINED;p=start(0,4,NULL,0,0);wait_count(&accepted,10);
  emit("{\"currentTime\":{\"currentTime\":1000}}");
  atomic_store(&refill_block,1);atomic_store(&buffer_contiguous,0);
  wait_count(&pauses,1);
  int i;for(i=0;i<1500 && !atomic_load(&refill_blocked);i++) nap();assert(i<1500);
  atomic_store(&buffer_contiguous,20*1048576LL);
  if(!strcmp(argv[1],"refillcancel")) { dts_playback_close(p);return 0; }
  if(!strcmp(argv[1],"refillpause")) dts_playback_pause(p,1);
  else if(!strcmp(argv[1],"refillseek")) dts_playback_seek(p,20);
  else dts_playback_audio(p,9);
  wait_count(&loads,2);
  if(!strcmp(argv[1],"refillpause")) wait_count(&pauses,2);
  if(!strcmp(argv[1],"refillaudio")) assert(last_stream==9);
  if(!strcmp(argv[1],"refillseek")) assert(last_open_target==20);
  dts_playback_status(p,&s);assert(!s.failed);dts_playback_close(p);return 0;
 }
 if(!strcmp(argv[1],"refill") || !strcmp(argv[1],"refilltimeout") || !strcmp(argv[1],"refillblocked")) {
  int blocked=!strcmp(argv[1],"refillblocked");
  int timeout=blocked || !strcmp(argv[1],"refilltimeout");
  if(timeout) atomic_store(&refill_wall_ns,100000000000LL);
  scenario=SUSTAINED;p=start(0,4,NULL,0,0);wait_count(&accepted,10);
  emit("{\"currentTime\":{\"currentTime\":1000}}");
  atomic_store(&refill_block,blocked);atomic_store(&buffer_contiguous,0);
  wait_count(&pauses,1);
  if(timeout) {
   if(blocked) { int i;for(i=0;i<1500 && !atomic_load(&refill_blocked);i++) nap();assert(i<1500); }
   atomic_store(&refill_wall_ns,121000000000LL);
   s=wait_status(p,1,0);assert(strstr(s.error,"timed out"));dts_playback_close(p);return 0;
  }
  int before=count(&plays);atomic_store(&buffer_contiguous,20*1048576LL);
  wait_count(&plays,before+1);
  dts_playback_status(p,&s);assert(!s.failed);dts_playback_close(p);
  puts("DTS refill pauses and resumes after contiguous bytes recover.");return 0;
 }
 if(!strcmp(argv[1],"refillfull")) {
  /* Native queue persistently full below the 2 s fed goal (PR aee8639fc):
   * with the preroll complete and >= 0.25 s of both streams fed, the wait
   * ends once contiguous bytes return — it does not wait for the 2 s goal,
   * and native fullness alone never skips an unfilled network gap. */
  scenario=SUSTAINED;p=start(0,4,NULL,0,0);wait_count(&accepted,26);
  emit("{\"currentTime\":{\"currentTime\":1000}}");
  atomic_store(&buffer_contiguous,0);atomic_store(&jam_native,1);
  wait_count(&pauses,1);
  for(int i=0;i<1500 && atomic_load(&native_full)<20;i++)nap();
  assert(atomic_load(&native_full)>=20 && count(&plays)==1);
  atomic_store(&buffer_contiguous,20*1048576LL);
  wait_count(&plays,2);
  dts_playback_status(p,&s);assert(!s.failed);dts_playback_close(p);
  puts("DTS refill resumes on a persistently full native queue once contiguous bytes return.");return 0;
 }
 if(!strcmp(argv[1],"latedv")) {
  // Probe missed RPU; the opened source is single-layer P8 (Matis94 614176d73).
  late_dv_fixture=1;scenario=NORMAL;dts_playback_next_dv(0);p=start(0,4,NULL,0,0);
  wait_status(p,0,0);assert(last_dv);dts_playback_close(p);
  late_dv_fixture=0;dts_playback_next_dv(0);p=start(0,4,NULL,0,0);
  wait_status(p,0,0);assert(!last_dv);dts_playback_close(p);
  puts("DTS late DV8: prepared P8 output promotes the worker to DV; plain HEVC stays non-DV.");return 0;
 }
 if(!strcmp(argv[1],"buffer")) {
  assert(getenv("DV7_OFF"));scenario=NORMAL;p=start(1,4,NULL,0,0);
  wait_status(p,0,0);wait_count(&pauses,1);assert(!last_dv && !last_p7);
  int i;
  for(i=0;i<1500;i++) { dts_playback_status(p,&s);if(s.buffer.ready_bytes==21*1048576LL)break;nap(); }
  assert(i<1500 && s.buffer.capacity_bytes==68*1048576LL && s.buffered_until>=0);
  atomic_store(&buffer_ready,23*1048576LL);
  for(i=0;i<1500;i++) { dts_playback_status(p,&s);if(s.buffer.ready_bytes==23*1048576LL)break;nap(); }
  assert(i<1500); // Pausing does not freeze telemetry while prefetch completes.
  atomic_store(&timestamp_block_open,1);atomic_store(&seek_failure,1);
  dts_playback_seek(p,20);
  for(i=0;i<1500 && !atomic_load(&timestamp_open_entered);i++)nap();
  assert(i<1500);dts_playback_status(p,&s);
  assert(!s.prepared && !s.buffer.capacity_bytes && !s.buffered_until);
  dts_playback_close(p);
  puts("DTS buffer snapshots update while paused and clear on seek/reopen with DV/P7 off.");
  return 0;
 }
 if(!strncmp(argv[1],"timestamp",9)) {
  int bounded=!strcmp(argv[1],"timestampbound"), progress=!strcmp(argv[1],"timestampprogress");
  int reopen_fail=!strcmp(argv[1],"timestampopenfail"), cancel=!strcmp(argv[1],"timestampcancel");
  int pause=!strcmp(argv[1],"timestamppause"), dv=!strcmp(argv[1],"timestampdv");
  int manual_seek=!strcmp(argv[1],"timestampseek"), audio_switch=!strcmp(argv[1],"timestampaudio");
  scenario=pause?TIMESTAMP_PAUSED:cancel?TIMESTAMP_CANCEL:bounded||progress||manual_seek||audio_switch?TIMESTAMP_REPEAT:TIMESTAMP_ONCE;
  dts_playback_next_dv(dv);p=start(pause,9,NULL,0,0);
  if(pause) wait_count(&nexts,1);else wait_count(&accepted,2);
  if(!pause) {
   dts_playback_subtitle(p,20);wait_count(&sub_created,1);
   dts_playback_volume(p,25);wait_count(&volumes,2);
  }
  emit("{\"currentTime\":{\"currentTime\":259634}}");
  if(reopen_fail) atomic_store(&timestamp_fail_open,1);
  if(cancel) atomic_store(&timestamp_block_open,1);
  atomic_store(&timestamp_fault,1);
  if(cancel) {
   for(int i=0;i<1500 && !atomic_load(&timestamp_open_entered);i++) nap();
   assert(atomic_load(&timestamp_open_entered));dts_playback_close(p);assert(count(&loads)==1);
  } else if(getenv("RECOVERY_OFF")) {
   s=wait_status(p,1,0);assert(!strcmp(s.error,DTS_ENGINE_TIMESTAMP_DISCONTINUITY));
   wait_count(&destroys,1);
   assert(count(&opens)==1 && count(&loads)==1 && count(&destroys)==1);
   char event[2048];
   while(dts_playback_event(p,event,sizeof event)) assert(!strstr(event,"timestamp-reload"));
   dts_playback_close(p);
  } else if(reopen_fail) {
   s=wait_status(p,1,0);assert(strstr(s.error,"reopen failure"));
   assert(count(&opens)==2 && count(&loads)==1);dts_playback_close(p);
  } else {
   wait_count(&loads,2);
   if(pause) { wait_count(&accepted,1);wait_count(&pauses,2);wait_settled();assert(count(&accepted)==1); }
   else { wait_count(&accepted,4);wait_count(&sub_created,2);wait_count(&volumes,4);assert(last_volume==25); }
   assert(last_stream==9 && last_open_target==259.634 && count(&core_opens)==0 && last_dv==dv);
   if(bounded || progress || manual_seek || audio_switch) {
    emit("{\"currentTime\":{\"currentTime\":260000}}");atomic_store(&timestamp_fault,1);wait_count(&loads,3);
    if(manual_seek) { dts_playback_seek(p,260);wait_count(&loads,4); }
    if(audio_switch) { dts_playback_audio(p,4);wait_count(&loads,4); }
    emit(progress?"{\"currentTime\":{\"currentTime\":291000}}":"{\"currentTime\":{\"currentTime\":260000}}");atomic_store(&timestamp_fault,1);
    if(bounded) { s=wait_status(p,1,0);assert(strstr(s.error,"timestamp recovery exhausted"));assert(count(&opens)==3); }
    else { wait_count(&loads,manual_seek||audio_switch?5:4);dts_playback_status(p,&s);assert(!s.failed); }
   } else { dts_playback_status(p,&s);assert(!s.failed && s.revision==2); }
   char event[2048];int saw_reload=0;
   while(dts_playback_event(p,event,sizeof event)) { assert(!strstr(event,"1697863"));saw_reload|=strstr(event,"timestamp-reload")!=NULL; }
   assert(saw_reload);dts_playback_close(p);assert(count(&sub_created)==count(&sub_destroyed));
  }
 } else if(!strcmp(argv[1],"seamlessformat")) {
  scenario=SEAMLESS;atomic_store(&freeze_fast_clock,1);atomic_store(&change_format,1);
  dts_playback_next_seamless(1);p=start(0,4,NULL,0,0);wait_count(&accepted,4);
  emit("{\"currentTime\":{\"currentTime\":1000}}");
  dts_playback_audio_at(p,9,12.5);wait_count(&loads,2);wait_count(&accepted,8);
  dts_playback_status(p,&s);
  assert(s.revision==2 && s.load_revision==2 && !strcmp(s.info.audio_codec,"ac3"));
  assert(count(&opens)==1 && count(&creates)==2 && count(&audio_swaps)==1 && count(&flushes)==0);
  emit("{\"currentTime\":{\"currentTime\":12500}}");
  dts_playback_seek(p,20);wait_count(&flushes,1);
  assert(count(&creates)==2 && count(&opens)==1);dts_playback_close(p);
 } else if(!strcmp(argv[1],"seamlesscancel")) {
  scenario=SEAMLESS;atomic_store(&freeze_fast_clock,1);
  dts_playback_next_seamless(1);p=start(0,4,NULL,0,0);wait_count(&accepted,4);
  emit("{\"currentTime\":{\"currentTime\":1000}}");atomic_store(&reposition_barrier,1);
  dts_playback_audio_at(p,9,12.5);
  for(int n=0;n<1500 && !atomic_load(&reposition_entered);n++)nap();
  assert(atomic_load(&reposition_entered));
  dts_playback_close(p);assert(count(&creates)==1 && count(&opens)==1 && count(&flushes)==0);
  assert(count(&destroys)==1);
 } else if(!strcmp(argv[1],"seamlesspaused")) {
  scenario=SEAMLESS;atomic_store(&freeze_fast_clock,1);
  dts_playback_next_seamless(1);p=start(0,4,NULL,0,0);wait_count(&accepted,4);
  emit("{\"currentTime\":{\"currentTime\":1000}}");dts_playback_pause(p,1);wait_count(&pauses,1);
  dts_playback_seek(p,20);wait_count(&flushes,1);wait_start(p,20,&s);
  int before=count(&plays);
  dts_playback_audio_at(p,9,30);wait_count(&flushes,2);wait_start(p,30,&s);
  assert(s.load_revision==1 && s.revision==2 && s.start_position==30 && s.info.audio_stream==9);
  assert(count(&creates)==1 && count(&opens)==1 && count(&plays)==before);
  dts_playback_pause(p,0);wait_count(&plays,before+1);dts_playback_close(p);
 } else if(!strcmp(argv[1],"seamlesschain")) {
  /* Commands must supersede an unconfirmed seek, without waiting for the
   * previous renderer clock or its no-progress timeout. */
  scenario=SEAMLESS;atomic_store(&freeze_fast_clock,1);
  dts_playback_next_seamless(1);p=start(0,4,NULL,0,0);wait_count(&accepted,4);
  emit("{\"currentTime\":{\"currentTime\":1000}}");atomic_store(&no_clocks,1);
  dts_playback_seek(p,20);wait_count(&flushes,1);
  dts_playback_seek(p,35);wait_count(&flushes,2);assert(last_seek==35);
  dts_playback_audio_at(p,9,40);wait_count(&flushes,3);wait_start(p,40,&s);
  assert(last_audio_target==40 && s.info.audio_stream==9 && s.start_position==40);
  assert(count(&opens)==1 && count(&creates)==1 && count(&loads)==1);
  emit("{\"currentTime\":{\"currentTime\":20000}}"); /* old segment clock */
  dts_playback_status(p,&s);assert(s.start_position==40);
  dts_playback_close(p);
 } else if(!strcmp(argv[1],"seamlessseek") || !strcmp(argv[1],"seamlessaudio") ||
           !strcmp(argv[1],"seamlessaudioat") || !strcmp(argv[1],"seamlessfallback") ||
           !strcmp(argv[1],"seamlesslatest") || !strcmp(argv[1],"seamlessaudiofallback")) {
  int audio=!strcmp(argv[1],"seamlessaudio"), at=!strcmp(argv[1],"seamlessaudioat");
  int fallback=!strcmp(argv[1],"seamlessfallback"), latest=!strcmp(argv[1],"seamlesslatest");
  int audio_fallback=!strcmp(argv[1],"seamlessaudiofallback");
  scenario=SEAMLESS;if(latest)atomic_store(&no_clocks,1);
  dts_playback_next_seamless(1);
  p=start(0,4,NULL,0,0);wait_count(&accepted,4);
  emit("{\"currentTime\":{\"currentTime\":1000}}");
  int before_loads=count(&loads),before_creates=count(&creates),before_opens=count(&opens);
  if(audio_fallback) {
   wait_count(&plays,1);int before_plays=count(&plays);
   atomic_store(&flush_failure,1);dts_playback_audio_at(p,9,42);
   wait_count(&loads,before_loads+1);wait_count(&plays,before_plays+1);
   wait_count(&accepted,8);wait_start(p,42,&s);
   assert(!s.failed && s.info.audio_stream==9 && s.start_position==42);
   assert(s.load_revision==2 && s.revision==2 && count(&seeks)==0);
   assert(count(&audio_swaps)>=1 && last_audio_target==42);
   assert(count(&creates)==before_creates+1 && count(&opens)==before_opens);
   assert(count(&flushes)==0);
   dts_playback_close(p);return 0;
  }
  if(fallback) {
   dts_playback_pause(p,1);wait_count(&pauses,1);
   int before_plays=count(&plays);
   atomic_store(&flush_failure,1);dts_playback_seek(p,42);wait_start(p,42,&s);
   /* Unavailable flush: fresh Load at the requested position, still paused
    * and without seeking or opening the source twice. */
   assert(!s.failed && count(&seeks)==1 && last_seek==42);
   assert(count(&audio_swaps)==0 && count(&opens)==before_opens && s.load_revision==2);
   wait_count(&pauses,2);assert(count(&flushes)==0 && count(&plays)==before_plays);
   dts_playback_audio_at(p,9,45);wait_start(p,45,&s);
   assert(!s.failed && s.info.audio_stream==9 && s.load_revision==3);
   assert(count(&audio_swaps)==1 && count(&opens)==before_opens);
   wait_count(&pauses,3);assert(count(&flushes)==0 && count(&plays)==before_plays);
   dts_playback_pause(p,0);wait_count(&plays,before_plays+1);
   dts_playback_close(p);return 0;
  }
  if(audio||at) {
   if(at) dts_playback_audio_at(p,9,12.5);else dts_playback_audio(p,9);
   wait_count(&flushes,1);
   for(int i=0;i<1500;i++) { dts_playback_status(p,&s);if(s.info.audio_stream==9)break;nap(); }
   assert(s.info.audio_stream==9 && !s.failed);
   assert(count(&audio_swaps)==1 && last_audio_stream==9 && count(&seeks)==0);
   assert(count(&loads)==before_loads && count(&creates)==before_creates);
   assert(count(&opens)==before_opens && s.load_revision==1 && s.revision==2);
   assert(s.start_position==(at?12.5:1.0));
   dts_playback_close(p);return 0;
  }
  if(latest) {
   /* Second seek supersedes the first; if neither clock advances the
    * bounded no-progress fallback loads the latest target without reopening. */
   dts_playback_seek(p,20);wait_count(&flushes,1);
   dts_playback_seek(p,35);
   wait_count(&loads,2);
   assert(count(&seeks)==3 && last_seek==35 && count(&flushes)==2);
   assert(count(&opens)==before_opens && count(&creates)==2);
   atomic_store(&no_clocks,0);
   for(int i=0;i<1500;i++) { dts_playback_status(p,&s);if(s.load_revision==2 && s.native_loaded)break;nap(); }
   dts_playback_status(p,&s);assert(!s.failed && s.load_revision==2);
   pthread_mutex_lock(&fixture);assert(last_open_target==35);pthread_mutex_unlock(&fixture);
   dts_playback_close(p);return 0;
  }
  dts_playback_seek(p,20);wait_count(&flushes,1);
  for(int i=0;i<1500;i++) { dts_playback_status(p,&s);if(s.start_position==20)break;nap(); }
  assert(s.start_position==20 && !s.failed);
  assert(count(&seeks)==1 && last_seek==20 && count(&loads)==before_loads);
  assert(count(&creates)==before_creates && count(&opens)==before_opens);
  assert(s.load_revision==1);
  dts_playback_close(p);return 0;
 } else if(!strcmp(argv[1],"preparefail")) {
  scenario=OPEN_FAIL;p=start(0,4,NULL,0,0);s=wait_status(p,1,0);assert(strstr(s.error,"engine failure"));assert(count(&loads)==0);dts_playback_close(p);
 } else if(!strcmp(argv[1],"pause")) {
  p=start(1,4,NULL,0,0);wait_status(p,0,0);wait_count(&accepted,1);wait_count(&pauses,1);
  int before=count(&accepted);for(int i=0;i<25;i++)nap();assert(count(&accepted)<=before+1);
  dts_playback_pause(p,0);wait_count(&plays,1);wait_count(&accepted,before+2);dts_playback_pause(p,1);wait_count(&pauses,2);dts_playback_close(p);
 } else if(!strcmp(argv[1],"resumeload")) {
  resume_requires_reload=1;
  p=start(1,4,NULL,0,0);wait_status(p,0,0);wait_count(&accepted,1);wait_count(&pauses,1);
  emit("{\"currentTime\":{\"currentTime\":1000}}");
  int before=count(&accepted),before_plays=count(&plays);
  for(int i=0;i<25;i++) nap();
  assert(count(&accepted)<=before+1);
  dts_playback_pause(p,0);wait_count(&loads,2);wait_count(&plays,before_plays+1);
  wait_count(&accepted,before+2);
  dts_playback_status(p,&s);
  assert(count(&creates)==2 && count(&opens)==1 && count(&seeks)==1 && last_seek==1.0);
  assert(count(&flushes)==0 && !s.failed);
  dts_playback_close(p);
 } else if(!strcmp(argv[1],"backpressure")) {
  scenario=BACKPRESSURE;backpressure_left=3;p=start(0,4,NULL,0,0);wait_count(&accepted,1);assert(count(&feeds)>=4);assert(!count(&bad_retry));dts_playback_close(p);
 } else if(!strcmp(argv[1],"delayedid")) {
  scenario=DELAYED_ID;p=start(0,4,NULL,0,0);wait_count(&plays,1);
  dts_playback_status(p,&s);assert(s.prepared && s.revision==1 && !s.failed && !strcmp(s.media_id,"fixture-media"));
  dts_playback_close(p);
 } else if(!strcmp(argv[1],"cancel")) {
  scenario=BLOCK_READ;p=start(0,4,NULL,0,0);wait_count(&nexts,1);dts_playback_close(p);assert(count(&destroys)==1);
 } else if(!strcmp(argv[1],"seek")) {
  p=start(0,4,NULL,0,0);wait_count(&accepted,2);
  dts_playback_seek(p,20);wait_count(&loads,2);dts_playback_seek(p,35);wait_count(&loads,3);
  assert(count(&flushes)==0 && count(&seeks)==2 && count(&opens)==1);assert(count(&creates)==3 && last_seek==35);dts_playback_close(p);
 } else if(!strcmp(argv[1],"seekfallback") || !strcmp(argv[1],"resumeseek")) {
  p=start(0,4,NULL,0,0);wait_count(&accepted,2);
  int fallback=!strcmp(argv[1],"seekfallback");atomic_store(&seek_failure,fallback);
  dts_playback_seek(p,729.501);wait_count(&loads,2);wait_count(&plays,2);
  assert(count(&creates)==2 && count(&seeks)==1 && count(&opens)==(fallback?2:1));
  assert(fallback?last_open_target==729.501:last_seek==729.501);
  dts_playback_status(p,&s);assert(!s.failed && s.revision==2);dts_playback_close(p);
 } else if(!strcmp(argv[1],"seeksegment")) {
  scenario=SEEK_SEGMENT;p=start(0,9,NULL,0,0);wait_count(&accepted,4);
  dts_playback_subtitle(p,20);wait_count(&sub_created,1);
  dts_playback_volume(p,25);wait_count(&volumes,3);
  emit("{\"currentTime\":{\"currentTime\":1697863}}");
  int before=count(&accepted);dts_playback_seek(p,546.05);wait_count(&loads,2);
  wait_count(&accepted,before+4);wait_count(&plays,2);wait_count(&sub_created,2);wait_count(&volumes,5);
  assert(count(&flushes)==0 && count(&seeks)==1 && count(&opens)==1 && count(&creates)==2);
  assert(last_seek==546.05 && last_stream==9 && last_volume==25);
  pthread_mutex_lock(&fixture);assert(frozen_clock>INT64_C(546050000000));pthread_mutex_unlock(&fixture);
  dts_playback_status(p,&s);assert(!s.failed && s.revision==2 && s.native_loaded);
  char queued[2048];while(dts_playback_event(p,queued,sizeof queued)) assert(!strstr(queued,"1697863"));
  dts_playback_close(p);assert(count(&sub_created)==count(&sub_destroyed));
 } else if(!strcmp(argv[1],"pausedseek")) {
  scenario=SEEK_PREROLL;p=start(0,4,NULL,0,0);wait_count(&plays,1);wait_count(&accepted,4);
  dts_playback_pause(p,1);wait_count(&pauses,1);wait_settled();
  emit("{\"currentTime\":{\"currentTime\":1697863}}");
  int before=count(&accepted);dts_playback_seek(p,20);wait_count(&loads,2);
  wait_count(&accepted,before+2);wait_settled();
  pthread_mutex_lock(&fixture);assert(fed_audio_pts>=INT64_C(20000000000));assert(fed_video_pts>=INT64_C(20000000000));pthread_mutex_unlock(&fixture);
  assert(count(&accepted)==before+2);assert(count(&pauses)==2);
  char queued[2048];while(dts_playback_event(p,queued,sizeof queued)) assert(!strstr(queued,"1697863"));
  assert(count(&seek_rendered)==0);
  dts_playback_pause(p,0);wait_count(&plays,2);wait_count(&accepted,before+4);
  wait_count(&seek_rendered,1);
  dts_playback_pause(p,1);wait_count(&pauses,3);wait_settled();
  before=count(&accepted);dts_playback_seek(p,35);dts_playback_pause(p,0);
  wait_count(&loads,3);wait_count(&plays,3);wait_count(&accepted,before+4);
  dts_playback_status(p,&s);assert(!s.failed);dts_playback_close(p);
 } else if(!strcmp(argv[1],"pacing")) {
  scenario=PACING;p=start(0,4,NULL,0,0);wait_count(&accepted,131);
  for(int i=0;i<40;i++)nap();
  int before=count(&accepted);assert(before==131); /* Audio7s/video6.1s, no native clock yet. */
  emit("{\"currentTime\":{\"currentTime\":1000}}");wait_count(&accepted,before+5);
  for(int i=0;i<40;i++) { nap(); }
  assert(count(&accepted)==142);
  dts_playback_pause(p,1);wait_count(&pauses,1);
  emit("{\"currentTime\":{\"currentTime\":2000}}");
  before=count(&accepted);for(int i=0;i<25;i++)nap();assert(count(&accepted)==before);
  dts_playback_pause(p,0);wait_count(&plays,2);wait_count(&accepted,before+5);
  /* A seek must discard the preceding native presentation position. */
  dts_playback_seek(p,0);wait_count(&loads,2);
  before=count(&accepted);for(int i=0;i<100;i++)nap();assert(count(&accepted)<=before+132);
  dts_playback_status(p,&s);assert(!s.failed);dts_playback_close(p);
 } else if(!strcmp(argv[1],"ordinal")) {
  p=start(0,-1,NULL,1,3);s=wait_status(p,0,0);assert(s.info.audio_stream==4);dts_playback_close(p);
 } else if(!strcmp(argv[1],"filtered") || !strcmp(argv[1],"ambiguous")) {
  DtsTrack selected={.kind=DTS_AUDIO,.channels=2};strcpy(selected.language,"jpn");strcpy(selected.codec,"dts");
  scenario=!strcmp(argv[1],"ambiguous")?MAPPING_BAD:MAPPING;p=start(0,-1,&selected,0,1);
  s=wait_status(p,scenario==MAPPING_BAD,0);
  if(scenario==MAPPING_BAD)assert(strstr(s.error,"safely identify"));else assert(last_stream==9);
  dts_playback_close(p);
 } else if(!strcmp(argv[1],"nometadata")) {
  /* Without language and codec, channels alone are not identity: the AAC row
   * is not feedable, but that must not make the only feedable same-channel
   * DTS row (another language) win by elimination. */
  DtsTrack selected={.kind=DTS_AUDIO,.channels=2};
  dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,0);
  p=startp(0,-1,&selected,0,3,0);s=wait_status(p,1,0);
  assert(strstr(s.error,"safely identify"));dts_playback_close(p);
  strcpy(selected.codec,"unknown");
  dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,0);
  p=startp(0,-1,&selected,0,3,0);s=wait_status(p,1,0);
  assert(strstr(s.error,"safely identify"));dts_playback_close(p);
} else if(!strcmp(argv[1],"audio")) {
  p=start(0,4,NULL,0,0);wait_status(p,0,0);dts_playback_audio(p,9);wait_count(&loads,2);s=wait_status(p,0,0);assert(!s.failed);assert(last_stream==9);assert(count(&creates)==2);dts_playback_close(p);
 } else if(!strcmp(argv[1],"audioerror") || !strcmp(argv[1],"eoferror")) {
  scenario=!strcmp(argv[1],"eoferror")?EOF_MODE:NORMAL;
  p=start(0,4,NULL,0,0);wait_count(&accepted,2);
  if(scenario==EOF_MODE) wait_status(p,0,1);
  emit("{\"error\":{\"errorCode\":200}}");
  s=wait_status(p,1,0);assert(strstr(s.error,"stereo"));assert(count(&loads)==1);dts_playback_close(p);
 } else if(!strcmp(argv[1],"eof")) {
  scenario=EOF_MODE;p=start(0,4,NULL,0,0);s=wait_status(p,0,1);assert(!s.failed);assert(count(&eoses)==1);assert(count(&destroys)==0);
  dts_playback_seek(p,3);wait_count(&loads,2);wait_count(&eoses,2);dts_playback_close(p);
 } else if(!strcmp(argv[1],"pausedreload")) {
  p=start(1,4,NULL,0,0);wait_count(&pauses,1);wait_count(&accepted,1);
  emit("{\"currentTime\":{\"currentTime\":100000}}");dts_playback_audio(p,9);wait_count(&loads,2);
  assert(last_audio_target==100);wait_count(&accepted,2);wait_count(&pauses,2);dts_playback_close(p);
 } else if(!strcmp(argv[1],"eofpause")) {
  scenario=EOF_MODE;p=start(0,4,NULL,0,0);wait_status(p,0,1);
  dts_playback_pause(p,1);wait_count(&pauses,1);dts_playback_pause(p,0);wait_count(&plays,2);
  for(int i=0;i<25;i++) { nap(); }
  assert(count(&eoses)==1);dts_playback_close(p);
 } else if(!strcmp(argv[1],"subtitles")) {
  scenario=SUBTITLES;p=start(0,4,NULL,0,0);wait_status(p,0,0);dts_playback_subtitle(p,20);wait_count(&sub_decoded,1);
  dts_playback_pause(p,1);wait_count(&pauses,1);char text[64];double at=last_sub_pts/1e9;
  assert(dts_playback_subtitle_text(p,at,text,sizeof text));assert(!strcmp(text,"fixture cue"));
  DtsSubtitle cue;unsigned revision=0;
  assert(dts_playback_subtitle_bitmap(p,at,0,&cue,&revision));assert(revision && cue.rgba && cue.rgba[0]==3);
  cue.rgba[0]=77;free(cue.rgba);assert(!dts_playback_subtitle_bitmap(p,at,revision,&cue,&revision));
  assert(dts_playback_subtitle_bitmap(p,at,999,&cue,&revision));assert(cue.rgba[0]==3);free(cue.rgba);
  dts_playback_subtitle(p,-1);wait_count(&sub_destroyed,1);assert(!dts_playback_subtitle_text(p,at,text,sizeof text));
  assert(dts_playback_subtitle_bitmap(p,at,revision,&cue,&revision));assert(!revision && !cue.rgba);dts_playback_close(p);
  assert(count(&sub_created)==count(&sub_destroyed));
 } else if(!strcmp(argv[1],"subflood")) {
  /* C3 tester's log 11/11: a full subtitle queue ended the session. Now the
   * oldest cues go and an oversized cue is skipped; playback goes on. */
  scenario=SUB_FLOOD;p=start(0,4,NULL,0,0);wait_status(p,0,0);dts_playback_subtitle(p,20);
  wait_count(&sub_decoded,30);
  DtsPlaybackStatus st;dts_playback_status(p,&st);assert(!st.failed);
  dts_playback_pause(p,1);wait_count(&pauses,1);
  char text[64];double at=last_sub_pts/1e9;
  DtsSubtitle cue;unsigned revision=0;
  if(dts_playback_subtitle_bitmap(p,at,0,&cue,&revision)) { assert(cue.rgba && cue.rgba[0]==9 && cue.w==1920);free(cue.rgba); }
  else assert(!dts_playback_subtitle_text(p,at,text,sizeof text));                /* last one was the skipped giant */
  dts_playback_status(p,&st);assert(!st.failed);dts_playback_close(p);
  assert(count(&sub_created)==count(&sub_destroyed));
 } else if(!strcmp(argv[1],"reordered")) {
  DtsTrack selected={.kind=DTS_AUDIO,.channels=2};strcpy(selected.language,"jpn");strcpy(selected.codec,"dts");
  p=start(0,-1,&selected,1,3);s=wait_status(p,0,0);assert(s.info.audio_stream==9);dts_playback_close(p);
 } else if(!strcmp(argv[1],"core") || !strcmp(argv[1],"nocore")) {
  scenario=!strcmp(argv[1],"core")?CORE_RECOVERY:NO_CORE_FAIL;
  p=start(0,4,NULL,0,0);
  if(scenario!=NO_CORE_FAIL) { wait_status(p,0,0);emit("{\"currentTime\":{\"currentTime\":123450}}");atomic_store(&allow_decode_failure,1); }
  if(scenario==NO_CORE_FAIL) { s=wait_status(p,1,0);assert(count(&core_opens)==0);assert(count(&opens)<=2); }
  else { wait_count(&accepted,2);assert(count(&core_opens)==1);assert(count(&opens)==2);assert(last_stream==4);assert(last_open_target==123.45); }
  dts_playback_close(p);
 } else if(!strcmp(argv[1],"pausedcore")) {
  scenario=CORE_RECOVERY;p=start(1,4,NULL,0,0);wait_status(p,0,0);
  emit("{\"currentTime\":{\"currentTime\":123450}}");atomic_store(&allow_decode_failure,1);
  wait_count(&loads,2);wait_count(&accepted,1);wait_count(&pauses,2);assert(last_open_target==123.45);
  int before=count(&accepted);for(int i=0;i<25;i++) { nap(); }assert(count(&accepted)<=before+1);dts_playback_close(p);
 } else if(!strcmp(argv[1],"cpu")) {
  scenario=CPU_BUDGET;p=start(0,4,NULL,0,0);s=wait_status(p,1,0);
  assert(strstr(s.error,"CPU budget"));assert(count(&opens)==2 && count(&core_opens)==1);dts_playback_close(p);
 } else if(!strcmp(argv[1],"volume")) {
  p=start(0,4,NULL,0,0);wait_count(&accepted,2);wait_count(&volumes,2);assert(last_volume==100);
  int before=count(&volumes);dts_playback_volume(p,25);wait_count(&volumes,before+1);assert(last_volume==25);
  before=count(&volumes);dts_playback_audio(p,9);wait_count(&loads,2);wait_count(&volumes,before+2);assert(last_volume==25);
  before=count(&volumes);dts_playback_volume(p,50);wait_count(&volumes,before+1);dts_playback_status(p,&s);assert(!s.failed);dts_playback_close(p);
 } else if(!strcmp(argv[1],"overflow")) {
  p=start(0,4,NULL,0,0);wait_count(&accepted,1);
  void (*cb)(void *,const char *);void *u;
  pthread_mutex_lock(&fixture);cb=native_event;u=native_user;pthread_mutex_unlock(&fixture);
  for(int i=0;i<40;i++)cb(u,"{\"playing\":{}}");
  s=wait_status(p,1,0);assert(strstr(s.error,"queue overflow"));dts_playback_close(p);
 } else if(!strcmp(argv[1],"controls")) {
  p=start(0,4,NULL,0,0);wait_count(&plays,1);wait_count(&accepted,2);
  for(int i=0;i<10;i++) { dts_playback_pause(p,0);emit("{\"loadCompleted\":{}}");nap(); }
  assert(count(&plays)==1);dts_playback_pause(p,1);wait_count(&pauses,1);
  for(int i=0;i<10;i++) { dts_playback_pause(p,1);nap(); }
  assert(count(&pauses)==1);dts_playback_close(p);
 } else if(!strcmp(argv[1],"stallpaced")) {
  scenario=NATIVE_STALL;atomic_store(&stall_wall_ns,INT64_C(100000000000));
  p=start(0,9,NULL,0,0);wait_settled();
  int before=count(&accepted);assert(before>100 && atomic_load(&native_full)==0);
  pthread_mutex_lock(&fixture);
  assert(fed_audio_pts-INT64_C(298381000000)>INT64_C(6000000000));
  assert(fed_video_pts-INT64_C(298381000000)>INT64_C(6000000000));
  pthread_mutex_unlock(&fixture);
  atomic_store(&stall_wall_ns,INT64_C(109000000000));wait_count(&loads,2);
  wait_count(&accepted,before+4);assert(atomic_load(&native_full)==0);
  assert(last_open_target==298.381);
  pthread_mutex_lock(&fixture);assert(frozen_clock>INT64_C(298381000000));pthread_mutex_unlock(&fixture);
  dts_playback_close(p);
 } else if(!strcmp(argv[1],"stallseekbudget") || !strcmp(argv[1],"stallprogressbudget") ||
           !strcmp(argv[1],"stallrefillbudget") || !strcmp(argv[1],"stallinternalbudget")) {
  scenario=NATIVE_REPEAT;
  third_load_playback_packets=324; /* allow over 30 s of native clock progress */
  stall_tick_ns=INT64_C(500000000);
  atomic_store(&stall_wall_ns,INT64_C(100000000000));
  dts_playback_next_dv(1);
  p=dts_playback_start("fixture://movie","",9,100,0,"window",0,NULL,0,0,1,0);
  assert(p);
  wait_count(&loads,3);
  wait_count(&accepted,12); /* two automatic loads, each after four packets */
  int expected_loads=5;
  if(!strcmp(argv[1],"stallseekbudget")) {
   /* A backward seek must get two recoveries even though the last two
    * loads stalled and the current pipeline barely advanced. */
   dts_playback_seek(p,42);wait_start(p,42,&s);
   assert(count(&seeks)==1 && count(&flushes)==0);
   expected_loads=6; /* includes the explicit seek load */
  } else if(!strcmp(argv[1],"stallinternalbudget")) {
   /* Refreshing subtitle cues repositions the demux without opening a
    * fresh recovery budget. The next stall goes directly to fallback. */
   dts_playback_seek_internal(p,101);wait_start(p,101,&s);
   assert(count(&seeks)==1 && count(&flushes)==0);
   expected_loads=4;
  } else if(!strcmp(argv[1],"stallrefillbudget")) {
   /* Split the third load's 32 seconds of progress around a refill that
    * pauses and resumes the same pipeline. Neither half reaches 30 s. */
   wait_count(&accepted,120);
   atomic_store(&buffer_contiguous,0);
   wait_count(&pauses,1);
   atomic_store(&no_clocks,1);
   wait_count(&accepted,count(&accepted)+24);
   atomic_store(&buffer_contiguous,20*1048576LL);
   wait_count(&plays,4);
   assert(count(&loads)==3);
   atomic_store(&no_clocks,0);
  }
  /* Each subsequent load stalls after four packets. A recovered budget
   * permits two attempts and still ends a persistent stall. */
  s=wait_status(p,1,0);
  if(count(&loads)!=expected_loads)
   fprintf(stderr,"expected %d loads, got %d (%s)\n",expected_loads,count(&loads),s.error);
  assert(count(&loads)==expected_loads && strstr(s.error,"two recovery"));
  dts_playback_close(p);
 } else if(!strcmp(argv[1],"stallrecover") || !strcmp(argv[1],"stallbound") ||
           !strcmp(argv[1],"stallnoclock") || !strcmp(argv[1],"stalltransient") ||
           !strcmp(argv[1],"stallpause") || !strcmp(argv[1],"stallseek") || !strcmp(argv[1],"stallpausedseek") ||
           !strcmp(argv[1],"stallrecovernoclock") || !strcmp(argv[1],"stallrecovercancel") || !strcmp(argv[1],"stallseeknoclock") || !strcmp(argv[1],"stallrecoverunloaded")) {
  scenario=!strcmp(argv[1],"stallrecoverunloaded")?NATIVE_RECOVERY_UNLOADED:
           (!strcmp(argv[1],"stallrecovernoclock") || !strcmp(argv[1],"stallrecovercancel") || !strcmp(argv[1],"stallseeknoclock"))?NATIVE_RECOVERY_NO_CLOCK:
           !strcmp(argv[1],"stallbound")?NATIVE_REPEAT:
           !strcmp(argv[1],"stallnoclock")?NATIVE_NO_CLOCK:
           !strcmp(argv[1],"stalltransient")?NATIVE_TRANSIENT:NATIVE_STALL;
  atomic_store(&stall_wall_ns,INT64_C(100000000000));
  p=start(0,9,NULL,0,0);wait_count(&accepted,4);
  dts_playback_volume(p,25);wait_count(&volumes,3);
  int user_seek=!strcmp(argv[1],"stallseek") || !strcmp(argv[1],"stallpausedseek") || !strcmp(argv[1],"stallseeknoclock");
  if(user_seek) {
   atomic_store(&jam_native,1);
   for(int i=0;i<1500 && atomic_load(&native_full)<25;i++) { nap(); }assert(atomic_load(&native_full)>=25);
   if(!strcmp(argv[1],"stallpausedseek") || !strcmp(argv[1],"stallseeknoclock")) { dts_playback_pause(p,1);wait_count(&pauses,1); }
   dts_playback_seek(p,42);wait_count(&loads,2);assert(count(&flushes)==0 && (last_seek==42 || last_open_target==42));
   if(!strcmp(argv[1],"stallpausedseek") || !strcmp(argv[1],"stallseeknoclock")) { wait_count(&pauses,2);dts_playback_pause(p,0); }
   wait_count(&plays,2);
   if(!strcmp(argv[1],"stallseeknoclock")) { wait_count(&loads,3);wait_count(&loads,4);s=wait_status(p,1,0);assert(strstr(s.error,"two recovery")); }
  } else if(!strcmp(argv[1],"stallpause")) {
   dts_playback_pause(p,1);wait_count(&pauses,1);wait_settled();
   atomic_store(&jam_native,1);atomic_fetch_add(&stall_wall_ns,INT64_C(60000000000));
   for(int i=0;i<40;i++) { nap(); }assert(count(&loads)==1);
   dts_playback_pause(p,0);wait_count(&loads,2);
  } else {
   atomic_store(&jam_native,1);
   if(scenario==NATIVE_NO_CLOCK || scenario==NATIVE_TRANSIENT) {
    for(int i=0;i<1500 && atomic_load(&native_full)<100;i++)nap();
    assert(atomic_load(&native_full)>=30);assert(count(&loads)==1);
    dts_playback_status(p,&s);assert(!s.failed);
   } else {
    wait_count(&loads,2);
    if(scenario==NATIVE_REPEAT || scenario==NATIVE_RECOVERY_UNLOADED || (scenario==NATIVE_RECOVERY_NO_CLOCK && strcmp(argv[1],"stallrecovercancel"))) {
     wait_count(&loads,3);s=wait_status(p,1,0);assert(strstr(s.error,"two recovery"));
    }
   }
  }
  if(scenario==NATIVE_STALL && !user_seek) {
   wait_count(&plays,2);wait_count(&volumes,5);
   assert(last_stream==9 && last_volume==25 && last_open_target>0);
   /* Reload targets the renderer's final clock, never the blocked packet. */
   pthread_mutex_lock(&fixture);
   assert(original_stall_clock==INT64_C(298381000000));
   assert(stall_audio_pts-original_stall_clock>INT64_C(5000000000));
   assert(stall_video_pts-original_stall_clock>INT64_C(5000000000));
   assert(last_open_target*1e9==original_stall_clock);
   pthread_mutex_unlock(&fixture);
   wait_count(&accepted,20);pthread_mutex_lock(&fixture);assert(frozen_clock>original_stall_clock);pthread_mutex_unlock(&fixture);
  }
  dts_playback_close(p);
 } else if(!strcmp(argv[1],"sustained")) {
  scenario=SUSTAINED;p=start(0,4,NULL,0,0);wait_count(&accepted,1);wait_settled();
  for(int second=1;second<=30;second++) {
   char event[96];snprintf(event,sizeof event,"{\"currentTime\":{\"currentTime\":%d}}",second*1000);emit(event);
   wait_settled();
  }
  atomic_store(&stall_transport,1);
  emit("{\"currentTime\":{\"currentTime\":30100}}");
  for(int i=0;i<1500 && !atomic_load(&transport_stalled);i++) nap();
  assert(atomic_load(&transport_stalled));
  /* A 2.052s HTTP range stall after 30s must leave BOTH native buffers ahead
   * of presentation. The former 1.6s lead cannot survive this observed delay. */
  emit("{\"currentTime\":{\"currentTime\":32152}}");
  pthread_mutex_lock(&fixture);assert(fed_audio_pts>INT64_C(32152000000));assert(fed_video_pts>INT64_C(32152000000));pthread_mutex_unlock(&fixture);
  atomic_store(&stall_transport,0);atomic_store(&release_transport,1);wait_count(&accepted,760);
  dts_playback_status(p,&s);assert(!s.failed && count(&plays)==1);dts_playback_close(p);
 } else if(!strcmp(argv[1],"dv-startup-no-dts")) {
  scenario=DV_STARTUP_NO_DTS;
  // 1. NV_DTS_ROUTE_NO_STARTUP blocks automatic DTS startup without blocking manual DV DTS switches.
  DtsTrack dts_sel={.kind=DTS_AUDIO,.channels=6};strcpy(dts_sel.language,"en");strcpy(dts_sel.codec,"dts");
  dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,NV_DTS_ROUTE_NO_STARTUP);
  p=start(0,-1,&dts_sel,0,2);s=wait_status(p,1,0);assert(strstr(s.error,"safely identify"));
  assert(atomic_load(&last_audio_route_off)==0 && count(&loads)==0);dts_playback_close(p);
  // 2. Empty selected.codec with ambiguous [en dts, en ac3] fails safely instead of guessing AC-3.
  DtsTrack amb_sel={.kind=DTS_AUDIO,.channels=6};strcpy(amb_sel.language,"en");
  dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,NV_DTS_ROUTE_NO_STARTUP);
  p=start(0,-1,&amb_sel,0,1);s=wait_status(p,1,0);assert(strstr(s.error,"safely identify"));
  assert(count(&loads)==0);dts_playback_close(p);
  // 3. Startup on AC-3 succeeds and manual switch to DTS works inside the active DV session.
  DtsTrack ac3_sel={.kind=DTS_AUDIO,.channels=6};strcpy(ac3_sel.language,"en");strcpy(ac3_sel.codec,"ac3");
  dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,NV_DTS_ROUTE_NO_STARTUP);
  p=start(0,-1,&ac3_sel,1,2);s=wait_status(p,0,0);assert(!s.failed && last_stream==2);
  assert(atomic_load(&last_audio_route_off)==0);
  dts_playback_audio(p,1);wait_count(&loads,2);s=wait_status(p,0,0);
  assert(!s.failed && s.info.audio_stream==1 && last_stream==1);dts_playback_close(p);
  // 4. Original + EDID+: NV_DTS_ROUTE_NATIVE still starts on DTS untouched.
  dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,NV_DTS_ROUTE_NATIVE);
  p=start(0,-1,&dts_sel,0,2);s=wait_status(p,0,0);assert(!s.failed && s.info.audio_stream==1);
  assert(atomic_load(&last_audio_route_off)==NV_DTS_ROUTE_NATIVE);dts_playback_close(p);
 } else if(!strcmp(argv[1],"hd-umbrella")) {
  scenario=DV_SUBTYPE;
  /* A TV's plain DTS-HD label is the umbrella. With explicit HRA and Master
   * Audio rows it does not identify either one: no positional guess. */
  subtype_title_mode=15;
  DtsTrack sel={.kind=DTS_AUDIO,.channels=6};strcpy(sel.codec,"dts-hd");
  dts_playback_next_dv(0);dts_playback_next_audio_route(0,0,0);
  p=startp(0,-1,&sel,1,3,0);s=wait_status(p,1,0);
  assert(strstr(s.error,"safely identify"));dts_playback_close(p);
  strcpy(sel.language,"en");
  dts_playback_next_dv(0);dts_playback_next_audio_route(0,0,0);
  p=startp(0,-1,&sel,1,3,0);s=wait_status(p,1,0);
  assert(strstr(s.error,"safely identify"));dts_playback_close(p);
  /* The same umbrella accepts a single compatible row, whether it is HRA or
   * Master Audio. */
  sel.language[0]=0;
  subtype_title_mode=16;
  dts_playback_next_dv(0);dts_playback_next_audio_route(0,0,0);
  p=startp(0,-1,&sel,0,2,0);s=wait_status(p,0,0);
  assert(!s.failed && s.info.audio_stream==2);dts_playback_close(p);
  subtype_title_mode=6;
  dts_playback_next_dv(0);dts_playback_next_audio_route(0,0,0);
  p=startp(0,-1,&sel,0,2,0);s=wait_status(p,0,0);
  assert(!s.failed && s.info.audio_stream==2);dts_playback_close(p);
  /* Strict non-MA scanned evidence remains strict: HRA wins over MA even
   * when a count mismatch forces metadata reidentification. */
  subtype_title_mode=15;
  dts_playback_next_dv(0);dts_playback_next_audio_route(0,0,0);
  p=startx(0,-1,&sel,0,2,1,1);s=wait_status(p,0,0);
  assert(!s.failed && s.info.audio_stream==1);dts_playback_close(p);
  /* A confirmed ordinal also preserves the identified MA row under the same
   * generic umbrella label. */
  dts_playback_next_dv(0);dts_playback_next_audio_route(0,0,0);
  p=startp(0,-1,&sel,1,3,1);s=wait_status(p,0,0);
  assert(!s.failed && s.info.audio_stream==2 && last_stream==2);dts_playback_close(p);
  subtype_title_mode=0;
 } else if(!strcmp(argv[1],"dv-subtype")) {
  scenario=DV_SUBTYPE;subtype_title_mode=1;
  /* The exact MKV subtype is explicit: metadata matching chooses only the
   * DTS-HD MA row even though FFmpeg reports both DTS variants as "dts". */
  DtsTrack sel={.kind=DTS_AUDIO,.channels=6};strcpy(sel.language,"en");strcpy(sel.codec,"A_DTS/LOSSLESS");
  dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,0);
  p=start(0,-1,&sel,0,1);s=wait_status(p,0,0);
  assert(!s.failed && s.info.audio_stream==2 && last_stream==2);dts_playback_close(p);
  /* The same rows with a generic DTS label are real ambiguity: no guess. */
  strcpy(sel.codec,"dts");
  dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,0);
  p=start(0,-1,&sel,0,1);s=wait_status(p,1,0);assert(strstr(s.error,"safely identify"));dts_playback_close(p);
  /* Titles are only corroborating evidence. If they are absent, uninformative,
   * or one row remains indistinct, the exact subtype must not be inferred. */
  strcpy(sel.codec,"A_DTS/LOSSLESS");
  int ambiguous_title_modes[] = {0, 2, 3, 5, 8};
  for(size_t tm=0;tm<sizeof ambiguous_title_modes/sizeof ambiguous_title_modes[0];tm++) {
   subtype_title_mode=ambiguous_title_modes[tm];
   dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,0);
   p=start(0,-1,&sel,0,1);s=wait_status(p,1,0);assert(strstr(s.error,"safely identify"));dts_playback_close(p);
  }
  /* A generic title such as "DTS 5.1" does not disprove the explicit subtype:
   * with a single DTS-HD candidate it remains non-discriminating, not a veto. */
  int single_title_modes[] = {4, 6, 7, 10};
  for(size_t tm=0;tm<sizeof single_title_modes/sizeof single_title_modes[0];tm++) {
   subtype_title_mode=single_title_modes[tm];
   dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,0);
   p=start(0,-1,&sel,0,1);s=wait_status(p,0,0);assert(!s.failed && s.info.audio_stream==2);dts_playback_close(p);
  }
  /* HRA is a precise different subtype, not a broad DTS-HD label: it must not
   * compete with the remaining Master Audio candidate. */
  int hra_title_modes[] = {9, 11};
  for(size_t tm=0;tm<sizeof hra_title_modes/sizeof hra_title_modes[0];tm++) {
   subtype_title_mode=hra_title_modes[tm];
   dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,0);
   p=start(0,-1,&sel,0,1);s=wait_status(p,0,0);assert(!s.failed && s.info.audio_stream==2);dts_playback_close(p);
  }
  /* DTS:X is Master Audio evidence inside the title itself; a parenthetical
   * core note must not veto it. A generic concurrent DTS row remains real
   * ambiguity, while a core-titled row can be excluded without guessing. */
  subtype_title_mode=12;
  dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,0);
  p=start(0,-1,&sel,0,1);s=wait_status(p,1,0);assert(strstr(s.error,"safely identify"));dts_playback_close(p);
  subtype_title_mode=13;
  dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,0);
  p=start(0,-1,&sel,0,1);s=wait_status(p,0,0);assert(!s.failed && s.info.audio_stream==2);dts_playback_close(p);
  /* A position taken from the TV list is not MKV provenance, even when the
   * counts match: metadata must reidentify the Master Audio row instead of
   * accepting the core-titled row at that position. */
  subtype_title_mode=1;
  strcpy(sel.codec,"dts-hd ma");
  dts_playback_next_dv(0);dts_playback_next_audio_route(0,0,0);
  p=startp(0,-1,&sel,0,3,0);s=wait_status(p,0,0);assert(!s.failed && s.info.audio_stream==2 && last_stream==2);dts_playback_close(p);
  /* The unconfirmed-position control remains fail-closed when the generic
   * label or absent titles leave multiple DTS rows indistinguishable. */
  subtype_title_mode=1;
  strcpy(sel.codec,"dts");
  dts_playback_next_dv(0);dts_playback_next_audio_route(0,0,0);
  p=startp(0,-1,&sel,0,3,0);s=wait_status(p,1,0);assert(strstr(s.error,"safely identify"));dts_playback_close(p);
  subtype_title_mode=0;
  strcpy(sel.codec,"dts-hd ma");
  dts_playback_next_dv(0);dts_playback_next_audio_route(0,0,0);
  p=startp(0,-1,&sel,0,3,0);s=wait_status(p,1,0);assert(strstr(s.error,"safely identify"));dts_playback_close(p);
  /* The same weak core note must not veto frame-proven non-MA DTS-HD when the
   * ordinal is confirmed in the file. */
  subtype_title_mode=14;
  strcpy(sel.codec,"dts-hd");
  dts_playback_next_dv(1);dts_playback_next_audio_route(0,0,0);
  p=startx(0,-1,&sel,0,2,1,1);s=wait_status(p,0,0);assert(!s.failed && s.info.audio_stream==2);dts_playback_close(p);
  subtype_title_mode=0;
 } else assert(0);
 assert(count(&creates)==count(&destroys));printf("DTS playback %s passed\n",argv[1]);return 0;
}

int dts_pipeline_volume(DtsPipeline *p,int pct) {
 assert(p->loaded);pthread_mutex_lock(&fixture);volumes++;last_volume=pct;pthread_mutex_unlock(&fixture);return pct!=50;
}

/* Deterministic CPU-budget check; native waits still use the real wall clock. */
int __real_clock_gettime(clockid_t,struct timespec *);
int __wrap_clock_gettime(clockid_t clock,struct timespec *out) {
 if(scenario==SUSTAINED && clock==CLOCK_MONOTONIC && atomic_load(&refill_wall_ns)) {
  int64_t ns=atomic_load(&refill_wall_ns);out->tv_sec=ns/INT64_C(1000000000);out->tv_nsec=ns%INT64_C(1000000000);return 0;
 }
 if((scenario>=NATIVE_STALL || scenario==SEAMLESS) && clock==CLOCK_MONOTONIC) {
  int64_t ns=atomic_load(&stall_wall_ns);out->tv_sec=ns/INT64_C(1000000000);out->tv_nsec=ns%INT64_C(1000000000);return 0;
 }
 if(scenario==CPU_BUDGET && (clock==CLOCK_MONOTONIC || clock==CLOCK_THREAD_CPUTIME_ID)) {
  out->tv_sec=clock==CLOCK_MONOTONIC?fake_wall:fake_thread_cpu;
  out->tv_nsec=0;return 0;
 }
 return __real_clock_gettime(clock,out);
}
