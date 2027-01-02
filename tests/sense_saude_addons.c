// Teste de integracao do snapshot real de addons_saude_copiar + sensesaude_listar
// contra src/addons.c (via addonslista.c). Confere nomes duplicados, limpeza de
// controles, ausencia de vazamento de URL/credencial, divergencia de versao/perfil
// e paridade da chave estatistica com addonstats.
#define rede_baixar_st fixture_download_st
#define rede_baixar fixture_download
#define NV_TEST_REDE_PEDIR_OVERLAY 1
#define NV_TEST_REDE_BAIXAR_ST_OVERLAY 1
#define NV_TEST_REDE_BAIXAR_MEDIDO_OVERLAY 1
#define main addonslista_fixture_main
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
#include "farolacao_addon.h"
#include "ilhaacao.h"
#include "sensesaude.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

char *dados_ler(const char *nome) { (void)nome; return NULL; }
void farol_registrar_acao(int acao) { (void)acao; }
void farol_registrar_resultado(int acao, int ok) { (void)acao; (void)ok; }
void ilhaacao_feita(const IlhaAcao *a) { (void)a; }
void debrid_contexto_capturar(DebridContexto *k) { if (k) memset(k, 0, sizeof *k); }
void debrid_contexto_entrar(const DebridContexto *k) { (void)k; }
void debrid_contexto_sair(void) {}
int stream_fonte_disponivel(const Stream *f) { return f && f->url[0]; }

char *rede_baixar(const char *url, int seconds) {
  (void)seconds;
  if (strstr(url, "/manifest.json"))
    return strdup("{\"resources\":[{\"name\":\"stream\",\"types\":[\"movie\"],\"idPrefixes\":[\"tt\"]}]}");
  return strdup("{\"streams\":[]}");
}
char *rede_baixar_medido_controle(const char *url, int segundos, const char *const *cabecalhos,
                                  const RedeControle *controle, RedeMedida *medida) {
  (void)segundos; (void)cabecalhos; (void)controle;
  memset(medida, 0, sizeof *medida);
  medida->status = 200;
  return rede_baixar(url, 5);
}
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *status) {
  (void)seconds; (void)headers;
  *status = 200;
  return rede_baixar(url, 5);
}

static int perfAtivoAddons = 1;
int perfis_ativo_addons(void) { return perfAtivoAddons; }

int main(void) {
  AddonRemoto list[2];
  AddonSaudeRef refs[4];
  SenseSaudeLinha saude[16];
  char ch0[ADDONSTATS_CHAVE_N], ch1[ADDONSTATS_CHAVE_N];
  unsigned rev = 0;

  perfAtivoAddons = 1;
  addons_marcar_da_conta(1);
  memset(list, 0, sizeof list);
  // Mesmo nome visivel, URLs e credenciais diferentes, caracteres de controle no nome
  snprintf(list[0].nome, sizeof list[0].nome, "Torrentio\n\tPro");
  snprintf(list[0].url, sizeof list[0].url, "https://a.example.test/segredo-token-A/manifest.json");
  list[0].ativo = 1;
  snprintf(list[1].nome, sizeof list[1].nome, "Torrentio\n\tPro");
  snprintf(list[1].url, sizeof list[1].url, "https://b.example.test/segredo-token-B/manifest.json");
  list[1].ativo = 1;

  assert(addons_definir_lista(list, 2));
  addons_manifesto_lido(0, "{\"resources\":[{\"name\":\"stream\",\"types\":[\"movie\"],\"idPrefixes\":[\"tt\"]}]}");
  addons_manifesto_lido(1, "{\"resources\":[{\"name\":\"stream\",\"types\":[\"movie\"],\"idPrefixes\":[\"tt\"]}]}");

  assert(addons_chave_estatistica(0, ch0));
  assert(addons_chave_estatistica(1, ch1));
  assert(strcmp(ch0, ch1) != 0);

  unsigned ver = addons_versao();
  assert(addons_saude_copiar(refs, 4, ver, 1) == 2);
  assert(addons_saude_copiar(refs, 4, ver + 1u, 1) == -1); // versao errada
  assert(addons_saude_copiar(refs, 4, ver, 2) == -1);      // perfil errado
  assert(addons_saude_copiar(refs, 1, ver, 1) == -1);      // nao cabe
  assert(strcmp(refs[0].nome, "Torrentio  Pro") == 0);
  assert(strcmp(refs[1].nome, "Torrentio  Pro") == 0);
  assert(strcmp(refs[0].chave, ch0) == 0);
  assert(strcmp(refs[1].chave, ch1) == 0);
  assert(strstr(refs[0].chave, "segredo") == NULL);
  assert(strstr(refs[0].nome, "segredo") == NULL);
  assert(refs[0].temFontes == 1);

  addonstats_registrar(ch0, 90, 1);
  addonstats_registrar(ch1, 200, 0);
  addonstats_registrar(ch1, 200, 0);

  int n = sensesaude_listar(saude, 16, &rev);
  assert(n == 2 + 4);
  assert(saude[0].origem == SENSE_SAUDE_ADDON && saude[1].origem == SENSE_SAUDE_ADDON);
  assert(strcmp(saude[0].chave, ch0) == 0 && saude[0].estado == SENSE_SAUDE_OK && saude[0].medianaMs == 90);
  assert(strcmp(saude[1].chave, ch1) == 0 && saude[1].estado == SENSE_SAUDE_FORA);

  // Troca de perfil sem nova lista nao vaza add-ons do perfil antigo
  perfAtivoAddons = 2;
  n = sensesaude_listar(saude, 16, &rev);
  assert(n == 4); // somente os 4 provedores debrid
  for (int i = 0; i < n; i++) assert(saude[i].origem == SENSE_SAUDE_DEBRID);

  printf("sense_saude_addons: tudo ok\n");
  return 0;
}
