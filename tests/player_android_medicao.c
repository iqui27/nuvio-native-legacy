// player.c com o historico do Play contado e o avanco real nas maos do ensaio
// (player_android_retomada.c).
#define playhistorico_abrir conta_abrir
#define playhistorico_quadro conta_quadro
#define playhistorico_resultado conta_resultado
#define playhistorico_ordenar conta_ordenar
#define playhistorico_restringir conta_restringir
#define playhistorico_revisao conta_revisao
#define juntos_precarregando conta_precarregando
#include "../src/player.c"

int historicoQuadros, historicoResultados, historicoSoltas, salaPreparando;
int conta_precarregando(void) { return salaPreparando; }
void conta_abrir(const struct Stream *s, const char *url) { if (!s && !url) historicoSoltas++; }
void conta_quadro(unsigned ms) { (void)ms; historicoQuadros++; }
void conta_resultado(int estavel) { (void)estavel; historicoResultados++; }
void medicao_avancar(double segundos) { for (; segundos > 0; segundos -= 1) inicioAvancou(1); }
void medicao_parar(void) { playinicio_parada(&inicioPlay, SDL_GetTicks()); }
