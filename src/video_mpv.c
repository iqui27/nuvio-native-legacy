// Desktop release backend. All mpv and GL calls stay on the SDL render thread.
#ifdef NV_DESKTOP_MPV
#include "video.h"
#include "capmkv.h"
#include "juntos.h"
#include "mediaurl.h"
#include "layout.h"
#include "nv_ticks.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <mpv/client.h>
#include <mpv/render_gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "liveturbo.h"

// Weak fallback so isolated mpv smoke tests link without juntos.c.
__attribute__((weak)) int juntos_precarregando(void) { return 0; }

static mpv_handle *player;
static mpv_render_context *renderer;
static GLuint texture, framebuffer;
static int texW, texH, ready, active, failed, ended, played, paused, awaitingStart;
static int width, height, nAudio, nSub, audio = -1, sub = -1, speed = 100, volume = 100, audioDelayMs;
static int dx, dy, dw = 1920, dh = 1080, sx, sy, sw, sh;
static double position, duration, bufferEnd, pendingSeek = -1;
static double relogio, reservaAnt;   // relogio: somado ao time-pos depois que o canal zera o dele
static Uint64 zerouEm, reservaEm, buscouEm;
static Uint64 sampleAt, bufferingAt;
// One persistent handle, but distinct command replies and frames per load.
// FILE_LOADED means tracks are available, not that a frame has been decoded.
static uint64_t commandId, loadId, seekId, subtitleId;
static Uint64 loadAt, loadedAt, startedAt;
static int playbackSettled, frameSubmitted, frameCached, openingLogged, seekDeclined, repaintPaused;
static enum { NO_SEEK, SEEK_REQUESTED, SEEK_STARTED, SEEK_UNCONFIRMED } seekPhase;
static double loadStart, reloadTarget = -1;
#ifdef NV_MPV_TEST
static unsigned renderedFrames, reusedFrames;
static int noClock, invalidSeek, invalidStart;
void video_mpv_test_no_clock(int value) { noClock = value; }
void video_mpv_test_invalid_seek(int value) { invalidSeek = value; }
void video_mpv_test_invalid_start(int value) { invalidStart = value; }
unsigned video_mpv_rendered_frames(void) { return renderedFrames; }
unsigned video_mpv_reused_frames(void) { return reusedFrames; }
#endif
static char currentUrl[NV_MEDIA_URL_MAX], headers[8192], errorText[256];
static VideoFaixa audios[NV_FAIXA_MAX], subs[NV_FAIXA_MAX];
static VideoLegendaEstilo subtitleStyle;
static int haveSubtitleStyle;
static PFNGLGENFRAMEBUFFERSPROC genFramebuffer;
static PFNGLBINDFRAMEBUFFERPROC bindFramebuffer;
static PFNGLFRAMEBUFFERTEXTURE2DPROC attachTexture;
static PFNGLCHECKFRAMEBUFFERSTATUSPROC checkFramebuffer;
static PFNGLDELETEFRAMEBUFFERSPROC deleteFramebuffer;
static PFNGLUSEPROGRAMPROC useProgram;
static PFNGLACTIVETEXTUREPROC activeTexture;
static PFNGLGETVERTEXATTRIBIVPROC getAttribute;
static PFNGLGETVERTEXATTRIBPOINTERVPROC getAttributePointer;
static PFNGLVERTEXATTRIBPOINTERPROC attributePointer;
static PFNGLENABLEVERTEXATTRIBARRAYPROC enableAttribute;
static PFNGLDISABLEVERTEXATTRIBARRAYPROC disableAttribute;
static PFNGLBINDBUFFERPROC bindBuffer;
typedef struct { GLint enabled, size, type, normalized, stride, buffer; void *pointer; } Attribute;
static Attribute attributes[16];
static GLint arrayBuffer, elementBuffer;
static void saveAttributes(void) {
  glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&arrayBuffer);
  glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING,&elementBuffer);
  for (int i=0; i<16; ++i) {
    Attribute *a=&attributes[i];
    getAttribute(i,GL_VERTEX_ATTRIB_ARRAY_ENABLED,&a->enabled);
    getAttribute(i,GL_VERTEX_ATTRIB_ARRAY_SIZE,&a->size);
    getAttribute(i,GL_VERTEX_ATTRIB_ARRAY_TYPE,&a->type);
    getAttribute(i,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED,&a->normalized);
    getAttribute(i,GL_VERTEX_ATTRIB_ARRAY_STRIDE,&a->stride);
    getAttribute(i,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING,&a->buffer);
    getAttributePointer(i,GL_VERTEX_ATTRIB_ARRAY_POINTER,&a->pointer);
  }
}
// O mpv espera o OpenGL no estado inicial. Os ponteiros de vertice do app ligados
// (e o alinhamento de pixel dele) faziam a imagem sair preta ou riscada.
static void mpvEstadoLimpo(void) {
  bindBuffer(GL_ARRAY_BUFFER, 0); bindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
  for (int i=0; i<16; ++i) disableAttribute(i);
  useProgram(0);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  glPixelStorei(GL_UNPACK_SKIP_ROWS, 0); glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
}
static void restoreAttributes(void) {
  for (int i=0; i<16; ++i) {
    Attribute *a=&attributes[i];
    bindBuffer(GL_ARRAY_BUFFER,a->buffer);
    attributePointer(i,a->size,a->type,a->normalized,a->stride,a->pointer);
    if (a->enabled) enableAttribute(i); else disableAttribute(i);
  }
  bindBuffer(GL_ARRAY_BUFFER,arrayBuffer); bindBuffer(GL_ELEMENT_ARRAY_BUFFER,elementBuffer);
}

const char *const VIDEO_LEG_CORES[VIDEO_LEG_NCORES] = {"white", "yellow", "green", "blue", "red", "black"};
const char *const VIDEO_LEG_CORES_PT[VIDEO_LEG_NCORES] = {"Branco", "Amarelo", "Verde", "Azul", "Vermelho", "Preto"};

static int check(int rc) {
  if (rc < 0) {
    failed = 1;
    snprintf(errorText, sizeof errorText, "mpv: %s", mpv_error_string(rc));
  }
  return rc >= 0;
}
static const char *properties[] = {"track-list", "time-pos", "duration", "demuxer-cache-duration",
  "video-params", "pause", "paused-for-cache"};
static mpv_node cached[7];
static const mpv_node *property(const char *path) {
  char copy[128]; snprintf(copy, sizeof copy, "%s", path);
  char *save = NULL, *key = strtok_r(copy, "/", &save);
  const mpv_node *node = NULL;
  for (int i=0; i<7; ++i) if (key && !strcmp(properties[i], key) && cached[i].format==MPV_FORMAT_NODE_MAP)
    for (int j=0; j<cached[i].u.list->num; ++j)
      if (!strcmp(cached[i].u.list->keys[j],"data")) node=&cached[i].u.list->values[j];
  while (node && (key=strtok_r(NULL, "/", &save))) {
    if (node->format == MPV_FORMAT_NODE_ARRAY) {
      if (!strcmp(key,"count")) return NULL;
      int i=atoi(key);
      node = i>=0 && i<node->u.list->num ? &node->u.list->values[i] : NULL;
    } else if (node->format == MPV_FORMAT_NODE_MAP) {
      const mpv_node *next=NULL;
      for (int i=0; i<node->u.list->num; ++i)
        if (!strcmp(node->u.list->keys[i],key)) next=&node->u.list->values[i];
      node=next;
    } else return NULL;
  }
  return node;
}
static double number(const char *key, double fallback) {
  const mpv_node *n=property(key);
  if (!strcmp(key,"track-list/count")) {
    n=property("track-list"); return n && n->format==MPV_FORMAT_NODE_ARRAY ? n->u.list->num : 0;
  }
  if (!n) return fallback;
  if (n->format==MPV_FORMAT_DOUBLE) return n->u.double_;
  if (n->format==MPV_FORMAT_INT64) return (double)n->u.int64;
  return fallback;
}
static int flag(const char *key) {
  const mpv_node *n=property(key);
  return n && n->format==MPV_FORMAT_FLAG && n->u.flag;
}
static void set(const char *key, const char *value) {
  if (player) mpv_set_property_async(player, 0, key, MPV_FORMAT_STRING, &value);
}
static void setNumber(const char *key, double value) {
  if (player) mpv_set_property_async(player, 0, key, MPV_FORMAT_DOUBLE, &value);
}
static void trackText(int index, const char *key, char *dst, size_t size) {
  char path[96]; snprintf(path, sizeof path, "track-list/%d/%s", index, key);
  const mpv_node *n=property(path);
  snprintf(dst,size,"%s",n && n->format==MPV_FORMAT_STRING ? n->u.string : "");
}
static void tracks(void) {
  nAudio = nSub = 0; audio = sub = -1;
  int count = (int)number("track-list/count", 0);
  for (int i = 0; i < count; ++i) {
    char type[16], path[96];
    trackText(i, "type", type, sizeof type);
    int isAudio = !strcmp(type, "audio");
    if (!isAudio && strcmp(type, "sub")) continue;
    int *n = isAudio ? &nAudio : &nSub;
    if (*n == NV_FAIXA_MAX) continue;
    VideoFaixa *t = &(isAudio ? audios : subs)[*n];
    memset(t, 0, sizeof *t);
    t->ordinalMkv = t->stream_index = t->stream_id = -1;
    trackText(i, "lang", t->idioma, sizeof t->idioma);
    trackText(i, "title", t->nome, sizeof t->nome);
    trackText(i, "codec", t->codec, sizeof t->codec);
    snprintf(path, sizeof path, "track-list/%d/id", i);
    t->numero = (int)number(path, 0);
    snprintf(path, sizeof path, "track-list/%d/demux-channel-count", i);
    t->canais = (int)number(path, 0);
    snprintf(path, sizeof path, "track-list/%d/forced", i);
    t->letreiro = flag(path);
    snprintf(path, sizeof path, "track-list/%d/selected", i);
    if (flag(path)) *(isAudio ? &audio : &sub) = *n;
    snprintf(t->rotulo, sizeof t->rotulo, "%.25s%s%.16s",
             t->nome[0] ? t->nome : t->idioma, t->codec[0] ? " · " : "", t->codec);
    ++*n;
  }
}
static void *getProc(void *ctx, const char *name) {
  (void)ctx;
  return SDL_GL_GetProcAddress(name);
}
int video_iniciar(void) {
  if (player) return 1;
  if (!SDL_GL_GetCurrentContext()) return check(MPV_ERROR_UNINITIALIZED);
#define GL_PROC(variable, type, name) variable = (type)SDL_GL_GetProcAddress(name); if (!variable) return check(MPV_ERROR_UNSUPPORTED)
  GL_PROC(genFramebuffer, PFNGLGENFRAMEBUFFERSPROC, "glGenFramebuffers");
  GL_PROC(bindFramebuffer, PFNGLBINDFRAMEBUFFERPROC, "glBindFramebuffer");
  GL_PROC(attachTexture, PFNGLFRAMEBUFFERTEXTURE2DPROC, "glFramebufferTexture2D");
  GL_PROC(checkFramebuffer, PFNGLCHECKFRAMEBUFFERSTATUSPROC, "glCheckFramebufferStatus");
  GL_PROC(deleteFramebuffer, PFNGLDELETEFRAMEBUFFERSPROC, "glDeleteFramebuffers");
  GL_PROC(useProgram, PFNGLUSEPROGRAMPROC, "glUseProgram");
  GL_PROC(activeTexture, PFNGLACTIVETEXTUREPROC, "glActiveTexture");
  GL_PROC(getAttribute, PFNGLGETVERTEXATTRIBIVPROC, "glGetVertexAttribiv");
  GL_PROC(getAttributePointer, PFNGLGETVERTEXATTRIBPOINTERVPROC, "glGetVertexAttribPointerv");
  GL_PROC(attributePointer, PFNGLVERTEXATTRIBPOINTERPROC, "glVertexAttribPointer");
  GL_PROC(enableAttribute, PFNGLENABLEVERTEXATTRIBARRAYPROC, "glEnableVertexAttribArray");
  GL_PROC(disableAttribute, PFNGLDISABLEVERTEXATTRIBARRAYPROC, "glDisableVertexAttribArray");
  GL_PROC(bindBuffer, PFNGLBINDBUFFERPROC, "glBindBuffer");
#undef GL_PROC
  player = mpv_create();
  if (!player) return check(MPV_ERROR_NOMEM);
  mpv_set_option_string(player, "config", "no");
  mpv_set_option_string(player, "vo", "libmpv");
#ifdef NV_LINUX_DESKTOP
  mpv_set_option_string(player, "hwdec", "no");   // janela local no WSL: o interop da GPU as vezes entrega quadro preto
#else
  mpv_set_option_string(player, "hwdec", getenv("NUVIO_HWDEC") ? getenv("NUVIO_HWDEC") : "auto-safe");
#endif
  if (getenv("NUVIO_SEM_SOM")) mpv_set_option_string(player, "ao", "null");   // o PulseAudio do WSL pode segurar a abertura por 15 s
  if (getenv("NUVIO_MPV_LOG")) mpv_set_option_string(player, "log-file", getenv("NUVIO_MPV_LOG"));
  mpv_set_option_string(player, "gpu-dumb-mode", getenv("NUVIO_DUMB") ? getenv("NUVIO_DUMB") : "yes");
  mpv_set_option_string(player, "idle", "yes");
  mpv_set_option_string(player, "terminal", "no");
  mpv_set_option_string(player, "input-default-bindings", "no");
  mpv_set_option_string(player, "sub-auto", "no");
  mpv_set_option_string(player, "keepaspect", "no");
  mpv_set_option_string(player, "cache", "yes");
  mpv_set_option_string(player, "cache-pause-initial", "yes");   // nao comeca para travar logo em seguida
  mpv_set_option_string(player, "cache-pause-wait", "3");
  mpv_set_option_string(player, "demuxer-max-bytes", "64MiB");
  // Test-only audio sink; production always uses mpv's native device selection.
#ifdef NV_MPV_TEST
  mpv_set_option_string(player, "ao", "null");
#endif
  if (!check(mpv_initialize(player))) { video_encerrar(); return 0; }
  mpv_opengl_init_params gl = {.get_proc_address = getProc};
  mpv_render_param params[] = {
    {MPV_RENDER_PARAM_API_TYPE, MPV_RENDER_API_TYPE_OPENGL},
    {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &gl}, {MPV_RENDER_PARAM_INVALID, NULL}
  };
  GLint oldProgram, oldActive, oldFbo;
  glGetIntegerv(GL_CURRENT_PROGRAM,&oldProgram); glGetIntegerv(GL_ACTIVE_TEXTURE,&oldActive);
  glGetIntegerv(GL_FRAMEBUFFER_BINDING,&oldFbo);
  saveAttributes(); glPushAttrib(GL_ALL_ATTRIB_BITS); glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);
  int rc=mpv_render_context_create(&renderer, player, params);
  glPopClientAttrib(); glPopAttrib(); restoreAttributes();
  useProgram(oldProgram); activeTexture(oldActive); bindFramebuffer(GL_FRAMEBUFFER,oldFbo);
  if (!check(rc)) { video_encerrar(); return 0; }
  return 1;
}
int video_iniciar_auto(void) { return video_iniciar(); }
int video_registro_negado(void) { return 0; }
// Os capitulos do arquivo, lidos pelo proprio mpv (MKV e MP4): vao para a barra,
// para o modulo de intro e para a pagina do titulo (capitulos_titulo.h).
static void lerCapitulos(void) {
  mpv_node lista;
  MkvCap caps[MKV_MAX_CAPS];
  int i, j, n = 0;
  if (mpv_get_property(player, "chapter-list", MPV_FORMAT_NODE, &lista) < 0) return;
  if (lista.format == MPV_FORMAT_NODE_ARRAY)
    for (i = 0; i < lista.u.list->num && n < MKV_MAX_CAPS; i++) {
      mpv_node *c = &lista.u.list->values[i];
      MkvCap *o = &caps[n];
      int temTempo = 0;
      if (c->format != MPV_FORMAT_NODE_MAP) continue;
      memset(o, 0, sizeof *o);
      for (j = 0; j < c->u.list->num; j++) {
        const char *k = c->u.list->keys[j];
        const mpv_node *v = &c->u.list->values[j];
        if (!strcmp(k, "time") && v->format == MPV_FORMAT_DOUBLE) { o->inicio = v->u.double_; temTempo = 1; }
        else if (!strcmp(k, "title") && v->format == MPV_FORMAT_STRING) snprintf(o->nome, sizeof o->nome, "%s", v->u.string);
      }
      if (temTempo) n++;
    }
  mpv_free_node_contents(&lista);
  if (n > 0) capmkv_aplicar(caps, n);
}
void video_parar(void) {
  capmkv_zerar();
  if (player) {
    if (active) {
      const char *cmd[] = {"stop", NULL};
      mpv_command_async(player, 0, cmd);
    }
    while (mpv_wait_event(player, 0)->event_id != MPV_EVENT_NONE) {}
  }
  for (int i=0; i<7; ++i) mpv_free_node_contents(&cached[i]);
  memset(cached,0,sizeof cached);
  ready = active = failed = ended = played = paused = awaitingStart = 0;
  playbackSettled = frameSubmitted = frameCached = openingLogged = seekDeclined = repaintPaused = 0;
  seekPhase = NO_SEEK;
  loadId = seekId = subtitleId = startedAt = 0;
  loadAt = loadedAt = 0; loadStart = 0; reloadTarget = -1;
  width = height = nAudio = nSub = 0; audio = sub = -1;
  position = duration = bufferEnd = relogio = reservaAnt = 0;
  zerouEm = reservaEm = buscouEm = sampleAt = bufferingAt = 0;
  pendingSeek = -1; currentUrl[0] = errorText[0] = 0;
}
// --start is a file-local option. A resume must never affect the following
// episode or a trailer. libmpv 2.3 (mpv 0.38) inserted the index argument.
static int loadFile(void) {
  const char *cmd[] = {"loadfile", currentUrl, "replace", NULL, NULL, NULL};
  char option[64];
  if (loadStart > 0) {
    // Use an explicit decimal point even in comma-decimal locales.
    long long ms = llround(loadStart * 1000.0);
    snprintf(option, sizeof option, "start=%lld.%03lld", ms / 1000, ms % 1000);
    if (mpv_client_api_version() >= MPV_MAKE_VERSION(2, 3)) {
      cmd[3] = "-1";
      cmd[4] = option;
    } else cmd[3] = option;
#ifdef NV_MPV_TEST
    if (invalidStart) cmd[2] = "invalid";
#endif
  }
  loadId = ++commandId;
  int rc = mpv_command_async(player, loadId, cmd);
  if (rc == MPV_ERROR_INVALID_PARAMETER && loadStart > 0) {
    // A rejected command has not started I/O. A real load error is never
    // retried here. The regular resume path can still seek after FILE_LOADED.
    loadStart = 0;
    return loadFile();
  }
  return check(rc);
}
// The saved point is past the end of this source. Open it once from the
// beginning, so the player can refuse the point and keep it saved. The END_FILE
// of the previous load is ignored while awaitingStart is set.
static void restartFromBeginning(void) {
  loadStart = 0; reloadTarget = pendingSeek = -1;
  // START_FILE renews the subscriptions, which frees the old samples.
  for (int i=0; i<7; ++i) mpv_free_node_contents(&cached[i]);
  memset(cached,0,sizeof cached);
  ready = playbackSettled = frameSubmitted = frameCached = 0;
  startedAt = loadedAt = sampleAt = bufferingAt = zerouEm = 0;
  position = duration = bufferEnd = relogio = 0;
  seekPhase = NO_SEEK;
  awaitingStart = 1;
  active = loadFile();
}
static int startPlayback(const char *url, double seconds, int startPaused) {
  video_parar();
  if (!url || !*url || strlen(url) >= sizeof currentUrl) return check(MPV_ERROR_INVALID_PARAMETER);
  if (!video_iniciar()) return 0;
  snprintf(currentUrl, sizeof currentUrl, "%s", url);
  // MPV_FORMAT_NODE_ARRAY preserves commas inside HTTP header values.
  char copy[sizeof headers]; snprintf(copy, sizeof copy, "%s", headers);
  mpv_node values[128]; mpv_node_list list = {0, values, NULL};
  char *save = NULL;
  for (char *line = strtok_r(copy, "\r\n", &save); line && list.num < 128; line = strtok_r(NULL, "\r\n", &save)) {
    if (!strchr(line, ':')) continue;
    values[list.num++] = (mpv_node){.u.string = line, .format = MPV_FORMAT_STRING};
  }
  mpv_node node = {.u.list = &list, .format = MPV_FORMAT_NODE_ARRAY};
  if (!check(mpv_set_property_async(player, 0, "http-header-fields", MPV_FORMAT_NODE, &node))) return 0;
  set("pause", startPaused ? "yes" : "no"); setNumber("volume", volume); setNumber("speed", video_taxa_efetiva() / 100.0);
  setNumber("audio-delay", audioDelayMs / 1000.0);
  loadAt = nv_ticks64();
  if (isfinite(seconds) && seconds > 0 && seconds <= 2147483647.0) loadStart = seconds;
  awaitingStart = 1;
  active = loadFile();
  return active;
}
int video_tocar(const char *url) { return startPlayback(url, 0, juntos_precarregando()); }
int video_tocar_retomada(const char *url, double segundos, double pct) {
  // Account percentages require the actual duration and the viewer's resume
  // threshold. The shared player handles them once the timeline is known.
  (void)pct;
  return startPlayback(url, segundos, juntos_precarregando());
}
void video_bombear(void) {
  if (!player) return;
  // Only the event pump may release a draw after the grace period. A late
  // draw must not consume the sole paused frame while SEEK is still queued.
  if (seekPhase == SEEK_REQUESTED && nv_ticks64() - buscouEm >= 250)
    seekPhase = SEEK_UNCONFIRMED;
  for (;;) {
    mpv_event *event = mpv_wait_event(player, 0);
    if (event->event_id == MPV_EVENT_NONE) break;
    if (event->event_id == MPV_EVENT_COMMAND_REPLY) {
      uint64_t id = event->reply_userdata;
      if (!active || !id || (id != loadId && id != seekId && id != subtitleId)) continue;
      if (id == seekId) {
        // Non-seekable media can still play. Leave the saved progress intact
        // via the player's existing seek refusal path.
        seekDeclined = event->error < 0;
        if (seekDeclined) seekPhase = NO_SEEK;
      } else if (event->error < 0) {
        if (id == loadId && awaitingStart && loadStart > 0 && event->error == MPV_ERROR_INVALID_PARAMETER) {
          loadStart = 0;
          active = loadFile();
        } else check(event->error);
      }
      continue;
    }
    if (active && awaitingStart && event->event_id == MPV_EVENT_START_FILE) {
      awaitingStart = 0;
      // The previous cache was cleared on stop. libmpv only reports changes
      // on existing subscriptions, so a paused reload of the same file may
      // never report its pause flag, duration or position. Get fresh samples.
      for (int i=0; i<7; ++i) {
        mpv_unobserve_property(player, i+1);
        mpv_observe_property(player, i+1, properties[i], MPV_FORMAT_NODE);
      }
    }
    if (!active || awaitingStart) continue;
    if (event->event_id == MPV_EVENT_FILE_LOADED) {
      ready = 1; loadedAt = nv_ticks64(); tracks(); lerCapitulos();
      if (haveSubtitleStyle) video_legenda_estilo(&subtitleStyle);
      if (audioDelayMs) setNumber("audio-delay", audioDelayMs / 1000.0);
      if (pendingSeek >= 0) { double target = pendingSeek; pendingSeek = -1; video_buscar(target); }
    } else if (event->event_id == MPV_EVENT_SEEK && seekPhase != NO_SEEK) {
      // Leave the old texture available for composition. A queued pre-seek
      // frame cannot certify delivery at the new position.
      seekPhase = SEEK_STARTED;
      frameSubmitted = 0;
    } else if (event->event_id == MPV_EVENT_PLAYBACK_RESTART && ready) {
      if (!startedAt) startedAt = nv_ticks64();
      if (seekPhase == SEEK_STARTED) {
        // With a stalled UI libmpv can finish a paused seek without leaving
        // an update pending. Ask once for its retained image.
        repaintPaused = paused && !frameSubmitted && frameCached;
        seekPhase = NO_SEEK;
      }
    } else if (event->event_id == MPV_EVENT_PROPERTY_CHANGE) {
      mpv_event_property *p=event->data;
      int i=(int)event->reply_userdata-1;
      if (i>=0 && i<7) {
        mpv_free_node_contents(&cached[i]); memset(&cached[i],0,sizeof cached[i]);
        if (p->format==MPV_FORMAT_NODE && p->data) {
          // Copy through mpv_event_to_node, which owns an independent snapshot.
          mpv_event_to_node(&cached[i],event);
        }
        if (!i) tracks();
      }
    } else if (event->event_id == MPV_EVENT_END_FILE) {
      mpv_event_end_file *end = event->data;
      if (end->reason == MPV_END_FILE_REASON_ERROR) { check(end->error); active = ready = 0; }
      else if (end->reason == MPV_END_FILE_REASON_EOF && loadStart > 0 && !played) restartFromBeginning();
      else if (end->reason == MPV_END_FILE_REASON_EOF) { ended = 1; active = 0; }
    }
  }
  if (!active) return;
  // Playback can settle on the last frame just before EOF. Decide by the
  // duration first, so that instant never counts as a source that played.
  if (ready && loadStart > 0 && number("duration", 0) > 0 && loadStart >= number("duration", 0)) {
    restartFromBeginning();
    return;
  }
  liveturbo_vivo();
  // Canal que zera o relogio no meio (intervalo, virada da contagem): o mpv prende o
  // time-pos em 0 com a imagem andando, e o vigia reabria um canal bom. Ali a posicao
  // anda pelo tempo real enquanto a reserva muda; quando o time-pos volta, segue dali.
  double p = number("time-pos", NAN), reserva = number("demuxer-cache-duration", 0);
#ifdef NV_MPV_TEST
  if (noClock) p = NAN;
#endif
  Uint64 t = nv_ticks64();
  if (isfinite(p) && p <= 0 && position > 1 && t - buscouEm > 3000) {
    if (reserva != reservaAnt) { reservaAnt = reserva; reservaEm = t; }
    if (zerouEm && t - reservaEm < 1500 && !flag("pause") && !flag("paused-for-cache")) { position += (t - zerouEm) / 1000.0; sampleAt = t; }
    zerouEm = t; relogio = position;
  } else if (isfinite(p)) {
    zerouEm = 0; p += relogio;
    if (p != position || !sampleAt) { position = p; sampleAt = t; }
  }
  duration = number("duration", 0);
  bufferEnd = position + number("demuxer-cache-duration", 0);
  width = (int)number("video-params/w", 0); height = (int)number("video-params/h", 0);
  paused = flag("pause");
  if (flag("paused-for-cache")) { if (!bufferingAt) bufferingAt = nv_ticks64(); }
  else bufferingAt = 0;
  // Some live streams never supply time-pos. Allow a confirmed playback
  // restart after a short grace period without fabricating a clock sample.
  playbackSettled = startedAt && (sampleAt || t - startedAt >= 1000);
  if (ready && reloadTarget >= 0 && playbackSettled) {
    // A manual reload has no shared resume handler. Seek only when the opened
    // timeline did not actually land at the requested position.
    double target = reloadTarget;
    reloadTarget = -1;
    if (!sampleAt || fabs(position - target) > 1.0) video_buscar(target);
  }
  if (video_tocando()) played = 1;
  static int lastRate;
  int rate=video_taxa_efetiva();
  if (rate!=lastRate) { setNumber("speed",rate/100.0); lastRate=rate; }
}

static void bindVideoTexture(GLuint target) {
  glBindTexture(GL_TEXTURE_2D, target);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

static int renderTexture(int w, int h) {
  int ok = 0;
  // A seek can finish between the event pump and this draw. Do not consume
  // its only paused frame before the matching SEEK event invalidates the old
  // signal. Keep the texture visible, but never stall rendering indefinitely
  // if the backend does not report that event.
  if (seekPhase == SEEK_REQUESTED) return frameCached;
  // The UI often runs at 60/120 Hz while a movie is 24 fps. Keep compositing
  // the last texture, but only call mpv for a new frame, redraw or resize.
  int reuse = !(mpv_render_context_update(renderer) & MPV_RENDER_UPDATE_FRAME) && frameCached;
  int repaint = reuse && repaintPaused && paused && seekPhase == NO_SEEK;
  repaintPaused = 0;
  if (reuse && !repaint) {
    ok = 1;
#ifdef NV_MPV_TEST
    ++reusedFrames;
#endif
  } else {
    GLuint target = texture;
    if (repaint) {
      // Only this optional draw needs a scratch texture. A failed render
      // must leave the previous image intact, even if it started writing.
      target = 0;
      glGenTextures(1, &target);
      if (!target) return frameCached;
      bindVideoTexture(target);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    }
    if (!framebuffer) genFramebuffer(1, &framebuffer);
    bindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    attachTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target, 0);
    ok = checkFramebuffer(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    if (ok) {
      mpv_opengl_fbo fbo = {(int)framebuffer, w, h, GL_RGBA8};
      int flip = 1, block = 0;
      mpv_render_param params[] = {{MPV_RENDER_PARAM_OPENGL_FBO, &fbo},
        {MPV_RENDER_PARAM_FLIP_Y, &flip}, {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME, &block},
        {MPV_RENDER_PARAM_INVALID, NULL}};
      glDisable(GL_SCISSOR_TEST);
      glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
      mpvEstadoLimpo();
      mpv_render_frame_info info = {0};
      // A missing SEEK allows rendering, never a confirmed landing.
      if (!frameSubmitted && seekPhase != SEEK_UNCONFIRMED)
        mpv_render_context_get_info(renderer, (mpv_render_param){MPV_RENDER_PARAM_NEXT_FRAME_INFO, &info});
      int rc = mpv_render_context_render(renderer, params);
      ok = repaint ? rc >= 0 : check(rc);
#ifdef NV_MPV_TEST
      ++renderedFrames;
#endif
      if (ok && !frameSubmitted && (info.flags & MPV_RENDER_FRAME_INFO_PRESENT) &&
          !(info.flags & (MPV_RENDER_FRAME_INFO_REDRAW | MPV_RENDER_FRAME_INFO_REPEAT))) {
        frameSubmitted = 1;
        if (!openingLogged) {
          openingLogged = 1;
          printf("[mpv] arquivo pronto em %llu ms, primeiro quadro renderizado em %llu ms (retomada=%d)\n",
                 (unsigned long long)(loadedAt - loadAt), (unsigned long long)(nv_ticks64() - loadAt), loadStart > 0);
        }
      }
      if (!repaint) frameCached = ok && openingLogged;
    }
    if (repaint) {
      if (ok) {
        glDeleteTextures(1, &texture);
        texture = target;
      } else {
        bindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        attachTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
        glDeleteTextures(1, &target);
        ok = frameCached;
      }
    }
  }
  return ok;
}

// Composite behind the completed, premultiplied UI using destination alpha.
// Requires desktop GL 2.1 compatibility and an RGBA drawable, on the SDL thread.
// O ULTIMO QUADRO FICA na troca de canal (O-19): a textura dele continua viva e e
// recomposta enquanto o canal novo abre. So vale se foi desenhada ha pouco: a
// imagem de um filme fechado ha uma hora nao volta.
static int congelar, quadroValido;
static Uint32 quadroEm;
static struct { int x, y, w, h; float u0, v0, u1, v1; } quadroCaixa;
int video_quadro_guardado(void) { return renderer && texture && quadroValido && SDL_GetTicks() - quadroEm < 1500u; }
void video_quadro_congelar(void) { congelar = 1; }
int video_desktop_render(int drawableW, int drawableH) {
  int parado = congelar && !(active && ready) && video_quadro_guardado();
  congelar = 0;
  if (drawableW <= 0 || drawableH <= 0 || (!parado && (!renderer || !active || !ready || dw <= 0 || dh <= 0))) return 0;
  GLint oldFbo, oldProgram, oldActive;
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFbo);
  glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);
  glGetIntegerv(GL_ACTIVE_TEXTURE, &oldActive);
  saveAttributes();
  glPushAttrib(GL_ALL_ATTRIB_BITS); glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);
  activeTexture(GL_TEXTURE0);
  glMatrixMode(GL_PROJECTION); glPushMatrix();
  glMatrixMode(GL_MODELVIEW); glPushMatrix();
  glMatrixMode(GL_TEXTURE); glPushMatrix();
  int w = (int)ceil(dw * drawableW / (double)NV_TELA_W), h = (int)ceil(dh * drawableH / (double)NV_TELA_H);
  activeTexture(GL_TEXTURE0);
  if (!texture) glGenTextures(1, &texture);
  bindVideoTexture(texture);
  if (!parado && (w != texW || h != texH)) {
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    texW = w; texH = h;
    frameCached = quadroValido = 0;
  }
  int ok = parado || renderTexture(w, h);
  bindFramebuffer(GL_FRAMEBUFFER, (GLuint)oldFbo);
  useProgram(0); activeTexture(GL_TEXTURE0);
  glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST);
  glDisable(GL_STENCIL_TEST); glDisable(GL_ALPHA_TEST); glDisable(GL_LIGHTING);
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  glViewport(0, 0, drawableW, drawableH);
  glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, NV_TELA_W, NV_TELA_H, 0, -1, 1);
  glMatrixMode(GL_MODELVIEW); glLoadIdentity();
  glMatrixMode(GL_TEXTURE); glLoadIdentity();
  glEnable(GL_BLEND); glBlendFunc(GL_ONE_MINUS_DST_ALPHA, GL_ONE);
  glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, texture);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
  float x0 = sw > 0 && width > 0 ? (float)sx / width : 0;
  float y0 = sh > 0 && height > 0 ? (float)sy / height : 0;
  float x1 = sw > 0 && width > 0 ? (float)(sx + sw) / width : 1;
  float y1 = sh > 0 && height > 0 ? (float)(sy + sh) / height : 1;
  int qx = dx, qy = dy, qw = dw, qh = dh;
  if (parado) { qx = quadroCaixa.x; qy = quadroCaixa.y; qw = quadroCaixa.w; qh = quadroCaixa.h;
    x0 = quadroCaixa.u0; y0 = quadroCaixa.v0; x1 = quadroCaixa.u1; y1 = quadroCaixa.v1; }
  else if (ok) { quadroCaixa.x = dx; quadroCaixa.y = dy; quadroCaixa.w = dw; quadroCaixa.h = dh;
    quadroCaixa.u0 = x0; quadroCaixa.v0 = y0; quadroCaixa.u1 = x1; quadroCaixa.v1 = y1; }
  if (ok) {
    // Zero is a valid tick, including at wraparound. Rounding an even
    // stamp up would make the frame seem expired in that same millisecond.
    quadroEm = SDL_GetTicks();
    quadroValido = 1;
    glBegin(GL_QUADS);
    glTexCoord2f(x0, 1-y0); glVertex2i(qx, qy);
    glTexCoord2f(x1, 1-y0); glVertex2i(qx+qw, qy);
    glTexCoord2f(x1, 1-y1); glVertex2i(qx+qw, qy+qh);
    glTexCoord2f(x0, 1-y1); glVertex2i(qx, qy+qh);
    glEnd();
  }
  glMatrixMode(GL_TEXTURE); glPopMatrix();
  glMatrixMode(GL_MODELVIEW); glPopMatrix();
  glMatrixMode(GL_PROJECTION); glPopMatrix();
  glPopClientAttrib(); glPopAttrib(); restoreAttributes();
  useProgram((GLuint)oldProgram); activeTexture((GLenum)oldActive);
  return ok;
}
// A janela sai opaca. O alfa que sobra da interface (e do recorte do video) e lido
// pelo compositor do Windows, que mistura o fundo e deixa pontos e riscos na imagem.
void video_desktop_opaca(void) {
  GLfloat cor[4]; GLboolean m[4], tes = glIsEnabled(GL_SCISSOR_TEST);
  glGetFloatv(GL_COLOR_CLEAR_VALUE, cor); glGetBooleanv(GL_COLOR_WRITEMASK, m);
  if (tes) glDisable(GL_SCISSOR_TEST);
  glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_TRUE); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  glColorMask(m[0], m[1], m[2], m[3]); glClearColor(cor[0], cor[1], cor[2], cor[3]);
  if (tes) glEnable(GL_SCISSOR_TEST);
}
void video_desktop_swap(void) { if (renderer) mpv_render_context_report_swap(renderer); }
void video_encerrar(void) {
  if (renderer) mpv_render_context_free(renderer);
  renderer = NULL;
  if (player) mpv_terminate_destroy(player);
  player = NULL;
  if (framebuffer) deleteFramebuffer(1, &framebuffer);
  if (texture) glDeleteTextures(1, &texture);
  texture = framebuffer = 0; texW = texH = 0;
  quadroValido = congelar = 0;
  ready = active = 0;
  for (int i=0; i<7; ++i) mpv_free_node_contents(&cached[i]);
  memset(cached,0,sizeof cached);
}
// O mpv desenha a legenda no proprio quadro: ela sai enquanto o painel de pausa cobre a tela.
// Com os controles na tela a legenda sobe, somada a posicao que a pessoa escolheu.
static int legSobe;
static void legPosicao(void) { setNumber("sub-pos", 100 - (haveSubtitleStyle ? subtitleStyle.posicao * 3 : 0) - (legSobe ? 32 : 0)); }
void video_desktop_legenda_sobe(int sobe) {
  if (legSobe != sobe) { legSobe = sobe; legPosicao(); }
}
void video_desktop_legenda(int visivel) {
  static int era = -1;
  if (era != visivel) { era = visivel; set("sub-visibility", visivel ? "yes" : "no"); }
}
void video_pausar(int p) { set("pause", p ? "yes" : "no"); }
void video_volume(int pct) { volume = pct < 0 ? 0 : pct > 100 ? 100 : pct; setNumber("volume", volume); }
void video_buscar(double seconds) {
  if (!isfinite(seconds)) return;
  reloadTarget = -1;
  if (seconds < 0) seconds = 0;
  if (!ready) { pendingSeek = seconds; return; }
  frameSubmitted = repaintPaused = 0;
  buscouEm = nv_ticks64();
  if (seconds >= relogio) seconds -= relogio; else relogio = 0;
  char value[48]; snprintf(value, sizeof value, "%.6f", seconds);
  const char *cmd[] = {"seek", value, "absolute+exact", NULL};
#ifdef NV_MPV_TEST
  if (invalidSeek) cmd[1] = "invalid";
#endif
  seekId = ++commandId;
  seekDeclined = mpv_command_async(player, seekId, cmd) < 0;
  seekPhase = seekDeclined ? NO_SEEK : SEEK_REQUESTED;
}
void video_janela(int x, int y, int w, int h) { dx=x; dy=y; dw=w; dh=h; sx=sy=sw=sh=0; }
void video_janela_fonte(int x, int y, int w, int h, int a, int b, int c, int d) {
  dx=a; dy=b; dw=c; dh=d; sx=x; sy=y; sw=w; sh=h;
}
void video_recorte_reaplicar(void) {}
void video_escala_definir(int w, int h) { (void)w; (void)h; }
int video_recorte_fonte(void) { return 1; }
const char *video_url_atual(void) { return currentUrl; }
double video_pos(void) { return position; }
double video_pos_amostra(Uint64 *ticks) { if (ticks) *ticks=sampleAt; return position; }
double video_duracao(void) { return duration; }
double video_creditos(void) { return 0; }
double video_creditos_nomeado(void) { return 0; }
double video_creditos_ultimo(double dur) { (void)dur; return 0; }
double video_buffer_fim(void) { return bufferEnd; }
unsigned video_bufferando_ms(void) { return bufferingAt ? (unsigned)(nv_ticks64()-bufferingAt) : 0; }
int video_tocando(void) {
  return active && ready && playbackSettled && !paused && !bufferingAt;
}
int video_mpv_quadro_pronto(void) {
  return active && ready && !failed && frameSubmitted && seekPhase == NO_SEEK && reloadTarget < 0;
}
int video_pausa_confirmada(void) { return active && ready && paused; }
int video_pronto(void) { return ready; }
int video_ativo(void) { return active; }
int video_falhou(void) { return failed; }
__attribute__((weak)) int video_tv_dts(void) { return 0; }
const char *video_erro_texto(void) { return errorText; }
int video_decoder_anunciou(void) { return width > 0 && height > 0; }
int video_iniciando(void) { return active && !ready; }
int video_fonte_tocou(void) { return played; }
int video_terminou(void) { return ended; }
int video_n_audio(void) { return nAudio; }
int video_n_legenda(void) { return nSub; }
const VideoFaixa *video_audio(int i) { return i >= 0 && i < nAudio ? &audios[i] : NULL; }
const VideoFaixa *video_legenda(int i) { return i >= 0 && i < nSub ? &subs[i] : NULL; }
int video_audio_atual(void) { return audio; }
int video_legenda_atual(void) { return sub; }
static void selectTrack(const char *key, int id) {
  char value[24]; snprintf(value, sizeof value, "%d", id); set(key, value); tracks();
}
void video_escolher_audio(int i) { if (video_audio(i)) selectTrack("aid", audios[i].numero); }
void video_escolher_legenda(int i) {
  if (i < 0) { set("sid", "no"); tracks(); }
  else if (video_legenda(i)) selectTrack("sid", subs[i].numero);
}
int video_legenda_nativa(char *dst, int size) { if (dst && size > 0) *dst=0; return 0; }
void video_legenda_externa(const char *url) {
  if (!player || !url || !*url) return;
  const char *cmd[] = {"sub-add", url, "select", NULL};
  subtitleId = ++commandId;
  check(mpv_command_async(player, subtitleId, cmd));
}
void video_normalizar_url_legenda(const char *url, char *dst, unsigned size) {
  if (dst && size) snprintf(dst, size, "%s", url ? url : "");
}
void video_legenda_estilo(const VideoLegendaEstilo *e) {
  if (!e) return;
  subtitleStyle=*e; haveSubtitleStyle=1;
  setNumber("sub-font-size", 32.0 * (e->tamanho >= 50 && e->tamanho <= 200 ? e->tamanho : 120) / 120.0);
  setNumber("sub-delay", e->atrasoMs / 1000.0);
  legPosicao();
  setNumber("sub-border-size", e->borda == 1 ? 2 : 0);
  setNumber("sub-shadow-offset", e->borda == 2 ? 2 : 0);
  set("sub-bold", e->negrito ? "yes" : "no");
  char color[24];
  unsigned rgb=video_legenda_borda_rgb(e->corBorda);
  snprintf(color,sizeof color,"#%06X",rgb); set("sub-border-color",color);
  int opacity=leg_opacidade_byte(e->opacidade);
  static const unsigned colors[]={0xffffff,0xffff00,0x00ff00,0x0000ff,0xff0000,0};
  rgb=e->cor>=VIDEO_LEG_COR_LIVRE ? video_leg_cor_rgb(e->cor) : colors[e->cor>=0 && e->cor<6 ? e->cor : 0];
  snprintf(color,sizeof color,"#%02X%06X",opacity,rgb);   // o mpv le #AARRGGBB
  set("sub-color",color);
  int background=e->fundo>=1 && e->fundo<=4 ? 255*e->fundo/4 : 0;
  snprintf(color,sizeof color,"#%02X000000",background); set("sub-back-color",color);
}
void video_definir_cabecalhos(const char *value) { snprintf(headers, sizeof headers, "%s", value ? value : ""); }
const char *video_cabecalhos(void) { return headers; }
int video_recarregar(void) {
  if (!active) return 0;
  char url[sizeof currentUrl]; snprintf(url, sizeof url, "%s", currentUrl);
  double pos=position; int pause=paused;
  if (!startPlayback(url, pos, pause)) return 0;
  if (pos > 0) reloadTarget = pos;
  return 1;
}
void video_velocidade(int value) { speed = value > 0 ? value : 100; setNumber("speed", video_taxa_efetiva()/100.0); }
int video_velocidade_atual(void) { return speed; }
int video_velocidade_suportada(void) { return 1; }
int video_velocidade_bloqueada(void) { return 0; }
void video_velocidade_recusada(void) { video_velocidade(100); }
int video_audio_atraso_suportado(void) { return 1; }
int video_audio_atraso_obter(void) { return audioDelayMs; }
void video_audio_atraso_definir(int ms) {
  if (ms < -VIDEO_AUDIO_ATRASO_MAX_MS) ms = -VIDEO_AUDIO_ATRASO_MAX_MS;
  if (ms > VIDEO_AUDIO_ATRASO_MAX_MS) ms = VIDEO_AUDIO_ATRASO_MAX_MS;
  audioDelayMs = ms;
  setNumber("audio-delay", audioDelayMs / 1000.0);
}
int video_largura(void) { return width; }
int video_altura(void) { return height; }
void video_estatisticas(VideoStats *s) { video_stats_vazio(s); if (active) s->bufferSeg=bufferEnd-position; }
void video_informacoes(VideoInfo *s) { memset(s, 0, sizeof *s); }
int video_faixa_dts(const VideoFaixa *f) { return f && (!strcmp(f->codec,"dts") || !strcmp(f->codec,"dca")); }
int video_dts_estado(void) { return video_faixa_dts(video_audio(audio)) ? VIDEO_DTS_NATIVO : VIDEO_DTS_NENHUM; }
const char *video_dts_saida(void) { return ""; }
int video_dts_legenda_desenhar(double t,int d,float x,float y,float w,float h,float a) {
  (void)t;(void)d;(void)x;(void)y;(void)w;(void)h;(void)a; return 0;
}
int video_legenda_ordinal_mkv(int i) { (void)i; return -1; }
int video_mkv_sondado(void) { return 2; }
void video_sondar_mkv_agora(void) {}
int video_audio_nao_suportado(void) { return 0; }
int video_seek_desistiu(void) { return seekDeclined; }
int video_conflito_recurso(void) { return 0; }
int video_reconectando(void) { return 0; }
void video_definir_reconexao(int v) { (void)v; }
void video_definir_mp4(int v) { (void)v; }
void video_definir_dv(int v) { (void)v; }
int video_tem_atmos(void) { return 0; }
int video_tem_dolby_vision(void) { return 0; }
const char *video_hdr(void) { return "none"; } // SDR output; mpv tone maps HDR sources.
int video_pode_forcar_sdr(void) { return 0; }
void video_forcar_sdr(void) {}
void video_dv_guard_reiniciar(void) {}
int video_dv_ativo(void) { return 0; }
int video_dv_recuo_consumir(void) { return 0; }
void video_dv_fase(VideoDvFase *f) { if (f) memset(f,0,sizeof *f); }
int video_dv_candidato(const char *url) { (void)url; return 0; }
void video_dv_tela(int v) { (void)v; }
void video_dv_recusar(void) {}
void video_dv_segurar(int v) { (void)v; }
int video_luna(const char *u,const char *p,void (*cb)(const char *,void *),void *ctx) {
  (void)u;(void)p;(void)cb;(void)ctx; return 0;
}
int video_luna_app(const char *uri, const char *carga, void (*cb)(const char *, void *), void *ctx) {
  (void)uri; (void)carga; (void)cb; (void)ctx; return 0;
}
#endif
