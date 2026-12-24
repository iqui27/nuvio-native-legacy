// O foco acende e apaga no lugar: sem salto, sem viagem, um passo por quadro.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "focovivo.h"
static int lista, outra;
static float f[40];
static void quadro(const void *d, int n, int foco) { anim_quadro_id += 2; for (int i = 0; i < n; i++) f[i] = foco_vivo(d, i, i == foco); }
int main(void) {
  anim_dt_quadro = 1.0f / 60.0f; anim_quadro_id = 100;
  quadro(&lista, 8, 2);
  assert(f[2] == 1.0f && f[3] == 0.0f);                       // abre assentada
  float maior = 0, antes = 0;
  for (int q = 0; q < 40; q++) {
    float v0 = f[2], n0 = f[3];
    quadro(&lista, 8, 3);
    assert(f[3] >= n0 && f[2] <= v0);                         // so acende um, so apaga o outro
    assert(fabsf(foco_vivo(&lista, 3, 1) - f[3]) < 1e-6f);    // segunda chamada nao anda
    if (f[3] - antes > maior) maior = f[3] - antes;
    antes = f[3];
  }
  assert(f[3] == 1.0f && f[2] == 0.0f && maior < 0.36f);
  for (int q = 0; q < 3; q++) quadro(&lista, 20, 15);          // linha nova entra pela rolagem
  assert(f[15] > 0.3f && f[15] < 1.0f);
  quadro(&outra, 8, 3); assert(f[3] == 1.0f);                  // donos nao se misturam
  anim_quadro_id += 200; quadro(&lista, 8, 5); assert(f[5] == 1.0f && f[3] == 0.0f);   // reabriu
  anim_politica_reduzida = 1; quadro(&lista, 8, 1); assert(f[1] == 1.0f && f[5] == 0.0f);
  anim_politica_reduzida = 0;
  static int muitas[64];
  for (int q = 0; q < 200; q++) { anim_quadro_id += 2; for (int d = 0; d < 12; d++) for (int i = 0; i < 30; i++) { float v = foco_vivo(&muitas[d], i, i == (q / 20) % 30); assert(v >= 0 && v <= 1); if (q % 20 == 19) assert(fabsf(v - (i == (q / 20) % 30)) < 0.01f); } }
  puts("focovivo: ok");
  return 0;
}
