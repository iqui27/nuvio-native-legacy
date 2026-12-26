// O TMDB entrega os titulos e a busca de pessoas falha: o termo tem de sair de
// "pendente", e digita-lo de novo tem de pedir outra vez. Sem rede.
#include "spotpessoa.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

const char *desc_chave_tmdb(void) { return "x"; }
const char *desc_tmdb_idioma(void) { return "pt-BR"; }
char *rede_baixar(const char *url, int s) { (void)url; (void)s; return NULL; }

static int semPessoas = 1, semTitulos, falhas;
static void check(int ok, const char *m) { printf("%s %s\n", ok ? "PASS" : "FAIL", m); falhas += !ok; }
static char *baixar(const char *url) {
  if (strstr(url, "/search/person"))
    return semPessoas ? NULL : strdup("{\"results\":[{\"id\":7,\"name\":\"Rebecca Ferguson\",\"popularity\":20.0,\"profile_path\":\"/r.jpg\","
                                      "\"known_for\":[{\"id\":9,\"media_type\":\"tv\",\"name\":\"Silo\"}]}]}");
  if (semTitulos) return NULL;
  return strdup(strstr(url, "/search/tv") ? "{\"results\":[{\"id\":9,\"name\":\"Silo\",\"first_air_date\":\"2023-05-05\",\"vote_count\":3018}]}"
                                          : "{\"results\":[]}");
}
// Digita e espera a pausa; o fio de rede tem 2 s para responder.
static void digitar(const char *termo) {
  static unsigned agora = 1000;
  const int antes = spotpessoa_disparos();
  spotpessoa_pedir(termo, agora += 1000);
  for (int i = 0; i < 400; i++) {
    spotpessoa_atualizar(agora += SPP_ESPERA_MS);
    if (i > 20 && spotpessoa_n(termo) != -1) break;
    if (i > 100 && spotpessoa_disparos() == antes) break;
    usleep(5000);
  }
}
int main(void) {
  int antes;
  spotpessoa_teste(baixar);

  digitar("silo");
  check(spottitulo_n("silo") == 1, "os titulos valem mesmo sem as pessoas");
  check(spotpessoa_n("silo") == SPP_FALHOU && !spotpessoa_vem("silo"), "pessoas falharam: o termo nao fica pendente");
  antes = spotpessoa_disparos();
  for (unsigned t = 0; t < 20; t++) { spotpessoa_atualizar(9000000u + t * 1000u); usleep(1000); }
  check(spotpessoa_disparos() == antes, "a falha nao vira pedido em laco");

  semPessoas = 0;
  digitar("sil"); digitar("silo");
  check(spotpessoa_disparos() == antes + 2 && spotpessoa_n("silo") == 1, "digitar o termo de novo pede outra vez");
  antes = spotpessoa_disparos();
  digitar("sil"); digitar("silo");
  check(spotpessoa_disparos() == antes, "resposta inteira continua valendo do cache");

  semPessoas = semTitulos = 1;
  digitar("duna");
  check(spotpessoa_n("duna") == SPP_FALHOU && spottitulo_n("duna") == -1, "sem rede nenhuma: falhou");
  return falhas != 0;
}
