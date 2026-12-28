// O painel de pausa de verdade com comentarios fixos (sem rede), para player_osd_novo_shot.
#include "../src/pausacom.h"
#include <string.h>
#include <stdio.h>
static int nFix(void) { return 3; }
static int obterFix(int i, PcComentario *o) {
  static const char *T[] = { "The waffle party line had me rewinding twice. Best episode of the season so far, and the ending lands.", "Irving and Burt say more with one look than most shows manage in a whole season.", "Ricken's book finding its way to the severed floor is the funniest thing here, and the saddest." };
  static const char *A[] = { "marcus.l", "optics.dept", "helena.w" };
  if (i < 0 || i > 2) return 0;
  memset(o, 0, sizeof *o);
  snprintf(o->texto, sizeof o->texto, "%s", T[i]); snprintf(o->autor, sizeof o->autor, "%s", A[i]);
  o->nota = 10 - i; o->curtidas = 214 - i * 30;
  return 1;
}
#define pausacom_n nFix
#define pausacom_obter obterFix
#include "../src/pausao.c"
