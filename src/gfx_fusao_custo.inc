// SONDA DE CUSTO DA FUSAO DO FUNDO DA HOME (luzDinEscolher), para A/B na TV. Incluida por
// gfx.c so com -DNV_LAB_FUSAO_CUSTO=1: nunca vai no produto. Troca a tela do app por uma
// cena fixa (fundo da Dinamica + duas luzes de tela cheia, arte sintetica), sem glReadPixels
// nem glFinish. O tempo sai nas linhas de sempre a cada 3 s: [gpu-tempo] med= e o fps.
//
//   build: ./gradlew ... -Pnuvio.fusaoCusto=1
//   adb shell setprop debug.nuvio.gputempo 1       (antes de abrir o app)
//   adb shell setprop debug.nuvio.fusaocusto s     separadas, 3 telas (a referencia)
//   adb shell setprop debug.nuvio.fusaocusto a     fusao antiga, 2 telas
//   adb shell setprop debug.nuvio.fusaocusto n     fusao seletiva, 2 telas
//   adb shell setprop debug.nuvio.fusaocusto 0     volta ao app
// 2a letra: g = fundo pelo corpo inteiro, o = opaco, t = tabela (padrao). 3a letra m = a cor
// muda a cada quadro (a separada refaz a tabela; a seletiva nao). Ex.: "ngm". No desktop, a
// variavel NUVIO_FUSAO_CUSTO. Intercalar a/n/n/a, 60 s cada, descartando os 6 s da troca;
// `via=` no log confirma a rota. Cena parada: nao deixar numa OLED.
int gfx_lab_fusao_custo(void) {
  static GLuint arte;
  static unsigned ger = ~0u, quadro;
  static char dito[8];
  const GfxRect caixa = { -200.0f, -200.0f, 2320.0f, 1480.0f };
  float topo[3] = { .06f, .02f, .12f };
  unsigned var = gfx_var_desligadas;
  char v[8] = "";
#ifdef NV_ANDROID
  char pv[PROP_VALUE_MAX] = "";
  if (__system_property_get("debug.nuvio.fusaocusto", pv) > 0) snprintf(v, sizeof v, "%.7s", pv);
#else
  { const char *e = getenv("NUVIO_FUSAO_CUSTO"); if (e) snprintf(v, sizeof v, "%.7s", e); }
#endif
  if (v[0] != 's' && v[0] != 'a' && v[0] != 'n') { dito[0] = 0; return 0; }
  if (ger != gfxCtxGen) {
    static unsigned char px[80 * 108 * 4];
    for (int i = 0; i < 80 * 108; i++) {
      int x = i % 108, y = i / 108;
      px[i * 4] = (unsigned char)(x * 2); px[i * 4 + 1] = (unsigned char)(y * 3);
      px[i * 4 + 2] = (unsigned char)((x + y) * 7); px[i * 4 + 3] = 255;
    }
    arte = gfx_tex_rgba_criar(108, 80, px);
    ger = gfxCtxGen;
    dito[0] = 0;
  }
  varMontar(PV_FUNDO); varMontar(PV_FUNDO_TAB);
  gfx_var_desligadas &= ~(1u << PV_FUNDO | 1u << PV_FUNDO_TAB);
  if (v[1] == 'g') gfx_var_desligadas |= 1u << PV_FUNDO | 1u << PV_FUNDO_TAB;
  if (v[1] == 'o') gfx_var_desligadas |= 1u << PV_FUNDO_TAB;
  if (v[1] && v[2] == 'm') topo[2] += (float)(quadro % 16u) * .0025f;
  quadro++;
  fusaoCustoAntiga = v[0] == 'a';
  gfx_fundo_din_desenhar(topo, .56f);
  if (v[0] == 's') gfx_ambiente_descarregar();
  gfx_arte_cover(caixa, arte, 1.35f, 0, 0, .105f / .895f);
  if (strcmp(dito, v)) {
    snprintf(dito, sizeof dito, "%s", v);
    printf("[fusao-custo] modo=%s via=%s\n", v, v[0] == 's' ? "separada" :
           progAtual == GFX_NMODOS + 2 + PV_N ? "analitica" : progAtual == GFX_LUZ_DIN ? "original" : "outra");
    fflush(stdout);
  }
  gfx_arte_cover(caixa, arte, 2.0f, 0, 0, .105f);
  fusaoCustoAntiga = 0;
  gfx_var_desligadas = var;
  return 1;
}
