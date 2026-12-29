// ATUALIZAR UMA FONTE SO: a rede e pedida por ela, e as outras ficam com a lista
// que tinham, no estado em que estavam. O fio e o cache em disco sao de verdade.
#include <pthread.h>
#define main guiacache_main
#include "guiacache.c"
#undef main

int cat_n_fileiras(void) { return 0; }
const CatFileira *cat_fileira(int i) { (void)i; return NULL; }
void m3u_fonte_recarregar(unsigned id) { (void)id; }
int ajustes_guia_dias(void) { return 1; }
char *rede_baixar_bin_medido_controle(const char *u, int s, const char *const *c, const RedeControle *ct,
                                      long *tam, RedeMedida *m) {
  (void)u; (void)s; (void)c; (void)ct; (void)m; if (tam) *tam = 0; return NULL;
}
static int falhou;
#define CHECK(c, m) do { int ok_ = !!(c); printf("%s: %s\n", ok_ ? "PASS" : "FAIL", m); if (!ok_) falhou = 1; } while (0)
static void concluir(void) {
  while (!atomic_load_explicit(&pendPronto, memory_order_acquire)) { struct timespec p = {0, 200000}; nanosleep(&p, NULL); }
  drenarCarga();
}
// O passo de guia_atualizar que dispara a carga pedida.
static void carregarPedido(void) { assert(recarregarPend && !fioVivo); recarregarPend = 0; iniciarCarga(); concluir(); }
static int fonteDe(const char *nome) { for (int i = 0; i < nLtvF; i++) if (!strcmp(ltvF[i].nome, nome)) return i; return -1; }
static int canalDaFonte(const char *nome, const char *canal) {
  int f = fonteDe(nome);
  for (int i = 0; i < nCanais; i++) if (canais[i].fonte == f && !strcmp(canais[i].nome, canal)) return 1;
  return 0;
}
#define LISTA(n) "#EXTM3U\n#EXTINF:-1," n "\nhttps://s.invalid/1\n"

int main(int argc, char **argv) {
  assert(argc == 2);
  dados_iniciar(argv[1]);
  ltv_pref_carregar(perfis_ativo()); ltv_urls_carregar(perfis_ativo());
  assert(ltv_urls_adicionar(LTV_URL_M3U, "Lista A", "https://a.invalid/l.m3u") >= 0);
  assert(ltv_urls_adicionar(LTV_URL_M3U, "Lista B", "https://b.invalid/l.m3u") >= 0);
  fixtureM3uBody = LISTA("Antigo");
  iniciarCarga(); concluir();
  CHECK(canalDaFonte("Lista A", "Antigo") && canalDaFonte("Lista B", "Antigo"), "as duas fontes carregam");

  fixtureM3uBody = LISTA("Novo");
  CHECK(guia_fonte_recarregar(fonteDe("Lista A")), "pede so a Lista A");
  carregarPedido();
  CHECK(canalDaFonte("Lista A", "Novo"), "a fonte pedida traz a lista nova");
  CHECK(canalDaFonte("Lista B", "Antigo") && ltvF[fonteDe("Lista B")].deCache, "a outra nao foi a rede e mantem os canais");

  // A que ja nao respondia continua marcada depois de atualizar a vizinha.
  { int b = fonteDe("Lista B"); ltvF[b].semResposta = 1; ltvF[b].saude = LTV_SAUDE_DEGRADADA; }
  guia_fonte_recarregar(fonteDe("Lista A")); carregarPedido();
  CHECK(ltvF[fonteDe("Lista B")].semResposta && ltvF[fonteDe("Lista B")].saude == LTV_SAUDE_DEGRADADA, "o aviso da outra fonte nao some");

  // A fonte pedida cai: fica a lista guardada, com o aviso.
  fixtureM3uBody = NULL;
  guia_fonte_recarregar(fonteDe("Lista A")); carregarPedido();
  CHECK(canalDaFonte("Lista A", "Novo") && ltvF[fonteDe("Lista A")].semResposta, "fonte pedida sem resposta mostra a lista salva");

  // Pedido durante uma carga: nada e cancelado, e ele vem depois.
  fixtureM3uBody = LISTA("Terceiro");
  guia_fonte_recarregar(fonteDe("Lista A")); assert(recarregarPend); recarregarPend = 0; iniciarCarga();
  guia_fonte_recarregar(fonteDe("Lista B"));
  CHECK(!cargaCancelada, "um segundo pedido nao cancela a carga em curso");
  concluir(); carregarPedido();
  CHECK(canalDaFonte("Lista A", "Terceiro") && canalDaFonte("Lista B", "Terceiro"), "os dois pedidos sao atendidos");

  // Uma carga cancelada devolve o pedido.
  fixtureM3uBody = LISTA("Quarto");
  guia_fonte_recarregar(fonteDe("Lista A")); recarregarPend = 0; iniciarCarga(); cargaCancelada = 1; recarregarPend = 1; concluir();
  carregarPedido();
  CHECK(canalDaFonte("Lista A", "Quarto") && canalDaFonte("Lista B", "Terceiro"), "o pedido sobrevive ao cancelamento");

  // O Atualizar geral continua valendo por todas.
  fixtureM3uBody = LISTA("Quinto");
  guia_fonte_recarregar(fonteDe("Lista A")); guia_recarregar(0); carregarPedido();
  CHECK(canalDaFonte("Lista A", "Quinto") && canalDaFonte("Lista B", "Quinto"), "Atualizar agora vai a rede por todas");

  // Trocar o endereco: nome, favoritos e lugar ficam.
  { char nova[LTV_CHAVE], velha[LTV_CHAVE]; LtvUrl u[LTV_URLS_MAX];
    int a = fonteDe("Lista A"); snprintf(velha, sizeof velha, "%s", ltvF[a].chave);
    snprintf(ltv_pref(velha, 1)->nome, 64, "Sala"); ltv_pref_gravar();
    favLido = 1; nFav = 1; snprintf(fav[0].chave, sizeof fav[0].chave, "%s", velha); snprintf(fav[0].id, sizeof fav[0].id, "x");
    CHECK(!guia_fonte_url_trocar(a, "ftp://x", nova, sizeof nova) && !guia_fonte_url_trocar(a, "https://b.invalid/l.m3u", nova, sizeof nova), "endereco invalido ou repetido e recusado");
    CHECK(guia_fonte_url_trocar(a, "https://nova.invalid/l.m3u", nova, sizeof nova) && strcmp(nova, velha), "o endereco novo e aceito");
    ltv_urls_copiar(u, LTV_URLS_MAX);
    CHECK(!strcmp(u[0].url, "https://nova.invalid/l.m3u") && !strcmp(u[0].nome, "Lista A"), "a lista fica no mesmo lugar");
    CHECK(ltv_pref(nova, 0) && !strcmp(ltv_pref(nova, 0)->nome, "Sala") && nFav == 1 && !strcmp(fav[0].chave, nova), "o nome e os favoritos passam para a chave nova");
    fixtureM3uBody = LISTA("Sexto"); carregarPedido();
    CHECK(canalDaFonte("Lista A", "Sexto") && canalDaFonte("Lista B", "Quinto"), "so o endereco novo vai a rede"); }

  // A primeira carga de C falha, portanto ainda nao existe lista no disco.
  assert(ltv_urls_adicionar(LTV_URL_M3U, "Lista C", "https://c.invalid/l.m3u") >= 0);
  fixtureM3uBody = NULL;
  guia_recarregar(0); carregarPedido();
  int c = fonteDe("Lista C");
  assert(c >= 0 && ltvF[c].semResposta && !ltvF[c].nCanais);
  fixtureM3uBody = LISTA("Setimo");
  guia_fonte_recarregar(fonteDe("Lista A")); carregarPedido();
  c = fonteDe("Lista C");
  CHECK(c >= 0 && ltvF[c].semResposta && !ltvF[c].nCanais,
        "atualizar A nao consulta C sem cache nem apaga seu aviso");
  guia_fonte_recarregar(c); carregarPedido();
  CHECK(canalDaFonte("Lista C", "Setimo"), "atualizar a propria C recupera seus canais");

  puts(falhou ? "FAIL guia_fonte_so" : "PASS guia_fonte_so");
  return falhou;
}
