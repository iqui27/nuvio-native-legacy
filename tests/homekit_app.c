#include "addons.h"
#include "colecoes.h"
#include "dados.h"
#include "fileiras.h"
#include "homefil.h"
#include "homekitapp.h"
#include "rede.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define PASTA(id, title, list) "{\"id\":\"" id "\",\"title\":\"" title "\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":" list "}]}"
#define GRUPO(id, title, folders) "{\"id\":\"" id "\",\"title\":\"" title "\",\"folders\":[" folders "]}"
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
  else removerDuranteDownload();
  return 0;
}
