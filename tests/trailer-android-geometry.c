/* Exercise the production Android reveal gate with delayed native layout. */
#include "trailer.h"
#include "video.h"
#include <assert.h>
static int applied;
int video_janela_pronta(void) { return applied; }
static Uint32 now = 5000; /* The harness does not link SDL. */
Uint32 SDL_GetTicks(void) { return now; }
#undef __APPLE__
#include "../src/trailer.c"
int main(void) {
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
