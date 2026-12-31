#include "playinicio.h"
#include <assert.h>
#include <math.h>

int main(void) {
  PlayInicio p = {0};
  playinicio_abrir(&p, 0, 1, 0);
  assert(!p.ativo);
  playinicio_abrir(&p, UINT32_MAX-99, 1, 1);
  playinicio_carga(&p, 0);
  p.conferindo = 1;
  assert(!playinicio_imagem(&p, 30, 1) && !p.quadro && !p.primeiro);
  playinicio_dialogo(&p, 60, "pergunta");
  assert(!p.sinal && !p.sinalEm);
  assert(playinicio_falha(&p, 100) && !playinicio_falha(&p, 110));
  assert(!playinicio_quadro(&p, 120));
  playinicio_fechar(&p, 125, 1);
  playinicio_abrir(&p, 150, 0, 1);
  playinicio_carga(&p, 200);
  assert(!p.conferindo && !p.sinal && !playinicio_imagem(&p, 201, 0));
  p.conferindo = 1;
  assert(!playinicio_imagem(&p, 230, 2));
  playinicio_dialogo(&p, 250, "dialogo_duracao");
  assert(!p.sinal && !p.sinalEm && p.conferindo);
  assert(!playinicio_imagem(&p, 300, 2) && !p.quadro && !p.primeiro);
  p.conferindo = 0;
  assert(playinicio_imagem(&p, 355, 1) && p.sinalEm == 300 && p.sinal == 2);
  assert(!playinicio_imagem(&p, 356, 2));
  assert(p.id == 1 && p.tentativa == 2 && 300u-p.inicio == 400u);
  assert(!playinicio_avanco(&p, 301, NAN) && !playinicio_avanco(&p, 302, 50));
  for (int i=1; i<=29; ++i) assert(!playinicio_avanco(&p, 300+i*1000, 1));
  assert(playinicio_avanco(&p, 30300, 1));
  // A pergunta de uma reabertura tardia não reabre a janela de 30 s.
  playinicio_dialogo(&p, 30301, "dialogo_duracao");
  assert(!playinicio_avanco(&p, 31300, 1));
  playinicio_fechar(&p, 31400, 0);
  playinicio_abrir(&p, 32000, 1, 1);
  playinicio_carga(&p, 32100);
  playinicio_parada(&p, 32200);
  assert(!p.interrompido && playinicio_imagem(&p, 32300, 1));
  playinicio_parada(&p, 33000);
  for (int i=1; i<=40; ++i) assert(!playinicio_avanco(&p, 33000+i*1000, 1));
  playinicio_fechar(&p, 74000, 1);
  playinicio_abrir(&p, 75000, 1, 1);
  assert(p.id == 3 && !p.tentativa && !p.primeiro);
  playinicio_fechar(&p, 75500, 0);
  playinicio_dialogo(&p, 75501, "pergunta");
  assert(!p.ativo && !playinicio_quadro(&p, 75600));

  // Erro desmentido: o quadro volta a contar e o fim nao e por erro.
  playinicio_abrir(&p, 80000, 1, 1);
  assert(playinicio_falha(&p, 80001) == -1);   // antes de haver fonte
  playinicio_desmentir(&p, 80002);
  assert(p.desmentido);
  playinicio_carga(&p, 80010);
  assert(!p.desmentido && playinicio_falha(&p, 80020) == 1 && !playinicio_falha(&p, 80021));
  playinicio_desmentir(&p, 80030);
  playinicio_desmentir(&p, 80031);
  assert(!p.falha && playinicio_quadro(&p, 80040));
  assert(p.primeiro && !p.visto);   // quem decide pelo inicio nao muda
  // Um so 'fundo' e uma so 'sala' por carga; a folha nao mexe no sinal.
  playinicio_fundo(&p, 80050);
  playinicio_fundo(&p, 80051);
  playinicio_sala(&p, 80052);
  playinicio_sala(&p, 80053);
  playinicio_marca(&p, 80054, "folha");
  playinicio_marca(&p, 80055, playmotivo_evento(PM_INTERNET));
  // Vale a primeira saida; uma troca a descarta.
  p.saida = PS_EXTERNO;
  playinicio_fechar(&p, 80060, 1);
  assert(p.saida == PS_NENHUMA);
  p.saida = PS_VOLTAR;
  playinicio_fechar(&p, 80070, 0);
  playinicio_abrir(&p, 90000, 1, 1);
  playinicio_fechar(&p, 90001, 0);
  return 0;
}
