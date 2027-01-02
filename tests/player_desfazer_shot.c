// Desfazer a retomada na ilha do player (telas O04), com o player de verdade.
//   bash tests/player_osd_novo_shot.sh <dir> --desfazer
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "central.h"
#include "playinfo.h"
#include "posplay.h"
#include "reacao.h"
static int capturarFolha(const char *nome);
#define NV_SHOT_MENUS
#include "player_osd_novo_shot.c"

static void oferecer(double ponto, double daqui) {
  desfazer.estado = 0; toastAte = 0; quadros(60);
  player_shot_esconder();
  desfazer.estado = 2; desfazer.nao = 1; desfazer.ponto = ponto; desfazer.daqui = daqui;
  desfazer.ate = relogio + 600000u;
  posSeg = (float)ponto;
  quadros(60);
  assert(desfazerNoAr(relogio));
}

static int capturarFolha(const char *nome) {
  (void)nome;
  const char *modo = getenv("VIDRO") && *getenv("VIDRO") == '1' ? "vidro" : "solido";
  char id[64];
  snprintf(itemFixo.titulo, sizeof itemFixo.titulo, "Fallout");
  oferecer(1122, 0);
  snprintf(id, sizeof id, "O04-1-oferta-%s", modo); salvar(id);
  tecla(SDLK_RETURN);
  ultimoInput = 0; player_shot_esconder(); quadros(60);
  snprintf(id, sizeof id, "O04-2-depois-%s", modo); salvar(id);
  oferecer(2470, 1122);
  snprintf(id, sizeof id, "O04-3-outro-aparelho-%s", modo); salvar(id);
  puts("player_desfazer_shot: OK");
  return 0;
}
