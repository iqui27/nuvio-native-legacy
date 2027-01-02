// A DATA DA DOCK ("Sex., 18 de dez." e "Sex., 4") tem de sair inteira no idioma
// da tela: sem dia da semana de um idioma com mes de outro. As funcoes vem de
// src/agendaui.c (tests/agenda_dock_data.sh recorta); a tabela e a de verdade.
#include "idioma.h"
#include "idiomacod.h"
#include <stdio.h>
#include <string.h>

static int lg;
int ajustes_idioma(void) { return lg; }
int ajustes_idioma_ingles(void) { return lg == IDIOMA_EN; }

typedef struct { const char *dataProx, *rede; int temporada, episodio; } AgItem;
static int diaDe(const char *iso) { return (iso[8] - '0') * 10 + iso[9] - '0'; }
static int agenda_dia(const char *iso) { return diaDe(iso); }
static int agenda_mes(const char *iso) { return (iso[5] - '0') * 10 + iso[6] - '0'; }
static int agenda_dias(const char *iso) { (void)iso; return 5; }
// So as datas deste teste: 18/12/2026 e sexta, 1/1/2027 e sexta.
static int agenda_semana(const char *iso) { (void)iso; return 5; }
static const char *agenda_semana_nome(int d) { (void)d; return "sex"; }
static void capital(char *dst, size_t tam, const char *s) {
  char ini[8], up[16];
  size_t n = 1;
  while (s[n] && ((unsigned char)s[n] & 0xC0) == 0x80 && n < 4) n++;
  memcpy(ini, s, n); ini[n] = 0;
  idioma_maiusc_em(lg, up, sizeof up, ini);
  snprintf(dst, tam, "%s%s", up, s + n);
}
#include "agenda_dock.inc"

static int falhas;
static void igual(int id, const char *tem, const char *quer) {
  if (!strcmp(tem, quer)) return;
  falhas++;
  printf("FALHOU: idioma %d: \"%s\", esperado \"%s\"\n", id, tem, quer);
}

int main(void) {
  AgItem dez = { "2026-12-18", "Apple TV+", 2, 5 }, jan = { "2027-01-01", "", 0, 0 };
  static const struct { int id; const char *dez, *jan, *dia; } CASO[] = {
    { IDIOMA_PT,   "Sex., 18 de dez.", "Sex., 1º de jan.", "Sex., 18 · Apple TV+" },
    { IDIOMA_PTPT, "Sex., 18 de dez.", "Sex., 1º de jan.", "Sex., 18 · Apple TV+" },
    { IDIOMA_EN,   "Fri, Dec 18", "Fri, Jan 1", "Fri, 18 · Apple TV+" },
    { IDIOMA_ES,   "Vie, 18 dic", "Vie, 1 ene", "Vie, 18 · Apple TV+" },
    { IDIOMA_JA,   "12月18日 金", "1月1日 金", "金, 18 · Apple TV+" },
  };
  char d[96], ep[24];
  size_t i;
  for (i = 0; i < sizeof CASO / sizeof *CASO; i++) {
    lg = CASO[i].id;
    dockData(&dez, d, sizeof d); igual(lg, d, CASO[i].dez);
    dockData(&jan, d, sizeof d); igual(lg, d, CASO[i].jan);
    agendaui_dock_dia(&dez, d, sizeof d, ep, sizeof ep); igual(lg, d, CASO[i].dia);
  }
  for (lg = 0; lg < IDIOMA_N; lg++) {
    dockData(&dez, d, sizeof d);
    if (!strstr(d, idioma_mes_curto(lg, 11)) || (lg != IDIOMA_PT && lg != IDIOMA_PTPT && strstr(d, " de "))) {
      falhas++; printf("FALHOU: idioma %d mistura: \"%s\"\n", lg, d);
    }
  }
  if (falhas) return 1;
  puts("agenda_dock_data ok");
  return 0;
}
