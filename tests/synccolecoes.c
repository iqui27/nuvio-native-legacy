#include <string.h>
#include "nvtmp.h"
// Exercise sync.c's actual network/copy publication with the actual collection
// parser and cache. Reuse the account/profile/app doubles from syncordem.
#define main syncordem_main
#define sessao_rpc syncordem_rpc
#define sessao_tabela syncordem_tabela
#define nuvem_rpc_com syncordem_nuvem_rpc_com
#define nuvem_tabela syncordem_nuvem_tabela
#define col_definir_json syncordem_col_stub
#define col_revisao syncordem_col_rev_stub
#define col_resposta_valida syncordem_col_valida_stub
#define colfileiras_sincronizar syncordem_colfileiras_stub
#define colfileiras_receber syncordem_colfileiras_receber_stub
#define colfileiras_receber_cache syncordem_colfileiras_receber_cache_stub
#define colfileiras_receber_semente syncordem_colfileiras_receber_semente_stub
#define colfileiras_perfil_vazio syncordem_colfileiras_perfil_vazio_stub
#define colfileiras_contexto syncordem_colfileiras_contexto_stub
#include "syncordem.c"
#undef main
#undef sessao_rpc
#undef sessao_tabela
#undef nuvem_rpc_com
#undef nuvem_tabela
#undef col_definir_json
#undef col_revisao
#undef col_resposta_valida
#undef colfileiras_sincronizar
#undef colfileiras_receber
#undef colfileiras_receber_cache
#undef colfileiras_receber_semente
#undef colfileiras_perfil_vazio
#undef colfileiras_contexto
#include "colecoes.h"
#include "fileiras.h"
#include "contacache.h"
#include <assert.h>
void perfis_principal_teste(int indice);

static int collectionsStatus = 200, outageBeforeCollections, seedNetwork;
static const char *payload;
static const char *object = "{\"collections_json\":{\"collections\":[{\"id\":\"account-group\",\"title\":\"Account\",\"folders\":[{\"id\":\"remote-folder\",\"title\":\"Remote\",\"sources\":[{\"addonBaseUrl\":\"https://fixture.example\",\"type\":\"movie\",\"catalogId\":\"movies\"}]}]}]}}";
static const char *emptyObject = "{\"collections_json\":{\"collections\":[]}}";
static const char *object2 = "{\"collections_json\":{\"collections\":[{\"id\":\"account-group\",\"title\":\"Account\",\"folders\":[{\"id\":\"remote-folder-2\",\"title\":\"Remote 2\",\"sources\":[{\"addonBaseUrl\":\"https://fixture.example\",\"type\":\"movie\",\"catalogId\":\"movies\"}]}]}]}}";
const char *addons_base_por_id(const char *id) { (void)id; return ""; }
int addons_n(void) { return 0; }
int addons_base_desligada(const char *b) { (void)b; return 0; }   // 203-desligados
const char *addons_base(int i) { (void)i; return ""; }
const char *addons_id_manifesto(int i) { (void)i; return ""; }
int cf_precisa_migrar(void) { return 0; }
int cf_migrar_legado(int temKitDisco) { (void)temKitDisco; return 1; }
// Empty installed list: production addons_catalogo_chave falls to this key.
void addons_catalogo_chave(const char *id, const char *base, const char *tipo,
                           const char *cat, char *dst, unsigned tam) {
  (void)base; snprintf(dst, tam, "%s_%s_%s", id, tipo, cat);
}
// A lista de addons nao muda neste fixture; a versao alimenta o cache de resposta repetida.
unsigned addons_versao(void) { return 1; }
int addons_travar_lista(unsigned v, int p) { (void)v; (void)p; return 0; }
void addons_destravar_lista(void) {}
char *dados_caminho(char *dst, unsigned n, const char *nome) {
  snprintf(dst, n, "%s/%s", dados_dir(), nome); return dst;
}
char *sessao_rpc(const char *funcao, const char *corpo, int *status) {
  if (!strcmp(funcao, "sync_pull_collections")) {
    if (seedNetwork) {
      *status = 200;
      return strdup(strstr(corpo, "\"p_profile_id\":1}") ? object : "[]");
    }
    *status = collectionsStatus;
    return payload ? strdup(payload) : NULL;
  }
  return syncordem_rpc(funcao, corpo, status);
}
char *sessao_tabela(const char *table, const char *query, int *status) {
  if (outageBeforeCollections && !strcmp(table, "addons")) {
    *status = 503; return strdup("{\"error\":\"unavailable\"}");
  }
  return syncordem_tabela(table, query, status);
}
// sync.c now pulls through nuvem_*; route them to this file's doubles.
char *nuvem_rpc_com(const char *f, const char *c, const char *t, int *s) {
  (void)t; return sessao_rpc(f, c, s);
}
char *nuvem_tabela(const char *f, const char *c, const char *t, int *s) {
  (void)t; return sessao_tabela(f, c, s);
}
static void folder(const char *id) {
  assert(col_n() == 1 && col_folder(0));
  assert(!strcmp(col_folder(0)->id, id));
}
static int contaFresca(void *contexto) {
  (void)contexto;
  return col_conta_pronta_trancado(2);
}
int main(int argc, char **argv) {
  assert(argc == 2);
  escolher(2);
  fil_definir_perfil(2);
  payload = object;
  if (!strcmp(argv[1], "network")) {
    ciclo();
    folder("remote-folder");
    assert(col_lote_executar(contaFresca, NULL));
    char *copy = contacache_ler(CC_COLECOES, 2, sessao_usuario(), NULL);
    assert(copy && !strcmp(copy, object)); free(copy);
    assert(!contacache_ler(CC_COLECOES, 1, sessao_usuario(), NULL));
    int before = remontagens;
    unsigned rev = col_revisao();
    ciclo(); folder("remote-folder");
    assert(remontagens == before && col_revisao() == rev);
    assert(fil_estado_chave("collection_account-group") == FIL_NA_HOME);
    payload = "[]"; ciclo(); folder("remote-folder");
    assert(remontagens == before);
    copy = contacache_ler(CC_COLECOES, 2, sessao_usuario(), NULL);
    assert(copy && !strcmp(copy, object)); free(copy);
    payload = "{\"collections_json\":{\"collections\":[]";
    ciclo(); folder("remote-folder"); assert(remontagens == before);
    copy = contacache_ler(CC_COLECOES, 2, sessao_usuario(), NULL);
    assert(copy && !strcmp(copy, object)); free(copy);
    payload = "{\"collections_json\":{\"collections\":[]}}";
    ciclo(); assert(col_n() == 0);
    assert(fil_estado_chave("collection_account-group") == -1);
    assert(remontagens == before + 1);
    before = remontagens;
    payload = "{\"collections_json\":null}";
    ciclo(); assert(col_n() == 0 && remontagens == before);
  } else if (!strcmp(argv[1], "copy") || !strcmp(argv[1], "fallback")) {
    assert(contacache_gravar(CC_COLECOES, 2, sessao_usuario(), object));
    collectionsStatus = 503; payload = NULL;
    outageBeforeCollections = !strcmp(argv[1], "copy");
    ciclo(); folder("remote-folder");
    assert(sync_servidor_fora() == 503);
    assert(!col_lote_executar(contaFresca, NULL));
    collectionsStatus = 200; payload = object; outageBeforeCollections = 0;
    ciclo(); folder("remote-folder");
    assert(col_lote_executar(contaFresca, NULL));
  } else if (!strcmp(argv[1], "isolated")) {
    assert(contacache_gravar(CC_COLECOES, 1, sessao_usuario(), object));
    assert(col_definir_json(object) == 1);
    col_esquecer_perfil(); assert(col_n() == 0);
    collectionsStatus = 503; payload = NULL; outageBeforeCollections = 1;
    ciclo(); assert(col_n() == 0);
  } else if (!strcmp(argv[1], "seed-primary")) {
    assert(contacache_gravar(CC_COLECOES, 1, sessao_usuario(), object));
    assert(!contacache_ler(CC_COLECOES, 2, sessao_usuario(), NULL));
    col_esquecer_perfil();
    sync_abrir_sessao(1);
    assert(col_n() == 0);
    payload = "[]";
    ciclo();
    folder("remote-folder");
    assert(!contacache_ler(CC_COLECOES, 2, sessao_usuario(), NULL));
    char *copy = contacache_ler(CC_COLECOES_SEMEADA, 2, sessao_usuario(), NULL);
    assert(copy && !strcmp(copy, object)); free(copy);
  } else if (!strcmp(argv[1], "seed-network-primary")) {
    seedNetwork = 1;
    col_esquecer_perfil();
    sync_abrir_sessao(1);
    assert(col_n() == 0);
    ciclo();
    folder("remote-folder");
    char *copy = contacache_ler(CC_COLECOES_SEMEADA, 2, sessao_usuario(), NULL);
    assert(copy && !strcmp(copy, object)); free(copy);
    copy = contacache_ler(CC_COLECOES, 1, sessao_usuario(), NULL);
    assert(copy && !strcmp(copy, object)); free(copy);
  } else if (!strcmp(argv[1], "seed-named-primary")) {
    perfis_principal_teste(3);
    assert(contacache_gravar(CC_COLECOES, 3, sessao_usuario(), object));
    payload = "[]";
    ciclo();
    folder("remote-folder");
    char *copy = contacache_ler(CC_COLECOES_SEMEADA, 2, sessao_usuario(), NULL);
    assert(copy && !strcmp(copy, object)); free(copy);
  } else if (!strcmp(argv[1], "seed-pinned-extra")) {
    ColFolder extra;
    memset(&extra, 0, sizeof extra);
    snprintf(extra.id, sizeof extra.id, "%s", "pinned-list");
    snprintf(extra.title, sizeof extra.title, "%s", "Pinned");
    assert(col_extra_definir(&extra, 1) >= 0);
    assert(col_n() == 1);
    assert(contacache_gravar(CC_COLECOES, 1, sessao_usuario(), object));
    payload = "[]";
    ciclo();
    assert(col_n() == 2 && col_folder(0));
    assert(!strcmp(col_folder(0)->id, "remote-folder"));
  } else if (!strcmp(argv[1], "seed-replace-own")) {
    assert(contacache_gravar(CC_COLECOES, 1, sessao_usuario(), object));
    payload = "[]";
    ciclo();
    folder("remote-folder");
    payload = emptyObject;
    ciclo();
    assert(col_n() == 0);
    assert(fil_estado_chave("https://fixture.example_movie_movies") == -1);
  } else if (!strcmp(argv[1], "seed-copy-once")) {
    assert(contacache_gravar(CC_COLECOES, 1, sessao_usuario(), object2));
    assert(contacache_gravar(CC_COLECOES_SEMEADA, 2, sessao_usuario(), object));
    col_esquecer_perfil();
    sync_abrir_sessao(1);
    folder("remote-folder");
  } else if (!strcmp(argv[1], "empty-no-seed")) {
    assert(contacache_gravar(CC_COLECOES, 1, sessao_usuario(), object));
    assert(contacache_gravar(CC_COLECOES, 2, sessao_usuario(), emptyObject));
    col_esquecer_perfil();
    sync_abrir_sessao(1);
    assert(col_n() == 0);
    char *copy = contacache_ler(CC_COLECOES, 2, sessao_usuario(), NULL);
    assert(copy && !strcmp(copy, emptyObject)); free(copy);
    payload = "[]";
    ciclo();
    assert(col_n() == 0);
    assert(!contacache_ler(CC_COLECOES_SEMEADA, 2, sessao_usuario(), NULL));
  } else if (!strcmp(argv[1], "recupera979")) {
    // 1. resposta cheia: a fileira da colecao entra na home.
    ciclo();
    folder("remote-folder");
    assert(fil_estado_chave("collection_account-group") == FIL_NA_HOME);
    // 2. resposta valida vazia: escolha legitima da conta, fileira sai.
    payload = emptyObject;
    ciclo();
    assert(col_n() == 0);
    assert(fil_estado_chave("collection_account-group") == -1);
    // 3. resposta cheia de novo (a conta se recuperou/reenviou): a fileira
    //    volta — e volta PARA A HOME, nao para o fim da fila nem escondida.
    payload = object;
    ciclo();
    folder("remote-folder");
    int estado = fil_estado_chave("collection_account-group");
    if (estado != FIL_NA_HOME) {
      fprintf(stderr, "recupera979: fileira voltou com estado %d (esperado FIL_NA_HOME=%d)\n",
              estado, FIL_NA_HOME);
      assert(estado == FIL_NA_HOME);
    }
  } else if (!strcmp(argv[1], "no-copy")) {
    assert(col_definir_json(object) == 1);
    collectionsStatus = 503; payload = NULL;
    ciclo(); folder("remote-folder");
  } else assert(0);
  puts("synccolecoes: ok");
  return 0;
}
