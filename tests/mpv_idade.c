#include "video.h"
#include "capmkv.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
// O ensaio usa o mpv real. A ficha que recebe seus capítulos fica fora dele.
void capmkv_aplicar(const MkvCap *caps, int n) { assert(caps && n > 0 && n <= MKV_MAX_CAPS); }
void capmkv_zerar(void) {}
void liveturbo_vivo(void) {}   // o turbo da TV ao vivo fica fora deste teste
#ifdef NV_MPV_TEST
unsigned video_mpv_rendered_frames(void);
unsigned video_mpv_reused_frames(void);
void video_mpv_test_no_clock(int value);
void video_mpv_test_invalid_seek(int value);
void video_mpv_test_invalid_start(int value);
#endif

void tick_set(Uint32 tick);
static SDL_Window *window;
static void frame(void) {
  SDL_PumpEvents();
  video_bombear();
  glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT);
  video_desktop_render(320,180);
  SDL_GL_SwapWindow(window); video_desktop_swap();
  SDL_Delay(10);
}
static void waitReady(void) {
  Uint64 until=SDL_GetTicks64()+10000;
  while ((!video_pronto() || video_n_audio()!=2 || video_largura()!=320) && SDL_GetTicks64()<until) frame();
  if (video_falhou()) fprintf(stderr,"%s\n",video_erro_texto());
  assert(video_pronto() && !video_falhou());
  assert(video_n_audio()==2 && video_n_legenda()>=1);
  assert(video_largura()==320 && video_altura()==180);
}
static void waitFreshFrame(void) {
  Uint64 until = SDL_GetTicks64()+3000;
  while (!video_mpv_quadro_pronto() && !video_falhou() && SDL_GetTicks64()<until) frame();
  assert(video_mpv_quadro_pronto());
}
// Read the video's upper left marker while the UI is transparent.
// A red marker is the old scene. Only the scene after 4.5 s has a white one.
static int drawMarker(void) {
  unsigned char rgba[4]={0};
  glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT);
  int rendered=video_desktop_render(320,180);
  glReadPixels(80,145,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
  SDL_GL_SwapWindow(window); video_desktop_swap();
  if (!rendered) return -1;
  if (rgba[1]>180 && rgba[0]<75 && rgba[2]<75) return 2;
  if (rgba[0]<150) return -1;
  if (rgba[1]>180 && rgba[2]>180) return 1;
  if (rgba[1]<75 && rgba[2]<75) return 0;
  return -1;
}
static int pollMarker(void) {
  SDL_PumpEvents();
  video_bombear();
  int marker=drawMarker();
  SDL_Delay(10);
  return marker;
}
int main(int argc,char **argv) {
  assert(argc==4);
  assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,8);
  window=SDL_CreateWindow("mpv delay",0,0,320,180,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
  assert(window && (SDL_GetWindowFlags(window)&SDL_WINDOW_HIDDEN));
  SDL_GLContext context=SDL_GL_CreateContext(window); assert(context);
  assert(video_iniciar());
  video_volume(0);
  const struct { Uint32 tick, age; } samples[] = {
    {0,0}, {0,1499}, {0,1500},
    {1000,0}, {1000,1}, {1000,1499}, {1000,1500},
    {1001,0}, {1001,1499}, {1001,1500},
    {UINT32_MAX-1,0}, {UINT32_MAX-1,2}, {UINT32_MAX,0}, {UINT32_MAX,1},
    {UINT32_MAX-1498,1499}, {UINT32_MAX-1499,1500}
  };
  int failures=0;
  for (size_t i=0;i<sizeof samples/sizeof samples[0];i++) {
    Uint32 start=samples[i].tick, age=samples[i].age;
    tick_set(start);
    assert(video_tocar_retomada(argv[1],3.250,0));
    assert(!video_mpv_quadro_pronto());
    waitReady();
    waitFreshFrame();
    video_pausar(1);
    video_janela(0,0,1920,1080);
    Uint64 until=SDL_GetTicks64()+3000;
    int marker;
    do { marker=pollMarker(); } while ((!video_pausa_confirmada() || marker!=0) && SDL_GetTicks64()<until);
    assert(video_pausa_confirmada() && marker==0 && video_mpv_quadro_pronto());
    video_parar();
    tick_set(start+age);
    int held=video_quadro_guardado(), expected=age<1500;
    video_quadro_congelar();
    int pixel=drawMarker();
    int ok=!video_mpv_quadro_pronto() && held==expected && pixel==(expected?0:-1);
    // A successful frozen composition renews the window, just like before.
    tick_set(start+age+1499);
    int renewed=video_quadro_guardado();
    tick_set(start+age+1500);
    int expired=!video_quadro_guardado();
    ok=ok && renewed==expected && expired;
    printf("TICK=%u age=%u held=%d pixel=%d signal=%d renewed=%d expires=%d %s\n",
           start,age,held,pixel,video_mpv_quadro_pronto(),renewed,expired,ok?"PASS":"FAIL");
    fflush(stdout);
    if (!ok) failures++;
  }
  // End with a genuinely live texture, then destroy and recreate the renderer.
  tick_set(2000);
  assert(video_tocar_retomada(argv[1],3.250,0));
  waitReady();
  waitFreshFrame();
  assert(pollMarker()==0);
  tick_set(2001);
  assert(video_quadro_guardado());
  video_parar();
  video_quadro_congelar();
  video_encerrar();
  assert(!video_quadro_guardado() && !video_mpv_quadro_pronto());
  assert(video_iniciar());
  assert(!video_quadro_guardado() && !video_mpv_quadro_pronto());
  assert(drawMarker()==-1);
  assert(video_tocar(argv[3]));
  Uint64 until=SDL_GetTicks64()+4000;
  int green;
  do {
    green=pollMarker();
    assert(!video_mpv_quadro_pronto() || green==2);
  } while (!video_mpv_quadro_pronto() && SDL_GetTicks64()<until);
  assert(green==2 && video_mpv_quadro_pronto() && !video_falhou());
  puts("CLEANUP stale=0 nextPixel=2 nextSignal=1 PASS");
  video_encerrar(); SDL_GL_DeleteContext(context); SDL_DestroyWindow(window); SDL_Quit();
  return failures ? 1 : 0;
}
