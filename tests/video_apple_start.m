// Exercise the backend's actual observers and seek completions without a
// window, a media server, or a particular decoder being available on CI.
#import "../src/video_apple.m"
#include <assert.h>

static int effectiveRate = 125;
int video_taxa_efetiva(void) { return effectiveRate; }

@interface TestPlayback : NSObject
@property AVPlayerItemStatus status;
@property AVPlayerTimeControlStatus timeControlStatus;
@property CMTime currentTime, duration, target;
@property CGSize presentationSize;
@property float rate;
@property int seeks;
@property(copy) void (^done)(BOOL);
@property(copy) void (^tick)(CMTime);
@end

@implementation TestPlayback
- (void)seekToTime:(CMTime)t toleranceBefore:(CMTime)before toleranceAfter:(CMTime)after
   completionHandler:(void (^)(BOOL))done {
  assert(CMTimeCompare(before, kCMTimeZero) == 0 && CMTimeCompare(after, kCMTimeZero) == 0);
  if (self.done) self.done(NO); // AVPlayer interrupts the previous request.
  self.seeks++;
  self.target = t;
  self.done = done;
}
- (void)pause { self.rate = 0; }
- (id)addPeriodicTimeObserverForInterval:(CMTime)interval queue:(dispatch_queue_t)queue
                              usingBlock:(void (^)(CMTime))tick {
  (void)interval;
  (void)queue;
  self.tick = tick;
  return @1;
}
- (void)removeTimeObserver:(id)token { (void)token; self.tick = nil; }
@end

@interface TestLayer : CALayer
@property(getter=isReadyForDisplay) BOOL readyForDisplay;
@property(strong) id player;
@end
@implementation TestLayer
@end

static CALayer *host;
static TestPlayback *prepare(int reopen, double seconds, double percent) {
  video_parar();
  memset(&s, 0, sizeof s);
  prepareStart(reopen, seconds, percent);
  TestPlayback *p = [TestPlayback new];
  p.currentTime = kCMTimeZero;
  p.duration = CMTimeMake(900, 1);
  player = (AVPlayer *)(id)p;
  item = (AVPlayerItem *)(id)p;
  playerLayer = (AVPlayerLayer *)(id)[TestLayer layer];
  playerLayer.hidden = pendingSeek;
  videoContainerLayer = [CALayer layer];
  [videoContainerLayer addSublayer:playerLayer];
  [host addSublayer:videoContainerLayer];
  s.active = pendingPlay = 1;
  beginObservers(sessionGen);
  return p;
}

// Optional real AVFoundation exercise. Attach to an offscreen layer so this
// remains a command line test and does not open a window on the host.
static void waitForPlayback(BOOL (^done)(void)) {
  uint64_t start = nv_ticks64();
  [host addSublayer:videoContainerLayer];
  while (!done() && !video_falhou() && nv_ticks64() - start < 8000) {
    [NSRunLoop.mainRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.015]];
    video_bombear();
  }
  if (video_falhou() || !done()) {
    NSLog(@"AVPlayer ready=%d position=%.3f seek=%d frame=%d error=%@",
          video_pronto(), video_pos(), video_retomada_inicial_estado(),
          video_apple_quadro_pronto(), item.error);
    exit(1);
  }
}

static void testLocalPlayback(const char *path) {
  NSURL *url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
  effectiveRate = 100;
  assert(video_tocar(url.absoluteString.UTF8String));
  waitForPlayback(^{ return (BOOL)(video_tocando() && video_apple_quadro_pronto()); });
  assert(video_retomada_inicial_estado() == -1);

  assert(video_tocar_retomada(url.absoluteString.UTF8String, 3.25, 0));
  video_pausar(1);
  assert(video_recarregar()); // Before the first sample, keep the requested scene.
  BOOL (^positioned)(void) = ^{
    return (BOOL)(video_retomada_inicial_estado() == 1 && video_pausa_confirmada() &&
                  video_apple_quadro_pronto());
  };
  waitForPlayback(positioned);
  assert(fabs(video_pos() - 3.25) < 0.05 && player.rate == 0);
  assert(video_recarregar());
  waitForPlayback(positioned);
  assert(fabs(video_pos() - 3.25) < 0.05 && player.rate == 0);
  video_pausar(0);
  waitForPlayback(^{ return (BOOL)(video_tocando() && video_pos() > 3.50); });
  video_parar();
  puts("video_apple_start (AVPlayer local): ok");
}

int main(int argc, char **argv) {
  @autoreleasepool {
    video_iniciar();
    host = [CALayer layer];
    if (argc == 2) {
      testLocalPlayback(argv[1]);
      return 0;
    }
    TestPlayback *p = prepare(0, 0, 0);
    video_definir_cabecalhos("User-Agent: Nuvio\r\n");
    NSDictionary *options = assetOptions();
    assert(!options[AVURLAssetPreferPreciseDurationAndTimingKey]);
    assert([options[@"AVURLAssetHTTPHeaderFieldsKey"][@"User-Agent"] isEqual:@"Nuvio"]);
    p.status = AVPlayerItemStatusReadyToPlay;
    p.timeControlStatus = AVPlayerTimeControlStatusPlaying;
    assert(video_pronto() && video_tocando() && p.rate == 1.25f && !p.seeks);
    assert(!video_apple_quadro_pronto());  // Audio and ready are not a video frame.
    TestLayer *old = (TestLayer *)(id)playerLayer;
    old.readyForDisplay = YES;
    assert(video_apple_quadro_pronto() && video_pos() == 0);
    [videoContainerLayer removeFromSuperlayer];
    assert(!video_apple_quadro_pronto());

    p = prepare(0, 0, 25);
    assert([assetOptions()[AVURLAssetPreferPreciseDurationAndTimingKey] boolValue]);
    p.status = AVPlayerItemStatusReadyToPlay;
    p.status = AVPlayerItemStatusReadyToPlay;
    assert(p.seeks == 1 && CMTimeGetSeconds(p.target) == 225);
    assert(!p.rate && video_iniciando() && !video_pronto());
    assert(video_retomada_inicial_estado() == 0 && playerLayer.hidden);
    p.tick(CMTimeMake(10, 1));
    handleKVO(old, &displayObserver);
    assert(!s.displayReady && video_pos() == 0);
    ((TestLayer *)(id)playerLayer).readyForDisplay = YES;
    assert(!video_apple_quadro_pronto());
    video_pausar(1);
    p.currentTime = p.target;
    p.done(YES);
    assert(video_retomada_inicial_estado() == 1 && video_pos() == 225);
    assert(!p.rate && video_pausa_confirmada() && video_apple_quadro_pronto());
    video_pausar(0);
    assert(p.rate == 1.25f && p.seeks == 1);

    p = prepare(0, 150, 0);
    p.status = AVPlayerItemStatusReadyToPlay;
    video_buscar(480);
    video_pausar(0);
    assert(!p.rate && video_retomada_inicial_estado() == 0 && p.seeks == 2);
    p.currentTime = p.target;
    p.done(YES);
    assert(p.rate == 1.25f && video_pos() == 480);

    p = prepare(0, 150, 0);
    p.status = AVPlayerItemStatusReadyToPlay;
    void (^stale)(BOOL) = p.done;
    p = prepare(1, 30, 0);
    s.pos = 30;
    p.status = AVPlayerItemStatusReadyToPlay;
    p.tick(kCMTimeZero);
    stale(NO);
    assert(!p.rate && video_pos() == 30 && video_retomada_inicial_estado() == 0);
    p.done(YES);  // Still at zero. A reconnect must not restart the title.
    assert(!p.rate && video_falhou());

    // A declined native resume leaves playback usable, but the frame at zero
    // cannot certify the fallback while the exact seek is still outstanding.
    p = prepare(0, 150, 0);
    p.status = AVPlayerItemStatusReadyToPlay;
    ((TestLayer *)(id)playerLayer).readyForDisplay = YES;
    p.done(NO);
    assert(video_retomada_inicial_estado() == -1 && video_pronto() && p.rate == 1.25f);
    assert(!video_apple_quadro_pronto() && !playerLayer.hidden);
    video_buscar(150);
    p.tick(CMTimeMake(1, 1));
    assert(p.seeks == 2 && video_tocando() && !video_apple_quadro_pronto());
    p.currentTime = p.target;
    p.done(YES);
    assert(video_apple_quadro_pronto() && p.rate == 1.25f); // no new display KVO

    // The resume dialog can pause the fallback. A failed landing must not
    // turn progress on the wrong scene into a confirmed frame after unpausing.
    p = prepare(0, 0, 25);
    p.status = AVPlayerItemStatusReadyToPlay;
    ((TestLayer *)(id)playerLayer).readyForDisplay = YES;
    p.done(YES); // player is still at zero
    video_buscar(225);
    video_pausar(1);
    p.done(NO);
    assert(video_pausa_confirmada() && !p.rate && !video_apple_quadro_pronto());
    video_pausar(0);
    p.tick(CMTimeMake(2, 1));
    assert(video_tocando() && !video_falhou() && !video_apple_quadro_pronto());
    video_buscar(225);
    p.done(YES); // a positive callback away from the target is insufficient
    assert(!video_apple_quadro_pronto());
    video_buscar(0); // explicit Start over, with its own successful landing
    p.currentTime = p.target;
    p.done(YES);
    assert(video_apple_quadro_pronto());

    p = prepare(0, 150, 0);
    p.status = AVPlayerItemStatusReadyToPlay;
    p.done(NO);
    video_buscar(150);
    void (^oldRetry)(BOOL) = p.done;
    p = prepare(0, 150, 0);
    p.status = AVPlayerItemStatusReadyToPlay;
    ((TestLayer *)(id)playerLayer).readyForDisplay = YES;
    p.done(NO);
    p.currentTime = p.target;
    oldRetry(YES); // same target, different item
    assert(!video_apple_quadro_pronto());

    p = prepare(0, 0, 0);
    p.duration = kCMTimeIndefinite;
    p.status = AVPlayerItemStatusReadyToPlay;
    ((TestLayer *)(id)playerLayer).readyForDisplay = YES;
    assert(!p.seeks && p.rate == 1.25f && video_apple_quadro_pronto());

    p = prepare(0, 0, 25);
    p.duration = kCMTimeIndefinite;
    p.status = AVPlayerItemStatusReadyToPlay;
    assert(video_retomada_inicial_estado() == -1 && !p.seeks && p.rate == 1.25f);
    p = prepare(0, 150, 0);
    p.status = AVPlayerItemStatusReadyToPlay;
    video_parar();
    p.done(YES);
    assert(!video_ativo() && !p.rate && !p.tick && !video_apple_quadro_pronto());
    puts("video_apple_start: ok");
  }
  return 0;
}
