#import <AVFoundation/AVFoundation.h>
#import <QuartzCore/QuartzCore.h>
#import <TargetConditionals.h>
#if TARGET_OS_IPHONE
#import <UIKit/UIKit.h>
#else
#import <AppKit/AppKit.h>
#endif
#include "video.h"
#include "mediaurl.h"
#include "nv_ticks.h"
#include "velocidade.h"
#include "cacheboost.h"
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static const double NV_APPLE_TICK = 0.25;

typedef struct {
  char url[NV_MEDIA_URL_MAX];
  char headers[2048];
  char error[256];
  double pos, duration, bufferEnd;
  Uint64 sample;
  int active, ready, playing, paused, failed, ended, played, buffering;
  int width, height, audio, subtitle, nAudio, nSubtitle;
  int volume, speed;
  VideoFaixa audios[NV_FAIXA_MAX], subtitles[NV_FAIXA_MAX];
  VideoInfo info;
  VideoLegendaEstilo style;
  int haveStyle;
  char externalSubtitle[1024];
} NvAppleState;

static NvAppleState s;
static AVPlayer *player;
static AVPlayerItem *item;
static AVAsset *asset;
static AVPlayerLayer *playerLayer;
static id periodicObserver;
static id endObserver;
static id failObserver;
static id timeControlObserver;
static int statusObserver;
static int bufferEmptyObserver;
static int keepUpObserver;
static int loadedRangesObserver;
static void itemValueChanged(NSString *keyPath);
@interface NvAppleObserver : NSObject
@end
@implementation NvAppleObserver
- (void)observeValueForKeyPath:(NSString *)keyPath ofObject:(id)object
                        change:(NSDictionary<NSKeyValueChangeKey,id> *)change
                       context:(void *)context {
  (void)object;
  (void)change;
  if (context == &statusObserver) itemValueChanged(@"status");
  else if (context == &bufferEmptyObserver) itemValueChanged(@"playbackBufferEmpty");
  else if (context == &keepUpObserver) itemValueChanged(@"playbackLikelyToKeepUp");
  else if (context == &loadedRangesObserver) itemValueChanged(@"loadedTimeRanges");
  else if (context == &timeControlObserver) s.playing = player.rate > 0.0;
}
@end
static NvAppleObserver *observerLock;
static int layerAttached;
static int layerX, layerY, layerW = 1920, layerH = 1080;
static int cropX, cropY, cropW, cropH;
static int scaleW = 1920, scaleH = 1080;
static int pendingSeek = -1;
static double pendingSeekSeconds;
static int pendingPlay;
static int reconnection;
static int rateSync = 1000;
static int initialized;

static void stateSetError(NSError *error, const char *fallback) {
  const char *text = error.localizedDescription.UTF8String;
  snprintf(s.error, sizeof s.error, "%s", text && *text ? text : fallback);
  s.failed = 1;
}

static void parseHeaderLine(NSString *line, NSMutableDictionary *headers) {
  NSRange colon = [line rangeOfString:@":"];
  if (colon.location == NSNotFound || colon.location == 0) return;
  NSString *name = [[line substringToIndex:colon.location]
      stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
  NSString *value = [[line substringFromIndex:colon.location + 1]
      stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
  if (name.length && value.length) headers[name] = value;
}

static NSDictionary *assetOptions(void) {
  NSMutableDictionary *headers = [NSMutableDictionary dictionary];
  NSString *raw = [NSString stringWithUTF8String:s.headers];
  for (NSString *line in [raw componentsSeparatedByString:@"\n"]) parseHeaderLine(line, headers);
  NSMutableDictionary *options = [NSMutableDictionary dictionary];
  options[AVURLAssetPreferPreciseDurationAndTimingKey] = @YES;
  if (headers.count) options[@"AVURLAssetHTTPHeaderFieldsKey"] = headers;
  return options;
}

static void clearObservers(void) {
  if (!item) return;
  if (statusObserver) { [item removeObserver:observerLock forKeyPath:@"status" context:&statusObserver]; statusObserver = 0; }
  if (bufferEmptyObserver) { [item removeObserver:observerLock forKeyPath:@"playbackBufferEmpty" context:&bufferEmptyObserver]; bufferEmptyObserver = 0; }
  if (keepUpObserver) { [item removeObserver:observerLock forKeyPath:@"playbackLikelyToKeepUp" context:&keepUpObserver]; keepUpObserver = 0; }
  if (loadedRangesObserver) { [item removeObserver:observerLock forKeyPath:@"loadedTimeRanges" context:&loadedRangesObserver]; loadedRangesObserver = 0; }
  NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
  if (endObserver) { [center removeObserver:endObserver]; endObserver = nil; }
  if (failObserver) { [center removeObserver:failObserver]; failObserver = nil; }
  if (timeControlObserver && player) { [player removeObserver:observerLock forKeyPath:@"timeControlStatus" context:&timeControlObserver]; timeControlObserver = nil; }
  if (periodicObserver && player) { [player removeTimeObserver:periodicObserver]; periodicObserver = nil; }
}

static void clearPlayer(void) {
  clearObservers();
  if (player) [player pause];
  if (playerLayer) { [playerLayer removeFromSuperlayer]; playerLayer = nil; }
  player = nil; item = nil; asset = nil;
  layerAttached = 0;
}

#if TARGET_OS_IPHONE
static UIView *appleHostView(void) {
  for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
    if (![scene isKindOfClass:UIWindowScene.class]) continue;
    for (UIWindow *window in ((UIWindowScene *)scene).windows)
      if (window.isKeyWindow) return window.rootViewController.view;
  }
  return nil;
}
#else
static NSView *appleHostView(void) {
  return NSApp.keyWindow.contentView;
}
#endif

static void attachLayer(void) {
  if (!playerLayer || layerAttached) return;
#if TARGET_OS_IPHONE
  UIView *host = appleHostView();
  if (!host) return;
  dispatch_async(dispatch_get_main_queue(), ^{
    UIView *view = appleHostView();
    if (!view || !playerLayer) return;
    view.layer.opaque = NO;
    playerLayer.frame = view.bounds;
    [view.layer insertSublayer:playerLayer atIndex:0];
    layerAttached = 1;
  });
#else
  NSView *host = appleHostView();
  if (!host) return;
  playerLayer.frame = host.bounds;
  playerLayer.autoresizingMask = kCALayerWidthSizable | kCALayerHeightSizable;
  [host setWantsLayer:YES];
  [host.layer insertSublayer:playerLayer atIndex:0];
  layerAttached = 1;
#endif
}

static void setLayerFrame(void) {
  if (!playerLayer) return;
  if (layerAttached) {
#if TARGET_OS_IPHONE
    UIView *host = appleHostView();
    if (host) playerLayer.frame = host.bounds;
#else
    NSView *host = appleHostView();
    if (host) playerLayer.frame = host.bounds;
#endif
  }
}

static double durationValue(void) {
  CMTime t = item ? item.duration : kCMTimeInvalid;
  return CMTIME_IS_NUMERIC(t) && CMTimeGetSeconds(t) > 0 ? CMTimeGetSeconds(t) : 0.0;
}

static void updateTime(CMTime time) {
  if (!CMTIME_IS_NUMERIC(time)) return;
  double value = CMTimeGetSeconds(time);
  if (!isfinite(value) || value < 0) return;
  @synchronized (observerLock) {
    s.pos = value;
    s.duration = durationValue();
    s.sample = nv_ticks64();
  }
}

static void updateTracks(AVMediaSelectionGroup *group, int audioTracks) {
  if (!group) return;
  int *count = audioTracks ? &s.nAudio : &s.nSubtitle;
  VideoFaixa *dst = audioTracks ? s.audios : s.subtitles;
  for (AVMediaSelectionOption *option in group.options) {
    if (*count >= NV_FAIXA_MAX) break;
    VideoFaixa *f = &dst[*count];
    memset(f, 0, sizeof *f);
    NSString *name = option.displayName ?: @"";
    NSString *lang = option.extendedLanguageTag ?: option.locale.languageCode ?: @"";
    snprintf(f->rotulo, sizeof f->rotulo, "%s", name.UTF8String ?: "Faixa");
    snprintf(f->nome, sizeof f->nome, "%s", name.UTF8String ?: "");
    snprintf(f->idioma, sizeof f->idioma, "%s", lang.UTF8String ?: "");
    f->numero = *count;
    f->ordinalMkv = -1;
    f->stream_index = -1;
    f->stream_id = -1;
    if ([option hasMediaCharacteristic:AVMediaCharacteristicDescribesVideoForAccessibility]) f->tipoLeg = 3;
    (*count)++;
  }
}

static void loadTracks(void) {
  if (!asset) return;
  s.nAudio = s.nSubtitle = 0;
  [asset loadMediaSelectionGroupForMediaCharacteristic:AVMediaCharacteristicAudible completionHandler:
      ^(AVMediaSelectionGroup *group, NSError *error) {
    if (!error) updateTracks(group, 1);
  }];
  [asset loadMediaSelectionGroupForMediaCharacteristic:AVMediaCharacteristicLegible completionHandler:
      ^(AVMediaSelectionGroup *group, NSError *error) {
    if (!error) updateTracks(group, 0);
  }];
  [asset loadTracksWithMediaType:AVMediaTypeVideo completionHandler:^(NSArray<AVAssetTrack *> *tracks, NSError *error) {
    if (!error && tracks.firstObject) {
      AVAssetTrack *track = tracks.firstObject;
      s.width = (int)fabs(track.naturalSize.width);
      s.height = (int)fabs(track.naturalSize.height);
      s.info.fps = track.nominalFrameRate;
    }
  }];
}

static void statusChanged(void) {
  if (!item) return;
  if (item.status == AVPlayerItemStatusReadyToPlay) {
    s.ready = 1;
    s.duration = durationValue();
    loadTracks();
    if (pendingSeek >= 0) {
      CMTime target = CMTimeMakeWithSeconds(pendingSeekSeconds, 600);
      [player seekToTime:target toleranceBefore:kCMTimeZero toleranceAfter:kCMTimeZero];
      pendingSeek = -1;
    }
    if (pendingPlay) { [player play]; pendingPlay = 0; }
  } else if (item.status == AVPlayerItemStatusFailed) {
    stateSetError(item.error, "AVPlayerItem failed");
  }
}

static void itemValueChanged(NSString *keyPath) {
  if ([keyPath isEqualToString:@"status"]) statusChanged();
  else if ([keyPath isEqualToString:@"playbackBufferEmpty"]) s.buffering = item.playbackBufferEmpty;
  else if ([keyPath isEqualToString:@"playbackLikelyToKeepUp"] && item.playbackLikelyToKeepUp) s.buffering = 0;
  else if ([keyPath isEqualToString:@"loadedTimeRanges"]) {
    NSValue *value = item.loadedTimeRanges.lastObject;
    CMTimeRange range;
    [value getValue:&range];
    s.bufferEnd = CMTimeGetSeconds(CMTimeAdd(range.start, range.duration));
  }
}

static void beginObservers(void) {
  [item addObserver:observerLock forKeyPath:@"status"
            options:NSKeyValueObservingOptionInitial|NSKeyValueObservingOptionNew
            context:&statusObserver];
  statusObserver = 1;
  [item addObserver:observerLock forKeyPath:@"playbackBufferEmpty"
            options:NSKeyValueObservingOptionNew context:&bufferEmptyObserver];
  bufferEmptyObserver = 1;
  [item addObserver:observerLock forKeyPath:@"playbackLikelyToKeepUp"
            options:NSKeyValueObservingOptionNew context:&keepUpObserver];
  keepUpObserver = 1;
  [item addObserver:observerLock forKeyPath:@"loadedTimeRanges"
            options:NSKeyValueObservingOptionNew context:&loadedRangesObserver];
  loadedRangesObserver = 1;
  [player addObserver:observerLock forKeyPath:@"timeControlStatus"
              options:NSKeyValueObservingOptionNew context:&timeControlObserver];
  timeControlObserver = observerLock;
  __weak AVPlayerItem *weakItem = item;
  endObserver = [NSNotificationCenter.defaultCenter addObserverForName:AVPlayerItemDidPlayToEndTimeNotification object:item queue:NSOperationQueue.mainQueue usingBlock:
    ^(NSNotification *note) { (void)note; if (weakItem) { s.ended = 1; s.playing = 0; updateTime(weakItem.currentTime); } }];
  failObserver = [NSNotificationCenter.defaultCenter addObserverForName:AVPlayerItemFailedToPlayToEndTimeNotification object:item queue:NSOperationQueue.mainQueue usingBlock:
    ^(NSNotification *note) { NSError *error = note.userInfo[AVPlayerItemFailedToPlayToEndTimeErrorKey]; stateSetError(error, "Playback failed"); }];
  __weak AVPlayer *weakPlayer = player;
  periodicObserver = [player addPeriodicTimeObserverForInterval:CMTimeMakeWithSeconds(NV_APPLE_TICK, 600) queue:dispatch_get_main_queue() usingBlock:^(CMTime time) {
    AVPlayer *p = weakPlayer; if (!p) return; updateTime(time); s.playing = p.rate > 0.0; if (s.playing) s.played = 1;
  }];
}

int video_iniciar(void) {
  if (!initialized) { initialized = 1; observerLock = [NvAppleObserver new]; }
  return 1;
}
int video_iniciar_auto(void) { return video_iniciar(); }
int video_registro_negado(void) { return 0; }
int video_tocar(const char *url) {
  if (!url || !*url || !video_iniciar()) return 0;
  char headers[sizeof s.headers];
  snprintf(headers, sizeof headers, "%s", s.headers);
  clearPlayer();
  memset(&s, 0, sizeof s);
  snprintf(s.headers, sizeof s.headers, "%s", headers);
  s.volume = 100; s.speed = 100;
  snprintf(s.url, sizeof s.url, "%s", url);
  NSURL *nsurl = [NSURL URLWithString:[NSString stringWithUTF8String:url]];
  if (!nsurl) { stateSetError(nil, "Invalid media URL"); return 0; }
  asset = [AVURLAsset URLAssetWithURL:nsurl options:assetOptions()];
  item = [AVPlayerItem playerItemWithAsset:asset];
  player = [AVPlayer playerWithPlayerItem:item];
  player.volume = 1.0;
  playerLayer = [AVPlayerLayer playerLayerWithPlayer:player];
  playerLayer.videoGravity = AVLayerVideoGravityResizeAspect;
  s.active = 1; pendingPlay = 1;
  beginObservers();
  attachLayer();
  return 1;
}
void video_bombear(void) { attachLayer(); setLayerFrame(); }
void video_parar(void) { clearPlayer(); s.active = 0; s.playing = 0; s.ready = 0; }
void video_pausar(int pause) { if (!player) return; if (pause) { [player pause]; s.paused = 1; } else { [player play]; s.paused = 0; pendingPlay = 0; } }
int video_pausa_confirmada(void) { return s.active && s.paused && !s.playing; }
void video_volume(int pct) { s.volume = pct < 0 ? 0 : pct > 100 ? 100 : pct; if (player) player.volume = s.volume / 100.0f; }
void video_buscar(double seconds) { if (seconds < 0) seconds = 0; pendingSeekSeconds = seconds; if (!player || !s.ready) { pendingSeek = 1; return; } [player seekToTime:CMTimeMakeWithSeconds(seconds, 600) toleranceBefore:kCMTimeZero toleranceAfter:kCMTimeZero]; }
void video_janela(int x, int y, int w, int h) { layerX=x; layerY=y; layerW=w; layerH=h; if (playerLayer) playerLayer.videoGravity = AVLayerVideoGravityResizeAspect; }
void video_janela_fonte(int sx,int sy,int sw,int sh,int dx,int dy,int dw,int dh) { cropX=sx;cropY=sy;cropW=sw;cropH=sh;video_janela(dx,dy,dw,dh); }
void video_recorte_reaplicar(void) { video_janela(layerX,layerY,layerW,layerH); }
void video_escala_definir(int w,int h) { if (w > 0 && h > 0) { scaleW=w; scaleH=h; } }
const char *video_url_atual(void) { return s.url; }
double video_pos(void) { return s.pos; }
double video_pos_amostra(Uint64 *ticks) { if (ticks) *ticks=s.sample; return s.pos; }
double video_duracao(void) { return s.duration; }
double video_creditos(void) { return 0; }
double video_creditos_nomeado(void) { return 0; }
double video_creditos_ultimo(double dur) { (void)dur; return 0; }
double video_buffer_fim(void) { return s.bufferEnd; }
void video_buffer_test_text(char *out,size_t n) { if (out&&n) snprintf(out,n,"Buffer: sistema"); }
unsigned video_bufferando_ms(void) { return s.buffering ? 1u : 0u; }
void video_definir_dv(int dv) { (void)dv; }
void video_dv_guard_reiniciar(void) {}
void video_definir_cabecalhos(const char *headers) { snprintf(s.headers,sizeof s.headers,"%s",headers?headers:""); }
const char *video_cabecalhos(void) { return s.headers; }
void video_definir_mp4(int mp4) { (void)mp4; }
int video_tocar_trailerio(const char *url,int hls) { (void)hls; return video_tocar(url); }
void video_definir_reconexao(int yes) { reconnection = yes != 0; }
int video_recarregar(void) { if (!s.url[0]) return 0; double p=s.pos; char url[NV_MEDIA_URL_MAX]; snprintf(url,sizeof url,"%s",s.url); if (!video_tocar(url)) return 0; video_buscar(p); return 1; }
void video_definir_modo_live(int modo) { (void)modo; }
int video_modo_live_consumir(void) { return 0; }
int video_reconectando(void) { return reconnection && s.failed; }
int video_tocando(void) { return s.playing && !s.buffering && !s.failed; }
int video_iniciando(void) { return s.active && !s.ready && !s.failed; }
int video_fonte_tocou(void) { return s.played; }
int video_pronto(void) { return s.ready; }
int video_ativo(void) { return s.active; }
int video_falhou(void) { return s.failed; }
const char *video_erro_texto(void) { return s.error; }
int video_decoder_anunciou(void) { return s.width > 0 && s.height > 0; }
int video_terminou(void) { return s.ended; }
int video_conflito_recurso(void) { return 0; }
int video_n_audio(void) { return s.nAudio; }
int video_n_legenda(void) { return s.nSubtitle; }
const VideoFaixa *video_audio(int i) { return i >= 0 && i < s.nAudio ? &s.audios[i] : NULL; }
const VideoFaixa *video_legenda(int i) { return i >= 0 && i < s.nSubtitle ? &s.subtitles[i] : NULL; }
int video_legenda_ordinal_mkv(int i) { (void)i; return -1; }
int video_mkv_sondado(void) { return 2; }
void video_sondar_mkv_agora(void) {}
int video_audio_atual(void) { return s.audio; }
int video_legenda_atual(void) { return s.subtitle; }
static AVMediaSelectionGroup *selectionGroup(AVMediaCharacteristic characteristic) { return asset ? [asset mediaSelectionGroupForMediaCharacteristic:characteristic] : nil; }
void video_escolher_audio(int index) { AVMediaSelectionGroup *group=selectionGroup(AVMediaCharacteristicAudible); if (!item||!group) return; if(index<0||index>=s.nAudio) return; [item selectMediaOption:group.options[index] inMediaSelectionGroup:group]; s.audio=index; }
void video_escolher_legenda(int index) { AVMediaSelectionGroup *group=selectionGroup(AVMediaCharacteristicLegible); if(!item||!group)return; if(index<0){[item selectMediaOptionAutomaticallyInMediaSelectionGroup:group];s.subtitle=-1;return;} if(index>=s.nSubtitle)return; [item selectMediaOption:group.options[index] inMediaSelectionGroup:group];s.subtitle=index; }
int video_legenda_nativa(char *dst,int n) { if(dst&&n)dst[0]=0;return 0; }
void video_legenda_externa(const char *url) { snprintf(s.externalSubtitle,sizeof s.externalSubtitle,"%s",url?url:""); }
void video_normalizar_url_legenda(const char *url,char *dst,unsigned n) { if(!dst||!n)return; if(!url){dst[0]=0;return;} snprintf(dst,n,"%s",url); }
void video_legenda_estilo(const VideoLegendaEstilo *style) { if(style){s.style=*style;s.haveStyle=1;} }
int video_tem_atmos(void) { return 0; }
int video_tem_dolby_vision(void) { return 0; }
const char *video_hdr(void) { return "none"; }
int video_largura(void) { return s.width; }
int video_altura(void) { return s.height; }
int video_recorte_fonte(void) { return 1; }
int video_pode_forcar_sdr(void) { return 0; }
void video_forcar_sdr(void) {}
int video_velocidade_suportada(void) { return 1; }
void video_velocidade(int cent) { s.speed=cent>0?cent:100; if(player) player.rate = video_taxa_efetiva()/100.0f; }
int video_velocidade_atual(void) { return s.speed; }
void video_taxa_sync(int m) { rateSync = m >= 950 && m <= 1050 ? m : 1000; }
int video_taxa_efetiva(void) { return (s.speed * rateSync + 500) / 1000; }
void video_velocidade_recusada(void) { s.speed=100; }
int video_velocidade_bloqueada(void) { return 0; }
void video_encerrar(void) { video_parar(); }
void video_dv_fase(VideoDvFase *f) { if(f)memset(f,0,sizeof *f); }
int video_dv_candidato(const char *url) { (void)url; return 0; }
void video_dv_tela(int on) { (void)on; }
void video_dv_recusar(void) {}
void video_dv_segurar(int on) { (void)on; }
int video_dv_ativo(void) { return 0; }
int video_dv_recuo_consumir(void) { return 0; }
const char *video_webos_hdr_observado(void) { return "none"; }
int video_luna(const char *uri,const char *payload,void (*callback)(const char *,void *),void *context) {
  (void)uri; (void)payload; (void)callback; (void)context; return 0;
}
int video_luna_app(const char *uri,const char *payload,void (*callback)(const char *,void *),void *context) {
  (void)uri; (void)payload; (void)callback; (void)context; return 0;
}
int video_mudo(void) { return player ? (player.volume <= 0.001f) : -1; }
int video_retomada_inicial_estado(void) { return 0; }
int video_tocar_posicao(const char *url, double seconds) { int ok = video_tocar(url); if (ok) video_buscar(seconds); return ok; }
int video_tocar_retomada(const char *url, double seconds, double pct) {
  int ok = video_tocar(url);
  if (ok) { if (seconds > 0) video_buscar(seconds); else if (pct > 0 && pct <= 100 && s.duration > 0) video_buscar(s.duration * pct / 100.0); }
  return ok;
}
int video_precarregar(const char *url,const char *headers,double seconds,double pct,int buffer,int cacheMb,unsigned token,const char *audio,int kbps) {
  (void)buffer; (void)cacheMb; (void)token; (void)audio; (void)kbps;
  video_definir_cabecalhos(headers); return video_tocar_retomada(url, seconds, pct);
}
int video_precarregar_proximo(const char *url,const char *headers,double seconds,double pct,int buffer,int cacheMb,unsigned token,const char *audio,int kbps) {
  return video_precarregar(url,headers,seconds,pct,buffer,cacheMb,token,audio,kbps);
}
int video_precarregar_estado(unsigned token) { (void)token; return s.ready ? 2 : s.active ? 1 : 0; }
void video_precarregar_cancelar(unsigned token) { (void)token; }
void video_precarregar_adotar(unsigned token) { (void)token; }
int video_janela_pronta(void) { return layerAttached; }
int video_superficie_estavel(void) { return layerAttached; }
int video_quadro_visto(void) { return s.played; }
int video_rede_lenta(void) { return s.buffering; }
int video_audio_nao_suportado(void) { return 0; }
int video_seek_desistiu(void) { return 0; }
int video_faixa_dts(const VideoFaixa *f) { if(!f)return 0; return strstr(f->codec,"dts")||strstr(f->rotulo,"DTS")?1:0; }
int video_dts_estado(void) { return video_faixa_dts(video_audio(s.audio)) ? VIDEO_DTS_NATIVO : VIDEO_DTS_NENHUM; }
const char *video_dts_saida(void) { return ""; }
int video_dts_legenda_desenhar(double t,int d,float x,float y,float w,float h,float a){(void)t;(void)d;(void)x;(void)y;(void)w;(void)h;(void)a;return 0;}
void video_estatisticas(VideoStats *stats) { if(!stats)return; video_stats_vazio(stats); if(s.active)stats->bufferSeg=s.bufferEnd-s.pos; }
void video_informacoes(VideoInfo *info) { if(info)*info=s.info; }
void video_simular_estatisticas(const VideoStats *stats) { (void)stats; }
int video_erro_decoder_codigo(void) { return 0; }
int video_erro_identificado(void) { return s.failed; }
int video_live_progresso(double *pos,double *fim){if(pos)*pos=s.pos;if(fim)*fim=s.bufferEnd;return s.active&&s.bufferEnd>0;}
int video_recuperando_live(void){return 0;}
unsigned video_live_segmento_ms(void){return 0;}
unsigned video_live_pedido_ms(void){return 0;}
void video_tpk_log_host(const char *line){(void)line;}
int video_tpk_reabrindo(void){return 0;}
int video_busca_em_voo(void){return pendingSeek;}
unsigned video_busca_falhas(void){return 0;}
void video_tpk_cartao_marcar(int yes){(void)yes;}
int video_pos_carimbada(double *p,double *c,double *i,unsigned *q){if(p)*p=s.pos;if(c)*c=s.sample/1000.0;if(i)*i=0;if(q)*q=0;return s.active;}
int video_pos_incerta(void){return pendingSeek;}
int video_tpk_quadro(double *fps,int *hdr){if(fps)*fps=s.info.fps;if(hdr)*hdr=0;return s.width>0;}
int video_n_audio(void);
const char *video_tv_modelo(void) { return "?"; }
int video_simulado_dv_tela(void) { return -1; }
int video_simulado_dv_recusas(void) { return 0; }
void video_simular(const VideoSimulacao *simulation) { (void)simulation; }
int video_mv_max(void){return 0;} int video_mv_abrir(int slot,const char *url,const char *headers){(void)slot;(void)url;(void)headers;return -1;} void video_mv_janela(int slot,int x,int y,int w,int h){(void)slot;(void)x;(void)y;(void)w;(void)h;} void video_mv_parar(int slot){(void)slot;} void video_mv_parar_todos(void){} int video_mv_estado(int slot){(void)slot;return 0;}
const char *const VIDEO_LEG_CORES[VIDEO_LEG_NCORES] = {"white","yellow","green","blue","red","black"};
const char *const VIDEO_LEG_CORES_PT[VIDEO_LEG_NCORES] = {"Branco","Amarelo","Verde","Azul","Vermelho","Preto"};
