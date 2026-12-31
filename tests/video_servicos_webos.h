// Serviços webOS ausentes na bancada sem TV. As rotas de mídia direta
// e o worker de DTS usam o código real de video.c.
#ifndef NV_TESTE_VIDEO_SERVICOS_WEBOS_H
#define NV_TESTE_VIDEO_SERVICOS_WEBOS_H
#include <stddef.h>
#include "lunaapp.h"
#include "proxyts.h"

/* The screen saver uses a separate Luna handle on recent webOS. */
int nv_lunaapp_chamar(const char *uri, const char *carga, NvLunaAppCb cb, void *ctx) {
  (void)uri; (void)carga; (void)cb; (void)ctx; return 0;
}
int nv_lunaapp_assinar(const char *uri, const char *carga, NvLunaAppCb cb, void *ctx) {
  (void)uri; (void)carga; (void)cb; (void)ctx; return 0;
}
void nv_lunaapp_cancelar_assinatura(void) {}

int proxyts_e_url(const char *u) { (void)u; return 0; }
int proxyts_vod_seek_url(double t, char *s, size_t n) { (void)t; (void)s; (void)n; return 0; }
int proxyts_vod_ativo(void) { return 0; }
static double proxytsDeslocamento;
double proxyts_vod_deslocamento(void) { return proxytsDeslocamento; }
double proxyts_vod_duracao(void) { return -1.0; }
#endif
