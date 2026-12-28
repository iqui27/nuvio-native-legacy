// Revisão da primeira abertura da TV. Fio da interface.
#ifndef NV_ESTREIA21_AJUSTES_H
#define NV_ESTREIA21_AJUSTES_H
#include "estreia21_modelo.h"

enum { E21_AUDIO, E21_LEGENDA, E21_VIDRO, E21_FOCO, E21_MOVIMENTO, E21_AJUSTES_N };

// Começa um rascunho para a visita atual. Ler e cancelar nunca gravam.
int  e21_ajustes_ler(void);
// Sem contexto, o controlador pode repetir a leitura sem descartar um rascunho.
int  e21_ajustes_prontos(void);
int  e21_ajustes_aguardando_conta(void);
int  e21_ajustes_confirmados(void);
void e21_ajustes_passo(int linha, int dir);
void e21_ajustes_cancelar(void);
// 1 inclusive se nada mudar. Uma falha de disco mantém a edição para tentar de novo.
int  e21_ajustes_salvar(void);

// inicio = 0 na revisão, 1 na lista da migração, -1 para atualizar só a prévia.
void e21_ajustes_previa(E21Quadro *q, int inicio);
const char *e21_ajustes_resumo(void);

// Os índices são os de Ajustes, incluindo Da conta e as variantes regionais.
int e21_ajustes_valor(int linha);
int e21_ajustes_confirmado(int linha);
#endif
