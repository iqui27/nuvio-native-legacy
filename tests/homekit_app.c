#include "addons.h"
#include "colecoes.h"
#include "dados.h"
#include "fileiras.h"
#include "homefil.h"
#include "homekitapp.h"
#include "rede.h"
#include <assert.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define PASTA(id, title, list) "{\"id\":\"" id "\",\"title\":\"" title "\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":" list "}]}"
#define GRUPO(id, title, folders) "{\"id\":\"" id "\",\"title\":\"" title "\",\"folders\":[" folders "]}"
#define LEGADO(title, list) "{\"title\":\"" title "\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":" list "}]}"
#define COLECAO_LEGADA(folder) "{\"title\":\"Alfa\",\"folders\":[" folder "]}"
#define ALFA GRUPO("a", "Alfa", PASTA("p1", "Uma", "1"))
#define BETA GRUPO("b", "Beta", PASTA("p2", "Duas", "2"))
#define GAMA GRUPO("c", "Gama", PASTA("p3", "Tres", "3"))
static const char kit[] = "[" ALFA "," BETA "," GAMA "]";
static const char novo[] = "[" BETA "," ALFA ","
    GRUPO("d", "Gama", PASTA("p4", "Quatro", "4")) "]";
static const char kitLegado[] =
    "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
static const char arquivo[] = "kit-home-p1.json";
static const char urlPedido[] = "https://kit.invalid/novo.json";
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t sinal = PTHREAD_COND_INITIALIZER;
static int downloadIniciado, liberarDownload;

int perfis_ativo(void) { return 1; }
uint64_t perfis_sessao_geracao(void) { return 1; }
const char *sessao_usuario(void) { return ""; }
int addons_n(void) { return 0; }
const char *addons_base(int i) { (void)i; return ""; }
const char *addons_id_manifesto(int i) { (void)i; return ""; }
const char *addons_base_por_id(const char *id) { (void)id; return ""; }
void addons_catalogo_chave(const char *id, const char *base, const char *tipo,
                           const char *catalogo, char *dst, unsigned tam) {
  (void)base; snprintf(dst, tam, "%s_%s_%s", id, tipo, catalogo);
}
const char *i18n(const char *s) { return s; }

char *rede_baixar_medido_controle(const char *url, int t, const char *const *cabecalhos,
                                const RedeControle *controle, RedeMedida *medida) {
  (void)t; (void)cabecalhos; (void)controle;
  assert(!strcmp(url, urlPedido));
  pthread_mutex_lock(&trava);
  downloadIniciado = 1;
  pthread_cond_signal(&sinal);
  while (!liberarDownload) pthread_cond_wait(&sinal, &trava);
  pthread_mutex_unlock(&trava);
  medida->status = 200;
  return strdup(novo);
}

static void preferencias(void) {
  const char *alfa = "collection_kit_home_0", *beta = "collection_kit_home_1";
  const char *gama = "collection_kit_home_2";
  assert(dados_gravar(arquivo, kitLegado));
  homekit_iniciar();
  assert(homekit_tem() && col_n() == 1);
  fil_registrar(alfa, "Alfa", "", "", -1);
  fil_remover(homefil_indice(alfa));
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(fil_oculta(alfa));
  fil_alternar(homefil_indice(alfa));
  assert(!fil_oculta(alfa));
  assert(homefil_mover(beta, -1));
  fil_remover(homefil_indice(alfa));
  fil_remover(homefil_indice(gama));
  assert(cf_alternar(col_folder(1)));
  fil_registrar("colpin_kit_1_1", "Duas", "", "", -1);
  fil_remover(homefil_indice("colpin_kit_1_1"));

  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(fil_oculta(alfa) && fil_oculta(gama));
  assert(homefil_indice(beta) < homefil_indice(alfa));
  assert(fil_oculta("colpin_kit_1_1") && cf_fixada("kit_1_1"));

  // Mesmo depois de reler o arquivo, o registro acompanha cada identidade.
  homekit_iniciar();
  assert(homekit_aplicar_json(novo) == HK_OK);
  fil_definir_perfil(2);
  cf_definir_perfil(2);
  fil_definir_perfil(1);
  cf_definir_perfil(1);
  assert(fil_oculta(beta) && !fil_oculta(alfa) && !fil_oculta(gama));
  assert(homefil_indice(alfa) < homefil_indice(beta));
  assert(fil_oculta("colpin_kit_0_0") && cf_fixada("kit_0_0"));
  assert(homefil_indice("colpin_kit_1_1") < 0 && !cf_fixada("kit_1_1"));
  assert(!strcmp(col_folder(0)->title, "Duas"));
  puts("homekit_app: visibilidade, ordem, fixacao e poda preservam a identidade");
}

static void idExplicito(void) {
  assert(homekit_aplicar_json("[" ALFA "]") == HK_OK);
  assert(cf_alternar(col_folder(0)));
  fil_registrar("colpin_kit_0_0", "Uma", "", "", -1);
  fil_remover(homefil_indice("colpin_kit_0_0"));

  assert(homekit_aplicar_json("[" GRUPO("a", "Alfa", LEGADO("Uma", "2") "," PASTA("p1", "Uma", "1")) "]") == HK_OK);
  assert(!cf_fixada("kit_0_0") && cf_fixada("kit_0_1"));
  assert(!fil_oculta("colpin_kit_0_0") && fil_oculta("colpin_kit_0_1"));
  assert(cf_pasta(0) && cf_pasta(0)->sources[0].traktLista == 1);
  puts("homekit_app: ID explicito tem prioridade sobre a pasta legada homonima");
}

static void colecoesHomonimas(void) {
  const char *primeira = "collection_kit_home_0", *segunda = "collection_kit_home_1";
  assert(homekit_aplicar_json("[" COLECAO_LEGADA(LEGADO("Uma", "1")) "," COLECAO_LEGADA(LEGADO("Uma", "2")) "]") == HK_OK);
  fil_registrar(primeira, "Alfa", "", "", -1);
  fil_remover(homefil_indice(primeira));
  assert(homekit_aplicar_json("[" COLECAO_LEGADA(LEGADO("Uma", "2")) "," COLECAO_LEGADA(LEGADO("Uma", "1")) "]") == HK_OK);
  assert(!fil_oculta(primeira) && fil_oculta(segunda));
  assert(col_folder(1)->sources[0].traktLista == 1);
  assert(cf_alternar(col_folder(1)));
  fil_registrar("colpin_kit_1_1", "Uma", "", "", -1);
  fil_remover(homefil_indice("colpin_kit_1_1"));

  assert(homekit_aplicar_json("[" COLECAO_LEGADA(LEGADO("Renomeada A", "1")) ","
      COLECAO_LEGADA(LEGADO("Renomeada B", "2")) "]") == HK_OK);
  assert(fil_oculta(primeira) && !fil_oculta(segunda));
  assert(col_folder(0)->sources[0].traktLista == 1);
  assert(cf_fixada("kit_0_0") && !cf_fixada("kit_1_1"));
  assert(cf_pasta(0) && cf_pasta(0)->sources[0].traktLista == 1);
  assert(fil_oculta("colpin_kit_0_0") && !fil_oculta("colpin_kit_1_1"));

  assert(homekit_aplicar_json("[" COLECAO_LEGADA(LEGADO("Uma", "3")) "," COLECAO_LEGADA(LEGADO("Uma", "4")) "]") == HK_OK);
  assert(!fil_oculta(primeira) && !fil_oculta(segunda));
  puts("homekit_app: ocultacao e fixacao acompanham fontes das colecoes legadas homonimas");
}

static void colecoesComIdPasta(void) {
  const char *primeira = "collection_kit_home_0", *segunda = "collection_kit_home_1";
  const char *json = "[" COLECAO_LEGADA(PASTA("weekly", "Uma", "42")) ","
                         COLECAO_LEGADA(PASTA("archive", "Uma", "42")) "]";
  const char *invertido = "[" COLECAO_LEGADA(PASTA("archive", "Uma", "42")) ","
                              COLECAO_LEGADA(PASTA("weekly", "Uma", "42")) "]";
  assert(homekit_aplicar_json(json) == HK_OK);
  fil_registrar(primeira, "Alfa", "", "", -1);
  fil_remover(homefil_indice(primeira));
  assert(cf_alternar(col_folder(1)));
  assert(fil_oculta(primeira) && !fil_oculta(segunda) && cf_fixada("kit_1_1"));

  assert(homekit_aplicar_json(json) == HK_OK);
  assert(fil_oculta(primeira) && !fil_oculta(segunda));
  assert(!cf_fixada("kit_0_0") && cf_fixada("kit_1_1"));

  assert(homekit_aplicar_json(invertido) == HK_OK);
  assert(!fil_oculta(primeira) && fil_oculta(segunda));
  assert(cf_fixada("kit_0_0") && !cf_fixada("kit_1_1"));
  puts("homekit_app: preferencias seguem os IDs de pasta das colecoes homonimas");
}

static void colecoesComIdPastaMisto(void) {
  const char *primeira = "collection_kit_home_0", *segunda = "collection_kit_home_1";
  const char *json = "[" COLECAO_LEGADA(PASTA("weekly", "Uma", "42")) ","
                         COLECAO_LEGADA(PASTA("", "Uma", "42")) "]";
  assert(homekit_aplicar_json(json) == HK_OK);
  fil_registrar(primeira, "Alfa", "", "", -1);
  fil_registrar(segunda, "Alfa", "", "", -1);
  fil_remover(homefil_indice(primeira));
  fil_remover(homefil_indice(segunda));
  assert(cf_alternar(col_folder(0)));
  assert(cf_alternar(col_folder(1)));
  assert(fil_oculta(primeira) && fil_oculta(segunda));
  assert(cf_fixada("kit_0_0") && cf_fixada("kit_1_1"));

  assert(homekit_aplicar_json(json) == HK_OK);
  assert(fil_oculta(primeira) && fil_oculta(segunda));
  assert(cf_fixada("kit_0_0") && cf_fixada("kit_1_1"));
  puts("homekit_app: reimportacao preserva preferencias de colecoes com e sem ID de pasta");
}

static void pastaMoveEntreColecoes(void) {
  const char *streaming = "collection_kit_home_0", *highlights = "collection_kit_home_1";
  const char *antes = "[" GRUPO("", "Streaming", LEGADO("Netflix", "1") "," PASTA("weekly", "Weekly", "42")) ","
                          GRUPO("", "Highlights", LEGADO("Outros", "2")) "]";
  const char *depois = "[" GRUPO("", "Streaming", LEGADO("Netflix", "1")) ","
                           GRUPO("", "Highlights", LEGADO("Outros", "2") "," PASTA("weekly", "Weekly", "42")) "]";
  assert(homekit_aplicar_json(antes) == HK_OK);
  fil_registrar(streaming, "Streaming", "", "", -1);
  fil_remover(homefil_indice(streaming));
  assert(cf_alternar(col_folder(0)));
  assert(fil_oculta(streaming) && !fil_oculta(highlights) && cf_fixada("kit_0_0"));

  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(fil_oculta(streaming));
  assert(!fil_oculta(highlights));
  assert(cf_fixada("kit_0_0"));
  assert(cf_pasta(0) && !strcmp(cf_pasta(0)->title, "Netflix"));
  puts("homekit_app: mover uma pasta entre colecoes preserva as preferencias das duas");
}

static void colecaoRenomeadaComIds(int invertida, int idCompartilhado) {
  const char *grupo = "collection_kit_home_0";
  const char *antes = "[" COLECAO_LEGADA(LEGADO("Uma", "42") "," PASTA("p1", "Duas", "42")) "]";
  const char *renomeada = invertida
      ? GRUPO("", "Renomeada", PASTA("p2", "Uma", "42") "," PASTA("p1", "Duas", "42"))
      : GRUPO("", "Renomeada", PASTA("p1", "Duas", "42") "," PASTA("p2", "Uma", "42"));
  // O ID compartilhado por duas colecoes exige comparar o conteudo completo.
  const char *outra = idCompartilhado ? "," GRUPO("", "Outra", PASTA("p1", "Tres", "43")) : "";
  char depois[512];
  snprintf(depois, sizeof depois, "[%s%s]", renomeada, outra);
  assert(homekit_aplicar_json(antes) == HK_OK);
  fil_registrar(grupo, "Alfa", "", "", -1);
  fil_remover(homefil_indice(grupo));
  assert(cf_alternar(col_folder(0)));
  assert(fil_oculta(grupo) && cf_fixada("kit_0_0"));

  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(fil_oculta(grupo));
  assert(cf_fixada(invertida ? "kit_0_0" : "kit_0_1"));
  assert(!cf_fixada(invertida ? "kit_0_1" : "kit_0_0"));
  assert(cf_pasta(0) && !strcmp(cf_pasta(0)->title, "Uma"));
  printf("homekit_app: renomear colecao e migrar IDs preserva preferencias na ordem %s\n",
      invertida ? "p2, p1" : "p1, p2");
}

static void colecoesAmbiguas(void) {
  const char *primeira = "collection_kit_home_0", *segunda = "collection_kit_home_1";
  const char *json = "[" COLECAO_LEGADA(LEGADO("Uma", "42")) ","
                         COLECAO_LEGADA(LEGADO("Uma", "42")) "]";
  assert(homekit_aplicar_json(json) == HK_OK);
  fil_registrar(primeira, "Alfa", "", "", -1);
  fil_remover(homefil_indice(primeira));
  assert(fil_oculta(primeira) && !fil_oculta(segunda));

  assert(homekit_aplicar_json(json) == HK_OK);
  assert(!fil_oculta(primeira) && !fil_oculta(segunda));
  puts("homekit_app: colecoes sem IDs e com o mesmo conteudo continuam ambiguas");
}

static void falhaAoGravar(void) {
  char tmp[600];
  assert(homekit_aplicar_json("[" ALFA "," BETA "]") == HK_OK);
  assert(cf_alternar(col_folder(0)));
  fil_registrar("collection_kit_home_0", "Alfa", "", "", -1);
  fil_remover(homefil_indice("collection_kit_home_0"));
  assert(dados_caminho(tmp, sizeof tmp, "kit-home-p1.json.tmp"));
  assert(mkdir(tmp, 0700) == 0);
  assert(homekit_aplicar_json("[" BETA "," ALFA "]") != HK_OK);
  assert(col_folder(0)->sources[0].traktLista == 1);
  assert(cf_fixada("kit_0_0") && fil_oculta("collection_kit_home_0"));
  assert(rmdir(tmp) == 0);

  homekit_iniciar();
  cf_definir_perfil(2);
  cf_definir_perfil(1);
  fil_definir_perfil(2);
  fil_definir_perfil(1);
  assert(cf_pasta(0) && cf_pasta(0)->sources[0].traktLista == 1);
  assert(fil_oculta("collection_kit_home_0") && !fil_oculta("collection_kit_home_1"));
  puts("homekit_app: falha de gravacao preserva kit e preferencias apos releitura");
}

static void verificarQuatroPastas(void) {
  assert(col_n() == COL_EXTRA_MAX);
  assert(col_folder(44)->sources[0].traktLista == 1);
  assert(col_folder(45)->sources[0].traktLista == 2);
  assert(col_folder(46)->sources[0].traktLista == 3);
  assert(col_folder(47)->sources[0].traktLista == 4);
}

static void capacidade(void) {
  static ColFolder outras[44];
  for (int i = 0; i < 44; i++) snprintf(outras[i].id, sizeof outras[i].id, "extra_%d", i);
  assert(col_extra_definir_grupo("externas", outras, 44) == 44);
  assert(homekit_aplicar_json("[" ALFA ","
      GRUPO("b", "Beta", PASTA("p2", "Duas", "2") "," PASTA("p3", "Tres", "3") "," PASTA("p4", "Quatro", "4")) "]") == HK_OK);
  assert(homekit_aplicar_json("["
      GRUPO("a", "Alfa", PASTA("p1", "Uma", "1") "," PASTA("p2", "Duas", "2") "," PASTA("p3", "Tres", "3")) ","
      GRUPO("b", "Beta", PASTA("p4", "Quatro", "4")) "]") == HK_OK);
  verificarQuatroPastas();
  assert(homekit_aplicar_json("["
      GRUPO("a", "Alfa", PASTA("p1", "Uma", "1") "," PASTA("p2", "Duas", "2") "," PASTA("p3", "Tres", "3")) ","
      GRUPO("b", "Beta", PASTA("p4", "Quatro", "4") "," PASTA("p5", "Cinco", "5")) "]") != HK_OK);
  verificarQuatroPastas();
  homekit_iniciar();
  verificarQuatroPastas();
  puts("homekit_app: reimportacao usa todas as vagas e recusa kit que nao cabe");
}

static atomic_int consultar;

static void *consultarFixadas(void *arg) {
  ColFolder copia;
  ColSource fontes[COL_SOURCE_MAX];
  (void)arg;
  assert(cf_fixada("kit_0_0"));
  atomic_store(&consultar, 1);
  while (atomic_load(&consultar) == 1) {
    for (int j = 0, n = cf_n(); j < n; j++) {
      char id[sizeof copia.id];
      if (!cf_id(j, id, sizeof id)) continue;
      if (!col_copiar_pasta(id, &copia, fontes)) continue;
      assert(!strcmp(copia.id, id));
    }
  }
  return NULL;
}

static void concorrencia(void) {
  pthread_t leitor;
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(cf_alternar(col_folder(0)));
  assert(pthread_create(&leitor, NULL, consultarFixadas, NULL) == 0);
  while (!atomic_load(&consultar)) usleep(100);
  for (int i = 0; i < 40; i++) assert(homekit_aplicar_json(i % 2 ? kit : novo) == HK_OK);
  atomic_store(&consultar, 2);
  assert(pthread_join(leitor, NULL) == 0);
  assert(cf_pasta(0) && cf_pasta(0)->sources[0].traktLista == 1);
  puts("homekit_app: reimportacao e consulta de fixacao concorrentes");
}

static void removerDuranteDownload(void) {
  char aviso[200];
  assert(homekit_aplicar_json(kit) == HK_OK);
  homekit_importar(urlPedido);
  pthread_mutex_lock(&trava);
  while (!downloadIniciado) pthread_cond_wait(&sinal, &trava);
  pthread_mutex_unlock(&trava);
  assert(homekit_baixando());
  homekit_remover();
  assert(!homekit_tem() && !dados_ler(arquivo));
  pthread_mutex_lock(&trava);
  liberarDownload = 1;
  pthread_cond_signal(&sinal);
  pthread_mutex_unlock(&trava);

  for (int i = 0; i < 5000 && homekit_baixando(); i++) {
    homekit_passo();
    usleep(1000);
  }
  assert(!homekit_baixando() && !homekit_tem());
  assert(!dados_ler(arquivo) && !col_n());
  assert(!homekit_consumir_aviso(aviso, sizeof aviso));
  puts("homekit_app: download concluido apos remover foi descartado");
}

int main(int argc, char **argv) {
  dados_iniciar(NULL);
  fil_definir_perfil(1);
  cf_definir_perfil(1);
  homekit_iniciar();
  if (argc == 2 && !strcmp(argv[1], "preferencias")) preferencias();
  else if (argc == 2 && !strcmp(argv[1], "id-explicito")) idExplicito();
  else if (argc == 2 && !strcmp(argv[1], "homonimas")) colecoesHomonimas();
  else if (argc == 2 && !strcmp(argv[1], "ids-pastas")) colecoesComIdPasta();
  else if (argc == 2 && !strcmp(argv[1], "ids-pastas-mistos")) colecoesComIdPastaMisto();
  else if (argc == 2 && !strcmp(argv[1], "pasta-movida")) pastaMoveEntreColecoes();
  else if (argc == 2 && !strcmp(argv[1], "migrar-ids-p1-p2")) colecaoRenomeadaComIds(0, 0);
  else if (argc == 2 && !strcmp(argv[1], "migrar-ids-p2-p1")) colecaoRenomeadaComIds(1, 0);
  else if (argc == 2 && !strcmp(argv[1], "migrar-id-compartilhado")) colecaoRenomeadaComIds(0, 1);
  else if (argc == 2 && !strcmp(argv[1], "ambiguas")) colecoesAmbiguas();
  else if (argc == 2 && !strcmp(argv[1], "gravar")) falhaAoGravar();
  else if (argc == 2 && !strcmp(argv[1], "capacidade")) capacidade();
  else if (argc == 2 && !strcmp(argv[1], "concorrencia")) concorrencia();
  else { assert(argc == 2 && !strcmp(argv[1], "download")); removerDuranteDownload(); }
  return 0;
}
