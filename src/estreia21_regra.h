// A instalação começa antes de um login, que pode terminar em outro arranque.
// A atualização só se aplica às vagas ocupadas antes da 2.1. O servidor não
// precisa saber que o guia foi visto nesta TV.
#ifndef NV_ESTREIA21_REGRA_H
#define NV_ESTREIA21_REGRA_H
#include <stdint.h>
#include "dados.h"

enum { E21_NENHUMA, E21_INSTALACAO, E21_ATUALIZACAO };
void e21_registro_iniciar(int possuiDados, unsigned ocupados, const char *conta);
int e21_registro_login(void);
int e21_registro_perfil(const char *conta, int indice, unsigned ocupados);
int e21_registro_concluir(const char *conta, int indice, const DadosGravacao *receita);
// O filme da 2.1 vem antes da escolha de perfil, uma vez por TV. Uma saída
// forçada no meio ainda dá outra chance. A terceira não acontece, para uma
// falha do filme nunca prender o arranque.
int e21_filme_pendente(void);
void e21_filme_abriu(void);
void e21_filme_visto(void);
// Também chamado pelo fio de sincronização, que já segura a trava da sessão.
void estreia21_esquecer_vaga(int indice, const char *conta);
#endif
