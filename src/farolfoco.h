// O foco dos botoes e linhas do Sense, guardado pelo rotulo (ver focovivo.h): o
// chamador so sabe quem esta focado agora. Os dois desenhos prontos (repouso e foco)
// se cruzam no lugar; nenhum texto e refeito por quadro.
#ifndef NV_FAROLFOCO_H
#define NV_FAROLFOCO_H
#include "focovivo.h"

static inline float farol_foco(const char *rotulo, int focado) {
  static char dono;
  unsigned h = 2166136261u;
  for (; rotulo && *rotulo; rotulo++) h = (h ^ (unsigned char)*rotulo) * 16777619u;
  return foco_vivo(&dono, (int)(h & 0x7fffffffu), focado);
}
// Opacidade do desenho de repouso debaixo do de foco.
static inline float farol_repouso(float f) { return 1.0f - f * f; }
#endif
