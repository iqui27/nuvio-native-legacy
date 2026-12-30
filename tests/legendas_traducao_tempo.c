// A mesma amostra de tempo do player alimenta original, traducao e a
// antecipacao no motor. So a segunda manual conserva o relogio bruto.
#include "../src/player.c"
#include <assert.h>

static int traduzida, autoMs, ajustarEstilo;
static double escalaModelo = 1.0, deslocModelo;

int ajustes_legenda_estilo_ligado(void) { return ajustarEstilo; }
int legenda2_traduzida(void) { return traduzida; }
double legsync_posicao(double pos) { return (pos - deslocModelo) / escalaModelo; }
int legsync_offset_ms(int manual) { return autoMs - manual; }

int main(void) {
  posSeg = 16.0f;
  for (ajustarEstilo = 0; ajustarEstilo <= 1; ajustarEstilo++) {
    legEstilo.atrasoMs = 1250;
    autoMs = 500;
    escalaModelo = 1.25;
    deslocModelo = 1.0;
    InstanteLegenda amostra = instanteLegenda();
    assert(amostra.bruta == 16.0 && amostra.mapeada == 12.0 && amostra.offsetMs == -750);
    traduzida = 1;
    assert(instanteSegunda(amostra) == 11.25);
    assert(player_posicao_legenda_efetiva() == 11.25);
    legEstilo.atrasoMs = -1000;
    assert(player_posicao_legenda_efetiva() == 13.5);
    assert(instanteSegunda(amostra) == 11.25);  // sem nova leitura no meio do quadro
    traduzida = 0;
    assert(instanteSegunda(amostra) == 16.0);
  }
  puts("PASS tempo do player: mapa, atraso nos dois sentidos, amostra unica e segunda manual");
  return 0;
}
