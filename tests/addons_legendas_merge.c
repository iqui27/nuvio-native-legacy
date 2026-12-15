// Segunda busca real com extras: preserva as reservas e a identidade escolhida.
#define main addons_legendas_main
#include "addons_legendas.c"
#undef main
#include "../src/legauto.h"
#include "../src/legsync.h"
void teste_merge_escolher(const Legenda *l);
int teste_merge_selecionada(const Legenda *l, int indice);

static void extras(const char *resposta) {
  responses[0] = resposta;
  addons_legendas_fonte("tt123", "movie", "Movie.mkv", 1000000, "0123456789abcdef", "", 0);
  pthread_join(fioLeg, NULL);
  fioLegCriado = 0;
  legExt.arquivo[0] = 0; // proxima chamada usa o mesmo filme com outro arquivo
}

// #1096: os ids E as URLs mudam quando o addon recebe o arquivo.
static void respostaSync(char *json, const char *tipo, int n) {
  strcpy(json, "{\"subtitles\":[");
  for (int i = 0; i < n; i++) {
    char item[240];
    snprintf(item, sizeof item, "%s{\"id\":\"%s%d\",\"lang\":\"pob\",\"url\":\"https://fixture.invalid/%s%d.srt\"}",
             i ? "," : "", tipo, i, tipo, i);
    strcat(json, item);
  }
  strcat(json, "]}");
}

static void informarFonte(void) {
  antesDaResposta = NULL;
  responses[0] = responses[1];
  addons_legendas_fonte("tt123", "movie", "Movie.mkv", 1000000, "0123456789abcdef", "", 0);
}

static void esgotarPrazo(void) {
  prazo_auto_avancar(29999);
  assert(!prazo_auto_selecionou() && addons_n_legendas() == 7);
  prazo_auto_avancar(30001);
  assert(teste_merge_selecionada(&legs[0], 0));
}

static void subtitleSync(void) {
  char genericas[2000], especificas[2000];
  respostaSync(genericas, "sem", 7);
  respostaSync(especificas, "com", 6);
  ling_local_legenda("pt-br");
  responses[0] = genericas;
  run(1, "tt123", "movie");
  assert(nLegs == 7 && !strstr(ultimaUrl[0], "videoSize="));
  extras(especificas);
  assert(strstr(ultimaUrl[0], "videoHash=0123456789abcdef&videoSize=1000000&filename=Movie.mkv"));
  prazo_auto_iniciar();
  prazo_auto_avancar(842);
  assert(prazo_auto_selecionou());
  assert(!strcmp(legs[0].id, "com0") && teste_merge_selecionada(&legs[0], 0));
  assert(nLegs == 13);
  for (int i = 0; i < 6; i++) assert(!strncmp(legs[i].id, "com", 3));
  // Melhor nome de release nao promove a reserva. Outro addon e recusa
  // pelo AutoSync continuam independentes.
  Legenda par[] = {legs[6], legs[0]};
  strcpy(par[0].arquivo, "Movie.1080p.WEB-DL");
  uint64_t recusada = legsync_hash_url(par[1].url);
  assert(legauto_escolher(par, 2, "pt", par[0].arquivo, NULL, 0, 0) == 1);
  assert(legauto_escolher(par, 2, "pt", NULL, NULL, 0, legsync_hash_url(par[0].url)) == 1);
  assert(legauto_escolher(par, 2, "pt", par[0].arquivo, &recusada, 1, 0) == 0);
  par[0].addonIndice++;
  assert(legauto_escolher(par, 2, "pt", par[0].arquivo, NULL, 0, 0) == 0);

  // O seletor roda enquanto o pedido ainda esta em voo (relogio virtual).
  memset(&legExt, 0, sizeof legExt);
  responses[0] = genericas;
  run(1, "tt123", "movie");
  prazo_auto_iniciar();
  agoraTeste = 0; prazoCenario = 1;
  extras(especificas);
  prazoCenario = 0;
  prazo_auto_avancar(agoraTeste + 500);
  assert(teste_merge_selecionada(&legs[0], 0) && !strcmp(legs[0].id, "com0"));

  // Sem resposta no prazo, a lista anterior continua utilizavel.
  memset(&legExt, 0, sizeof legExt);
  responses[0] = genericas;
  run(1, "tt123", "movie");
  prazo_auto_iniciar();
  antesDaResposta = esgotarPrazo;
  extras(NULL);
  assert(teste_merge_selecionada(&legs[0], 0) && !strcmp(legs[0].id, "sem0"));

  // A fonte chega antes de terminar a primeira consulta. A resposta
  // generica atrasada e descartada pela geracao, mesmo com o fio vivo.
  memset(&legExt, 0, sizeof legExt);
  legSubstituirLista(NULL, 0);
  responses[0] = genericas;
  responses[1] = especificas;
  antesDaResposta = informarFonte;
  int antes = requests;
  run(1, "tt123", "movie");
  assert(requests == antes + 2 && nLegs == 6 && legs[0].comExtras && !strcmp(legs[0].id, "com0"));
  assert(strstr(ultimaUrl[0], "filename=Movie.mkv"));
  puts("PASS: #1096 Subtitle Sync: 7 sem extras, 6 com extras; escolha antes e depois da resposta");
}

int main(void) {
  subtitleSync();
  char boas[3000] = "{\"subtitles\":[";
  for (int i = 0; i < 8; i++) {
    char item[240];
    snprintf(item, sizeof item, "%s{\"id\":\"sub%d\",\"lang\":\"eng\",\"url\":\"https://fixture.invalid/%d.srt\"}", i ? "," : "", i, i);
    strcat(boas, item);
  }
  strcat(boas, "]}");
  ling_local_legenda("*"); responses[0] = boas;
  memset(&legExt, 0, sizeof legExt); run(1, "tt123", "movie");
  assert(nLegs == 8);
  int escolhida = 4;
  Legenda selecionada = legs[escolhida];
  uint64_t versao = addons_legendas_versao();
  teste_merge_escolher(&selecionada);
  assert(teste_merge_selecionada(&selecionada, escolhida));
  extras("{\"subtitles\":[{\"id\":\"error.[❌] OpenSubtitles V3+\",\"lang\":\"[❌] OpenSubtitles V3+ - 500 - Internal Server Error\",\"url\":\"https://fixture.invalid/error.srt\"}]}");
  assert(nLegs == 8 && !memcmp(&legs[escolhida], &selecionada, sizeof selecionada));
  assert(addons_legendas_versao() == versao);
  extras("{\"subtitles\":[{\"id\":\"sub0\",\"lang\":\"eng\",\"url\":\"https://fixture.invalid/0.srt\"},{\"id\":\"new1\",\"lang\":\"eng\",\"url\":\"https://fixture.invalid/8.srt\"},{\"id\":\"new2\",\"lang\":\"eng\",\"url\":\"https://fixture.invalid/9.srt\"}]}");
  escolhida += 2; // as duas novas vieram antes; a ativa acompanha sua URL
  assert(nLegs == 10 && !memcmp(&legs[escolhida], &selecionada, sizeof selecionada));
  assert(teste_merge_selecionada(&selecionada, escolhida));
  assert(addons_legendas_versao() != versao);
  versao = addons_legendas_versao();
  // Mesmo id+addon com URL diferente e mesma URL com id diferente nao duplicam.
  extras("{\"subtitles\":[{\"id\":\"sub0\",\"lang\":\"eng\",\"url\":\"https://fixture.invalid/changed.srt\"},{\"id\":\"other\",\"lang\":\"eng\",\"url\":\"https://fixture.invalid/9.srt\"}]}");
  assert(nLegs == 10 && !memcmp(&legs[escolhida], &selecionada, sizeof selecionada));
  assert(strstr(legs[0].url, "changed.srt") && !strcmp(legs[1].id, "other"));
  assert(addons_legendas_versao() != versao);
  versao = addons_legendas_versao();
  extras(responses[0]);
  assert(addons_legendas_versao() == versao);
  extras("{\"subtitles\":[]}"); assert(nLegs == 10);
  extras(NULL); assert(nLegs == 10);
  assert(!memcmp(&legs[escolhida], &selecionada, sizeof selecionada));
  // Erro sem URL tambem e avisado, nunca contado como legenda.
  extras("{\"subtitles\":[{\"id\":\"error.upstream\",\"lang\":\"upstream failed\"}]}");
  assert(nLegs == 10);
  assert(teste_merge_selecionada(&selecionada, escolhida));
  // Busca inicial tambem deduplica.
  legManter = 0;
  responses[0] = "{\"subtitles\":[{\"id\":\"a\",\"lang\":\"eng\",\"url\":\"https://fixture.invalid/a.srt\"},{\"id\":\"a\",\"lang\":\"eng\",\"url\":\"https://fixture.invalid/b.srt\"}]}";
  run(1, "tt123", "movie"); assert(nLegs == 1);
  puts("PASS: 8 preserved after error; 10 after merge; duplicates, empty, failure and selected identity preserved");
  return 0;
}
