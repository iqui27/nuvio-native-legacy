// Testes da Onda 3 Lote A: saude individual (add-ons + 4 debrids),
// quarentena 24h + Retomar em 1 clique, paridade no Nuvio Sense, paginacao e sessao.
#include "../src/sensesaude.h"
#include "../src/addonstats.h"
#include "../src/addons.h"
#include "../src/debrid.h"
#include "../src/farolacao_addon.h"
#include "../src/farolanel.h"
#include "../src/farolconsent.h"
#include "../src/faroltexto.h"
#include "../src/lembrete.h"
#include "../src/rede.h"
#include "../src/senseacao.h"
#include "../src/catalogo.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static time_t mockAgora = 1800000000;
time_t debrid_test_time(time_t *dst) {
  if (dst) *dst = mockAgora;
  return mockAgora;
}
static time_t relogioAddon(void) { return mockAgora; }
static long long relogioSense(void) { return (long long)mockAgora; }

// ------------------------------------------------ mocks de estado -----------
static int mockPerfilId = 1;
static int mockPerfilAddons = 1;
static uint64_t mockSessaoGen = 1;
static int mockConsent = FAROL_CONSENT_SIM;
static int mockOffline = 0;
static unsigned mockRedeSeq = 1;
static int mockPrazoMs = -1; // -1 = todos/instantaneo -> ref visual 5000 ms
static unsigned mockAddonsVer = 1;
static int mockListaPerfil = 1;
static AddonSaudeRef mockAddons[16];
static int mockAddonsN = 0;
static int mockForcarFalhaCopiar = 0;

static int mockHttpSenseCalls = 0;
static int mockHttpContaCalls = 0;
static int mockTbCheckCached = 0;
static int mockTbMylistFail = 0;
static int mockAdBadKey = 0;
static int mockPmNoPlan = 0;

int perfis_ativo(void) { return mockPerfilId; }
int perfis_ativo_addons(void) { return mockPerfilAddons; }
uint64_t perfis_sessao_geracao(void) { return mockSessaoGen; }
int farolconsent_estado(void) { return mockConsent; }
int perfil_infantil_ativo(void) { return 0; }
int perfil_ajustes_travados(int idx) { (void)idx; return 0; }
int seguro_perfil_ativo(void) { return 0; }
int rede_saude_offline(void) { return mockOffline; }
unsigned rede_saude_seq(void) { return mockRedeSeq; }
int ajustes_fonte_prazo_ms(void) { return mockPrazoMs; }
const char *ajustes_tmdb_idioma(void) { return "pt-BR"; }
const char *app_tela_nome(void) { return "home"; }

unsigned addons_versao(void) { return mockAddonsVer; }
int addons_perfil_da_lista(void) { return mockListaPerfil; }
int addons_saude_copiar(AddonSaudeRef *out, int max, unsigned versao, int perfil) {
  if (mockForcarFalhaCopiar) return -1;
  if (!out || max < mockAddonsN || versao != mockAddonsVer || perfil != mockListaPerfil) return -1;
  for (int i = 0; i < mockAddonsN; i++) out[i] = mockAddons[i];
  return mockAddonsN;
}
int addons_fontes_chaves(char (*chaves)[ADDONSTATS_CHAVE_N], int max) {
  int k = 0;
  for (int i = 0; i < mockAddonsN && k < max; i++) {
    if (mockAddons[i].ativo && mockAddons[i].temFontes)
      snprintf(chaves[k++], ADDONSTATS_CHAVE_N, "%s", mockAddons[i].chave);
  }
  return k;
}
int addons_fontes_vivas_n(void) {
  int k = 0;
  for (int i = 0; i < mockAddonsN; i++) {
    if (mockAddons[i].ativo && mockAddons[i].temFontes && !farolacao_addon_isolado(mockAddons[i].chave, NULL))
      k++;
  }
  return k;
}
int addons_chave_estatistica(int i, char ch[ADDONSTATS_CHAVE_N]) {
  if (i < 0 || i >= mockAddonsN) return 0;
  snprintf(ch, ADDONSTATS_CHAVE_N, "%s", mockAddons[i].chave);
  return 1;
}
int addons_lento_isolavel(void) { return -1; }
const char *addons_nome(int i) {
  return (i >= 0 && i < mockAddonsN) ? mockAddons[i].nome : "";
}

// Stubs exigidos por farolacao_addon.c e senseacao.c
void farol_registrar_acao(int acao) { (void)acao; }
void farol_registrar_resultado(int acao, int ok) { (void)acao; (void)ok; }
char *dados_ler(const char *nome) {
  const char *d = getenv("NUVIO_DADOS");
  char p[512], *b;
  FILE *f;
  long n;
  if (!d || !nome) return NULL;
  snprintf(p, sizeof p, "%s/%s", d, nome);
  f = fopen(p, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  b = malloc((size_t)n + 1);
  if (b && n > 0 && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); fclose(f); return NULL; }
  if (b) b[n] = 0;
  fclose(f);
  return b;
}
int dados_gravar_leve(const char *nome, const char *conteudo) {
  const char *d = getenv("NUVIO_DADOS");
  char p[512];
  FILE *f;
  if (!d || !nome) return 0;
  snprintf(p, sizeof p, "%s/%s", d, nome);
  f = fopen(p, "wb");
  if (!f) return 0;
  fputs(conteudo ? conteudo : "", f);
  fclose(f);
  return 1;
}
int addons_n(void) { return mockAddonsN; }
int cat_n(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
int cat_indice_por_imdb(const char *imdb) { (void)imdb; return -1; }
int cat_copiar_item(int indice, CatItem *saida) { (void)indice; (void)saida; return 0; }
int lembrete_achar(const char *canal, time_t ini, const char *titulo) {
  (void)canal; (void)ini; (void)titulo; return -1;
}
int lembrete_alternar(const char *canal, const char *nome, const char *titulo,
                      const char *base, time_t ini, time_t fim) {
  (void)canal; (void)nome; (void)titulo; (void)base; (void)ini; (void)fim; return 0;
}
size_t nv_rec_url_copiar(char *dst, size_t tam) {
  snprintf(dst, tam, "https://rec.teste.local");
  return strlen(dst);
}
int recomenda_cabecalhos(const char **cab, char *aut, size_t na,
                         char *via, size_t nv, char *perfil, size_t np) {
  (void)cab;
  snprintf(aut, na, "Authorization: Bearer tok");
  snprintf(via, nv, "X-Nuvio-Via: nuvio");
  snprintf(perfil, np, "X-Nuvio-Perfil: 1");
  return 1;
}
void trakt_http_recusada(void) {}
void debrid_conta_recusada(int q) { (void)q; }
RedePararEstado rede_parar_trocar(int (*parar)(void *), void *u) {
  (void)parar; (void)u;
  RedePararEstado r = { NULL, NULL, 0 };
  return r;
}
int rede_pedir(const RedePedido *pedido, RedeResposta *resposta) {
  (void)pedido;
  mockHttpSenseCalls++;
  memset(resposta, 0, sizeof *resposta);
  resposta->erro = REDE_TRANSPORTE;
  return 0;
}
void rede_resposta_limpar(RedeResposta *resposta) {
  if (!resposta) return;
  free(resposta->corpo);
  free(resposta->cabecalhos);
  memset(resposta, 0, sizeof *resposta);
}
void farol_regra_marcar_debrid(const char *s, int st) { (void)s; (void)st; }
int stream_escolher_arquivo(void) { return 0; }
unsigned long long badges_detectar(const char *t) { (void)t; return 0; }
unsigned long long badges_bit(const char *id) { (void)id; return 0; }
const char *i18n(const char *s) { return s ? s : ""; }

// Rede falsa para debrid.c
char *rede_baixar_st(const char *url, int s, const char *const *cab, int *st) {
  (void)s; (void)cab;
  if (strstr(url, "real-debrid.com/rest/1.0/user")) {
    mockHttpContaCalls++;
    *st = 200;
    return strdup("{\"type\":\"premium\",\"premium\":10,\"expiration\":\"2030-01-01T00:00:00.000Z\"}");
  }
  if (strstr(url, "api.torbox.app/v1/api/user/me")) {
    mockHttpContaCalls++;
    *st = 200;
    return strdup("{\"success\":true,\"data\":{\"plan\":1,\"premium_expires_at\":\"2030-01-01T00:00:00.000Z\"}}");
  }
  if (strstr(url, "api.torbox.app/v1/api/torrents/checkcached")) {
    mockTbCheckCached++;
    *st = 200;
    return strdup("{\"success\":true,\"error\":null,\"data\":[]}"); // fora de cache
  }
  if (strstr(url, "api.torbox.app/v1/api/torrents/mylist")) {
    if (mockTbMylistFail) { *st = 502; return NULL; }
    *st = 200;
    return strdup("{\"success\":true,\"data\":[]}");
  }
  if (strstr(url, "api.alldebrid.com/v4/user")) {
    mockHttpContaCalls++;
    *st = 200;
    if (mockAdBadKey)
      return strdup("{\"status\":\"error\",\"error\":{\"code\":\"AUTH_BAD_APIKEY\",\"message\":\"bad\"}}");
    return strdup("{\"status\":\"success\",\"data\":{\"user\":{\"isPremium\":true,\"premiumUntil\":1900000000}}}");
  }
  *st = 404;
  return strdup("{}");
}

char *rede_postar_st(const char *url, int s, const char *const *cab, const char *corpo, int *st) {
  (void)s; (void)cab; (void)corpo;
  if (strstr(url, "premiumize.me/api/account/info")) {
    mockHttpContaCalls++;
    *st = 200;
    if (mockPmNoPlan) return strdup("{\"status\":\"error\",\"message\":\"Account not premium.\"}");
    return strdup("{\"status\":\"success\",\"premium_until\":1900000000}");
  }
  *st = 404;
  return strdup("{}");
}

char *rede_colocar_st(const char *url, int s, const char *const *cab, const char *corpo, int *st) {
  (void)url; (void)s; (void)cab; (void)corpo;
  *st = 200;
  return strdup("{\"success\":true}");
}

static void limparTudo(void) {
  const char *d = getenv("NUVIO_DADOS");
  char p[512];
  if (d) {
    snprintf(p, sizeof p, "%s/fonte-quarentena.txt", d);
    unlink(p);
  }
  mockAgora = 1800000000;
  mockPerfilId = 1;
  mockPerfilAddons = 1;
  mockSessaoGen = 1;
  mockConsent = FAROL_CONSENT_SIM;
  mockOffline = 0;
  mockRedeSeq = 1;
  mockPrazoMs = -1;
  mockAddonsVer++;
  mockListaPerfil = 1;
  mockAddonsN = 0;
  mockForcarFalhaCopiar = 0;
  mockHttpSenseCalls = 0;
  mockHttpContaCalls = 0;
  mockTbCheckCached = 0;
  mockTbMylistFail = 0;
  mockAdBadKey = 0;
  mockPmNoPlan = 0;
  memset(mockAddons, 0, sizeof mockAddons);
  addonstats_zerar();
  addonstats_isolar_zerar();
  addonstats_relogio(relogioAddon);
  debrid_esquecer();
  debrid_abrir_sessao(1);
  senseacao_teste_rede_desligada(0);
  senseacao_teste_relogio(relogioSense);
  senseacao_iniciar();
}

static void defAddon(int i, const char *nome, const char *chave, int ativo, int temFontes) {
  memset(&mockAddons[i], 0, sizeof mockAddons[i]);
  snprintf(mockAddons[i].nome, sizeof mockAddons[i].nome, "%s", nome);
  snprintf(mockAddons[i].chave, sizeof mockAddons[i].chave, "%s", chave);
  mockAddons[i].ativo = ativo;
  mockAddons[i].temFontes = temFontes;
  if (i + 1 > mockAddonsN) mockAddonsN = i + 1;
}

static void testAddonsEstadosEMediana(void) {
  limparTudo();
  // Duplicados por nome visivel, distinguiveis pela chave opaca; 0 ms valido != sem medida
  defAddon(0, "Torrentio", "k_tor_1", 1, 1); // 0 amostras -> Sem medicao
  defAddon(1, "Torrentio", "k_tor_2", 1, 1); // 0 ms com resposta -> OK!
  defAddon(2, "SlowAdd",   "k_slow",  1, 1); // 3 amostras, 2/3 > 5000 ms -> Lento
  defAddon(3, "DeadAdd",   "k_dead",  1, 1); // 2 mudas seguidas -> Fora
  defAddon(4, "OffAdd",    "k_off",   0, 1); // Desligado

  addonstats_registrar("k_tor_2", 0, 1);

  addonstats_registrar("k_slow", 6000, 1);
  addonstats_registrar("k_slow", 6400, 1);
  addonstats_registrar("k_slow", 120,  1); // respostas ordenadas: [120, 6000, 6400] -> mediana 6000

  addonstats_registrar("k_dead", 400, 0);
  addonstats_registrar("k_dead", 500, 0);

  SenseSaudeLinha linhas[16];
  unsigned rev1 = 0, rev2 = 0;
  int n = sensesaude_listar(linhas, 16, &rev1);
  assert(n == 5 + DEBRID_N);

  assert(strcmp(linhas[0].chave, "k_tor_1") == 0);
  assert(linhas[0].estado == SENSE_SAUDE_SEM_MEDIDA);
  assert(linhas[0].amostras == 0 && linhas[0].respostas == 0);

  assert(strcmp(linhas[1].chave, "k_tor_2") == 0);
  assert(linhas[1].estado == SENSE_SAUDE_OK);
  assert(linhas[1].amostras == 1 && linhas[1].respostas == 1 && linhas[1].medianaMs == 0);

  assert(strcmp(linhas[2].chave, "k_slow") == 0);
  assert(linhas[2].estado == SENSE_SAUDE_LENTO);
  assert(linhas[2].medianaMs == 6000 && linhas[2].respostas == 3);

  assert(strcmp(linhas[3].chave, "k_dead") == 0);
  assert(linhas[3].estado == SENSE_SAUDE_FORA);
  assert(linhas[3].respostas == 0);

  assert(strcmp(linhas[4].chave, "k_off") == 0);
  assert(linhas[4].estado == SENSE_SAUDE_DESLIGADO);

  // Prazo maior (10s) muda k_slow para OK e altera revisao
  mockPrazoMs = 10000;
  n = sensesaude_listar(linhas, 16, &rev2);
  assert(linhas[2].estado == SENSE_SAUDE_OK);
  assert(rev2 != rev1);

  // D8-19: sem internet, nenhum servico em uso fica "Fora do ar", "Lento" ou
  // "OK" por medida velha; todos viram SEM INTERNET.
  mockOffline = 1;
  mockRedeSeq++;
  n = sensesaude_listar(linhas, 16, &rev2);
  for (int i = 0; i < 4; i++) assert(linhas[i].estado == SENSE_SAUDE_OFFLINE);
  assert(sensesaude_situacao(linhas, n, 1, NULL) == SENSE_SAUDE_SIT_OFFLINE);
  assert(linhas[4].estado == SENSE_SAUDE_DESLIGADO); // desligado continua desligado
  mockOffline = 0;

  // Divergencia de perfil nao expoe lista do perfil anterior
  mockPerfilAddons = 2;
  mockListaPerfil = 1;
  n = sensesaude_listar(linhas, 16, &rev2);
  assert(n == DEBRID_N);
  for (int i = 0; i < n; i++) assert(linhas[i].origem == SENSE_SAUDE_DEBRID);

  // Falha de copia em ambas tentativas degrada de forma segura sem add-ons
  mockPerfilAddons = 1;
  mockForcarFalhaCopiar = 1;
  n = sensesaude_listar(linhas, 16, &rev2);
  assert(n == DEBRID_N);
}

static void testDebridsReaisEContratos(void) {
  limparTudo();
  SenseSaudeLinha linhas[8];
  unsigned rev = 0;
  DebridSaude ds;

  // Todos nao configurados
  assert(sensesaude_listar(linhas, 8, &rev) == DEBRID_N);
  for (int i = 0; i < DEBRID_N; i++) {
    assert(linhas[i].origem == SENSE_SAUDE_DEBRID);
    assert(linhas[i].estado == SENSE_SAUDE_NAO_CONFIGURADO);
    assert(linhas[i].quarentena == 0 && linhas[i].restamS == 0);
  }

  // TorBox via mylist (ok) + checkcached uncached (FORA nao pode derrubar provedor!)
  debrid_definir_chave("torbox", "tb-key-1");
  int st = 0;
  char *body = debrid_tb_mylist(0, 1, 0, 0, &st);
  free(body);
  assert(st == 200);
  char dummyUrl[256] = "";
  int fora = 0;
  int r = debrid_resolver_servico_cache(DEBRID_TB, "deadbeef01", 0, dummyUrl, sizeof dummyUrl, &fora);
  assert(r == 0 && fora == 1);
  assert(debrid_saude_copiar(DEBRID_TB, &ds) && ds.amostras == 3 && ds.falhasSeguidas == 0);
  // Segunda busca em cache dentro do TTL de conta so registra o checkcached (cache hit de conta nao suja)
  r = debrid_resolver_servico_cache(DEBRID_TB, "deadbeef02", 0, dummyUrl, sizeof dummyUrl, &fora);
  assert(r == 0 && fora == 1);
  assert(debrid_saude_copiar(DEBRID_TB, &ds) && ds.amostras == 4 && ds.falhasSeguidas == 0 && mockHttpContaCalls == 1);

  // 2 falhas 502 reais -> Fora, mas quarentena continua 0
  mockTbMylistFail = 1;
  body = debrid_tb_mylist(0, 1, 0, 0, &st);
  free(body);
  body = debrid_tb_mylist(0, 1, 0, 0, &st);
  free(body);
  assert(sensesaude_listar(linhas, 8, &rev) == DEBRID_N);
  assert(linhas[DEBRID_TB].estado == SENSE_SAUDE_FORA);
  assert(linhas[DEBRID_TB].quarentena == 0 && linhas[DEBRID_TB].restamS == 0);

  // Troca de chave zera janela
  debrid_definir_chave("torbox", "tb-key-2");
  assert(debrid_saude_copiar(DEBRID_TB, &ds) && ds.amostras == 0);

  // RD: 2 chamadas dentro do TTL de 300s -> so 1 amostra real (acerto do cache nao suja)
  mockHttpContaCalls = 0;
  debrid_definir_chave("realdebrid", "rd-key-1");
  char msg[64] = "", dt[32] = "";
  assert(debrid_testar_conta(DEBRID_RD, msg, sizeof msg, dt, sizeof dt) == 1);
  assert(debrid_testar_conta(DEBRID_RD, msg, sizeof msg, dt, sizeof dt) == 1);
  assert(mockHttpContaCalls == 1);
  assert(debrid_saude_copiar(DEBRID_RD, &ds) && ds.amostras == 1 && ds.respostas == 1);

  // Premiumize sem plano -> Fora; AllDebrid valid -> OK, AUTH_BAD_APIKEY -> Fora
  mockPmNoPlan = 1;
  debrid_definir_chave("premiumize", "pm-key-1");
  assert(debrid_testar_conta(DEBRID_PM, msg, sizeof msg, dt, sizeof dt) == 0);
  debrid_definir_chave("alldebrid", "ad-key-1");
  assert(debrid_testar_alldebrid(msg, sizeof msg, dt, sizeof dt) == 1);
  assert(debrid_saude_copiar(DEBRID_AD, &ds) && ds.amostras == 1 && ds.respostas == 1);
  // AllDebrid shares the unified 300s account-check cache with debrid_testar_conta.
  mockAgora += 301;
  mockAdBadKey = 1;
  assert(debrid_testar_alldebrid(msg, sizeof msg, dt, sizeof dt) == 0);

  assert(sensesaude_listar(linhas, 8, &rev) == DEBRID_N);
  assert(linhas[DEBRID_PM].estado == SENSE_SAUDE_FORA);
  assert(linhas[DEBRID_AD].estado == SENSE_SAUDE_FORA);
  assert(linhas[DEBRID_RD].estado == SENSE_SAUDE_OK);

  // Debrid lento (2/3 acima de 5000 ms)
  debrid_saude_registrar_teste(DEBRID_TB, 6200, 1, 0, 0);
  debrid_saude_registrar_teste(DEBRID_TB, 6100, 1, 0, 0);
  debrid_saude_registrar_teste(DEBRID_TB, 150,  1, 0, 0);
  assert(sensesaude_listar(linhas, 8, &rev) == DEBRID_N);
  assert(linhas[DEBRID_TB].estado == SENSE_SAUDE_LENTO);
  assert(linhas[DEBRID_TB].medianaMs == 6100);

  // Nova sessao de perfil limpa observacoes mesmo antes de trocar chaves locais
  debrid_abrir_sessao(99);
  assert(debrid_saude_copiar(DEBRID_TB, &ds) && ds.amostras == 0);
}

static void testSituacao(void) {
  SenseSaudeLinha l[3];
  SenseSaudeConta c;
  memset(l, 0, sizeof l);
#define SIT(a, b, d, off) (l[0].estado = (a), l[1].estado = (b), l[2].estado = (d), sensesaude_situacao(l, 3, (off), &c))
  assert(SIT(SENSE_SAUDE_OK, SENSE_SAUDE_OK, SENSE_SAUDE_DESLIGADO, 0) == SENSE_SAUDE_SIT_TUDO_CERTO);
  assert(c.total == 2 && c.ok == 2 && c.iFora == -1 && c.iLento == -1);
  // O defeito: todos sem conexao caia em "Sem problemas no que foi medido"
  assert(SIT(SENSE_SAUDE_OFFLINE, SENSE_SAUDE_OFFLINE, SENSE_SAUDE_OFFLINE, 0) == SENSE_SAUDE_SIT_OFFLINE);
  assert(SIT(SENSE_SAUDE_OK, SENSE_SAUDE_FORA, SENSE_SAUDE_OK, 1) == SENSE_SAUDE_SIT_OFFLINE);
  assert(SIT(SENSE_SAUDE_DESLIGADO, SENSE_SAUDE_NAO_CONFIGURADO, SENSE_SAUDE_DESLIGADO, 1) == SENSE_SAUDE_SIT_OFFLINE);
  // Nada medido ainda nao e "sem problemas" (D8-20)
  assert(SIT(SENSE_SAUDE_SEM_MEDIDA, SENSE_SAUDE_SEM_MEDIDA, SENSE_SAUDE_DESLIGADO, 0) == SENSE_SAUDE_SIT_SEM_MEDIDAS);
  assert(SIT(SENSE_SAUDE_OK, SENSE_SAUDE_SEM_MEDIDA, SENSE_SAUDE_DESLIGADO, 0) == SENSE_SAUDE_SIT_PARCIAL);
  assert(SIT(SENSE_SAUDE_DESLIGADO, SENSE_SAUDE_NAO_CONFIGURADO, SENSE_SAUDE_DESLIGADO, 0) == SENSE_SAUDE_SIT_VAZIO);
  assert(SIT(SENSE_SAUDE_LENTO, SENSE_SAUDE_FORA, SENSE_SAUDE_OK, 0) == SENSE_SAUDE_SIT_PROBLEMAS);
  assert(c.lento == 1 && c.iLento == 0 && c.fora == 1 && c.iFora == 1);
  // Isolado conta como fora; sem internet, nao
  l[2].quarentena = 1;
  assert(SIT(SENSE_SAUDE_OK, SENSE_SAUDE_OK, SENSE_SAUDE_OK, 0) == SENSE_SAUDE_SIT_PROBLEMAS && c.iFora == 2);
  l[2].estado = SENSE_SAUDE_OFFLINE;
  assert(!sensesaude_linha_fora(&l[2]));
#undef SIT
}

static void testQuarentenaBoundaryERetomar(void) {
  limparTudo();
  defAddon(0, "Alpha", "ch_a", 1, 1);
  defAddon(1, "Beta",  "ch_b", 1, 1);

  assert(farolacao_addon_isolar("ch_a") == FAAD_OK);
  mockAgora += 86399;
  SenseSaudeLinha linhas[8];
  unsigned rev1 = 0, rev2 = 0;
  int n = sensesaude_listar(linhas, 8, &rev1);
  assert(n == 2 + DEBRID_N);
  assert(linhas[0].quarentena == 1 && linhas[0].restamS == 1);

  // Guarda do ultimo add-on ativo de fontes nao permite isolar ch_b
  assert(farolacao_addon_isolar("ch_b") == FAAD_UNICO);

  // Expiracao exata em 86400 s
  mockAgora += 1;
  n = sensesaude_listar(linhas, 8, &rev2);
  assert(linhas[0].quarentena == 0 && linhas[0].restamS == 0);
  assert(rev1 != rev2);

  // Retomar em 1 clique
  assert(farolacao_addon_isolar("ch_a") == FAAD_OK);
  assert(sensesaude_retomar_addon("ch_a") == 1);
  n = sensesaude_listar(linhas, 8, &rev1);
  assert(linhas[0].quarentena == 0);
}

static void testSensePaginacaoParidadeESessao(void) {
  limparTudo();
  // 10 add-ons + 1 debrid em uso = 11 linhas -> 2 paginas (8 + 3). Os debrids sem
  // conta ficam de fora do painel (D8-09), embora sigam no snapshot.
  for (int i = 0; i < 10; i++) {
    char nm[32], ch[32];
    snprintf(nm, sizeof nm, "Addon %02d", i);
    snprintf(ch, sizeof ch, "ch_p_%02d", i);
    defAddon(i, nm, ch, 1, 1);
    addonstats_registrar(ch, (unsigned)(100 + i * 20), 1);
  }
  assert(farolacao_addon_isolar("ch_p_00") == FAAD_OK);
  debrid_definir_chave("torbox", "tb-live");
  debrid_saude_registrar_teste(DEBRID_TB, 140, 1, 0, 0);

  SenseSaudeLinha snap[20];
  unsigned rev = 0;
  int nSnap = sensesaude_listar(snap, 20, &rev);
  assert(nSnap == 14);

  SenseResposta r;
  memset(&r, 0, sizeof r);
  uint64_t g = senseacao_pedir("saúde dos add-ons");
  assert(g != 0 && mockHttpSenseCalls == 0);
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO);
  assert(r.usouServidor == 0 && strcmp(r.intencao, "saude") == 0);
  assert(senseacao_pagina_total() == 2 && senseacao_pagina_atual() == 0);
  assert(r.nBlocos >= 2);
  assert(r.blocos[0].tipo == SENSE_B_FICHA && r.blocos[0].nFatos == 8);
  // Nomes e ordem coincidem exatamente com o snapshot
  for (int i = 0; i < 8; i++)
    assert(strcmp(r.blocos[0].fatos[i][0], snap[i].nome) == 0);
  // Quarentena NAO e executada automaticamente (exige OK explicito)
  assert(r.blocos[1].tipo == SENSE_B_ACAO);
  assert(r.blocos[1].acaoTipo == SENSE_AC_RETOMAR_ADDON);
  assert(r.blocos[1].acaoExecutada == 0);
  assert(farolacao_addon_isolado("ch_p_00", NULL) == 1);

  // Navega pelas paginas (8 + 3)
  assert(senseacao_pagina_mover(-1) == 0);
  assert(senseacao_pagina_mover(1) == 1);
  assert(senseacao_pagina_atual() == 1);
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO);
  assert(r.blocos[0].nFatos == 3 && strcmp(r.blocos[0].fatos[0][0], snap[8].nome) == 0);
  assert(strcmp(r.blocos[0].fatos[2][0], "TorBox") == 0);
  assert(senseacao_pagina_mover(1) == 0);

  // Volta para pagina 0 e retoma addon manualmente
  assert(senseacao_pagina_mover(-1) == 1);
  assert(senseacao_retomar_addon("ch_p_00") == 1);
  assert(farolacao_addon_isolado("ch_p_00", NULL) == 0);
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO);
  assert(r.nBlocos == 1); // nenhum isolado nesta pagina agora

  // "como estao meus add-ons"
  g = senseacao_pedir("como estão meus add-ons?");
  assert(g != 0 && mockHttpSenseCalls == 0);
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO && strcmp(r.intencao, "saude") == 0);

  // "qual debrid esta lento" -> nenhum lento -> FT_SENSE_SAUDE_NENHUM_LENTO
  g = senseacao_pedir("qual debrid está lento?");
  assert(g != 0 && mockHttpSenseCalls == 0);
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO && strcmp(r.intencao, "saude_debrid") == 0);
  assert(r.blocos[0].nFatos == DEBRID_N);
  assert(strstr(r.fala, FT_SENSE_SAUDE_NENHUM_LENTO) != NULL);

  // Mede a janela lenta sem reaproveitar as amostras do cenário anterior.
  debrid_saude_registrar_teste(DEBRID_TB, 0, -1, 0, 0);
  debrid_saude_registrar_teste(DEBRID_TB, 6200, 1, 0, 0);
  debrid_saude_registrar_teste(DEBRID_TB, 6300, 1, 0, 0);
  debrid_saude_registrar_teste(DEBRID_TB, 6400, 1, 0, 0);
  g = senseacao_pedir("qual debrid esta lento");
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO);
  assert(strstr(r.fala, "TorBox") != NULL && strstr(r.fala, FT_SENSE_SAUDE_LENTO) != NULL);

  // Configurado sem medicoes -> FT_SENSE_SAUDE_SEM_MEDIDA
  debrid_definir_chave("torbox", "tb-sem-medida");
  g = senseacao_pedir("qual debrid esta lento");
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO);
  assert(strstr(r.fala, FT_SENSE_SAUDE_SEM_MEDIDA) != NULL);

  // Sem internet: nem "nenhum lento" nem "sem medida"
  mockOffline = 1;
  g = senseacao_pedir("qual debrid esta lento");
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO);
  assert(strcmp(r.fala, FT_SENSE_SAUDE_OFFLINE) == 0);
  // A internet volta com a Saude aberta: a lista se refaz
  mockOffline = 0;
  mockRedeSeq++;
  senseacao_saude_atualizar();
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO);
  assert(strstr(r.fala, FT_SENSE_SAUDE_SEM_MEDIDA) != NULL);

  // Troca de perfil/sessao invalida estado do Sense e paginacao
  mockSessaoGen++;
  assert(senseacao_estado(&r) == SENSE_EST_LIVRE);
  assert(senseacao_pagina_total() == 0);
}

int main(void) {
  testAddonsEstadosEMediana();
  testDebridsReaisEContratos();
  testSituacao();
  testQuarentenaBoundaryERetomar();
  testSensePaginacaoParidadeESessao();
  printf("sense_saude: tudo ok\n");
  return 0;
}
