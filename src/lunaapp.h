#ifndef NV_LUNAAPP_H
#define NV_LUNAAPP_H

/* Chamadas Luna pelo libhelpers da webOS (handle com o papel do app).
 * nv_lunaapp_chamar e de resposta unica; nv_lunaapp_assinar mantem a
 * assinatura ate nv_lunaapp_cancelar_assinatura. */
typedef void (*NvLunaAppCb)(const char *carga, void *ctx);

int  nv_lunaapp_pronto(void);
int  nv_lunaapp_chamar(const char *uri, const char *carga, NvLunaAppCb cb, void *ctx);
int  nv_lunaapp_assinar(const char *uri, const char *carga, NvLunaAppCb cb, void *ctx);
void nv_lunaapp_cancelar_assinatura(void);

#ifdef NV_LUNAAPP_TEST
void nv_lunaapp_testar(void *chamar, void *mensagem, void *cancelar);
#endif

#endif
