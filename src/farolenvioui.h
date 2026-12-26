// FAROL: prévia com anexo opcional, envio e estados do relatório (F09 R01–R08).
#ifndef NV_FAROLENVIOUI_H
#define NV_FAROLENVIOUI_H

#include "farolregra.h"
#include "farolenvio.h"
#include <SDL2/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  FEUI_FECHADO = 0,
  FEUI_TELA4_CONFIRMA,
  FEUI_ENVIANDO,
  FEUI_TELA5_ENVIADO,
  FEUI_TELA6_CORRIGIDO,
  FEUI_PENDENTE,
  FEUI_FALHOU_RECUSOU,
  FEUI_FALHOU_429,
  FEUI_FALHOU_SEM_CONTA,
  FEUI_LISTA_ENVIADOS
} FarolEnvioUiTela;

enum {
  FEUI_B_MANDAR = 100,
  FEUI_B_AGORA_NAO,
  FEUI_B_TOGGLE_LOG,
  FEUI_B_PRONTO,
  FEUI_B_VOLTAR,
  FEUI_B_ATUALIZAR,
  FEUI_B_FECHAR,
  FEUI_B_TENTAR,
  FEUI_B_CONTAS,
  FEUI_B_CANCELAR,
  FEUI_B_LISTA,
  FEUI_B_ENVIADO_0 /* Primeiro ID de linha. Os próximos seguem o índice do registro. */
};

int  farolenvioui_presente(void);
int  farolenvioui_ativo(void);
void farolenvioui_abrir(int sintoma, int voltaFase, int doFarol,
                        const FarolVeredito *vered, const FarolFatos *ff,
                        const int *estados, const char *ultCodigo);
void farolenvioui_abrir_lista(int voltaFase);
void farolenvioui_fechar(void);
void farolenvioui_esquecer(void);
void farolenvioui_evento(const SDL_Event *e);
/* Roda por quadro (inclusive quando fechado): chama farolenvio_passo() e
 * devolve 1 se ha acao/transicao para resolver.c processar. */
int  farolenvioui_passo(float dt, int *outPedido, int *outFechar,
                        int *outVolta, int *outRecarregar,
                        int *outDoFarolOk);
void farolenvioui_desenhar(float ox, float oy, float a);

/* Inspecao / testes */
FarolEnvioUiTela farolenvioui_tela(void);
int              farolenvioui_foco(void);
int              farolenvioui_incluir_log(void);
const char      *farolenvioui_qr_url(void);
int              farolenvioui_qr_ativo(void);
const char      *farolenvioui_codigo_exibir(void);
void             farolenvioui_definir_url(const char *baseUrl);
/* Gera QR apenas quando o teste fornece explicitamente a base codificada. */
void             farolenvioui_definir_url_qr(const char *baseUrl);

#ifdef __cplusplus
}
#endif

#endif /* NV_FAROLENVIOUI_H */
