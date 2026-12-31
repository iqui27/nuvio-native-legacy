// Only used by mpv_visual.sh. The ordinary desktop smoke keeps its own
// 80 ms seek, checks and output.
static void frame(void);
static void waitPosition(double lower, double upper, int paused);
static void waitFreshFrame(void);
static int failures;
void observe_draws(int fail);
int observed_present(void);
int observed_failure(void);
static int marker(void) {
  // Marker applies both to the full view and the retained top-half crop.
  unsigned char c[4]={0};
  glReadPixels(80,145,1,1,GL_RGBA,GL_UNSIGNED_BYTE,c);
  if (c[0]>150 && c[1]<80 && c[2]<80) return 0;
  if (c[0]>180 && c[1]>180 && c[2]>180) return 1;
  return -1;
}
static int observe, actualColor;
static int colorNow(void) {
  glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT);
  if(!video_desktop_render(320,180)) return -1;
  return marker();
}

static void checkPausedSeeks(void) {
  Uint64 until;
  const unsigned delays[] = {80, 300, 500};
  for (int i=0; i<3; ++i) {
    if (i) {
      video_buscar(3.25);
      until = SDL_GetTicks64()+3000;
      while (video_pos()>3.5 && SDL_GetTicks64()<until) frame();
      waitPosition(3.0, 3.5, 1);
      waitFreshFrame();
    }
    int prior=colorNow();
    assert(prior==0 && video_pausa_confirmada() && video_mpv_quadro_pronto());
    assert(video_pos()>3.0 && video_pos()<4.5);
    int inject=delays[i]==500 && getenv("NV_FAIL_REPAINT")!=NULL;
    observe_draws(inject);
    Uint64 begin=SDL_GetTicks64();
    video_buscar(4.8);
    unsigned draws = video_mpv_rendered_frames();
    SDL_Delay(delays[i]);
    int elapsed=(int)(SDL_GetTicks64()-begin);
    int pre=colorNow();
    unsigned consumed=video_mpv_rendered_frames()-draws;
    int early=video_mpv_quadro_pronto();
    int firstWhite=pre==1?(int)(SDL_GetTicks64()-begin):-1;
    int firstReady=early?(int)(SDL_GetTicks64()-begin):-1;
    int stale=early && pre!=1;
    until = SDL_GetTicks64()+(delays[i]==500?650:3000);
    actualColor=pre;
    observe=1;
    do {
      frame();
      int t=(int)(SDL_GetTicks64()-begin);
      if (actualColor==1 && firstWhite<0) firstWhite=t;
      if (video_mpv_quadro_pronto()) {
        if (actualColor!=1 || !observed_present()) stale=1;
        if (firstReady<0) firstReady=t;
        if (actualColor==1 && video_pausa_confirmada() && video_pos()>=4.6 && video_pos()<5.1) break;
      }
    } while (!video_falhou() && SDL_GetTicks64()<until);
    observe=0;
    int marked=video_mpv_quadro_pronto(), present=observed_present();
    int expected=inject?0:1;
    int ok=prior==0 && !early && !stale && pre==0 && !consumed &&
           !video_falhou() && video_pausa_confirmada() && actualColor==expected &&
           video_pos()>=4.6 && video_pos()<5.1 &&
           observed_failure()==inject && marked==(present>0) &&
           (expected ? firstWhite>=0 : firstWhite<0);
    if (marked) ok=ok && firstReady>=firstWhite;
    else ok=ok && firstReady<0 && delays[i]==500;
    printf("LAG=%u elapsed=%d pre=%d drawPre=%u early=%d stale=%d firstWhite=%d firstReady=%d pixel=%d pos=%.3f paused=%d draws=%u PRESENT=%d injected=%d %s\n",
           delays[i],elapsed,pre,consumed,early,stale,firstWhite,firstReady,actualColor,
           video_pos(),video_pausa_confirmada(),video_mpv_rendered_frames()-draws,present,observed_failure(),ok?"PASS":"FAIL");
    fflush(stdout);
    if (delays[i]==500) {
      double held=video_pos();
      int premature=0;
      observe_draws(0);
      observe=1;
      video_pausar(0);
      until=SDL_GetTicks64()+1500;
      do {
        frame();
        if (!marked && video_mpv_quadro_pronto() && (!observed_present() || actualColor!=1)) premature=1;
        if (video_tocando() && video_pos()>held+0.08 && observed_present() && actualColor==1 && video_mpv_quadro_pronto()) break;
      } while (SDL_GetTicks64()<until && !video_falhou() && !video_terminou());
      observe=0;
      int resumed=!premature && !video_falhou() && video_tocando() && video_pos()>held+0.08 &&
                  actualColor==1 && observed_present() && video_mpv_quadro_pronto();
      printf("UNPAUSE pos=%.3f pixel=%d ready=%d PRESENT=%d premature=%d %s\n",
             video_pos(),actualColor,video_mpv_quadro_pronto(),observed_present(),premature,resumed?"PASS":"FAIL");
      fflush(stdout);
      if (!resumed) failures++;
    }
    if (!ok) failures++;
  }
}
