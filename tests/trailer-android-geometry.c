/* Exercise the production Android reveal gate with delayed native layout. */
#include "trailer.h"
#include "video.h"
#include <assert.h>
static int applied;
int video_janela_pronta(void) { return applied; }
static Uint32 now = 5000; /* The harness does not link SDL. */
Uint32 SDL_GetTicks(void) { return now; }
/* The window the core sends before the first frame, and the measured video. */
static int vw, vh, env[4], nEnv;
static float zoom = 1.34f;
int video_largura(void) { return vw; }
int video_altura(void) { return vh; }
float ajustes_trailer_zoom(void) { return zoom; }
#include "../src/janela_recorte.h"
void video_janela_prevista(int qw, int qh, int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh) {
  NvJanela j = nv_janela_recorte(qw, qh, sx, sy, sw, sh, dx, dy, dw, dh);
  env[0] = j.x; env[1] = j.y; env[2] = j.w; env[3] = j.h; nEnv++;
}
#undef __APPLE__
#include "../src/trailer.c"
/* Does the window sent at opening still serve once the video says its size? */
static int serve(int w, int h, GfxRect r) {
  int sx, sy, sw, sh;
  trailer_recorte(w, h, zoom, r.w, r.h, &sx, &sy, &sw, &sh);
  return nv_janela_serve((NvJanela){ env[0], env[1], env[2], env[3] },
                         nv_janela_recorte(w, h, sx, sy, sw, sh, (int)r.x, (int)r.y, (int)r.w, (int)r.h));
}
static void janelaNasceFinal(void) {
  const GfxRect tela = { 0, 0, 1920, 1080 }, cartao = { 212, 540, 640, 360 }, faixa = { 0, 0, 1920, 528 };
  const float zooms[] = { 1.34f, 1.15f, 1.55f, 1.0f };
  char nome[] = "/tmp/nuvio-trailer-XXXXXX", url[64];
  FILE *f;
  preverQuadro("https://imdb-video.media-imdb.com/a.mp4");
  zoom = 1.34f; vw = vh = 0; janelaDoTrailer(tela);
  assert(nEnv == 1 && env[0] == -326 && env[1] == -185 && env[2] == 2576 && env[3] == 1451);  /* TCL log, 23/12 */
  for (int z = 0; z < 4; z++) {
    zoom = zooms[z];
    const GfxRect r[] = { tela, cartao, faixa };
    for (int i = 0; i < 3; i++) {
      vw = vh = 0; janelaDoTrailer(r[i]);
      assert(serve(640, 360, r[i]) && serve(1280, 720, r[i]) && serve(1920, 1080, r[i]) && serve(3840, 2160, r[i]));
    }
  }
  zoom = 1.34f; janelaDoTrailer(tela);
  assert(!serve(1920, 804, tela) && !serve(640, 480, tela));   /* another shape: corrected later */
  /* Apple: the one-variant list on disk says the real frame. */
  int fd = mkstemp(nome); assert(fd >= 0); f = fdopen(fd, "w");
  fputs("#EXTM3U\n#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"a\"\n"
        "#EXT-X-STREAM-INF:BANDWIDTH=9,RESOLUTION=1920x804,CODECS=\"avc1\"\nhttps://x/v.m3u8\n", f);
  fclose(f);
  snprintf(url, sizeof url, "file://%s", nome);
  preverQuadro(url); vw = vh = 0; janelaDoTrailer(tela);
  assert(serve(1920, 804, tela) && serve(1280, 536, tela) && !serve(1920, 1080, tela));
  remove(nome);
  preverQuadro(url);                                  /* list gone: back to 16:9 */
  assert(previstoW == 1280 && previstoH == 720);
  /* Moving a trailer already measured uses the real size, not the guess. */
  vw = 1920; vh = 804; janelaDoTrailer(cartao);
  assert(serve(1920, 804, cartao));
  vw = vh = 0;
}
int main(void) {
  janelaNasceFinal();
  trailer_no_cartao(1);
  assert(!trailer_mostra_video());
  applied = 1;
  assert(trailer_mostra_video());
  applied = 0; /* A second move invalidates the previous layout. */
  assert(!trailer_mostra_video());
  trailer_no_cartao(0);
  assert(trailer_mostra_video()); /* Nothing open: nothing to hide. */
  /* Hero/detail: hidden until the cropped window has settled for a moment. */
  aberto = 1; nativoResetar();
  applied = 1;
  assert(!trailer_mostra_video()); /* The crop was not requested yet. */
  recortePendente = 0; applied = 0;
  assert(!trailer_mostra_video()); /* The surface is being recreated. */
  applied = 1;
  assert(!trailer_mostra_video());
  now += NV_TRAILER_ASSENTA_MS + 20;
  assert(trailer_mostra_video());
  applied = 0; recortePendente = 1; /* A later change does not hide it again. */
  assert(trailer_mostra_video());
  nativoResetar(); applied = 0;    /* The next source waits again... */
  assert(!trailer_mostra_video());
  tocandoDesde = now; now += NV_TRAILER_JANELA_PRAZO_MS;
  assert(trailer_mostra_video());  /* ...but never for longer than the limit. */
  puts("ok Android card and hero wait for native layout");
  return 0;
}
