// #1340: no Samsung TPK o Tamanho da interface volta de forma restrita:
// 100% de fabrica, 115% como unica ampliacao e Ajustes acompanhando a mesma
// escala. Valores legados continuam gravados, mas nao reativam 80-150%.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <math.h>
#include <string.h>
#include <unistd.h>

static int nearf(float a, float b) { return fabsf(a - b) < 1e-5f; }
static void escrever_ajustes(const char *dir, const char *texto) {
  char path[1200];
  snprintf(path, sizeof path, "%s/ajustes.txt", dir);
  FILE *f = fopen(path, "w");
  assert(f);
  fputs(texto, f);
  assert(!fclose(f));
}

int main(void) {
#ifndef NV_TPK
#error este teste precisa de -DNV_TPK
#endif
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/nuvio-tpk-interface-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir);
  ajustes_dir(dir);

  assert(valor[AJ_TAMANHO_UI] == 0);
  assert(valorPadrao[AJ_TAMANHO_UI] == 0);
  assert(uxValorPadrao(AJ_TAMANHO_UI) == 0);
  assert(tamanhoUiVersao == 1);
  assert(nearf(ajustes_tamanho_ui(), 1.0f));
  assert(nearf(gfx_escala_ui_base(), 1.0f));
  assert(nearf(ajustes_tamanho_ajustes(), 1.0f));
  assert(nOpcoesLista(AJ_TAMANHO_UI) == 2);
  assert(ajOpcoesListaVal(AJ_TAMANHO_UI, 0) == 0);
  assert(ajOpcoesListaVal(AJ_TAMANHO_UI, 1) == 7);
  assert(ajOpcoesListaIdx(AJ_TAMANHO_UI, 0) == 0);
  assert(ajOpcoesListaIdx(AJ_TAMANHO_UI, 7) == 1);
  assert(!strcmp(textoValor(AJ_TAMANHO_UI), "100%"));
  assert(passoAdiante(AJ_TAMANHO_UI, 1) == 7);
  montarTela();
  { int linha = -1;
    for (int i = 0; i < AJ_N_TELA; i++)
      if (TELA[i].tipo == IT_OPC && TELA[i].op == AJ_TAMANHO_UI) linha = i;
    assert(linha >= 0 && visivelSemMais(linha));
    assert(strstr(ajudaOpcaoBase(AJ_TAMANHO_UI), "Aumenta os Ajustes"));
  }

  // Um arquivo legado sem tamanhoUiVersaoLocal nao reativa nenhum indice da
  // escala antiga: a primeira leitura converte 80-150%/Automatico para 100%.
  for (int i = 1; i < 9; i++) {
    char legado[80];
    snprintf(legado, sizeof legado, "tamanhoUiLocal %d\n", i);
    escrever_ajustes(dir, legado);
    ajustes_dir(dir);
    assert(valor[AJ_TAMANHO_UI] == 0);
    assert(tamanhoUiVersao == 1);
    assert(nearf(ajustes_tamanho_ui(), 1.0f));
    assert(!strcmp(textoValor(AJ_TAMANHO_UI), "100%"));
    assert(passoAdiante(AJ_TAMANHO_UI, 1) == 7);
  }

  assert(definirValorDireto(AJ_TAMANHO_UI, 7));
  assert(tamanhoUiVersao == 1);
  assert(valor[AJ_TAMANHO_UI] == 7);
  assert(nearf(ajustes_tamanho_ui(), 1.15f));
  assert(nearf(gfx_escala_ui_base(), 1.15f));
  assert(nearf(ajustes_tamanho_ajustes(), 1.15f));
  assert(!strcmp(textoValor(AJ_TAMANHO_UI), "115%"));
  assert(passoAdiante(AJ_TAMANHO_UI, 1) == 0);
  { char *txt = dados_ler("ajustes.txt");
    assert(txt && strstr(txt, "tamanhoUiVersaoLocal 1\n"));
    free(txt); }
  ajustes_dir(dir);
  assert(valor[AJ_TAMANHO_UI] == 7);
  assert(tamanhoUiVersao == 1);
  assert(nearf(ajustes_tamanho_ui(), 1.15f));
  assert(nearf(gfx_escala_ui_base(), 1.15f));

  assert(definirValorDireto(AJ_TAMANHO_UI, 0));
  assert(nearf(ajustes_tamanho_ui(), 1.0f));
  assert(nearf(gfx_escala_ui_base(), 1.0f));
  assert(nearf(ajustes_tamanho_ajustes(), 1.0f));

  // A versao global ja existe, mas cada perfil precisa do proprio opt-in.
  assert(dados_gravar("ajustes-p2.txt", "tamanhoUiLocal 7\n"));
  assert(dados_gravar("ajustes-p3.txt", "tamanhoUiLocal 7\ntamanhoUiVersaoLocal 1\n"));
  ajustes_perfil_restaurar(2);
  assert(valor[AJ_TAMANHO_UI] == 0);
  assert(nearf(ajustes_tamanho_ui(), 1.0f));
  assert(definirValorDireto(AJ_TAMANHO_UI, 7));
  ajustes_perfil_guardar(2);
  assert(definirValorDireto(AJ_TAMANHO_UI, 0));
  ajustes_perfil_restaurar(2);
  assert(nearf(gfx_escala_ui_base(), 1.15f));
  assert(definirValorDireto(AJ_TAMANHO_UI, 0));
  ajustes_perfil_restaurar(3);
  assert(nearf(gfx_escala_ui_base(), 1.15f));

  printf("ajustes_tpk_interface.c: PASS\n");
  return 0;
}
