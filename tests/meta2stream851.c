// AS FAIXAS DE EPISODIO SOBREVIVEM AO CATALOGO CRESCER.
//
// Os episodios nao vivem num vetor por titulo: ha um vetor unico e cada titulo
// guarda uma janela (epIni, epQtd) sobre ele — a mesma forma das fileiras, e a
// mesma armadilha. Quem acrescenta um titulo no FIM nao muda o indice de
// ninguem, entao nada ali pode invalidar a janela dos outros.
//
// Era o defeito: garantirFaixas() zerava o vetor inteiro e era chamada tambem
// por cat_acrescentar e pelo append em lote. Na TV isso apagava os episodios da
// serie ABERTA assim que a descoberta acrescentava qualquer titulo, e a secao
// de episodios desaparecia da pagina de detalhe — o D-pad passava de
// "Temporadas" direto para as abas, porque secao com zero colunas e
// intransponivel.
//
// O QUE ESTE TESTE PROVA:
//   1. acrescentar UM titulo nao mexe nos episodios de quem ja estava;
//   2. acrescentar um LOTE tambem nao;
//   3. o titulo NOVO nasce com zero episodios, e nao com lixo do realloc;
//   4. trocar o catalogo inteiro (cat_definir_tudo) INVALIDA tudo, porque ai os
//      indices mudaram de verdade — o contrario dos casos acima.
//
//   bash tests/cateps.sh
// Alem das faixas, o teste da NOTA DE EPISODIO do TMDB (issue #87) vive aqui:
// desc_tmdb_notas_temporada e pura sobre JSON + CatEp, e o jeito de linka-la e
// o mesmo de tests/colfileiras.c — descoberta.c INTEIRO entra por #include e
// os simbolos que ele pede (addons, rede, trakt...) viram dubles abaixo. Os
// cat_* NAO viram duble: este arquivo existe exatamente para exercitar os de
// verdade do catalogo.c.
int ajustes_social(void) { return 1; }
int ajustes_hist_conta(void) { return 1; }
int ajustes_busca_cinemeta(void) { return 1; }
int ajustes_busca_nuvio(void) { return 0; }   // #311: Primeiro (padrao)
int ajustes_ocultar_filmes_vistos(void) { return 0; }    // #366: descoberta.c le o ajuste
#include <stdlib.h>
static int falharAlocacaoTmdb;
static void *testeAlocarTmdb(size_t n) { return falharAlocacaoTmdb ? NULL : malloc(n); }
static void testeTmdbAposCopia(void);
#define NV_TMDB_ALOCAR(n) testeAlocarTmdb(n)
#define NV_TMDB_APOS_COPIA() testeTmdbAposCopia()
#include "../src/descoberta.c"
#include "../src/progresso.h"
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#define NV_TEST_SESSAO_PROPRIA
#define NV_TEST_SOCIAL_PROPRIO
#include "jellyfin_stub.inc"

Uint32 SDL_GetTicks(void) { return 0; }


// --- DUBLES: nenhum participa da regra, so fazem descoberta.c linkar ---------
// (o conjunto e o de tests/colfileiras.c, menos os cat_* — que catalogo.c ja
// traz — e mais os que este teste ja tinha)
int         ajustes_idioma_ingles(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int ajustes_fonte_biblioteca(void) { return 0; }
int   ajustes_cw_concluido(void)         { return 90; }  // factory "watched" threshold
int   ajustes_cw_minimo(void)             { return 1; }
unsigned recomenda_geracao(void)         { return 0; }   // social generation: no social layer here
int   ajustes_cw_ordem(void)               { return 0; }   // Padrao (issue #127)
int   ajustes_cw_mostrar_nao_exibidos(void) { return 1; }
int   ajustes_cw_proximo(void) { return 1; }
const char *i18n(const char *s)         { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
const char *dados_dir(void)             { return ""; }
char *dados_caminho(char *dst, unsigned size, const char *name) {
  (void)dst; (void)size; (void)name; return NULL;
}
const char *sessao_usuario(void)        { return ""; }
static int perfilTeste = 1;
int         perfis_ativo(void)          { return perfilTeste; }
// Sessao fixa deste teste isolado; publicadores ainda validam e travam a
// identidade capturada. Uma geracao diferente nunca pode publicar.
static pthread_mutex_t sessaoTesteTrava = PTHREAD_MUTEX_INITIALIZER;
static uint64_t sessaoTesteGeracao = 1;
uint64_t perfis_sessao_geracao(void) { return sessaoTesteGeracao; }
int perfis_sessao_atual(uint64_t g) { return g == perfis_sessao_geracao(); }
int perfis_sessao_travar(uint64_t g) {
  pthread_mutex_lock(&sessaoTesteTrava);
  if (perfis_sessao_atual(g)) return 1;
  pthread_mutex_unlock(&sessaoTesteTrava);
  return 0;
}
void perfis_sessao_destravar(void) { pthread_mutex_unlock(&sessaoTesteTrava); }
unsigned homeestado_geracao(void) { return 1; }
int homeestado_contexto_valido(void) { return 0; }
int homeestado_tem_fileira(const char *chave) { (void)chave; return 0; }
int homeestado_ordem_fileira(const char *chave) { (void)chave; return -1; }
int homeestado_salvar_se_geracao(const CatFileira *f, int n, unsigned g) {
  (void)f;  return g == 1;
}
int homeestado_identidade_geracao(unsigned g, char *d, unsigned z, int *p) {
  if (g != 1) return 0;
  if (d && z) d[0] = 0;
  if (p) *p = 1;
  return 1;
}
int arte_reserva_episodios(const char *imdb, const char *corpo) { (void)imdb; (void)corpo; return 0; }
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
int   ajustes_tmdb_ligado(void)            { return 1; }
int   ajustes_tmdb_basico(void)            { return 0; }
int   ajustes_nota_episodio(int fonte)     { (void)fonte; return 1; }
int   ajustes_meta_externo(void)           { return 0; }
int   ajustes_meta_so_cinemeta(void)        { return 0; }
int   ajustes_fundo_addon(void)            { return 0; }
int   ajustes_logo_addon(void)             { return 0; }
int   addons_aceita_id(int i, const char *t, const char *id) { (void)i; (void)t; (void)id; return -1; }
int   ajustes_tmdb_arte(void)              { return 0; }
int   ajustes_tmdb_elenco(void)            { return 0; }
int   ajustes_tmdb_cw(void)                { return 0; }
int   ajustes_ocultar_nao_lancados(void)   { return 0; }
int   ajustes_itens_fileira(void)          { return 16; }
const char *ajustes_tmdb_idioma(void)      { return "pt-BR"; }
const char *ajustes_tmdb_chave(void)       { return ""; }
void  fil_gravar_registro(void)            { }
int   fil_lista_e_deste_perfil(int p)       { (void)p; return 1; }
unsigned fil_perfil_geracao(void)          { return 0; }
FilPassada fil_passada_ler(void)          { FilPassada p = {0, 0}; return p; }
int   fil_passada_valida(const FilPassada *p) { (void)p; return 1; }
void  fil_registrar_de(const FilPassada *p, const char *c, const char *t, const char *a, const char *k, int n) { (void)p; (void)c; (void)t; (void)a; (void)k;  }
void  fil_registrar_se_couber_de(const FilPassada *p, const char *c, const char *t, const char *a, const char *k) { (void)p; (void)c; (void)t; (void)a; (void)k; }
int   fil_podar_catalogos(const char *const *ids, const char *const *bases, int n,
                          int perfilDaLista) {
  (void)ids; (void)bases;  (void)perfilDaLista; return 0; }
int fil_marcar_declaradas(const char *const *chaves, int n, int perfilDaLista) { (void)chaves;  (void)perfilDaLista; return 0; }
int fil_marcar_sem_addon(const char *const *ids, const char *const *bases, const int *ativos, int n, int perfilDaLista) {
  (void)ids; (void)bases; (void)ativos;  (void)perfilDaLista; return 0;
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
int fil_migrar_197(const char *const *c, int n) { (void)c;  return 0; }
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
void  marco(const char *n)                 {  }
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
int   trakt_continuar(CatItem *s, int m)   { (void)s; (void)m; return 0; }
int   trakt_continuar_falhou(void)        { return 0; }
// Simkl (issue #110): sem vinculo nos testes de fileira, como o Trakt acima.
int   simkl_ativo(void)                    { return 0; }

// "A seguir" da conta (#199): so para linkar; sem vistos, nada semeia.
int   trakt_ativo(void)                    { return 1; }
int   ajustes_cw_do_episodio_mais_alto(void) { return 1; }
int   contalib_sementes_a_seguir(ContaSemente *s, int m, int a) { (void)s; (void)m; (void)a; return 0; }
int   simkl_continuar(CatItem *s, int m)   { (void)s; (void)m; return 0; }
int   simkl_e_a_seguir(const char *id)     { (void)id; return 0; }
int   simkl_plantowatch(CatItem *s, int m) { (void)s; (void)m; return 0; }
int   ajustes_salvos_no_simkl(void)        { return 0; }
int   trakt_enfeitar_lote(CatItem *s, int n) { (void)s;  return 0; }
int trakt_enfeitar_lote_sessao(CatItem *s, int n, uint64_t sessao) {
  (void)sessao; return trakt_enfeitar_lote(s, n);
}
int   trakt_lista(const char *q, CatItem *s, int m) { (void)q; (void)s; (void)m; return 0; }
int   trakt_lista_cresc(const char *q, CatItem **s, int m) { (void)q; (void)s; (void)m; return 0; }
// O servico social proprio (recomenda.c) fica fora deste teste: a uniao e so o que o Trakt trouxe.
int   recomenda_social_mesclar(CatItem *i, int nTrakt, int max) { (void)i; (void)max; return nTrakt; }
int recomenda_social_mesclar_sessao(CatItem *i, int nTrakt, int max, uint64_t s) {
  return perfis_sessao_atual(s) ? recomenda_social_mesclar(i, nTrakt, max) : 0;
}
int   trakt_social(CatItem *s, int m)      { (void)s; (void)m; return 0; }
int trakt_cw_concluiu(const char *id, long long ms) { (void)id; (void)ms; return 0; }
int trakt_e_a_seguir(const char *id) { (void)id; return 0; }
int prog_oculto_soltar(const char *id, long long ms) { (void)id; (void)ms; return 0; }
int prog_oculto_vence(const char *id, long long ms) { (void)id; (void)ms; return 0; }
const char *nuvem_trakt_cliente(void)      { return ""; }
int   addons_n(void)                       { return 0; }
// O teste de metadados nao monta manifestos nem enumera contas remotas.
void addons_lista_travar(void) { assert(!"unexpected addon manifest enumeration"); }
void addons_lista_destravar(void) { assert(!"unexpected addon manifest enumeration"); }
const char *addons_base(int i)             { (void)i; return ""; }
const char *addons_id_manifesto(int i)     { (void)i; return ""; }
const char *addons_nome(int i)            { (void)i; return "addon"; }
unsigned addons_versao(void)             { return 1; }   // estatico no teste
int addons_sondado(int i) { (void)i; return 0; }
int addons_fornece(int i, int oque) { (void)i; (void)oque; return 1; }
const char *addons_base_por_id(const char *id) { (void)id; return ""; }
void  addons_manifesto_lido(int i, const char *corpo) { (void)i; (void)corpo; }
int addons_identidade_recebida(const char *base, unsigned versao, uint64_t sessao, const char *corpo) {
  (void)base; (void)corpo;
  return versao == addons_versao() && perfis_sessao_atual(sessao);
}
int addons_manifesto_recebido(const char *base, unsigned versao, uint64_t sessao, const char *corpo) {
  return addons_identidade_recebida(base, versao, sessao, corpo);
}
static int metaRedePedidos, metaObservarCatalogo = -1, metaPublicadoAntesTMDB;
static int metaTrocarPerfilTMDB;
char *rede_baixar(const char *u, int t) {
  (void)t;
  metaRedePedidos++;
  if (metaObservarCatalogo >= 0 && strstr(u, "api.themoviedb.org")) {
    CatItem publicado;
    assert(cat_copiar_item(metaObservarCatalogo, &publicado));
    assert(publicado.nElenco == 1);
    assert(!strcmp(publicado.elenco[0].nome, "Tim Robbins"));
    assert(!strcmp(publicado.elenco[0].papel, "Andy Dufresne"));
    assert(!strcmp(publicado.elenco[0].foto, "https://addon.test/tim.jpg"));
    metaPublicadoAntesTMDB++;
    if (metaTrocarPerfilTMDB) {
      perfilTeste = 2;
      sessaoTesteGeracao++;
      snprintf(publicado.titulo, sizeof publicado.titulo, "Profile 2 keeps its metadata");
      snprintf(publicado.elenco[0].papel, sizeof publicado.elenco[0].papel, "Profile 2 role");
      snprintf(publicado.elenco[0].foto, sizeof publicado.elenco[0].foto, "https://profile2.test/keep.jpg");
      cat_definir_tudo(&publicado, 1, NULL, 0);
      metaTrocarPerfilTMDB = 0;
    }
  }
  return NULL;
}
char *rede_baixar_com(const char *u, int t, const char *const *c) {
  (void)c; return rede_baixar(u, t); }
char *rede_baixar_st(const char *u,int t,const char *const *c,int *status) {
  (void)c; if (status) *status=200; return rede_baixar(u,t);
}

// cat_acrescentar publica a reserva junto com o item. Este espião deixa o
// teste provar os dois campos sem depender de rede ou de uma implementação de
// TMDB: o registry próprio é exercitado em tests/artereserva.c.
static int reservaN;
static char reservaUrls[8][512];
static char reservaIds[8][24];
static int reservaTipos[8];
int arte_reserva_registrar(const char *url, const char *imdb, int poster) {
  if (reservaN < 8) {
    snprintf(reservaUrls[reservaN], sizeof reservaUrls[reservaN], "%s", url);
    snprintf(reservaIds[reservaN], sizeof reservaIds[reservaN], "%s", imdb);
    reservaTipos[reservaN] = poster;
  }
  reservaN++;
  return 1;
}


// /meta SINTETICO -> parsearEpisodios -> catalogo -> cat_id_stream -> /stream.
// Nada e injetado: o JSON passa pelo parser de producao (descoberta.c inteiro
// por #include) e o pedido e montado com as mesmas funcoes do worker real.
static const char *META_JSON =
  "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"Ficticio\",\"videos\":["
  "{\"id\":\"%s\",\"season\":1,\"episode\":1,\"name\":\"Ep1\"},"
  "{\"id\":\"%s\",\"season\":1,\"episode\":4,\"name\":\"Ep4\"},"
  "{\"season\":1,\"episode\":5,\"name\":\"Ep5 sem id\"}"
  "]}}";

static void fluxoCorpo(const char *rotulo, const char *idSerie, const char *corpo);
static void fluxo(const char *rotulo, const char *idSerie, const char *vid1, const char *vid4) {
  char corpo[2048];
  snprintf(corpo, sizeof corpo, META_JSON, idSerie, vid1, vid4);
  fluxoCorpo(rotulo, idSerie, corpo);
}

// Duplicatas do MESMO par em formatos diferentes — nas duas ordens — e
// controle de duplicata identica. O ep4 e o publicado duas vezes; o ep5
// (sem id) e o que se toca. Irmao ep1 da o sinal coerente "t:e".
static const char *DUP_TE_PRIMEIRO =
  "{\"meta\":{\"id\":\"kartoons:abc123\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
  "{\"id\":\"kartoons:abc123:1:1\",\"season\":1,\"episode\":1},"
  "{\"id\":\"kartoons:abc123:1:4\",\"season\":1,\"episode\":4},"
  "{\"id\":\"kartoons:abc123:4\",\"season\":1,\"episode\":4},"
  "{\"season\":1,\"episode\":5}]}}";
static const char *DUP_ABS_PRIMEIRO =
  "{\"meta\":{\"id\":\"kartoons:abc123\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
  "{\"id\":\"kartoons:abc123:1:1\",\"season\":1,\"episode\":1},"
  "{\"id\":\"kartoons:abc123:4\",\"season\":1,\"episode\":4},"
  "{\"id\":\"kartoons:abc123:1:4\",\"season\":1,\"episode\":4},"
  "{\"season\":1,\"episode\":5}]}}";
// controle: duplicata IDENTICA nao e contradicao — o sinal t:e vale
static const char *DUP_IDENTICA =
  "{\"meta\":{\"id\":\"kartoons:abc123\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
  "{\"id\":\"kartoons:abc123:1:1\",\"season\":1,\"episode\":1},"
  "{\"id\":\"kartoons:abc123:1:4\",\"season\":1,\"episode\":4},"
  "{\"id\":\"kartoons:abc123:1:4\",\"season\":1,\"episode\":4},"
  "{\"season\":1,\"episode\":5}]}}";

static void fluxoCorpoAlvo(const char *rotulo, const char *idSerie, const char *corpo,
                           int temporada, int episodio, int minEps,
                           const char *idLongoEsperado) {
  char vid[96];
  CatEp eps[8];
  CatItem c = {0};
  int n = parsearEpisodios(corpo, eps, 8);
  assert(n >= minEps);
  snprintf(c.imdb, sizeof c.imdb, "%s", idSerie);
  snprintf(c.tipo, sizeof c.tipo, "series");
  snprintf(c.titulo, sizeof c.titulo, "Ficticio");
  cat_definir_tudo(&c, 1, NULL, 0);
  cat_definir_episodios(0, eps, n);
  int ok = cat_id_stream(0, temporada, episodio, vid, sizeof vid);
  if (ok && idLongoEsperado) {
    // No processo real parser e addons dividem a mesma tabela da sessao. A
    // prova forte fica aqui: o vid guardado no catalogo precisa expandir de
    // volta ao id publicado inteiro antes de qualquer transporte.
    char longo[IDCANAL_LONGO_MAX + 1];
    assert(!strcmp(idcanal_longo(vid, longo, sizeof longo), idLongoEsperado));
  }
  // Saida em formato de contrato para o estagio 2: o vid REAL que a cadeia
  // /meta->catalogo produziu. Nenhuma URL e montada aqui — quem emite o
  // pedido e o worker de producao no estagio 2, capturado no transporte.
  printf("%s\t%s\n", rotulo, ok ? vid : "(vazio)");
}

static void fluxoCorpo(const char *rotulo, const char *idSerie, const char *corpo) {
  // o episodio 5 veio SEM id no meta — e ele que se toca
  fluxoCorpoAlvo(rotulo, idSerie, corpo, 1, 5, 3, NULL);
}

int main(void) {
  // CASO MISTO COERENTE: irmaos publicam "base:t:e" com as proprias coordenadas
  fluxo("cartoon irmaos t:e", "kartoons:abc123", "kartoons:abc123:1:1", "kartoons:abc123:1:4");
  // IRMAO ABSOLUTO (nao-anime): "base:e"
  fluxo("irmao absoluto", "cnc:toon99", "cnc:toon99:1", "cnc:toon99:4");
  // INCOERENTE: numeros nao batem com as coordenadas publicadas
  fluxo("irmao incoerente", "kartoons:abc123", "kartoons:abc123:7:7", "kartoons:abc123:99:88");
  // NENHUM irmao com id legivel (opaco)
  fluxo("irmaos opacos", "kartoons:abc123", "x1", "y4");
  // ANIME: absoluto conhecido
  fluxo("anime", "kitsu:41370", "kitsu:41370:1", "kitsu:41370:4");
  // CNCVERSE REAL (#851): Doraemon/Toonix publica o episodio com 64 bytes —
  // um a mais que os 63 que cabem em CatEp.vid. O alvo interno pode ser um
  // apelido curto, mas o pedido emitido no estagio 2 tem de trazer o id
  // publicado inteiro, nunca o corte de 63 bytes.
  { const char *serie = "cnc:VG9vbml4OjpodHRwczovL3Rvb25peC5ib25kL3Nob3cvZG9yYWVtb24=";
    const char *ep = "cnc:VG9vbml4OjpodHRwczovL3Rvb25peC5ib25kL3Nob3cvZG9yYWVtb24vMC8x";
    char corpo[1200];
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"Doraemon\",\"videos\":["
      "{\"id\":\"%s\",\"season\":0,\"episode\":1,\"name\":\"Three Time Sticker / Copy Brain\"}"
      "]}}", serie, ep);
    fluxoCorpoAlvo("cnc explicito 64", serie, corpo, 0, 1, 1, ep); }
  // COMPLETO 63 bytes x CLIPADO com a mesma cara: base de 59 chars faz
  // "base:1:4" ter exatamente 63. O clipado traz um sufixo a mais no JSON —
  // a copia cortada tem a MESMA cara canonica, mas nao e evidencia.
  { char b[80] = "kartoons:";
    while (strlen(b) < 59) strcat(b, "x");
    char corpo[2048];
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"season\":1,\"episode\":1},"
      "{\"id\":\"%s:1:4\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b);
    fluxoCorpo("completo 63 bytes", b, corpo);
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"season\":1,\"episode\":1},"
      "{\"id\":\"%s:1:4SUFIXO-LONGO-CORTADO\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b);
    fluxoCorpo("clipado mesma cara", b, corpo);
  }
  // CRUZAMENTO: o MESMO par com canonico completo de 63 bytes e com o mesmo
  // prefixo + SUFIXO — as copias clipadas sao iguais, mas os originais nao.
  // Nas duas ordens a contradicao tem de derrubar a inferencia (ep1 e o
  // irmao valido independente que daria o sinal). Controle: duplicata
  // identica longa nao e contradicao.
  { char b[80] = "kartoons:";
    while (strlen(b) < 59) strcat(b, "x");
    char corpo[2048];
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1},"
      "{\"id\":\"%s:1:4\",\"season\":1,\"episode\":4},"
      "{\"id\":\"%s:1:4SUFIXO\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b, b, b);
    fluxoCorpo("cruz canonico 1o", b, corpo);
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1},"
      "{\"id\":\"%s:1:4SUFIXO\",\"season\":1,\"episode\":4},"
      "{\"id\":\"%s:1:4\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b, b, b);
    fluxoCorpo("cruz sufixo 1o", b, corpo);
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1},"
      "{\"id\":\"%s:1:4SUFIXO\",\"season\":1,\"episode\":4},"
      "{\"id\":\"%s:1:4SUFIXO\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b, b, b);
    fluxoCorpo("cruz longo identico", b, corpo);
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1},"
      "{\"id\":\"%s:1:4\",\"season\":1,\"episode\":4},"
      "{\"id\":\"outrabase:z9\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b, b);
    fluxoCorpo("outra base 2o", b, corpo);
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1},"
      "{\"id\":\"outrabase:z9\",\"season\":1,\"episode\":4},"
      "{\"id\":\"%s:1:4\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b, b);
    fluxoCorpo("outra base 1o", b, corpo);
  }
  // DIVERGENCIA DEPOIS DO BYTE 255: ids de ~300 chars com o mesmo prefixo
  // canonico, divergindo so no final — buffer fixo ou hash de trecho seriam
  // cegos. Nas duas ordens a contradicao derruba a inferencia; o longo
  // identico de controle nao.
  { char b[80] = "kartoons:";
    while (strlen(b) < 59) strcat(b, "x");
    char longo1[400], longo2[400], corpo[2600];
    snprintf(longo1, sizeof longo1, "%s:1:4", b);
    snprintf(longo2, sizeof longo2, "%s:1:4", b);
    while (strlen(longo1) < 290) { strcat(longo1, "p"); strcat(longo2, "p"); }
    strcat(longo1, "FINAL-A");
    strcat(longo2, "FINAL-B");
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1},"
      "{\"id\":\"%s\",\"season\":1,\"episode\":4},"
      "{\"id\":\"%s\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b, longo1, longo2);
    fluxoCorpo("byte255 diverge 1o", b, corpo);
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1},"
      "{\"id\":\"%s\",\"season\":1,\"episode\":4},"
      "{\"id\":\"%s\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b, longo2, longo1);
    fluxoCorpo("byte255 diverge 2o", b, corpo);
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1},"
      "{\"id\":\"%s\",\"season\":1,\"episode\":4},"
      "{\"id\":\"%s\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b, longo1, longo1);
    fluxoCorpo("byte255 identico", b, corpo);
  }
  // VAZIO PRIMEIRO: o par vem primeiro SEM id e depois com ids divergentes —
  // a contradicao X x Y existe mesmo assim e nao pode depender da ordem.
  // Controle: vazio primeiro com duplicata identica NAO e contradicao.
  { char b[80] = "kartoons:";
    while (strlen(b) < 59) strcat(b, "x");
    char corpo[2048];
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1},"
      "{\"season\":1,\"episode\":4},"
      "{\"id\":\"%s:1:4\",\"season\":1,\"episode\":4},"
      "{\"id\":\"%s:1:4SUFIXO\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b, b, b);
    fluxoCorpo("vazio1o canon depois suf", b, corpo);
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1},"
      "{\"season\":1,\"episode\":4},"
      "{\"id\":\"%s:1:4SUFIXO\",\"season\":1,\"episode\":4},"
      "{\"id\":\"%s:1:4\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b, b, b);
    fluxoCorpo("vazio1o suf depois canon", b, corpo);
    snprintf(corpo, sizeof corpo,
      "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"F\",\"videos\":["
      "{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1},"
      "{\"season\":1,\"episode\":4},"
      "{\"id\":\"%s:1:4\",\"season\":1,\"episode\":4},"
      "{\"id\":\"%s:1:4\",\"season\":1,\"episode\":4},"
      "{\"season\":1,\"episode\":5}]}}", b, b, b, b);
    fluxoCorpo("vazio1o identico", b, corpo);
  }
  // DUPLICATAS contraditorias nas duas ordens + controle identico
  fluxoCorpo("dup t:e primeiro", "kartoons:abc123", DUP_TE_PRIMEIRO);
  fluxoCorpo("dup abs primeiro", "kartoons:abc123", DUP_ABS_PRIMEIRO);
  fluxoCorpo("dup identica", "kartoons:abc123", DUP_IDENTICA);
  return 0;
}
