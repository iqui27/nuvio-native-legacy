#include "provnota.h"
#include "diario.h"
#include "trakt.h"
#include "simkl.h"

// IDBFS nao confirma a persistencia de cada gravacao antes do despacho.
static int provVinculo(int destino, int perfil, char *out) {
#ifndef __EMSCRIPTEN__
  if (destino == 0) return trakt_nota_vinculo(perfil, out);
  if (destino == 1) return simkl_nota_vinculo(perfil, out);
#endif
  return 0;
}
static int provAplicavel(int destino, char tipo, int t, int e, int nota) {
  int ehEp;
  (void)nota; (void)t;
  ehEp = tipo == DIARIO_SERIE && e > 0;
  if (destino == 0) return 1;
  if (destino == 1) return !ehEp;
  return 0;
}
static int provEnviar(int destino, int perfil, const char *id, char tipo, int t, int e,
                      int nota, unsigned long long rev, const char *hexDono, const char *vinculo,
                      int conferirRemota) {
  char idNota[64];
  const char *midia = tipo == DIARIO_FILME ? "movie" : "series";
  if (tipo == DIARIO_SERIE && e > 0) snprintf(idNota, sizeof idNota, "%s:%d:%d", id, t, e);
  else snprintf(idNota, sizeof idNota, "%s", id);
  if (destino == 0) return trakt_avaliar_rev(idNota, midia, nota, perfil, rev, hexDono, vinculo, conferirRemota);
  if (destino == 1) return simkl_avaliar_rev(id, midia, nota, perfil, rev, hexDono, vinculo, conferirRemota);
  return 0;
}

void provnota_registrar(void) {
  static int feito;
  DiarioProvedores cb;
  if (feito) return;
  feito = 1;
  cb.vinculo = provVinculo;
  cb.aplicavel = provAplicavel;
  cb.enviar = provEnviar;
  diario_provedores_registrar(&cb);
}
