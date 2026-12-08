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

  /* Placa do logo permanece integralmente dentro da area limpa (2*raio + 1) modulos */
  const Qr *qs[2] = {&qQ, &qH};
  for (int i = 0; i < 2; i++) {
    float recuo = 22.0f * (1.0f - 0.70710678f);
    float rw = 351.6f;
    float simboloW = rw - 2.0f * recuo;
    int raio = qr_marca_raio(qs[i]->lado);
    float pxMod = simboloW / (float)(qs[i]->lado + 8);
    float clearedW = (float)(2 * raio + 1) * pxMod;
    float placa = 96.0f * (rw / 380.0f);
    if (placa > clearedW - 1.5f) placa = clearedW - 1.5f;
    assert(placa > 0.0f && placa <= clearedW - 1.49f);
  }

  puts("fluxo00_parear_d64: ok");
  return 0;
}
