// Nuvio 2.1 TV Material & Settings M1 contract tests:
// - Fresh install defaults & contorno-21.txt marker
// - 2.0 upgrade migration across main & profile files (preserving glass!)
// - UI list/cycling (Automatica <-> Solido), hidden legacy controls, outline unlock
// - Device backup restore normalizing vidroLocal 0 -> 2 on TV
// - SEGURO transitions for Material da interface
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void rmTree(const char *dir) {
  char cmd[1200];
  snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir);
  if (system(cmd) != 0) {}
}

int main(void) {
  char dir[NVT_MAX], p[1200], p2[1200], mc[1200];
  assert(layout_tv_ativo());

  // 1. Fresh install: glass Automatic (2), Contorno Off (1), contorno-21.txt created,
  //    explicit enable of Contorno survives restart.
  nvt_set(dir, sizeof dir, "/nuvio-mat-tv-aj-XXXXXX");
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  ajustes_dir(dir);
  assert(valor[AJ_VIDRO] == 2);
  assert(ajustes_vidro() == 1);
  assert(!ajustes_vidro_contorno() && valor[AJ_VIDRO_CONTORNO] == 1);
  {
    char *m = dados_ler("contorno-21.txt");
    assert(m && *m == '1');
    free(m);
  }
  assert(definirValorDireto(AJ_VIDRO_CONTORNO, 0) && gravar());
  ajustes_dir(dir);
  assert(ajustes_vidro_contorno() && valor[AJ_VIDRO_CONTORNO] == 0);
  rmTree(dir);

  // 2. 2.0 upgrade migration: glass was On (0), outline was On (0) or Auto (2)
  //    in main + profile p2, without contorno-21.txt.
  //    Migration resets Contorno to Off (1) across both files while preserving glass!
  nvt_set(dir, sizeof dir, "/nuvio-mat-tv-aj-XXXXXX");
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  snprintf(p, sizeof p, "%s/ajustes.txt", dir);
  snprintf(p2, sizeof p2, "%s/ajustes-p2.txt", dir);
  snprintf(mc, sizeof mc, "%s/contorno-21.txt", dir);
  unlink(mc);
  {
    FILE *f = fopen(p, "w");
    assert(f);
    fprintf(f, "idioma 0\nperformanceAutoVersaoLocal 1\nvidroLocal 0\nvidroContornoLocal 0\n"
               "homeLayoutLocal 2\nheroSectionEnabled 1\n");
    fclose(f);
    f = fopen(p2, "w");
    assert(f);
    fprintf(f, "vidroContornoLocal 2\n");
    fclose(f);
  }
  ajustes_dir(dir);
  assert(ajustes_vidro() == 1);
  assert(valor[AJ_VIDRO_CONTORNO] == 1 && !ajustes_vidro_contorno());
  assert(valor[AJ_HOME_LAYOUT] == 2 && valor[AJ_HERO] == 1);
  {
    char *m = dados_ler("contorno-21.txt");
    assert(m != NULL);
    free(m);
    char *raw = dados_ler("ajustes-p2.txt");
    assert(raw && strstr(raw, "vidroContornoLocal 1") && !strstr(raw, "homeLayoutLocal") && !strstr(raw, "heroSectionEnabled"));
    free(raw);
    int pv[AJ_N];
    char ptem[AJ_N];
    memcpy(pv, valorPadrao, sizeof pv);
    assert(perfilLerVetor(2, pv, ptem) == 1);
    assert(!ptem[AJ_HOME_LAYOUT] && !ptem[AJ_HERO]);
    ajustes_perfil_restaurar(2);
    assert(valor[AJ_HOME_LAYOUT] == 2 && valor[AJ_HERO] == 1 && valor[AJ_VIDRO_CONTORNO] == 1);
  }
  // Subsequent explicit enable after migration survives restart.
  assert(definirValorDireto(AJ_VIDRO_CONTORNO, 0) && gravar());
  ajustes_dir(dir);
  assert(valor[AJ_VIDRO_CONTORNO] == 0 && ajustes_vidro_contorno());
  rmTree(dir);

  // 3. UI cycling (Automatica <-> Solido), hidden controls, and outline unlock.
  nvt_set(dir, sizeof dir, "/nuvio-mat-tv-aj-XXXXXX");
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  ajustes_dir(dir);
  assert(!strcmp(rotuloOpcao(AJ_VIDRO), "Material da interface"));
  assert(nOpcoesLista(AJ_VIDRO) == 2);
  assert(ajOpcoesListaVal(AJ_VIDRO, 0) == 2);
  assert(ajOpcoesListaVal(AJ_VIDRO, 1) == 1);
  assert(ajOpcoesListaIdx(AJ_VIDRO, 2) == 0);
  assert(ajOpcoesListaIdx(AJ_VIDRO, 0) == 0);
  assert(ajOpcoesListaIdx(AJ_VIDRO, 1) == 1);
  assert(!ajOpcaoDisponivel(AJ_VIDRO_OPAC));
  assert(!ajOpcaoDisponivel(AJ_VIDRO_FOSCO));
  assert(!ajOpcaoDisponivel(AJ_VIDRO_QUALIDADE));
  assert(!ajOpcaoDisponivel(AJ_BORDA_FOCO));
  assert(ajustes_borda_foco() == 0);

  assert(valor[AJ_VIDRO] == 2);
  assert(!strcmp(textoValor(AJ_VIDRO), "Automática"));
  assert(!inativa(AJ_VIDRO_CONTORNO));
  assert(passoAdiante(AJ_VIDRO, 1) == 1);
  assert(definirValorDireto(AJ_VIDRO, 1));
  assert(!ajustes_vidro());
  assert(!strcmp(textoValor(AJ_VIDRO), "Sólido"));
  assert(inativa(AJ_VIDRO_CONTORNO));
  assert(passoAdiante(AJ_VIDRO, 1) == 2);
  assert(definirValorDireto(AJ_VIDRO, 2));
  assert(ajustes_vidro());
  assert(!inativa(AJ_VIDRO_CONTORNO));

  // Background option label for index 2 on TV is "Luz ambiente".
  valor[AJ_FUNDO] = 2;
  assert(!strcmp(textoValor(AJ_FUNDO), "Luz ambiente"));

  // 4. Device backup restore normalizes vidroLocal 0 -> 2 on TV and keeps
  //    contorno-21.txt in device markers.
  {
    const char *id = dados_aparelho_id();
    char devJson[512];
    assert(id && *id);
    valor[AJ_VIDRO] = 1;
    snprintf(devJson, sizeof devJson,
             "{\"c_devices_v1\":{\"%s\":{\"values\":{\"c_vidroLocal\":0,\"c_vidroContornoLocal\":0}}}}",
             id);
    assert(ajustesDeviceAplicar(devJson) >= 1);
    assert(valor[AJ_VIDRO] == 2 && valor[AJ_VIDRO_CONTORNO] == 0);
  }

  // 5. SEGURO tracks 1 -> 2 risk transition and ignores 0 <-> 2.
  assert(!nvVidro(1) && nvVidro(2) && nvVidro(0));
  ajustes_seguro_iniciar(0);
  valor[AJ_VIDRO] = 1;
  mudarValor(AJ_VIDRO, 1);
  assert(valor[AJ_VIDRO] == 2);
  assert(seguro_n_provisorias() >= 1);
  ajustes_definir_vidro(0);
  assert(valor[AJ_VIDRO] == 1);
  ajustes_definir_vidro(1);
  assert(valor[AJ_VIDRO] == 2 && seguro_n_provisorias() >= 1);
  seguro_encerrar();
  rmTree(dir);

  puts("material_tv_ajustes: ok");
  return 0;
}
