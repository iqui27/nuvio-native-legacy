/* B11: os mesmos 22 chamadores em PT-BR e EN pelo text.c do app. */
#include "ajustes.h"
#include "fluxo00_shot_common.h"
#include "fluxo09_c5_idioma_casos.h"
#include "idioma.h"
#include "idiomacod.h"

static int lingua;

int __wrap_ajustes_idioma(void) { return lingua; }

static void desenhar_casos(void) {
  const char *rotulo = lingua == IDIOMA_PT ? "Português (Brasil)" : "English";
  txt_desenhar(txt_linha(TXT_DET_META_FORTE, rotulo, 120, 214, 246, 255), 96, 54);
  for (size_t i = 0; i < sizeof casos / sizeof *casos; ++i) {
    const char *texto = casos[i].legado;
    char amostra[384];
    if (strstr(texto, "%d")) {
      int quantidade = strstr(texto, "fontes") ? 3 : 1;
      int n = snprintf(amostra, sizeof amostra, i18n(texto), quantidade);
      assert(n >= 0 && (size_t)n < sizeof amostra);
      texto = amostra;
    }
    txt_desenhar(txt_linha(TXT_DET_META2, texto, 241, 244, 248, 255), 96, 114 + 36 * (float)i);
  }
  txt_desenhar(txt_linha(TXT_DET_META_FORTE, "O Farol (2019)", 120, 214, 246, 255), 96, 959);
}

int main(int argc, char **argv) {
  assert(argc == 3);
  lingua = strcmp(argv[1], "pt") == 0 ? IDIOMA_PT : IDIOMA_EN;
  assert(ajustes_idioma() == lingua);
  Fluxo00Shot shot = fluxo00_shot_iniciar("Fluxo 09 C5 B11");
  txt_definir_fonte_interface(TXT_FAMILIA_MONTSERRAT);
  glClearColor(0.045f, 0.065f, 0.09f, 1.0f);
  fluxo00_shot_quadro(shot, 1000);
  desenhar_casos();
  fluxo00_shot_png(shot, argv[2]);
  fluxo00_shot_fechar(shot);
  IMG_Quit();
  SDL_Quit();
  printf("B11 render %s: %s\n", argv[1], argv[2]);
  return 0;
}
