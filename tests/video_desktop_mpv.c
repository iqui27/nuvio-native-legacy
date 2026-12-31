#include "video.h"
#include "capmkv.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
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

static SDL_Window *window;
#ifdef NV_MPV_VISUAL
#include "mpv_visual.inc"
#endif
static void frame(void) {
  SDL_PumpEvents();
  video_bombear();
  glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT);
  video_desktop_render(320,180);
#ifdef NV_MPV_VISUAL
  if (observe) actualColor=marker();
#endif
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
static void waitTrack(int audio, int sub) {
  Uint64 until=SDL_GetTicks64()+3000;
  while ((video_audio_atual()!=audio || video_legenda_atual()!=sub) && SDL_GetTicks64()<until) frame();
  assert(video_audio_atual()==audio && video_legenda_atual()==sub);
}
static void waitPosition(double lower, double upper, int paused) {
  Uint64 until = SDL_GetTicks64()+5000;
  while (SDL_GetTicks64() < until && !video_falhou()) {
    if ((paused ? video_pausa_confirmada() : video_tocando()) && video_pos() >= lower) break;
    frame();
  }
  if (video_falhou() || !(paused ? video_pausa_confirmada() : video_tocando()))
    fprintf(stderr, "expected pause=%d at %.2f..%.2f, got pause=%d playing=%d pos=%.3f err=%s\n",
            paused, lower, upper, video_pausa_confirmada(), video_tocando(), video_pos(), video_erro_texto());
  assert(!video_falhou() && (paused ? video_pausa_confirmada() : video_tocando()));
  assert(video_pos() >= lower && video_pos() < upper);
}
int main(int argc, char **argv) {
  assert(argc==3);
  assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,8);
  window=SDL_CreateWindow("mpv smoke",0,0,320,180,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
  assert(window);
  SDL_GLContext context=SDL_GL_CreateContext(window); assert(context);
  assert(video_iniciar());
  video_volume(0);
  video_definir_cabecalhos("Referer: https://example.test/\nX-Example: a,b\n");
  assert(video_tocar(argv[1]));
  assert(!video_mpv_quadro_pronto());
  waitReady();
  waitPosition(0, 2, 0);
  waitFreshFrame();
  video_pausar(1);
  Uint64 until=SDL_GetTicks64()+3000;
  while (!video_pausa_confirmada() && SDL_GetTicks64()<until) frame();
  assert(video_pausa_confirmada());
  video_escolher_audio(1); video_escolher_legenda(0); waitTrack(1,0);
  assert(!strcmp(video_audio(1)->idioma,"por"));
  video_buscar(3);
  assert(!video_mpv_quadro_pronto());
  // Drain the command and timestamp events without rendering. A stale
  // texture must not count even if the new time-pos is already correct.
  until = SDL_GetTicks64()+150;
  while (video_pos()<2.9 && SDL_GetTicks64()<until) {
    video_bombear();
    assert(!video_mpv_quadro_pronto());
    SDL_Delay(2);
  }
  until=SDL_GetTicks64()+3000;
  while (video_pos()<2.9 && SDL_GetTicks64()<until) frame();
  assert(video_pos()>=2.9 && video_pos()<3.3);
  waitFreshFrame();
  // time-pos can precede the paused seek's rendered subtitle frame.
  for (int i=0;i<30;++i) frame();
  Uint64 sample=0; video_pos_amostra(&sample); assert(sample);
  assert(video_duracao()>5.9 && video_fonte_tocou());
  video_janela(0,0,1920,1080);
  glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT);
  PFNGLVERTEXATTRIBPOINTERPROC attrib=(PFNGLVERTEXATTRIBPOINTERPROC)SDL_GL_GetProcAddress("glVertexAttribPointer");
  PFNGLENABLEVERTEXATTRIBARRAYPROC enable=(PFNGLENABLEVERTEXATTRIBARRAYPROC)SDL_GL_GetProcAddress("glEnableVertexAttribArray");
  PFNGLGETVERTEXATTRIBIVPROC get=(PFNGLGETVERTEXATTRIBIVPROC)SDL_GL_GetProcAddress("glGetVertexAttribiv");
  float vertices[8]={0}; attrib(0,2,GL_FLOAT,GL_FALSE,0,vertices); enable(0);
  assert(video_desktop_render(320,180));
  GLint enabled=0,size=0; get(0,GL_VERTEX_ATTRIB_ARRAY_ENABLED,&enabled); get(0,GL_VERTEX_ATTRIB_ARRAY_SIZE,&size);
  assert(enabled && size==2);
  unsigned char top[4],bottom[4];
  glReadPixels(20,160,1,1,GL_RGBA,GL_UNSIGNED_BYTE,top);
  glReadPixels(20,20,1,1,GL_RGBA,GL_UNSIGNED_BYTE,bottom);
  assert(top[0]>150 && top[1]<80); // red top, blue bottom: orientation matters
  assert(bottom[2]>150 && bottom[0]<80);
  unsigned char *withSub=malloc(320*180*4), *withoutSub=malloc(320*180*4);
  assert(withSub && withoutSub);
  glReadPixels(0,0,320,180,GL_RGBA,GL_UNSIGNED_BYTE,withSub);
  video_escolher_legenda(-1); waitTrack(1,-1);
  for (int i=0;i<10;++i) frame();
  glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT); video_desktop_render(320,180);
  glReadPixels(0,0,320,180,GL_RGBA,GL_UNSIGNED_BYTE,withoutSub);
  assert(memcmp(withSub,withoutSub,320*180*4)!=0); // actual ASS/subtitle pixels
  free(withSub); free(withoutSub);
#ifdef NV_MPV_TEST
  // A paused frame is still composited on every UI redraw. At least some
  // draws should reuse the unchanged texture rather than render it twice.
  unsigned before = video_mpv_rendered_frames(), reused = video_mpv_reused_frames();
  for (int i=0; i<8; i++) frame();
  assert(video_mpv_rendered_frames() - before < 8);
  assert(video_mpv_reused_frames() > reused);
#endif
  // Opaque UI must survive; alpha 0.5 green veil composites over red video.
  glClearColor(0,1,0,1); glClear(GL_COLOR_BUFFER_BIT);
  video_desktop_render(320,180);
  glReadPixels(20,160,1,1,GL_RGBA,GL_UNSIGNED_BYTE,top);
  assert(top[0]<5 && top[1]>250);
  glClearColor(0,0.5f,0,0.5f); glClear(GL_COLOR_BUFFER_BIT);
  video_desktop_render(320,180);
  glReadPixels(20,160,1,1,GL_RGBA,GL_UNSIGNED_BYTE,top);
  assert(top[0]>75 && top[0]<160 && top[1]>110 && top[1]<145);
  video_legenda_externa(argv[2]);
  until=SDL_GetTicks64()+3000;
  while (video_n_legenda()!=2 && SDL_GetTicks64()<until) frame();
  assert(video_n_legenda()==2);
  video_janela_fonte(0,0,320,90,0,0,1920,1080);
  glDisable(GL_SCISSOR_TEST);
  glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT);
  glEnable(GL_SCISSOR_TEST); glScissor(0,0,1,1);
  glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
  video_desktop_render(320,180);
  assert(glIsEnabled(GL_SCISSOR_TEST));
  GLboolean mask[4]; glGetBooleanv(GL_COLOR_WRITEMASK,mask);
  assert(!mask[0] && !mask[1] && !mask[2] && !mask[3]);
  glDisable(GL_SCISSOR_TEST); glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
  glReadPixels(20,20,1,1,GL_RGBA,GL_UNSIGNED_BYTE,bottom);
  assert(bottom[0]>150 && bottom[2]<80); // source crop fills destination
  video_velocidade(150); assert(video_velocidade_atual()==150);
  video_buscar(5.7); video_pausar(0);
  until=SDL_GetTicks64()+5000;
  while (!video_terminou() && SDL_GetTicks64()<until) frame();
  assert(video_terminou() && !video_falhou());
  assert(!video_mpv_quadro_pronto());
  video_parar(); assert(!video_ativo() && !*video_url_atual());
  assert(video_tocar("/nonexistent/nuvio-mpv-smoke.mkv"));
  until=SDL_GetTicks64()+5000;
  while (!video_falhou() && SDL_GetTicks64()<until) frame();
  assert(video_falhou() && *video_erro_texto());
  video_parar(); assert(!video_falhou());
  assert(video_tocar(argv[1]));
  waitReady();
  video_parar(); assert(video_tocar(argv[1]));
  waitReady(); // rapid replacement must ignore the previous stop/EOF events
  assert(video_tocar("/nonexistent/nuvio-mpv-replaced.mkv"));
  assert(video_tocar_retomada(argv[1], 3.250, 0));
  assert(!video_mpv_quadro_pronto());
  assert(!video_tocando() && !video_fonte_tocou() && !video_pos());
  waitReady();
  waitPosition(0, 4.25, 0);
  assert(video_pos() >= 3.15); // first playing sample already at the saved point
  waitFreshFrame();
  video_pausar(1);
  waitPosition(3.15, 4.75, 1);
  double saved = video_pos();
  assert(video_recarregar());
  assert(!video_fonte_tocou());
  assert(!video_mpv_quadro_pronto());
  waitReady();
  waitPosition(saved - 0.2, saved + 0.2, 1);
  waitFreshFrame();
#ifdef NV_MPV_TEST
  // Force a command syntax rejection before any I/O. A manual reload can
  // open normally and recover its position using one explicit seek.
  video_mpv_test_invalid_start(1);
  assert(video_recarregar());
  assert(!video_mpv_quadro_pronto());
  waitReady();
  waitPosition(saved - 0.2, saved + 0.2, 1);
  waitFreshFrame();
  video_mpv_test_invalid_start(0);
  // A UI redraw can race the native seek before our next event pump.
  // Never certify the old frame or lose the only new paused frame.
#ifdef NV_MPV_VISUAL
  checkPausedSeeks();
#else
  video_buscar(4.8);
  SDL_Delay(80);
  assert(video_desktop_render(320,180));
  assert(!video_mpv_quadro_pronto());
  waitPosition(4.6, 5.1, 1);
  waitFreshFrame();
#endif
#endif
  // O ponto salvo passa do fim desta fonte: toca do começo, sem travar em EOF.
  assert(video_tocar_retomada(argv[1], 30, 0));
  waitPosition(0, 2, 0);
  assert(video_ativo() && !video_terminou() && video_fonte_tocou());
  assert(video_tocar_retomada(argv[1], 0, 60));
  waitReady();
  waitPosition(0, 2, 0); // no leaked --start; shared player seeks percentages
  assert(video_tocar(argv[1]));
  waitReady();
  waitPosition(0, 2, 0);
#ifdef NV_MPV_TEST
  // A failed seek doesn't make a playable source fail. A successful one clears
  // the refusal, and a missing timestamp doesn't block playback indefinitely.
  video_mpv_test_invalid_seek(1);
  video_buscar(2.5);
  until = SDL_GetTicks64()+1500;
  while (!video_seek_desistiu() && SDL_GetTicks64()<until) frame();
  assert(video_seek_desistiu() && !video_falhou() && video_tocando());
  waitFreshFrame();
#ifdef NV_MPV_VISUAL
  puts("DECLINED playing=1 failed=0 fresh=1 OK");
#endif
  video_mpv_test_invalid_seek(0);
  video_buscar(2.5);
  assert(!video_mpv_quadro_pronto());
  waitPosition(2.4, 3.5, 0);
  waitFreshFrame();
  assert(!video_seek_desistiu());
#ifdef NV_MPV_VISUAL
  puts("RECOVER playing=1 seek=2.5 fresh=1 OK");
#endif
  video_mpv_test_no_clock(1);
  assert(video_tocar_retomada(argv[1], NAN, 0));
  waitReady();
  waitPosition(0, 0.1, 0);
  video_pos_amostra(&sample);
  assert(!sample && video_fonte_tocou());
  video_mpv_test_no_clock(0);
  waitPosition(0.25, 5.9, 0);
#endif
  video_encerrar(); SDL_GL_DeleteContext(context); SDL_DestroyWindow(window); SDL_Quit();
#ifdef NV_MPV_VISUAL
  puts(failures ? "mpv visual FAIL" : "mpv visual OK");
  return failures ? 1 : 0;
#else
  puts("mpv smoke: states, GL pixels/orientation/alpha/crop, audio/subtitles, seek, resume/reload, EOF/error OK");
  return 0;
#endif
}
