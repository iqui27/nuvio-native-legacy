#include "sensefileira.h"
#include "catalogo.h"
#include "dados.h"
#include "descoberta.h"
#include "homefil.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern int cat_remover_fileira_chave(const char *chave) __attribute__((weak));

#define SENSEFILEIRA_MAX 64
typedef struct { char chave[192]; int autoDiario; } SenseFileiraEstado;
static SenseFileiraEstado estados[SENSEFILEIRA_MAX];
static int carregado;
static int ultimoDia = -1;
extern void farol_gosto_atualizado(void) __attribute__((weak));

static void carregar(void) {
  char *txt, *p, *fim;
  if (carregado) return;
  carregado = 1;
  txt = dados_ler("sense-fileiras.txt");
  if (!txt) return;
  for (p = txt; *p;) {
    char *sep = strchr(p, '|');
    fim = strchr(p, '\n');
    if (!fim) fim = p + strlen(p);
    if (sep && sep < fim) {
      size_t n = (size_t)(sep - p);
      if (n >= sizeof estados[0].chave) n = sizeof estados[0].chave - 1;
      for (int i = 0; i < SENSEFILEIRA_MAX; i++) if (!estados[i].chave[0]) {
        memcpy(estados[i].chave, p, n); estados[i].chave[n] = 0;
        estados[i].autoDiario = atoi(sep + 1) ? 1 : 0;
        break;
      }
    }
    p = *fim ? fim + 1 : fim;
  }
  free(txt);
}

static void salvar(void) {
  char buf[SENSEFILEIRA_MAX * 210];
  size_t usado = 0;
  for (int i = 0; i < SENSEFILEIRA_MAX; i++) if (estados[i].chave[0]) {
    int n = snprintf(buf + usado, sizeof buf - usado, "%s|%d\n",
                     estados[i].chave, estados[i].autoDiario);
    if (n < 0 || (size_t)n >= sizeof buf - usado) break;
    usado += (size_t)n;
  }
  dados_gravar("sense-fileiras.txt", buf);
}

static SenseFileiraEstado *estado(const char *chave, int criar) {
  int livre = -1;
  carregar();
  if (!sensefileira_eh(chave)) return NULL;
  for (int i = 0; i < SENSEFILEIRA_MAX; i++) {
    if (!estados[i].chave[0] && livre < 0) livre = i;
    if (!strcmp(estados[i].chave, chave)) return &estados[i];
  }
  if (!criar || livre < 0) return NULL;
  snprintf(estados[livre].chave, sizeof estados[livre].chave, "%s", chave);
  return &estados[livre];
}

int sensefileira_eh(const char *chave) {
  return chave && !strncmp(chave, CAT_PREFIXO_SENSE_USR,
                           sizeof CAT_PREFIXO_SENSE_USR - 1);
}

int sensefileira_regenerar(const char *chave) {
  if (!estado(chave, 1)) return 0;
  /* Sense owns the next composition. Rebuild current rows immediately so the
     action never leaves a stale Home behind while the generator works. */
  if (farol_gosto_atualizado) farol_gosto_atualizado();
  desc_remontar_fileiras();
  return 1;
}

int sensefileira_auto_diario_alternar(const char *chave) {
  SenseFileiraEstado *e = estado(chave, 1);
  if (!e) return 0;
  e->autoDiario = !e->autoDiario;
  salvar();
  return e->autoDiario;
}

int sensefileira_auto_diario_ativo(const char *chave) {
  SenseFileiraEstado *e = estado(chave, 0);
  return e ? e->autoDiario : 0;
}

int sensefileira_remover(const char *chave) {
  SenseFileiraEstado *e = estado(chave, 0);
  if (!e) return 0;
  e->chave[0] = 0;
  e->autoDiario = 0;
  salvar();
  if (cat_remover_fileira_chave) return cat_remover_fileira_chave(chave);
  if (homefil_ocultar(chave)) {
    desc_remontar_fileiras();
    return 1;
  }
  desc_remontar_fileiras();
  return 1;
}

void sensefileira_atualizar_diario(void) {
  time_t agora;
  struct tm tmv;
  int dia, tem = 0;
  carregar();
  for (int i = 0; i < SENSEFILEIRA_MAX; i++)
    if (estados[i].chave[0] && estados[i].autoDiario) { tem = 1; break; }
  if (!tem) return;
  agora = time(NULL);
  localtime_r(&agora, &tmv);
  dia = tmv.tm_year * 366 + tmv.tm_yday;
  if (ultimoDia < 0) { ultimoDia = dia; return; }
  if (dia != ultimoDia) {
    ultimoDia = dia;
    if (farol_gosto_atualizado) farol_gosto_atualizado();
    desc_remontar_fileiras();
  }
}
