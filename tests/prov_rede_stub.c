// Boundary doubles for the provedorhttp.h transport inside trakt.c fixtures.
// provedorGet takes the rede_pedir path when a `next` out-param is passed and
// falls back to rede_baixar_st_retry; both are untested external I/O, so the
// bridge reuses the fixture's own URL table (rede_baixar_com) instead of
// touching the network. Same pattern as tests/stats_identity524.c.
#include "rede.h"
#include <string.h>
#include <stdlib.h>

char *rede_baixar_com(const char *url, int segundos, const char *const *cab);

__attribute__((weak)) int prov_rede_status_teste(const char *url, int padrao) {
  (void)url;
  return padrao;
}

int rede_pedir(const RedePedido *p, RedeResposta *r) {
  memset(r, 0, sizeof *r);
  r->corpo = rede_baixar_com(p->url, (int)(p->prazo_ms / 1000u), p->cabecalhos);
  r->n_corpo = r->corpo ? strlen(r->corpo) : 0;
  r->status = prov_rede_status_teste(p->url, r->corpo ? 200 : 0);
  r->erro = (r->corpo || r->status > 0) ? REDE_OK : REDE_TRANSPORTE;
  return r->corpo != NULL || r->status > 0;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); r->corpo = NULL; }

char *rede_baixar_st_retry(const char *url, int segundos, const char *const *cab,
                           int *status, int *retryAfter) {
  char *b = rede_baixar_com(url, segundos, cab);
  if (status) *status = prov_rede_status_teste(url, b ? 200 : 0);
  if (retryAfter) *retryAfter = 0;
  return b;
}

// A migracao de fila de Salvos em renovacao OAuth e caminho de UI/conta fora
// do escopo deste harness offline; nenhum cenario aqui renova credencial.
int ilhasalvar_remoto_reassinar_renovacao(int perfil, int destino,
                                          const char *credencialAntiga,
                                          const char *credencialNova) {
  (void)perfil; (void)destino; (void)credencialAntiga; (void)credencialNova;
  return 0;
}

int ilhasalvar_remoto_reassinar_hashes(int perfil, int destino,
                                       const char *antigaHex, const char *novaHex) {
  (void)perfil; (void)destino; (void)antigaHex; (void)novaHex;
  return 0;
}
