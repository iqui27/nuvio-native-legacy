// A escolha visual, o renderer e o valor persistido precisam concordar.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <unistd.h>

// "Quando so restar outro corte": padrao, disco, so desta TV.
static void outroCorte(const char *dir) {
  char path[700];
  snprintf(path, sizeof path, "%s/ajustes.txt", dir);
  assert(ajustes_outro_corte() == OUTRO_CORTE_PERGUNTAR);
  assert(!strcmp(OPCOES[AJ_OUTRO_CORTE].rotulo, "Quando só restar outro corte"));
  assert(OPCOES[AJ_OUTRO_CORTE].n == 3);
  assert(!strcmp(OPCOES[AJ_OUTRO_CORTE].valores[0], "Perguntar"));
  assert(!strcmp(OPCOES[AJ_OUTRO_CORTE].valores[1], "Automático"));
  assert(!strcmp(OPCOES[AJ_OUTRO_CORTE].valores[2], "Manual"));
  assert(!strcmp(CHAVE[AJ_OUTRO_CORTE], "outroCorteLocal"));
  assert(somenteDesteAparelho(AJ_OUTRO_CORTE) && ajustes_escopo(AJ_OUTRO_CORTE) == ESC_TV);
  int achou = 0;
  for (int i = 1; i < (int)(sizeof TELA / sizeof *TELA); i++)
    if (TELA[i].op == AJ_OUTRO_CORTE) { assert(TELA[i - 1].op == AJ_FONTE_REPOR); achou = 1; }
  assert(achou);
  // Arquivo antigo (sem a chave) e valor invalido abrem em Perguntar.
  const char *arquivos[] = { "fonteOrdemLocal 0\n", "outroCorteLocal 9\n", "outroCorteLocal -1\n" };
  for (int i = 0; i < 3; i++) {
    FILE *f = fopen(path, "w"); assert(f); fputs(arquivos[i], f); fclose(f);
    valor[AJ_OUTRO_CORTE] = 0;
    ajustes_dir(dir);
    assert(ajustes_outro_corte() == OUTRO_CORTE_PERGUNTAR);
  }
  unlink(path);
  for (int v = OUTRO_CORTE_AUTOMATICO; v <= OUTRO_CORTE_MANUAL; v++) {
    ajustes_definir_outro_corte(v);
    valor[AJ_OUTRO_CORTE] = 0;
    ajustes_dir(dir);
    assert(ajustes_outro_corte() == v);
  }
  ajustes_definir_outro_corte(3);
  assert(ajustes_outro_corte() == OUTRO_CORTE_MANUAL);
  // Nem a conta nem a troca de perfil mexem nele.
  ajustes_aplicar_blob("{\"outroCorteLocal\":0,\"outro_corte_local\":0}");
  assert(ajustes_outro_corte() == OUTRO_CORTE_MANUAL);
  char *extras = ajustesExtras();
  assert(extras && !strstr(extras, "outroCorte"));
  free(extras);
  ajustes_perfil_padrao();
  assert(ajustes_outro_corte() == OUTRO_CORTE_MANUAL);
  ajustes_definir_outro_corte(OUTRO_CORTE_PERGUNTAR);
}

int main(void) {
  char dir[NVT_MAX]; nvt_set(dir, sizeof dir, "/nuvio-aj-fonte-XXXXXX");
  char path[700];
  assert(mkdtemp(dir));
  snprintf(path, sizeof path, "%s/envio-151.txt", dir);
  FILE *f = fopen(path, "w"); assert(f); fputs("1\n", f); fclose(f);
  ajustes_dir(dir);
  assert(valor[AJ_FONTE_UI] == 0);
  assert(txt_fonte_interface() == TXT_FAMILIA_INTER);
  for (int n = 0; n < OPCOES[AJ_FONTE_UI].n; n++) {
    mudarValor(AJ_FONTE_UI, 1);
    int escolhido = valor[AJ_FONTE_UI];
    const char *nome = OPCOES[AJ_FONTE_UI].valores[escolhido];
    assert(!strcmp(nome, TXT_FAMILIAS_PT[txt_fonte_interface()]));
    TxtFamilia familia = txt_fonte_interface();
    valor[AJ_FONTE_UI] = 0;
    txt_definir_fonte_interface(TXT_FAMILIA_INTER);
    ajustes_dir(dir);
    assert(valor[AJ_FONTE_UI] == escolhido);
    assert(txt_fonte_interface() == familia);
    ajustes_aplicar_blob("{\"fonteInterface\":0,\"fonte_interface\":0}");
    assert(valor[AJ_FONTE_UI] == escolhido);
    assert(txt_fonte_interface() == familia);
  }
  outroCorte(dir);
  // #400: escolha do aparelho; persistencia sem importar/exportar pela conta.
  assert(!ajustes_fonte_ordem_addon());
  assert(somenteDesteAparelho(AJ_FONTE_ORDEM_ADDON));
  assert(dePerfil(AJ_FONTE_ORDEM_ADDON) && escopoDe(AJ_FONTE_ORDEM_ADDON)==ESC_PERFIL_LOCAL);
  assert(!strcmp(CHAVE[AJ_FONTE_ORDEM_ADDON], "fonteOrdemLocal"));
  mudarValor(AJ_FONTE_ORDEM_ADDON, 1);
  assert(ajustes_fonte_ordem_addon());
  valor[AJ_FONTE_ORDEM_ADDON] = 0;
  ajustes_dir(dir);
  assert(ajustes_fonte_ordem_addon());
  ajustes_aplicar_blob("{\"fonteOrdemLocal\":0,\"fonte_ordem_local\":0}");
  assert(ajustes_fonte_ordem_addon());
  for (int i = 0; i + 1 < (int)(sizeof TELA / sizeof *TELA); i++)
    if (TELA[i].op == AJ_FONTE_TEXTO)
      assert(TELA[i + 1].op == AJ_FONTE_ORDEM_ADDON);
  ajustes_abrir_na_fonte();
  ajustes_iniciar();
  assert(!ajustes_foco_no_indice());
  assert(TELA[focoItem].op == AJ_FONTE_UI);
  snprintf(path, sizeof path, "%s/ajustes.txt", dir); unlink(path);
  snprintf(path, sizeof path, "%s/envio-151.txt", dir); unlink(path);
  rmdir(dir);
  puts("ajustes_fonte: nomes, troca, persistencia e sync ok");
  return 0;
}
