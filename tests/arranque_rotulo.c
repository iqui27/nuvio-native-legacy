// O `quando` do relato de /v1/registro/arranque (#1428). Ver o .sh.
//
// arranque.c manda o relato por essa rota em dois casos: a sessao anterior
// morreu antes do primeiro quadro, ou deixou um relato de queda (o tratador
// espelha em /tmp a sessao INTEIRA). Os dois saiam como "arranque queda", e a
// triagem contava queda no meio do uso como falha de arranque.
#define NV_WEBOS 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "rede.h"

#define NV_VERSAO "0.0.0-teste"
#define NV_REC_URL "http://teste.invalid"

// Stubs do que arranque.c usa de queda.c, ajustes.c e avisos.c.
static int haQueda;
void queda_armar(const char *a) { (void)a; }
void queda_espelho(const char *a) { (void)a; }
int queda_relatar_em(const char *a, FILE *saida) {
  (void)a;
  if (!haQueda) return 0;
  fputs("[queda] a sessao anterior morreu com sinal 11 (codigo 1)\n", saida);
  return 1;
}
void avisos_tv_linha(char *linha, size_t cap, char *modelo, size_t capModelo) {
  snprintf(linha, cap, "[tv] modelo=TESTE"); snprintf(modelo, capModelo, "TESTE");
}
int ajustes_envio_auto(void) { return 1; }
int queda_podar_cores(const char *d, FILE *l) { (void)d; (void)l; return 0; }

static void jsonEsc(char *dst, size_t tam, const char *s) {
  size_t j = 0;
  for (; *s && j + 2 < tam; s++) {
    if (*s == '\n') { dst[j++] = '\\'; dst[j++] = 'n'; }
    else dst[j++] = *s;
  }
  dst[j] = 0;
}
static char corpoEnviado[32768];
char *rede_postar_st(const char *url, int segundos, const char *const *cabecalhos,
                     const char *corpo, int *status) {
  (void)url; (void)segundos; (void)cabecalhos;
  snprintf(corpoEnviado, sizeof corpoEnviado, "%s", corpo);
  *status = 200;
  return NULL;
}

#include "arranque_envio_extraido.inc"   // avisos_enviar_arranque, tirada de avisos.c
#include "../src/arranque.c"

static int falhas;

// Uma abertura: `etapa` e o rastro que a sessao anterior deixou (NULL = nenhum),
// `queda` diz se ela deixou relato de sinal, `pendente` e o que nao tinha saido.
// `espera` e o `quando` enviado; NULL = nada enviado.
static void caso(const char *nome, const char *etapa, int queda, const char *pendente, const char *espera) {
  char alvo[64];
  FILE *f;
  int fdOut = dup(1), ok;
  unlink(ARQ_ANTES); unlink(ARQ_PEND);
  if (etapa) { f = fopen(ARQ_ANTES, "w"); fputs(etapa, f); fclose(f); }
  if (pendente) { f = fopen(ARQ_PEND, "w"); fputs(pendente, f); fclose(f); }
  haQueda = queda;
  corpoEnviado[0] = 0;
  fflush(stdout);
  if (!freopen("/dev/null", "w", stdout)) exit(2);
  arranque_relatar();
  arranque_enviar();
  fflush(stdout);
  dup2(fdOut, 1); close(fdOut);
  if (espera) {
    snprintf(alvo, sizeof alvo, "\"quando\":\"%s\"", espera);
    ok = strstr(corpoEnviado, alvo) != NULL;
  } else ok = !corpoEnviado[0];
  if (!ok) falhas++;
  printf("%s: %s (esperado %s, enviado %.140s)\n", ok ? "ok" : "FALHOU", nome,
         espera ? espera : "nada", corpoEnviado[0] ? corpoEnviado : "nada");
}

int main(void) {
  caso("morreu antes do primeiro quadro", "app_iniciar t=1\n", 0, NULL, "arranque queda");
  caso("sinal antes do primeiro quadro", "gfx_iniciar t=1\n", 1, NULL, "arranque queda");
  caso("sinal com o app ja na tela", "quadro-1 t=1\n", 1, NULL, "queda");
  caso("sinal sem rastro de etapa", NULL, 1, NULL, "arranque queda");
  caso("pendente de arranque junto de queda em uso", "quadro-1 t=1\n", 1,
       "[tv] modelo=TESTE\n[arranque] ultima etapa: SDL_Init t=1\n", "arranque queda");
  caso("pendente de queda em uso junto de outra", "quadro-1 t=2\n", 1,
       "[tv] modelo=TESTE\n[arranque] ultima etapa: quadro-1 t=1\n", "queda");
  caso("sessao anterior normal", "quadro-1 t=1\n", 0, NULL, NULL);
  unlink(ARQ_PEND); unlink(ARQ_ANTES); unlink(ARQ_ETAPA);
  printf(falhas ? "arranque_rotulo: %d falha(s)\n" : "arranque_rotulo: ok\n", falhas);
  return falhas ? 1 : 0;
}
