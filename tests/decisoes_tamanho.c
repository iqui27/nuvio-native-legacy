// As pecas D1/D11/D12 nascem DESLIGADAS: sem variavel, nada muda na tela.
// Uso: tests/decisoes_tamanho.sh
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "focoprof.h"
#include "text.h"
#include "uisizing.h"

#define PERTO(a, b) assert(fabsf((a) - (b)) < 0.001f)

int main(int argc, char **argv) {
  int ligado = argc > 1;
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
  // D1 e D11.
  if (ligado) {
    PERTO(foco_d1(0.05f), 0.08f);
    assert(txt_estilo_ano(TXT_MINI) == TXT_ILHA_TEXTO);
  } else {
    PERTO(foco_d1(0.05f), 0.05f);
    PERTO(foco_d1(0.07f), 0.07f);
    assert(txt_estilo_ano(TXT_MINI) == TXT_MINI);
  }
  puts(ligado ? "[decisoes] ligado ok" : "[decisoes] desligado ok");
  return 0;
}
