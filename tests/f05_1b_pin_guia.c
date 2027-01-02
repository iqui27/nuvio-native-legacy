// Fluxo 05 (Codex P1): lado real do Guia (src/guiav5ui.c) para o teste integrado
// de adiamento do lembrete E-04 sobre parental-pin / confirmacoes bloqueantes.
#include "../src/guiav5ui.c"

void f05pin_abrir_parental(void) {
  g5ui_open("grade");
  want_pin(0);
}

void f05pin_abrir_desbloqueio(void) {
  g5ui_open("grade");
  go("parental-desbloqueio");
}

void f05pin_abrir_dvr_conf(void) {
  g5ui_open("dvr-lista");
  dvr_conf_ativo = 1;
}

int f05pin_abrir_dvr_conf_real(void) {
  DvrGravacao grav[GV_DVR_MAX_GR];
  int ng = dvr_listar_gravacoes(grav, GV_DVR_MAX_GR);
  if (ng <= 0) return 0;
  g5ui_open("dvr-lista");
  dvr_aberto = 1;
  dvr_conf_abrir(&grav[0], 0);
  return 1;
}

void f05pin_fechar_dvr_conf(void) {
  dvr_conf_reset();
}

int f05pin_dvr_conf_ativo(void) { return dvr_conf_ativo; }
int f05pin_focus(void) { return focus; }
const char *f05pin_valor(void) { return pin_value; }
const char *f05pin_screen(void) { return screen; }
