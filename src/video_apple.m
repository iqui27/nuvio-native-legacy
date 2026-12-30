#import <AVFoundation/AVFoundation.h>
#import <QuartzCore/QuartzCore.h>
#import <TargetConditionals.h>
#if TARGET_OS_IPHONE
#import <UIKit/UIKit.h>
#else
#import <AppKit/AppKit.h>
#endif
#include "video.h"
#include "video_apple_inicio.h"
#include "video_apple_util.h"
#include "player.h"
#include "video_reconexao.h"
#include "layout.h"
#include "mediaurl.h"
#include "nv_ticks.h"
#include "velocidade.h"
#include "cacheboost.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static const double NV_APPLE_TICK = 0.25;

typedef struct {
  char url[NV_MEDIA_URL_MAX];
  char headers[2048];
  char error[256];
  double pos, duration, bufferEnd;
  Uint64 sample, bufferingSince;
  int active, ready, playing, paused, failed, ended, played, buffering;
  int displayReady, resumeUnconfirmed;
  double resumeTarget;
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
static CALayer *videoContainerLayer;
static AVPlayerLayer *playerLayer;
static id periodicObserver;
static id endObserver;
static id failObserver;
static AVMediaSelectionGroup *audioGroup;
static NSArray<AVMediaSelectionOption *> *audioOptions;
static AVMediaSelectionGroup *subtitleGroup;
static NSArray<AVMediaSelectionOption *> *subtitleOptions;

static int statusObserver;
static int bufferEmptyObserver;
static int keepUpObserver;
static int loadedRangesObserver;
static int presentationSizeObserver;
static int timeControlObserver;
static int displayObserver;

static uint64_t sessionGen;
static int layerX, layerY, layerW = 1920, layerH = 1080;
static int cropX, cropY, cropW, cropH;
static int pendingSeek;
static double pendingSeekSeconds;
static double pendingSeekPercent;
static uint64_t seekGeneration;
static int initialSeekStatus = -1;
static int reopening;
static int pendingPlay;
static int desiredVolume = 100;
static int desiredSpeed = 100;
static int speedRejected;
static int appliedEffectiveRate;
static CGRect lastDestFrame;
static CGRect lastSrcFrame;
static int lastUseCrop = -1;
static int pendingReconnection;
static int reconnectionActive;
static NvReconexao recon;
static int restoreAudio = -1, restoreSubtitle = -1;
static int initialized;

static void syncLayerGeometry(void);
static void handleKVO(id object, void *context);

@interface NvAppleObserver : NSObject
@end
@implementation NvAppleObserver
- (void)observeValueForKeyPath:(NSString *)keyPath ofObject:(id)object
                        change:(NSDictionary<NSKeyValueChangeKey,id> *)change
                       context:(void *)context {
  (void)keyPath;
  (void)change;
  if (context == &statusObserver || context == &bufferEmptyObserver ||
      context == &keepUpObserver || context == &loadedRangesObserver ||
      context == &presentationSizeObserver || context == &timeControlObserver ||
      context == &displayObserver) {
    id capturedObj = object;
    void *ctx = context;
    if (NSThread.isMainThread) handleKVO(capturedObj, ctx);
    else dispatch_async(dispatch_get_main_queue(), ^{ handleKVO(capturedObj, ctx); });
  }
}
@end
static NvAppleObserver *observerTarget;

static void runOnMainSync(dispatch_block_t block) {
  if (NSThread.isMainThread) block();
  else dispatch_sync(dispatch_get_main_queue(), block);
}

static void runOnMainAsync(dispatch_block_t block) {
  if (NSThread.isMainThread) block();
  else dispatch_async(dispatch_get_main_queue(), block);
}

static void setBuffering(int on) {
  if (on) {
    if (!s.bufferingSince) {
      Uint64 now = nv_ticks64();
      s.bufferingSince = now ? now : 1u;
    }
    s.buffering = 1;
  } else {
    s.buffering = 0;
    s.bufferingSince = 0;
  }
}

static void stateSetError(NSError *error, const char *fallback) {
  const char *text = error.localizedDescription.UTF8String;
  snprintf(s.error, sizeof s.error, "%s", text && *text ? text : fallback);
  s.failed = 1;
}

static int isNetworkError(NSError *error) {
  for (NSError *cur = error; cur; cur = cur.userInfo[NSUnderlyingErrorKey]) {
    if ([cur.domain isEqualToString:NSURLErrorDomain]) return 1;
#if TARGET_OS_IPHONE
    if ([cur.domain isEqualToString:AVFoundationErrorDomain] &&
        cur.code == AVErrorMediaServicesWereReset) return 1;
#endif
    const char *msg = cur.localizedDescription.UTF8String;
    if (msg && (nv_recon_tem(msg, "network") || nv_recon_tem(msg, "timed out") ||
                nv_recon_tem(msg, "timeout") || nv_recon_tem(msg, "connection") ||
                nv_recon_tem(msg, "offline") || nv_recon_tem(msg, "internet"))) return 1;
  }
  return 0;
}

static NSDictionary *assetOptions(void) {
  NSMutableDictionary *headers = [NSMutableDictionary dictionary];
  NSString *raw = [NSString stringWithUTF8String:s.headers] ?: @"";
  for (NSString *line in [raw componentsSeparatedByString:@"\n"]) {
    char name[128], value[1024];
    const char *utf = line.UTF8String;
    if (utf && nv_apple_header_line(utf, name, sizeof name, value, sizeof value)) {
      NSString *k = [NSString stringWithUTF8String:name];
      NSString *v = [NSString stringWithUTF8String:value];
      if (k && v) headers[k] = v;
    }
  }
  NSMutableDictionary *options = [NSMutableDictionary dictionary];
  // Normal Play and live playback need no full timeline scan. Keep precise
  // timing when the first request already needs a particular scene.
  if (pendingSeek) options[AVURLAssetPreferPreciseDurationAndTimingKey] = @YES;
  if (headers.count) options[@"AVURLAssetHTTPHeaderFieldsKey"] = headers;
  return options;
}

static void clearObservers(void) {
  if (displayObserver) {
    [playerLayer removeObserver:observerTarget forKeyPath:@"readyForDisplay" context:&displayObserver];
    displayObserver = 0;
  }
  if (item) {
    if (statusObserver) { [item removeObserver:observerTarget forKeyPath:@"status" context:&statusObserver]; statusObserver = 0; }
    if (bufferEmptyObserver) { [item removeObserver:observerTarget forKeyPath:@"playbackBufferEmpty" context:&bufferEmptyObserver]; bufferEmptyObserver = 0; }
    if (keepUpObserver) { [item removeObserver:observerTarget forKeyPath:@"playbackLikelyToKeepUp" context:&keepUpObserver]; keepUpObserver = 0; }
    if (loadedRangesObserver) { [item removeObserver:observerTarget forKeyPath:@"loadedTimeRanges" context:&loadedRangesObserver]; loadedRangesObserver = 0; }
    if (presentationSizeObserver) { [item removeObserver:observerTarget forKeyPath:@"presentationSize" context:&presentationSizeObserver]; presentationSizeObserver = 0; }
  }
  NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
  if (endObserver) { [center removeObserver:endObserver]; endObserver = nil; }
  if (failObserver) { [center removeObserver:failObserver]; failObserver = nil; }
  if (player) {
    if (timeControlObserver) { [player removeObserver:observerTarget forKeyPath:@"timeControlStatus" context:&timeControlObserver]; timeControlObserver = 0; }
    if (periodicObserver) { [player removeTimeObserver:periodicObserver]; periodicObserver = nil; }
  }
}

static void clearPlayer(void) {
  s.displayReady = 0;
  clearObservers();
  if (player) [player pause];
  if (playerLayer) {
    playerLayer.player = nil;
    [playerLayer removeFromSuperlayer];
    playerLayer = nil;
  }
  if (videoContainerLayer) {
    [videoContainerLayer removeFromSuperlayer];
    videoContainerLayer = nil;
  }
  audioGroup = nil; audioOptions = nil;
  subtitleGroup = nil; subtitleOptions = nil;
  player = nil; item = nil; asset = nil;
  appliedEffectiveRate = 0;
  lastDestFrame = CGRectZero;
  lastSrcFrame = CGRectZero;
  lastUseCrop = -1;
}

#if TARGET_OS_IPHONE
static UIWindow *appleKeyWindow(void) {
  UIWindow *fallback = nil;
  for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
    if (![scene isKindOfClass:UIWindowScene.class]) continue;
    for (UIWindow *window in ((UIWindowScene *)scene).windows) {
      if (window.isKeyWindow) return window;
      if (!fallback && window.rootViewController) fallback = window;
    }
  }
  return fallback;
}

static UIView *findGlViewInTree(UIView *root) {
  if (!root) return nil;
  Class eagl = NSClassFromString(@"CAEAGLLayer");
  if (eagl && [root.layer isKindOfClass:eagl]) return root;
  NSString *cls = NSStringFromClass(root.class);
  if ([cls containsString:@"SDL_uikit"] && root.superview) return root;
  for (UIView *sub in root.subviews) {
    UIView *found = findGlViewInTree(sub);
    if (found) return found;
  }
  return nil;
}
#else
static NSView *appleHostView(void) {
  return NSApp.keyWindow.contentView;
}
#endif

static void syncLayerGeometry(void) {
  runOnMainAsync(^{
    if (!playerLayer || !s.active) return;
    int reattached = 0;
    if (!videoContainerLayer) {
      videoContainerLayer = [CALayer layer];
      videoContainerLayer.masksToBounds = YES;
#if TARGET_OS_IPHONE
      videoContainerLayer.backgroundColor = UIColor.clearColor.CGColor;
#else
      videoContainerLayer.backgroundColor = NSColor.clearColor.CGColor;
#endif
      [videoContainerLayer addSublayer:playerLayer];
      reattached = 1;
    } else if (playerLayer.superlayer != videoContainerLayer) {
      [playerLayer removeFromSuperlayer];
      [videoContainerLayer addSublayer:playerLayer];
      reattached = 1;
    }
#if TARGET_OS_IPHONE
    UIWindow *win = appleKeyWindow();
    UIView *rootView = win.rootViewController.view;
    UIView *glView = findGlViewInTree(rootView);
    UIView *host = (glView && glView.superview) ? glView.superview : rootView;
    if (!host) return;
    if (glView) {
      glView.opaque = NO;
      glView.backgroundColor = UIColor.clearColor;
      glView.layer.opaque = NO;
      glView.layer.backgroundColor = UIColor.clearColor.CGColor;
      if (videoContainerLayer.superlayer != host.layer) {
        [videoContainerLayer removeFromSuperlayer];
        [host.layer insertSublayer:videoContainerLayer below:glView.layer];
        reattached = 1;
      }
    } else if (videoContainerLayer.superlayer != host.layer) {
      [videoContainerLayer removeFromSuperlayer];
      [host.layer insertSublayer:videoContainerLayer atIndex:0];
      reattached = 1;
    }
    CGSize hostSize = host.bounds.size;
    int flipped = 1;
#else
    NSView *host = appleHostView();
    if (!host) return;
    [host setWantsLayer:YES];
    if (!host.layer) return;
    host.layer.opaque = NO;
    for (NSView *sub in host.subviews) {
      if (sub.layer) sub.layer.opaque = NO;
    }
    if (videoContainerLayer.superlayer != host.layer) {
      [videoContainerLayer removeFromSuperlayer];
      [host.layer insertSublayer:videoContainerLayer atIndex:0];
      reattached = 1;
    }
    CGSize hostSize = host.bounds.size;
    int flipped = host.isFlipped ? 1 : 0;
#endif
    NvAppleRect dest = nv_apple_dest_rect(layerX, layerY, layerW, layerH,
                                          (double)NV_TELA_W, (double)NV_TELA_H,
                                          hostSize.width, hostSize.height, flipped);
    int useCrop = 0;
    NvAppleRect src = nv_apple_source_frame(cropX, cropY, cropW, cropH,
                                            s.width, s.height, dest.w, dest.h, &useCrop);
    CGRect destFrame = CGRectMake(dest.x, dest.y, dest.w, dest.h);
    CGRect srcFrame = CGRectMake(src.x, src.y, src.w, src.h);
    if (!reattached && CGRectEqualToRect(destFrame, lastDestFrame) &&
        CGRectEqualToRect(srcFrame, lastSrcFrame) && useCrop == lastUseCrop) {
      return;
    }
    lastDestFrame = destFrame;
    lastSrcFrame = srcFrame;
    lastUseCrop = useCrop;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    videoContainerLayer.frame = destFrame;
    playerLayer.videoGravity = useCrop ? AVLayerVideoGravityResize : AVLayerVideoGravityResizeAspect;
    playerLayer.frame = srcFrame;
    [CATransaction commit];
  });
}

static double durationValue(void) {
  CMTime t = item ? item.duration : kCMTimeInvalid;
  return CMTIME_IS_NUMERIC(t) && CMTimeGetSeconds(t) > 0 ? CMTimeGetSeconds(t) : 0.0;
}

static void updateTime(CMTime time) {
  if (pendingSeek || !CMTIME_IS_NUMERIC(time)) return;
  double value = CMTimeGetSeconds(time);
  if (!isfinite(value) || value < 0.0) return;
  s.pos = value;
  s.duration = durationValue();
  s.sample = nv_ticks64();
}

static void syncPresentationSize(void) {
  if (!item) return;
  CGSize sz = item.presentationSize;
  if (!isfinite(sz.width) || !isfinite(sz.height) || sz.width <= 0.0 || sz.height <= 0.0) return;
  int w = (int)llround(sz.width), h = (int)llround(sz.height);
  if (w != s.width || h != s.height) {
    s.width = w;
    s.height = h;
    syncLayerGeometry();
  }
}

static void applyPlayRate(void) {
  if (!player || pendingSeek) return;
  int eff = speedRejected ? 100 : video_taxa_efetiva();
  float r = eff > 0 ? eff / 100.0f : 1.0f;
  player.rate = r;
  appliedEffectiveRate = eff > 0 ? eff : 100;
}

static void fillTrackList(AVMediaSelectionGroup *group, int audioTracks) {
  int count = 0;
  VideoFaixa *dst = audioTracks ? s.audios : s.subtitles;
  NSMutableArray<AVMediaSelectionOption *> *opts = [NSMutableArray array];
  if (group) {
    for (AVMediaSelectionOption *option in group.options) {
      if (count >= NV_FAIXA_MAX) break;
      VideoFaixa *f = &dst[count];
      memset(f, 0, sizeof *f);
      NSString *name = option.displayName ?: @"";
      NSString *lang = option.extendedLanguageTag ?: option.locale.languageCode ?: @"";
      snprintf(f->rotulo, sizeof f->rotulo, "%s", name.UTF8String ?: "Faixa");
      snprintf(f->nome, sizeof f->nome, "%s", name.UTF8String ?: "");
      snprintf(f->idioma, sizeof f->idioma, "%s", lang.UTF8String ?: "");
      f->numero = count;
      f->ordinalMkv = -1;
      f->stream_index = -1;
      f->stream_id = -1;
      if ([option hasMediaCharacteristic:AVMediaCharacteristicDescribesVideoForAccessibility]) f->tipoLeg = 3;
      [opts addObject:option];
      count++;
    }
  }
  if (audioTracks) {
    s.nAudio = count;
    audioGroup = group;
    audioOptions = [opts copy];
    if (restoreAudio >= 0 && restoreAudio < count && item && group) {
      [item selectMediaOption:opts[(NSUInteger)restoreAudio] inMediaSelectionGroup:group];
      s.audio = restoreAudio;
      restoreAudio = -1;
    } else if (item && group) {
      AVMediaSelectionOption *cur = [item.currentMediaSelection selectedMediaOptionInMediaSelectionGroup:group];
      NSUInteger idx = cur ? [opts indexOfObject:cur] : NSNotFound;
      s.audio = idx != NSNotFound ? (int)idx : (count > 0 ? 0 : -1);
    } else {
      s.audio = count > 0 ? 0 : -1;
    }
  } else {
    s.nSubtitle = count;
    subtitleGroup = group;
    subtitleOptions = [opts copy];
    if (restoreSubtitle >= 0 && restoreSubtitle < count && item && group) {
      [item selectMediaOption:opts[(NSUInteger)restoreSubtitle] inMediaSelectionGroup:group];
      s.subtitle = restoreSubtitle;
      restoreSubtitle = -1;
    } else {
      s.subtitle = -1;
    }
  }
}

static void loadTracks(uint64_t gen, AVAsset *capturedAsset) {
  if (!capturedAsset) return;
  [capturedAsset loadMediaSelectionGroupForMediaCharacteristic:AVMediaCharacteristicAudible completionHandler:
      ^(AVMediaSelectionGroup *group, NSError *error) {
    dispatch_async(dispatch_get_main_queue(), ^{
      if (gen != sessionGen || capturedAsset != asset || !item) return;
      if (!error) fillTrackList(group, 1);
    });
  }];
  [capturedAsset loadMediaSelectionGroupForMediaCharacteristic:AVMediaCharacteristicLegible completionHandler:
      ^(AVMediaSelectionGroup *group, NSError *error) {
    dispatch_async(dispatch_get_main_queue(), ^{
      if (gen != sessionGen || capturedAsset != asset || !item) return;
      if (!error) fillTrackList(group, 0);
    });
  }];
  [capturedAsset loadTracksWithMediaType:AVMediaTypeVideo completionHandler:
      ^(NSArray<AVAssetTrack *> *tracks, NSError *error) {
    dispatch_async(dispatch_get_main_queue(), ^{
      if (gen != sessionGen || capturedAsset != asset || !item) return;
      if (!error && tracks.firstObject) {
        AVAssetTrack *track = tracks.firstObject;
        s.info.fps = track.nominalFrameRate;
        if (s.width <= 0 || s.height <= 0) {
          CGSize sz = track.naturalSize;
          if (isfinite(sz.width) && isfinite(sz.height) && sz.width > 0.0 && sz.height > 0.0) {
            s.width = (int)llround(sz.width);
            s.height = (int)llround(sz.height);
            syncLayerGeometry();
          }
        }
      }
    });
  }];
}

static void handlePlaybackError(NSError *error, const char *fallback) {
  if (!s.active) return;
  if (reconnectionActive && (s.played || nv_recon_ativa(&recon))) {
    if (nv_recon_erro(&recon, isNetworkError(error), (unsigned)nv_ticks64(), s.pos)) {
      const char *text = error ? error.localizedDescription.UTF8String : NULL;
      snprintf(s.error, sizeof s.error, "%s", text && *text ? text : fallback);
      s.playing = 0;
      s.ready = 0;
      setBuffering(1);
      restoreAudio = s.audio;
      restoreSubtitle = s.subtitle;
      sessionGen++;
      clearPlayer();
      return;
    }
  }
  nv_recon_zerar(&recon);
  setBuffering(0);
  s.playing = 0;
  stateSetError(error, fallback);
}

static void startIfRequested(void) {
  if (!player || !s.ready || pendingSeek || s.failed || s.ended) return;
  if (s.paused) {
    pendingPlay = 0;
    [player pause];
  } else if (pendingPlay) {
    pendingPlay = 0;
    applyPlayRate();
  }
}

// AVPlayer can expose a frame at time zero even with rate == 0. Keep that
// frame behind the loading UI while the saved position is still in flight.
static void setPositionPending(int pending) {
  pendingSeek = pending;
  if (!playerLayer || playerLayer.hidden == !!pending) return;
  [CATransaction begin];
  [CATransaction setDisableActions:YES];
  playerLayer.hidden = pending;
  [CATransaction commit];
}

// Setting the rate at time zero and seeking later loads the wrong scene and
// can briefly play its audio. Keep the very same item paused while seeking.
// Another seek may synchronously cancel this one, even within a single open.
static void positionForStart(double seconds) {
  int opening = pendingSeek;
  uint64_t gen = sessionGen, request = ++seekGeneration;
  __weak AVPlayer *owner = player;
  CMTime target = CMTimeMakeWithSeconds(seconds, 600);
  [player seekToTime:target toleranceBefore:kCMTimeZero toleranceAfter:kCMTimeZero
   completionHandler:^(BOOL finished) {
    runOnMainAsync(^{
      if (gen != sessionGen || request != seekGeneration || !owner || owner != player ||
          !s.active || s.failed || s.ended) return;
      CMTime landed = item.currentTime;
      int reached = finished && CMTIME_IS_NUMERIC(landed) &&
                    fabs(CMTimeGetSeconds(landed) - seconds) <= 1.0;
      if (!opening) {
        // The shared player's fallback owns pause and rate. Only qualify its
        // frame after landing at the saved point or an explicit Start over.
        if (reached && (seconds == 0.0 || fabs(CMTimeGetSeconds(landed) - s.resumeTarget) <= 1.0))
          s.resumeUnconfirmed = 0;
        return;
      }
      initialSeekStatus = reached ? 1 : -1;
      s.resumeUnconfirmed = !reached;
      s.resumeTarget = seconds;
      if (initialSeekStatus < 0 && reopening) {
        handlePlaybackError(nil, "Could not restore playback position");
        return;
      }
      setPositionPending(0);
      if (initialSeekStatus > 0) updateTime(landed);
      startIfRequested();
    });
  }];
}

static void statusChanged(void) {
  if (!item || !player) return;
  if (item.status == AVPlayerItemStatusReadyToPlay) {
    if (s.ready) return;
    s.ready = 1;
    s.duration = durationValue();
    syncPresentationSize();
    loadTracks(sessionGen, asset);
    if (pendingSeek) {
      double target = nv_apple_start_target(pendingSeekSeconds, pendingSeekPercent,
                                            s.duration, PLAYER_RETOMAR_MIN_SEG);
      if (target > 0.0) positionForStart(target);
      else {
        initialSeekStatus = -1;
        if (reopening && pendingSeekSeconds > 0.0) {
          handlePlaybackError(nil, "Invalid playback position");
          return;
        }
        setPositionPending(0);
      }
    }
    startIfRequested();
    syncLayerGeometry();
  } else if (item.status == AVPlayerItemStatusFailed) {
    handlePlaybackError(item.error, "AVPlayerItem failed");
  }
}

static void handleKVO(id object, void *context) {
  if (!object || !s.active) return;
  if (context == &displayObserver) {
    if (object != playerLayer) return;
    s.displayReady = playerLayer.readyForDisplay;
    if (s.displayReady) updateTime(item.currentTime);
    return;
  }
  if (context == &timeControlObserver) {
    if (object != player || !player) return;
    AVPlayerTimeControlStatus tcs = player.timeControlStatus;
    if (tcs == AVPlayerTimeControlStatusPlaying && !pendingSeek) {
      s.playing = 1;
      s.played = 1;
      setBuffering(0);
    } else if (tcs == AVPlayerTimeControlStatusPaused) {
      s.playing = 0;
      if (s.paused) setBuffering(0);
    } else if (tcs == AVPlayerTimeControlStatusWaitingToPlayAtSpecifiedRate) {
      s.playing = 0;
      if (!s.paused && !s.failed && !s.ended) setBuffering(1);
    }
    return;
  }
  if (object != item || !item) return;
  if (context == &statusObserver) {
    statusChanged();
  } else if (context == &bufferEmptyObserver) {
    if (item.playbackBufferEmpty && !s.paused && !s.failed && !s.ended) setBuffering(1);
  } else if (context == &keepUpObserver) {
    if (item.playbackLikelyToKeepUp) setBuffering(0);
  } else if (context == &loadedRangesObserver) {
    NSValue *value = item.loadedTimeRanges.lastObject;
    if (!value) {
      s.bufferEnd = 0.0;
      return;
    }
    CMTimeRange range = value.CMTimeRangeValue;
    if (CMTIME_IS_NUMERIC(range.start) && CMTIME_IS_NUMERIC(range.duration)) {
      double end = CMTimeGetSeconds(CMTimeAdd(range.start, range.duration));
      if (isfinite(end) && end >= 0.0) s.bufferEnd = end;
    }
  } else if (context == &presentationSizeObserver) {
    syncPresentationSize();
  }
}

static void beginObservers(uint64_t gen) {
  [playerLayer addObserver:observerTarget forKeyPath:@"readyForDisplay"
                   options:NSKeyValueObservingOptionInitial|NSKeyValueObservingOptionNew
                   context:&displayObserver];
  displayObserver = 1;
  [item addObserver:observerTarget forKeyPath:@"playbackBufferEmpty"
            options:NSKeyValueObservingOptionNew context:&bufferEmptyObserver];
  bufferEmptyObserver = 1;
  [item addObserver:observerTarget forKeyPath:@"playbackLikelyToKeepUp"
            options:NSKeyValueObservingOptionNew context:&keepUpObserver];
  keepUpObserver = 1;
  [item addObserver:observerTarget forKeyPath:@"loadedTimeRanges"
            options:NSKeyValueObservingOptionNew context:&loadedRangesObserver];
  loadedRangesObserver = 1;
  [item addObserver:observerTarget forKeyPath:@"presentationSize"
            options:NSKeyValueObservingOptionNew context:&presentationSizeObserver];
  presentationSizeObserver = 1;
  [player addObserver:observerTarget forKeyPath:@"timeControlStatus"
              options:NSKeyValueObservingOptionNew context:&timeControlObserver];
  timeControlObserver = 1;
  __weak AVPlayerItem *weakItem = item;
  endObserver = [NSNotificationCenter.defaultCenter addObserverForName:AVPlayerItemDidPlayToEndTimeNotification
                                                                object:item queue:NSOperationQueue.mainQueue usingBlock:
    ^(NSNotification *note) {
      (void)note;
      AVPlayerItem *it = weakItem;
      if (gen != sessionGen || !it || it != item) return;
      s.ended = 1;
      s.playing = 0;
      setBuffering(0);
      updateTime(it.currentTime);
    }];
  failObserver = [NSNotificationCenter.defaultCenter addObserverForName:AVPlayerItemFailedToPlayToEndTimeNotification
                                                                 object:item queue:NSOperationQueue.mainQueue usingBlock:
    ^(NSNotification *note) {
      AVPlayerItem *it = weakItem;
      if (gen != sessionGen || !it || it != item) return;
      NSError *error = note.userInfo[AVPlayerItemFailedToPlayToEndTimeErrorKey];
      handlePlaybackError(error, "Playback failed");
    }];
  __weak AVPlayer *weakPlayer = player;
  periodicObserver = [player addPeriodicTimeObserverForInterval:CMTimeMakeWithSeconds(NV_APPLE_TICK, 600)
                                                          queue:dispatch_get_main_queue()
                                                     usingBlock:^(CMTime time) {
    AVPlayer *p = weakPlayer;
    if (gen != sessionGen || !p || p != player || pendingSeek) return;
    updateTime(time);
    syncPresentationSize();
    s.playing = (p.timeControlStatus == AVPlayerTimeControlStatusPlaying) || (p.rate > 0.0f && !s.paused && !s.buffering);
    if (s.playing) {
      s.played = 1;
      setBuffering(0);
    }
  }];
  // A synchronous initial notification may start playback or tear down this
  // session. Install all other observers first so neither event is lost.
  statusObserver = 1;
  [item addObserver:observerTarget forKeyPath:@"status"
            options:NSKeyValueObservingOptionInitial|NSKeyValueObservingOptionNew
            context:&statusObserver];
}

static void prepareStart(int preserveSession, double seconds, double percent) {
  reopening = preserveSession;
  pendingSeekSeconds = isfinite(seconds) && seconds > 0.0 ? seconds : 0.0;
  pendingSeekPercent = isfinite(percent) && percent > 0.0 && percent < 100.0 ? percent : 0.0;
  pendingSeek = pendingSeekSeconds > 0.0 || pendingSeekPercent > 0.0;
  initialSeekStatus = pendingSeek ? 0 : -1;
}

static int openSource(const char *url, int preserveSession, double seconds, double percent) {
  if (!url || !*url || !video_iniciar()) return 0;
  char savedHeaders[sizeof s.headers];
  snprintf(savedHeaders, sizeof savedHeaders, "%s", s.headers);
  int savedPlayed = preserveSession ? s.played : 0;
  int savedPaused = preserveSession ? s.paused : 0;
  double savedPos = preserveSession ? s.pos : 0.0;
  if (!preserveSession) {
    restoreAudio = -1;
    restoreSubtitle = -1;
    reconnectionActive = pendingReconnection;
    pendingReconnection = 0;
    nv_recon_zerar(&recon);
  }
  sessionGen++;
  clearPlayer();
  memset(&s, 0, sizeof s);
  prepareStart(preserveSession, seconds, percent);
  s.audio = -1;
  s.subtitle = -1;
  s.volume = desiredVolume;
  s.speed = speedRejected ? 100 : desiredSpeed;
  s.played = savedPlayed;
  s.paused = savedPaused;
  s.pos = savedPos;
  snprintf(s.headers, sizeof s.headers, "%s", savedHeaders);
  snprintf(s.url, sizeof s.url, "%s", url);
  NSString *urlStr = [NSString stringWithUTF8String:url];
  NSURL *nsurl = urlStr ? [NSURL URLWithString:urlStr] : nil;
  if (!nsurl) {
    nv_recon_zerar(&recon);
    stateSetError(nil, "Invalid media URL");
    return 0;
  }
  asset = [AVURLAsset URLAssetWithURL:nsurl options:assetOptions()];
  item = [AVPlayerItem playerItemWithAsset:asset];
  player = [AVPlayer playerWithPlayerItem:item];
  player.volume = desiredVolume / 100.0f;
  playerLayer = [AVPlayerLayer playerLayerWithPlayer:player];
  playerLayer.videoGravity = AVLayerVideoGravityResizeAspect;
  playerLayer.hidden = pendingSeek;
  s.active = 1;
  pendingPlay = !s.paused;
  beginObservers(sessionGen);
  syncLayerGeometry();
  return 1;
}

int video_iniciar(void) {
  if (!initialized) {
    initialized = 1;
    runOnMainSync(^{
      observerTarget = [NvAppleObserver new];
#if TARGET_OS_IPHONE
      AVAudioSession *session = [AVAudioSession sharedInstance];
      [session setCategory:AVAudioSessionCategoryPlayback error:nil];
      [session setActive:YES error:nil];
#endif
    });
  }
  return 1;
}
int video_iniciar_auto(void) { return video_iniciar(); }
int video_registro_negado(void) { return 0; }

int video_tocar(const char *url) {
  return openSource(url, 0, 0.0, 0.0);
}

int video_tocar_retomada(const char *url, double seconds, double percent) {
  return openSource(url, 0, seconds, percent);
}

int video_retomada_inicial_estado(void) {
  return s.active && !s.failed ? initialSeekStatus : -1;
}

int video_apple_quadro_pronto(void) {
  return s.active && video_pronto() && !s.failed && !s.ended && !s.resumeUnconfirmed &&
         s.displayReady &&
         !playerLayer.hidden && playerLayer.superlayer == videoContainerLayer &&
         videoContainerLayer.superlayer;
}

void video_bombear(void) {
  if (!s.active) return;
  syncLayerGeometry();
  if (player && s.ready && !s.paused && !pendingPlay && !s.failed && !s.ended) {
    int eff = speedRejected ? 100 : video_taxa_efetiva();
    if (eff != appliedEffectiveRate) applyPlayRate();
  }
  if (reconnectionActive) {
    unsigned now = (unsigned)nv_ticks64();
    if (s.playing && !s.buffering && !s.paused) nv_recon_progresso(&recon, s.pos);
    if (nv_recon_vencida(&recon, now) && s.url[0]) {
      char urlCopy[NV_MEDIA_URL_MAX];
      snprintf(urlCopy, sizeof urlCopy, "%s", s.url);
      if (!openSource(urlCopy, 1, recon.alvo, 0.0)) handlePlaybackError(nil, "Reconnect failed");
      return;
    }
    if (nv_apple_recon_pode_expirar(s.ready, pendingSeek, s.paused, s.buffering) &&
        nv_recon_expirou(&recon, now)) {
      handlePlaybackError(nil, "Reconnect timeout");
      return;
    }
  }
}

void video_parar(void) {
  sessionGen++;
  clearPlayer();
  pendingSeek = 0;
  pendingSeekSeconds = 0.0;
  pendingSeekPercent = 0.0;
  initialSeekStatus = -1;
  pendingPlay = 0;
  pendingReconnection = 0;
  reconnectionActive = 0;
  restoreAudio = -1;
  restoreSubtitle = -1;
  nv_recon_zerar(&recon);
  s.active = 0;
  s.playing = 0;
  s.ready = 0;
  s.paused = 0;
  s.failed = 0;
  s.ended = 0;
  s.audio = -1;
  s.subtitle = -1;
  s.nAudio = 0;
  s.nSubtitle = 0;
  setBuffering(0);
}

void video_pausar(int pause) {
  if (pause) {
    s.paused = 1;
    pendingPlay = 0;
    appliedEffectiveRate = 0;
    setBuffering(0);
    if (player) [player pause];
  } else {
    s.paused = 0;
    if (player && s.ready && !pendingSeek) {
      pendingPlay = 0;
      applyPlayRate();
    } else if (player) {
      pendingPlay = 1;
    }
  }
}

int video_pausa_confirmada(void) { return s.active && s.paused && !s.playing; }

void video_volume(int pct) {
  desiredVolume = nv_apple_clamp_pct(pct);
  s.volume = desiredVolume;
  if (player) player.volume = desiredVolume / 100.0f;
}

void video_buscar(double seconds) {
  if (!isfinite(seconds) || seconds < 0.0) seconds = 0.0;
  pendingSeekSeconds = seconds;
  pendingSeekPercent = 0.0;
  if (!player || !s.ready) {
    setPositionPending(seconds > 0.0);
    initialSeekStatus = pendingSeek ? 0 : -1;
    return;
  }
  if (pendingSeek || s.resumeUnconfirmed) {
    positionForStart(seconds);
    return;
  }
  [player seekToTime:CMTimeMakeWithSeconds(seconds, 600) toleranceBefore:kCMTimeZero toleranceAfter:kCMTimeZero];
}

void video_janela(int x, int y, int w, int h) {
  layerX = x; layerY = y; layerW = w; layerH = h;
  cropX = cropY = cropW = cropH = 0;
  syncLayerGeometry();
}

void video_janela_fonte(int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh) {
  cropX = sx; cropY = sy; cropW = sw; cropH = sh;
  layerX = dx; layerY = dy; layerW = dw; layerH = dh;
  syncLayerGeometry();
}

void video_recorte_reaplicar(void) { syncLayerGeometry(); }

void video_escala_definir(int w, int h) {
  if (w > 0 && h > 0) syncLayerGeometry();
}

const char *video_url_atual(void) { return s.url; }
double video_pos(void) { return s.pos; }
double video_pos_amostra(Uint64 *ticks) { if (ticks) *ticks = s.sample; return s.pos; }
double video_duracao(void) { return s.duration; }
double video_creditos(void) { return 0; }
double video_creditos_nomeado(void) { return 0; }
double video_creditos_ultimo(double dur) { (void)dur; return 0; }
double video_buffer_fim(void) { return s.bufferEnd; }
void video_buffer_test_text(char *out, size_t n) { if (out && n) snprintf(out, n, "Buffer: sistema"); }
unsigned video_bufferando_ms(void) { return nv_apple_bufferando_ms(s.bufferingSince, nv_ticks64()); }
void video_definir_dv(int dv) { (void)dv; }
void video_dv_guard_reiniciar(void) {}
void video_definir_cabecalhos(const char *headers) { snprintf(s.headers, sizeof s.headers, "%s", headers ? headers : ""); }
const char *video_cabecalhos(void) { return s.headers; }
void video_definir_mp4(int mp4) { (void)mp4; }
int video_tocar_trailerio(const char *url, int hls) { (void)hls; return video_tocar(url); }
void video_definir_reconexao(int yes) { pendingReconnection = yes != 0; }

int video_recarregar(void) {
  if (!s.url[0]) return 0;
  // A manual reload can precede the first clock sample of the new source.
  double pos = pendingSeek ? pendingSeekSeconds : s.pos;
  double pct = pendingSeek ? pendingSeekPercent : 0.0;
  char url[NV_MEDIA_URL_MAX];
  snprintf(url, sizeof url, "%s", s.url);
  restoreAudio = s.audio;
  restoreSubtitle = s.subtitle;
  return openSource(url, 1, pos, pct);
}

int video_reconectando(void) { return nv_apple_recon_visivel(&recon, video_pronto()); }
int video_tocando(void) { return s.playing && !s.buffering && !s.failed; }
int video_iniciando(void) { return s.active && (!s.ready || pendingSeek) && !s.failed; }
int video_fonte_tocou(void) { return s.played; }
int video_pronto(void) { return s.ready && !pendingSeek; }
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

void video_escolher_audio(int index) {
  if (!item || !audioGroup || !audioOptions) return;
  if (index < 0 || index >= s.nAudio || (NSUInteger)index >= audioOptions.count) return;
  [item selectMediaOption:audioOptions[(NSUInteger)index] inMediaSelectionGroup:audioGroup];
  s.audio = index;
}

void video_escolher_legenda(int index) {
  if (!item || !subtitleGroup) return;
  if (index < 0) {
    [item selectMediaOption:nil inMediaSelectionGroup:subtitleGroup];
    s.subtitle = -1;
    return;
  }
  if (!subtitleOptions || index >= s.nSubtitle || (NSUInteger)index >= subtitleOptions.count) return;
  [item selectMediaOption:subtitleOptions[(NSUInteger)index] inMediaSelectionGroup:subtitleGroup];
  s.subtitle = index;
}

int video_legenda_nativa(char *dst, int n) { if (dst && n) dst[0] = 0; return 0; }
void video_legenda_externa(const char *url) { snprintf(s.externalSubtitle, sizeof s.externalSubtitle, "%s", url ? url : ""); }
void video_normalizar_url_legenda(const char *url, char *dst, unsigned n) { nv_apple_normalizar_url_legenda(url, dst, n); }
void video_legenda_estilo(const VideoLegendaEstilo *style) { if (style) { s.style = *style; s.haveStyle = 1; } }
int video_tem_atmos(void) { return 0; }
int video_tem_dolby_vision(void) { return 0; }
const char *video_hdr(void) { return "none"; }
int video_largura(void) { return s.width; }
int video_altura(void) { return s.height; }
int video_recorte_fonte(void) { return 1; }
int video_pode_forcar_sdr(void) { return 0; }
void video_forcar_sdr(void) {}
int video_velocidade_suportada(void) { return !speedRejected; }

void video_velocidade(int cent) {
  desiredSpeed = cent > 0 ? cent : 100;
  s.speed = desiredSpeed;
  if (player && s.ready && !s.paused && !pendingPlay && !speedRejected) applyPlayRate();
}

int video_velocidade_atual(void) { return desiredSpeed; }

void video_velocidade_recusada(void) {
  speedRejected = 1;
  desiredSpeed = 100;
  s.speed = 100;
  if (player && s.ready && !s.paused && !pendingPlay && !pendingSeek) {
    player.rate = 1.0f;
    appliedEffectiveRate = 100;
  } else {
    appliedEffectiveRate = 0;
  }
}

int video_velocidade_bloqueada(void) { return 0; }
void video_encerrar(void) { video_parar(); }
void video_dv_fase(VideoDvFase *f) { if (f) memset(f, 0, sizeof *f); }
int video_dv_candidato(const char *url) { (void)url; return 0; }
void video_dv_tela(int on) { (void)on; }
void video_dv_recusar(void) {}
void video_dv_segurar(int on) { (void)on; }
int video_dv_ativo(void) { return 0; }
int video_dv_recuo_consumir(void) { return 0; }
const char *video_webos_hdr_observado(void) { return "none"; }
int video_luna(const char *uri, const char *payload, void (*callback)(const char *, void *), void *context) {
  (void)uri; (void)payload; (void)callback; (void)context; return 0;
}
int video_luna_app(const char *uri, const char *payload, void (*callback)(const char *, void *), void *context) {
  (void)uri; (void)payload; (void)callback; (void)context; return 0;
}
int video_audio_nao_suportado(void) { return 0; }
int video_seek_desistiu(void) { return 0; }
int video_faixa_dts(const VideoFaixa *f) { return nv_apple_faixa_dts(f); }
int video_dts_estado(void) {
  if (!video_pronto() || !video_faixa_dts(video_audio(s.audio))) return VIDEO_DTS_NENHUM;
  return VIDEO_DTS_NATIVO;
}
const char *video_dts_saida(void) { return ""; }
int video_dts_legenda_desenhar(double t, int d, float x, float y, float w, float h, float a) {
  (void)t; (void)d; (void)x; (void)y; (void)w; (void)h; (void)a; return 0;
}
void video_estatisticas(VideoStats *stats) { if (!stats) return; video_stats_vazio(stats); if (s.active) stats->bufferSeg = s.bufferEnd - s.pos; }
void video_informacoes(VideoInfo *info) { if (info) *info = s.info; }
void video_simular_estatisticas(const VideoStats *stats) { (void)stats; }
const char *video_tv_modelo(void) { return "?"; }
int video_simulado_dv_tela(void) { return -1; }
int video_simulado_dv_recusas(void) { return 0; }
void video_simular(const VideoSimulacao *simulation) { (void)simulation; }
const char *const VIDEO_LEG_CORES[VIDEO_LEG_NCORES] = {"white", "yellow", "green", "blue", "red", "black"};
const char *const VIDEO_LEG_CORES_PT[VIDEO_LEG_NCORES] = {"Branco", "Amarelo", "Verde", "Azul", "Vermelho", "Preto"};
