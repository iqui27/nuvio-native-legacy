#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#include "selospacote.h"
#include "badges.h"
#include "vaitocar.h"
#include "partes.h"
#include "torboxbib.h"
#include "torboxbib_ui.h"

static void testar_selospacote_multilinha(void) {
  selospacote_escolher(-1);
  // Explicit profile pack test with padrao.json
  const char *campos1[3] = {
    "Movie.2024.2160p.WEB-DL.DV.HDR10+.DDP5.1.Atmos.TrueHD.7.1.IMAX.mkv",
    "4K Dolby Vision HDR10+",
    "Audio: TrueHD Atmos 7.1\nCodec: DTS-HD MA\nEnhanced"
  };
  unsigned short out[SELOS_MAX_CASADOS];
  int pac = -1;
  for (int i = 0; i < selospacote_n(); i++) {
    const char *nm = selospacote_nome(i);
    if (nm && strstr(nm, "Padr")) { pac = i; break; }
  }
  if (pac >= 0) {
    selospacote_escolher(pac);
    int nc = selospacote_casar(campos1, 3, out, SELOS_MAX_CASADOS);
    int nDv = 0, nHdr10p = 0, nHdr10 = 0, nHdr = 0, n51 = 0, n71 = 0, nDts = 0, nDdp = 0, nAtmos = 0;
    for (int i = 0; i < nc; i++) {
      const SeloFiltro *f = selospacote_filtro(out[i]);
      if (!f) continue;
      if (strstr(f->nome, "Dolby Vision") || !strcmp(f->nome, "DV")) nDv++;
      if (strstr(f->nome, "HDR10+")) nHdr10p++;
      else if (strstr(f->nome, "HDR10")) nHdr10++;
      else if (!strcmp(f->nome, "HDR")) nHdr++;
      if (strstr(f->nome, "5.1")) n51++;
      if (strstr(f->nome, "7.1")) n71++;
      if (!strcmp(f->nome, "DTS")) nDts++;
      if (!strcmp(f->nome, "Dolby Digital")) nDdp++;
      if (strstr(f->nome, "Atmos")) nAtmos++;
    }
    assert(nDv <= 1);
    assert(n51 == 0 && n71 == 1);      // 7.1 across lines must suppress 5.1
    assert(nHdr10 == 0 && nHdr == 0);   // HDR10+ across lines must suppress HDR10 and HDR
    assert(nDts == 0);                  // DTS-HD across lines must suppress plain DTS
    assert(nDdp == 0);                  // DDP must suppress plain DD
    assert(nAtmos == 1);
  }
  selospacote_escolher(-1);
  printf("PASS testar_selospacote_multilinha\n");
}

static void testar_badges_atmos_truehd_71(void) {
  uint64_t b = badges_detectar("Movie.2160p.DV.TrueHD.Atmos.7.1.mkv");
  // Both Atmos and TrueHD must stay present without duplicating -dv, plus 7.1 channel badge.
  assert(b & badges_bit("a-atmos-dv"));
  assert(b & badges_bit("a-truehd"));
  assert(!(b & badges_bit("a-truehd-dv")));
  assert(b & badges_bit("c-71"));

  Stream s = {0};
  VaiTocar vt = {0};
  s.badges = badges_bit("a-atmos") | badges_bit("a-truehd") | badges_bit("c-71") | badges_bit("c-51");
  vt_descrever(&s, &vt);
  assert(strstr(vt.audio, "Atmos") != NULL);
  assert(strstr(vt.audio, "TrueHD") != NULL);
  assert(strstr(vt.audio, "7.1") != NULL);
  assert(strstr(vt.audio, "5.1") == NULL);

  Stream sddp = {0};
  sddp.badges = badges_bit("a-ddp") | badges_bit("c-51");
  vt_descrever(&sddp, &vt);
  assert(strstr(vt.audio, "EAC3") != NULL && strstr(vt.audio, "5.1") != NULL);
  printf("PASS testar_badges_atmos_truehd_71\n");
}

static int mockTbGer = 1;
static int mockAirCalls = 0;
static char mockTbJson[4096];

char *__wrap_debrid_tb_mylist(int usenet, int item, int pagina, int fresco, int *stOut) {
  (void)usenet; (void)item; (void)pagina; (void)fresco;
  if (stOut) *stOut = 200;
  return strdup(mockTbJson);
}
int __wrap_debrid_tb_link(int usenet, int id, int arquivo, char *url, unsigned n) {
  (void)usenet; (void)id; (void)arquivo; (void)url; (void)n; return 0;
}
int __wrap_debrid_tb_geracao(void) { return mockTbGer; }
int __wrap_debrid_tb_disponivel(void) { return 1; }
int __wrap_debrid_tb_airlock(int usenet, int item, int ligar, char *det, unsigned n) {
  (void)usenet; (void)item; (void)ligar;
  mockAirCalls++;
  snprintf(det, n, "Item guardado no Airlock.");
  return 1;
}

static void testar_torbox_json_e_airlock_race(void) {
  assert(partes_disponivel() == 1); // Enabled on all capable native platforms, not only NV_TPK
  snprintf(mockTbJson, sizeof mockTbJson,
    "{\"success\":true,\"data\":["
    "{\"id\":41,\"name\":\"Nested False\",\"hash\":\"aa\",\"usenet\":false,\"airlocked\":true,"
      "\"files\":[{\"id\":999,\"name\":\"a.mkv\",\"size\":500000000,\"usenet\":\"true\"}]},"
    "{\"id\":7,\"name\":\"Root Usenet\",\"hash\":\"bb\",\"usenet\":1,\"airlocked\":false,"
      "\"files\":[{\"id\":12,\"name\":\"u.mkv\",\"size\":900000000}]}]}");
  torboxbib_ui_entrar();
  for (int i = 0; i < 400 && torboxbib_ui_n() < 2; i++) {
    torboxbib_ui_atualizar();
    struct timespec ts = {0, 2000000};
    nanosleep(&ts, NULL);
  }
  assert(torboxbib_ui_n() == 2);
  assert(torboxbib_ui_item_id(0) == 41);
  assert(torboxbib_ui_usenet(0) == 0); // Must NOT match "true" inside nested files[]
  assert(torboxbib_ui_item_id(1) == 7);
  assert(torboxbib_ui_usenet(1) == 1);
  assert(strstr(torboxbib_ui_status(), "Airlock") != NULL);

  // Airlock cancel must reset in-flight generation so reopen is never stuck
  partes_airlock_pedir(0, 41, 1);
  partes_cancelar();
  int lig = 0; char msg[160] = "";
  assert(partes_airlock_estado(&lig, msg, sizeof msg) == -2);
  printf("PASS testar_torbox_json_e_airlock_race\n");
}

int main(void) {
  selospacote_dir_embutidos("deploy/app/art");
  selospacote_iniciar();
  testar_selospacote_multilinha();
  testar_badges_atmos_truehd_71();
  testar_torbox_json_e_airlock_race();
  puts("fontes_pilha_unit: ALL PASS");
  return 0;
}
