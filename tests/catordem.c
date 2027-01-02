// A ordem das fileiras da home vinda da conta chega com o sentido certo?
//
// Este teste existe porque TODO defeito desta area e mudo. Uma ordem que nao e
// aplicada nao da erro: a pessoa so acha que a TV ignora o que ela arrumou no
// app web. E o defeito oposto e pior — aplicar a ordem remota CRUA remove os
// catalogos que passaram a existir depois de ela ter sido gravada, e o sintoma
// medido na OLED65C9 foi `{"localItems":54,"remoteItems":43}` em todo boot, com
// a home reescrita e reinvalidada sem nunca convergir.
//
// Os casos abaixo sao o contrato do Anexo C1, na ordem em que ele o descreve.
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>
#include "catordem.h"

static int falhas;

static void confere(const char *o_que, int obtido, int esperado) {
  int ok = obtido == esperado;
  printf("  %-56s %s (obtido %d, esperado %d)\n", o_que, ok ? "ok    " : "FALHOU",
         obtido, esperado);
  if (!ok) falhas++;
}

static void confereTexto(const char *o_que, const char *obtido, const char *esperado) {
  int ok = !strcmp(obtido, esperado);
  printf("  %-56s %s (obtido \"%s\", esperado \"%s\")\n", o_que,
         ok ? "ok    " : "FALHOU", obtido, esperado);
  if (!ok) falhas++;
}

// A uniao como a descoberta a aplica: chaves locais na ordem em que ja estavam,
// devolvidas na ordem final. Escreve o resultado como "a,b,c" para poder ser
// comparado de uma vez — meia ordem certa nao e ordem certa.
static void unir(const char *const *locais, int n, char *dst, size_t tam) {
  int saida[16], q, i;
  size_t k = 0;
  q = catordem_unir(locais, n, saida, 16);
  dst[0] = 0;
  for (i = 0; i < q; i++)
    k += (size_t)snprintf(dst + k, tam - k, i ? ",%s" : "%s", locais[saida[i]]);
}

// #203: leitor em outro fio enquanto catordem_ler reescreve. Cada chave lida
// tem de ser inteira (uma das duas formas), nunca metade de uma e outra.
static atomic_int rodando;
static void *leitor(void *u) {
  static const char *a[] = {"aaa_movie_1", "aaa_movie_2", "aaa_movie_3"};
  static const char *b[] = {"bbb_movie_1", "bbb_movie_2"};
  int *corrompido = u;
  do {
    int n = catordem_n(), i;
    if (n != 2 && n != 3) {
      *corrompido = 1;
      break;
    }
    for (i = 0; i < n; i++) {
      const char *c = catordem_chave(i);
      // A lista pode encolher entre n() e chave(2).
      if (strcmp(c, a[i]) && strcmp(c, i == 2 ? "" : b[i])) *corrompido = 1;
    }
  } while (rodando);
  return NULL;
}

static void projecaoDiaria(void) {
  static const CatordemLinha linhas[] = {
    {"inst-1", "igual_movie_b", .nova = 0},
    {"inst-1", "igual_movie_a", .nova = 0},
    {"inst-1", "igual_movie_h", .oculta = 1},
    {"inst-1", "igual_movie_f", .fixada = 1},
    {"inst-2", "igual_movie_a", .nova = 0},
    {"inst-1", "igual_movie_m", .manual = 1},
    {"inst-1", "igual_movie_a", .nova = 0}, // repetida
    {"inst-1", "igual_movie_c", .nova = 0},
    {"inst-2", "igual_movie_b", .nova = 0},
    {"inst-1", "igual_movie_n", .nova = 1},
    {"outro", "outro_movie_a", .nova = 0}
  };
  enum { N = sizeof linhas / sizeof linhas[0] };
  const char *chaves[N];
  int manual[N], saida[N];
  for (int i = 0; i < N; i++) chaves[i] = linhas[i].chave;
  catordem_ler("{\"items\":["
               "{\"addon_id\":\"igual\",\"type\":\"movie\",\"catalog_id\":\"a\",\"order\":0},"
               "{\"addon_id\":\"igual\",\"type\":\"movie\",\"catalog_id\":\"f\",\"order\":1}]}");
  confere("base da uniao", catordem_unir(chaves, N, manual, N), N);
  const int base[] = {1,3,0,2,4,5,6,7,8,9,10};
  const int visivel[] = {1,3,0,4,5,7,8,9,10};
  const int dia1[] = {7,3,1,4,5,0,8,9,10};
  const int dia2[] = {0,3,1,4,5,7,8,9,10};
  const int outra[] = {1,3,0,8,5,7,4,9,10};
  const char *hoje[] = {chaves[10], chaves[9], chaves[2], chaves[3], chaves[5], chaves[7],
                         chaves[7], "inexistente", chaves[1], chaves[0]};
  const char *amanha[] = {chaves[0], chaves[1]}; // c ausente conserva posicao
  CatordemManifesto primeiro = {1, "inst-1", hoje, sizeof hoje / sizeof hoje[0]};
  CatordemManifesto segundo = {1, "inst-1", amanha, 2};
  CatordemManifesto homonimo = {2, "inst-2", amanha, 2};
  const struct {
    const char *nome;
    int perfil;
    const char *seguir;
    const CatordemManifesto *manifesto;
    const int *esperado;
  } casos[] = {
    {"sem manifesto", 1, "inst-1", NULL, visivel},
    {"ancoras, ocultas, duplicatas e nova no fim", 1, "inst-1", &primeiro, dia1},
    {"manifesto atrasado de outro perfil", 2, "inst-1", &primeiro, visivel},
    {"mesmo nome e chaves, instalacao diferente", 2, "inst-1", &homonimo, visivel},
    {"segundo perfil segue outra instalacao", 2, "inst-2", &homonimo, outra},
    {"rotacao com manifesto parcial", 1, "inst-1", &segundo, dia2},
    {"desligar restaura a base", 1, NULL, &segundo, visivel},
    {"reaplicar primeiro dia", 1, "inst-1", &primeiro, dia1}
  };
  unsigned revisao = catordem_revisao();
  for (size_t i = 0; i < sizeof casos / sizeof casos[0]; i++) {
    int n = catordem_projetar(linhas, manual, N, casos[i].perfil, casos[i].seguir,
                              casos[i].manifesto, saida);
    confere(casos[i].nome, n == 9 && !memcmp(saida, casos[i].esperado, sizeof visivel), 1);
  }
  confere("permutacao manual intacta", !memcmp(manual, base, sizeof base), 1);
  confere("revisao intacta", revisao == catordem_revisao(), 1);
  manual[1] = manual[0];
  confere("rejeita indice repetido", catordem_projetar(linhas, manual, N, 1,
          "inst-1", &primeiro, saida), -1);
  catordem_esquecer();
}

int main(void) {
  char linha[400];

  projecaoDiaria();

  // Tres catalogos que este aparelho realmente tem, na ordem em que os addons
  // os declararam. "cinemeta_movie_top" e o que a conta NAO conhece: ele foi
  // instalado depois de a ordem ter sido gravada.
  static const char *LOCAIS[3] = {
    "xperience_movie_foryou", "cinemeta_movie_top", "cinemeta_series_trending"
  };

  printf("formato moderno (items[]):\n");
  // `order` fora de ordem no array de proposito: quem manda e o campo, nao a
  // posicao. E o `type` vem em MAIUSCULA, que o web normaliza.
  confere("resposta com ordem nova muda o estado", catordem_ler(
    "[{\"settings_json\":{\"items\":["
    "{\"addon_id\":\"cinemeta\",\"type\":\"SERIES\",\"catalog_id\":\"trending\",\"order\":1},"
    "{\"addon_id\":\"xperience\",\"type\":\"movie\",\"catalog_id\":\"foryou\",\"order\":0}"
    "]}}]"), 1);
  confere("duas chaves na ordem da conta", catordem_n(), 2);
  confereTexto("primeira", catordem_chave(0), "xperience_movie_foryou");
  confereTexto("segunda (type normalizado)", catordem_chave(1), "cinemeta_series_trending");

  printf("\nuniao, nao substituicao:\n");
  unir(LOCAIS, 3, linha, sizeof linha);
  confereTexto("remoto primeiro, local desconhecido no FIM", linha,
               "xperience_movie_foryou,cinemeta_series_trending,cinemeta_movie_top");

  printf("\nchave remota que nao existe local e ignorada:\n");
  {
    static const char *SO_UM[1] = { "cinemeta_series_trending" };
    unir(SO_UM, 1, linha, sizeof linha);
    confereTexto("nao inventa fileira que o aparelho nao tem", linha,
                 "cinemeta_series_trending");
  }

  printf("\n`enabled` ausente significa LIGADO:\n");
  catordem_esquecer();
  catordem_ler(
    "[{\"settings_json\":{\"items\":["
    "{\"addon_id\":\"cinemeta\",\"type\":\"movie\",\"catalog_id\":\"top\",\"order\":0},"
    "{\"addon_id\":\"xperience\",\"type\":\"movie\",\"catalog_id\":\"foryou\","
    "\"enabled\":false,\"order\":1}]}}]");
  confere("sem `enabled` fica visivel",
          catordem_oculta("cinemeta_movie_top", ""), 0);
  confere("`enabled:false` fica oculta",
          catordem_oculta("xperience_movie_foryou", ""), 1);

  printf("\ncolecao tem chave propria (collection_<id>):\n");
  catordem_esquecer();
  catordem_ler("[{\"settings_json\":{\"items\":["
               "{\"is_collection\":true,\"collection_id\":\"Awards\",\"order\":0},"
               "{\"is_collection\":true,\"order\":1}]}}]");
  confere("colecao sem id nao entra (nao tem identidade)", catordem_n(), 1);
  confereTexto("chave de colecao", catordem_chave(0), "collection_Awards");

  printf("\nformato legado (arrays de chaves soltas):\n");
  catordem_esquecer();
  // `home_catalog_order` e o SEGUNDO nome da lista: o primeiro nao esta aqui, e
  // o leitor tem de cair nele em vez de desistir. A chave de DESATIVAR e a
  // longa, com base e nome — a mesma que o web grava pela tela de ajustes.
  confere("blob legado e aceito", catordem_ler(
    "[{\"settings_json\":{"
    "\"home_catalog_order\":[\"cinemeta_series_trending\",\"xperience_movie_foryou\"],"
    "\"hidden_catalog_keys\":[\"https://x.tv/manifest.json_movie_foryou_For You\"]"
    "}}]"), 1);
  confere("duas chaves na ordem", catordem_n(), 2);
  unir(LOCAIS, 3, linha, sizeof linha);
  confereTexto("ordem legada aplicada, local novo no fim", linha,
               "cinemeta_series_trending,xperience_movie_foryou,cinemeta_movie_top");
  confere("oculta pela chave de DESATIVAR",
          catordem_oculta("xperience_movie_foryou",
                          "https://x.tv/manifest.json_movie_foryou_For You"), 1);
  confere("outra fileira segue visivel",
          catordem_oculta("cinemeta_movie_top", ""), 0);

  printf("\nresposta vazia NAO destroi a ordem local:\n");
  // O caso que apaga a home de alguem. Blob sem ordem nenhuma e "a pessoa nunca
  // configurou", nao "a pessoa apagou tudo".
  confere("blob sem ordem nao muda nada", catordem_ler("[{\"settings_json\":{}}]"), 0);
  confere("a ordem anterior continua de pe", catordem_n(), 2);
  confere("resposta vazia da RPC nao muda nada", catordem_ler("[]"), 0);
  confere("a ordem anterior continua de pe", catordem_n(), 2);
  unir(LOCAIS, 3, linha, sizeof linha);
  confereTexto("e continua sendo aplicada", linha,
               "cinemeta_series_trending,xperience_movie_foryou,cinemeta_movie_top");

  printf("\nmesma resposta duas vezes nao pede remontagem:\n");
  {
    static const char *BLOB =
      "[{\"settings_json\":{\"items\":["
      "{\"addon_id\":\"cinemeta\",\"type\":\"movie\",\"catalog_id\":\"top\",\"order\":0}]}}]";
    catordem_esquecer();
    confere("primeira leitura muda", catordem_ler(BLOB), 1);
    confere("segunda leitura nao muda", catordem_ler(BLOB), 0);
  }

  printf("\nbooleanos ausentes = \"mantem o local\":\n");
  catordem_esquecer();
  catordem_ler("[{\"settings_json\":{\"catalog_order_keys\":[\"a_movie_b\"]}}]");
  confere("hide_unreleased_content ausente", catordem_tem_ocultar_nao_lancados(), 0);
  confere("hide_catalog_underline ausente", catordem_tem_ocultar_sublinhado(), 0);
  catordem_esquecer();
  catordem_ler("[{\"settings_json\":{\"catalog_order_keys\":[\"a_movie_b\"],"
               "\"hide_unreleased_content\":true,\"hide_catalog_underline\":false}}]");
  confere("hide_unreleased_content presente", catordem_tem_ocultar_nao_lancados(), 1);
  confere("...e vale true",                   catordem_ocultar_nao_lancados(), 1);
  confere("hide_catalog_underline presente",  catordem_tem_ocultar_sublinhado(), 1);
  confere("...e vale false",                  catordem_ocultar_sublinhado(), 0);

  {
    char blob[100000];
    int pos = snprintf(blob, sizeof blob, "{\"items\":[");
    catordem_esquecer();
    for (int k = 0; k < 300; k++)
      pos += snprintf(blob + pos, sizeof blob - pos,
        "%s{\"addon_id\":\"a\",\"type\":\"movie\",\"catalog_id\":\"c%d\",\"order\":%d,\"enabled\":%s}",
        k ? "," : "", k, 299-k, k == 299 ? "false" : "true");
    snprintf(blob + pos, sizeof blob - pos, "]}");
    confere("large account accepted", catordem_ler(blob), 1);
    confere("all 300 catalogues retained", catordem_n(), 300);
    confereTexto("late item sorted first", catordem_chave(0), "a_movie_c299");
    confere("late disabled item hidden", catordem_oculta("a_movie_c299", ""), 1);
    confere("explicit empty items clears remote state", catordem_ler("{\"items\":[]}"), 1);
    confere("remote order cleared", catordem_n(), 0);
    confere("remote hidden state cleared", catordem_oculta("a_movie_c299", ""), 0);
    confere("repeated empty does not rebuild", catordem_ler("{\"items\":[]}"), 0);
  }

  {
    char curta[CATORD_CHAVE], ext[CATORD_CHAVE + 8], blob[600];
    memset(curta, 'a', CATORD_CHAVE - 1);
    curta[CATORD_CHAVE - 1] = 0;
    snprintf(ext, sizeof ext, "%sx", curta);
    snprintf(blob, sizeof blob, "{\"catalog_order_keys\":[\"%s\",\"%s\"]}", ext, curta);
    catordem_esquecer();
    confere("ordem legada com extensao truncada e aceita", catordem_ler(blob), 1);
    confere("prefixo curto depois da extensao continua deduplicado", catordem_n(), 1);
    confereTexto("a posicao guardada e o prefixo truncado", catordem_chave(0), curta);
  }

  printf("\nlogout esquece a ordem da conta anterior:\n");
  catordem_esquecer();
  confere("sem ordem depois de esquecer", catordem_tem_ordem(), 0);
  unir(LOCAIS, 3, linha, sizeof linha);
  confereTexto("volta a ordem local intacta", linha,
               "xperience_movie_foryou,cinemeta_movie_top,cinemeta_series_trending");

  printf("\nleitura concorrente com catordem_ler:\n");
  { pthread_t t; int k;
    const char *A = "[{\"settings_json\":{\"catalog_order_keys\":[\"aaa_movie_1\",\"aaa_movie_2\",\"aaa_movie_3\"]}}]";
    const char *B = "[{\"settings_json\":{\"catalog_order_keys\":[\"bbb_movie_1\",\"bbb_movie_2\"]}}]";
    // A migracao guarda varias chaves antes de usa-las. Duas publicacoes
    // reaproveitam a bancada original, mesmo sem depender do escalonador.
    catordem_ler(A);
    const char *primeira = catordem_chave(0);
    const char *segunda = catordem_chave(1);
    catordem_ler(B);
    catordem_ler("{\"catalog_order_keys\":[\"ccc_movie_1\",\"ccc_movie_2\"]}");
    confereTexto("primeira chave retida", primeira, "aaa_movie_1");
    confereTexto("segunda chave retida", segunda, "aaa_movie_2");
    catordem_ler(B);
    int corrompido = 0;
    rodando = 1;
    if (pthread_create(&t, NULL, leitor, &corrompido)) return 1;
    for (k = 0; k < 20000; k++) catordem_ler(k & 1 ? B : A);
    rodando = 0;
    if (pthread_join(t, NULL)) return 1;
    confere("nenhuma chave lida pela metade", corrompido, 0);
    confereTexto("outro leitor preserva a primeira chave", primeira, "aaa_movie_1");
  }

  printf("\n%s\n", falhas ? "FALHOU" : "PASSOU");
  return falhas ? 1 : 0;
}
