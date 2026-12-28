// DETALHE DE ANIME: TIPO INCERTO NAO VIRA FILME (relato do Mizikashi1, v1.4.2).
//
// O log 2043 (LG, v1.4.2) mostrava, ao abrir Mushoku Tensei (tt13293588):
//   [desc] Mushoku Tensei: Jobless Reincarnation: 3 atores, dir='Miklós Jancsó', 0 temporadas
// O item vinha de um catalogo do AIOMetadata com `type: "anime"`; buscarEps
// fazia `ehFilme = tipo != "series"` e pedia /meta/movie/tt13293588 ao
// Cinemeta, que responde com OUTRO titulo ("My Way Home", 1965, dir. Miklos
// Jancso, 3 atores, 0 videos). A chave do cache de /meta era so o id, entao a
// abertura seguinte, ja como serie, lia o corpo do filme ("meta do cache",
// 0 episodios).
//
// O QUE ESTE TESTE PROVA (fixtures reduzidas das respostas reais do Cinemeta):
//   1. item de catalogo "anime" cujo meta diz "series" entra como serie;
//   2. item "anime" sem `type` proprio: buscarEps pergunta /meta/series
//      primeiro, publica episodios e grava tipo "series" no item, sem o
//      diretor do filme homonimo, e zera um id TMDB sem tipo provado;
//   3. o cache de /meta separa filme de serie do mesmo id;
//   4. filme de verdade continua um pedido so, /meta/movie;
//   5. id que nao e do IMDb (kitsu:) nao vai ao Cinemeta.
//
//   bash tests/detalheanime.sh
int ajustes_social(void) { return 1; }
int ajustes_hist_conta(void) { return 1; }
int ajustes_busca_cinemeta(void) { return 1; }
int ajustes_busca_nuvio(void) { return 0; }   // #311: Primeiro (padrao)
int ajustes_ocultar_nao_lancados(void) { return 0; }   // #369: descoberta.c le o ajuste
int ajustes_ocultar_filmes_vistos(void) { return 0; }    // #366: descoberta.c le o ajuste
#define NV_PERFIL_SESSAO_FORTE
#define SIMKL_ESPERA_ADDONS_MS 600
#include "../src/descoberta.c"
#include "nvtmp.h"
Uint32 SDL_GetTicks(void) { return 0; }
#include "../src/progresso.h"
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#define NV_TEST_SESSAO_PROPRIA
#define NV_TEST_SOCIAL_PROPRIO
#include "jellyfin_stub.inc"
// Manifest loading is outside this metadata harness.
void addons_lista_travar(void) {}
void addons_lista_destravar(void) {}
void ws_destino(const char *b, const char *u, int p, char out[20]) {
  (void)b; (void)u; (void)p; out[0] = 0;
}
void addons_manifesto_lido_base(int i, const char *b, const char *d,
                               unsigned v, const char *c) {
  (void)i; (void)b; (void)d; (void)v; (void)c;
}
int addons_identidade_recebida(const char *base, unsigned versao, uint64_t sessao,
                               const char *corpo) {
  (void)base; (void)versao; (void)sessao; (void)corpo;
  fputs("unexpected addon identity publication in metadata fixture\n", stderr);
  abort();
}
int addons_manifesto_recebido(const char *base, unsigned versao, uint64_t sessao,
                              const char *corpo) {
  (void)base; (void)versao; (void)sessao; (void)corpo;
  fputs("unexpected addon manifest publication in metadata fixture\n", stderr);
  abort();
}

// This metadata fixture has no active hunts or rewatch sessions.
int caca_por_chave(const char *chave) { (void)chave; return -1; }
int caca_itens(int i, int faltam, void *dst, int max) { (void)i; (void)faltam; (void)dst; (void)max; return 0; }
int rewatch_n_ativas(void) { return 0; }
int rewatch_ativa_n(int i, char *imdb, size_t tam) { (void)i; if (tam) imdb[0]=0; return 0; }
int rewatch_parcial_de(const char *imdb, int *t, int *e, int *pct) { (void)imdb; (void)t; (void)e; (void)pct; return 0; }
int rewatch_alvo(const char *imdb, const CatEp *eps, int n, int *t, int *e, int *pct) {
  (void)imdb; (void)eps; (void)n; (void)t; (void)e; (void)pct; return 0;
}

// Metadados isolados: sem Farol, credencial Trakt nem chave MDBList.
int farol_ativo(void) { return 0; }
unsigned farol_selo(void) { return 0; }
int farol_fileira_usuario_ativa(const char *chave) { (void)chave; return 0; }
void farol_home_fileiras(CatItem *lote, int *n, int cap,
                         CatFileira *fils, int *nFils, int capFils) {
  (void)lote; (void)n; (void)cap; (void)fils; (void)nFils; (void)capFils;
}
int extras_mdblist_chave(char *dst, unsigned n) { if (dst && n) dst[0] = 0; return 0; }
unsigned long long trakt_credencial_geracao(void) { return 1; }

// --- DUBLES: nenhum participa da regra, so fazem descoberta.c linkar ---------
// (o conjunto e o de tests/colfileiras.c, menos os cat_* — que catalogo.c ja
// traz — e mais os que este teste ja tinha)
int         ajustes_idioma_ingles(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int   ajustes_cw_concluido(void)         { return 90; }  // factory "watched" threshold
int   ajustes_cw_minimo(void)             { return 1; }
unsigned recomenda_geracao(void)         { return 0; }   // social generation: no social layer here
int   ajustes_cw_ordem(void)               { return 0; }   // Padrao (issue #127)
int   ajustes_cw_mostrar_nao_exibidos(void) { return 1; }
int   ajustes_cw_proximo(void) { return 1; }
const char *i18n(const char *s)         { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
static const char *fakeDados = "";
const char *dados_dir(void)             { return fakeDados; }
char *dados_caminho(char *dst, unsigned size, const char *name) {
  snprintf(dst, size, "%s/%s", fakeDados, name); return dst;
}
int ajustes_nota_episodio(int source) { (void)source; return 1; }
int ajustes_fonte_biblioteca(void) { return 0; }
const char *sessao_usuario(void)        { return ""; }
static int fakePerfil = 1;
int         perfis_ativo(void)          { return fakePerfil; }
int   ajustes_itens_fileira(void)          { return 12; }   // padrao (#163)
unsigned homeestado_geracao(void) { return 1; }
int homeestado_contexto_valido(void) { return 0; }
int homeestado_tem_fileira(const char *chave) { (void)chave; return 0; }
int homeestado_ordem_fileira(const char *chave) { (void)chave; return -1; }
int homeestado_salvar_se_geracao(const CatFileira *f, int n, unsigned g) {
  (void)f; (void)n; return g == 1;
}
int homeestado_identidade_geracao(unsigned g, char *d, unsigned z, int *p) {
  if (g != 1) return 0;
  if (d && z) d[0] = 0;
  if (p) *p = 1;
  return 1;
}
// Contexto em partes (homeestado.h, 1.4.5): constante aqui, entao nada muda
// no meio da montagem e o fim dela segue o caminho de sempre.
void homeestado_contexto(HomeContexto *c) { *c = (HomeContexto){0}; c->perfil = 1; }
int homeestado_mudancas(const HomeContexto *a, const HomeContexto *b) { (void)a; (void)b; return 0; }
const char *homeestado_mudancas_texto(int m, char *b, unsigned t) { (void)m; if (b && t) b[0] = 0; return b; }
int prog_ler(ProgRegistro *saida, int max) { (void)saida; (void)max; return 0; }
int prog_gravar_local(const char *imdb, int t, int e, double p, double d, int tocou) {
  (void)imdb; (void)t; (void)e; (void)p; (void)d; (void)tocou; return 0;
}
int prog_gravar_local_video(const char *imdb, int t, int e, double p, double d, int tocou, const char *videoId) {
  (void)videoId; return prog_gravar_local(imdb, t, e, p, d, tocou);
}

void  SDL_Delay(Uint32 ms)                 { usleep(ms * 1000); }
int   ajustes_cw_fonte(void)               { return 0; }
static int fakeTmdbLigado = 1;
int   ajustes_tmdb_ligado(void)            { return fakeTmdbLigado; }
static int fakeMetaExterno, fakeTmdbBasico;
int   ajustes_meta_externo(void)           { return fakeMetaExterno; }
static int fakeSoCinemeta;
int   ajustes_meta_so_cinemeta(void)        { return fakeSoCinemeta; }
int   ajustes_fundo_addon(void)            { return 0; }
static int fakeLogoAddon;
int   ajustes_logo_addon(void)             { return fakeLogoAddon; }
int   ajustes_tmdb_basico(void)            { return fakeTmdbBasico; }
static int fakeTmdbArte;
int   ajustes_tmdb_arte(void)              { return fakeTmdbArte; }
static int fakeTmdbElenco;
int   ajustes_tmdb_elenco(void)            { return fakeTmdbElenco; }
int   ajustes_tmdb_cw(void)                { return 0; }
static const char *fakeIdioma = "pt-BR";
const char *ajustes_tmdb_idioma(void)      { return fakeIdioma; }
const char *ajustes_tmdb_chave(void)       { return ""; }
void  fil_gravar_registro(void)            { }
int   fil_lista_e_deste_perfil(int p)       { (void)p; return 1; }
unsigned fil_perfil_geracao(void)          { return 0; }
FilPassada fil_passada_ler(void)          { FilPassada p = {0, 0}; return p; }
int   fil_passada_valida(const FilPassada *p) { (void)p; return 1; }
void  fil_registrar_de(const FilPassada *p, const char *c, const char *t, const char *a, const char *k, int n) { (void)p; (void)c; (void)t; (void)a; (void)k; (void)n; }
void  fil_registrar_se_couber_de(const FilPassada *p, const char *c, const char *t, const char *a, const char *k) { (void)p; (void)c; (void)t; (void)a; (void)k; }
int   fil_podar_catalogos(const char *const *ids, const char *const *bases, int n,
                          int perfilDaLista) {
  (void)ids; (void)bases; (void)n; (void)perfilDaLista; return 0; }
int fil_marcar_declaradas(const char *const *chaves, int n, int perfilDaLista) { (void)chaves; (void)n; (void)perfilDaLista; return 0; }
int fil_marcar_sem_addon(const char *const *ids, const char *const *bases, const int *ativos, int n, int perfilDaLista) {
  (void)ids; (void)bases; (void)ativos; (void)n; (void)perfilDaLista; return 0;
}
int   fil_addon_novo(const char *id, const char *base) { (void)id; (void)base; return 0; }
int   addons_perfil_da_lista(void)         { return 0; }
int addons_base_desligada(const char *b) { (void)b; return 0; }   // 203-desligados
int   addons_ativo(int i)                  { (void)i; return 1; }
int   fil_limite(void)                     { return 16; }
int   fil_oculta(const char *c)            { (void)c; return 0; }
int   fil_adicionada_na_tv(const char *c) { (void)c; return 0; }
int   fil_estado_chave(const char *c) { (void)c; return -1; }
const char *fil_hero_fonte(void) { return ""; }
// Dubles da escolha da cota (#126): nada escolhido na TV, e o registro dos
// catalogos fora da cota nao interessa a este teste.
int fil_escolhida(const char *c) { (void)c; return -1; }
int fil_migrar_197(const char *const *c, int n) { (void)c; (void)n; return 0; }
void fil_registrar_se_couber(const char *c, const char *t, const char *a,
                             const char *tp) { (void)c; (void)t; (void)a; (void)tp; }
void  fil_registrar(const char *c, const char *t, const char *a,
                    const char *tp, int itens) {
  (void)c; (void)t; (void)a; (void)tp; (void)itens;
}
int   fil_tem_ordem(void)                  { return 0; }
int   fil_unir(const char *const *c, int n, int *s, int m) {
  int i; (void)c; for (i = 0; i < n && i < m; i++) s[i] = i; return i;
}
void  marco(const char *n)                 { (void)n; }
void  prog_chave(char *d, unsigned n, const char *c, int t, int e) {
  (void)c; (void)t; (void)e; if (n) d[0] = 0;
}
void  prog_content_id(char *d, unsigned n, const char *i, int *t, int *e) {
  (void)i; (void)t; (void)e; if (n) d[0] = 0;
}
int   prog_por_chave(const char *c, ProgRegistro *s) { (void)c; (void)s; return 0; }
// "Tirar de Continuar assistindo" (desc_tirar_continuar, tests/cwremover.sh).
void  prog_remover(const char *c)          { (void)c; }
void  prog_marcar_removido(const char *i)  { (void)i; }
int   prog_removido_vence(const char *i, long long ms) { (void)i; (void)ms; return 0; }
int   prog_oculto_soltar(const char *i, long long ms) { (void)i; (void)ms; return 0; }
int   prog_oculto_vence(const char *i, long long ms) { (void)i; (void)ms; return 0; }
int   trakt_continuar(CatItem *s, int m)   { (void)s; (void)m; return 0; }
int   trakt_e_a_seguir(const char *i)      { (void)i; return 0; }
int   trakt_cw_concluiu(const char *i, long long ms) { (void)i; (void)ms; return 0; }
int   trakt_continuar_falhou(void)        { return 0; }
// Simkl (issue #110): sem vinculo nos testes de fileira, como o Trakt acima.
static int simklLigado;
int   simkl_ativo(void)                    { return simklLigado; }
// What simklvisto.c would receive: whose list, and which one.
static int smkListas, smkFonte, smkCedo, smkAntes;
static int nPedidos;
static char smkId[32], *smkCorpo;
static char *(*smkRef)(const char *, SimklepsFonte);
void simklvisto_referencia(char *(*f)(const char *, SimklepsFonte)) { smkRef = f; }
void simklvisto_antecipar(const char *imdb, uint64_t sessao) {
  (void)sessao;
  smkCedo++;
  smkAntes = smkRef && !strcmp(imdb, "tt13293588") && !nPedidos;
}
static int smkReabertas;
void simklvisto_reaberta(void) { smkReabertas++; }
void simklvisto_lista(const char *imdb, SimklepsFonte fonte, const char *corpo, uint64_t sessao) {
  (void)sessao;
  smkListas++; smkFonte = fonte;
  snprintf(smkId, sizeof smkId, "%s", imdb);
  free(smkCorpo); smkCorpo = strdup(corpo);
}

// "A seguir" da conta (#199): so para linkar; sem vistos, nada semeia.
int   trakt_ativo(void)                    { return 1; }
int   ajustes_cw_do_episodio_mais_alto(void) { return 1; }
int   contalib_sementes_a_seguir(ContaSemente *s, int m, int a) { (void)s; (void)m; (void)a; return 0; }
int   simkl_continuar(CatItem *s, int m)   { (void)s; (void)m; return 0; }
int   simkl_e_a_seguir(const char *id)     { (void)id; return 0; }
int   simkl_plantowatch(CatItem *s, int m) { (void)s; (void)m; return 0; }
int   ajustes_salvos_no_simkl(void)        { return 0; }
// An isolated profile visit starts at generation 1. The title-identity
// suite advances it to exercise stale synchronous lookup ownership.
static uint64_t fakePerfilSessao = 1;
uint64_t perfis_sessao_geracao(void) { return fakePerfilSessao; }
int perfis_sessao_atual(uint64_t s) { return s == fakePerfilSessao; }
int perfis_sessao_travar(uint64_t s) { return perfis_sessao_atual(s); }
void perfis_sessao_destravar(void) {}
int trakt_enfeitar_lote_sessao(CatItem *s, int n, uint64_t sessao) {
  (void)sessao; (void)s; (void)n; return 0;
}
int recomenda_social_mesclar_sessao(CatItem *i, int n, int max, uint64_t sessao) {
  (void)sessao; (void)i; (void)max; return n;
}
int   trakt_enfeitar_lote(CatItem *s, int n) { (void)s; (void)n; return 0; }
int   trakt_lista(const char *q, CatItem *s, int m) { (void)q; (void)s; (void)m; return 0; }
int   trakt_lista_cresc(const char *q, CatItem **s, int m) { (void)q; (void)s; (void)m; return 0; }
// O servico social proprio (recomenda.c) fica fora deste teste: a uniao e so o que o Trakt trouxe.
int   recomenda_social_mesclar(CatItem *i, int nTrakt, int max) { (void)i; (void)max; return nTrakt; }
int   trakt_social(CatItem *s, int m)      { (void)s; (void)m; return 0; }
const char *nuvem_trakt_cliente(void)      { return ""; }
// Um addon de metadados, ligado so no caso 7 (o resto do teste roda sem addon).
static int addonMeta;
// Varios addons de metadados para o catalogo primeiro (caso 20 em diante). Com
// nFake > 0 mandam eles; com 0, vale o addon unico de antes.
//   pref  : o idPrefix que o "manifesto" declara ("" = nao declara -> -1)
//   nega  : 1 = o manifesto declara que este tipo/prefixo NAO e dele (-> 0)
typedef struct { const char *nome, *base, *id, *pref; int nega; } FakeAddon;
static FakeAddon fake[4];
static int nFake;
int   addons_n(void)                       { return nFake ? nFake : (addonMeta ? 1 : 0); }
static int naoSondado;
int   addons_sondado(int i)                { (void)i; return !__atomic_load_n(&naoSondado, __ATOMIC_ACQUIRE); }
int   addons_fornece(int i, int oque)      { (void)i; return oque == ADD_META; }
const char *addons_base(int i)             { return nFake ? fake[i].base : (addonMeta ? "https://addon.test/SEGREDO" : ""); }
const char *addons_id_manifesto(int i)     { return nFake ? fake[i].id : ""; }
const char *addons_nome(int i)            { return nFake ? fake[i].nome : "addon"; }
int   addons_aceita_id(int i, const char *t, const char *id) {
  (void)t;
  if (!nFake) return -1;
  if (fake[i].nega) return 0;
  if (!fake[i].pref[0]) return -1;
  return !strncmp(id, fake[i].pref, strlen(fake[i].pref)) ? 1 : 0;
}
static unsigned fakeVersao = 1;
unsigned addons_versao(void)             { return fakeVersao; }
const char *addons_base_por_id(const char *id) { (void)id; return ""; }
void  addons_manifesto_lido(int i, const char *corpo) { (void)i; (void)corpo; }

// --- REDE FALSA: respostas do Cinemeta, reduzidas --------------------------
static const char *META_FILME_ERRADO =
  "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"movie\",\"name\":\"My Way Home\","
  "\"director\":[\"Mikl\xc3\xb3s Jancs\xc3\xb3\"],"
  "\"cast\":[\"Andr\xc3\xa1s Koz\xc3\xa1k\",\"Sergey Nikonenko\",\"B\xc3\xa9la Barsi\"],"
  "\"moviedb_id\":94664,\"videos\":[]}}";
static const char *META_SERIE =
  "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\","
  "\"name\":\"Mushoku Tensei: Jobless Reincarnation\",\"director\":[],"
  "\"cast\":[\"Yumi Uchiyama\",\"Tomokazu Sugita\",\"Ai Kayano\"],"
  "\"moviedb_id\":94664,\"videos\":["
  "{\"id\":\"tt13293588:1:1\",\"season\":1,\"episode\":1,\"name\":\"Jobless Reincarnation\"},"
  "{\"id\":\"tt13293588:1:2\",\"season\":1,\"episode\":2,\"name\":\"Getting Ahead of Myself\"},"
  "{\"id\":\"tt13293588:2:1\",\"season\":2,\"episode\":1,\"name\":\"The Brokenhearted Mage\"}]}}";
// O addon do usuario conhece 5 episodios da mesma serie; o Cinemeta so 3.
static const char *META_SERIE_ADDON =
  "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\","
  "\"name\":\"Mushoku Tensei\",\"videos\":["
  "{\"season\":1,\"episode\":1,\"name\":\"A\"},{\"season\":1,\"episode\":2,\"name\":\"B\"},"
  "{\"season\":1,\"episode\":3,\"name\":\"C\"},{\"season\":2,\"episode\":1,\"name\":\"D\"},"
  "{\"season\":2,\"episode\":2,\"name\":\"E\"}]}}";
static const char *META_FILME_OK =
  "{\"meta\":{\"id\":\"tt0111161\",\"type\":\"movie\",\"name\":\"The Shawshank Redemption\","
  "\"director\":[\"Frank Darabont\"],\"cast\":[\"Tim Robbins\"],\"videos\":[]}}";

// Meta completo, como o Cinemeta devolve (#176): descricao, fundo, logo, ano.
static const char *META_COMPLETO =
  "{\"meta\":{\"id\":\"tt0000176\",\"type\":\"movie\",\"name\":\"Filme Salvo\","
  "\"poster\":\"https://p.test/poster.jpg\",\"background\":\"https://p.test/fundo.jpg\","
  "\"logo\":\"https://p.test/logo.png\",\"description\":\"Sinopse de verdade.\","
  "\"releaseInfo\":\"2019\",\"runtime\":\"2h 1min\",\"moviedb_id\":4242,"
  "\"imdbRating\":\"8.1\",\"genres\":[\"Drama\"],\"cast\":[\"Ator Um\"],\"videos\":[]}}";

// Filme SEM elenco no Cinemeta, com sinopse em ingles: o caso em que
// fotosDoElenco saia cedo e a sinopse ficava em ingles (fix/detalhe-traducao).
static const char *META_SEM_ELENCO =
  "{\"meta\":{\"id\":\"tt0000178\",\"type\":\"movie\",\"name\":\"Movie Without Cast\","
  "\"poster\":\"https://p.test/sem-elenco.jpg\",\"description\":\"English plot.\",\"genres\":[\"Action\",\"Sci-Fi\"],\"cast\":[],\"videos\":[]}}";

// O que os addons/TMDB falsos respondem; cada caso liga o seu.
static const char *addonResp, *addonTipo = "/series/";
static const char *tmdbFind, *tmdbTemp1, *tmdbFilme, *cineSerie;
static char pedidos[64][600];
static int nPedidos;

// Rotas do catalogo primeiro: o primeiro trecho que casa responde (resp NULL =
// falha de rede). Vazio, tudo cai nas respostas fixas de antes.
static struct { const char *trecho, *resp; } rotas[8];
static int nRotas;
static void rota(const char *trecho, const char *resp) {
  rotas[nRotas].trecho = trecho; rotas[nRotas].resp = resp; nRotas++;
}

static void (*caudaB)(void);
static void (*pedidoMetaHook)(const char *);
char *rede_baixar(const char *u, int t) {
  int r;
  (void)t;
  if (nPedidos < 64) snprintf(pedidos[nPedidos], sizeof pedidos[0], "%s", u);
  nPedidos++;
  if (pedidoMetaHook) pedidoMetaHook(u);
  for (r = 0; r < nRotas; r++)
    if (strstr(u, rotas[r].trecho)) return rotas[r].resp ? strdup(rotas[r].resp) : NULL;
  if (strstr(u, "cinemeta")) {
    if (strstr(u, "/meta/movie/tt13293588.json"))  return strdup(META_FILME_ERRADO);
    if (strstr(u, "/meta/series/tt13293588.json")) return strdup(cineSerie ? cineSerie : META_SERIE);
    if (strstr(u, "/meta/movie/tt0111161.json"))   return strdup(META_FILME_OK);
    if (strstr(u, "/meta/movie/tt0000176.json"))   return strdup(META_COMPLETO);
    if (strstr(u, "/meta/movie/tt0000178.json"))   return strdup(META_SEM_ELENCO);
  }
  // O addon de metadados responde o que o teste pos em `addonResp`, no tipo que
  // o teste pos em `addonTipo` (o de serie e o padrao dos casos antigos).
  if (strstr(u, "addon.test/SEGREDO/meta/") && addonResp &&
      strstr(u, addonTipo)) return strdup(addonResp);
  // TMDB (#176): so o que o teste liga em `tmdbResp*`.
  // Caso 31: a cauda de enriquecimento do fio A pede o /find; nesse meio o
  // fio B (mesmo titulo, reaberto) publica 72 episodios em 3 temporadas.
  if (strstr(u, "themoviedb.org/3/find/tt0000373") && caudaB) caudaB();
  if (strstr(u, "themoviedb.org/3/find/")) return tmdbFind ? strdup(tmdbFind) : NULL;
  if (strstr(u, "themoviedb.org/3/tv/555/season/1?") && tmdbTemp1) return strdup(tmdbTemp1);
  if (strstr(u, "themoviedb.org/3/tv/555/season/")) return strdup("{\"episodes\":[]}");
  if (strstr(u, "themoviedb.org/3/movie/278?") && tmdbFilme) return strdup(tmdbFilme);
  return NULL;   // outros addons: fora do teste
}
char *rede_baixar_com(const char *u, int t, const char *const *c) {
  (void)c; return rede_baixar(u, t); }
char *rede_baixar_st(const char *u, int t, const char *const *c, int *status) {
  char *r = rede_baixar_com(u, t, c);
  if (status) *status = r ? 200 : 0;
  return r;
}
int arte_reserva_registrar(const char *url, const char *imdb, int poster) {
  (void)url; (void)imdb; (void)poster; return 1; }

static int pediu(const char *trecho) {
  int i;
  for (i = 0; i < nPedidos && i < 64; i++) if (strstr(pedidos[i], trecho)) return 1;
  return 0;
}
int arte_reserva_episodios(const char *imdb, const char *corpo) { (void)imdb; (void)corpo; return 0; }

static void limparCacheMeta(void) {
  int i;
  for (i = 0; i < META_CACHE_N; i++) { free(metaCache[i].corpo); metaCache[i].corpo = NULL; }
  metaNegLimpar();
  arm_cache_limpar();
}

// /meta de serie com `nt` temporadas de cont[t] episodios (ids "<tt>:T:E"),
// no formato que o Nuvio e o Cinemeta mandam, so com os campos que o parser le.
static void corpoSerie(char *b, size_t n, const char *tt, const int *cont, int nt) {
  size_t k = (size_t)snprintf(b, n, "{\"meta\":{\"id\":\"%s\",\"type\":\"series\","
                              "\"name\":\"Serie\",\"videos\":[", tt);
  int t, e, prim = 1;
  for (t = 0; t < nt; t++)
    for (e = 1; e <= cont[t] && k < n; e++, prim = 0)
      k += (size_t)snprintf(b + k, n - k, "%s{\"id\":\"%s:%d:%d\",\"season\":%d,\"episode\":%d,"
                            "\"name\":\"E%d\"}", prim ? "" : ",", tt, t + 1, e, t + 1, e, e);
  if (k < n) snprintf(b + k, n - k, "]}}");
  assert(k + 4 < n);
}

// O fio B do caso 31: publica a lista e as abas T1-T3 do mesmo titulo, como
// buscarEps faria (cat_definir_episodios e cat_atualizar_item).
static void publicaB(void) {
  static CatEp eps[72];
  CatItem it;
  int i;
  for (i = 0; i < 72; i++) {
    memset(&eps[i], 0, sizeof eps[i]);
    eps[i].temporada = i / 24 + 1; eps[i].episodio = i % 24 + 1;
  }
  cat_definir_episodios(0, eps, 72);
  assert(cat_copiar_item(0, &it));
  it.nTemporadas = 3; it.temporadas[0] = 1; it.temporadas[1] = 2; it.temporadas[2] = 3;
  cat_atualizar_item(0, &it);
}

// Continue watching is rebuilt while the details are on their way: the card
// they started from (S1E6, finished) is now the Next Up, S1E8.
static void cardAndou(void) {
  CatItem it;
  assert(cat_copiar_item(0, &it));
  it.temporada = 1; it.episodio = 8; it.progresso = 0; it.retomadoMs = 1000;
  strcpy(it.nomeEpisodio, "Eight"); it.tvdbEp = 88; it.restanteMin = 7; it.restanteSeg = 420;
  it.rewatch = 1; it.naLista = 1; it.naColecao = 1; it.fontes = 3; it.listaFontes = 5;
  cat_atualizar_item(0, &it);
}
static void cardAndouMeta(const char *u) { if (strstr(u, "/meta/")) { pedidoMetaHook = NULL; cardAndou(); } }

static void catalogoCom(const char *imdb, const char *tipo, const char *titulo) {
  CatItem it;
  memset(&it, 0, sizeof it);
  snprintf(it.imdb, sizeof it.imdb, "%s", imdb);
  snprintf(it.tipo, sizeof it.tipo, "%s", tipo);
  snprintf(it.titulo, sizeof it.titulo, "%s", titulo);
  // Um tmdb qualquer, como o de um catalogo que o trouxesse com o tipo errado.
  it.tmdb = 94664;
  cat_definir_tudo(&it, 1, NULL, 0);
}

// Um item de catalogo com id proprio de addon e a origem dele.
static void catalogoDe(const char *imdb, const char *tipo, const char *titulo,
                       const char *origem) {
  CatItem it;
  memset(&it, 0, sizeof it);
  snprintf(it.imdb, sizeof it.imdb, "%s", imdb);
  snprintf(it.tipo, sizeof it.tipo, "%s", tipo);
  snprintf(it.titulo, sizeof it.titulo, "%s", titulo);
  snprintf(it.origem, sizeof it.origem, "%s", origem);
  cat_definir_tudo(&it, 1, NULL, 0);
}

static void abrir(void) {
  nPedidos = 0;
  epItem = 0;
  fioEpVivo = 1;
  buscarEps(NULL);
}

#define SMK_PREPARAR() do { limparCacheMeta(); metaprov_zerar_pausa(); nRotas = 0; nFake = 0; \
  addonMeta = 0; addonResp = NULL; simklLigado = 1; smkListas = 0; smkCedo = 0; smkFonte = -1; \
  catalogoCom("tt13293588", "series", "Show"); } while (0)

// The account's add-on list is still to come.
static int contaPendente;
static int fakeEsperaConta(void) { return contaPendente; }
// How long the card's lookup waits, in ms.
static long simklEsperou(void) {
  struct timespec x, y;
  clock_gettime(CLOCK_MONOTONIC, &x);
  assert(simklEsperarAddons());
  clock_gettime(CLOCK_MONOTONIC, &y);
  return (y.tv_sec - x.tv_sec) * 1000 + (y.tv_nsec - x.tv_nsec) / 1000000;
}
static void *sondarLogo(void *u) { (void)u; usleep(200 * 1000); __atomic_store_n(&naoSondado, 0, __ATOMIC_RELEASE); return NULL; }

int main(void) {
  // #524: provider mappings and nested IDs must not replace catalog identity.
  {
    const char *json =
      "{\"_provider\":{\"imdb_id\":\"tt1629757\",\"id\":\"tt1629757\"},"
      "\"id\":\"kitsu:41402\",\"imdb_id\":\"tt9054364\",\"type\":\"series\","
      "\"name\":\"That Time I Got Reincarnated as a Slime\",\"poster\":\"https://p/anime.jpg\"}";
    CatItem d;
    assert(deMeta(json, json + strlen(json), "series", &d));
    assert(!strcmp(d.imdb, "kitsu:41402"));
    assert(!strcmp(d.tipo, "series"));
    json = "{\"name\":\"Legacy movie\",\"poster\":\"https://p/movie.jpg\","
           "\"imdb_id\":\"tt1629757\"}";
    assert(deMeta(json, json + strlen(json), "movie", &d));
    assert(!strcmp(d.imdb, "tt1629757"));
    json = "{\"name\":\"Movie\",\"poster\":\"https://p/movie.jpg\","
           "\"id\":\"tt1629757\"}";
    assert(deMeta(json, json + strlen(json), "movie", &d));
    assert(!strcmp(d.imdb, "tt1629757"));
    puts("ok  catalog identity stays at the root; legacy IMDb fallback preserved");
  }
  // 1) deMeta: o `type` do item vence o "anime" do catalogo; o "type" de
  //    trailers[] (aninhado, e vem ANTES) nao conta.
  { const char *js =
      "{\"trailers\":[{\"source\":\"x\",\"type\":\"Trailer\"}],"
      "\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"Mushoku Tensei\","
      "\"poster\":\"https://p/x.jpg\"}";
    CatItem d;
    assert(deMeta(js, js + strlen(js), "anime", &d));
    assert(!strcmp(d.tipo, "series"));
    const char *js2 =
      "{\"id\":\"tt13293588\",\"name\":\"Mushoku Tensei\",\"poster\":\"https://p/x.jpg\"}";
    assert(deMeta(js2, js2 + strlen(js2), "anime", &d));
    assert(!strcmp(d.tipo, "anime"));   // sem prova, nao inventa
    const char *js3 =
      "{\"id\":\"tt1\",\"type\":\"other\",\"name\":\"X\",\"poster\":\"https://p/x.jpg\"}";
    assert(deMeta(js3, js3 + strlen(js3), "movie", &d));
    assert(!strcmp(d.tipo, "movie")); }
  puts("ok  tipo do item (movie/series) vence o do catalogo; o resto fica");

  // 2) Item "anime" sem tipo proprio: pergunta como serie, publica episodios,
  //    grava "series", nao traz o diretor do filme homonimo.
  limparCacheMeta();
  catalogoCom("tt13293588", "anime", "Mushoku Tensei: Jobless Reincarnation");
  abrir();
  assert(pediu("/meta/series/tt13293588.json"));
  assert(!pediu("/meta/movie/tt13293588.json"));
  { const CatItem *ci = cat_item(0);
    assert(ci);
    assert(!strcmp(ci->tipo, "series"));
    assert(ci->direcao[0] == 0);
    assert(ci->nTemporadas == 2);
    assert(ci->tmdb == 0);           // 94664 sem tipo provado nao fica
    assert(cat_n_episodios(0) == 3); }
  puts("ok  anime vira serie pelo /meta: 3 episodios, 2 temporadas, sem Jancso");

  // 3) Cache por tipo: o corpo do filme guardado para o mesmo id NAO serve a
  //    serie. Simula a sequencia do log: aberto como filme, depois como serie.
  limparCacheMeta();
  catalogoCom("tt13293588", "movie", "Mushoku Tensei: Jobless Reincarnation");
  abrir();
  assert(pediu("/meta/movie/tt13293588.json"));
  catalogoCom("tt13293588", "series", "Mushoku Tensei: Jobless Reincarnation");
  abrir();
  assert(pediu("/meta/series/tt13293588.json"));   // nao leu o do filme
  assert(cat_n_episodios(0) == 3);
  assert(cat_item(0)->direcao[0] == 0);
  puts("ok  cache do /meta separa filme e serie do mesmo id");

  // 4) Filme de verdade: um pedido, /meta/movie, tipo intacto.
  limparCacheMeta();
  catalogoCom("tt0111161", "movie", "The Shawshank Redemption");
  abrir();
  assert(nPedidos >= 1 && strstr(pedidos[0], "/meta/movie/tt0111161.json"));
  assert(!pediu("/meta/series/"));
  assert(!strcmp(cat_item(0)->tipo, "movie"));
  assert(!strcmp(cat_item(0)->direcao, "Frank Darabont"));
  puts("ok  filme continua um pedido so a /meta/movie");

  // 5) Id que nao e do IMDb nao vai ao Cinemeta (nem vira a chave "kitsu").
  limparCacheMeta();
  catalogoCom("kitsu:41370", "anime", "Mushoku Tensei");
  abrir();
  assert(!pediu("cinemeta"));
  assert(fioEpVivo == 0);
  puts("ok  id kitsu: nao pede /meta ao Cinemeta");

  // 6) As puras.
  { const char *t[2];
    assert(desc_meta_tipos("series", t) == 1 && !strcmp(t[0], "series"));
    assert(desc_meta_tipos("movie", t) == 1 && !strcmp(t[0], "movie"));
    assert(desc_meta_tipos("anime", t) == 2 && !strcmp(t[0], "series") && !strcmp(t[1], "movie"));
    assert(desc_meta_tipos("", t) == 2);
    assert(desc_meta_tem_temporadas(META_SERIE));
    assert(!desc_meta_tem_temporadas(META_FILME_ERRADO)); }
  // 7) Cinemeta com MENOS episodios que o addon de metadados (#174, #175): a
  //    lista do addon entra no lugar. Com o addon trazendo igual ou menos, a
  //    do Cinemeta fica.
  limparCacheMeta();
  addonMeta = 1;
  addonResp = META_SERIE_ADDON;
  catalogoCom("tt13293588", "series", "Mushoku Tensei: Jobless Reincarnation");
  abrir();
  assert(pediu("addon.test/SEGREDO/meta/series/tt13293588.json"));
  assert(cat_n_episodios(0) == 5);
  puts("ok  addon com mais episodios que o Cinemeta: lista do addon");
  limparCacheMeta();
  assert(desc_meta_n_episodios(META_SERIE) == 3);
  assert(desc_meta_n_episodios(META_FILME_ERRADO) == 0);
  assert(desc_meta_n_episodios(NULL) == 0);
  addonMeta = 0;
  catalogoCom("tt13293588", "series", "Mushoku Tensei: Jobless Reincarnation");
  abrir();
  assert(!pediu("addon.test"));
  assert(cat_n_episodios(0) == 3);
  puts("ok  sem addon de meta a lista do Cinemeta fica como era");
  // 8) ITEM RASO (#176): o que "Salvos" e a lista do Trakt entregam (titulo,
  //    poster, fundo/logo do metahub, "14" do Trakt) sai do detalhe igual ao
  //    que a busca entrega: sinopse, ano, tmdb, fundo e logo do /meta.
  limparCacheMeta();
  { CatItem it;
    memset(&it, 0, sizeof it);
    snprintf(it.imdb, sizeof it.imdb, "tt0000176");
    snprintf(it.tipo, sizeof it.tipo, "movie");
    snprintf(it.titulo, sizeof it.titulo, "Filme Salvo");
    snprintf(it.poster, sizeof it.poster, "https://p.test/poster.jpg");
    snprintf(it.backdrop, sizeof it.backdrop, "https://images.metahub.space/background/medium/tt0000176/img");
    snprintf(it.logo, sizeof it.logo, "https://images.metahub.space/logo/medium/tt0000176/img");
    snprintf(it.classificacao, sizeof it.classificacao, "14");
    it.naLista = 1;
    cat_definir_tudo(&it, 1, NULL, 0); }
  abrir();
  { const CatItem *ci = cat_item(0);
    assert(ci);
    assert(!strcmp(ci->sinopse, "Sinopse de verdade."));
    assert(!strncmp(ci->meta, "2019", 4));
    assert(ci->tmdb == 4242);
    assert(!strcmp(ci->backdrop, "https://p.test/fundo.jpg"));
    assert(!strcmp(ci->logo, "https://p.test/logo.png"));
    assert(ci->classificacao[0] == 0);
    assert(ci->naLista == 1);                            // o que era do item fica
    assert(!strcmp(ci->poster, "https://p.test/poster.jpg")); }
  puts("ok  item raso (salvos/Trakt) sai do detalhe com o meta da busca");
  // Item que JA tem sinopse nao e tocado (o do catalogo/busca).
  limparCacheMeta();
  { CatItem it;
    memset(&it, 0, sizeof it);
    snprintf(it.imdb, sizeof it.imdb, "tt0000176");
    snprintf(it.tipo, sizeof it.tipo, "movie");
    snprintf(it.titulo, sizeof it.titulo, "Filme Salvo");
    snprintf(it.poster, sizeof it.poster, "https://p.test/poster.jpg");
    snprintf(it.backdrop, sizeof it.backdrop, "https://x.test/outro-fundo.jpg");
    snprintf(it.sinopse, sizeof it.sinopse, "Sinopse do catalogo.");
    cat_definir_tudo(&it, 1, NULL, 0); }
  abrir();
  assert(!strcmp(cat_item(0)->sinopse, "Sinopse do catalogo."));
  assert(!strcmp(cat_item(0)->backdrop, "https://x.test/outro-fundo.jpg"));
  puts("ok  item completo nao e sobrescrito");

  // ===========================================================================
  // #176: CONTEUDO LOCALIZADO. O usuario tem um addon de metadados em ucraniano
  // e via o titulo, os episodios e a sinopse em ingles do Cinemeta.
  // ===========================================================================
  { static const char *EN =
      "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"Jobless Reincarnation\","
      "\"description\":\"A 34-year-old is reborn.\",\"genres\":[\"Animation\",\"Fantasy\"],"
      "\"cast\":[\"Yumi Uchiyama\"],\"videos\":["
      "{\"id\":\"tt13293588:1:1\",\"season\":1,\"episode\":1,\"name\":\"Jobless Reincarnation\","
      "\"overview\":\"English 1\",\"thumbnail\":\"https://c/t1.jpg\"},"
      "{\"id\":\"tt13293588:1:2\",\"season\":1,\"episode\":2,\"name\":\"Getting Ahead of Myself\","
      "\"overview\":\"English 2\",\"thumbnail\":\"https://c/t2.jpg\"},"
      "{\"id\":\"tt13293588:2:1\",\"season\":2,\"episode\":1,\"name\":\"The Brokenhearted Mage\","
      "\"overview\":\"English 3\",\"thumbnail\":\"https://c/t3.jpg\"}]}}";
    static const char *UK3 =
      "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\","
      "\"name\":\"Реінкарнація безробітного\",\"description\":\"Тридцятичотирирічний чоловік renasce.\","
      "\"genres\":[\"Анімація\",\"Фентезі\"],\"videos\":["
      "{\"season\":1,\"episode\":1,\"name\":\"Перший епізод\",\"overview\":\"Опис 1\"},"
      "{\"season\":1,\"episode\":2,\"name\":\"Другий епізод\",\"overview\":\"Опис 2\"},"
      "{\"season\":2,\"episode\":1,\"name\":\"Третій епізод\",\"overview\":\"Опис 3\"}]}}";
    static const char *UK2 =
      "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"Реінкарнація\","
      "\"videos\":[{\"season\":1,\"episode\":1,\"name\":\"Перший епізод\",\"overview\":\"Опис 1\"},"
      "{\"season\":1,\"episode\":2,\"name\":\"Другий епізод\",\"overview\":\"Опис 2\"}]}}";
    const CatEp *e;
    cineSerie = EN;
    addonMeta = 1;
    addonTipo = "/series/";
    fakeIdioma = "en-US";

    // 8) SEM a preferencia e em ingles: nada muda (o Cinemeta continua mandando).
    limparCacheMeta();
    fakeMetaExterno = 0;
    addonResp = UK3;
    catalogoCom("tt13293588", "series", "Jobless Reincarnation");
    abrir();
    assert(cat_n_episodios(0) == 3);
    e = cat_episodio(0, 0);
    assert(!strcmp(e->nome, "Jobless Reincarnation") && !strcmp(e->sinopse, "English 1"));
    assert(!strcmp(cat_item(0)->titulo, "Jobless Reincarnation"));
    puts("ok  #176: sem a preferencia e em ingles o Cinemeta segue mandando");

    // 9) COM "Prefere a ficha do addon" (ajustes_meta_externo) e episodios de
    //    verdade no addon: desde #794 a lista e o texto dos episodios sao so do
    //    addon. Em particular, still/data vazios NAO caem num fallback de outra
    //    numeracao — a regressao de anime da #747. A URL do addon nao vai ao
    //    log (o teste so ve o nome, "addon").
    limparCacheMeta();
    fakeMetaExterno = 1;
    catalogoCom("tt13293588", "series", "Jobless Reincarnation");
    abrir();
    assert(cat_n_episodios(0) == 3);
    e = cat_episodio(0, 0);
    assert(!strcmp(e->nome, "Перший епізод") && !strcmp(e->sinopse, "Опис 1"));
    assert(!e->thumb[0] && !e->dataIso[0]);               /* sem fallback fora do addon */
    e = cat_episodio(0, 2);
    assert(e->temporada == 2 && !strcmp(e->nome, "Третій епізод"));
    assert(!strcmp(cat_item(0)->titulo, "Реінкарнація безробітного"));
    assert(strstr(cat_item(0)->sinopse, "Тридцятичотирирічний"));
    assert(strstr(cat_item(0)->genero, "Анімація"));
    assert(cat_item(0)->nElenco == 0);                    /* ficha exclusiva do addon (#794) */
    assert(cat_item(0)->nTemporadas == 2);
    puts("ok  #176: com a preferencia, titulo/sinopse/generos/episodios saem do addon");

    // 10) Addon com MENOS episodios tambem e exclusivo quando a preferencia
    //     esta ligada: melhor mostrar so os dois episodios reais do addon que
    //     completar o terceiro com um par de outra numeracao/provedor (#794/#747).
    limparCacheMeta();
    addonResp = UK2;
    catalogoCom("tt13293588", "series", "Jobless Reincarnation");
    abrir();
    assert(cat_n_episodios(0) == 2);
    assert(!strcmp(cat_episodio(0, 0)->nome, "Перший епізод"));
    assert(!strcmp(cat_episodio(0, 1)->sinopse, "Опис 2"));
    puts("ok  #794: addon preferido com menos episodios nao recebe fallback de outra numeracao");

    // 11) Addon sem resposta valida ("meta":null) nao apaga o texto do Cinemeta.
    limparCacheMeta();
    addonResp = "{\"meta\":null}";
    catalogoCom("tt13293588", "series", "Jobless Reincarnation");
    abrir();
    assert(!strcmp(cat_item(0)->titulo, "Jobless Reincarnation"));
    assert(!strcmp(cat_episodio(0, 0)->nome, "Jobless Reincarnation"));
    puts("ok  #176: meta invalida do addon nao apaga nada");

    // 12) SEM a preferencia, UI em ucraniano-like (idioma nao ingles) e TMDB
    //     ligado: quem traduz e o TMDB. O addon NAO manda; o nome do episodio vem
    //     do TMDB, e "Episodio 2" (sem traducao) nao entra.
    limparCacheMeta();
    fakeMetaExterno = 0;
    fakeIdioma = "uk-UA";
    fakeTmdbBasico = 1;
    desc_tmdb_definir("0123456789abcdef0123456789abcdef");
    addonResp = UK3;
    tmdbFind = "{\"tv_results\":[{\"id\":555}]}";
    tmdbTemp1 =
      "{\"episodes\":["
      "{\"episode_number\":1,\"name\":\"Безробітне переродження\",\"overview\":\"TMDB 1\",\"vote_average\":8.1},"
      "{\"episode_number\":2,\"name\":\"Епізод 2\",\"overview\":\"\"}]}";
    catalogoCom("tt13293588", "series", "Jobless Reincarnation");
    abrir();
    assert(pediu("themoviedb.org/3/tv/555/season/1?"));
    assert(!strcmp(cat_item(0)->titulo, "Jobless Reincarnation"));    /* addon nao mandou */
    e = cat_episodio(0, 0);
    assert(!strcmp(e->nome, "Безробітне переродження") && !strcmp(e->sinopse, "TMDB 1"));
    assert(e->nota == 81);
    e = cat_episodio(0, 1);
    assert(!strcmp(e->nome, "Getting Ahead of Myself"));              /* generico fica de fora */
    assert(!strcmp(e->sinopse, "English 2"));
    puts("ok  #176: com TMDB num idioma nao ingles o nome do episodio vem traduzido; generico nao entra");

    // 13) COM a preferencia e o TMDB tambem ligado: o addon manda e o TMDB so
    //     preenche o que ficou vazio (nao pisa no texto do addon).
    limparCacheMeta();
    fakeMetaExterno = 1;
    catalogoCom("tt13293588", "series", "Jobless Reincarnation");
    abrir();
    assert(!strcmp(cat_episodio(0, 0)->nome, "Перший епізод"));
    assert(!strcmp(cat_episodio(0, 0)->sinopse, "Опис 1"));
    assert(cat_episodio(0, 0)->nota == 81);                           /* nota do TMDB entra */
    assert(!strcmp(cat_item(0)->titulo, "Реінкарнація безробітного")); /* sem /tv/555 aqui: o caso #209 (30) cobre o TMDB por cima */
    puts("ok  #176: addon preferido + TMDB: o texto do addon nao e pisado, a nota entra");

    // 14) FILME com a preferencia: /meta/movie do addon manda no titulo/sinopse.
    limparCacheMeta();
    fakeTmdbBasico = 0;
    tmdbFind = NULL; tmdbTemp1 = NULL;
    addonTipo = "/movie/";
    addonResp = "{\"meta\":{\"id\":\"tt0111161\",\"type\":\"movie\",\"name\":\"Втеча з Шоушенка\","
                "\"description\":\"Опис фільму\",\"genres\":[\"Драма\"]}}";
    catalogoCom("tt0111161", "movie", "The Shawshank Redemption");
    abrir();
    assert(!strcmp(cat_item(0)->titulo, "Втеча з Шоушенка"));
    assert(!strcmp(cat_item(0)->sinopse, "Опис фільму"));
    assert(!strcmp(cat_item(0)->genero, "Filme  \xc2\xb7  Драма"));   /* tipo + genero: o hero descarta o 1o trecho */
    assert(!strcmp(cat_item(0)->direcao, "Frank Darabont"));          /* resto do Cinemeta */
    puts("ok  #176: filme com a preferencia: titulo/sinopse/generos do addon, resto do Cinemeta");

    // 15) O NOME GENERICO (funcao pura).
    assert(cat_nome_episodio_generico("Episode 3", 3));
    assert(cat_nome_episodio_generico("Episódio 12", 12));
    assert(cat_nome_episodio_generico("Серія 3", 3));
    assert(cat_nome_episodio_generico("#3", 3));
    assert(cat_nome_episodio_generico("", 3));
    assert(!cat_nome_episodio_generico("Episode 3", 4));
    assert(!cat_nome_episodio_generico("The Brokenhearted Mage", 1));
    assert(!cat_nome_episodio_generico("Season Finale 3", 3));
    assert(!cat_nome_episodio_generico("Apollo 13 Pt 2", 2));
    puts("ok  #176: nome generico do TMDB reconhecido, titulo de verdade nao");

    // 16) Mescla pura: modo TEXTO troca; modo VAZIOS so preenche.
    { CatEp a[2], o[2];
      memset(a, 0, sizeof a); memset(o, 0, sizeof o);
      a[0].temporada = 1; a[0].episodio = 1; snprintf(a[0].nome, sizeof a[0].nome, "A");
      a[1].temporada = 1; a[1].episodio = 2;
      o[0].temporada = 1; o[0].episodio = 1; snprintf(o[0].nome, sizeof o[0].nome, "O");
      snprintf(o[0].thumb, sizeof o[0].thumb, "t");
      o[1].temporada = 1; o[1].episodio = 2; snprintf(o[1].nome, sizeof o[1].nome, "O2");
      desc_mesclar_episodios(a, 2, o, 2, DESC_MESCLA_VAZIOS);
      assert(!strcmp(a[0].nome, "A") && !strcmp(a[1].nome, "O2") && !strcmp(a[0].thumb, "t"));
      desc_mesclar_episodios(a, 2, o, 2, DESC_MESCLA_TEXTO);
      assert(!strcmp(a[0].nome, "O")); }
    puts("ok  #176: mescla de episodios: texto sobrepoe, vazios so preenche");

    // #747: Tokyo Revengers-style — mescla TEXTO troca dataIso no par, nao data de S1 em S3.
    { CatEp b[1], addon[1];
      memset(b, 0, sizeof b); memset(addon, 0, sizeof addon);
      b[0].temporada = 3; b[0].episodio = 5;
      snprintf(b[0].dataIso, sizeof b[0].dataIso, "%s", "2023-03-01");
      addon[0].temporada = 3; addon[0].episodio = 5;
      snprintf(addon[0].dataIso, sizeof addon[0].dataIso, "%s", "2024-10-01T00:00:00.000Z");
      desc_mesclar_episodios(b, 1, addon, 1, DESC_MESCLA_TEXTO);
      assert(!strcmp(b[0].dataIso, "2024-10-01T00:00:00.000Z"));
      assert(b[0].data[0]); }
    { CatEp b[1], addon[1];
      memset(b, 0, sizeof b); memset(addon, 0, sizeof addon);
      b[0].temporada = 2; b[0].episodio = 1;
      snprintf(b[0].dataIso, sizeof b[0].dataIso, "%s", "2022-01-01");
      addon[0].temporada = 2; addon[0].episodio = 1;
      snprintf(addon[0].dataIso, sizeof addon[0].dataIso, "%s", "2024-06-15");
      desc_mesclar_episodios(b, 1, addon, 1, DESC_MESCLA_VAZIOS);
      assert(!strcmp(b[0].dataIso, "2022-01-01")); }
    puts("ok  #747: mescla TEXTO troca dataIso do episodio no par certo");

    // CW / SPOTLIGHT ----------------------------------------------------------
    // 17) Texto localizado de um item do Continuar (titulo em ingles do Trakt):
    //     pela FICHA DO ADDON quando preferida, com um pedido por titulo.
    limparCacheMeta();
    memset(locCache, 0, sizeof locCache);
    fakeMetaExterno = 1;
    { CatItem it[2];
      memset(it, 0, sizeof it);
      snprintf(it[0].imdb, sizeof it[0].imdb, "tt0111161");
      snprintf(it[0].tipo, sizeof it[0].tipo, "movie");
      snprintf(it[0].titulo, sizeof it[0].titulo, "The Shawshank Redemption");
      snprintf(it[0].sinopse, sizeof it[0].sinopse, "English overview");
      it[0].poster[0] = 'x';
      snprintf(it[1].imdb, sizeof it[1].imdb, "cs:channel:abc");   /* canal: fora */
      snprintf(it[1].tipo, sizeof it[1].tipo, "channel");
      snprintf(it[1].titulo, sizeof it[1].titulo, "Canal");
      cat_definir_tudo(it, 2, NULL, 0);
      nPedidos = 0;
      desc_localizar_indices((int[]){ 0, 1 }, 2);
      while (locVivo) usleep(2000);
      assert(!strcmp(cat_item(0)->titulo, "Втеча з Шоушенка"));
      assert(!strcmp(cat_item(0)->sinopse, "Опис фільму"));
      assert(!strcmp(cat_item(1)->titulo, "Canal"));
      assert(nPedidos == 1);                                  /* canal nao pergunta */
      /* de novo: cache, nenhum pedido */
      nPedidos = 0;
      desc_localizar_indices((int[]){ 0 }, 1);
      while (locVivo) usleep(2000);
      assert(nPedidos == 0);
      /* refazer a fileira: o texto ja localizado entra sem rede */
      { CatItem v[1];
        memset(v, 0, sizeof v);
        snprintf(v[0].imdb, sizeof v[0].imdb, "tt0111161:1:2");
        snprintf(v[0].tipo, sizeof v[0].tipo, "movie");
        snprintf(v[0].titulo, sizeof v[0].titulo, "The Shawshank Redemption");
        assert(aplicarLocCache(v, 1) == 1);
        assert(!strcmp(v[0].titulo, "Втеча з Шоушенка"));
        assert(nPedidos == 0); } }
    puts("ok  #176: Continuar/destaque: titulo e sinopse do addon, um pedido por titulo, cache, canal fora");

    // 18) Sem addon e sem preferencia, o TMDB no idioma configurado traduz.
    limparCacheMeta();
    memset(locCache, 0, sizeof locCache);
    fakeMetaExterno = 0;
    addonMeta = 0;
    fakeTmdbBasico = 1;
    tmdbFind = "{\"movie_results\":[{\"id\":278}]}";
    tmdbFilme = "{\"id\":278,\"title\":\"Втеча з Шоушенка (TMDB)\",\"overview\":\"Опис TMDB\","
                "\"genres\":[{\"id\":18,\"name\":\"Драма\"}]}";
    { CatItem it[1];
      memset(it, 0, sizeof it);
      snprintf(it[0].imdb, sizeof it[0].imdb, "tt0111161");
      snprintf(it[0].tipo, sizeof it[0].tipo, "movie");
      snprintf(it[0].titulo, sizeof it[0].titulo, "The Shawshank Redemption");
      it[0].poster[0] = 'x';
      cat_definir_tudo(it, 1, NULL, 0);
      desc_localizar_indices((int[]){ 0 }, 1);
      while (locVivo) usleep(2000);
      assert(!strcmp(cat_item(0)->titulo, "Втеча з Шоушенка (TMDB)"));
      assert(!strcmp(cat_item(0)->sinopse, "Опис TMDB")); }
    puts("ok  #176: Continuar/destaque: sem addon, o TMDB no idioma configurado traduz");

    // 19) Em ingles e sem a preferencia nao ha o que localizar: zero pedidos.
    memset(locCache, 0, sizeof locCache);
    fakeIdioma = "en-US";
    nPedidos = 0;
    { CatItem it[1];
      memset(it, 0, sizeof it);
      snprintf(it[0].imdb, sizeof it[0].imdb, "tt0111161");
      snprintf(it[0].tipo, sizeof it[0].tipo, "movie");
      snprintf(it[0].titulo, sizeof it[0].titulo, "The Shawshank Redemption");
      it[0].poster[0] = 'x';
      cat_definir_tudo(it, 1, NULL, 0);
      desc_localizar_indices((int[]){ 0 }, 1);
      assert(!locVivo);
      assert(nPedidos == 0);
      assert(!strcmp(cat_item(0)->titulo, "The Shawshank Redemption")); }
    puts("ok  #176: em ingles e sem a preferencia nada e localizado (zero pedidos)");


    // 20) SINOPSE NO IDIOMA DA INTERFACE, em todos os idiomas, inclusive num
    //     filme SEM elenco no Cinemeta (antes fotosDoElenco saia cedo). O pedido
    //     leva language=<idioma>; o vazio do TMDB (sem traducao) deixa o ingles.
    { static const struct { const char *tag, *sin, *cast; } L[] = {
        { "pt-BR", "Sinopse em portugu\xc3\xaas.",  "pt" },
        { "fr-FR", "Synopsis en fran\xc3\xa7" "ais.", "fr" },
        { "de-DE", "Handlung auf Deutsch.",          "de" },
        { "es-ES", "Sinopsis en espa\xc3\xb1ol.",   "es" },
        { "ro-RO", "Rezumat \xc3\xaen rom\xc3\xa2n\xc4\x83.", "ro" },
        { "uk-UA", "\xd0\x9e\xd0\xbf\xd0\xb8\xd1\x81 \xd1\x83\xd0\xba\xd1\x80\xd0\xb0\xd1\x97\xd0\xbd\xd1\x81\xd1\x8c\xd0\xba\xd0\xbe\xd1\x8e.", "uk" },
        { "ru-RU", "\xd0\x9e\xd0\xbf\xd0\xb8\xd1\x81\xd0\xb0\xd0\xbd\xd0\xb8\xd0\xb5 \xd0\xbf\xd0\xbe-\xd1\x80\xd1\x83\xd1\x81\xd1\x81\xd0\xba\xd0\xb8.", "ru" },
      };
      size_t li;
      desc_tmdb_definir("0123456789abcdef0123456789abcdef");
      fakeTmdbBasico = 1;
      fakeMetaExterno = 0;
      tmdbFind = "{\"movie_results\":[{\"id\":278}]}";
      for (li = 0; li < sizeof L / sizeof *L; li++) {
        char corpoTmdb[400], marca[32];
        fakeIdioma = L[li].tag;
        snprintf(corpoTmdb, sizeof corpoTmdb,
                 "{\"id\":278,\"title\":\"T\",\"overview\":\"%s\",\"genres\":[]}", L[li].sin);
        tmdbFilme = corpoTmdb;
        limparCacheMeta();
        catalogoCom("tt0000178", "movie", "Movie Without Cast");
        abrir();
        snprintf(marca, sizeof marca, "language=%s", L[li].tag);
        assert(pediu(marca));
        assert(cat_item(0)->nElenco == 0);
        if (strcmp(cat_item(0)->sinopse, L[li].sin) != 0) {
          printf("FALHOU %s: sinopse '%s'\n", L[li].tag, cat_item(0)->sinopse);
          return 1;
        }
      }
      /* GENEROS do Cinemeta (ingles) chegam com o tipo na frente e traduzidos:
         o hero descarta o 1o trecho, entao sem o tipo "Action" sumia. */
      assert(!strcmp(cat_item(0)->genero,
                     "Filme  \xc2\xb7  A\xc3\xa7\xc3\xa3o  \xc2\xb7  Fic\xc3\xa7\xc3\xa3o cient\xc3\xad" "fica"));
      /* TMDB sem traducao (overview vazio): fica a sinopse em ingles do Cinemeta. */
      fakeIdioma = "ru-RU";
      tmdbFilme = "{\"id\":278,\"title\":\"\",\"overview\":\"\",\"genres\":[]}";
      limparCacheMeta();
      catalogoCom("tt0000178", "movie", "Movie Without Cast");
      abrir();
      assert(!strcmp(cat_item(0)->sinopse, "English plot."));
      /* TMDB desligado (sem chave/ajuste): nem /find. */
      fakeTmdbBasico = 0;
      limparCacheMeta();
      catalogoCom("tt0000178", "movie", "Movie Without Cast");
      abrir();
      assert(!pediu("/movie/278?"));
      assert(!strcmp(cat_item(0)->sinopse, "English plot.")); }
    puts("ok  sinopse do TMDB no idioma da interface (pt fr de es ro uk ru), inclusive sem elenco; vazio mantem o ingles");

    // 21) EPISODIOS: nome e sinopse traduzidos em qualquer idioma que nao seja o ingles.
    { static const char *TAGS[] = { "pt-BR", "fr-FR", "de-DE", "es-ES", "ro-RO", "uk-UA", "ru-RU" };
      size_t li;
      for (li = 0; li < sizeof TAGS / sizeof *TAGS; li++) {
        CatEp e[1];
        memset(e, 0, sizeof e);
        e[0].temporada = 1; e[0].episodio = 1;
        snprintf(e[0].nome, sizeof e[0].nome, "English name");
        snprintf(e[0].sinopse, sizeof e[0].sinopse, "English overview");
        fakeIdioma = TAGS[li];
        assert(idiomaNaoIngles());
        assert(desc_tmdb_notas_temporada_ex(
          "{\"episodes\":[{\"episode_number\":1,\"vote_average\":7.5,"
          "\"name\":\"Nome local\",\"overview\":\"Resumo local\"}]}",
          e, 1, 1, DESC_EPT_SINOPSE | DESC_EPT_NOME) == 1);
        assert(!strcmp(e[0].nome, "Nome local") && !strcmp(e[0].sinopse, "Resumo local"));
      }
      fakeIdioma = "en-US";
      assert(!idiomaNaoIngles()); }
    puts("ok  nome/sinopse de episodio do TMDB valem em todos os idiomas (idiomaNaoIngles)");

    // 22) Valores crus do TMDB/Trakt/Cinemeta: status, pais e duracao.
    { char b[200];
      assert(!strcmp(desc_status_chave("Returning Series", 1), "Em exibi\xc3\xa7\xc3\xa3o"));
      assert(!strcmp(desc_status_chave("returning series", 1), "Em exibi\xc3\xa7\xc3\xa3o"));
      assert(!strcmp(desc_status_chave("Ended", 1), "Finalizada"));
      assert(!strcmp(desc_status_chave("Canceled", 1), "Cancelada"));
      assert(!strcmp(desc_status_chave("Canceled", 0), "Cancelado"));
      assert(!strcmp(desc_status_chave("Post Production", 0), "Em p\xc3\xb3s-produ\xc3\xa7\xc3\xa3o"));
      assert(!strcmp(desc_status_chave("Released", 0), "Lan\xc3\xa7" "ado"));
      assert(desc_status_chave("Algo Novo", 0) == NULL);
      assert(desc_status_chave("", 0) == NULL);
      desc_pais_txt("United States of America, Canada", b, sizeof b);
      assert(!strcmp(b, "Estados Unidos, Canad\xc3\xa1"));
      desc_pais_txt("Freedonia,  Japan ", b, sizeof b);     /* desconhecido passa cru */
      assert(!strcmp(b, "Freedonia, Jap\xc3\xa3o"));
      desc_pais_txt("", b, sizeof b);
      assert(b[0] == 0);
      desc_duracao_txt("142 min", b, sizeof b);   assert(!strcmp(b, "2h 22min"));
      desc_duracao_txt("2h 22min", b, sizeof b);  assert(!strcmp(b, "2h 22min"));
      desc_duracao_txt("1 h 54 min", b, sizeof b); assert(!strcmp(b, "1h 54min"));
      desc_duracao_txt("45 min", b, sizeof b);    assert(!strcmp(b, "45min"));
      desc_duracao_txt("2h", b, sizeof b);        assert(!strcmp(b, "2h"));
      desc_duracao_txt("120", b, sizeof b);       assert(!strcmp(b, "2h"));
      desc_duracao_txt("3 temporadas", b, sizeof b); assert(!strcmp(b, "3 temporadas"));
      desc_duracao_txt("", b, sizeof b);          assert(b[0] == 0);
      desc_duracao_min(0, b, sizeof b);           assert(b[0] == 0); }
    puts("ok  status/pais/duracao crus viram chaves da tabela (desconhecido passa cru)");

    tmdbFind = tmdbTemp1 = tmdbFilme = NULL;
    cineSerie = NULL; addonResp = NULL; addonTipo = "/series/";
    fakeMetaExterno = fakeTmdbBasico = 0; fakeIdioma = "pt-BR";
    tmdbChave[0] = 0;
  }

  // ===========================================================================
  // CATALOGO PRIMEIRO (metaCatalogo): anime e outros titulos de catalogo de addon
  // com id proprio (kitsu:, mal:, xperience:...) abrem com a ficha e os episodios
  // do addon que os publicou.
  // ===========================================================================
  { static const char *KITSU_META =
      "{\"meta\":{\"id\":\"kitsu:41370\",\"type\":\"series\",\"name\":\"Mushoku Tensei\","
      "\"description\":\"Sinopse do Kitsu.\",\"genres\":[\"Anime\",\"Fantasia\"],"
      "\"videos\":["
      "{\"id\":\"kitsu:41370:1\",\"title\":\"Desempregado\",\"season\":1,\"episode\":1,"
      "\"thumbnail\":\"https://k.test/1.jpg\",\"released\":\"2021-01-11T00:00:00.000Z\"},"
      "{\"id\":\"kitsu:41370:2\",\"title\":\"Segundo\",\"season\":1,\"episode\":2},"
      "{\"id\":\"kitsu:41370:3\",\"title\":\"Terceiro\",\"episode\":3}]}}";
    int i;
    addonMeta = 0; addonResp = NULL; cineSerie = NULL;
    fakeMetaExterno = fakeTmdbBasico = 0; fakeSoCinemeta = 0;
    fakeIdioma = "en-US";

    // 20) Id "kitsu:" de catalogo de anime: os episodios vem do PROPRIO addon,
    //     com o id de video dele, e o Cinemeta nao e perguntado (nao ha "tt").
    nFake = 2;
    fake[0] = (FakeAddon){ "Outro", "https://outro.test/SEGREDO2", "org.outro", "mal:", 0 };
    fake[1] = (FakeAddon){ "Anime Kitsu", "https://kitsu.test/SEGREDO", "org.kitsu", "kitsu:", 0 };
    limparCacheMeta(); nRotas = 0;
    rota("kitsu.test/SEGREDO/meta/series/kitsu:41370.json", KITSU_META);
    catalogoDe("kitsu:41370", "series", "Mushoku Tensei", "org.kitsu");
    abrir();
    assert(pediu("kitsu.test/SEGREDO/meta/series/kitsu:41370.json"));
    assert(!pediu("outro.test"));                 // prefixo "mal:" nao casa
    assert(!pediu("cinemeta"));
    { const CatItem *ci = cat_item(0);
      assert(cat_n_episodios(0) == 3);           // o 3o nao tinha "season"
      assert(!strcmp(ci->imdb, "kitsu:41370"));  // o id do catalogo fica
      assert(!strcmp(ci->sinopse, "Sinopse do Kitsu."));
      // Formato de generosDe desde fix/detalhe-traducao: o tipo vem primeiro
      // (as telas descartam o 1o trecho) e o separador e "  ·  ".
      assert(strstr(ci->genero, "Anime") && strstr(ci->genero, "Fantasia"));
      assert(ci->nTemporadas == 1 && ci->temporadas[0] == 1); }
    // 21) O id de VIDEO do addon e preservado; e ele que vai a busca de fontes.
    assert(!strcmp(cat_episodio(0, 0)->vid, "kitsu:41370:1"));
    assert(!strcmp(cat_episodio(0, 0)->nome, "Desempregado"));   // "title" no lugar de "name"
    assert(!strcmp(cat_episodio(0, 0)->thumb, "https://k.test/1.jpg"));
    { char id[64];
      assert(cat_id_stream(0, 1, 2, id, sizeof id) && !strcmp(id, "kitsu:41370:2"));
      assert(cat_id_stream(0, 1, 9, id, sizeof id) && !strcmp(id, "kitsu:41370:9"));  // sem video: id:ep
      assert(cat_id_stream(0, 0, 0, id, sizeof id) && !strcmp(id, "kitsu:41370")); }
    puts("ok  catalogo primeiro: kitsu: abre com os episodios do addon, video ids preservados");

    // 22) O item de tipo "anime" (do catalogo) pede /meta/anime/ e vira serie.
    limparCacheMeta(); nRotas = 0;
    rota("kitsu.test/SEGREDO/meta/anime/kitsu:41370.json", KITSU_META);
    catalogoDe("kitsu:41370", "anime", "Mushoku Tensei", "org.kitsu");
    abrir();
    assert(pediu("/meta/anime/kitsu:41370.json"));
    assert(cat_n_episodios(0) == 3 && !strcmp(cat_item(0)->tipo, "series"));
    puts("ok  tipo \"anime\" do catalogo: pede /meta/anime/ e resolve como serie");

    // 23) idPrefixes: sem origem conhecida, so o addon cujo prefixo casa e perguntado.
    limparCacheMeta(); nRotas = 0;
    rota("kitsu.test/SEGREDO/meta/series/kitsu:41370.json", KITSU_META);
    catalogoDe("kitsu:41370", "series", "Mushoku Tensei", "");
    abrir();
    assert(pediu("kitsu.test") && !pediu("outro.test"));
    assert(cat_n_episodios(0) == 3);
    // origem que o manifesto diz NAO ser dela: nao perguntada
    fake[1].nega = 1;
    limparCacheMeta(); nRotas = 0;
    catalogoDe("kitsu:41370", "series", "Mushoku Tensei", "org.kitsu");
    abrir();
    assert(!pediu("kitsu.test"));
    assert(cat_n_episodios(0) == 0);
    fake[1].nega = 0;
    puts("ok  idPrefixes: so o addon que declara o prefixo e perguntado; recusa declarada vale");

    // 24) MESCLA: a base e a ficha do addon (id do IMDb, addon que nao e o
    //     Cinemeta); a ficha nao traz elenco nem lista -> o Cinemeta preenche o
    //     vazio, mas nunca troca a sinopse/generos da base.
    nFake = 1;
    fake[0] = (FakeAddon){ "Xperience", "https://xp.test/SEGREDO", "org.xp", "tt", 0 };
    limparCacheMeta(); nRotas = 0;
    rota("xp.test/SEGREDO/meta/series/tt13293588.json",
         "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"Mushoku do Xperience\","
         "\"description\":\"Sinopse do Xperience.\",\"genres\":[\"Aventura\"]}}");
    catalogoDe("tt13293588", "series", "Mushoku Tensei", "org.xp");
    abrir();
    { const CatItem *ci = cat_item(0);
      assert(pediu("xp.test/SEGREDO/meta/series/tt13293588.json"));
      assert(pediu("cinemeta"));                 // complemento
      assert(!strcmp(ci->sinopse, "Sinopse do Xperience."));
      assert(strstr(ci->genero, "Aventura") && !strstr(ci->genero, "Drama"));   // generos da base, nao os do Cinemeta
      assert(ci->nElenco == 3);                  // elenco vazio na base: do Cinemeta
      assert(cat_n_episodios(0) == 3);           // base sem lista: a do Cinemeta
      assert(!strcmp(cat_episodio(0, 0)->vid, "tt13293588:1:1")); }
    { char id[64];
      assert(cat_id_stream(0, 1, 2, id, sizeof id) && !strcmp(id, "tt13293588:1:2")); }
    puts("ok  mescla: a base manda; o Cinemeta so preenche elenco e episodios que faltavam");

    // 25) Addon menor: conserva os 3 pares do Cinemeta e o texto do addon.
    limparCacheMeta(); nRotas = 0;
    rota("xp.test/SEGREDO/meta/series/tt13293588.json",
         "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"Mushoku do Xperience\","
         "\"description\":\"Sinopse do Xperience.\",\"cast\":[\"Ator do Xperience\"],\"videos\":["
         "{\"season\":1,\"episode\":1,\"name\":\"Nome do Xperience\"},"
         "{\"season\":1,\"episode\":2,\"name\":\"Dois\",\"thumbnail\":\"https://xp/2.jpg\"}]}}");
    catalogoDe("tt13293588", "series", "Mushoku Tensei", "org.xp");
    abrir();
    assert(cat_n_episodios(0) == 3);
    assert(!strcmp(cat_episodio(0, 0)->nome, "Nome do Xperience"));
    // Integration also appends missing cast members from supplemental metadata.
    assert(cat_item(0)->nElenco == 4 && !strcmp(cat_item(0)->elenco[0].nome, "Ator do Xperience"));
    puts("ok  mescla: lista e elenco da base ficam; Cinemeta completa elenco ausente");

    // 26) Item do Cinemeta (origem "cinemeta"): nada muda, a lista e a do Cinemeta.
    limparCacheMeta(); nRotas = 0;
    catalogoDe("tt13293588", "series", "Mushoku Tensei", "cinemeta");
    abrir();
    assert(pediu("cinemeta") && cat_n_episodios(0) == 3);
    assert(!strcmp(cat_episodio(0, 0)->nome, "Jobless Reincarnation"));
    puts("ok  item do Cinemeta: o caminho de sempre");

    // 27) "Usar sempre o Cinemeta": o kitsu: nao vai a lugar nenhum e o item do
    //     Xperience volta ao Cinemeta puro.
    fakeSoCinemeta = 1;
    limparCacheMeta(); nRotas = 0;
    rota("xp.test/SEGREDO/meta/series/tt13293588.json",
         "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"Xperience\","
         "\"description\":\"Sinopse do Xperience.\",\"videos\":[{\"season\":1,\"episode\":1,\"name\":\"X\"}]}}");
    catalogoDe("tt13293588", "series", "Mushoku Tensei", "org.xp");
    abrir();
    assert(cat_n_episodios(0) == 3);
    assert(!strcmp(cat_episodio(0, 0)->nome, "Jobless Reincarnation"));
    nFake = 2;
    fake[0] = (FakeAddon){ "Outro", "https://outro.test/SEGREDO2", "org.outro", "mal:", 0 };
    fake[1] = (FakeAddon){ "Anime Kitsu", "https://kitsu.test/SEGREDO", "org.kitsu", "kitsu:", 0 };
    limparCacheMeta(); nRotas = 0;
    rota("kitsu.test/SEGREDO/meta/series/kitsu:41370.json", KITSU_META);
    catalogoDe("kitsu:41370", "series", "Mushoku Tensei", "org.kitsu");
    abrir();
    assert(nPedidos == 0 && fioEpVivo == 0 && cat_n_episodios(0) == 0);
    fakeSoCinemeta = 0;
    puts("ok  opt-out \"Usar sempre o Cinemeta\": volta ao comportamento de antes");

    // 28) A ficha do addon nao respondeu: o ARM (kitsu -> imdb) leva ao Cinemeta; o
    //     item continua com o id do addon e os episodios trazem o video id do IMDb.
    nFake = 1;
    fake[0] = (FakeAddon){ "Anime Kitsu", "https://kitsu.test/SEGREDO", "org.kitsu", "kitsu:", 0 };
    limparCacheMeta(); nRotas = 0;
    rota("kitsu.test/SEGREDO/meta/", NULL);      // o addon nao respondeu
    rota("arm.haglund.dev/api/v2/ids?source=kitsu&id=41370",
         "{\"kitsu\":41370,\"imdb\":\"tt13293588\",\"themoviedb\":94664}");
    catalogoDe("kitsu:41370", "series", "Mushoku Tensei", "org.kitsu");
    abrir();
    assert(pediu("arm.haglund.dev/api/v2/ids?source=kitsu&id=41370"));
    assert(pediu("/meta/series/tt13293588.json"));
    assert(!strcmp(cat_item(0)->imdb, "kitsu:41370"));
    assert(cat_n_episodios(0) == 3);
    { char id[64];
      assert(cat_id_stream(0, 1, 1, id, sizeof id) && !strcmp(id, "tt13293588:1:1")); }
    // a falha do addon foi lembrada: reabrir nao repete o pedido dele
    nPedidos = 0; fioEpVivo = 1; buscarEps(NULL);
    assert(!pediu("kitsu.test"));
    puts("ok  ARM: kitsu -> imdb -> Cinemeta quando o addon nao serve; falha lembrada");

    // 29) Um pedido por fonte e por abertura.
    nFake = 2;
    fake[0] = (FakeAddon){ "Outro", "https://outro.test/SEGREDO2", "org.outro", "mal:", 0 };
    fake[1] = (FakeAddon){ "Anime Kitsu", "https://kitsu.test/SEGREDO", "org.kitsu", "kitsu:", 0 };
    limparCacheMeta(); nRotas = 0;
    rota("kitsu.test/SEGREDO/meta/series/kitsu:41370.json", KITSU_META);
    catalogoDe("kitsu:41370", "series", "Mushoku Tensei", "org.kitsu");
    abrir();
    { int n1 = 0; for (i = 0; i < nPedidos && i < 64; i++) if (strstr(pedidos[i], "kitsu.test")) n1++;
      assert(n1 == 1); }
    puts("ok  um pedido so a fonte por abertura");

    // 29b) Addon de metadados que so atende "mal:" e item "kitsu:" sem origem: o
    //      ARM diz o mal do mesmo titulo e o addon e perguntado por ele; o item
    //      continua com o proprio id.
    nFake = 1;
    fake[0] = (FakeAddon){ "Anime MAL", "https://mal.test/SEGREDO", "org.mal", "mal:", 0 };
    limparCacheMeta(); nRotas = 0;
    rota("arm.haglund.dev/api/v2/ids?source=kitsu&id=41370",
         "{\"kitsu\":41370,\"myanimelist\":38000,\"anilist\":null,\"imdb\":null}");
    rota("mal.test/SEGREDO/meta/series/mal:38000.json",
         "{\"meta\":{\"id\":\"mal:38000\",\"type\":\"series\",\"name\":\"Mushoku Tensei\","
         "\"description\":\"Sinopse do MAL.\",\"videos\":["
         "{\"id\":\"mal:38000:1\",\"title\":\"Um\",\"season\":1,\"episode\":1},"
         "{\"id\":\"mal:38000:2\",\"title\":\"Dois\",\"season\":1,\"episode\":2},"
         "{\"id\":\"mal:38000:3\",\"title\":\"Tres\",\"season\":1,\"episode\":3}]}}");
    catalogoDe("kitsu:41370", "series", "Mushoku Tensei", "");
    abrir();
    assert(pediu("arm.haglund.dev/api/v2/ids?source=kitsu&id=41370"));
    assert(pediu("mal.test/SEGREDO/meta/series/mal:38000.json"));
    assert(!pediu("meta/series/kitsu:41370.json"));
    assert(!strcmp(cat_item(0)->imdb, "kitsu:41370"));
    assert(cat_n_episodios(0) == 3);
    // As fontes continuam no id do item: o id de video do addon de metadados
    // ("mal:38000:2") nunca chega aos addons de fonte.
    { char sid[64];
      assert(cat_id_stream(0, 1, 2, sid, sizeof sid) && !strcmp(sid, "kitsu:41370:2")); }
    puts("ok  ARM: addon so de mal: recebe o mal do mesmo titulo do kitsu; fontes no id do item");

    // 30) ISSUE #209 (LG 50NANO75SPA, 1.6.5): app e TMDB em portugues, titulo e
    //     sinopse da SERIE em ingles. "Prefere a ficha do addon de metadados" e
    //     LIGADO de fabrica (e preferExternalMetaAddonDetail=true no web, que a
    //     conta sincroniza), e textoDoAddon pega o PRIMEIRO addon que declara
    //     "meta" — no registro de uma TV pt-BR da 1.6.5: "Reacher: texto do addon
    //     Ultra MAX"; noutra, "Tensei Shitara Slime Datta Ken: texto do addon
    //     Bingecat AI Assistant". O texto em ingles desse addon travava o TMDB
    //     (DESC_MANTER_*). No web (metaDetailsScreen.js) o TMDB com "Titulo e
    //     sinopse" ligado vence a ficha de QUALQUER addon: aqui tambem, quando o
    //     idioma nao e o ingles. Vazio do TMDB (sem traducao) deixa o do addon.
    nFake = 0; nRotas = 0; addonMeta = 1;
    addonTipo = "/series/";
    cineSerie = NULL;
    fakeMetaExterno = 1;
    fakeSoCinemeta = 0;
    fakeIdioma = "pt-BR";
    fakeTmdbBasico = 1;
    desc_tmdb_definir("0123456789abcdef0123456789abcdef");
    tmdbFind = "{\"tv_results\":[{\"id\":555}]}";
    tmdbTemp1 = NULL;
    addonResp = "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\","
                "\"name\":\"Mushoku Tensei: Jobless Reincarnation\","
                "\"description\":\"A 34-year-old NEET is reincarnated.\",\"videos\":[]}}";
    limparCacheMeta();
    rota("themoviedb.org/3/tv/555?",
         "{\"id\":555,\"genres\":[{\"id\":16,\"name\":\"Anima\xc3\xa7\xc3\xa3o\"}],"
         "\"name\":\"Mushoku Tensei: Uma Segunda Chance\","
         "\"overview\":\"Um homem de 34 anos renasce em outro mundo.\"}");
    catalogoCom("tt13293588", "series", "Mushoku Tensei: Jobless Reincarnation");
    abrir();
    assert(pediu("themoviedb.org/3/tv/555?") && pediu("language=pt-BR"));
    if (strcmp(cat_item(0)->titulo, "Mushoku Tensei: Uma Segunda Chance") ||
        strcmp(cat_item(0)->sinopse, "Um homem de 34 anos renasce em outro mundo.")) {
      printf("FALHOU #209: titulo '%s' sinopse '%s'\n", cat_item(0)->titulo, cat_item(0)->sinopse);
      return 1;
    }
    puts("ok  #209: addon de meta em ingles + TMDB pt-BR: titulo e sinopse do TMDB");

    // 30b) Sem traducao no TMDB (name/overview vazios): o texto do addon fica.
    limparCacheMeta(); nRotas = 0;
    rota("themoviedb.org/3/tv/555?", "{\"id\":555,\"name\":\"\",\"overview\":\"\"}");
    catalogoCom("tt13293588", "series", "Mushoku Tensei: Jobless Reincarnation");
    abrir();
    assert(!strcmp(cat_item(0)->sinopse, "A 34-year-old NEET is reincarnated."));
    puts("ok  #209: TMDB sem traducao nao apaga o texto do addon");

    // 30c) Em ingles com a preferencia: o addon continua mandando (nada mudou).
    limparCacheMeta(); nRotas = 0;
    fakeIdioma = "en-US";
    rota("themoviedb.org/3/tv/555?", "{\"id\":555,\"name\":\"TMDB Name\",\"overview\":\"TMDB overview\"}");
    catalogoCom("tt13293588", "series", "Mushoku Tensei");
    abrir();
    assert(!strcmp(cat_item(0)->titulo, "Mushoku Tensei: Jobless Reincarnation"));
    assert(!strcmp(cat_item(0)->sinopse, "A 34-year-old NEET is reincarnated."));
    puts("ok  #209: em ingles a ficha do addon preferida segue mandando");

    // 30d) Continuar/destaque (localizarTexto): mesma regra. pt-BR, preferencia
    //      ligada, addon em ingles: o TMDB vem primeiro.
    limparCacheMeta(); nRotas = 0;
    memset(locCache, 0, sizeof locCache);
    fakeIdioma = "pt-BR";
    rota("themoviedb.org/3/tv/555?",
         "{\"id\":555,\"name\":\"Mushoku Tensei: Uma Segunda Chance\",\"overview\":\"Sinopse pt.\"}");
    { CatItem it[1];
      memset(it, 0, sizeof it);
      snprintf(it[0].imdb, sizeof it[0].imdb, "tt13293588");
      snprintf(it[0].tipo, sizeof it[0].tipo, "series");
      snprintf(it[0].titulo, sizeof it[0].titulo, "Mushoku Tensei: Jobless Reincarnation");
      it[0].poster[0] = 'x';
      cat_definir_tudo(it, 1, NULL, 0);
      desc_localizar_indices((int[]){ 0 }, 1);
      while (locVivo) usleep(2000);
      if (strcmp(cat_item(0)->titulo, "Mushoku Tensei: Uma Segunda Chance")) {
        printf("FALHOU #209 CW: titulo '%s'\n", cat_item(0)->titulo);
        return 1;
      }
      assert(!strcmp(cat_item(0)->sinopse, "Sinopse pt.")); }
    puts("ok  #209: Continuar/destaque em pt-BR: TMDB antes da ficha do addon");

    // 31) ISSUE #213 (LG G5, 1.7.0, AIOMetadata em russo): o destaque do
    //     arranque mostra o Continuar do Trakt com logo/fundo do metahub
    //     (ingles). A volta de localizacao traz a ARTE do addon de metadados
    //     primeiro; o texto segue o #209 (TMDB no idioma antes do addon).
    limparCacheMeta(); nRotas = 0;
    memset(locCache, 0, sizeof locCache);
    fakeIdioma = "ru-RU";
    fakeTmdbArte = 1;
    addonResp = "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\","
                "\"_providerArt\":{\"logo\":\"https://tmdb.test/en.png\"},"
                "\"name\":\"Реинкарнация безработного\","
                "\"logo\":\"https://addon.test/logo-ru.png\","
                "\"background\":\"https://addon.test/fundo-ru.jpg\",\"videos\":[]}}";
    rota("themoviedb.org/3/tv/555?",
         "{\"id\":555,\"name\":\"Реинкарнация (TMDB)\",\"overview\":\"Синопсис.\","
         "\"images\":{\"logos\":[{\"iso_639_1\":\"ru\",\"file_path\":\"/ru.png\"}]}}");
    { CatItem it[1];
      memset(it, 0, sizeof it);
      snprintf(it[0].imdb, sizeof it[0].imdb, "tt13293588:1:2");
      snprintf(it[0].tipo, sizeof it[0].tipo, "series");
      snprintf(it[0].titulo, sizeof it[0].titulo, "Mushoku Tensei: Jobless Reincarnation");
      snprintf(it[0].logo, sizeof it[0].logo, "https://images.metahub.space/logo/medium/tt13293588/img");
      snprintf(it[0].backdrop, sizeof it[0].backdrop, "https://images.metahub.space/background/medium/tt13293588/img");
      it[0].poster[0] = 'x';
      cat_definir_tudo(it, 1, NULL, 0);
      desc_localizar_indices((int[]){ 0 }, 1);
      while (locVivo) usleep(2000);
      assert(pediu("include_image_language=ru"));
      assert(!strcmp(cat_item(0)->titulo, "Реинкарнация (TMDB)"));
      if (strcmp(cat_item(0)->logo, "https://addon.test/logo-ru.png") ||
          strcmp(cat_item(0)->backdrop, "https://addon.test/fundo-ru.jpg")) {
        printf("FALHOU #213 arte: logo '%s' fundo '%s'\n", cat_item(0)->logo, cat_item(0)->backdrop);
        return 1;
      } }
    puts("ok  #213: Continuar/destaque: logo e fundo do addon de metadados (raiz), texto do #209");

    // 31b) Addon sem logo: o logo do TMDB no idioma entra; o fundo do addon fica.
    limparCacheMeta();
    memset(locCache, 0, sizeof locCache);
    addonResp = "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"X\","
                "\"background\":\"https://addon.test/fundo-ru.jpg\",\"videos\":[]}}";
    { CatItem it[1];
      memset(it, 0, sizeof it);
      snprintf(it[0].imdb, sizeof it[0].imdb, "tt13293588");
      snprintf(it[0].tipo, sizeof it[0].tipo, "series");
      snprintf(it[0].titulo, sizeof it[0].titulo, "Mushoku Tensei");
      it[0].poster[0] = 'x';
      cat_definir_tudo(it, 1, NULL, 0);
      desc_localizar_indices((int[]){ 0 }, 1);
      while (locVivo) usleep(2000);
      assert(!strcmp(cat_item(0)->logo, "https://image.tmdb.org/t/p/w500/ru.png")); }
    puts("ok  #213: sem logo no addon, o do TMDB no idioma");

    // 31c) O QUE FOI LOCALIZADO VAI AO DISCO, e a abertura seguinte pinta o
    //      Continuar ja no idioma, sem rede (o ingles de 1-2 s do relato).
    { char dir[NVT_MAX], arq[600]; nvt_set(dir, sizeof dir, "/nuvio-loc-XXXXXX");
      CatItem it[1];
      FILE *f;
      assert(mkdtemp(dir));
      fakeDados = dir;
      limparCacheMeta();
      memset(locCache, 0, sizeof locCache);
      locDiscoLido = 0;
      memset(it, 0, sizeof it);
      snprintf(it[0].imdb, sizeof it[0].imdb, "tt13293588");
      snprintf(it[0].tipo, sizeof it[0].tipo, "series");
      snprintf(it[0].titulo, sizeof it[0].titulo, "Mushoku Tensei");
      snprintf(it[0].sinopse, sizeof it[0].sinopse, "English plot\twith tab");
      it[0].poster[0] = 'x';
      cat_definir_tudo(it, 1, NULL, 0);
      desc_localizar_indices((int[]){ 0 }, 1);
      while (locVivo) usleep(2000);
      snprintf(arq, sizeof arq, "%s/loc-texto.txt", dir);
      f = fopen(arq, "r"); assert(f); fclose(f);
      // "Nova abertura": memoria zerada, nenhuma rede.
      memset(locCache, 0, sizeof locCache);
      locDiscoLido = 0;
      nPedidos = 0;
      cat_definir_tudo(it, 1, NULL, 0);
      assert(desc_localizar_catalogo_cache() == 1);
      assert(nPedidos == 0);
      assert(!strcmp(cat_item(0)->titulo, "Реинкарнация (TMDB)"));
      assert(!strcmp(cat_item(0)->sinopse, "Синопсис."));
      assert(!strcmp(cat_item(0)->logo, "https://image.tmdb.org/t/p/w500/ru.png"));
      { CatItem cw = it[0];
        assert(aplicarLocCache(&cw, 1) == 1 && !strcmp(cw.titulo, "Реинкарнация (TMDB)")); }
      // A entrada do disco pinta, mas a rede ainda refaz uma vez na sessao.
      desc_localizar_indices((int[]){ 0 }, 1);
      while (locVivo) usleep(2000);
      assert(pediu("themoviedb.org/3/tv/555?"));
      puts("ok  #213: texto/arte localizados no disco: o primeiro quadro ja no idioma");

      // 31d) Arquivo de outro perfil e descartado (arte de addon pode levar config).
      memset(locCache, 0, sizeof locCache);
      locDiscoLido = 0;
      fakePerfil = 2;
      cat_definir_tudo(it, 1, NULL, 0);
      assert(desc_localizar_catalogo_cache() == 0);
      assert(!strcmp(cat_item(0)->titulo, "Mushoku Tensei"));
      f = fopen(arq, "r"); assert(!f);
      fakePerfil = 1;
      puts("ok  #213: arquivo de outro perfil descartado");
      desc_loc_apagar();
      rmdir(dir);
      fakeDados = ""; }
    fakeTmdbArte = 0;

    tmdbFind = NULL; fakeTmdbBasico = 0; addonResp = NULL;

    nFake = 0; nRotas = 0; addonMeta = 0;
    limparCacheMeta();
  }
  // 30) #372: AS ABAS DE TEMPORADA SAEM DA LISTA PUBLICADA. Log 2.0.3 (webOS):
  //   [desc] The Apothecary Diaries: AIOMetadata tem 72 episodios contra 60 do
  //   Cinemeta; usando a lista do addon ... 1 temporadas
  // A ficha do Nuvio (TMDB) junta tudo na temporada 1; o addon tem 1, 2 e 3.
  // A lista do addon era publicada, mas as abas vinham do corpo do Nuvio: uma
  // aba so, e detail.c so mostra episodio de temporada que tem aba.
  { static char nuvio60[16384], addon72[16384];
    int s2 = 0, i;
    corpoSerie(nuvio60, sizeof nuvio60, "tt0000372", (const int[]){60}, 1);
    corpoSerie(addon72, sizeof addon72, "tt0000372", (const int[]){24, 24, 24}, 3);
    limparCacheMeta(); nRotas = 0; nFake = 0; metaprov_zerar_pausa();
    rota("catalog.nuvio.tv", nuvio60);
    rota("v3-cinemeta", NULL);
    addonMeta = 1; addonResp = addon72; addonTipo = "/series/";
    catalogoCom("tt0000372", "series", "The Apothecary Diaries");
    abrir();
    assert(cat_n_episodios(0) == 72);
    assert(cat_item(0)->nTemporadas == 3);
    assert(cat_item(0)->temporadas[0] == 1 && cat_item(0)->temporadas[2] == 3);
    for (i = 0; i < cat_n_episodios(0); i++) if (cat_episodio(0, i)->temporada == 2) s2++;
    assert(s2 == 24);
    puts("ok  #372: abas de temporada da lista publicada (addon 3 temporadas sobre Nuvio 1)");
    addonMeta = 0; addonResp = NULL; nRotas = 0; limparCacheMeta(); }

  // 31) Codex P2 (#372): A CAUDA DO FIO VELHO NAO DEVOLVE AS ABAS VELHAS. O fio
  //   A publica T1 e solta fioEpVivo para enfeitar (elenco, /find); o titulo
  //   reaberto (fio B) publica T1-T3; a cauda de A republicava o `edit` inteiro
  //   salvo antes e o item voltava a 1 aba com 72 episodios: T2/T3 escondidos.
  { static char nuvio60b[16384];
    corpoSerie(nuvio60b, sizeof nuvio60b, "tt0000373", (const int[]){60}, 1);
    limparCacheMeta(); nRotas = 0; nFake = 0; metaprov_zerar_pausa();
    rota("catalog.nuvio.tv", nuvio60b);
    rota("v3-cinemeta", NULL);
    addonMeta = 0;
    catalogoCom("tt0000373", "series", "Fio Velho");
    caudaB = publicaB;
    abrir();
    caudaB = NULL;
    assert(cat_n_episodios(0) == 72);
    assert(cat_item(0)->nTemporadas == 3);
    assert(cat_item(0)->temporadas[2] == 3);
    puts("ok  #372: cauda do fio velho nao repoe as abas que o fio novo trocou");
    nRotas = 0; limparCacheMeta(); }

  // The card moved on during the fetch: before the first write of the details,
  // or before the late one. Both bring the details and keep what was watched.
  for (int tail = 0; tail < 2; tail++) {
    static char body[16384];
    CatItem it;
    const CatItem *c;
    corpoSerie(body, sizeof body, "tt0000373", (const int[]){10}, 1);
    limparCacheMeta(); nRotas = 0; nFake = 0; metaprov_zerar_pausa();
    rota("catalog.nuvio.tv", body);
    rota("v3-cinemeta", NULL);
    addonMeta = 0;
    catalogoCom("tt0000373", "series", "Show");
    assert(cat_copiar_item(0, &it));
    it.temporada = 1; it.episodio = 6; it.progresso = 100; it.retomadoMs = 900;
    cat_atualizar_item(0, &it);
    if (tail) caudaB = cardAndou; else pedidoMetaHook = cardAndouMeta;
    abrir();
    assert(tail || !pedidoMetaHook);
    caudaB = NULL;
    c = cat_item(0);
    assert(c->temporada == 1 && c->episodio == 8 && c->progresso == 0 && c->retomadoMs == 1000);
    assert(!strcmp(c->nomeEpisodio, "Eight") && c->tvdbEp == 88);
    assert(c->restanteMin == 7 && c->restanteSeg == 420 && c->rewatch == 1);
    assert(c->naLista == 1 && c->naColecao == 1 && c->fontes == 3 && c->listaFontes == 5);
    assert(cat_n_episodios(0) == 10 && c->nTemporadas == 1);
    nRotas = 0; limparCacheMeta();
  }
  puts("ok  late details: the card keeps the episode it moved on to");

  // #205: filme com elenco so em memoria (nomes do catalogo, sem id de pessoa)
  // ainda pede o casamento /credits do TMDB ao abrir.
  { static const char *CREDITS =
      "{\"cast\":[{\"id\":9001,\"name\":\"Rory Kinnear\",\"character\":\"X\"},"
      "{\"id\":9002,\"name\":\"Jason Flemyng\",\"character\":\"Y\"}]}";
    CatItem it;
    limparCacheMeta(); nRotas = 0; nFake = 0; metaprov_zerar_pausa();
    addonMeta = 0; fakeTmdbElenco = 1; fakeTmdbBasico = 0; fakeTmdbArte = 0;
    snprintf(tmdbChave, sizeof tmdbChave, "%s", "01234567890123456789012345678901");
    tmdbFind = "{\"movie_results\":[{\"id\":424242}]}";
    rota("/meta/movie/tt28498219.json",
         "{\"meta\":{\"id\":\"tt28498219\",\"type\":\"movie\",\"name\":\"Matchbox\",\"videos\":[]}}");
    rota("themoviedb.org/3/movie/424242/credits", CREDITS);
    rota("themoviedb.org/3/movie/424242/watch/providers", "{}");
    memset(&it, 0, sizeof it);
    snprintf(it.imdb, sizeof it.imdb, "%s", "tt28498219");
    snprintf(it.tipo, sizeof it.tipo, "%s", "movie");
    snprintf(it.titulo, sizeof it.titulo, "%s", "Matchbox the Movie");
    it.nElenco = 2;
    snprintf(it.elenco[0].nome, sizeof it.elenco[0].nome, "%s", "Rory Kinnear");
    snprintf(it.elenco[1].nome, sizeof it.elenco[1].nome, "%s", "Jason Flemyng");
    cat_definir_tudo(&it, 1, NULL, 0);
    assert(desc_elenco_precisa_pessoas(cat_item(0)));
    desc_episodios_garantir(0);
    while (fioEpVivo) SDL_Delay(1);
    assert(cat_item(0)->elenco[0].tmdb == 9001);
    assert(cat_item(0)->elenco[1].tmdb == 9002);
    assert(!desc_elenco_precisa_pessoas(cat_item(0)));
    // Reopening can replace localized metadata while preserving every person ID.
    it = *cat_item(0);
    assert(desc_meta_elenco("{\"cast\":[{\"name\":\"Rory Kinnear\","
                           "\"character\":\"Addon role\",\"photo\":\"https://addon.test/rory.jpg\"},"
                           "{\"name\":\"Jason Flemyng\"}]}", &it, 0) == 2);
    assert(it.elenco[0].tmdb == 9001 && it.elenco[1].tmdb == 9002);
    assert(!strcmp(it.elenco[0].papel, "Addon role"));
    nRotas = 0; nPedidos = 0;
    rota("themoviedb.org/3/movie/424242/credits",
         "{\"cast\":[{\"id\":9001,\"name\":\"Rory Kinnear\","
         "\"character\":\"Papel localizado\",\"profile_path\":\"/rory.jpg\"},"
         "{\"id\":9002,\"name\":\"Jason Flemyng\"},"
         "{\"id\":9003,\"name\":\"Additional actor\"}]}");
    fotosDoElenco(&it, it.imdb, 0, 0);
    assert(pediu("/credits?"));
    assert(!strcmp(it.elenco[0].papel, "Papel localizado"));
    assert(!strcmp(it.elenco[0].foto, "https://image.tmdb.org/t/p/w185/rory.jpg"));
    assert(it.nElenco == 3 && it.elenco[2].tmdb == 9003);

    // Missing IDs alone must not schedule work when enrichment cannot run.
    it.elenco[0].tmdb = it.elenco[1].tmdb = it.elenco[2].tmdb = 0;
    for (int disabled = 0; disabled < 3; disabled++) {
      fakeTmdbElenco = disabled != 0;
      fakeTmdbLigado = disabled != 1;
      tmdbChave[0] = disabled == 2 ? 0 : '0';
      cat_definir_tudo(&it, 1, NULL, 0);
      nPedidos = 0;
      assert(!desc_elenco_precisa_pessoas(cat_item(0)));
      desc_episodios_garantir(0);
      assert(desc_episodios_precarregar(0) == 0);
      assert(!fioEpVivo && nPedidos == 0);
    }
    fakeTmdbLigado = 1;
    fakeTmdbElenco = 0; tmdbFind = NULL; tmdbChave[0] = 0; nRotas = 0;
    limparCacheMeta();
    puts("ok  #205: cast IDs, refresh after addon metadata, and integration scheduling gates"); }

  // SIMKL'S MARKS: one call per page, with the list that won and whose it is.
  { static const char NUVIO[] = "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"N\",\"videos\":["
      "{\"season\":1,\"episode\":1,\"title\":\"A\",\"seasonPoster\":\"x\"},{\"season\":1,\"episode\":2,\"title\":\"B\",\"seasonPoster\":\"x\"}]}}";
    static const char CINE[] = "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"C\",\"videos\":["
      "{\"season\":1,\"number\":1,\"episode\":1,\"name\":\"A\"},{\"season\":2,\"number\":1,\"episode\":1,\"name\":\"B\"}]}}";
    char *c;
    SMK_PREPARAR();
    simklLigado = 0;
    rota("catalog.nuvio.tv", NUVIO);
    abrir();   // not linked: the list is handed over all the same, for when it is
    assert(smkListas == 1 && smkFonte == SIMKLEPS_NUVIO && !smkCedo);

    SMK_PREPARAR();
    rota("catalog.nuvio.tv", NUVIO);
    abrir();
    assert(smkListas == 1 && smkFonte == SIMKLEPS_NUVIO && !strcmp(smkId, "tt13293588") && !strcmp(smkCorpo, NUVIO));
    // From the cache the provider is still known.
    abrir();
    assert(smkListas == 2 && smkFonte == SIMKLEPS_NUVIO && !pediu("catalog.nuvio.tv"));
    // Opened again with the list in memory: no request, but Simkl may have news.
    assert(cat_n_episodios(0) > 0 && !cat_item(0)->epsParciais);
    fioEpVivo = 0; smkReabertas = 0;
    { int antes = nPedidos;
      desc_episodios_garantir(0);
      desc_episodios(0, 1);
      assert(smkReabertas == 2 && smkListas == 2 && nPedidos == antes && !fioEpVivo); }
    // Its own list for a comparison: Nuvio's from that cache, Cinemeta's once.
    rota("cinemeta", CINE);
    nPedidos = 0;
    c = smkRef("tt13293588", SIMKLEPS_NUVIO);    assert(c && !strcmp(c, NUVIO) && nPedidos == 0); free(c);
    c = smkRef("tt13293588", SIMKLEPS_CINEMETA); assert(c && !strcmp(c, CINE) && nPedidos == 1); free(c);
    c = smkRef("tt13293588", SIMKLEPS_CINEMETA); assert(c && nPedidos == 1); free(c);
    c = smkRef("tmdb:77", SIMKLEPS_CINEMETA); assert(!c && nPedidos == 1);   // it knows IMDb only

    SMK_PREPARAR();
    rota("catalog.nuvio.tv", NULL); rota("cinemeta", CINE);
    abrir();
    assert(smkListas == 1 && smkFonte == SIMKLEPS_CINEMETA && !strcmp(smkCorpo, CINE));
    // Nuvio does not answer: never Cinemeta's list under Nuvio's name.
    c = smkRef("tt13293588", SIMKLEPS_NUVIO); assert(!c);

    // An add-on with more episodes replaces the list, and is called an add-on.
    SMK_PREPARAR();
    rota("catalog.nuvio.tv", NUVIO);
    addonMeta = 1; addonTipo = "/series/"; addonResp = META_SERIE_ADDON;
    abrir();
    assert(smkListas == 1 && smkFonte == SIMKLEPS_ADDON && !strcmp(smkCorpo, META_SERIE_ADDON));
    // The same add-on without an answer: back to Nuvio's.
    SMK_PREPARAR();
    rota("catalog.nuvio.tv", NUVIO);
    fakeMetaExterno = 0;
    addonMeta = 1; addonResp = NULL;
    abrir();
    assert(smkListas == 1 && smkFonte == SIMKLEPS_NUVIO);
    assert(!smkCedo);   // Nuvio's list came with the page: nothing to ask for ahead
    // "Prioritize external metadata": only the add-on's list comes, so the one
    // to compare it with is asked for before the add-on answers.
    SMK_PREPARAR();
    fakeMetaExterno = 1;
    addonMeta = 1; addonTipo = "/series/"; addonResp = META_SERIE_ADDON;
    abrir();
    assert(smkCedo == 1 && smkAntes && smkListas == 1 && smkFonte == SIMKLEPS_ADDON);
    // What the comparison downloaded serves the page too, if the add-on then
    // has nothing.
    SMK_PREPARAR();
    rota("catalog.nuvio.tv", NUVIO);
    nPedidos = 0;
    c = smkRef("tt13293588", SIMKLEPS_NUVIO); assert(c && nPedidos == 1); free(c);
    addonMeta = 1; addonResp = NULL;
    abrir();
    assert(smkFonte == SIMKLEPS_NUVIO && !pediu("catalog.nuvio.tv"));
    SMK_PREPARAR();   // the same setting without an add-on for it
    rota("catalog.nuvio.tv", NUVIO);
    abrir();
    assert(!smkCedo && smkListas == 1 && smkFonte == SIMKLEPS_NUVIO);
    fakeMetaExterno = 0;
    addonMeta = 0; simklLigado = 0; free(smkCorpo); smkCorpo = NULL; }
  puts("ok  Simkl's marks: the final list and its source, once per page");

  // THE NEXT EPISODE ON THE SIMKL CARD is numbered in the list the page will
  // show: the same list and source, whatever the settings and whoever answers.
  { static const char TRES[] = "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"N\",\"videos\":["
      "{\"season\":1,\"episode\":1,\"title\":\"A\",\"seasonPoster\":\"x\"},{\"season\":1,\"episode\":2,\"title\":\"B\",\"seasonPoster\":\"x\"},"
      "{\"season\":1,\"episode\":3,\"title\":\"C\",\"seasonPoster\":\"x\"}]}}";
    static const char DOIS[] = "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"D\",\"videos\":["
      "{\"season\":1,\"episode\":1,\"title\":\"A\"},{\"season\":2,\"episode\":1,\"title\":\"B\"}]}}";
    static const char IGUAL[] = "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"E\",\"videos\":["
      "{\"season\":1,\"episode\":1,\"title\":\"A\"},{\"season\":2,\"episode\":1,\"title\":\"B\"},{\"season\":2,\"episode\":2,\"title\":\"C\"}]}}";
    static const char CINE3[] = "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\",\"name\":\"C\",\"videos\":["
      "{\"season\":1,\"number\":1,\"episode\":1,\"name\":\"A\"},{\"season\":2,\"number\":1,\"episode\":1,\"name\":\"B\"},"
      "{\"season\":2,\"number\":2,\"episode\":2,\"name\":\"C\"}]}}";
    const char *const respostas[] = { NULL, DOIS, IGUAL, META_SERIE_ADDON };
    int casos = 0, porFonte[3] = {0};
    unsigned vistas[16];
    int nVistas = 0;
    for (int c = 0; c < 2 * 2 * 2 * 2 * 3 * 5; c++) {
      int k = c, nuvio, cine, add;
      fakeMetaExterno = k % 2; k /= 2;
      fakeSoCinemeta = k % 2; k /= 2;
      fakeIdioma = k % 2 ? "en-US" : "pt-BR"; k /= 2;
      fakeTmdbBasico = k % 2; k /= 2;
      nuvio = k % 3 != 1; cine = k % 3 != 2; k /= 3;   // both, only Cinemeta, only Nuvio
      add = k;                                           // 4 = no add-on
#define PREPARAR() do { SMK_PREPARAR(); \
        snprintf(tmdbChave, sizeof tmdbChave, "k"); \
        rota("catalog.nuvio.tv", nuvio ? TRES : NULL); rota("cinemeta", cine ? CINE3 : NULL); \
        addonMeta = add < 4; addonTipo = "/series/"; addonResp = add < 4 ? respostas[add] : NULL; } while (0)
      PREPARAR();
      free(smkCorpo); smkCorpo = NULL;
      abrir();
      for (int frio = 0; frio < 2; frio++) {   // after the page, and before it
        SimklepsFonte fonte = SIMKLEPS_ADDON;
        int firme = -1;
        if (frio) { PREPARAR(); simklLigado = 0; }
        char *b = simklPagina("tt13293588", &fonte, &firme);
        int bom = !b ? !smkCorpo : smkCorpo && !strcmp(b, smkCorpo) && (frio || (int)fonte == smkFonte);
        if (!bom) fprintf(stderr, "externo=%d so_cinemeta=%d idioma=%s tmdb=%d nuvio=%d cine=%d addon=%d frio=%d: card %.60s / page %.60s\n",
                         fakeMetaExterno, fakeSoCinemeta, fakeIdioma, fakeTmdbBasico, nuvio, cine, add, frio, b ? b + 40 : "-", smkCorpo ? smkCorpo + 40 : "-");
        assert(bom);
        // An add-on that did not answer, or Nuvio down: not settled for long.
        if (b) assert(firme == (add == 0 || (fonte == SIMKLEPS_CINEMETA && !fakeSoCinemeta) ? 1 : 2) || fonte == SIMKLEPS_ADDON);
        if (b) { porFonte[fonte]++; casos++; }
        free(b);
      }
      unsigned a = simklPaginaAssinatura();
      int nova = 1;
      for (int i = 0; i < nVistas; i++) if (vistas[i] == a) nova = 0;
      if (nova && nVistas < 16) vistas[nVistas++] = a;
    }
    assert(porFonte[SIMKLEPS_ADDON] && porFonte[SIMKLEPS_NUVIO] && porFonte[SIMKLEPS_CINEMETA]);
    assert(nVistas == 16);   // settings, language and add-ons each change the signature
    fakeMetaExterno = fakeSoCinemeta = fakeTmdbBasico = 0; fakeIdioma = "pt-BR"; tmdbChave[0] = 0;
    addonMeta = 0; addonResp = NULL; simklLigado = 0; free(smkCorpo); smkCorpo = NULL; nRotas = 0;
    limparCacheMeta();
    printf("ok  Simkl's next episode: the page's list in %d of %d (add-on %d, Nuvio %d, Cinemeta %d)\n",
           casos, casos, porFonte[0], porFonte[1], porFonte[2]); }

  // A CARD ON HOME DOES NOT CHANGE THE PAGE: the add-on does not answer the
  // card, and the page still asks it. What fails on the page, the card skips.
  for (int externo = 0; externo < 2; externo++) {
    SimklepsFonte fonte;
    int firme;
    char *b;
    SMK_PREPARAR();
    fakeMetaExterno = externo;
    rota("catalog.nuvio.tv", META_SERIE_ADDON);
    addonMeta = 1; addonTipo = "/series/"; addonResp = NULL;
    b = simklPagina("tt13293588", &fonte, &firme);
    assert(b && firme == 1); free(b);
    nPedidos = 0;
    b = simklPagina("tt13293588", &fonte, &firme);   // the card itself does not insist
    assert(b && firme == 1 && !pediu("addon.test")); free(b);
    nPedidos = 0;
    abrir();
    assert(pediu("addon.test"));
    nPedidos = 0;
    b = simklPagina("tt13293588", &fonte, &firme);
    assert(b && firme == 1 && !pediu("addon.test")); free(b); }
  fakeMetaExterno = 0; addonMeta = 0; simklLigado = 0; free(smkCorpo); smkCorpo = NULL; nRotas = 0;
  limparCacheMeta();
  puts("ok  Simkl's next episode: an add-on that fails the card is still asked by the page");

  // AT LAUNCH the row is built before the add-ons are known: the list is only
  // chosen when they are, and one that never comes does not hold it forever.
  { SimklepsFonte fonte;
    int firme;
    char *b;
    pthread_t t;
    struct timespec x, y;
    SMK_PREPARAR();
    rota("catalog.nuvio.tv", META_SERIE_ADDON);
    fakeMetaExterno = 1; addonMeta = 1; addonTipo = "/series/"; addonResp = META_SERIE_ADDON;
    naoSondado = 1; simklDesistiu = 0;
    pthread_create(&t, NULL, sondarLogo, NULL);
    // Not waited for: its number is not used.
    b = simklPagina("tt13293588", &fonte, &firme);
    assert(b && firme == 0); free(b);
    assert(simklEsperarAddons());
    b = simklPagina("tt13293588", &fonte, &firme);
    pthread_join(t, NULL);
    assert(b && fonte == SIMKLEPS_ADDON && firme == 2); free(b);
    SMK_PREPARAR();
    rota("catalog.nuvio.tv", META_SERIE_ADDON);
    addonMeta = 1; addonResp = META_SERIE_ADDON; naoSondado = 1;
    nPedidos = 0;
    clock_gettime(CLOCK_MONOTONIC, &x);
    simklEsperarAddons();
    clock_gettime(CLOCK_MONOTONIC, &y);
    assert((y.tv_sec - x.tv_sec) * 1000 + (y.tv_nsec - x.tv_nsec) / 1000000 >= 590);
    b = simklPagina("tt13293588", &fonte, &firme);
    assert(b && firme == 1 && pediu("catalog.nuvio.tv") && !pediu("addon.test")); free(b);
    naoSondado = 0; fakeMetaExterno = 0; addonMeta = 0; addonResp = NULL; simklLigado = 0; nRotas = 0;
    free(smkCorpo); smkCorpo = NULL; limparCacheMeta(); }
  puts("ok  Simkl's next episode: waits for the add-ons at launch");

  // One that never comes is waited for once, not by every lookup.
  { unsigned antes = simklDesistiu;
    addonMeta = 1; naoSondado = 1;
    for (unsigned v = 0; v < 3; v++) {   // from the first list on; each new one gets its wait
      if (!v) simklDesistiu = 0;
      fakeVersao = v;
      assert(simklEsperou() >= 590);
      assert(simklEsperou() < 40 && simklEsperou() < 40);
    }
    // Another profile: the add-ons known are still the last one's.
    desc_espera_addons_definir(fakeEsperaConta);
    contaPendente = 1;
    assert(simklEsperou() >= 590);
    contaPendente = 0;
    assert(simklEsperou() < 40);
    // It came back.
    naoSondado = 0;
    assert(simklEsperou() < 40);
    desc_espera_addons_definir(NULL);
    fakeVersao = 1; addonMeta = 0; simklDesistiu = antes; }
  puts("ok  Simkl's next episode: an add-on that is down is waited for once");

  puts("detalheanime: tudo ok");
  return 0;
}
