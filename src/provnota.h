#ifndef PROVNOTA_H
#define PROVNOTA_H
// Cola entre o Diario e os provedores de nota (trakt/simkl), registrada no
// ARRANQUE do app — nao na abertura de tela — para que o replay de pendencias
// encontre os destinos desde o primeiro diario_passo. Sem conta ativa ou sem
// identidade demonstravel, ativo() ja nega e o reenvio fica suspenso.
void provnota_registrar(void);
#endif
