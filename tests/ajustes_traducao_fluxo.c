// Persistencia da escolha de fluxo da traducao (#1538).
// O ajustes.txt e escrito A MAO antes de ajustes_dir(dir).
#include <SDL2/SDL.h>
static int reportedDesktop(int display, SDL_DisplayMode *mode) {
  (void)display; mode->w = 3840; mode->h = 2160; return 0;
}
#define SDL_GetDesktopDisplayMode reportedDesktop
#include "../src/ajustes.c"
#undef SDL_GetDesktopDisplayMode
#include <assert.h>
#include "nvtmp.h"
#include <sys/stat.h>
#include <unistd.h>

static void gravarManual(const char *dir, const char *corpo) {
  char path[1200];
  snprintf(path, sizeof path, "%s/ajustes.txt", dir);
  FILE *f = fopen(path, "w");
  assert(f);
  fputs(corpo, f);
  fclose(f);
}

int main(void) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/nuvio-trad-fluxo-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);

  gravarManual(dir, "idioma 0\n");
  ajustes_dir(dir);
  assert(ajustes_traducao_fluxo() == 0);
  assert(valor[AJ_TRAD_FLUXO] == 0);
  assert(!strcmp(CHAVE[AJ_TRAD_FLUXO], "traducaoFluxoLocal"));
  assert(somenteDesteAparelho(AJ_TRAD_FLUXO));
  assert(!strcmp(OPCOES[AJ_TRAD_FLUXO].rotulo, "Quanto traduzir"));
  assert(!strcmp(OPCOES[AJ_TRAD_FLUXO].valores[0], "A partir da posição atual"));
  assert(!strcmp(OPCOES[AJ_TRAD_FLUXO].valores[1], "Episódio inteiro"));

  gravarManual(dir, "idioma 0\ntraducaoFluxoLocal 1\n");
  ajustes_dir(dir);
  assert(ajustes_traducao_fluxo() == 1);

  gravarManual(dir, "idioma 0\ntraducaoFluxoLocal 0\n");
  ajustes_dir(dir);
  assert(ajustes_traducao_fluxo() == 0);

  const char *ajuda = ajudaOpcaoTv(AJ_PERDI_CHAVE);
  assert(strstr(ajuda, "tradução") || strstr(ajuda, "Tradução") || strstr(ajuda, "legendas"));
  puts("PASS: fluxo da traducao persiste e a chave do Gemini cobre a traducao");

  /* A chave e digitada em modo segredo e o buffer some ao confirmar ou cancelar. */
  {
    FILE *fonte = fopen("src/ajustes.c", "r");
    char linha[512];
    int noGemini = 0, viuSegredo = 0, viuEsquecerPronto = 0, viuEsquecerCancela = 0;
    assert(fonte);
    while (fgets(linha, sizeof linha, fonte)) {
      if (strstr(linha, "focoOp == AJ_PERDI_CHAVE")) noGemini = 1;
      if (noGemini && strstr(linha, "teclado_mascarar(1)")) viuSegredo = 1;
      if (noGemini && strstr(linha, "return;")) noGemini = 0;
      if (strstr(linha, "geminiDefinir(teclado_texto())")) {
        if (fgets(linha, sizeof linha, fonte) && strstr(linha, "teclado_esquecer()"))
          viuEsquecerPronto = 1;
      }
      if (strstr(linha, "stCampo == AJ_PERDI_CHAVE") && strstr(linha, "teclado_esquecer()"))
        viuEsquecerCancela = 1;
    }
    fclose(fonte);
    assert(viuSegredo && viuEsquecerPronto && viuEsquecerCancela);
  }
  puts("PASS: chave do Gemini abre mascarada e o teclado esquece o texto");
  return 0;
}
