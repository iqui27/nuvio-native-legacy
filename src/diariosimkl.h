// O SIMKL COMO FONTE DO DIARIO (equivalente a diariotrakt.h):
//   1. Primeira volta (sem cursor): GET /sync/all-items/all/completed?extended=full&episode_watched_at=yes
//      (fallback por tipo se o Simkl devolver 400 max_items).
//   2. Depois, incremental com &date_from=<cursor+1> (cursor em
//      diario-simkl-<hash>-p<N>.txt). No maximo uma volta a cada 6 h por perfil
//      (5 min em erro de rede).
// Um fio de baixa prioridade; nada no quadro. So com o Simkl ligado.
#ifndef NV_DIARIOSIMKL_H
#define NV_DIARIOSIMKL_H
#include "diario.h"

// Laco principal: dispara a volta quando cabe (barato: um relogio).
void diariosimkl_passo(void);
// Dispara sincronia manual imediata (ignora espera de arranque e cooldown).
void diariosimkl_forcar(void);

// --- puro, para teste ---------------------------------------------------------
// Corpo de /sync/all-items/*/completed: movies, shows e anime viram entradas
// 's' com hora = -1, chamando diario_nome_definir. Devolve quantas; `maisNovo`
// recebe o maior last_watched_at/watched_at (epoch), para o cursor.
int diariosimkl_ler_vistos(const char *json, DiarioEntrada *v, int max,
                           long long *maisNovo);
#endif
