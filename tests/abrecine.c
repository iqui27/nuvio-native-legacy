// ABERTURA CINEMA (#205 · F11-17/18 · M10): a regra da tela de abertura premium, sem GL.
//  - padrao Cinema; o ajuste Detalhada abre direto no cartao;
//  - Para cima/Para baixo na Cinema mostra a Detalhada (so durante a abertura);
//  - a linha de demora so depois de ABRECINE_DEMORA_MS (8000 ms) com fade 120 ms;
//  - geometria canonica A3 (logo 560x172, anel 56 px y756) e B3 (0.744x x96, anel 44 px y940, ep x160);
//  - o crossfade so comeca com o primeiro quadro real (furo do .tpk/LG);
//  - animacoes reduzidas: fade linear 120 ms (sem morph) e anel parado em 110 graus.
#include "abrecine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  AbreCine a;
  AbreCineGeom g;
  Uint32 t = 1000;
  float dt = 1.0f / 60.0f;
  int i;

  // Padrao Cinema: abrindo, a tela cinema cobre, sem linha de demora.
  memset(&a, 0, sizeof a);
  abrecine_passo(&a, 1, 0, 0, t, dt, 0);
  assert(abrecine_cinema(&a) && a.veu == 1.0f && a.foco < 0.2f);
  assert(!abrecine_demorando(&a, t + ABRECINE_DEMORA_MS - 1));
  assert(abrecine_demora_alfa(&a, t + ABRECINE_DEMORA_MS - 1) == 0.0f);
  assert(abrecine_demorando(&a, t + ABRECINE_DEMORA_MS));
  assert(fabsf(abrecine_demora_alfa(&a, t + ABRECINE_DEMORA_MS + 60u) - 0.5f) < 0.02f);
  assert(fabsf(abrecine_demora_alfa(&a, t + ABRECINE_DEMORA_MS + 120u) - 1.0f) < 0.01f);
  // O recuo da arte chega perto do fim em ~1,5 s.
  for (i = 0; i < 90; i++) abrecine_passo(&a, 1, 0, 0, t + 16u * i, dt, 0);
  assert(a.foco > 0.95f);

  // Geometria A3 (Centro) e B3 (Canto).
  abrecine_geometria(0, 0, 1920.0f, &g);
  assert(g.logoMaxW == 560.0f && g.logoMaxH == 172.0f);
  assert(g.anelD == 56.0f && g.anelY + g.anelD * 0.5f == 756.0f && g.anelX == 960.0f);
  assert(g.logoBase == 513.0f && g.epY == 540.0f);
  abrecine_geometria(1, 0, 1920.0f, &g);
  assert(g.logoX == 96.0f && fabsf(g.logoMaxW - 560.0f * 0.744f) < 0.1f);
  assert(g.anelD == 44.0f && g.anelX == 96.0f && g.anelY == 940.0f && g.epX == 160.0f);
  assert(g.logoBase == 900.0f && g.epY == 948.0f);
  abrecine_geometria(0, 1, 1920.0f, &g);
  assert(g.logoBase == 537.0f && g.anelY == 728.0f && g.epY == 814.0f);
  abrecine_geometria(1, 1, 1920.0f, &g);
  assert(g.logoBase == 895.0f && g.anelY == 940.0f && g.epY == 936.0f);

  // Anel: gira no normal, parado em 110 graus no reduzido.
  assert(fabsf(abrecine_anel_inicio(0.6f, 0) - 0.5f) < 0.01f);
  assert(fabsf(abrecine_anel_inicio(0.6f, 1) - (110.0f / 360.0f)) < 0.001f);
  assert(fabsf(abrecine_anel_inicio(3.7f, 1) - (110.0f / 360.0f)) < 0.001f);

  // Tecla: Para cima vira detalhada; outra tecla nao.
  assert(!abrecine_tecla(&a, SDLK_RETURN) && abrecine_cinema(&a));
  assert(abrecine_tecla(&a, SDLK_UP) && !abrecine_cinema(&a));
  assert(!abrecine_tecla(&a, SDLK_DOWN));   // ja detalhada: a tecla e do cartao

  // Abertura nova volta ao padrao (Cinema), e Para baixo tambem alterna.
  abrecine_passo(&a, 0, 1, 0, t, dt, 0);
  abrecine_passo(&a, 1, 0, 0, t + 5000, dt, 0);
  assert(abrecine_cinema(&a) && a.desde == t + 5000 && a.foco < 0.2f);
  assert(abrecine_tecla(&a, SDLK_DOWN) && a.detalhada);

  // Ajuste Detalhada: nasce detalhada, nada de cinema.
  memset(&a, 0, sizeof a);
  abrecine_passo(&a, 1, 0, 1, t, dt, 0);
  assert(!abrecine_cinema(&a) && a.detalhada);

  // Crossfade: sem quadro real a tela segura inteira, por quanto tempo for.
  memset(&a, 0, sizeof a);
  abrecine_passo(&a, 1, 0, 0, t, dt, 0);
  for (i = 0; i < 240; i++) abrecine_passo(&a, 0, 0, 0, t + 16u * i, dt, 0);
  assert(a.veu == 1.0f && abrecine_cinema(&a));   // 3,8 s sem quadro: segura
  assert(!abrecine_tecla(&a, SDLK_UP));   // a abertura acabou: a tecla e do player
  // Primeiro quadro: o veu cai aos poucos (crossfade), nao num corte.
  abrecine_passo(&a, 0, 1, 0, t, dt, 0);
  assert(a.veu > 0.5f && a.veu < 1.0f);
  for (i = 0; i < 120; i++) abrecine_passo(&a, 0, 1, 0, t + 16u * i, dt, 0);
  assert(a.veu == 0.0f && !abrecine_cinema(&a));
  // Sem quadro nunca (so audio, host mudo): solta no teto, nao fica na arte.
  memset(&a, 0, sizeof a);
  abrecine_passo(&a, 1, 0, 0, t, dt, 0);
  abrecine_passo(&a, 0, 0, 0, t + 100, dt, 0);
  abrecine_passo(&a, 0, 0, 0, t + 100 + ABRECINE_SEGURA_MS - 1, dt, 0);
  assert(a.veu == 1.0f);
  abrecine_passo(&a, 0, 0, 0, t + 100 + ABRECINE_SEGURA_MS, dt, 0);
  assert(a.veu < 1.0f);

  // Animacoes reduzidas (M10): sem morph (foco=1), fade linear 120 ms na entrada e saida.
  memset(&a, 0, sizeof a);
  abrecine_passo(&a, 1, 0, 0, t, 0.060f, 1);
  assert(a.foco == 1.0f && fabsf(a.veu - 0.5f) < 0.02f && abrecine_cinema(&a));
  abrecine_passo(&a, 1, 0, 0, t + 60, 0.060f, 1);
  assert(fabsf(a.veu - 1.0f) < 0.01f);
  abrecine_passo(&a, 0, 0, 0, t + 120, 0.060f, 1);
  assert(a.veu == 1.0f);   // sem imagem segura
  abrecine_passo(&a, 0, 1, 0, t + 180, 0.060f, 1);
  assert(fabsf(a.veu - 0.5f) < 0.02f);   // fade 120 ms, nunca corte seco
  abrecine_passo(&a, 0, 1, 0, t + 240, 0.060f, 1);
  assert(a.veu == 0.0f && !abrecine_cinema(&a));

  // Linha de estado: resolvendo ate a URL chegar, depois carregando o video.
  assert(abrecine_etapa(1) == ABRECINE_RESOLVENDO);
  assert(abrecine_etapa(0) == ABRECINE_CARREGANDO);

  // OSD calado: desde a abertura ate a primeira tecla com a fonte aberta, tambem
  // no DV que comeca pausado (a abertura acaba e ninguem aperta nada).
  memset(&a, 0, sizeof a);
  abrecine_passo(&a, 1, 0, 0, t, dt, 0);
  assert(abrecine_osd_calado(&a));
  abrecine_acordou(&a, 1);                       // tecla com a fonte abrindo: nao conta
  assert(abrecine_osd_calado(&a));
  abrecine_passo(&a, 0, 0, 0, t + 100, dt, 0);   // fonte aberta, DV pausado, sem imagem
  assert(abrecine_osd_calado(&a));
  abrecine_passo(&a, 0, 1, 0, t + 200, dt, 0);   // primeiro quadro: suave, ainda sem OSD
  for (i = 0; i < 120; i++) abrecine_passo(&a, 0, 1, 0, t + 16u * i, dt, 0);
  assert(!abrecine_cinema(&a) && abrecine_osd_calado(&a));
  abrecine_acordou(&a, 0);                       // OK/setas: o OSD aparece
  assert(!abrecine_osd_calado(&a));
  abrecine_passo(&a, 0, 1, 0, t, dt, 0);         // e fica (so uma abertura nova cala de novo)
  assert(!abrecine_osd_calado(&a));
  abrecine_passo(&a, 1, 0, 0, t + 9000, dt, 0);
  assert(abrecine_osd_calado(&a));

  puts("PASS: abrecine: A3/B3, demora 8000ms+120ms, tokens M10, reduzido fade 120ms + anel 110deg");
  return 0;
}
