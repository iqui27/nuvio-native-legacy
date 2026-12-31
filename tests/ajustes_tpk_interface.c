// Tamanho da interface: Automatico (de fabrica), 100% e 115%. O degrau muda so a
// letra pequena; no TPK o 115% tambem amplia Ajustes, menus e player (#1340).
// Valores dos fatores antigos (80-150%) viram Automatico, sem reativar a escala.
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

#ifdef NV_TPK
#define UI115 1.15f
#else
#define UI115 1.0f
#endif
static void confere_em(int linha, int modo, float degrau, float ui, const char *rotulo) {
  if (tamanhoUiModo() != modo || tamanhoUiVersao != TAMANHO_UI_VERSAO) fprintf(stderr, "linha %d: modo %d, esperado %d (versao %d)\n", linha, tamanhoUiModo(), modo, tamanhoUiVersao);
  assert(tamanhoUiModo() == modo && tamanhoUiVersao == TAMANHO_UI_VERSAO);
  assert(nearf(ajustes_degrau_texto(), degrau) && nearf(txt_degrau(), fmaxf(degrau, 1.0f)));   // abaixo de 100% quem muda a letra e a camada da tela
  assert(nearf(ajustes_tamanho_ui(), ui) && nearf(gfx_escala_ui_base(), ui));
  assert(nearf(gfx_escala_txt(), modo == TAMANHO_UI_90 ? 0.9f : 1.0f));   // a tela inteira nunca e ampliada
  assert(!strcmp(textoValor(AJ_TAMANHO_UI), i18n(rotulo)));
}
#define confere(...) confere_em(__LINE__, __VA_ARGS__)
int main(int argc, char **argv) {
  // argv[1] = polegadas que a TV informa; argv[2] = degrau esperado no Automatico.
  assert(argc == 3);
  float automatico = (float)atof(argv[2]);
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/nuvio-interface-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  assert(!setenv("NUVIO_DADOS", dir, 1) && !setenv("NUVIO_PANEL_INCHES", argv[1], 1));
  unsetenv("NUVIO_TV_MODEL"); unsetenv("NUVIO_DEGRAU_TEXTO"); unsetenv("NUVIO_TAMANHO_UI");
  dados_iniciar(dir);
  ajustes_dir(dir);
  confere(UI_SIZE_AUTO, automatico, 1.0f, "Automático");
  assert(nOpcoesLista(AJ_TAMANHO_UI) == 4);
  for (int i = 0; i < 4; i++) assert(ajOpcoesListaIdx(AJ_TAMANHO_UI, ajOpcoesListaVal(AJ_TAMANHO_UI, i)) == i);
  assert(passoAdiante(AJ_TAMANHO_UI, 1) == TAMANHO_UI_90 && passoAdiante(AJ_TAMANHO_UI, -1) == 7);
  montarTela();
  { int linha = -1;
    for (int i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == AJ_TAMANHO_UI) linha = i;
    assert(linha >= 0 && visivelSemMais(linha)); }

  for (int v = 0; v < 9; v++) for (int versao = 0; versao < 2; versao++) {
    char legado[96];
    snprintf(legado, sizeof legado, "tamanhoUiLocal %d\n%s", v, versao ? "tamanhoUiVersaoLocal 1\n" : "");
    escrever_ajustes(dir, legado);
    ajustes_dir(dir);
#ifdef NV_TPK
    if (versao && v == 7) { confere(7, 1.15f, 1.15f, "115%"); continue; }   // escolhido na #1340
#endif
    confere(UI_SIZE_AUTO, automatico, 1.0f, "Automático");
  }

  assert(definirValorDireto(AJ_TAMANHO_UI, 7));
  confere(7, 1.15f, UI115, "115%");
  assert(nearf(ajustes_tamanho_ajustes(), UI115));
  { char *txt = dados_ler("ajustes.txt");
    assert(txt && strstr(txt, "tamanhoUiVersaoLocal 2\n")); free(txt); }
  ajustes_dir(dir);
  confere(7, 1.15f, UI115, "115%");
  assert(definirValorDireto(AJ_TAMANHO_UI, 0));   // 100% vale tambem na TV pequena
  confere(0, 1.0f, 1.0f, "100%");
  ajustes_dir(dir);
  confere(0, 1.0f, 1.0f, "100%");

  assert(definirValorDireto(AJ_TAMANHO_UI, TAMANHO_UI_90));   // tudo menor, cartaz incluido
  confere(TAMANHO_UI_90, 0.9f, 1.0f, "90%");
  { float a = gfx_escala_txt_entrar(); assert(nearf(gfx_poster_k(), 1.0f)); gfx_escala_sair(a); }
  ajustes_dir(dir);
  confere(TAMANHO_UI_90, 0.9f, 1.0f, "90%");
  assert(definirValorDireto(AJ_TAMANHO_UI, 7));   // de 115% direto para 90%: a letra larga o degrau
  confere(7, 1.15f, UI115, "115%");
  assert(definirValorDireto(AJ_TAMANHO_UI, TAMANHO_UI_90));
  confere(TAMANHO_UI_90, 0.9f, 1.0f, "90%");
  assert(definirValorDireto(AJ_TAMANHO_UI, 0));
  confere(0, 1.0f, 1.0f, "100%");

  assert(dados_gravar("ajustes-p2.txt", "tamanhoUiLocal 3\n"));
  ajustes_perfil_restaurar(2);
  confere(UI_SIZE_AUTO, automatico, 1.0f, "Automático");
  assert(definirValorDireto(AJ_TAMANHO_UI, 7));
  ajustes_perfil_guardar(2);
  assert(definirValorDireto(AJ_TAMANHO_UI, 0));
  ajustes_perfil_restaurar(2);
  confere(7, 1.15f, UI115, "115%");
  printf("ajustes_tpk_interface.c %s: PASS\n", argv[1]);
  return 0;
}
