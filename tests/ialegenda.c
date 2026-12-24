// IALEGENDA — regressao com API simulada: nenhum byte sai para rede real.
// Cobre consentimento, validacao estrita de ids, geracao/cancelamento e
// independencia do play (quem pede nunca bloqueia).
#include "../src/ialegenda.c"
#include <assert.h>
#include <unistd.h>

// ---- poster simulado: respostas programadas, registro do que foi enviado --
static char respProgramada[8192];
static int  httpProgramado = 200;
static int  chamadas;
static char ultimoCorpo[8192];
static char ultimaUrl[512];
static int  atrasoMs;

static char *posterFalso(const char *url, int segundos, const char *const *cab,
                         const char *corpo, int *http) {
  (void)segundos; (void)cab;
  chamadas++;
  snprintf(ultimaUrl, sizeof ultimaUrl, "%s", url);
  snprintf(ultimoCorpo, sizeof ultimoCorpo, "%s", corpo ? corpo : "");
  if (atrasoMs) usleep(atrasoMs * 1000);
  *http = httpProgramado;
  if (!respProgramada[0]) return NULL;
  return strdup(respProgramada);
}

static void zerar(void) {
  respProgramada[0] = 0; httpProgramado = 200; chamadas = 0;
  ultimoCorpo[0] = 0; ultimaUrl[0] = 0; atrasoMs = 0;
  ialegenda_desempate_cancelar();
  ialegenda_traducao_cancelar();
}

// Espera o estado sair de PENDENTE, sem nunca simular o play bloqueando:
// quem chama faz outra coisa e so consulta. Aqui o teste espera no maximo 2s.
static int esperarDesempate(void) {
  for (int i = 0; i < 200; i++) {
    int e = ialegenda_desempate_estado(NULL);
    if (e != IALEG_PENDENTE) return e;
    usleep(10000);
  }
  return -1;
}
static int esperarTraducao(void) {
  for (int i = 0; i < 200; i++) {
    int e = ialegenda_traducao_estado(NULL);
    if (e != IALEG_PENDENTE) return e;
    usleep(10000);
  }
  return -1;
}

int main(void) {
  ialegenda_definir_poster(posterFalso);
  ialegenda_definir_url("https://worker.teste.invalid");
  ialegenda_definir_sem_auth(1);
  ialegenda_definir_ativo(1);

  // ---- desempate: ordem valida aplicada ----------------------------------
  zerar();
  {
    IaLegCandidata c[3] = {
      { .id = "c1", .idioma = "por", .rotulo = "Release.1080p.WEB-DL", .sdh = 0, .comExtras = 1 },
      { .id = "c2", .idioma = "por", .rotulo = "outro release", .sdh = 1, .comExtras = 0 },
      { .id = "c3", .idioma = "eng", .rotulo = "", .sdh = 0, .comExtras = 0 },
    };
    snprintf(respProgramada, sizeof respProgramada,
             "{\"ordem\":[\"c1\",\"c3\",\"c2\"],\"confianca\":0.8,\"motivos\":{\"c1\":\"edicao exata\"}}");
    assert(ialegenda_desempate_pedir("lote1", "por", c, 3) == 1);
    assert(ialegenda_desempate_estado(NULL) == IALEG_PENDENTE);
    assert(esperarDesempate() == IALEG_PRONTO);
    assert(strstr(ultimaUrl, "/v1/ia/legenda") != NULL);
    assert(strstr(ultimoCorpo, "\"conjunto\":\"lote1\"") != NULL);
    assert(strstr(ultimoCorpo, "http") == NULL);   // rotulo nunca vaza link
    unsigned gen;
    ialegenda_desempate_estado(&gen);
    char ids[4][24];
    assert(ialegenda_desempate_resultado(gen, ids, 4) == 3);
    assert(!strcmp(ids[0], "c1") && !strcmp(ids[1], "c3") && !strcmp(ids[2], "c2"));
    // geracao errada nao le nada
    assert(ialegenda_desempate_resultado(gen + 1, ids, 4) == 0);
    printf("PASS: desempate aplica ordem valida\n");
  }

  // ---- desempate: id desconhecido rejeita a resposta inteira -------------
  zerar();
  {
    IaLegCandidata c[2] = {
      { .id = "c1", .idioma = "por", .rotulo = "", .sdh = 0, .comExtras = 0 },
      { .id = "c2", .idioma = "por", .rotulo = "", .sdh = 0, .comExtras = 0 },
    };
    snprintf(respProgramada, sizeof respProgramada, "{\"ordem\":[\"c1\",\"intruso\"]}");
    assert(ialegenda_desempate_pedir("lote2", "por", c, 2) == 1);
    assert(esperarDesempate() == IALEG_FALHOU);
    printf("PASS: id desconhecido rejeita resposta inteira\n");
  }

  // ---- desempate: id duplicado rejeita -----------------------------------
  zerar();
  {
    IaLegCandidata c[2] = {
      { .id = "c1", .idioma = "por", .rotulo = "", .sdh = 0, .comExtras = 0 },
      { .id = "c2", .idioma = "por", .rotulo = "", .sdh = 0, .comExtras = 0 },
    };
    snprintf(respProgramada, sizeof respProgramada, "{\"ordem\":[\"c1\",\"c1\"]}");
    assert(ialegenda_desempate_pedir("lote3", "por", c, 2) == 1);
    assert(esperarDesempate() == IALEG_FALHOU);
    printf("PASS: id duplicado rejeitado\n");
  }

  // ---- desempate: cancelamento invalida resposta atrasada -----------------
  zerar();
  {
    IaLegCandidata c[1] = {{ .id = "c1", .idioma = "por", .rotulo = "", .sdh = 0, .comExtras = 0 }};
    snprintf(respProgramada, sizeof respProgramada, "{\"ordem\":[\"c1\"]}");
    atrasoMs = 150;
    assert(ialegenda_desempate_pedir("lote4", "por", c, 1) == 1);
    ialegenda_desempate_cancelar();   // escolha manual a caminho: cancela
    usleep(300000);                   // a resposta chega mesmo assim
    assert(ialegenda_desempate_estado(NULL) == IALEG_DESOCUPADO);
    char ids[1][24];
    unsigned gen;
    ialegenda_desempate_estado(&gen);
    assert(ialegenda_desempate_resultado(gen, ids, 1) == 0);
    printf("PASS: resposta atrasada pos-cancelamento descartada\n");
  }

  // ---- desempate: falha de transporte nao trava nada ----------------------
  zerar();
  {
    IaLegCandidata c[1] = {{ .id = "c1", .idioma = "por", .rotulo = "", .sdh = 0, .comExtras = 0 }};
    httpProgramado = 500;
    snprintf(respProgramada, sizeof respProgramada, "{\"erro\":\"x\"}");
    assert(ialegenda_desempate_pedir("lote5", "por", c, 1) == 1);
    assert(esperarDesempate() == IALEG_FALHOU);
    printf("PASS: falha da API vira FALHOU sem travar\n");
  }

  // ---- traducao: SEM consentimento nada e enviado -------------------------
  zerar();
  {
    IaLegFala f[1] = {{ .id = "b1", .texto = "Hello" }};
    assert(ialegenda_consentimento() == 0);   // nasce desligado
    assert(ialegenda_traducao_pedir("j1", f, 1) == 0);
    assert(chamadas == 0);                    // nenhum byte saiu
    printf("PASS: sem consentimento nada sai do aparelho\n");
  }

  // ---- traducao: com consentimento, janela traduzida ----------------------
  zerar();
  {
    ialegenda_definir_consentimento(1);
    IaLegFala f[2] = {
      { .id = "b1", .texto = "Hello, how are you?" },
      { .id = "b2", .texto = "[i]I never said that.[/i]" },
    };
    snprintf(respProgramada, sizeof respProgramada,
             "{\"falas\":{\"b1\":\"Olá, como vai?\",\"b2\":\"[i]Eu nunca disse isso.[/i]\"},\"conjunto\":\"j2\",\"cache\":0}");
    assert(ialegenda_traducao_pedir("j2", f, 2) == 1);
    assert(esperarTraducao() == IALEG_PRONTO);
    assert(strstr(ultimaUrl, "/v1/ia/traduzir") != NULL);
    assert(strstr(ultimoCorpo, "\"idioma_origem\":\"en\"") != NULL);
    assert(strstr(ultimoCorpo, "\"idioma_alvo\":\"pt-BR\"") != NULL);
    assert(strstr(ultimoCorpo, "inicio") == NULL);   // tempos nunca saem
    unsigned gen;
    ialegenda_traducao_estado(&gen);
    char dst[768];
    assert(ialegenda_traducao_texto(gen, "b1", dst, sizeof dst) == 1);
    assert(!strcmp(dst, "Olá, como vai?"));
    assert(ialegenda_traducao_texto(gen, "b2", dst, sizeof dst) == 1);
    assert(strstr(dst, "[i]") != NULL);   // marcador preservado
    printf("PASS: traducao com consentimento chega por id\n");
  }

  // ---- traducao: resposta incompleta nao se aplica -------------------------
  zerar();
  {
    ialegenda_definir_consentimento(1);
    IaLegFala f[2] = {
      { .id = "b1", .texto = "one" },
      { .id = "b2", .texto = "two" },
    };
    snprintf(respProgramada, sizeof respProgramada, "{\"falas\":{\"b1\":\"um\"}}");
    assert(ialegenda_traducao_pedir("j3", f, 2) == 1);
    assert(esperarTraducao() == IALEG_FALHOU);
    unsigned gen;
    ialegenda_traducao_estado(&gen);
    char dst[64];
    assert(ialegenda_traducao_texto(gen, "b1", dst, sizeof dst) == 0);
    printf("PASS: traducao incompleta rejeitada (original na hora certa)\n");
  }

  // ---- traducao: salto no video cancela a janela em voo --------------------
  zerar();
  {
    ialegenda_definir_consentimento(1);
    IaLegFala f[1] = {{ .id = "b1", .texto = "Hello" }};
    snprintf(respProgramada, sizeof respProgramada, "{\"falas\":{\"b1\":\"Olá\"}}");
    atrasoMs = 150;
    assert(ialegenda_traducao_pedir("j4", f, 1) == 1);
    ialegenda_traducao_cancelar();   // salto/troca de episodio
    usleep(300000);
    assert(ialegenda_traducao_estado(NULL) == IALEG_DESOCUPADO);
    unsigned gen;
    ialegenda_traducao_estado(&gen);
    char dst[64];
    assert(ialegenda_traducao_texto(gen, "b1", dst, sizeof dst) == 0);
    printf("PASS: salto cancela janela a caminho\n");
  }

  printf("ialegenda: ok\n");
  return 0;
}
