#include "../app_id.h"
#include "dts_playback.h"
#include "../mediaurl.h"
#include "dts_engine.h"
#include "dts_audio_codec.h"
#include "dts_pipeline.h"
#include "dts_picture_diag.h"
#ifdef NV_DTS_PICTURE_DIAG
#include "dts_video_diag.h"
#endif
#include "../js.h"
#include "../linguas.h"
#include "../audioinfo.h"
#include "../mediaurl.h"
#include <ctype.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define DTS_EVENTS 32
#define DTS_EVENT_SIZE 2048
#define DTS_SUB_CUES 64
#define DTS_SUB_BYTES (16u * 1024u * 1024u)
/* Keep enough media queued to cover multi-second HTTP range reads on TVs.
 * Compressed byte limits in the native pipeline remain the hard memory cap. */
#define DTS_FEED_AHEAD_SECONDS 6.0
#define DTS_STALL_SECONDS 8.0
#define DTS_STALL_SEEK_SECONDS 2.0
#define DTS_STALL_RETRIES 2
#define DTS_STALL_PROGRESS_SECONDS 30.0
#define DTS_REFILL_TV_FULL_SECONDS 4.0   /* external audio: TV full this long ends the wait */
#define DTS_REFILL_FULL_SECONDS 0.10
#define DTS_REFILL_MIN_SECONDS 0.25
#define DTS_TIMESTAMP_RETRIES 2
/* Reset only after real presentation progress, not time spent reloading. */
#define DTS_TIMESTAMP_PROGRESS_SECONDS 30.0
typedef struct { DtsSubtitle cue; unsigned revision; } DtsQueuedSubtitle;
#define DTS_DV_STARVED_WINDOWS 4
enum { DTS_SEEK_INTERNAL = 1, DTS_SEEK_USER };
#if defined(NV_DTS_FFMPEG) || defined(DTS_PLAYBACK_TEST_HOOKS)
enum { DTS_ENGINE_ENABLED = 1 };
#else
enum { DTS_ENGINE_ENABLED = 0 };
#endif

struct DtsPlayback {
  int seamless, seamless_disabled, clock_guard;
  double clock_target, clock_anchor;
  int clock_advances;
#ifdef NV_DTS_PICTURE_DIAG
  unsigned picture_epoch,picture_samples;
  int64_t picture_last_pts;
  size_t picture_last_size;
#endif
  int truehd, dts_off;       /* audio route snapshot (dts_audio_codec.h) */
  int (*receiver_probe)(void);
  int no_startup_dts;        /* reject DTS when native DTS won on startup */
  int allow_p7, dv, feed_dv, starved; /* Dolby Vision path: passthrough audio, starvation fallback. */
  pthread_t thread;
  pthread_mutex_t lock;
  pthread_cond_t wake;
  DtsEngine *engine;
  DtsPipeline *pipeline;
  DtsSubtitles *subtitle_decoder;
  DtsQueuedSubtitle subtitles[DTS_SUB_CUES];
  int subtitle_count, subtitle_stream, subtitle_dirty;
  int subtitle_drop_logged, subtitle_skip_logged;   /* logged once per session */
  size_t subtitle_bytes;
  unsigned subtitle_revision;
  double subtitle_cursor;
  char url[NV_MEDIA_URL_MAX], headers[2048], window[64];
  char events[DTS_EVENTS][DTS_EVENT_SIZE];
  int event_read, event_write, event_count;
  int stop, pause, pause_dirty, seek_dirty, audio_dirty, volume, volume_dirty;
  int audio_stream, major, native_audio_error, load_complete, suppress_events, clock_seen;
  DtsTrack selected;
  int source_ordinal, source_count, selected_known, source_ordinal_confirmed;
  int selected_subtype_exact;
  /* External audio (test): the session plays the audio of another file.
   * Fixed at start; a new offset waits for the seek that applies it. */
  int external, ext_offset_ms, ext_offset_dirty;
  int64_t ext_bytes_prev;   /* the other version's bytes at the last rate window (worker only) */
  /* Another version requested (main thread, under lock) and the one the
   * worker is applying now (worker only). */
  int ext_swap, ext_swap_now, ext_swap_track, ext_swap_only, ext_failed_said;
  int ext_offset_live;   /* the pending offset applies without a seek */
  int ext_offset_quiet;  /* ...at a quiet moment (an automatic check while playing) */
  int match_req, match_result;   /* "Match automatically" (2: the audio refine) */
  int match_stop;                /* the person stopped the scan */
  int match_track, match_track_dirty;   /* this file's track for the match (Scan again), -1 Auto */
  int map_n, map_dirty; int64_t map_ini_ns[DTS_ENGINE_MAP_MAX]; int map_ms[DTS_ENGINE_MAP_MAX];   /* the edit map */
  double prefetch_req;           /* a coming jump target (dts_playback_prefetch) */
  DtsMatchInfo match_info;
  int ext_speed_ppm, ext_now_speed;   /* other version's speed (from a match) */
  char ext_swap_url[NV_MEDIA_URL_MAX], ext_swap_headers[2048], ext_swap_langs[64];
  char ext_now_url[NV_MEDIA_URL_MAX], ext_now_headers[2048], ext_now_langs[64];
  int ext_now_track, ext_now_only, ext_now_offset;
  double target, presented, preroll_target, resume_pct;
  DtsPlaybackStatus status;
#ifdef NV_DTS_WEBOS_RECOVERY
  int refill_active, refill_interrupted, watchdog_stop;
  double refill_watch_since;
#endif
};

static void clearSubtitles(DtsPlayback *p) {
  pthread_mutex_lock(&p->lock);
  for (int i = 0; i < p->subtitle_count; i++) free(p->subtitles[i].cue.rgba);
  p->subtitle_count = 0; p->subtitle_bytes = 0; p->subtitle_revision++;
  pthread_mutex_unlock(&p->lock);
  dts_subtitles_flush(p->subtitle_decoder);
}
/* Worker only: re-create the decoder after a demux reopen; its parameters are
 * borrowed from that particular FFmpeg context. */
static int selectSubtitle(DtsPlayback *p, int stream) {
  const DtsMediaInfo *info = dts_engine_info(p->engine);
  if (stream < -1) {
    int ordinal = -2 - stream, count = 0;
    stream = -1;
    for (int i = 0; info && i < info->n_tracks; i++)
      if (info->tracks[i].kind == DTS_SUBTITLE && count++ == ordinal) {
        stream = info->tracks[i].stream_index; break;
      }
  }
  clearSubtitles(p);
  dts_subtitles_destroy(p->subtitle_decoder); p->subtitle_decoder = NULL;
  if (stream >= 0) {
    const void *params = dts_engine_subtitle_parameters(p->engine, stream);
    if (!params || !(p->subtitle_decoder = dts_subtitles_create(params))) return 0;
  }
  pthread_mutex_lock(&p->lock);
  p->subtitle_stream = stream;
  pthread_mutex_unlock(&p->lock);
  return 1;
}

int dts_playback_enabled(void) {
#if defined(NV_WEBOS) && defined(NV_DTS_FFMPEG)
  /* Native playback remains first; this only makes error-triggered conversion
   * available when the shipped decoder and firmware adapter can run. */
  return dts_engine_available() && dts_pipeline_available(0);
#else
  return 0;
#endif
}

static void nativeEvent(void *user, const char *json) {
  DtsPlayback *p = user;
  if (!json) return;
  pthread_mutex_lock(&p->lock);
  if (!p->stop && !p->suppress_events) {
    if (js_num(json, NULL, "errorCode", -1) == 200) {
      p->native_audio_error = 1;
      pthread_cond_signal(&p->wake);
      pthread_mutex_unlock(&p->lock);
      return;
    }
    if (js_tem(json, NULL, "seekDone")) p->pause_dirty = 1;
    if (js_tem(json, NULL, "loadCompleted") && !p->load_complete) {
      p->load_complete = 1; p->pause_dirty = 1; p->volume_dirty = 1;
    }
    {
      double time = js_num(json, NULL, "currentTime", -1);
      if (isfinite(time) && time >= 0 && time < 9e12) {
        /* Flush callbacks can still carry the retired segment's clock. */
        if (p->clock_guard &&
            (time / 1000.0 < p->clock_target - 1.0 ||
             time / 1000.0 > (p->clock_seen ? p->clock_target + 10.0 : p->clock_target + 1.0))) {
          pthread_mutex_unlock(&p->lock);
          return;
        }
        if (p->clock_guard) {
          double seconds = time / 1000.0;
          if (!p->clock_seen) p->clock_anchor = seconds;
          else if (seconds > p->clock_anchor + 0.02) { p->clock_advances++; p->clock_anchor = seconds; }
        }
        p->presented = time / 1000.0;
        p->clock_seen = 1;
      }
    }
    if (js_tem(json, NULL, "currentTime") && p->event_count) {
      int last = (p->event_write + DTS_EVENTS - 1) % DTS_EVENTS;
      if (js_tem(p->events[last], NULL, "currentTime") && strlen(json) < DTS_EVENT_SIZE) {
        snprintf(p->events[last], DTS_EVENT_SIZE, "%s", json);
        pthread_mutex_unlock(&p->lock);
        return;
      }
    }
    /* Overflow is a failure, never discard a potentially important event. */
    if (p->event_count == DTS_EVENTS || strlen(json) >= DTS_EVENT_SIZE) {
      p->status.failed = 1;
      snprintf(p->status.error, sizeof p->status.error, "DTS pipeline event queue overflow");
    } else {
      snprintf(p->events[p->event_write], DTS_EVENT_SIZE, "%s", json);
      p->event_write = (p->event_write + 1) % DTS_EVENTS;
      p->event_count++;
    }
  }
  pthread_cond_signal(&p->wake);
  pthread_mutex_unlock(&p->lock);
}
static void fail(DtsPlayback *p, const char *error) {
  pthread_mutex_lock(&p->lock);
  p->status.failed = 1;
  snprintf(p->status.error, sizeof p->status.error, "%s", error ? error : "DTS playback failed");
  pthread_mutex_unlock(&p->lock);
}
static int stopped(DtsPlayback *p) {
  int value;
  pthread_mutex_lock(&p->lock);
  value = p->stop || p->status.failed;
  pthread_mutex_unlock(&p->lock);
  return value;
}
static void rest(DtsPlayback *p) {
  struct timespec t;
  clock_gettime(CLOCK_REALTIME, &t);
  t.tv_nsec += 10000000;
  if (t.tv_nsec >= 1000000000) { t.tv_sec++; t.tv_nsec -= 1000000000; }
  pthread_mutex_lock(&p->lock);
  if (!p->stop) pthread_cond_timedwait(&p->wake, &p->lock, &t);
  pthread_mutex_unlock(&p->lock);
}
/* Codecs this session can feed: DTS is converted; on the Dolby Vision path
 * AC-3 and E-AC-3 pass through. Anything else belongs to the native player. */
static int codecFeeds(const DtsPlayback *p, const char *codec) {
  return nv_dts_audio_feeds(codec, p->dv || p->feed_dv, p->truehd, p->dts_off);
}
/* The engine usually collapses every DTS variant to "dts". A generic engine
 * label cannot disprove the exact MKV codec carried in selected.codec, but a
 * different explicit subtype in codec/title does contradict it. Generic "dts"
 * stays non-discriminating: multiple possible DTS variants remain ambiguous. */
static int titleHasWord(const char *title, const char *key) {
  if (!title) return 0;
  for (const char *p = title; p[0]; p++) {
    int j = 0;
    while (key[j] && tolower((unsigned char)p[j]) == key[j]) j++;
    if (!key[j] && (p == title || !isalnum((unsigned char)p[-1])) &&
        (!p[j] || !isalnum((unsigned char)p[j]))) return 1;
  }
  return 0;
}
static int titleSaysDtsCore(const char *title) {
  return titleHasWord(title, "core");
}
static int titleHasAdjacentWords(const char *title, const char *first, const char *second) {
  size_t nf = strlen(first), ns = strlen(second);
  if (!title) return 0;
  for (const char *p = title; p[0]; p++) {
    size_t j = 0;
    const char *q;
    if (p != title && isalnum((unsigned char)p[-1])) continue;
    while (j < nf && tolower((unsigned char)p[j]) == first[j]) j++;
    if (j != nf || isalnum((unsigned char)p[j])) continue;
    q = p + nf;
    while (*q && !isalnum((unsigned char)*q)) q++;
    for (j = 0; j < ns && tolower((unsigned char)q[j]) == second[j]; j++);
    if (j == ns && !isalnum((unsigned char)q[j])) return 1;
  }
  return 0;
}
static int titleSaysDtsHra(const char *title) {
  return titleHasWord(title, "hra") ||
         titleHasAdjacentWords(title, "high", "resolution");
}
static int titleSaysDtsX(const char *title) {
  return titleHasWord(title, "dtsx") || titleHasAdjacentWords(title, "dts", "x");
}
static int selectedCodecMatches(const DtsTrack *selected, const DtsTrack *t,
                                int ordinalConfirmed, int subtypeExact) {
  if (!selected->codec[0]) return 1;
  const char *sf = audioinfo_codec(selected->codec);
  const char *cf = audioinfo_codec(t->codec);
  if (!sf[0] || !cf[0]) return 1;
  if (!strcmp(sf, cf)) return 1;
  int sDts = !strncmp(sf, "DTS", 3), cDts = !strncmp(cf, "DTS", 3);
  if (!sDts || !cDts) return 0;
  if (!strcasecmp(selected->codec, "A_DTS")) return 0;   /* plain DTS exact, not a DTS-HD row */
  if (strcmp(sf, "DTS") && !strcmp(cf, "DTS")) {
    const char *tf = audioinfo_codec(t->title);
    if (titleSaysDtsX(t->title)) return !strcmp(sf, "DTS-HD MA") || (!strcmp(sf, "DTS-HD") && !subtypeExact);
    if (!strncmp(tf, "DTS", 3) && strcmp(tf, "DTS")) {
      if (!strcmp(tf, sf)) return 1;
      /* DTS-HD MA contradicts non-MA DTS-HD only when that non-MA subtype is
       * exact scanned/CodecID evidence. A TV's plain "dts-hd" is the umbrella
       * label and also covers Master Audio. */
      if (!strcmp(tf, "DTS-HD MA") && !strcmp(sf, "DTS-HD")) return !subtypeExact;
      if (titleSaysDtsHra(t->title)) return !strcmp(sf, "DTS-HD");
    } else if (titleSaysDtsCore(t->title) &&
               !(ordinalConfirmed && (!strcmp(sf, "DTS-HD MA") || !strcmp(sf, "DTS-HD")))) return 0;
    return 1;   /* absent, generic or under-specified titles do not discriminate; on a
                 * confirmed ordinal, a core note is weaker than Master Audio evidence */
  }
  if (!strcmp(sf, "DTS") && strcmp(cf, "DTS")) return 1;
  return 0;
}
static int selectedHasIdentity(const DtsTrack *selected) {
  /* Channels alone are not identity: rows the converter cannot feed must not
   * make the only feedable same-channel row win by elimination. An unknown
   * codec label is likewise non-discriminating. */
  return selected->language[0] ||
         (selected->codec[0] && audioinfo_codec(selected->codec)[0]);
}
static int trackMatches(DtsPlayback *p, const DtsTrack *t, int ordinalConfirmed) {
  return t->kind == DTS_AUDIO && codecFeeds(p, t->codec) &&
      selectedCodecMatches(&p->selected, t, ordinalConfirmed, p->selected_subtype_exact) &&
      (!p->selected.language[0] || ling_casa(t->language, p->selected.language)) &&
      (!p->selected.channels || t->channels == p->selected.channels);
}
static double clockSeconds(clockid_t clock);
static void retirePipeline(DtsPlayback *p, double target) {
  dts_pipeline_destroy(p->pipeline); p->pipeline = NULL;
  pthread_mutex_lock(&p->lock);
  p->event_count = p->event_read = p->event_write = 0;
  p->load_complete = 0; p->native_audio_error = 0; p->volume_dirty = 1;
  p->presented = p->preroll_target = target; p->clock_seen = 0; p->clock_guard = 0;
  p->suppress_events = 0;
  pthread_mutex_unlock(&p->lock);
}
static int prepareMode(DtsPlayback *p, int stream, int core, double target,int reuse) {
  const DtsMediaInfo *info=dts_engine_info(p->engine);
  /* A native Load is single-use. Retire its callbacks before reconfiguration. */
  pthread_mutex_lock(&p->lock);
  p->suppress_events = 1;
  p->status.prepared = 0; p->status.media_id[0] = 0;
  p->status.buffer = (DtsBufferInfo){0};
  p->status.buffered_until = 0;
  p->status.buffering_ms = 0;
  p->load_complete = 0;
  pthread_mutex_unlock(&p->lock);
  retirePipeline(p, target);
  /* Reloading selects the exact same source stream and resets encoder delay. */
  double began = clockSeconds(CLOCK_MONOTONIC), opened;
  /* reuse>0: keep the open container and reposition it through
   * engine_seek/engine_audio. reuse<0: the caller already repositioned the
   * demux (audio format change); skip source work and only rebuild the
   * native Load. */
  int reused=(reuse<0 && info!=NULL);
  if(!reused && reuse>0 && info && stream>=0) {
    nativeEvent(p,"{\"dtsStage\":{\"name\":\"source-seek-requested\"}}");
    if(p->ext_swap_now) {
      /* Another version: only it is reopened, this source stays (owner,
       * 07/11). Refusal goes once to video.c's own-audio fallback. */
      p->ext_swap_now=0;
      dts_engine_external_speed(p->engine,p->ext_now_speed);
      reused=dts_engine_external_replace(p->engine,p->ext_now_url,p->ext_now_headers,p->ext_now_langs,
                                         p->ext_now_offset,p->ext_now_track,p->ext_now_only,target)>=0;
      if(!reused) { fail(p,dts_engine_error(p->engine)); return 0; }
      nativeEvent(p,"{\"dtsStage\":{\"name\":\"external-swap\"}}");
    } else
    /* External audio (D) repositions both sources in engine_seek; the main
     * file's audio is never selected, so no engine_audio there. */
    reused=(p->external || info->audio_stream==stream ? dts_engine_seek(p->engine,target) :
            dts_engine_audio(p->engine,stream,core,target))>=0;
    if(!reused && stopped(p)) return 0;
    if(!reused) nativeEvent(p,"{\"dtsStage\":{\"name\":\"source-seek-reopen\"}}");
  }
  if(!reused) {
    nativeEvent(p,"{\"dtsStage\":{\"name\":\"source-open-requested\"}}");
    if (dts_engine_open(p->engine, p->url, p->headers, stream, core, target) < 0) {
      fail(p, dts_engine_error(p->engine)); return 0;
    }
  }
  info=dts_engine_info(p->engine);
#ifdef NV_MP4_BD_TEST
  if (p->dv && info && dts_engine_hdr10_base(p->engine)) {
    p->dv=0; p->feed_dv=1;
    nativeEvent(p,"{\"dtsStage\":{\"name\":\"prepared-hdr10-base-route\"}}");
  }
#endif
  int pct_resume=p->resume_pct>0;
  if(pct_resume) {
    double pct=p->resume_pct;p->resume_pct=0;
    if(!info || info->duration_ns<=0) { fail(p,"Resume duration unavailable");return 0; }
    target=(info->duration_ns/1e9)*(pct/100.0);
    if (dts_engine_seek(p->engine,target)<0) { fail(p,dts_engine_error(p->engine)); return 0; }
    pthread_mutex_lock(&p->lock);
    p->presented=p->preroll_target=target;
    if(!p->seek_dirty) p->target=target;
    pthread_mutex_unlock(&p->lock);
    nativeEvent(p,"{\"dtsStage\":{\"name\":\"startup-resume\"}}");
  }
  if (stream < 0 && info && !reused && !p->external) {
    int i, count = 0, desired = -1, matches = 0, first_audio = -1;
    for (i = 0; i < info->n_tracks; i++) {
      const DtsTrack *t = &info->tracks[i];
      if (t->kind != DTS_AUDIO) continue;
      if (first_audio < 0) first_audio = t->stream_index;
      if (count++ == p->source_ordinal) desired = t->stream_index;
    }
    if (!p->source_count) desired = first_audio;
    /* A TV position is only a hint: it does not become file provenance because
     * the counts happen to match. Confirmed MKV ordinals (and the trivial
     * single-audio case) may use exact positional validation; otherwise the
     * worker must reidentify the row uniquely by metadata across the file. */
    int ordinal_usable = p->source_ordinal_confirmed || count == 1;
    int ordinal_matches = !p->source_count || (!p->selected_known && ordinal_usable);
    if (p->source_count && ordinal_usable) {
      for (i = 0; i < info->n_tracks; i++)
        if (info->tracks[i].stream_index == desired && trackMatches(p, &info->tracks[i], 1))
          ordinal_matches = 1;
    }
    if ((p->source_count && count != p->source_count) || !ordinal_matches) {
      /* A reordered, filtered or merely TV-positional list needs a unique
       * metadata match. */
      desired = -1;
      for (i = 0; i < info->n_tracks; i++) {
        const DtsTrack *t = &info->tracks[i];
        if (p->selected_known && selectedHasIdentity(&p->selected) && trackMatches(p, t, 0)) {
          desired = t->stream_index; matches++;
        }
      }
      if (matches != 1) desired = -1;
    }
    for (i = 0; i < info->n_tracks; i++)
      if (info->tracks[i].stream_index == desired &&
          (!codecFeeds(p, info->tracks[i].codec) ||
           (p->no_startup_dts && !strcmp(info->tracks[i].codec, "dts"))))
        desired = -1;
    if (desired < 0) { fail(p, "Cannot safely identify the selected DTS track"); return 0; }
    if (desired != info->audio_stream) {
      /* Mapping is validated against this open container. Reconfigure only
       * audio; keep the demux, index and bounded HTTP cache. */
      nativeEvent(p,"{\"dtsStage\":{\"name\":\"startup-audio-reuse\"}}");
      if (dts_engine_audio(p->engine, desired, core, target) < 0) {
        if (stopped(p)) return 0;
        nativeEvent(p,"{\"dtsStage\":{\"name\":\"startup-audio-reopen\"}}");
        if (dts_engine_open(p->engine, p->url, p->headers, desired, core, target) < 0) {
          fail(p, dts_engine_error(p->engine)); return 0;
        }
      }
      info = dts_engine_info(p->engine);
    }
  }
  /* The demuxer can prove native P5/P8 even when the UI's short MKV probe
   * could not. Keep the worker's seek/audio recovery policy on that same
   * path; never infer DV merely from a filename or HDR transfer function. */
  if (!p->dv && info && (info->dovi_profile == 5 || info->dovi_profile == 8) &&
      !strcmp(info->video_codec, "hevc") && info->dovi_bl_present &&
      info->dovi_rpu_present && !info->dovi_el_present) {
    p->dv = 1; dts_engine_dv(p->engine, 1);
    nativeEvent(p, "{\"dtsStage\":{\"name\":\"prepared-dv-route\"}}");
  }
  /* #203: stage lines print only after prepare, so they carry no time of
   * their own. Say how long the source open and the native Load took. */
  opened = clockSeconds(CLOCK_MONOTONIC);
  {
    char event[128];
    snprintf(event, sizeof event, "{\"dtsStage\":{\"name\":\"%s\",\"detail\":\"ms=%.0f\"}}",
             reused?"source-seeked":"source-opened",(opened - began) * 1000);
    nativeEvent(p, event);
  }
#ifdef NV_DTS_PICTURE_DIAG
  p->picture_epoch++;p->picture_samples=0;p->picture_last_pts=INT64_MIN;p->picture_last_size=0;
#endif
  if (DTS_ENGINE_ENABLED && dts_engine_receiver_core(p->engine, p->receiver_probe, core, target) < 0) {
    fail(p, dts_engine_error(p->engine)); return 0;
  }
  if (stopped(p)) return 0;
  info = dts_engine_info(p->engine);
  p->pipeline = dts_pipeline_create(NV_APP_ID, p->window,
                                    p->major, nativeEvent, p);
  if (!p->pipeline) { fail(p, "DTS native pipeline unavailable"); return 0; }
  if (!info || !dts_pipeline_load(p->pipeline, info, target)) {
    fail(p, dts_pipeline_error(p->pipeline)); return 0;
  }
  {
    char event[128];
    snprintf(event, sizeof event, "{\"dtsStage\":{\"name\":\"native-load-returned\",\"detail\":\"ms=%.0f\"}}",
             (clockSeconds(CLOCK_MONOTONIC) - opened) * 1000);
    nativeEvent(p, event);
  }
  int cut_s = 0, speed = 0, ratio_ppm = 0;
  if (p->external) {
    dts_engine_external_mismatch(p->engine, &cut_s, &speed);
    if (DTS_ENGINE_ENABLED) ratio_ppm = dts_engine_external_ratio_ppm(p->engine);
  }
  pthread_mutex_lock(&p->lock);
  p->status.info = *info;
  p->status.mp4_hdr10_base = p->feed_dv;
  p->status.ext_cut_s = cut_s; p->status.ext_speed = speed; p->status.ext_ratio_ppm = ratio_ppm;
  p->status.prepared = 1;
  p->status.start_position = target;
  p->status.revision++;
  p->status.load_revision++;
  p->status.eof = 0;
  snprintf(p->status.media_id, sizeof p->status.media_id, "%s",
           dts_pipeline_media_id(p->pipeline));
  pthread_mutex_unlock(&p->lock);
  {
    int stream;
    pthread_mutex_lock(&p->lock); stream = p->subtitle_stream; pthread_mutex_unlock(&p->lock);
    if (!selectSubtitle(p, stream)) { fail(p, "DTS subtitle decoder unavailable"); return 0; }
  }
  return 1;
}
static int prepare(DtsPlayback *p,int stream,int core,double target) {
  return prepareMode(p,stream,core,target,0);
}
/* Adapted from Matis94 97e5029: retain the native player and source when
 * healthy; incompatible formats or a refused flush need a fresh Load. */
enum { REPOSITION_FAILED, REPOSITION_OK, REPOSITION_FORMAT_CHANGED, REPOSITION_RELOAD };
static int reposition(DtsPlayback *p,int stream,int core,double target) {
  const DtsMediaInfo *info=dts_engine_info(p->engine);
  if(!info || !p->pipeline) return 0;
  DtsMediaInfo before=*info;
  pthread_mutex_lock(&p->lock);
  p->suppress_events=1;
  pthread_mutex_unlock(&p->lock);
  int ok=(p->external || stream==before.audio_stream ? dts_engine_seek(p->engine,target) :
          dts_engine_audio(p->engine,stream,core,target))>=0;
  info=dts_engine_info(p->engine);
  /* An expected format change needs Load, not a permanent Seek failure flag. */
  int format_changed=ok && info && (strcmp(before.audio_codec,info->audio_codec) ||
     before.channels!=info->channels || before.sample_rate!=info->sample_rate);
  int source_ready=ok && info;
  ok=source_ready && !format_changed && !stopped(p);
  if(ok) {
    ok=dts_pipeline_flush(p->pipeline,target);
    /* This survives the seek's deliberate event-queue reset. */
    printf("[dts] native-seek-request target=%.3f accepted=%d dv=%d\n",target,ok,p->dv);fflush(stdout);
  }
  pthread_mutex_lock(&p->lock);
  p->event_count=p->event_read=p->event_write=0;
  if(ok) {
    p->status.info=*info;p->status.eof=0;
    if(stream!=before.audio_stream) p->status.revision++;
    p->status.start_position=target;
    p->status.buffer=(DtsBufferInfo){0};p->status.buffered_until=0;
    p->presented=p->preroll_target=target;p->clock_seen=0;
    p->clock_guard=1;p->clock_target=target;p->clock_advances=0;p->clock_anchor=target;
    p->pause_dirty=p->volume_dirty=1;
  }
  p->suppress_events=0;
  pthread_mutex_unlock(&p->lock);
#ifdef NV_DTS_PICTURE_DIAG
  if(ok){p->picture_epoch++;p->picture_samples=0;p->picture_last_pts=INT64_MIN;p->picture_last_size=0;}
#endif
  if(format_changed) return REPOSITION_FORMAT_CHANGED; /* No duplicate demux seek. */
  if(!ok) return source_ready ? REPOSITION_RELOAD : REPOSITION_FAILED;
  int subtitle;
  pthread_mutex_lock(&p->lock);subtitle=p->subtitle_stream;pthread_mutex_unlock(&p->lock);
  if(!selectSubtitle(p,subtitle)) { fail(p,"DTS subtitle decoder unavailable");return 0; }
  nativeEvent(p,"{\"dtsStage\":{\"name\":\"native-buffered-reposition\"}}");
  return 1;
}
/* Retry the same selected stream using its DTS core once, resuming at the
 * native presentation clock rather than a timestamp fed ahead of playback. */
static int recover(DtsPlayback *p, int *core, int *core_tried,
                   int stream, double target, int allow_core) {
  if (!allow_core || *core_tried || *core || !dts_engine_has_core(p->engine)) return 0;
  *core_tried = 1; *core = 1;
  return prepare(p, stream, *core, target);
}
static double clockSeconds(clockid_t clock) {
  struct timespec t;
  return clock_gettime(clock, &t) ? -1 : t.tv_sec + t.tv_nsec / 1e9;
}
#ifdef NV_DTS_WEBOS_RECOVERY
static void *refillWatch(void *user) {
  DtsPlayback *p = user;
  const struct timespec interval = {0, 100000000};
  for (;;) {
    nanosleep(&interval, NULL);
    pthread_mutex_lock(&p->lock);
    if (p->watchdog_stop || p->stop) { pthread_mutex_unlock(&p->lock); break; }
    if (p->refill_active && !p->refill_interrupted) {
      double now = clockSeconds(CLOCK_MONOTONIC);
      if (p->pause) p->refill_watch_since = now;
      else if (now >= 0 && now - p->refill_watch_since >= 20) {
        p->refill_interrupted = 1;
        p->status.failed = 1;
        snprintf(p->status.error, sizeof p->status.error, "%s",
                 p->dv ? DTS_PLAYBACK_STARVED : "DTS buffer recovery timed out");
        dts_engine_interrupt(p->engine, 1);
      }
    }
    pthread_mutex_unlock(&p->lock);
  }
  return NULL;
}
#endif
typedef struct {
  double start, read_wall, decode_cpu, feed_wall;
  unsigned audio, video, full, paced;
} DtsRate;
typedef struct {
  double progress_start, position, changed_at, full_since;
  int advanced;
} DtsStall;
static void resetStall(DtsStall *stall, double position) {
  *stall = (DtsStall){.progress_start = -1, .position = position,
                      .changed_at = clockSeconds(CLOCK_MONOTONIC), .full_since = -1};
}
static int stalled(const DtsStall *s, double now, double limit) {
  return s->advanced && s->full_since >= 0 && now >= 0 &&
         now - s->full_since >= limit && now - s->changed_at >= limit;
}
static void reportRate(DtsPlayback *p, DtsRate *rate, double presented,
                       double audio_pts, double video_pts, int clock_seen,
                       int pause, int complete, int preroll) {
  double now = clockSeconds(CLOCK_MONOTONIC);
  if (now < 0 || now - rate->start < 5.0) return;
  char event[512];
  snprintf(event, sizeof event,
    "{\"dtsStage\":{\"name\":\"worker-rate\",\"detail\":\"pause=%d ready=%d preroll=%d wall=%.1f readMs=%.0f cpuMs=%.0f feedMs=%.0f a=%u v=%u full=%u pace=%u clock=%d at=%.2f aheadA=%.2f aheadV=%.2f\"}}",
    pause, complete, preroll, now-rate->start, rate->read_wall*1000, rate->decode_cpu*1000, rate->feed_wall*1000,
    rate->audio, rate->video, rate->full, rate->paced, clock_seen, presented,
    audio_pts-presented, video_pts-presented);
  nativeEvent(p, event);
  /* Dolby Vision path: the source cannot keep up when, window after window,
   * the worker spends its time waiting for the network with under a second of
   * video ahead. Four windows (20 s) hand playback back to the native player. */
  if (p->dv && complete && clock_seen && !pause && !preroll &&
      video_pts - presented < 1.0 && rate->read_wall > 0.5 * (now - rate->start)) p->starved++;
  else if (!pause) p->starved = 0;
  /* Audio of another version: the same signs, read nearly the whole window
   * (owner's log 14/11: a slow first connection to the other file; reopened,
   * it played smoothly). The app reopens it, then says so (video.c). */
  if (DTS_ENGINE_ENABLED && p->external) {
    int faminto = complete && clock_seen && !pause && !preroll &&
                  video_pts - presented < 1.0 && rate->read_wall > 0.8 * (now - rate->start);
    int64_t total = -1, lidos = dts_engine_external_bytes(p->engine, &total);
    int seguidas, usado = dts_engine_external_stream(p->engine);
    pthread_mutex_lock(&p->lock);
    if (!p->ext_swap) p->status.ext_stream_used = usado + 1;
    if (faminto) p->status.ext_starved++;
    else if (!pause) p->status.ext_starved = 0;
    seguidas = p->status.ext_starved;
    pthread_mutex_unlock(&p->lock);
    /* Which file is slow: the other version's own download rate and size. */
    printf("[ext-audio] other version: %.0f KiB/s, %.1f of %.1f MiB read, starved windows %d\n",
           lidos >= p->ext_bytes_prev ? (double)(lidos - p->ext_bytes_prev) / 1024.0 / (now - rate->start) : 0.0,
           (double)lidos / 1048576.0, total > 0 ? (double)total / 1048576.0 : -1.0, seguidas);
    fflush(stdout);
    p->ext_bytes_prev = lidos;
  }
  memset(rate, 0, sizeof *rate); rate->start = now;
}
static void reportBuffer(DtsPlayback *p, double audio_pts, double video_pts) {
  DtsBufferInfo b;
  dts_engine_buffer_info(p->engine, &b);
  pthread_mutex_lock(&p->lock);
  if(p->stop || p->status.failed || !p->status.prepared || p->seek_dirty || p->audio_dirty) {
    p->status.buffer = (DtsBufferInfo){0};
    p->status.buffered_until = 0;
  } else {
    p->status.buffer = b;
    p->status.buffered_until = fmax(0, fmin(audio_pts, video_pts));
  }
  pthread_mutex_unlock(&p->lock);
}
#ifdef NV_DTS_WEBOS_RECOVERY
static int refillFullReady(double since,double wall,int pending,int preroll,int complete,
                           double audio,double video,double target) {
  return since>=0 && wall-since>=DTS_REFILL_FULL_SECONDS && pending && !preroll && complete &&
         audio>=target+DTS_REFILL_MIN_SECONDS && video>=target+DTS_REFILL_MIN_SECONDS;
}
#endif
static void *run(void *user) {
  DtsPlayback *p = user;
  DtsFrame frame;
  int have_frame = 0, paused = 0, eof = 0;
  int seek_preroll = 0, seek_audio = 0, seek_video = 0;
  int stream = p->audio_stream, core = 0, core_tried = 0;
  double position = p->target, cpu_window = clockSeconds(CLOCK_MONOTONIC), cpu_used = 0;
  double last_relief = -1;   /* the last time another cut's searches paused for the CPU budget */
  double fed_audio = position, fed_video = position;
  DtsRate rate = {.start = cpu_window};
  DtsStall stall;
  unsigned stall_retries = 0, timestamp_retries = 0;
  double timestamp_anchor = position;
  int native_unhealthy = 0;
  int recovery_waiting = 0, refill = 0, force_reopen = 0, fast_pending = 0;
  double fast_since=0, fast_target=0;
  int audio_format_reload=0;
#ifdef NV_DTS_WEBOS_RECOVERY
  double refill_since = 0, refill_target = 0, refill_full_since = -1;
  int refill_retried = 0;
  pthread_t watchdog;
  int watchdog_started = 0;
#endif
  if (!prepare(p, stream, core, position)) goto done;
  position = fed_audio = fed_video = timestamp_anchor = p->status.start_position;
  resetStall(&stall, position);
  stream = dts_engine_info(p->engine)->audio_stream;
  for (;;) {
    int stop, pause, pause_dirty, seek, audio, new_stream, audio_error, complete, clock_seen;
    int subtitle, subtitle_stream, volume, volume_dirty, clock_advances;
    double target, presented, preroll;
    pthread_mutex_lock(&p->lock);
    stop = p->stop || p->status.failed;
    pause = p->pause; pause_dirty = p->pause_dirty; p->pause_dirty = 0;
    int seek_request = p->seek_dirty;
    seek = seek_request != 0; p->seek_dirty = 0;
    int ext_offset = 0, ext_dirty = seek && p->ext_offset_dirty;
    int ext_live = !seek && p->ext_offset_dirty && p->ext_offset_live;
    int ext_quiet = ext_live && p->ext_offset_quiet;
    if (ext_dirty || ext_live) { ext_offset = p->ext_offset_ms; p->ext_offset_dirty = 0; p->ext_offset_live = 0; p->ext_offset_quiet = 0; }
    audio = p->audio_dirty; p->audio_dirty = 0;
    new_stream = p->audio_stream; target = p->target;
    if (p->ext_swap) {
      p->ext_swap = 0; p->ext_swap_now = 1;
      memcpy(p->ext_now_url, p->ext_swap_url, sizeof p->ext_now_url);
      memcpy(p->ext_now_headers, p->ext_swap_headers, sizeof p->ext_now_headers);
      memcpy(p->ext_now_langs, p->ext_swap_langs, sizeof p->ext_now_langs);
      p->ext_now_track = p->ext_swap_track; p->ext_now_only = p->ext_swap_only;
      p->ext_now_offset = p->ext_offset_ms; p->ext_offset_dirty = 0;
      p->ext_now_speed = p->ext_speed_ppm;
    }
    audio_error = p->native_audio_error; p->native_audio_error = 0;
    complete = p->load_complete;
    clock_seen = p->clock_seen; clock_advances = p->clock_advances;
    presented = p->presented; preroll = p->preroll_target;
    volume = p->volume; volume_dirty = p->volume_dirty; p->volume_dirty = 0;
    subtitle = p->subtitle_dirty; p->subtitle_dirty = 0; subtitle_stream = p->subtitle_stream;
#ifdef NV_DTS_WEBOS_RECOVERY
    if (!stop && p->refill_interrupted && (seek || audio)) {
      p->refill_interrupted = 0; force_reopen = 1;
      dts_engine_interrupt(p->engine, 0);
    }
#endif
    pthread_mutex_unlock(&p->lock);
    if (stop) break;
    /* A user seek starts a new recovery episode. Internal buffer retries
     * continue on the same budget. */
    if (seek_request == DTS_SEEK_USER) stall_retries = 0;
    int ext_failed = DTS_ENGINE_ENABLED && p->external && dts_engine_external_failed(p->engine);
    if (ext_failed && !p->ext_swap_now && !p->ext_failed_said) {
      p->ext_failed_said = 1;
      pthread_mutex_lock(&p->lock); p->status.ext_failures++; pthread_mutex_unlock(&p->lock);
      nativeEvent(p, "{\"dtsStage\":{\"name\":\"external-not-responding\"}}");
    } else if (!ext_failed) p->ext_failed_said = 0;
    { double pf; pthread_mutex_lock(&p->lock); pf = p->prefetch_req; p->prefetch_req = 0; pthread_mutex_unlock(&p->lock);
      if (pf > 0) dts_engine_prefetch(p->engine, pf);
      dts_engine_prefetch_tidy(p->engine); }
    if (DTS_ENGINE_ENABLED && p->external) { int mt = -2, mn = -1; int64_t mi[DTS_ENGINE_MAP_MAX]; int mm[DTS_ENGINE_MAP_MAX];
      pthread_mutex_lock(&p->lock);
      if (p->match_track_dirty) { p->match_track_dirty = 0; mt = p->match_track; }
      if (p->map_dirty) { p->map_dirty = 0; mn = p->map_n; memcpy(mi, p->map_ini_ns, sizeof mi); memcpy(mm, p->map_ms, sizeof mm); }
      pthread_mutex_unlock(&p->lock);
      if (mt != -2) dts_engine_external_match_track(p->engine, mt);
      if (mn >= 0) dts_engine_external_map(p->engine, mn, mi, mm); }
    { int req, st; pthread_mutex_lock(&p->lock); req = p->match_req; p->match_req = 0;
      st = p->match_stop; p->match_stop = 0; pthread_mutex_unlock(&p->lock);
      if (st && DTS_ENGINE_ENABLED) dts_engine_external_match_stop(p->engine);   /* before a new request of the same tick */
      if (req && (DTS_ENGINE_ENABLED && req == 2 ? dts_engine_external_match_fine(p->engine) : dts_engine_external_match_arm(p->engine)) < 0) {
        pthread_mutex_lock(&p->lock); p->match_result = -1; pthread_mutex_unlock(&p->lock);
      } }
    { int fs = 0, fo = 0, fk = dts_engine_external_follow_poll(p->engine, &fs, &fo);
      pthread_mutex_lock(&p->lock);
      p->status.follow_state = fs;
      if (fk) { p->status.follow_events++; p->status.follow_kind = fk; p->status.follow_offset_ms = fo; }
      pthread_mutex_unlock(&p->lock); }
    { DtsMatchInfo mi; int mr = dts_engine_external_match_poll(p->engine, &mi);
      if (mr) { pthread_mutex_lock(&p->lock); p->match_result = mr; p->match_info = mi; pthread_mutex_unlock(&p->lock); } }
    if (ext_live && (DTS_ENGINE_ENABLED && ext_quiet ? dts_engine_external_shift_quiet(p->engine, ext_offset)
                               : dts_engine_external_shift(p->engine, ext_offset)) < 0) {
      /* The other file could not move by itself: the seek of before. */
      printf("[ext-audio] live offset failed: seek at %.3f\n", presented); fflush(stdout);
      dts_engine_external_offset(p->engine, ext_offset);
      seek = 1; target = presented;
    }
    if (ext_dirty) {
      dts_engine_external_offset(p->engine, ext_offset);
      printf("[ext-audio] offset=%d ms applied with seek target=%.3f\n", ext_offset, target);
      fflush(stdout);
    }
    double wall = clockSeconds(CLOCK_MONOTONIC);
#ifdef NV_DTS_WEBOS_RECOVERY
    if (refill && (seek || audio)) { refill = 0; refill_full_since = -1; resetStall(&stall, presented); }
    if (!refill && !seek && !audio && !pause && !eof && complete && clock_seen && !seek_preroll &&
        (fed_audio - presented < 0.5 || fed_video - presented < 0.5)) {
      DtsBufferInfo b; dts_engine_buffer_info(p->engine, &b);
#ifdef DTS_PLAYBACK_TEST_HOOKS
      extern void dts_test_refill_entry(void);
      dts_test_refill_entry();
#endif
      int64_t goal = b.capacity_bytes / 4;
      if (goal > 16 * 1048576LL) goal = 16 * 1048576LL;
      if (goal > 0 && b.contiguous_bytes < goal &&
          !(b.total > 0 && b.position >= b.total - b.contiguous_bytes)) {
        pthread_mutex_lock(&p->lock);
        if (p->stop || p->status.failed || p->pause || p->pause_dirty || p->seek_dirty || p->audio_dirty) {
          p->pause_dirty |= pause_dirty;
          p->volume_dirty |= volume_dirty;
          p->subtitle_dirty |= subtitle;
          p->native_audio_error |= audio_error;
          pthread_mutex_unlock(&p->lock);
          continue;
        }
        refill = 1; refill_since = wall; refill_target = presented; refill_full_since = -1; p->starved = 0;
        p->refill_active = 1; p->refill_watch_since = wall;
        pthread_mutex_unlock(&p->lock);
        if (!watchdog_started) {
          if (pthread_create(&watchdog, NULL, refillWatch, p)) {
            fail(p, "DTS refill watchdog unavailable"); break;
          }
          watchdog_started = 1;
        }
      }
    }
    if (refill) {
      DtsBufferInfo b; dts_engine_buffer_info(p->engine, &b);
      int64_t goal = b.capacity_bytes / 4;
      if (goal > 16 * 1048576LL) goal = 16 * 1048576LL;
      if (pause) refill_since = wall;
      int fed_ready = fed_audio >= refill_target + 2 && fed_video >= refill_target + 2;
      int bytes_ready = goal <= 0 || b.contiguous_bytes >= goal ||
                        (b.total > 0 && b.position >= b.total - b.contiguous_bytes);
      /* Audio of another version (owner's log 11/11): the TV full with
       * enough of both for a while is not a missing network; waiting on
       * the byte goal there only stood still until the fallback. */
      int tv_ready = p->external && fed_ready && stall.full_since >= 0 &&
                     wall - stall.full_since >= DTS_REFILL_TV_FULL_SECONDS;
      /* Own DTS/DV too (PR aee8639fc): a native queue full below the 2 s fed
       * goal is the stopped decoder not draining, not a missing network —
       * resume once the preroll is complete, both streams carry >= 0.25 s
       * and a packet sits refused. The contiguous goal still applies. */
      int full_ready = refillFullReady(refill_full_since, wall, have_frame, seek_preroll,
                                       complete, fed_audio, fed_video, refill_target);
      if (tv_ready && !bytes_ready) bytes_ready = 1;
      if (!pause && (fed_ready || full_ready) && bytes_ready) {
        printf("[dts-rebuffer] event=end ms=%.0f aheadA=%.2f aheadV=%.2f contiguousKiB=%lld reason=%s\n",
          (wall-refill_since)*1000,fed_audio-refill_target,fed_video-refill_target,
          (long long)(b.contiguous_bytes/1024),tv_ready?"tv-full":full_ready?"native-full":"ready");fflush(stdout);
        /* Refill ends on the same timeline. Restart the stall timer while
         * retaining the presentation progress already made in this load. */
        double progress_start = stall.progress_start;
        resetStall(&stall, presented);
        stall.progress_start = progress_start;
        refill = 0; refill_full_since = -1; pause_dirty = 1; native_unhealthy = 0;
        refill_retried = 0;
        rate = (DtsRate){.start = wall};
      } else if (!pause && wall - refill_since >= 20 && p->external && !refill_retried) {
        /* Audio of another version (owner's log 07/11: after an intro skip
         * the source answered at 0.2-1 MB/s and the session fell back to
         * the TV player, losing that audio): once, a fresh connection from
         * the same place before giving up. */
        printf("[dts-rebuffer] event=retry ms=%.0f contiguousKiB=%lld: reconnecting at %.3f\n",
          (wall-refill_since)*1000,(long long)(b.contiguous_bytes/1024),refill_target);fflush(stdout);
        refill_retried = 1;
        dts_engine_reconnect(p->engine);
        pthread_mutex_lock(&p->lock);
        if (!p->seek_dirty && !p->audio_dirty) {
          p->target = refill_target; p->seek_dirty = DTS_SEEK_INTERNAL;
        }
        p->status.net_retries++;
        pthread_mutex_unlock(&p->lock);
      } else if (!pause && wall - refill_since >= 20) {
        fail(p, p->dv ? DTS_PLAYBACK_STARVED : "DTS buffer recovery timed out"); break;
      }
    }
    pthread_mutex_lock(&p->lock);
    if (!refill) p->refill_active = 0;
    p->status.buffering_ms = p->refill_active ? (unsigned)(fmax(0, wall - refill_since) * 1000) + 1 : 0;
    pthread_mutex_unlock(&p->lock);
#endif
    if (clock_seen && presented > stall.position + 0.001) {
      stall.advanced = 1; stall.position = presented; stall.changed_at = wall;
      native_unhealthy = 0;
      recovery_waiting = 0;
      if (stall_retries && !pause && !refill) {
        /* Use two native clock positions so a late first clock after a
         * rebuild does not by itself look like sustained recovery. */
        if (stall.progress_start < 0) stall.progress_start = presented;
        if (presented >= stall.progress_start + DTS_STALL_PROGRESS_SECONDS) stall_retries = 0;
      }
    }
    if (!refill && (recovery_waiting || (complete && clock_seen)) && stalled(&stall, wall, DTS_STALL_SEEK_SECONDS)) native_unhealthy = 1;
    if (pause || refill || (!recovery_waiting && (!complete || !clock_seen || seek_preroll)) || eof) stall.full_since = -1;
    reportRate(p, &rate, presented, fed_audio, fed_video, clock_seen, pause || refill, complete, seek_preroll);
    if(fast_pending && (pause || (seek_preroll && !have_frame))) fast_since=wall;
    if(fast_pending && clock_seen && clock_advances>=2 && presented>fast_target+0.25) {
      fast_pending=0;
      pthread_mutex_lock(&p->lock);p->clock_guard=0;pthread_mutex_unlock(&p->lock);
      nativeEvent(p,"{\"dtsStage\":{\"name\":\"native-seek-progress-confirmed\"}}");
    }
    /* A successful flush call is not proof that the firmware changed
     * timeline. Retry once with fresh Load after a bounded no-progress
     * interval; the experimental path is then off for this session. */
    int fast_failed=fast_pending && !pause && !refill && wall-fast_since>=DTS_STALL_SEEK_SECONDS;
    if(fast_failed) {
      p->seamless_disabled=1;fast_pending=0;
      nativeEvent(p,"{\"dtsStage\":{\"name\":\"native-seek-fallback\",\"detail\":\"no presentation progress\"}}");
    }
    /* The public controls coalesce under the session lock. A newer command
     * supersedes an unconfirmed reposition immediately; waiting for its old
     * clock would leave the UI request parked until a recovery timeout. */
    /* A donor swap (D) is its own reuse path in prepareMode, never a
     * track-change reposition. */
    if((seek || audio) && !p->ext_swap_now && p->seamless && !p->seamless_disabled && !native_unhealthy &&
       complete && (clock_seen || pause || fast_pending) && !eof && !refill && !(DTS_ENGINE_ENABLED && p->external && dts_engine_external_woken(p->engine))) {
      int selected=audio?new_stream:stream;
      int moved=reposition(p,selected,audio?0:core,target);
      if(moved==REPOSITION_OK) {
        stream=selected;if(audio) core=core_tried=0;
        position=preroll=presented=target;fed_audio=fed_video=target;
        have_frame=0;eof=0;seek_preroll=1;seek_audio=seek_video=0;
        pause_dirty=volume_dirty=1;clock_seen=0;
        timestamp_retries=0;timestamp_anchor=target;
        resetStall(&stall,target);recovery_waiting=1;
        fast_pending=1;fast_since=clockSeconds(CLOCK_MONOTONIC);fast_target=target;
        cpu_window=clockSeconds(CLOCK_MONOTONIC);cpu_used=0;
        seek=audio=0;
      } else if(moved==REPOSITION_FORMAT_CHANGED) {
        audio_format_reload=1;
        nativeEvent(p,"{\"dtsStage\":{\"name\":\"audio-format-reload\"}}");
      } else {
        audio_format_reload=moved==REPOSITION_RELOAD;
        force_reopen=moved==REPOSITION_FAILED;
        p->seamless_disabled=1;
        nativeEvent(p,"{\"dtsStage\":{\"name\":\"native-seek-fallback\",\"detail\":\"unavailable, refused or preparation failed\"}}");
      }
    }
    if(stopped(p))break;
    /* Media IDs may appear only after native Load/preroll. Publish them even
     * when the source metadata revision has not changed; ACB needs the actual
     * firmware identity, never the app ID or an invented placeholder. */
    {
      const char *media_id = dts_pipeline_media_id(p->pipeline);
      pthread_mutex_lock(&p->lock);
      snprintf(p->status.media_id,sizeof p->status.media_id,"%s",media_id ? media_id : "");
      pthread_mutex_unlock(&p->lock);
    }
    if (audio_error) {
      fail(p, "DTS stereo output is not supported by this pipeline");
      break;
    }
    if (p->starved >= DTS_DV_STARVED_WINDOWS) {
      fail(p, DTS_PLAYBACK_STARVED);
      break;
    }
    int seek_reload = !audio && seek;
    int stall_seek = seek_reload && native_unhealthy;
    int stall_reload = !audio && !seek && !pause && !refill && !eof && (fast_failed || (!fast_pending && (recovery_waiting || (complete && clock_seen)) &&
                       stalled(&stall, wall, DTS_STALL_SECONDS)));
    if (stall_reload || seek_reload) {
      if (stall_reload && stall_retries >= DTS_STALL_RETRIES) {
        char event[256];
        snprintf(event, sizeof event,
          "{\"dtsStage\":{\"name\":\"native-stall-failed\",\"detail\":\"at=%.3f ready=%d clock=%d blocked=%d pts=%.3f stale=%.1fs\"}}",
          presented, complete, clock_seen, have_frame ? frame.kind : 0,
          have_frame ? frame.pts_ns / 1e9 : 0, wall - stall.changed_at);
        nativeEvent(p, event);
        fail(p, "DTS native playback stalled after two recovery attempts"); break;
      }
      if (seek_reload) { timestamp_retries = 0; timestamp_anchor = target; }
      if (stall_reload) { target = fast_failed?fast_target:presented; stall_retries++; }
      double stale_seconds = wall - stall.changed_at;
      int blocked_kind = have_frame ? frame.kind : 0;
      double blocked_pts = have_frame ? frame.pts_ns / 1e9 : 0;
      /* Missing/refused native Seek, a renderer without presentation
       * progress, or a forced reopen after refill interruption uses the
       * validated fresh Load. Healthy explicit seeks keep the validated
       * container/track metadata and reset demux/decoder/encoder through
       * engine_seek or engine_audio; the native pipeline still receives a
       * fresh Load and codec preroll. Error recovery keeps a full source
       * reopen; a failed engine seek/audio also falls back. */
      if (!prepareMode(p, stream, core, target,audio_format_reload ? -1 :
                       (fast_failed || (seek_reload && !stall_seek && !force_reopen)))) break;
      audio_format_reload=0;
      force_reopen = 0;
      fast_pending=0;
      char event[256];
      snprintf(event, sizeof event,
        "{\"dtsStage\":{\"name\":\"%s\",\"detail\":\"at=%.3f attempt=%u seek=%d blocked=%d pts=%.3f stale=%.1fs\"}}",
        stall_reload || stall_seek ? "native-stall-reload" : "native-seek-reload",
        target, stall_retries, seek_reload, blocked_kind, blocked_pts, stale_seconds);
      nativeEvent(p, event);
      position = preroll = presented = target; complete = clock_seen = 0;
      fed_audio = fed_video = target;
      have_frame = eof = 0; seek_preroll = seek_reload; seek_audio = seek_video = 0;
      pause_dirty = volume_dirty = 1;
      resetStall(&stall, target);
      /* This instance follows a seek or proven stall. If it loads but never
       * returns a fresh clock, continuous refusal must still exhaust the
       * bounded recovery budget; ordinary initial startup is excluded. */
      recovery_waiting = stall.advanced = 1;
      native_unhealthy = 0;
      cpu_window = clockSeconds(CLOCK_MONOTONIC); cpu_used = 0;
    } else if (audio) {
      seek_preroll = seek; seek_audio = seek_video = 0;
      stream = new_stream; core = core_tried = 0;
      timestamp_retries = 0; timestamp_anchor = target;
      if (!prepareMode(p, stream, core, target,audio_format_reload ? -1 : (p->ext_swap_now || !force_reopen))) break;
      audio_format_reload=0;
      force_reopen = 0; fast_pending=0;
      position = preroll = presented = target; complete = clock_seen = 0;
      fed_audio = fed_video = target;
      have_frame = 0; eof = 0; pause_dirty = 1; volume_dirty = 1;
      cpu_window = clockSeconds(CLOCK_MONOTONIC); cpu_used = 0;
      resetStall(&stall, target);
      native_unhealthy = 0;
      recovery_waiting = stall.advanced = !!seek;
    }
    if (subtitle && !selectSubtitle(p, subtitle_stream)) {
      fail(p, "DTS subtitle decoder unavailable"); break;
    }
    int hold_pause = pause || refill;
    if (paused && !hold_pause && dts_pipeline_resume_requires_reload()) {
      /* The C9 logs end after Play is accepted on resume and report a missing
       * audioFlush node. Recreate BUFFERSTREAM at the presented position
       * rather than reusing the paused firmware player. */
      target = presented;
      if (!prepareMode(p, stream, core, target, 1)) break;
      position = preroll = presented = fed_audio = fed_video = target;
      complete = clock_seen = 0;
      have_frame = eof = seek_preroll = seek_audio = seek_video = 0;
      pause_dirty = volume_dirty = 1;
      resetStall(&stall, target);
      /* The resume reload itself is a recovery instance: if it never returns
       * a clock, the normal bounded native-stall path must still run. */
      recovery_waiting = stall.advanced = 1;
      native_unhealthy = 0;
      cpu_window = clockSeconds(CLOCK_MONOTONIC); cpu_used = 0;
      paused = 0;
    }
    if ((complete && pause_dirty) || paused != hold_pause) {
      if (!(hold_pause ? dts_pipeline_pause(p->pipeline) : dts_pipeline_play(p->pipeline))) {
        fail(p, "DTS pause/play failed"); break;
      }
      paused = hold_pause;
    }
    /* Native volume is optional. Reapply after each Load completion. */
    if (volume_dirty) (void)dts_pipeline_volume(p->pipeline, volume);
    reportBuffer(p, fed_audio, fed_video);
    /* Native load completion needs preroll even when opened paused. */
    if (paused && !refill && !seek_preroll && (complete || position > preroll + 2.0)) {
      cpu_window = clockSeconds(CLOCK_MONOTONIC); cpu_used = 0;
      rest(p); continue;
    }
    if (eof) { rest(p); continue; }
    if (!have_frame) {
      double begun = clockSeconds(CLOCK_THREAD_CPUTIME_ID);
      double read_started = clockSeconds(CLOCK_MONOTONIC);
      int r = dts_engine_next(p->engine, &frame);
      double ended = clockSeconds(CLOCK_THREAD_CPUTIME_ID);
      double now = clockSeconds(CLOCK_MONOTONIC);
      if (begun >= 0 && ended >= begun) cpu_used += ended - begun;
      if (begun >= 0 && ended >= begun) rate.decode_cpu += ended - begun;
      if (read_started >= 0 && now >= read_started) rate.read_wall += now - read_started;
      if (stopped(p)) break;
#ifdef NV_DTS_WEBOS_RECOVERY
      pthread_mutex_lock(&p->lock);
      int control_interrupt = p->refill_interrupted && (p->seek_dirty || p->audio_dirty);
      pthread_mutex_unlock(&p->lock);
      if (control_interrupt) continue;
#endif
      const char *error = r < 0 ? dts_engine_error(p->engine) : "";
      if (r < 0 && !strcmp(error, DTS_ENGINE_TIMESTAMP_DISCONTINUITY)) {
#ifndef NV_DTS_WEBOS_RECOVERY
        fail(p, error); break;
#endif
        /* Use the latest presentation clock, never a packet fed ahead.
         * Pending user seek/track requests are handled by the next iteration. */
        int pending_control;
#ifdef DTS_PLAYBACK_TEST_HOOKS
        extern void dts_test_recovery_entry(void);
        dts_test_recovery_entry();
#endif
        pthread_mutex_lock(&p->lock);
        target = p->presented;
        pending_control = p->stop || p->status.failed || p->seek_dirty || p->audio_dirty;
#ifdef NV_DTS_WEBOS_RECOVERY
        if (!pending_control) { p->refill_active = 0; p->status.buffering_ms = 0; }
#endif
        pthread_mutex_unlock(&p->lock);
        if (pending_control) continue;
        if (timestamp_retries && target >= timestamp_anchor + DTS_TIMESTAMP_PROGRESS_SECONDS)
          timestamp_retries = 0;
        if (timestamp_retries >= DTS_TIMESTAMP_RETRIES) {
          char event[192];
          snprintf(event, sizeof event,
            "{\"dtsStage\":{\"name\":\"timestamp-recovery-exhausted\",\"detail\":\"at=%.3f attempts=%u\"}}",
            target, timestamp_retries);
          nativeEvent(p, event);
          fail(p, "DTS timestamp recovery exhausted after two reload attempts");
          break;
        }
        refill = 0;
        timestamp_retries++; timestamp_anchor = target;
        printf("[dts] timestamp-recovery-request at=%.3f attempt=%u core=%d stream=%d dv=%d\n",
               target, timestamp_retries, core, stream, p->dv);
        fflush(stdout);
        if (!prepare(p, stream, core, target)) break;
        char event[192];
        snprintf(event, sizeof event,
          "{\"dtsStage\":{\"name\":\"timestamp-reload\",\"detail\":\"at=%.3f attempt=%u core=%d stream=%d dv=%d\"}}",
          target, timestamp_retries, core, stream, p->dv);
        nativeEvent(p, event);
        position = fed_audio = fed_video = target;
        have_frame = eof = seek_preroll = seek_audio = seek_video = 0;
        resetStall(&stall, target);
        recovery_waiting = stall.advanced = 1;
        native_unhealthy = 0; p->starved = 0;
        cpu_window = clockSeconds(CLOCK_MONOTONIC); cpu_used = 0;
        rate = (DtsRate){.start = cpu_window};
        continue;
      }
      int decode_error = r < 0 && !strncmp(error, "DTS decode", 10);
      int encoder_error = r < 0 && (!strncmp(error, "Audio encode", 12) ||
                                   !strncmp(error, "Audio output", 12));
      int cpu_overrun = r > 0 && cpu_window >= 0 && now - cpu_window >= 5.0 &&
                        cpu_used > (now - cpu_window) * 0.80;
      /* Another cut's capture, search and reading ahead can wait: the first
       * overrun pauses them and playback goes on; a second one within a
       * minute stops the conversion as before (owner's log 28/11, build4:
       * the conversion stopped right after a jump, with it the other
       * version's audio). */
      if (cpu_overrun && (last_relief < 0 || now - last_relief > 60.0) &&
          DTS_ENGINE_ENABLED && dts_engine_external_relieve(p->engine)) {
        printf("[dts] CPU budget exceeded (%.1f of %.1f s): another cut's searches paused, playback goes on\n",
               cpu_used, now - cpu_window);
        fflush(stdout);
        last_relief = now; cpu_overrun = 0;
      }
      if (now >= 0 && now - cpu_window >= 5.0) { cpu_window = now; cpu_used = 0; }
      if (decode_error || encoder_error || cpu_overrun) {
#ifdef DTS_PLAYBACK_TEST_HOOKS
        extern void dts_test_recovery_entry(void);
        dts_test_recovery_entry();
#endif
        pthread_mutex_lock(&p->lock);
#ifdef NV_DTS_WEBOS_RECOVERY
        int pending_control = p->stop || p->status.failed || p->seek_dirty || p->audio_dirty;
        if (!pending_control) { p->refill_active = 0; p->status.buffering_ms = 0; }
#endif
        presented = p->presented; pthread_mutex_unlock(&p->lock);
#ifdef NV_DTS_WEBOS_RECOVERY
        if (pending_control) continue;
#endif
        refill = 0;
        if (recover(p, &core, &core_tried, stream, presented, decode_error || cpu_overrun)) {
          seek_preroll = 0;
          position = presented; have_frame = 0; eof = 0;
          fed_audio = fed_video = presented;
          cpu_window = clockSeconds(CLOCK_MONOTONIC); cpu_used = 0;
          resetStall(&stall, presented);
          native_unhealthy = 0;
          recovery_waiting = 0;
          continue;
        }
        if (!stopped(p)) fail(p, cpu_overrun ? "DTS conversion exceeds the sustained CPU budget" : error);
        break;
      }
      if (r < 0) {
#ifdef NV_DTS_WEBOS_RECOVERY
        pthread_mutex_lock(&p->lock);
        int pending_control = p->stop || p->status.failed || p->seek_dirty || p->audio_dirty;
        if (!pending_control) { p->refill_active = 0; p->status.buffering_ms = 0; }
        pthread_mutex_unlock(&p->lock);
        if (pending_control) continue;
#endif
        fail(p, error); break;
      }
      if (r == 0) {
        if (refill) {
          refill = 0; pause_dirty = 1;
#ifdef NV_DTS_WEBOS_RECOVERY
          pthread_mutex_lock(&p->lock);
          p->refill_active = 0; p->status.buffering_ms = 0;
          pthread_mutex_unlock(&p->lock);
#endif
        }
        seek_preroll = 0;
        if (!dts_pipeline_eos(p->pipeline)) { fail(p, "DTS end of stream failed"); break; }
        pthread_mutex_lock(&p->lock);
        p->status.eof = 1;
        pthread_mutex_unlock(&p->lock);
        eof = 1;
        continue;
      }
      if ((frame.kind == DTS_VIDEO && frame.size > 16 * 1024 * 1024) ||
          (frame.kind == DTS_AUDIO && frame.size > 2 * 1024 * 1024)) {
        fail(p, "DTS packet exceeds playback memory budget"); break;
      }
      have_frame = 1;
    }
    if (frame.kind == DTS_SUBTITLE) {
      DtsSubtitle cue;
      int selected;
      pthread_mutex_lock(&p->lock); selected = p->subtitle_stream; pthread_mutex_unlock(&p->lock);
      if (frame.stream_index == selected && p->subtitle_decoder) {
        int r = dts_subtitles_decode(p->subtitle_decoder, &frame, &cue);
        if (r < 0) { fail(p, "DTS subtitle packet decode failed"); break; }
        if (r) {
          size_t bytes = cue.rgba ? (size_t)cue.w * (size_t)cue.h * 4u : 0;
          /* The real decoder skips valid oversized output before allocating
           * RGBA. Keep the queue guard before copying any borrowed pixels too. */
          if (r == DTS_SUBTITLE_SKIPPED || bytes > DTS_SUB_BYTES) {
            if (!p->subtitle_skip_logged) {
              p->subtitle_skip_logged = 1;
              printf("[dts] subtitle cue over the memory budget: skipped\n");
              fflush(stdout);
            }
            have_frame = 0; continue;
          }
          unsigned char *pixels = bytes ? malloc(bytes) : NULL;
          if (bytes && !pixels) { fail(p, "DTS subtitle allocation failed"); break; }
          if (bytes) memcpy(pixels, cue.rgba, bytes);
          pthread_mutex_lock(&p->lock);
          /* A full queue never ends the session (C3 tester's log 11/11):
           * discard the oldest cues until this cue fits. */
          { int dropped = 0;
            while (p->subtitle_count &&
                   (p->subtitle_count == DTS_SUB_CUES || bytes > DTS_SUB_BYTES - p->subtitle_bytes)) {
              DtsSubtitle *old = &p->subtitles[0].cue;
              if (old->rgba) p->subtitle_bytes -= (size_t)old->w * (size_t)old->h * 4u;
              free(old->rgba);
              memmove(p->subtitles, p->subtitles + 1, (size_t)(p->subtitle_count - 1) * sizeof p->subtitles[0]);
              p->subtitle_count--; dropped++;
            }
            if (dropped && !p->subtitle_drop_logged) {
              p->subtitle_drop_logged = 1;
              printf("[dts] subtitle queue full: oldest cue(s) dropped, playback continues\n");
              fflush(stdout);
            }
          }
          if (p->subtitle_count) {
            DtsSubtitle *previous = &p->subtitles[p->subtitle_count - 1].cue;
            if (previous->end_ns == INT64_MAX) previous->end_ns = cue.start_ns;
          }
          cue.rgba = pixels;
          p->subtitles[p->subtitle_count].cue = cue;
          p->subtitles[p->subtitle_count++].revision = ++p->subtitle_revision;
          p->subtitle_bytes += bytes;
          pthread_mutex_unlock(&p->lock);
        }
      }
      have_frame = 0; continue;
    }
    {
      /* Native byte limits can hold tens of seconds of compressed audio.
       * Bound the common A/V lead, while still reading skewed container order
       * until BOTH streams have lead. Stopping on one audio packet alone could
       * hide later video packets and stall the native video presentation clock.
       * Native byte backpressure remains the fallback for extreme skew. */
      if (complete && fed_audio - presented > DTS_FEED_AHEAD_SECONDS + 0.000001 &&
          fed_video - presented > DTS_FEED_AHEAD_SECONDS + 0.000001) {
        if (!pause && (clock_seen || recovery_waiting) && stall.full_since < 0) stall.full_since = clockSeconds(CLOCK_MONOTONIC);
        rate.paced++; rest(p); continue;
      }
      double feed_started = clockSeconds(CLOCK_MONOTONIC);
#ifdef NV_DTS_PICTURE_DIAG
      if(frame.kind==DTS_VIDEO && nv_video_picture_sample(p->picture_samples+1) &&
         (frame.pts_ns!=p->picture_last_pts || frame.size!=p->picture_last_size)) {
        const DtsMediaInfo *mi=dts_engine_info(p->engine);
        p->picture_last_pts=frame.pts_ns;p->picture_last_size=frame.size;
        nv_video_picture_log("worker",p->picture_epoch,p->picture_samples+1,&frame,mi?mi->video_codec:"",-1,-1);
      }
#endif
      int r = dts_pipeline_feed(p->pipeline, &frame);
      double feed_ended = clockSeconds(CLOCK_MONOTONIC);
      if (feed_started >= 0 && feed_ended >= feed_started) rate.feed_wall += feed_ended-feed_started;
#ifdef NV_DTS_PICTURE_DIAG
      if(frame.kind==DTS_VIDEO && r>0 && p->picture_samples<120)p->picture_samples++;
#endif
      if (r < 0) { fail(p, dts_pipeline_error(p->pipeline)); break; }
      if (r) {
#ifdef NV_DTS_WEBOS_RECOVERY
        refill_full_since = -1;
#endif
        stall.full_since = -1;
        position = frame.pts_ns / 1e9;
        /* A paused seek still needs the keyframe preroll and both streams at
         * its target; Load completion alone does not establish video preroll
         * for this decoder state. Resume can arrive during this feed. */
        if (seek_preroll && position >= preroll) {
          if (frame.kind == DTS_AUDIO) seek_audio = 1;
          else if (frame.kind == DTS_VIDEO) seek_video = 1;
          if (seek_audio && seek_video) seek_preroll = 0;
        }
        if (frame.kind == DTS_AUDIO) { rate.audio++; if (position > fed_audio) fed_audio = position; }
        else { rate.video++; if (position > fed_video) fed_video = position; }
        have_frame = 0;
      } else {
#ifdef NV_DTS_WEBOS_RECOVERY
        if (refill && !seek_preroll && complete && refill_full_since < 0)
          refill_full_since = feed_ended;
#endif
        rate.full++;
        if (!pause && (recovery_waiting || (complete && clock_seen && !seek_preroll)) && stall.full_since < 0)
          stall.full_since = feed_ended;
        rest(p);
      }
    }
  }
done:
#ifdef NV_DTS_WEBOS_RECOVERY
  pthread_mutex_lock(&p->lock); p->watchdog_stop = 1; pthread_mutex_unlock(&p->lock);
  if (watchdog_started) pthread_join(watchdog, NULL);
#endif
  /* Ignore closing callbacks after terminal failure, too. */
  pthread_mutex_lock(&p->lock); p->suppress_events = 1; pthread_mutex_unlock(&p->lock);
  pthread_mutex_lock(&p->lock);
  p->status.buffer = (DtsBufferInfo){0};p->status.buffered_until = 0;p->status.buffering_ms = 0;
  pthread_mutex_unlock(&p->lock);
  dts_subtitles_destroy(p->subtitle_decoder); p->subtitle_decoder = NULL;
  dts_pipeline_destroy(p->pipeline);
  p->pipeline = NULL;
  return NULL;
}

static int dvNext, p7Next, p7MappingNext, truehdNext, fixedNext, dtsOffNext, noStartupDtsNext, mp4Next, seamlessNext;
static int (*receiverProbeNext)(void);
void dts_playback_next_receiver_core(int (*probe)(void)) { receiverProbeNext = probe; }
void dts_playback_next_mp4_test(int enabled) { mp4Next=!!enabled; }
void dts_playback_next_audio_route(int truehd, int fixed, int dts_off) {
  int base = dts_off & ~NV_DTS_ROUTE_NO_STARTUP;
  truehdNext = !!truehd; fixedNext = fixed;
  dtsOffNext = base == NV_DTS_ROUTE_NATIVE ? base : !!base;
  noStartupDtsNext = (dts_off & NV_DTS_ROUTE_NO_STARTUP) != 0;
}
static char extUrlNext[NV_MEDIA_URL_MAX], extHeadersNext[2048], extLangsNext[64];
static int extOffsetNext, extOnlyNext, extTrackNext = -1, extSpeedNext, extFollowNext, extAutoNext;
void dts_playback_next_external_follow(int on) { extFollowNext = !!on; }
void dts_playback_next_external_automatch(int on) { extAutoNext = !!on; }
typedef struct { int on, stream, ch; char lang[16], codec[24], title[64]; } ExtHint;
static ExtHint extHintNext;
void dts_playback_next_external_hint(int stream, const char *lang, const char *codec, int channels, const char *title) {
  extHintNext.on = 1; extHintNext.stream = stream; extHintNext.ch = channels;
  snprintf(extHintNext.lang, sizeof extHintNext.lang, "%s", lang ? lang : "");
  snprintf(extHintNext.codec, sizeof extHintNext.codec, "%s", codec ? codec : "");
  snprintf(extHintNext.title, sizeof extHintNext.title, "%s", title ? title : "");
}
void dts_playback_next_external_speed(int ratio_ppm) { extSpeedNext = ratio_ppm; }
void dts_playback_next_external_audio_only(int on) { extOnlyNext = !!on; }
void dts_playback_next_external_track(int stream) { extTrackNext = stream >= 0 ? stream : -1; }
void dts_playback_next_external_audio(const char *url, const char *headers,
                                      const char *langs, int offset_ms) {
  snprintf(extUrlNext, sizeof extUrlNext, "%s", url ? url : "");
  snprintf(extHeadersNext, sizeof extHeadersNext, "%s", headers ? headers : "");
  snprintf(extLangsNext, sizeof extLangsNext, "%s", langs ? langs : "");
  extOffsetNext = offset_ms;
}
void dts_playback_external_offset(DtsPlayback *p, int offset_ms) {
  if (!p || !p->external) return;
  pthread_mutex_lock(&p->lock);
  p->ext_offset_ms = offset_ms; p->ext_offset_dirty = 1; p->ext_offset_live = 0; p->ext_offset_quiet = 0;
  pthread_mutex_unlock(&p->lock);
}
int dts_playback_external_match(DtsPlayback *p) {
  if (!p || !p->external) return -1;
  pthread_mutex_lock(&p->lock);
  p->match_req = 1; p->match_result = 0;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
  return 0;
}
void dts_playback_external_match_fine(DtsPlayback *p) {
  if (!p || !p->external) return;
  pthread_mutex_lock(&p->lock);
  p->match_req = 2; p->match_result = 0;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
}
void dts_playback_external_match_stop(DtsPlayback *p) {
  if (!p || !p->external) return;
  pthread_mutex_lock(&p->lock);
  p->match_stop = 1; p->match_req = 0; p->match_result = 0;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
}
void dts_playback_external_match_track(DtsPlayback *p, int stream) {
  if (!p || !p->external) return;
  pthread_mutex_lock(&p->lock);
  p->match_track = stream < 0 ? -1 : stream; p->match_track_dirty = 1;
  pthread_mutex_unlock(&p->lock);
}
void dts_playback_external_map(DtsPlayback *p, int n, const double *ini_s, const int *ms) {
  if (!p || !p->external) return;
  if (n > DTS_ENGINE_MAP_MAX) n = DTS_ENGINE_MAP_MAX;
  pthread_mutex_lock(&p->lock);
  p->map_n = n < 2 || !ini_s || !ms ? 0 : n;
  for (int i = 0; i < p->map_n; i++) { p->map_ini_ns[i] = (int64_t)llround(ini_s[i] * 1e9); p->map_ms[i] = ms[i]; }
  p->map_dirty = 1;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
}
int dts_playback_external_match_result(DtsPlayback *p, DtsMatchInfo *out) {
  int r;
  if (!p || !out) return -1;
  memset(out, 0, sizeof *out);
  pthread_mutex_lock(&p->lock);
  r = p->match_result; if (r) *out = p->match_info;
  p->match_result = 0;
  pthread_mutex_unlock(&p->lock);
  return r;
}
int dts_playback_prefetch(DtsPlayback *p, double seconds) {
  if (!p || !isfinite(seconds) || seconds <= 0) return -1;
  pthread_mutex_lock(&p->lock); p->prefetch_req = seconds;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
  return 0;
}
void dts_playback_external_speed(DtsPlayback *p, int ratio_ppm) {
  if (!p) return;
  pthread_mutex_lock(&p->lock); p->ext_speed_ppm = ratio_ppm; pthread_mutex_unlock(&p->lock);
}
/* A change asked while the worker waits for the other version's data: that
 * wait stops so the change is made now, not after it (owner's log 14/11). */
static void wakeExternal(DtsPlayback *p, const char *why) {
  if (DTS_ENGINE_ENABLED && p->engine && dts_engine_external_wake(p->engine)) {
    printf("[ext-audio] %s asked while waiting for the other version: wait stopped\n", why);
    fflush(stdout);
  }
}
void dts_playback_external_offset_live(DtsPlayback *p, int offset_ms) {
  if (!p || !p->external) return;
  pthread_mutex_lock(&p->lock);
  p->ext_offset_ms = offset_ms; p->ext_offset_dirty = 1; p->ext_offset_live = 1; p->ext_offset_quiet = 0;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
  wakeExternal(p, "sync change");
}
void dts_playback_external_offset_quiet(DtsPlayback *p, int offset_ms) {
  if (!p || !p->external) return;
  pthread_mutex_lock(&p->lock);
  p->ext_offset_ms = offset_ms; p->ext_offset_dirty = 1; p->ext_offset_live = 1; p->ext_offset_quiet = 1;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
}
int dts_playback_external(DtsPlayback *p) { return p && p->external; }
int dts_playback_external_swap(DtsPlayback *p, const char *url, const char *headers, const char *langs,
                               int offset_ms, int track, int audio_only, double seconds) {
  if (!p || !p->external || !url || !*url || strlen(url) >= NV_MEDIA_URL_MAX ||
      (headers && strlen(headers) >= 2048) || !strcmp(url, p->url) || !isfinite(seconds) || seconds >= 9e9) return 0;
  pthread_mutex_lock(&p->lock);
  snprintf(p->ext_swap_url, sizeof p->ext_swap_url, "%s", url);
  snprintf(p->ext_swap_headers, sizeof p->ext_swap_headers, "%s", headers ? headers : "");
  snprintf(p->ext_swap_langs, sizeof p->ext_swap_langs, "%s", langs ? langs : "");
  p->ext_swap_track = track; p->ext_swap_only = !!audio_only;
  p->ext_offset_ms = offset_ms;
  p->ext_swap = 1;
  /* Applied like a track change: same stream id, fresh native Load. */
  if (!p->seek_dirty) p->target = seconds < 0 ? 0 : seconds;
  p->audio_stream = DTS_ENGINE_EXTERNAL_STREAM; p->audio_dirty = 1;
  p->status.buffer = (DtsBufferInfo){0}; p->status.buffered_until = 0;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
  wakeExternal(p, "donor swap");
  printf("[ext-audio] swap requested at %.1fs track=%d audioOnly=%d\n", seconds, track, !!audio_only);
  fflush(stdout);
  return 1;
}
void dts_playback_next_p7(int enabled) { p7Next = !!enabled; }
void dts_playback_next_p7_mapping(int enabled) { p7MappingNext = !!enabled; }
void dts_playback_next_dv(int enabled) { dvNext = !!enabled; }
void dts_playback_next_seamless(int enabled) { seamlessNext = !!enabled; }
static double resumePctNext;
void dts_playback_next_resume_pct(double pct) {
  resumePctNext=isfinite(pct) && pct>0 && pct<100 ? pct : 0;
}
DtsPlayback *dts_playback_start(const char *url, const char *headers,
                               int audio_stream, double position,
                               int paused, const char *window, int major,
                               const DtsTrack *selected, int ordinal, int count, int ordinal_confirmed,
                               int subtype_exact) {
  DtsPlayback *p;
  int (*probe)(void) = receiverProbeNext; receiverProbeNext = NULL;
  if (!url || !*url || strlen(url) >= NV_MEDIA_URL_MAX || (headers && strlen(headers) >= 2048) ||
      (window && strlen(window) >= 64) || !isfinite(position) || position >= 9e9 || !dts_engine_available()) return NULL;
  p = calloc(1, sizeof *p);
  if (!p) return NULL;
  double resume_pct=resumePctNext;resumePctNext=0;
  char ext_url[NV_MEDIA_URL_MAX], ext_headers[2048], ext_langs[64];
  int ext_offset = extOffsetNext, ext_only = extOnlyNext, ext_track = extTrackNext, ext_speed = extSpeedNext;
  int ext_follow = extFollowNext, ext_auto = extAutoNext;
  ExtHint ext_hint = extHintNext;
  extOnlyNext = 0; extTrackNext = -1; extSpeedNext = 0; extFollowNext = 0; extAutoNext = 0; extHintNext.on = 0;
  snprintf(ext_url, sizeof ext_url, "%s", extUrlNext);
  snprintf(ext_headers, sizeof ext_headers, "%s", extHeadersNext);
  snprintf(ext_langs, sizeof ext_langs, "%s", extLangsNext);
  extUrlNext[0] = extHeadersNext[0] = extLangsNext[0] = 0; extOffsetNext = 0;
  pthread_mutex_init(&p->lock, NULL);
  pthread_cond_init(&p->wake, NULL);
  p->engine = dts_engine_create();
  if (!p->engine) { dts_playback_close(p); return NULL; }
  p->receiver_probe = probe;
  p->dv = dvNext; dvNext = 0;
  dts_engine_dv(p->engine, p->dv);
  p->seamless = seamlessNext; seamlessNext = 0;
  p->allow_p7 = p7Next; p7Next = 0;
  dts_engine_allow_p7(p->engine, p->allow_p7);
  dts_engine_mp4_test(p->engine,mp4Next); mp4Next=0;
  dts_engine_p7_mapping(p->engine, p->dv && p->allow_p7 && p7MappingNext); p7MappingNext = 0;
  p->truehd = p->dv && truehdNext; p->dts_off = dtsOffNext;
  p->no_startup_dts = p->dv && noStartupDtsNext;
  dts_engine_audio_route(p->engine, p->truehd, p->dv ? fixedNext : 0, p->dts_off);
  truehdNext = fixedNext = dtsOffNext = noStartupDtsNext = 0;
  if(ext_url[0] && strcmp(ext_url,url)) {
    p->external=1;p->ext_offset_ms=ext_offset;
    dts_engine_external_audio(p->engine,ext_url,ext_headers,ext_langs,ext_offset);
    dts_engine_external_audio_only(p->engine,ext_only);
    dts_engine_external_track(p->engine,ext_track);
    dts_engine_external_speed(p->engine,ext_speed); p->ext_speed_ppm=ext_speed;
    dts_engine_external_follow(p->engine,ext_follow);
    dts_engine_external_automatch(p->engine,ext_auto);
    if(ext_hint.on) dts_engine_external_track_hint(p->engine,ext_hint.stream,ext_hint.lang,ext_hint.codec,ext_hint.ch,ext_hint.title);
    printf("[ext-audio] session uses the audio of another source offsetMs=%d speedPpm=%d dv=%d\n",ext_offset,ext_speed,p->dv);
    fflush(stdout);
  }
  snprintf(p->url, sizeof p->url, "%s", url);
  snprintf(p->headers, sizeof p->headers, "%s", headers ? headers : "");
  snprintf(p->window, sizeof p->window, "%s", window ? window : "");
  p->audio_stream = audio_stream;
  p->volume = 100; p->volume_dirty = 1;
  p->subtitle_stream = -1;
  p->major = major; p->target = position < 0 ? 0 : position;
  p->resume_pct=p->target>0?0:resume_pct;
  p->presented = p->preroll_target = p->target;
  if (selected) { p->selected = *selected; p->selected_known = 1; }
  p->source_ordinal = ordinal; p->source_count = count;
  p->source_ordinal_confirmed = !!ordinal_confirmed;
  p->selected_subtype_exact = !!subtype_exact;
  p->pause = !!paused; p->pause_dirty = 1;
  if (pthread_create(&p->thread, NULL, run, p)) {
    dts_engine_destroy(p->engine);
    pthread_cond_destroy(&p->wake); pthread_mutex_destroy(&p->lock); free(p); return NULL;
  }
  return p;
}
void dts_playback_status(DtsPlayback *p, DtsPlaybackStatus *out) {
  if (!p || !out) return;
  pthread_mutex_lock(&p->lock); *out = p->status; out->native_loaded = p->load_complete; pthread_mutex_unlock(&p->lock);
}
int dts_playback_event(DtsPlayback *p, char *json, size_t n) {
  int have;
  if (!p || !json || !n) return 0;
  pthread_mutex_lock(&p->lock);
  have = p->event_count != 0;
  if (have) {
    snprintf(json, n, "%s", p->events[p->event_read]);
    p->event_read = (p->event_read + 1) % DTS_EVENTS; p->event_count--;
  }
  pthread_mutex_unlock(&p->lock);
  return have;
}
void dts_playback_volume(DtsPlayback *p, int percent) {
  if (!p) return;
  if (percent < 0) percent = 0;
  if (percent > 100) percent = 100;
  pthread_mutex_lock(&p->lock);
  p->volume = percent; p->volume_dirty = 1;
  pthread_cond_signal(&p->wake);
  pthread_mutex_unlock(&p->lock);
}
#ifdef NV_DTS_WEBOS_RECOVERY
/* Caller holds p->lock; the worker reopens after the interrupted demux read. */
static void interruptRefill(DtsPlayback *p) {
  if (p->refill_active && !p->refill_interrupted) {
    p->refill_active = 0; p->refill_interrupted = 1;
    dts_engine_interrupt(p->engine, 1);
  }
}
#endif
void dts_playback_pause(DtsPlayback *p, int paused) {
  if (!p) return;
  pthread_mutex_lock(&p->lock);
  if (p->pause != !!paused) {
    p->pause = !!paused; p->pause_dirty = 1;
#ifdef NV_DTS_WEBOS_RECOVERY
    if (paused && p->refill_active) {
      if (!p->seek_dirty && !p->audio_dirty) { p->target = p->presented; p->seek_dirty = DTS_SEEK_INTERNAL; }
      interruptRefill(p);
    }
#endif
  }
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
}
static void requestSeek(DtsPlayback *p, double seconds, int request) {
  if (!p || !isfinite(seconds) || seconds >= 9e9) return;
  pthread_mutex_lock(&p->lock);
  if (request == DTS_SEEK_INTERNAL && p->seek_dirty == DTS_SEEK_USER) {
    pthread_mutex_unlock(&p->lock); return;
  }
  p->target = seconds < 0 ? 0 : seconds; p->seek_dirty = request;
#ifdef NV_DTS_WEBOS_RECOVERY
  interruptRefill(p);
#endif
  p->status.buffer = (DtsBufferInfo){0};p->status.buffered_until = 0;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
}
void dts_playback_seek(DtsPlayback *p, double seconds) {
  requestSeek(p, seconds, DTS_SEEK_USER);
  if (p && p->external && isfinite(seconds) && seconds < 9e9) wakeExternal(p, "seek");
}
void dts_playback_seek_internal(DtsPlayback *p, double seconds) {
  requestSeek(p, seconds, DTS_SEEK_INTERNAL);
}
void dts_playback_audio(DtsPlayback *p, int stream) {
  if (!p || stream < 0 || p->external) return;
  pthread_mutex_lock(&p->lock);
  if (!p->seek_dirty) p->target = p->presented;
  p->audio_stream = stream; p->audio_dirty = 1;
#ifdef NV_DTS_WEBOS_RECOVERY
  interruptRefill(p);
#endif
  p->status.buffer = (DtsBufferInfo){0};p->status.buffered_until = 0;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
}
void dts_playback_audio_at(DtsPlayback *p, int stream, double seconds) {
  if (!p || stream < 0 || !isfinite(seconds) || seconds >= 9e9) return;
  pthread_mutex_lock(&p->lock);
  if (!p->seek_dirty) p->target = seconds < 0 ? 0 : seconds;
  p->audio_stream = stream; p->audio_dirty = 1;
#ifdef NV_DTS_WEBOS_RECOVERY
  interruptRefill(p);
#endif
  p->status.buffer = (DtsBufferInfo){0};p->status.buffered_until = 0;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
}
void dts_playback_close(DtsPlayback *p) {
  if (!p) return;
  if (p->engine) {
    pthread_mutex_lock(&p->lock); p->stop = 1;
    dts_engine_cancel(p->engine);
    pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
    /* An engine implies a started worker except during allocation failure. */
    pthread_join(p->thread, NULL);
    dts_engine_destroy(p->engine);
  }
  pthread_cond_destroy(&p->wake); pthread_mutex_destroy(&p->lock);
  for (int i = 0; i < p->subtitle_count; i++) free(p->subtitles[i].cue.rgba);
  memset(p->headers, 0, sizeof p->headers);
  free(p);
}

void dts_playback_subtitle(DtsPlayback *p, int stream) {
  if (!p) return;
  pthread_mutex_lock(&p->lock);
  p->subtitle_stream = stream; p->subtitle_dirty = 1;
  pthread_cond_signal(&p->wake); pthread_mutex_unlock(&p->lock);
}
static DtsQueuedSubtitle *subtitleAt(DtsPlayback *p, double seconds) {
  int64_t time = (int64_t)(seconds * 1e9);
  int discard = 0;
  DtsQueuedSubtitle *selected = NULL;
  /* Retain five seconds of history for the existing subtitle-delay control. */
  while (discard < p->subtitle_count && p->subtitles[discard].cue.end_ns < time - 5000000000LL) {
    DtsSubtitle *cue = &p->subtitles[discard++].cue;
    if (cue->rgba) p->subtitle_bytes -= (size_t)cue->w * (size_t)cue->h * 4u;
    free(cue->rgba);
  }
  if (discard) {
    memmove(p->subtitles, p->subtitles + discard,
             (size_t)(p->subtitle_count - discard) * sizeof p->subtitles[0]);
    p->subtitle_count -= discard;
  }
  for (int i = 0; i < p->subtitle_count; i++)
    if (p->subtitles[i].cue.start_ns <= time && p->subtitles[i].cue.end_ns > time)
      selected = &p->subtitles[i];
  return selected;
}
int dts_playback_subtitle_text(DtsPlayback *p, double seconds, char *out, size_t n) {
  DtsQueuedSubtitle *cue;
  int present = 0;
  if (!out || !n) return 0;
  out[0] = 0;
  if (!p || !isfinite(seconds) || seconds < 0 || seconds >= 9e9) return 0;
  pthread_mutex_lock(&p->lock);
  cue = subtitleAt(p, seconds);
  if (cue && cue->cue.text[0]) { snprintf(out, n, "%s", cue->cue.text); present = 1; }
  pthread_mutex_unlock(&p->lock);
  return present;
}
int dts_playback_subtitle_bitmap(DtsPlayback *p, double seconds,
                                 unsigned previous, DtsSubtitle *out, unsigned *revision) {
  DtsQueuedSubtitle *cue;
  unsigned current;
  size_t bytes;
  if (!p || !out || !revision || !isfinite(seconds) || seconds < 0 || seconds >= 9e9) return 0;
  pthread_mutex_lock(&p->lock);
  cue = subtitleAt(p, seconds);
  current = cue && cue->cue.rgba ? cue->revision : 0;
  if (current == previous) { pthread_mutex_unlock(&p->lock); return 0; }
  memset(out, 0, sizeof *out);
  if (current) {
    *out = cue->cue;
    bytes = (size_t)out->w * (size_t)out->h * 4u;
    out->rgba = malloc(bytes);
    if (!out->rgba) { pthread_mutex_unlock(&p->lock); return 0; }
    memcpy(out->rgba, cue->cue.rgba, bytes);
  }
  *revision = current;
  pthread_mutex_unlock(&p->lock);
  return 1;
}
