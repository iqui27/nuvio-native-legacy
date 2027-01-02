// CONTA IPTV DESLIGADA E FRESCOR: a fonte dela aparece em Gerenciar fontes sem
// data (nada foi buscado), e isso nao pode fazer guia_carregar recarregar tudo.
// guia_carregar roda ao abrir o Guia, o mini guia e cada canal.
//
// O fio e de verdade (guia_carregar -> fioGuia -> drenarCarga).
#include <pthread.h>
#define main guiacache_main
#include "guiacache.c"
#undef main

// O que guia_carregar toca alem do guia: sem fileira na Home e sem rede de EPG.
int cat_n_fileiras(void) { return 0; }
const CatFileira *cat_fileira(int i) { (void)i; return NULL; }
void m3u_fonte_recarregar(unsigned id) { (void)id; }
int ajustes_guia_dias(void) { return 1; }
char *rede_baixar_bin_medido_controle(const char *u, int s, const char *const *c, const RedeControle *ct,
                                      long *tam, RedeMedida *m) {
  (void)u; (void)s; (void)c; (void)ct; (void)m; if (tam) *tam = 0; return NULL;
}
static void esperar(void) { struct timespec p = {0, 200000}; nanosleep(&p, NULL); }

static int falhou;
#define CHECK(c, m) do { int ok_ = !!(c); printf("%s: %s\n", ok_ ? "PASS" : "FAIL", m); if (!ok_) falhou = 1; } while (0)

static void concluir(void) {
  while (!atomic_load_explicit(&pendPronto, memory_order_acquire)) esperar();
  drenarCarga();
}
// Uma chamada como a do app; devolve 1 se ela disparou uma carga.
static int chamar(void) {
  guia_carregar();
  if (!fioVivo) return 0;
  concluir();
  return 1;
}
static int cargasEm(int n) { int k = 0; while (n--) k += chamar(); return k; }

static void sessaoNova(void) {
  resetPublished();
  estado = G_PARADO; cacheLido = 0; recarregarPend = 0; assinaturaPublicada = 0;
}

// A lista guardada da conta, gravada pelo caminho de verdade.
static void semearConta(void) {
  GCru c = {0};
  int fl;
  stagingZerar(); sTeto = 30000;
  cargaSnapshotStamp = catsnap_refresh_stamp(perfis_ativo());
  fl = sFonteChave("xt", LTV_XTREAM, "Xtream", "");
  assert(fl >= 0);
  c.id = "xtream:1"; c.nome = "Canal da conta"; c.grupo = "Grupo"; c.numero = 1;
  c.logo = c.desc = c.epgId = c.tvgNome = c.url = c.ua = c.ref = "";
  sGrupoInfo(fl, "Grupo", 1);
  assert(sCanalAdd(fl, &c));
  adotarStaging(); cacheGravar();
}

int main(int argc, char **argv) {
  assert(argc == 2);
  dados_iniciar(argv[1]);
  xtOk = 1; xtFora = XT_SEM_RESPOSTA;

  xtInativa = 1;
  sessaoNova();
  CHECK(chamar() == 1 && estado == G_PRONTO && nLtvF == 1 && !nCanais, "so a conta desligada: a primeira carga conclui, sem falha");
  CHECK(ltvF[0].atualizada == 0, "fonte desligada nao ganha data de atualizacao");
  CHECK(cargasEm(5) == 0, "so a conta desligada, sem lista guardada: 0 recargas em 5 chamadas");

  xtInativa = 0; semearConta(); xtInativa = 1;
  sessaoNova();
  (void)chamar();
  CHECK(cargasEm(5) == 0 && !nCanais, "so a conta desligada, com lista guardada: 0 recargas em 5 chamadas");

  // Desligar sem limpar a lista antes: os canais dela saem.
  xtInativa = 0; sessaoNova(); assert(cacheLer() && temCanal("Canal da conta"));
  xtInativa = 1;
  CHECK(chamar() == 1 && !temCanal("Canal da conta"), "a lista da conta desligada sai da tela");

  // Religar: a lista guardada volta mesmo com a rede fora.
  xtInativa = 0; guia_recarregar(0);
  CHECK(chamar() == 1 && temCanal("Canal da conta"), "religar a conta le a lista guardada");

  // Com outra fonte ligada.
  xtInativa = 1;
  assert(ltv_urls_adicionar(LTV_URL_M3U, "Lista A", "https://a.invalid/l.m3u") >= 0);
  fixtureM3uBody = "#EXTM3U\n#EXTINF:-1,Canal A\nhttps://s.invalid/1\n";
  sessaoNova();
  CHECK(chamar() == 1 && nLtvF == 2 && nCanais == 1 && temCanal("Canal A"), "conta desligada e outra fonte ligada");
  CHECK(cargasEm(5) == 0, "conta desligada e outra fonte: 0 recargas em 5 chamadas");

  // O frescor da fonte ligada continua valendo.
  for (int i = 0; i < nLtvF; i++) if (ltvF[i].tipo == LTV_M3U) ltvF[i].atualizada = 1;
  CHECK(chamar() == 1, "fonte ligada vencida ainda recarrega");

  // Fonte ligada que nao responde continua sendo falha e tenta de novo.
  fixtureM3uBody = NULL;
  sessaoNova(); guia_limpar_lista(); concluir();
  CHECK(chamar() == 1 && estado == G_FALHOU && chamar() == 1, "fonte ligada sem resposta segue como falha e tenta de novo");

  // Troca de perfil: a carga que guia_atualizar dispara antes de guia_carregar
  // le as fontes desligadas e as listas por URL do perfil.
  fixtureM3uBody = "#EXTM3U\n#EXTINF:-1,Canal A\nhttps://s.invalid/1\n";
  xtInativa = 0;
  ltv_pref_carregar(perfis_ativo());
  ltv_pref("xt", 1)->desligada = 1; ltv_pref_gravar();
  ltv_pref_carregar(77); ltv_urls_carregar(77);   // o que estava na memoria era de outro perfil
  guia_abrir_sessao(); resetPublished();
  iniciarCarga(); concluir();
  CHECK(temCanal("Canal A"), "a carga antes de guia_carregar ja traz a lista por URL do perfil");
  CHECK(!ltv_fonte_ligada("xt"), "e ja sabe que a fonte desligada esta desligada");
  CHECK(cargasEm(3) == 0, "e o Guia nao precisa carregar de novo ao abrir");

  puts(falhou ? "FAIL guia_conta_desligada" : "PASS guia_conta_desligada");
  return falhou;
}
