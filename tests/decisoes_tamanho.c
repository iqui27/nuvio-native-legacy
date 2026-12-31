// D1 e D11 valem sempre; D12 continua desligada sem a variavel.
// Uso: tests/decisoes_tamanho.sh
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "focoprof.h"
#include "movfoco.h"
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
  PERTO(ui_size_d12(NULL), 1.0f);
  PERTO(ui_size_d12("43"), 1.0f);
  PERTO(ui_size_d12("43:2.5"), 1.3f);
  // D1 e D11 (dono, 30/12/2026).
  PERTO(FOCO_ZOOM, 0.08f);
  PERTO(MOVF_CARTAZ, 1.0f + FOCO_ZOOM);
  assert(TXT_ANO_CARTAZ == TXT_ILHA_TEXTO);
  puts("[decisoes] ok");
  return 0;
}
