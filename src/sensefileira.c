#include "sensefileira.h"
#include "sensemix.h"
#include "perfisessao.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static int hoje(void) {
  time_t agora = time(NULL);
  struct tm data;
  if (!localtime_r(&agora, &data)) return 0;
  return (data.tm_year + 1900) * 1000 + data.tm_yday + 1;
}

int sensefileira_eh(const char *chave) {
  return chave && !strncmp(chave, CAT_PREFIXO_SENSE_USR, sizeof CAT_PREFIXO_SENSE_USR - 1);
}

static int sortear(const char *tag, FarolUsrItem *itens, int n) {
  unsigned seed = SDL_GetTicks() ^ (unsigned)time(NULL);
  for (int tipo = 0; tipo < SENSE_MIX_N; tipo++) {
    if (strcmp(tag, sensemix_tag_fileira(tipo))) continue;
    SensePoliticaSnap snap;
    SenseMixResultado res;
    sensepolitica_atual(&snap);
    if (!sensemix_sortear(tipo, seed, &snap.pol, &res) ||
        !sensemix_revalidar_resultado(&res, &snap.pol)) return 0;
    return sensemix_para_usr_itens(&res, itens, FAROL_USR_FIL_ITENS);
  }
  // Seleções sem receita preservam os títulos e episódios escolhidos.
  if (n < 2) return 0;
  for (int i = n - 1; i > 0; i--) {
    seed = seed * 1664525u + 1013904223u;
    int j = (int)(seed % (unsigned)i);
    FarolUsrItem tmp = itens[i];
    itens[i] = itens[j];
    itens[j] = tmp;
  }
  return n;
}

// A ORDEM DE ANTES (EI-18): "Gerar novamente" guarda os titulos que a fileira
// tinha, para o Desfazer da ilha. So a ultima vez, e so na mesma sessao de perfil.
static struct { char chave[192]; uint64_t perfil; int n; FarolUsrItem it[FAROL_USR_FIL_ITENS]; } antes;

static int sortearGuardando(const char *tag, FarolUsrItem *itens, int n) {
  antes.n = n > 0 && n <= FAROL_USR_FIL_ITENS ? n : 0;
  memcpy(antes.it, itens, (size_t)antes.n * sizeof *itens);
  return sortear(tag, itens, n);
}
static int devolver(const char *tag, FarolUsrItem *itens, int n) {
  (void)tag; (void)n;
  memcpy(itens, antes.it, (size_t)antes.n * sizeof *itens);
  return antes.n;
}

int sensefileira_regenerar(const char *chave) {
  if (!sensefileira_eh(chave)) return 0;
  antes.n = 0;
  if (!farol_fileira_renovar(chave, hoje(), sortearGuardando)) { antes.n = 0; return 0; }
  snprintf(antes.chave, sizeof antes.chave, "%s", chave);
  antes.perfil = nv_perfil_sessao_ler();
  return 1;
}

int sensefileira_desfazer(const char *chave) {
  int ok = antes.n > 0 && chave && !strcmp(antes.chave, chave) && antes.perfil == nv_perfil_sessao_ler() &&
           farol_fileira_renovar(chave, hoje(), devolver);
  antes.n = 0;
  return ok;
}

int sensefileira_auto_diario_alternar(const char *chave) {
  return farol_fileira_auto(chave, hoje());
}

int sensefileira_auto_diario_ativo(const char *chave) {
  return farol_fileira_auto(chave, 0) > 0;
}

int sensefileira_remover(const char *chave) {
  return sensefileira_eh(chave) && farol_fileira_usuario_remover(chave);
}

void sensefileira_atualizar_diario(void) {
  static Uint32 ultima;
  static uint64_t perfil;
  Uint32 agora = SDL_GetTicks();
  uint64_t atual = nv_perfil_sessao_ler();
  if (ultima && perfil == atual && agora - ultima < 60000u) return;
  ultima = agora;
  perfil = atual;
  if (cat_n_fileiras()) farol_fileira_renovar(NULL, hoje(), sortear);
}
