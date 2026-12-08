#include "parear.h"
#include "qr.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  char codigo[16], pagina[200], legivel[16];
  int validade;
  Qr qL, qQ, qH;
  const char *url = "https://nuvio.app/tv?code=0123456789abcdef0123456789abcdef";

  /* Retrocompatibilidade com /v1/parear atual (6 digitos, 10 min) */
  assert(parear_ler_resposta(200, "{\"codigo\":\"482510\",\"pagina\":\"https://nuvio.tv/c\",\"validade\":600}",
                             codigo, sizeof codigo, pagina, sizeof pagina, &validade));
  parear_formatar(codigo, legivel, sizeof legivel);
  assert(!strcmp(legivel, "482 510") && validade == 600 && !parear_codigo_d64(codigo));

  /* Contrato D64 (XXXX-NNNN, TTL <= 5 min, nuvio.app/tv) */
  assert(parear_ler_resposta(200, "{\"codigo\":\"KQTR-4817\",\"pagina\":\"https://nuvio.app/tv\",\"validade\":300}",
                             codigo, sizeof codigo, pagina, sizeof pagina, &validade));
  parear_formatar(codigo, legivel, sizeof legivel);
  assert(!strcmp(legivel, "KQTR-4817") && validade == 300 && parear_codigo_d64(codigo));
  assert(!parear_ler_resposta(200, "{\"codigo\":\"KQTR-4817\",\"pagina\":\"https://nuvio.app/tv\",\"validade\":600}",
                              codigo, sizeof codigo, pagina, sizeof pagina, &validade));
  assert(!parear_codigo_valido("KQTR-48I7"));
  assert(!parear_codigo_valido("KQ-4817"));
  assert(!parear_codigo_d64("123456"));

  /* D64 espera renovacao explicita (nao auto-renova ao vencer) */
  ParearCtl ctl;
  parear_ctl_zerar(&ctl);
  assert(parear_ctl_quer_pedir(&ctl, 1000, 0) == 1);
  parear_ctl_resposta(&ctl, ctl.geracao, 1, "KQTR-4817", 300, 200, 1000);
  assert(parear_ctl_quer_pedir(&ctl, 1305, 0) == 0);
  assert(parear_ctl_renovar(&ctl, 1305) == 1);
  assert(parear_ctl_quer_pedir(&ctl, 1305, 0) == 1);

  /* QR niveis L, Q e H (versao <= 6 para URL de login com logo no centro) */
  assert(qr_gerar_nivel(&qL, url, QR_L) && qL.lado >= 29 && qL.lado <= 41);
  assert(qr_gerar_nivel(&qQ, url, QR_Q) && qQ.lado >= 29 && qQ.lado <= 41);
  assert(qr_gerar_nivel(&qH, url, QR_H) && qH.lado >= 29 && qH.lado <= 41);
  assert(qQ.lado >= qL.lado && qH.lado >= qQ.lado);

  puts("fluxo00_parear_d64: ok");
  return 0;
}
