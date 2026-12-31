#include "canto_raio.h"
#include "../src/paraagora.c"
void t_pa_imagem(GfxRect r, float px) { imagem(NULL, r, px, 1.0f, 220.0f); }
void t_pa_vaga(GfxRect r, float px) { vaga(r, px, 1.0f); }
void t_pa_veu(GfxRect r, float px) { capaSoma = 1.0f; veuVizinha(r, px, 0.0f, 1.0f); }
