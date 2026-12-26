// "Escolhas do Sense" virou o padrao da vitrine do descanso: quem estava no padrao antigo passa
// uma vez so, e a escolha feita depois disso fica.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
static void escreve(const char *dir, const char *l) { char p[1200]; FILE *f; snprintf(p, sizeof p, "%s/ajustes.txt", dir); f = fopen(p, "w"); assert(f); fputs(l, f); fclose(f); }
int main(void) {
  char dir[1024]; snprintf(dir, sizeof dir, "%s/nuvio-descfonte-XXXXXX", nvt_dir()); assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1); dados_iniciar(dir);
  ajustes_dir(dir); assert(ajustes_descanso_fonte() == 2);                          // instalacao nova
  escreve(dir, "descansoFonteLocal 0\n"); ajustes_dir(dir); assert(ajustes_descanso_fonte() == 2);   // padrao antigo
  escreve(dir, "descansoFonteLocal 1\n"); ajustes_dir(dir); assert(ajustes_descanso_fonte() == 1);   // escolha antiga
  assert(definirValorDireto(AJ_DESCANSO_FONTE, 0)); assert(gravar());                // voltou ao Catalogo
  ajustes_dir(dir); assert(ajustes_descanso_fonte() == 0);
  escreve(dir, "descansoFonteVersaoLocal 1\ndescansoFonteLocal 0\n"); ajustes_dir(dir); assert(ajustes_descanso_fonte() == 0);
  puts("descanso_fonte_migra: ok"); return 0;
}
