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

  // PRIMEIRO MINUTO (ids 6 a 9). Duas travas curtas e 60 s de avanco.
  playinicio_abrir(&p, 100000, 1, 1);
  playinicio_carga(&p, 100100);
  playinicio_parada(&p, 100150);   // antes do quadro e espera, nao trava
  assert(!p.travado && !playinicio_observando(&p) && playinicio_quadro(&p, 100200));
  assert(!playinicio_avanco(&p, 101000, 1));
  playinicio_parada(&p, 102000);
  playinicio_parada(&p, 102100);
  assert(!playinicio_avanco(&p, 102400, 1));
  playinicio_parada(&p, 103000);
  for (int i = 1; i <= 57; ++i) assert(!playinicio_avanco(&p, 103200 + i*1000, 1));
  assert(!p.minutoFeito && playinicio_observando(&p));
  assert(!playinicio_avanco(&p, 170000, 1) && p.minutoFeito && !p.estavel);
  playinicio_parada(&p, 171000);
  assert(!p.travado);
  playinicio_fechar(&p, 172000, 0);
  // Estavel aos 30 s, erro aos 45 s e a carga de recuperacao.
  playinicio_abrir(&p, 200000, 1, 1);
  playinicio_carga(&p, 200100);
  assert(playinicio_quadro(&p, 200200));
  for (int i = 1; i <= 29; ++i) assert(!playinicio_avanco(&p, 200200 + i*1000, 1));
  assert(playinicio_avanco(&p, 230200, 1));
  for (int i = 31; i <= 45; ++i) assert(!playinicio_avanco(&p, 200200 + i*1000, 1));
  assert(!playinicio_falha(&p, 245300) && !playinicio_falha(&p, 245301) && !p.falha);
  playinicio_carga(&p, 246000);
  assert(p.tentativa == 1 && p.quadro && p.carga == 200100);
  playinicio_parada(&p, 247000);   // a espera da nova carga nao e trava
  assert(!p.travado && !playinicio_avanco(&p, 248000, 1));
  playinicio_parada(&p, 249000);
  assert(p.travado && !p.interrompido);
  assert(!playinicio_avanco(&p, 250000, 1));
  playinicio_fechar(&p, 251000, 0);
  // Pausa/salto, dialogo e fundo cortam a trava aberta sem linha de fim.
  playinicio_abrir(&p, 300000, 1, 1);
  playinicio_carga(&p, 300100);
  assert(playinicio_quadro(&p, 300200));
  playinicio_parada(&p, 301000);
  playinicio_trava_corte(&p);
  assert(!playinicio_avanco(&p, 340000, 1));
  playinicio_parada(&p, 341000);
  playinicio_dialogo(&p, 342000, "dialogo_duracao");
  assert(!p.travado);
  playinicio_parada(&p, 343000);
  playinicio_fundo(&p, 344000);
  assert(!p.travado && !playinicio_avanco(&p, 345000, 1));
  playinicio_fechar(&p, 346000, 0);
  // Saiu aos 40 s: o minuto fica desconhecido.
  playinicio_abrir(&p, 400000, 1, 1);
  playinicio_carga(&p, 400100);
  assert(playinicio_quadro(&p, 400200));
  for (int i = 1; i <= 40; ++i) playinicio_avanco(&p, 400200 + i*1000, 1);
  playinicio_fechar(&p, 440300, 0);

  // Carga nova sem quadro (aviso do provedor) ou com erro nao soma no minuto.
  playinicio_abrir(&p, 500000, 1, 1);
  playinicio_carga(&p, 500100);
  assert(playinicio_quadro(&p, 500200));
  for (int i = 1; i <= 20; ++i) playinicio_avanco(&p, 500200 + i*1000, 1);
  playinicio_carga(&p, 521000);
  for (int i = 1; i <= 60; ++i) assert(!playinicio_avanco(&p, 521000 + i*1000, 1));
  assert(!p.minutoFeito && p.minuto == 20);
  playinicio_falha(&p, 582000);
  assert(!playinicio_avanco(&p, 583000, 1) && p.minuto == 20);
  playinicio_carga(&p, 584000);
  assert(playinicio_quadro(&p, 584500));
  for (int i = 1; i <= 29; ++i) assert(!playinicio_avanco(&p, 584500 + i*1000, 1));
  assert(playinicio_avanco(&p, 614500, 1));
  // Rede lenta nao e erro; depois de um erro de verdade o buffer nao e trava.
  p.lenta = 1;
  playinicio_falha(&p, 615000);
  playinicio_falha(&p, 615100);
  playinicio_parada(&p, 615200);
  assert(!p.travado && p.erroTardio);
  // A fonte voltou a andar: a proxima parada conta. A do salto, nao.
  assert(!playinicio_avanco(&p, 616000, 1) && !p.erroTardio);
  playinicio_salto(&p);
  playinicio_parada(&p, 616500);
  assert(!p.travado && !playinicio_avanco(&p, 617000, 1));
  playinicio_parada(&p, 617500);
  assert(p.travado && !playinicio_avanco(&p, 618000, 1));
  for (int i = 1; i <= 7; ++i) playinicio_avanco(&p, 618000 + i*1000, 1);
  assert(p.minutoFeito);
  playinicio_fechar(&p, 626000, 0);

  // Quadro retido pela conferencia do provedor: 'fundo' e 'sala' o descartam,
  // como o dialogo, e o quadro sai com a data de depois.
  for (int sala = 0; sala < 2; ++sala) {
    playinicio_abrir(&p, 700000, 1, 1);
    playinicio_carga(&p, 700100);
    p.conferindo = 1;
    assert(!playinicio_imagem(&p, 700200, 2) && p.sinal == 2);
    if (sala) playinicio_sala(&p, 700300); else playinicio_fundo(&p, 700300);
    assert(!p.sinal && !p.sinalEm);
    // A segunda saida da mesma carga tambem descarta, sem repetir a linha.
    assert(!playinicio_imagem(&p, 701000, 2) && p.sinal == 2);
    if (sala) playinicio_sala(&p, 701100); else playinicio_fundo(&p, 701100);
    assert(!p.sinal && !p.sinalEm);
    p.conferindo = 0;
    assert(playinicio_imagem(&p, 705000, 2) && p.sinalEm == 705000);
    playinicio_fechar(&p, 706000, 0);
  }
  return 0;
}
