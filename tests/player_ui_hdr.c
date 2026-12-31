// UI em HDR: player_ui_hdr() por maquina de estados sobre o video simulado.
// O fator 0,80 so vale com video no ar, em HDR/DV e sem erro.
//   bash tests/player_ui_hdr.sh
#include "esmaecer.h"
#include "player.h"
#include "video.h"
#include <stdio.h>
#include <string.h>

typedef struct { const char *nome; int aceita, falhou, dv; const char *hdr; float quer; } Passo;

int main(void) {
  // O hdr de um passo "parado" e o velho, que o backend ainda devolve.
  static const Passo passos[] = {
    { "menu, sem video",               0, 0, 0, "",             1.0f },
    { "abre SDR",                      1, 0, 0, "none",         1.0f },
    { "abre HDR10",                    1, 0, 0, "HDR10",        HDR_UI_BRILHO },
    { "troca de video: parado",        0, 0, 0, "HDR10",        1.0f },
    { "proximo video, sem metadado",   1, 0, 0, "none",         1.0f },
    { "HLG",                           1, 0, 0, "HLG",          HDR_UI_BRILHO },
    { "falha depois do metadado",      1, 1, 0, "HLG",          1.0f },
    { "tenta de novo: Dolby Vision",   1, 0, 1, "DolbyVision",  HDR_UI_BRILHO },
    { "vai ao fundo: plano solto",     0, 0, 1, "DolbyVision",  1.0f },
    { "volta do fundo",                1, 0, 1, "DolbyVision",  HDR_UI_BRILHO },
    { "plataforma que nao sabe",       1, 0, 0, "desconhecido", 1.0f },
    { "sai do video",                  0, 0, 0, "HDR10",        1.0f },
  };
  int erros = 0;
  for (size_t i = 0; i < sizeof passos / sizeof passos[0]; i++) {
    const Passo *p = &passos[i];
    VideoSimulacao s;
    memset(&s, 0, sizeof s);
    s.aceita = p->aceita; s.falhou = p->falhou; s.dv = p->dv;
    snprintf(s.hdr, sizeof s.hdr, "%s", p->hdr);
    video_simular(&s);
    // Duas leituras: o fator e calculado por quadro, nunca acumulado.
    float a = player_ui_hdr(), b = player_ui_hdr();
    if (a != p->quer || b != p->quer) {
      printf("FAIL %s: %.2f/%.2f, esperado %.2f\n", p->nome, a, b, p->quer);
      erros++;
    }
  }
  if (erros) return 1;
  puts("player_ui_hdr: ok");
  return 0;
}
