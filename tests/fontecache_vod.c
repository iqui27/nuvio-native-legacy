// Metadados VOD: cache limitado, escopo e idade, com a busca real de addons.
// A rede aceita somente /stream/*.json; abrir video ou debrid falha o teste.
#include <assert.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>
// A entrega real tem o harness watchstate_poda.sh; aqui nao ha diario.
void wsenvio_podar(void) {}
void wsenvio_podar_addon(const char *base) { (void)base; }
#include <string.h>
#include <unistd.h>
#include "perfis.h"
#define NV_PERFIL_SESSAO_FORTE
static _Atomic uint64_t sessaoCache;
uint64_t perfis_sessao_geracao(void) { return sessaoCache; }
int perfis_sessao_atual(uint64_t g) { return g == sessaoCache; }
int perfis_sessao_travar(uint64_t g) { return perfis_sessao_atual(g); }
int perfis_sessao_tentar(uint64_t g) { return perfis_sessao_atual(g); }
void perfis_sessao_destravar(void) {}
#include "../src/fontecache.c"

// Regional provider discovery has its own harness; keep this cache fixture
// limited to its mocked addon transport.
void ondever_pedir(const char *id, int series, long tmdb) {
  (void)id; (void)series; (void)tmdb;
}

int dados_gravar_leve(const char *nome, const char *conteudo) { (void)nome; (void)conteudo; return 1; }

static _Atomic Uint32 relogio = 100000;
static _Atomic int pedidos;
static _Atomic int vizinhoEntrou, segurarVizinho, pedidosA, pedidosB;
static char longaA[950], longaB[950];
static const char *conta = "conta-a";
static int perfil = 1, fontesRede = 2, trocaNaRede;
static int nLista;
static Uint32 idadeLista;
static char pedidoAlvo[64], listaAlvo[64];
static Stream *listaAtiva;

Uint32 SDL_GetTicks(void) { return atomic_load(&relogio); }
const char *sessao_usuario(void) { return conta; }
int perfis_ativo(void) { return perfil; }
int player_carregando(void) { return 0; }
void debrid_nova_busca(void) { }
void debrid_definir_episodio(int t, int e) { (void)t; (void)e; }
int debrid_resolver_cache(const char *hash, int indice, char *url, unsigned tam, int *fora) {
  *fora = 0;
  (void)hash; (void)indice; (void)url; (void)tam;
  assert(!"cache VOD nao pode resolver debrid"); return 0;
}
const char *i18n(const char *s) { return s; }
void marco(const char *s) { (void)s; }
const char *rede_url_publica(const char *url, char *d, unsigned tam) {
  snprintf(d, tam, "%s", url); return d;
}
const char *rede_ultimo_erro(void) { return ""; }
char *rede_baixar(const char *url, int timeout);
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *status) {
  (void)headers; char *body = rede_baixar(url, seconds);
  if (status) *status = body ? 200 : 0; return body;
}
// aio transport and the in-worker manifest probe (6f0f6c5, 179148c) go
// through these; the manifest fetch is not a stream request.
#include "rede.h"
#include "aiostreams.h"
#ifndef FONTECACHE_VOD_SEM_PEDIR
RedePararEstado rede_parar_trocar(int (*parar)(void *), void *usuario) {
  (void)parar; (void)usuario; return (RedePararEstado){0};
}
char *rede_baixar_medido(const char *url, int seconds, const char *const *headers, RedeMedida *m) {
  int st = 0; char *r = rede_baixar_st(url, seconds, headers, &st);
  *m = (RedeMedida){ .status = st };
  return r;
}
#endif
void aio_resultados(AioSnapshot *s, const char *json) { (void)s; (void)json; }
#ifndef FONTECACHE_VOD_SEM_PEDIR
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  memset(r, 0, sizeof *r);
  r->corpo = rede_baixar(p->url, (int)(p->prazo_ms / 1000u));
  r->n_corpo = r->corpo ? strlen(r->corpo) : 0;
  r->status = r->corpo ? 200 : 0;
  r->erro = r->corpo ? REDE_OK : REDE_TRANSPORTE;
  return 0;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); r->corpo = NULL; }
#endif
char *rede_baixar(const char *url, int timeout) {
  (void)timeout;
  if (strstr(url, "/manifest.json")) return strdup("{\"resources\":[\"stream\"]}");
  assert(strstr(url, "/stream/") && strstr(url, ".json"));
  atomic_fetch_add(&pedidos, 1);
  if (strstr(url, "/identico.json")) {
    assert(strstr(url, "/stream/channel/identico.json"));
    if (!strncmp(url, longaA, strlen(longaA))) pedidosA++;
    else if (!strncmp(url, longaB, strlen(longaB))) pedidosB++;
    else assert(!"origem cortada");
  }
  if (strstr(url, "/vizinho-")) {
    // Se a adocao perder a origem ou tentar aliases, falha no proprio transporte.
    assert(strstr(url, "https://addon.invalid/stream/live/vizinho-") == url);
    if (timeout == FONTECACHE_VIZINHO_S) {
      vizinhoEntrou++;
      for (int i = 0; i < 4000 && segurarVizinho; i++) usleep(1000);
      assert(!segurarVizinho);
      if (strstr(url, "vizinho-falha")) return NULL;
    }
  }
  if (strstr(url, "erro.invalid")) return NULL;
  if (trocaNaRede == 1) perfil = 2;
  if (trocaNaRede == 2) conta = "conta-b";
  if (trocaNaRede == 3) fontecache_vod_limpar();
  trocaNaRede = 0;
  return strdup("{\"streams\":[{\"url\":\"https://video.invalid/assinado.mp4\"}]}");
}
int stream_extrair(const char *json, const char *provedor, Stream **saida) {
  (void)json; (void)provedor;
  *saida = fontesRede ? calloc((size_t)fontesRede, sizeof(Stream)) : NULL;
  assert(!fontesRede || *saida);
  for (int i = 0; i < fontesRede; i++) {
    snprintf((*saida)[i].url, sizeof (*saida)[i].url, "https://video.invalid/%d", i);
    if (provedor && !strncmp(provedor, "Duble ", 6))
      snprintf((*saida)[i].cabecalhos, sizeof (*saida)[i].cabecalhos, "X-Fixture: %s", provedor + 6);
    snprintf((*saida)[i].infoHash, sizeof (*saida)[i].infoHash, "%040d", i);
  }
  return fontesRede;
}
void stream_definir_alvo(const char *id) { snprintf(pedidoAlvo, sizeof pedidoAlvo, "%s", id); }
void stream_folha_canal(int sim) { (void)sim; }
void stream_filtro_tipo(const char *tipo) { (void)tipo; }
// F11: Jellyfin targets are routed away from addons; not exercised here.
#include "jellyfin.h"
int servidores_fontes_pedir(const char *alvo) { (void)alvo; return 0; }
int servidores_tem(const char *id, const char *tipo) { (void)id; (void)tipo; return 0; }
void servidores_rotular(Stream *l, int n) { (void)l; (void)n; }
int servidores_fontes_colher(const char *alvo, Stream **l, int *n) {
  (void)alvo; if (l) *l = NULL; if (n) *n = 0; return JF_FONTES_FALHOU; }
uint64_t badges_detectar(const char *m) { (void)m; return 0; }
void stream_definir_lista_idade(const Stream *l, int n, Uint32 idade) {
  free(listaAtiva);
  listaAtiva = n > 0 ? malloc(sizeof(Stream) * (size_t)n) : NULL;
  if (listaAtiva) memcpy(listaAtiva, l, sizeof(Stream) * (size_t)n);
  nLista = n;
  idadeLista = idade;
  snprintf(listaAlvo, sizeof listaAlvo, "%s", pedidoAlvo);
}
void stream_preparar_dica_p2p(const Stream *l, int n) { (void)l; (void)n; }
void stream_definir_lista(const Stream *l, int n) { stream_definir_lista_idade(l, n, 0); }
// #221: a busca real publica por addon; a lista cresce sem ser trocada.
void stream_lista_acrescentar(const Stream *l, int n, int o) {
  Stream *t;
  (void)o;
  if (n <= 0) return;
  t = realloc(listaAtiva, sizeof(Stream) * (size_t)(nLista + n));
  assert(t);
  listaAtiva = t;
  memcpy(listaAtiva + nLista, l, sizeof(Stream) * (size_t)n);
  if (!nLista) { idadeLista = 0; snprintf(listaAlvo, sizeof listaAlvo, "%s", pedidoAlvo); }
  nLista += n;
}
void stream_invalidar(const char *p) { (void)p; stream_definir_lista(NULL, 0); listaAlvo[0] = 0; }
int stream_n(void) { return nLista; }
int stream_lista_do_alvo(const char *id) { return nLista > 0 && !strcmp(listaAlvo, id); }

static void buscarTituloModo(const char *id, const char *tipo, int renovar) {
  int limite;
  stream_definir_alvo(id);
  if (renovar) addons_buscar_renovar(id, tipo);
  else addons_buscar(id, tipo);
  for (limite = 0; limite < 4000 && addons_estado() == ADD_BUSCANDO; limite++) usleep(1000);
  assert(limite < 4000);
}
static void buscarTitulo(const char *id, const char *tipo) { buscarTituloModo(id, tipo, 0); }
static FontecacheEscopo escopo(void) {
  FontecacheEscopo e = {0};
  snprintf(e.conta, sizeof e.conta, "%s", conta);
  e.perfil = perfil; e.addons = addons_versao(); e.geracao = fontecache_vod_geracao();
  e.sessao = perfis_sessao_geracao();
  return e;
}
static size_t bytesCache(void) {
  size_t bytes = 0;
  pthread_mutex_lock(&trava);
  for (int i = 0; i < FONTECACHE_VOD_MAX; i++)
    bytes += (size_t)vod[i].resposta.n * sizeof(Stream);
  pthread_mutex_unlock(&trava);
  return bytes;
}
static void listaAddon(void) {
  AddonRemoto a = {0};
  strcpy(a.url, "https://addon.invalid/manifest.json");
  strcpy(a.nome, "Fixture"); a.ativo = 1;
  addons_definir_lista(&a, 1);
}
static void esperarVizinho(void) {
  for (int i = 0; i < 4000; i++) {
    pthread_mutex_lock(&trava);
    int rodando = vivo;
    pthread_mutex_unlock(&trava);
    if (!rodando) return;
    usleep(1000);
  }
  assert(!"consulta de canal nao terminou");
}

static void testarZap(void) {
  listaAddon();
  assert(addons_adicionar("Outra", "https://outra.invalid/manifest.json"));
  int antes = pedidos;
  FontecacheCanal foco = {"agora", "channel", "https://addon.invalid"};
  FontecacheCanal canal = {"vizinho-ok", "live", foco.base};
  FontecacheCanal fora = {"vizinho-fora", "live", "https://removido.invalid"};
  fontecache_vizinhos(&foco, &canal, &fora, NULL);
  relogio += FONTECACHE_ESPERA_MS;
  fontecache_avancar(); esperarVizinho();
  relogio += FONTECACHE_INTERVALO_MS;
  fontecache_avancar(); esperarVizinho();
  assert(pedidos == antes + 1 && vizinhoEntrou == 1);
  relogio += 703 - FONTECACHE_INTERVALO_MS;
  addons_definir_origem(canal.base);
  buscarTitulo(canal.id, canal.tipo);
  assert(nLista == 2 && pedidos == antes + 1 && idadeLista == 703);

  // O OK chega durante a consulta. Uma falha especulativa faz exatamente
  // uma tentativa real no publicador original mesmo com a origem ja zerada.
  canal.id = "vizinho-falha";
  segurarVizinho = 1;
  fontecache_vizinhos(&foco, &canal, NULL, NULL);
  relogio += FONTECACHE_ESPERA_MS;
  fontecache_avancar();
  for (int i = 0; i < 4000 && vizinhoEntrou < 2; i++) usleep(1000);
  assert(vizinhoEntrou == 2);
  stream_definir_alvo(canal.id);
  addons_definir_origem(canal.base);
  addons_buscar(canal.id, canal.tipo);
  addons_definir_origem(NULL);
  assert(addons_estado() == ADD_BUSCANDO && pedidos == antes + 2);
  segurarVizinho = 0;
  for (int i = 0; i < 4000 && addons_estado() == ADD_BUSCANDO; i++) usleep(1000);
  assert(addons_estado() == ADD_PRONTO && nLista == 2 && pedidos == antes + 3);
  assert(vizinhoEntrou == 2);
  relogio += 387;
  addons_definir_origem(canal.base);
  buscarTitulo(canal.id, canal.tipo);
  assert(nLista == 2 && pedidos == antes + 3 && idadeLista == 387);
  puts("zap: 1 HTTP exato por vizinho, sem outras origens, fallback restrito, idade preservada");
}

static void testarLimpeza(int trocaSessao) {
  FontecacheCanal foco = {"agora", "channel", "https://addon.invalid"};
  FontecacheCanal canal = {trocaSessao ? "vizinho-sessao" : "vizinho-farol", "live", foco.base};
  int antes = pedidos, ativos = vizinhoEntrou;
  segurarVizinho = 1;
  fontecache_vizinhos(&foco, &canal, NULL, NULL);
  relogio += FONTECACHE_ESPERA_MS;
  fontecache_avancar();
  for (int i = 0; i < 4000 && vizinhoEntrou == ativos; i++) usleep(1000);
  assert(vizinhoEntrou == ativos + 1 && pedidos == antes + 1);
  stream_definir_alvo(canal.id);
  addons_definir_origem(canal.base);
  addons_buscar(canal.id, canal.tipo);
  addons_definir_origem(NULL);
  assert(addons_estado() == ADD_BUSCANDO);
  if (trocaSessao) sessaoCache++;
  fontecache_vod_limpar();
  segurarVizinho = 0;
  esperarVizinho();
  for (int i = 0; i < 4000 && addons_estado() == ADD_BUSCANDO; i++) usleep(1000);
  if (trocaSessao)
    assert(addons_estado() == ADD_PARADO && !nLista && pedidos == antes + 1);
  else
    assert(addons_estado() == ADD_PRONTO && nLista == 2 && pedidos == antes + 2);
}

static void testarOrigemLonga(void) {
  AddonRemoto duplos[2] = {0};
  memset(longaA, 'x', sizeof longaA);
  memcpy(longaA, "https://fixture.invalid/", 24);
  longaA[948] = 'a'; longaA[949] = 0;
  memcpy(longaB, longaA, sizeof longaA); longaB[948] = 'b';
  for (int i = 0; i < 2; i++) {
    snprintf(duplos[i].url, sizeof duplos[i].url, "%s/manifest.json", i ? longaB : longaA);
    strcpy(duplos[i].nome, i ? "Duble B" : "Duble A"); duplos[i].ativo = 1;
  }
  addons_definir_lista(duplos, 2);
  assert(addons_n() == 2);
  FontecacheCanal foco = {"agora", "channel", longaB};
  FontecacheCanal canal = {"identico", "channel", longaB};
  fontecache_vizinhos(&foco, &canal, NULL, NULL);
  relogio += FONTECACHE_ESPERA_MS;
  fontecache_avancar(); esperarVizinho();
  assert(!pedidosA && pedidosB == 1);
  addons_definir_origem(longaA);
  buscarTitulo(canal.id, canal.tipo);
  assert(nLista && !strcmp(listaAtiva[0].cabecalhos, "X-Fixture: A") && pedidosA == 1 && pedidosB == 1);
  addons_definir_origem(longaB);
  buscarTitulo(canal.id, canal.tipo);
  assert(nLista && !strcmp(listaAtiva[0].cabecalhos, "X-Fixture: B") && pedidosA == 1 && pedidosB == 1);
  addons_definir_origem("https://removido.invalid");
  buscarTitulo(canal.id, canal.tipo);
  assert(!nLista && pedidosA == 1 && pedidosB == 1);
  puts("zap: ids iguais com bases longas conservam os cabecalhos de cada origem");
}

int main(void) {
  FontecacheEscopo e;
  Stream *l, *grande;
  int n, antes, teto = FONTECACHE_VOD_BYTES / sizeof(Stream);
  Uint32 idade;
  listaAddon();
  buscarTitulo("tt1", "movie");
  atomic_fetch_add(&relogio, 5000);
  buscarTitulo("tt2", "movie");
  atomic_fetch_add(&relogio, 5000);
  buscarTitulo("tt1", "movie");
  assert(pedidos == 2 && nLista == 2 && idadeLista == 10000);
  puts("3 navegacoes A/B/A: 2 HTTP de metadados, 0 video/debrid; idade 10000 ms preservada");
  // Renovar explicitamente o alvo ativo continua a rede.
  buscarTitulo("tt1", "movie");
  assert(pedidos == 3 && idadeLista == 0);
  puts("recarregar a lista ativa: 1 HTTP novo");
  atomic_fetch_add(&relogio, FONTECACHE_VOD_VALIDADE_MS);
  buscarTitulo("tt2", "movie");
  assert(pedidos == 4);

  fontecache_vod_limpar();
  buscarTitulo("tt10:1:1", "series");
  buscarTitulo("tt10:1:2", "series");
  buscarTitulo("tt10:1:1", "series");
  assert(pedidos == 6 && !strcmp(listaAlvo, "tt10:1:1"));
  e = escopo();
  assert(fontecache_vod_pegar("tt10:1:1", "movie", NULL, &e, &l, &n, &idade) == FC_NADA);
  assert(fontecache_vod_pegar("tt10:1:1", "series", "https://outro.invalid", &e, &l, &n, &idade) == FC_NADA);
  assert(fontecache_vod_pegar("tt10:1:1", "series", NULL, &e, &l, &n, &idade) == FC_ACERTO);
  strcpy(l[0].url, "alterada pelo consumidor"); free(l);
  assert(fontecache_vod_pegar("tt10:1:1", "series", NULL, &e, &l, &n, &idade) == FC_ACERTO);
  assert(strstr(l[0].url, "video.invalid")); free(l);

  antes = pedidos; perfil = 2;
  buscarTitulo("tt10:1:2", "series");
  assert(pedidos == antes + 1);
  antes = pedidos; conta = "conta-b";
  buscarTitulo("tt10:1:1", "series");
  assert(pedidos == antes + 1);
  fontecache_vod_limpar();
  for (int troca = 1; troca <= 3; troca++) {
    conta = "conta-a"; perfil = 1; trocaNaRede = troca;
    buscarTitulo("tt20", "movie");
    assert(!nLista && bytesCache() == 0 && addons_estado() == ADD_PARADO);
  }
  conta = "conta-a"; perfil = 1;
  buscarTitulo("tt30", "movie"); buscarTitulo("tt31", "movie");
  e = escopo();
  addons_alternar(0);
  assert(bytesCache() == 0);
  assert(fontecache_vod_pegar("tt30", "movie", NULL, &e, &l, &n, &idade) == FC_NADA);
  addons_alternar(0);

  // Exceder o teto nao trunca nem esconde fontes na lista publicada.
  fontecache_vod_limpar(); fontesRede = teto + 1;
  buscarTitulo("tt40", "movie");
  assert(nLista == teto + 1 && bytesCache() == 0);
  fontesRede = 2;
  buscarTitulo("tt41", "movie");
  // Simula a lista ativa vazia/filtrada, apesar da resposta crua cacheada.
  stream_definir_lista(NULL, 0);
  antes = pedidos;
  buscarTituloModo("tt41", "movie", 1);
  assert(pedidos == antes + 1 && nLista == 2 && idadeLista == 0);
  puts("recarregar explicito com lista ativa vazia: ignora cache e faz HTTP");
  // Uma resposta de parte dos addons continua visivel, mas nao vira cache.
  addons_adicionar("Falha fixture", "https://erro.invalid/manifest.json");
  buscarTitulo("tt42", "movie");
  assert(nLista == 2 && bytesCache() == 0);
  listaAddon();
  fontecache_vod_limpar();
  e = escopo();
  grande = calloc((size_t)teto + 1, sizeof(Stream)); assert(grande);
  for (int i = 0; i < 20; i++) {
    char id[64]; snprintf(id, sizeof id, "tt%d", 100 + i);
    atomic_fetch_add(&relogio, 1);
    fontecache_vod_guardar(id, "movie", NULL, &e, grande, teto, SDL_GetTicks());
    assert(bytesCache() <= FONTECACHE_VOD_MAX * (size_t)FONTECACHE_VOD_BYTES);
  }
  assert(bytesCache() == 2 * (size_t)teto * sizeof(Stream));
  printf("teto medido: %d fontes/lista; %zu B em 2 listas apos 20 titulos\n", teto, bytesCache());
  assert(fontecache_vod_pegar("tt117", "movie", NULL, &e, &l, &n, &idade) == FC_NADA);
  assert(fontecache_vod_pegar("tt119", "movie", NULL, &e, &l, &n, &idade) == FC_ACERTO); free(l);
  // Acertos nao renovam prazo; igualdade com TTL ja e expirada.
  atomic_fetch_add(&relogio, FONTECACHE_VOD_VALIDADE_MS);
  assert(fontecache_vod_pegar("tt119", "movie", NULL, &e, &l, &n, &idade) == FC_NADA);
  assert(bytesCache() == 0);
  fontecache_vod_guardar("tt200", "movie", NULL, &e, grande, teto + 1, SDL_GetTicks());
  assert(bytesCache() == 0);
  fontecache_vod_guardar("tt200", "movie", NULL, &e, grande, 0, SDL_GetTicks());
  assert(bytesCache() == 0);
  fontecache_vod_guardar("tt200", "movie", NULL, &e, grande, 1, SDL_GetTicks());
  assert(bytesCache() > 0);
  addons_esquecer();
  assert(bytesCache() == 0);
  fontecache_vod_guardar("tt201", "movie", NULL, &e, grande, 1, SDL_GetTicks());
  assert(bytesCache() == 0);
  testarZap();
  testarLimpeza(0);
  testarOrigemLonga();
  listaAddon();
  testarLimpeza(1);
  puts("zap: limpeza retoma consulta e nova sessao nunca reaproveita o pedido");
  free(grande); free(listaAtiva); listaAtiva = NULL;
  addons_encerrar();
  puts("fontecache VOD: PASS (HTTP, TTL, conta/perfil/episodio/config, respostas tardias, memoria)");
  return 0;
}

// This fixture simulates account sync; the new owner marks add-on toggles dirty.
void sync_sujar_addons(const char *url) { (void)url; }
