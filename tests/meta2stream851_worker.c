// ESTAGIO 2 (#851): o vid vem do argv — produzido pelo estagio 1 com o parser
// e o catalogo REAIS — e o pedido e emitido pelo worker de producao
// (fioFontes em addons.c), capturado no dobro de transporte local. Nenhuma
// URL e montada pelo teste: quem compoe e emite e o codigo de producao.
#define main addonslista_legacy_main
#define rede_baixar legacy_baixar
#define rede_baixar_st legacy_baixar_st
#define NV_TEST_REDE_PEDIR_OVERLAY 1
#define NV_TEST_REDE_BAIXAR_ST_OVERLAY 1
#define NV_TEST_REDE_BAIXAR_MEDIDO_OVERLAY 1
#include "addonslista.c"
#undef main
#undef rede_baixar
#undef rede_baixar_st
char *rede_baixar(const char *url, int seconds);
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *status);
#include "rede.h"
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  memset(r, 0, sizeof *r);
  r->corpo = rede_baixar(p->url, (int)(p->prazo_ms / 1000u));
  r->n_corpo = r->corpo ? strlen(r->corpo) : 0;
  r->status = r->corpo ? 200 : 0;
  r->erro = r->corpo ? REDE_OK : REDE_TRANSPORTE;
  return 0;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); r->corpo = NULL; }
char *rede_baixar_medido(const char *url, int seconds, const char *const *headers, RedeMedida *m) {
  int st = 0; char *r = rede_baixar_st(url, seconds, headers, &st);
  *m = (RedeMedida){ .status = st };
  return r;
}
#include "../src/addons.c"
#include <assert.h>

// O DOBRO DE TRANSPORTE: captura o pedido exato que o worker emite.
static char capturado[4096];
static int nCapturas;
char *rede_baixar(const char *url, int seconds) {
  (void)seconds;
  if (strstr(url, "/manifest.json")) return NULL;
  snprintf(capturado, sizeof capturado, "%s", url);
  nCapturas++;
  return strdup("{\"streams\":[{\"url\":\"https://fixture.invalid/v.mp4\"}]}");
}
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *st) {
  (void)headers; *st = 200; return rede_baixar(url, seconds);
}

int main(int argc, char **argv) {
  assert(argc == 3);   // <vid> <tipo>
  const char *vid = argv[1], *tipo = argv[2];
  // O estagio 1 roda noutro processo, mas a tabela de ids longos e da sessao.
  // Recria aqui o registro deterministico do caso CNCVerse real: no aparelho
  // parser e worker vivem no MESMO processo. Se argv trouxer o apelido errado
  // (ou o corte legado), a URL emitida continua errada e a assercao falha.
  { char apelido[64];
    assert(idcanal_curto("cnc:VG9vbml4OjpodHRwczovL3Rvb25peC5ib25kL3Nob3cvZG9yYWVtb24vMC8x",
                         apelido, sizeof apelido)); }
  nAddon = 1; memset(addon, 0, sizeof addon);
  strcpy(addon[0].nome, "Ficticio");
  strcpy(addon[0].base, "https://fixture.invalid");
  addon[0].ativo = addon[0].fonte = 1;
  // manifesto sintetico: recurso stream para todos os tipos; o vid vem do
  // proprio catalogo do addon, como no fluxo real.
  strcpy(addon[0].streamTipos, "|series|movie|tv|");
  // Prefixos declarados obrigam o worker a expandir o apelido antes de aceitar
  // o addon; sem isso so o caso CNCVerse falharia mesmo com a URL correta.
  strcpy(addon[0].streamPref[0], "cnc:");
  strcpy(addon[0].streamPref[1], "kartoons:");
  strcpy(addon[0].streamPref[2], "kitsu:");
  addon[0].nStreamPref = 3;
  addons_definir_origem(addon[0].base);

  addons_buscar(vid, tipo);
  assert(fioVivo);
  pthread_join(fio, NULL); fioVivo = 0;
  assert(nCapturas >= 1);
  printf("%s\n", capturado);   // o pedido REALMENTE emitido, capturado no transporte
  return 0;
}
