#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "dados.h"
#include "dvr.h"
#include "edremoto.h"
#include "proxyts.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
// Sem rede.c: nem certificados do pacote, nem a rede da casa.
const char *rede_ca_arquivo(void) { return ""; }
const char *rede_proxy_de(const char *url, char *buf, size_t n) { (void)url; if (n) buf[0] = 0; return buf; }

const char *i18n(const char *s) { return s; }
int ajustes_dvr_smb_ativo(void) { return 0; }
int guia_m3u_canal(const char *id, char *url, size_t nu, char *ua, size_t nua, char *ref, size_t nr) {
  (void)id; (void)url; (void)nu; (void)ua; (void)nua; (void)ref; (void)nr; return 0;
}
int xtream_url(const char *id, char *url, unsigned n) {
  (void)id; (void)url; (void)n; return 0;
}
void guia_reordenar(void) {}
// Sem pendrive: dvr.c so precisa que estas existam.
void proxyts_dvr_reserva(int slot, const char *arquivo) { (void)slot; (void)arquivo; }
int proxyts_dvr_parte(int slot, int i, char *out, size_t n, unsigned long long *bytes) {
  (void)slot; (void)i; (void)out; (void)n; (void)bytes; return 0;
}
int p2pmotor_usb_volume(char *out, size_t n) { (void)out; (void)n; return 0; }
int usbsonda_estado_timeshift(const char *mounts, const char *pasta, char *motivo, size_t nmot, int *livreMb) {
  (void)mounts; (void)pasta; (void)motivo; (void)nmot; (void)livreMb; return 0;
}
int proxyts_dvr_iniciar_arquivo(const char *u, const char *c, const char *a, int d) { (void)u; (void)c; (void)a; (void)d; return -1; }
int proxyts_dvr_iniciar(const char *url, const char *cabs, const char *arquivoSaida, long long fimEpoch) {
  (void)url; (void)cabs; (void)arquivoSaida; (void)fimEpoch; return 0;
}
int proxyts_dvr_ativo(int slot) { (void)slot; return 0; }
int proxyts_dvr_estado(int slot, ProxytsDvrEstado *out) {
  (void)slot; if (out) memset(out, 0, sizeof *out); return 0;
}
void proxyts_dvr_parar(int slot) { (void)slot; }

static time_t agoraFixo(void) { return 1700000000; }

#ifdef NV_TESTE_WRAP_ABORT
static int disparou;
static void dispararAborto(void) {
  if (!disparou++) _exit(42);
}
// Linux cobre as chamadas com --wrap. macOS nao tem --wrap no ld64; la o
// shell compila copias dos fontes trocando os dois nomes por nvtest_*.
size_t nvtest_fwrite(const void *p, size_t z, size_t n, FILE *f) {
  (void)p; (void)z; (void)n; (void)f;
  dispararAborto();
  return 0;
}
int nvtest_fprintf(FILE *f, const char *fmt, ...) {
  (void)f; (void)fmt;
  dispararAborto();
  return 0;
}
size_t __wrap_fwrite(const void *p, size_t z, size_t n, FILE *f) {
  (void)p; (void)z; (void)n; (void)f;
  dispararAborto();
  return 0;
}
int __wrap_fprintf(FILE *f, const char *fmt, ...) {
  (void)f; (void)fmt;
  dispararAborto();
  return 0;
}
#endif

static void aplicarEdicao(const char *codigo, const char *id, const char *nome) {
  char lote[512];
  snprintf(lote, sizeof lote,
           "{\"codigo\":\"%s\",\"edicoes\":[{\"id\":\"%s\",\"nome\":\"%s\"}]}",
           codigo, id, nome);
  assert(edremoto_aplicar_lote(lote, 1) == 1);
}

int main(int argc, char **argv) {
  assert(argc >= 2);
  dados_iniciar(NULL);

  if (!strcmp(argv[1], "seed")) {
    char codigo[32];
    time_t expira;
    FILE *out;
    assert(argc == 3);
    edremoto_reiniciar_estado();
    edremoto_definir_agora(agoraFixo);
    assert(edremoto_gerar_codigo(codigo, sizeof codigo, &expira) == 1);
    aplicarEdicao(codigo, "ed-seed", "Canal Original");
    out = fopen(argv[2], "w");
    assert(out && fprintf(out, "%s\n", codigo) > 0 && fclose(out) == 0);

    dvr_reiniciar_estado();
    dvr_definir_agora(agoraFixo);
    assert(dvr_agendar("canal-seed", "Canal Seed", "Programa Original",
                       agoraFixo() + 600, agoraFixo() + 1800, 2) == 1);
    {
      char caminho[600];
      FILE *grav;
      assert(dados_caminho(caminho, sizeof caminho, "dvr-gravacoes.txt") != NULL);
      grav = fopen(caminho, "w");
      assert(grav && fputs("grav-seed\tcanal-seed\tCanal Seed\tPrograma Gravado\t/tmp/grav-seed.ts\t\t1700000600\t1700001800\t12345\t2\t0\t0\ngrav-outro\tcanal-seed\tCanal Seed\tOutro Programa\t/tmp/grav-outro.ts\t\t1700000600\t1700001800\t12345\t2\t0\t0\n", grav) >= 0 && fclose(grav) == 0);
    }
    return 0;
  }

  if (!strcmp(argv[1], "crash-ed")) {
    char codigo[32] = "";
    FILE *in;
    assert(argc == 3);
    in = fopen(argv[2], "r");
    assert(in && fscanf(in, "%31s", codigo) == 1 && fclose(in) == 0);
    edremoto_reiniciar_estado();
    edremoto_definir_agora(agoraFixo);
    aplicarEdicao(codigo, "ed-seed", "Canal Alterado");
    return 0;
  }

  if (!strcmp(argv[1], "crash-dvr")) {
    dvr_reiniciar_estado();
    dvr_definir_agora(agoraFixo);
    assert(dvr_agendar("canal-novo", "Canal Novo", "Programa Novo",
                       agoraFixo() + 2400, agoraFixo() + 3600, 2) == 1);
    return 0;
  }

  if (!strcmp(argv[1], "crash-dvr-grav")) {
    dvr_reiniciar_estado();
    dvr_definir_agora(agoraFixo);
    assert(dvr_apagar_gravacao("grav-seed") == 1);
    return 0;
  }

  return 2;
}
