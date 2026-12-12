// Exercise installed instances through the production transport and publication.
#include <stdlib.h>
#include <unistd.h>
#include "stub_perfisessao.h"
#include "../src/addons.c"
#include <assert.h>
int dados_gravar_leve(const char *name, const char *data) { (void)name; (void)data; return 1; }
static const char *resp[1];
static int offline;
void debrid_contexto_capturar(DebridContexto *ctx) { memset(ctx, 0, sizeof *ctx); }
void debrid_contexto_entrar(const DebridContexto *ctx) { (void)ctx; }
void debrid_contexto_sair(void) {}
RedePararEstado rede_parar_trocar(int (*parar)(void *), void *usuario) {
  (void)parar; (void)usuario; return (RedePararEstado){0};
}
char *rede_baixar(const char *url, int seconds) {
  (void)seconds;
  if (strstr(url, "manifest.json")) return NULL;   // re-sonda de manifesto: sem fixture
  assert(strstr(url, "https://exemplo.test/config"));
  if (offline == 2 || (offline == 1 && strstr(url, "config1/"))) return NULL;
  assert(strstr(url, "/stream/movie/tt1.json?variant=fixture%2Fone&mode=full"));
  return strdup(resp[0]);
}
char *rede_baixar(const char *url, int seconds);
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *status) {
  (void)headers;
  char *body = rede_baixar(url, seconds);
  if (status) *status = body ? 200 : 0;
  return body;
}
int rede_pedir(const RedePedido *p,RedeResposta *r) {
  assert(p->cabecalhos && !strcmp(p->cabecalhos[0],"User-Agent: AIO-NuvioLegacy"));
  memset(r,0,sizeof *r); r->status=200; r->corpo=rede_baixar(p->url,10); r->n_corpo=r->corpo?strlen(r->corpo):0; return 0;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); }
const char *rede_ultimo_erro(void) { return ""; }
static RedeMedida medidaFalsa;
char *rede_baixar_medido(const char *url, int segundos, const char *const *cabecalhos, RedeMedida *m) {
  (void)segundos;
  if(strstr(url,"/stream/")) assert(cabecalhos && cabecalhos[0] && !strcmp(cabecalhos[0],"User-Agent: AIO-NuvioLegacy"));
  if (m) *m = medidaFalsa;
  return strstr(url, "exemplo.test") ? rede_baixar(url, 10) : NULL;   // sondas fora do fixture falham caladas
}
char *rede_baixar_medido_controle(const char *url, int segundos, const char *const *cabecalhos, const RedeControle *c, RedeMedida *m) {
  (void)c; return rede_baixar_medido(url, segundos, cabecalhos, m);
}
const char *rede_url_publica(const char *url, char *dst, unsigned n) {
  (void)url; snprintf(dst, n, "fixture"); return dst;
}
Uint32 SDL_GetTicks(void) { return 1000; }
void fontecache_vod_limpar(void) {}
void sync_sujar_addons(const char *url) { (void)url; }
void wsenvio_podar(void) {}
void wsenvio_podar_addon(const char *base) { (void)base; }
void stream_preparar_dica_p2p(const Stream *s, int n) { (void)s; (void)n; }
const char *sessao_usuario(void) { return ""; }
int perfis_ativo(void) { return 1; }
unsigned fontecache_vod_geracao(void) { return 0; }
const char *i18n(const char *s) { return s; }
void farol_ev(FarolMod mod, int ev, int sev, int32_t a, int32_t b, const char *tok) {
  (void)mod; (void)ev; (void)sev; (void)a; (void)b; (void)tok;
}

static int extraSemDados(const void *dados, const char *id, const char *tipo,
                         int (*cancelado)(void *), void *ctx, OrigemAviso aviso,
                         void *avisoU, Stream **saida) {
  (void)dados; (void)id; (void)tipo; (void)cancelado; (void)ctx; (void)aviso; (void)avisoU;
  *saida = NULL;
  return 1;
}

int main(void) {
  const char *plain="{\"streams\":[{\"url\":\"https://video.test/a.mp4\",\"name\":\"1080p\",\"behaviorHints\":{\"filename\":\"movie.mkv\",\"videoSize\":8589934593,\"bingeGroup\":\"fixture\",\"proxyHeaders\":{\"request\":{\"X-Test\":\"keep\"}}}}]}";
  const char *structured="{\"streams\":[{\"url\":\"https://video.test/a.mp4\",\"name\":\"1080p\",\"behaviorHints\":{\"filename\":\"movie.mkv\",\"videoSize\":8589934593,\"bingeGroup\":\"fixture\",\"proxyHeaders\":{\"request\":{\"X-Test\":\"keep\"}}},\"streamData\":{\"service\":{\"cached\":false},\"parsedFile\":{\"resolution\":\"1080p\"}}}]}";
  Stream *plainList=NULL,*structuredList=NULL;
  assert(stream_extrair(plain,"AIOStreams",&plainList)==1);
  assert(stream_extrair(structured,"AIOStreams",&structuredList)==1);
  assert(!strcmp(plainList[0].url,structuredList[0].url));
  assert(plainList[0].tamanhoBytes==8589934593ULL && structuredList[0].tamanhoBytes==8589934593ULL);
  assert(!strcmp(structuredList[0].bingeGroup,"fixture") && strstr(structuredList[0].cabecalhos,"X-Test: keep"));
  assert(plainList[0].altura==structuredList[0].altura && structuredList[0].cacheNegado);
  free(plainList); free(structuredList);
  static AddonRemoto remote[2];
  const char *manifest = "{\"id\":\"org.aiostreams\",\"name\":\"AIOStreams\","
                         "\"resources\":[\"stream\",\"catalog\"],\"catalogs\":[]}";
  for (int i = 0; i < 2; i++) {
    strcpy(remote[i].nome, "AIOStreams");
    snprintf(remote[i].url, sizeof remote[i].url,
             "https://exemplo.test/config%d/manifest.json?variant=fixture%%2Fone&mode=full", i);
    remote[i].ativo = 1;
  }
  assert(addons_definir_lista(remote, 2));
  for (int i = 0; i < 2; i++) addons_manifesto_lido(i, manifest);
  assert(addons_n() == 2);
  assert(!strcmp(addons_id_manifesto(0), addons_id_manifesto(1)));
  assert(!addons_definir_lista(remote, 2));
  assert(!addons_adicionar("AIOStreams", remote[0].url));
  resp[0] = "{\"streams\":[{\"url\":\"https://video.test/a.mp4\"}]}";
  Stream *streams = NULL;
  assert(addons_consultar("tt1", "movie", NULL, 2, NULL, NULL, &streams) == 2);
  assert(streams[0].addonOrdem == 0 && streams[1].addonOrdem == 1);
  assert(strcmp(streams[0].addonChave, streams[1].addonChave));
  free(streams);
  AddonsConsulta *snapshot = addons_consulta_capturar(); assert(snapshot);
  snapshot->nExtras = 1;
  snapshot->extras[0].ativa = 1;
  snapshot->extras[0].ops.consultar = extraSemDados;
  assert(addons_consulta_consultar_parcial(snapshot, "tt1", "movie", 1, NULL, NULL, &streams) == 2);
  free(streams);
  snapshot->nExtras = 0;
  offline = 1;
  assert(addons_consulta_consultar(snapshot, "tt1", "movie", 1, NULL, NULL, &streams) == -1 && !streams);
  assert(addons_consulta_consultar_parcial(snapshot, "tt1", "movie", 1, NULL, NULL, &streams) == 1);
  assert(streams && streams[0].addonOrdem == 0);
  free(streams);
  offline = 2;
  assert(addons_consulta_consultar_parcial(snapshot, "tt1", "movie", 1, NULL, NULL, &streams) == -1 && !streams);
  offline = 0;
  addons_consulta_liberar(snapshot);
  char a[192], b[192];
  addons_catalogo_chave("org.aiostreams", addons_base(0), "movie", "same", a, sizeof a);
  addons_catalogo_chave("org.aiostreams", addons_base(1), "movie", "same", b, sizeof b);
  assert(strcmp(a, b));
  desc_manifesto_cache_guardar(remote[0].url, 1, manifest);
  desc_manifesto_cache_guardar(remote[1].url, 1,
    "{\"id\":\"org.aiostreams\",\"name\":\"Second config\"}");
  char *cached0 = desc_manifesto_cache_obter(remote[0].url, 1);
  char *cached1 = desc_manifesto_cache_obter(remote[1].url, 1);
  assert(cached0 && cached1 && strcmp(cached0, cached1));
  free(cached0); free(cached1);
  assert(!strcmp(a, "org.aiostreams_movie_same")); // Existing row settings survive.
  assert(strstr(b, "~nv") == b);
  assert(addons_alternar(0) == 0);
  assert(addons_ativo(1));
  assert(addons_consultar("tt1", "movie", NULL, 2, NULL, NULL, &streams) == 1);
  assert(streams[0].addonOrdem == 1);
  free(streams);
  // Legacy saved lists remain readable, including two configs of one add-on.
  char dir[] = "/tmp/nuvio-aio-instances-XXXXXX", path[128];
  assert(mkdtemp(dir));
  snprintf(path, sizeof path, "%s/addons.txt", dir);
  FILE *file = fopen(path, "w"); assert(file);
  for (int i = 0; i < 2; i++) fprintf(file, "AIOStreams\t%s\n", remote[i].url);
  fclose(file);
  assert(addons_carregar(dir) == 2);
  unlink(path); rmdir(dir);
  assert(addons_consultar("tt1", "movie", NULL, 2, NULL, NULL, &streams) == 2);
  free(streams);
  puts("AIOStreams instances: same manifest ID, separate streams and catalog keys PASS");
  return 0;
}
