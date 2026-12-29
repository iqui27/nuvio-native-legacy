#include "dados.h"
#include "dvr.h"
#include "proxyts.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

static void gravarArquivo(const char *nome, const void *bytes, size_t n) {
  char caminho[600];
  FILE *f;
  assert(dados_caminho(caminho, sizeof caminho, nome) != NULL);
  f = fopen(caminho, "wb");
  assert(f != NULL);
  assert(fwrite(bytes, 1, n, f) == n);
  assert(fclose(f) == 0);
}

static void reabrir(void) {
  dvr_reiniciar_estado();
}

static void agendaLegada(void) {
  static const char texto[] =
    "valid\tCanal Valid\tProg Valid\t1700000600\t1700001800\t2\t0\t/tmp/valid.ts\n"
    "bad\tCanal Bad\tProg Bad\t1700000600\t1700001800\t2\t0\n";
  DvrAgendamento out[4];
  int n;
  gravarArquivo("dvr-agenda.txt", texto, sizeof texto - 1);
  reabrir();
  n = dvr_listar_agendados(out, 4);
  assert(n == 2);
  assert(!strcmp(out[0].canalId, "valid"));
  assert(!strcmp(out[0].arquivo, "/tmp/valid.ts"));
  assert(!strcmp(out[1].canalId, "bad"));
  assert(out[1].arquivo[0] == 0);
  puts("ok  agenda legada/truncada em 7 campos nao herda arquivo da linha anterior");
}

static void agendaZeroTruncadaNul(void) {
  static const char vazio[] = "";
  static const char truncada[] = "solo\tCanal\tPrograma\n";
  static const char comNul[] =
    "valid\tCanal Valid\tProg Valid\t1700000600\t1700001800\t2\t0\t/tmp/valid.ts\n"
    "bad\0\tCanal Bad\tProg Bad\t1700000600\t1700001800\t2\t0\t/tmp/bad.ts\n";
  DvrAgendamento out[4];
  gravarArquivo("dvr-agenda.txt", vazio, 0);
  reabrir();
  assert(dvr_listar_agendados(out, 4) == 0);
  gravarArquivo("dvr-agenda.txt", truncada, sizeof truncada - 1);
  reabrir();
  assert(dvr_listar_agendados(out, 4) == 0);
  gravarArquivo("dvr-agenda.txt", comNul, sizeof comNul - 1);
  reabrir();
  assert(dvr_listar_agendados(out, 4) == 1);
  assert(!strcmp(out[0].canalId, "valid"));
  puts("ok  agenda 0 byte/truncada/com NUL e ignorada sem derrubar nem inventar estado");
}

static void gravacoesTruncadas(void) {
  static const char texto[] =
    "grav-ok\tcanal\tCanal\tPrograma\t/tmp/ok.ts\t\t1700000600\t1700001800\t123\t2\t0\t0\n"
    "grav-curta\tcanal\tCanal\tPrograma\t/tmp/curta.ts\t\t1700000600\t1700001800\t123\t2\t0\n";
  DvrGravacao out[4];
  gravarArquivo("dvr-gravacoes.txt", texto, sizeof texto - 1);
  reabrir();
  assert(dvr_listar_gravacoes(out, 4) == 1);
  assert(!strcmp(out[0].id, "grav-ok"));
  puts("ok  gravacao truncada antes da ultima coluna e descartada");
}

int main(void) {
  dados_iniciar(NULL);
  agendaLegada();
  agendaZeroTruncadaNul();
  gravacoesTruncadas();
  puts("dvr_corrompido: PASS");
  return 0;
}
