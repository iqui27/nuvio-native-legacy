#ifndef NV_SENSEOVERLAY_H
#define NV_SENSEOVERLAY_H

#include "senseacao.h"

// A resposta do overlay prepara a lista para o OK explícito do controle.
SenseEstado senseacao_overlay_estado(SenseResposta *out);
int senseacao_overlay_lista(uint64_t geracao, int criar);
void senseacao_overlay_refazer(const SenseResposta *r);
int senseacao_overlay_resultados(uint64_t geracao);

#define SENSE_LISTA_CHIP "Criar lista com esses"
#define SENSE_LISTA_NOME "Com esses"
#define SENSE_LISTA_PERGUNTA "Criar a lista “%s”?"
#define SENSE_LISTA_PREVIA "Estes %d títulos serão adicionados aos Salvos neste perfil. Você pode editar ou apagar a lista depois."
#define SENSE_LISTA_PREVIA_UM "Este título será adicionado aos Salvos neste perfil. Você pode editar ou apagar a lista depois."
#define SENSE_LISTA_VAZIA "A lista ficará em Salvos neste perfil. Você pode editar ou apagar a lista depois."
#define SENSE_LISTA_NOTA "%s · Vai para Salvos neste perfil"
#define SENSE_LISTA_DESFEITA "Lista não criada"
#define SENSE_LISTA_DESFEITA_CORPO "Nada mudou neste perfil. Seu pedido continua na barra acima se quiser tentar de novo."
#define SENSE_LISTA_RESULTADOS "Voltar aos resultados"
#define SENSE_OVERLAY_ERRO "O Sense não conseguiu responder agora"
#define SENSE_OVERLAY_PRAZO "O servidor do Nuvio não respondeu a tempo."
#define SENSE_OVERLAY_FALHOU "Seu pedido segue na barra acima e a reprodução não foi afetada."

#endif
