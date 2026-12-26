#include <stdio.h>

static int hookIntercalacao;
static int hookGeracao = 1;
#define NV_AVOFFSET_TEST_HOOK(s, evento) do { \
  if ((evento) == 1 && hookIntercalacao == 1) { hookIntercalacao = 0; nv_avoffset_reset((s), 8); } \
  else if ((evento) == 1 && hookIntercalacao == 2) { hookIntercalacao = 0; nv_avoffset_saida((s), hookGeracao, 2, 0, 0, 0); } \
} while (0)
#include "../src/video_android_avoffset.h"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL linha %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main(void) {
  NvAvOffset s = NV_AVOFFSET_INIT;

  /* Experiment off: even a confirmed PCM output is unavailable. */
  nv_avoffset_reset(&s, 1);
  nv_avoffset_saida(&s, 1, 1, 1, 0, 0);
  CHECK(!nv_avoffset_disponivel(&s, 0, 0));
  nv_avoffset_definir(&s, 0, 150, 5000);
  CHECK(nv_avoffset_obter(&s, 0, 0) == 0);

  /* Unknown output: unavailable, and the new title's zero is still stored. */
  nv_avoffset_definir(&s, 1, 150, 5000);
  nv_avoffset_reset(&s, 1);
  CHECK(!nv_avoffset_disponivel(&s, 1, 0));
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);
  nv_avoffset_definir(&s, 1, 0, 5000);

  /* Confirmed normal PCM: available and reversible. */
  nv_avoffset_saida(&s, 1, 1, 1, 0, 0);
  CHECK(nv_avoffset_disponivel(&s, 1, 0));
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);
  nv_avoffset_definir(&s, 1, 150, 5000);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 150);
  nv_avoffset_saida(&s, 1, 1, 1, 0, 0);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 150);
  nv_avoffset_definir(&s, 1, 0, 5000);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);

  /* Loss into unknown suspends the value; reconfirming PCM brings it back. */
  nv_avoffset_definir(&s, 1, 150, 5000);
  nv_avoffset_reset(&s, 1);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);
  nv_avoffset_saida(&s, 1, 1, 1, 0, 0);
  CHECK(nv_avoffset_disponivel(&s, 1, 0));
  CHECK(nv_avoffset_obter(&s, 1, 0) == 150);

  /* Bitstream/passthrough suspends; the same title back in PCM keeps the choice. */
  nv_avoffset_saida(&s, 1, 2, 0, 0, 0);
  CHECK(!nv_avoffset_disponivel(&s, 1, 0));
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);
  nv_avoffset_saida(&s, 1, 1, 1, 0, 0);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 150);

  /* PCM input with encoded/non-PCM output is not the validated path. */
  nv_avoffset_saida(&s, 1, 1, 0, 0, 0);
  CHECK(!nv_avoffset_disponivel(&s, 1, 0));
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);

  /* Offload suspends even when input and output are PCM. */
  nv_avoffset_saida(&s, 1, 1, 1, 0, 0);
  nv_avoffset_saida(&s, 1, 1, 1, 1, 0);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);

  /* Output tunneling suspends even when input/output are PCM. */
  nv_avoffset_saida(&s, 1, 1, 1, 0, 0);
  nv_avoffset_saida(&s, 1, 1, 1, 0, 1);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);
  nv_avoffset_saida(&s, 1, 1, 1, 0, 0);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 150);

  /* The tunneling setting blocks while it is on. */
  CHECK(nv_avoffset_obter(&s, 1, 1) == 0);
  CHECK(!nv_avoffset_disponivel(&s, 1, 1));
  CHECK(nv_avoffset_obter(&s, 1, 0) == 150);

  /* Clamp in the valid PCM path. */
  nv_avoffset_definir(&s, 1, 9999, 5000);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 5000);
  nv_avoffset_definir(&s, 1, -9999, 5000);
  CHECK(nv_avoffset_obter(&s, 1, 0) == -5000);

  /* A reset from an older player cannot roll back the generation. */
  nv_avoffset_reset(&s, 2);
  nv_avoffset_reset(&s, 1);
  CHECK(nv_avoffset_geracao(nv_avoffset_ler(&s)) == 2);

  /* Release/recreate order: an old generation callback cannot confirm the new output. */
  nv_avoffset_reset(&s, 3);
  nv_avoffset_saida(&s, 3, 1, 1, 0, 0);
  nv_avoffset_definir(&s, 1, 150, 5000);
  nv_avoffset_reset(&s, 4);                      /* release suspends and advances the generation */
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);
  nv_avoffset_saida(&s, 3, 1, 1, 0, 0);          /* stale callback from the old player */
  CHECK(!nv_avoffset_disponivel(&s, 1, 0));
  nv_avoffset_saida(&s, 4, 1, 1, 0, 0);          /* real callback after recreation */
  CHECK(nv_avoffset_disponivel(&s, 1, 0));
  CHECK(nv_avoffset_obter(&s, 1, 0) == 150);     /* same title reconnected: the choice is back */

  /* The user's zero survives a reconnection too. */
  nv_avoffset_definir(&s, 1, 0, 5000);
  nv_avoffset_reset(&s, 5);
  nv_avoffset_saida(&s, 5, 1, 1, 0, 0);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);

  /* New title: the zero arrives with the output still unknown and must stick. */
  nv_avoffset_definir(&s, 1, -200, 5000);
  nv_avoffset_reset(&s, 6);
  nv_avoffset_definir(&s, 1, 0, 5000);
  nv_avoffset_saida(&s, 6, 1, 1, 0, 0);
  CHECK(nv_avoffset_disponivel(&s, 1, 0));
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);

  /* Deterministic race window: the setter read valid PCM, then reset lands before CAS. */
  nv_avoffset_reset(&s, 7);
  nv_avoffset_saida(&s, 7, 1, 1, 0, 0);
  hookIntercalacao = 1;
  nv_avoffset_definir(&s, 1, 150, 5000);
  CHECK(nv_avoffset_geracao(nv_avoffset_ler(&s)) == 8);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);
  nv_avoffset_saida(&s, 8, 1, 1, 0, 0);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 150);     /* the press during the reconnection is not lost */

  /* Deterministic race window: an invalid output transition lands before the setter CAS. */
  nv_avoffset_reset(&s, 9);
  nv_avoffset_saida(&s, 9, 1, 1, 0, 0);
  hookGeracao = 9;
  hookIntercalacao = 2;
  nv_avoffset_definir(&s, 1, 100, 5000);
  CHECK(!nv_avoffset_disponivel(&s, 1, 0));
  CHECK(nv_avoffset_obter(&s, 1, 0) == 0);
  nv_avoffset_saida(&s, 9, 1, 1, 0, 0);
  CHECK(nv_avoffset_obter(&s, 1, 0) == 100);

  puts("android_avoffset_transicoes: PASS");
  return 0;
}
