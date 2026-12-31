// D1, D11 e D12: o foco, o ano do cartaz e o degrau de texto da TV pequena.
// Uso: tests/decisoes_tamanho.sh
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "focoprof.h"
#include "movfoco.h"
#include "encaixe.h"
#include "text.h"
#include "uisizing.h"

#define PERTO(a, b) assert(fabsf((a) - (b)) < 0.001f)

int main(void) {
  // D12: funcao pura. 43" a 2,5 m da 13,6' para 20 px; 55" da 17,4'.
  PERTO(ui_size_recomendada(55, 2.5f), 1.0f);
  PERTO(ui_size_recomendada(65, 2.5f), 1.0f);
  PERTO(ui_size_recomendada(50, 2.5f), 1.15f);
  PERTO(ui_size_recomendada(43, 2.5f), 1.3f);
  PERTO(ui_size_recomendada(43, 2.0f), 1.0f);
  PERTO(ui_size_recomendada(55, 3.0f), 1.15f);
  PERTO(ui_size_recomendada(0, 2.5f), 1.0f);
  PERTO(ui_size_recomendada(43, NAN), 1.0f);
  // D12: o degrau. Corpo sempre inteiro, nunca menor, na mesma ordem, e titulo grande parado.
  { float antes = 0;
    for (int c = 9; c <= 120; c++) {
      float a = ui_size_degrau((float)c, 1.15f), b = ui_size_degrau((float)c, 1.3f);
      PERTO(ui_size_degrau((float)c, 1.0f), (float)c);
      PERTO(a, floorf(a)); PERTO(b, floorf(b));
      assert(a >= c && b >= a && a >= antes);
      antes = a;
    } }
  PERTO(ui_size_degrau(20, 1.15f), 23.0f);
  PERTO(ui_size_degrau(24, 1.15f), 28.0f);
  PERTO(ui_size_degrau(13, 1.15f), 13.0f);
  PERTO(ui_size_degrau(96, 1.15f), 96.0f);
  PERTO(ui_size_degrau(20, NAN), 20.0f);
  // Encaixe: borda inteira no alvo, vizinhos encostados, fio de espessura constante.
  { static const float E[] = { 1.0f, 1366.0f / 1920.0f, 2.0f };
    for (int k = 0; k < 3; k++) for (int i = 0; i < 400; i++) {
      float x = i * 1.15f * 3.7f, w = 212 * 1.15f, sx, sw, vx, vw;
      gfx_encaixar_borda(x, w, E[k], &sx, &sw);
      gfx_encaixar_borda(x + w, w, E[k], &vx, &vw);
      assert(fabsf(sx * E[k] - roundf(sx * E[k])) < 0.01f);
      assert(fabsf((sx + sw) * E[k] - roundf((sx + sw) * E[k])) < 0.01f);
      assert(fabsf(sx - x) * E[k] <= 0.501f);
      assert(fabsf(sx + sw - vx) < 0.01f);
      gfx_encaixar_borda(x, 2.3f, E[k], &sx, &sw);
      PERTO(sw * E[k], fmaxf(1.0f, roundf(2.3f * E[k])));
    } }
  // D1 e D11 (dono, 30/12/2026).
  PERTO(FOCO_ZOOM, 0.08f);
  PERTO(MOVF_CARTAZ, 1.0f + FOCO_ZOOM);
  assert(TXT_ANO_CARTAZ == TXT_ILHA_TEXTO);
  puts("[decisoes] ok");
  return 0;
}
