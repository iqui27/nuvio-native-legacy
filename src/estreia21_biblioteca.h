// Catálogo e histórico da estreia. Leitura e comandos no fio da interface.
#ifndef NV_ESTREIA21_BIBLIOTECA_H
#define NV_ESTREIA21_BIBLIOTECA_H
#include "estreia21_modelo.h"

// E21_NEUTRO sem conta, E21_AGUARDA enquanto sincroniza, E21_ALERTA se falhou.
int e21_biblioteca_estado(void);
#if defined(AJUSTES_TESTE) && defined(NV_SHOT_HOOKS)
// Somente capturas sem rede. Zero devolve o controle à sincronização.
void e21_biblioteca_estado_teste(int estado);
#endif
// "local" é a escolha desta visita. Não altera os vínculos nem quita a pendência.
E21Linha e21_biblioteca_resumo(int atualizacao, int local, int curto);
void e21_biblioteca_linhas(E21Quadro *q);
// 0 para a conta Nuvio, um vínculo ativo ou um serviço indisponível.
int e21_biblioteca_abrir(int linha);
// Apenas dispara uma nova tentativa. O resultado chega por e21_biblioteca_estado.
void e21_biblioteca_tentar(void);

#endif
