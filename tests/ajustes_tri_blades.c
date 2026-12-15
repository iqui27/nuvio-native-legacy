// Palco blade stack contract (2.1, mockup claude-c): depth is read from state,
// every block opens as its own blade, Back restores the opener row, values
// change only on OK, and the stage sits where the mock puts it at each depth,
// measured in physical pixels across factory default, 100%x100%, 3x6 scale
// matrix, and fixed external rail. Isolated storage, no window, no network.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <unistd.h>

static void key(SDL_Keycode k) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  ajustes_evento(&e);
}
static void settle(void) { for (int i = 0; i < 240; i++) ajustes_atualizar(1.0f / 60.0f, 0); }
static int near(float a, float b) { return fabsf(a - b) < 1.5f; }
static int block(int sec, const char *title) {
  for (int i = secIni[sec] + 1; i < secFim(sec); i++)
    if (TELA[i].tipo == IT_ROT && !strcmp(TELA[i].titulo, title)) return i;
  return -1;
}
// Stage physical pixels (1920x1080): top max(119*G, 119*G + H/2 - (h + 270*G)/2 - 10*G).
static void stageG(float x, float w, float h, float G) {
  float s = ajustes_tamanho_ajustes();
  GfxRect p = triPalcoR();
  float px = p.x * s, py = p.y * s, pw = p.w * s, ph = p.h * s;
  float hp = 1080.0f - 148.0f * G;
  assert(near(px, x) && near(pw, w) && near(ph, h));
  assert(near(px + pw, NV_LAYOUT_REAL_W - 48.0f));
  assert(near(py, fmaxf(119.0f * G, 119.0f * G + hp * 0.5f - (h + 270.0f * G) * 0.5f - 10.0f * G)));
}
static void stage(float x, float w, float h) { stageG(x, w, h, ajEscalaBase()); }

// Check full physical-pixel Palco geometry across depths 0..3 for the active settings/text scale.
static void verifyDepthsPhysical(float expectX0) {
  float s = ajustes_tamanho_ajustes(), G = ajEscalaBase();
  float x0 = triX0() * s, xf = triXFim() * s;
  assert(triBladeLayout());
  assert(near(x0, expectX0) && near(xf, NV_LAYOUT_REAL_W - 48.0f));

  // Depth 0: index 380G
  triIrSecoes(); settle();
  assert(triProfundidade() == 0 && near(triSecR().w * s, 380.0f * G));
  assert(near(triSecR().y * s, 119.0f * G) && near(triSecR().h * s, 1080.0f - 148.0f * G));
  stageG(x0 + 431.0f * G, xf - x0 - 431.0f * G, fminf((xf - x0 - 431.0f * G) * 9.0f / 16.0f, 640.0f * G), G);

  // Depth 1: menu 380G, blade 0 500G
  triEntrar(AJS_APARENCIA); settle();
  assert(triProfundidade() == 1 && near(triSecR().w * s, 380.0f * G));
  assert(near(triIlha2R().x * s, x0 + 404.0f * G) && near(triIlha2R().w * s, 500.0f * G));
  assert(near(triIlha2R().y * s, 119.0f * G) && near(triIlha2R().h * s, 1080.0f - 148.0f * G));
  assert(near(triX0() * s + triU(128.0f) * s, x0 + 128.0f * G));   // breadcrumb align at depth >= 2
  assert(near(triU(53.0f) * s, 53.0f * G) && near(triU(56.0f) * s, 56.0f * G));
  stageG(x0 + 943.0f * G, xf - x0 - 943.0f * G, fminf((xf - x0 - 943.0f * G) * 9.0f / 16.0f, 640.0f * G), G);

  // Depth 2: menu 104G, blade 0 500G, blade 1 500G
  int cores = block(AJS_APARENCIA, "Cores e vidro");
  assert(cores >= 0);
  focar(cores); key(SDLK_RIGHT); settle();
  assert(triProfundidade() == 2 && near(triSecR().w * s, 104.0f * G));
  { TriPalcoGeom g; triPalcoGeomCalc(&g);
    assert(near(g.clip[0].x * s, x0 + 128.0f * G) && near(g.clip[0].w * s, 500.0f * G));
    assert(near(g.clip[1].x * s, x0 + 650.0f * G) && near(g.clip[1].w * s, 500.0f * G));
    assert(near(g.clip[0].y * s, 119.0f * G) && near(g.clip[0].h * s, 1080.0f - 148.0f * G)); }
  stageG(x0 + 1195.0f * G, xf - x0 - 1195.0f * G, fminf((xf - x0 - 1195.0f * G) * 9.0f / 16.0f, 640.0f * G), G);

  // Depth 3: menu 104G, blade 1 at x0+128G (500G), blade 2 at x0+650G (500G)
  focarOpcao(AJ_TEMA); key(SDLK_RETURN); settle();
  assert(triProfundidade() == 3 && uxEditor == 1 && triEditorBlade());
  { TriPalcoGeom g; triPalcoGeomCalc(&g);
    assert(near(g.clip[1].x * s, x0 + 128.0f * G) && near(g.clip[1].w * s, 500.0f * G));
    assert(near(g.clip[2].x * s, x0 + 650.0f * G) && near(g.clip[2].w * s, 500.0f * G)); }
  stageG(x0 + 1195.0f * G, xf - x0 - 1195.0f * G, fminf((xf - x0 - 1195.0f * G) * 9.0f / 16.0f, 640.0f * G), G);
  uxCancelar();
  triIrSecoes(); settle();
}

static void movimento(void) {
  int anim = valor[AJ_ANIM], atmos = valor[AJ_ATMOS];
  valor[AJ_ANIM] = 0;
  for (int hz = 30; hz <= 120; hz *= 2) {
    triIniciar();
    float dt = 1.0f / hz;
    for (int i = 0; i < hz/10; ++i) triProfAvancar(1, dt, 0);
    float antes = triProfF;
    float esp = (1.0f - exp2f(-1.5625f)) / (1.0f - 0.03125f);
    assert(fabsf(antes - esp) < .00001f);
    triProfAvancar(0, 0, 0);
    assert(triProfF == antes);
    triProfAvancar(0, dt, 0);
    assert(triProfF > 0 && triProfF < antes);
    // Chegada continua sem salto final de 3.1% em 320 ms.
    triIniciar();
    int passos = (int)floorf(0.320f * hz);
    for (int i = 0; i < passos; ++i) triProfAvancar(1, dt, 0);
    float penult = triProfF;
    triProfAvancar(1, dt, 0);
    assert(triProfF == 1.0f && 1.0f - penult < 0.01f);
    triProfAvancar(2, .32f, 0);
    assert(triProfF == 2);
    triProfAvancar(0, 0, 1);
    assert(triProfF == 0);

    ajMovReiniciar();
    valor[AJ_ATMOS] = 1;
    assert(aj2PilulaOn(AJ_ATMOS, 0) == 0);
    valor[AJ_ATMOS] = 0;
    for (int i = 0; i < hz/10; ++i) ajMovAtualizar(dt);
    antes = aj2PilulaOn(AJ_ATMOS, 1);
    assert(fabsf(antes - (1 - expf(-2.5f))) < .00001f);
    valor[AJ_ATMOS] = 1;
    ajMovAtualizar(dt);
    assert(aj2PilulaOn(AJ_ATMOS, 0) < antes && aj2PilulaOn(AJ_ATMOS, 0) > 0);
    valor[AJ_ANIM] = 1;
    assert(aj2PilulaOn(AJ_ATMOS, 0) == 0);
    valor[AJ_ANIM] = 0;
  }
  triCenaEscolher(AJS_REPRODUCAO, AJ_ATMOS, 0);
  triCenaEscolher(AJS_REPRODUCAO, AJ_DV, 0);
  triCenaTempo = triTempo(0, .055f, .22f, 0);
  float peso = triCenaF = anim_suave(triCenaTempo);
  triCenaEscolher(AJS_REPRODUCAO, AJ_ATMOS, 0);
  assert(fabsf(triCenaF + peso - 1) < .00001f && triCenaOp[1] == AJ_DV);
  triCenaEscolher(AJS_REPRODUCAO, AJ_DV, 1);
  assert(triCenaF == 1 && triCenaSec[1] == -2);
  triSheetModo = 1; triSheetOp = AJ_ATMOS;
  triModalAvancar(1, .16f, 0);
  assert(triModalTempo == .5f);
  assert(fabsf(ajModalFundoOpacidade(1) - (0.16f + 0.84f * (1.0f - anim_suave(0.5f)))) < 1e-4f);
  valor[AJ_ANIM] = 1;
  assert(ajModalFundoOpacidade(1) == 0.16f);
  valor[AJ_ANIM] = 0;
  triSheetModo = 0; triSheetOp = -1;
  triModalAvancar(0, .045f, 0);
  assert(triModalTempo == .25f);
  triModalAvancar(1, 0, 1);
  assert(triModalTempo == 1);
  ajModalSnap.tipo = AJ_MSNAP_CONF;
  triModalAvancar(0, .09f, 0);
  assert(fabsf(triModalTempo - .5f) < .0001f && ajModalSnap.tipo == AJ_MSNAP_CONF);
  // Durante a saida de 180 ms (modal == 0), o fundo retorna suavemente sem piscar 16% -> 100%.
  assert(fabsf(ajModalFundoOpacidade(0) - (0.16f + 0.84f * (1.0f - anim_suave(0.5f)))) < 1e-4f);
  valor[AJ_ANIM] = 1;
  assert(ajModalFundoOpacidade(0) == 1.0f);
  valor[AJ_ANIM] = 0;
  triModalAvancar(0, .09f, 0);
  assert(triModalTempo == 0 && ajModalSnap.tipo == AJ_MSNAP_NADA && ajModalFundoOpacidade(0) == 1.0f);
  triModalAvancar(1, 0, 1);
  ajModalSnap.tipo = AJ_MSNAP_SHEET;
  triModalAvancar(0, 0, 1);
  assert(triModalTempo == 0 && ajModalSnap.tipo == AJ_MSNAP_NADA);

  // Interruptor do Palco: acento do tema em on=1 e contraste WCAG >= 3:1 em todos os 12 temas
  // (incluindo Grafite #a6abb2 e Branco #F4F2EE) + acentos medios dinamicos.
  { int temaSalvo = valor[AJ_TEMA];
    float tr[3], kn[3], ic[3], ar, ag, ab;
    static const int temas[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 16, 17, 18, 19, 20, 21 };
    for (size_t i = 0; i < sizeof temas / sizeof temas[0]; i++) {
      valor[AJ_TEMA] = temas[i];
      ajustes_acento(&ar, &ag, &ab);
      float lumRel = triLumRel(ar, ag, ab);
      // on = 0: trilho neutro, botao claro, icone escuro, contraste WCAG >= 3:1.
      triInterruptorCores(0.0f, ar, ag, ab, tr, kn, ic);
      float trL0 = 0.299f * tr[0] + 0.587f * tr[1] + 0.114f * tr[2];
      float knL0 = 0.299f * kn[0] + 0.587f * kn[1] + 0.114f * kn[2];
      float icL0 = 0.299f * ic[0] + 0.587f * ic[1] + 0.114f * ic[2];
      assert(fabsf(tr[0] - 0.27f) < 1e-4f && knL0 > 0.90f && icL0 < 0.35f && knL0 - trL0 > 0.55f);
      assert(corviva_contraste(tr, kn) >= 3.0f && corviva_contraste(kn, ic) >= 3.0f);
      // on = 1: trilho exatamente no acento do tema + contraste WCAG >= 3:1.
      triInterruptorCores(1.0f, ar, ag, ab, tr, kn, ic);
      float knL1 = 0.299f * kn[0] + 0.587f * kn[1] + 0.114f * kn[2];
      float icL1 = 0.299f * ic[0] + 0.587f * ic[1] + 0.114f * ic[2];
      assert(fabsf(tr[0] - ar) < 1e-4f && fabsf(tr[1] - ag) < 1e-4f && fabsf(tr[2] - ab) < 1e-4f);
      assert(corviva_contraste(tr, kn) >= 3.0f && corviva_contraste(kn, ic) >= 3.0f);
      if (lumRel > 0.30f) {
        assert(knL1 < 0.20f && icL1 > 0.80f);
      } else {
        assert(knL1 > 0.95f && icL1 < 0.35f && knL1 - icL1 > 0.60f);
      }
      if (temas[i] == 11 || temas[i] == 0) assert(knL1 < 0.20f && corviva_contraste(tr, kn) >= 3.0f);
    }
    // Fronteira dinamica "Da arte" em torno de L = 0.30 (cinzas medios 0.55..0.72).
    static const float medios[] = { 0.55f, 0.58f, 0.60f, 0.66f, 0.72f };
    for (size_t i = 0; i < sizeof medios / sizeof medios[0]; i++) {
      float m = medios[i];
      triInterruptorCores(1.0f, m, m, m, tr, kn, ic);
      assert(corviva_contraste(tr, kn) >= 3.0f && corviva_contraste(kn, ic) >= 3.0f);
    }
    valor[AJ_TEMA] = temaSalvo;
  }
  valor[AJ_ANIM] = anim; valor[AJ_ATMOS] = atmos;
  triIniciar();
}

int main(void) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/nuvio-ajustes-blades-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(SDL_Init(SDL_INIT_TIMER) == 0);
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", dir); player_dir(dir); fontefalha_dir(dir);
  ajustes_iniciar(); assert(gravar());
  movimento();
  gfx_escala_txt_definir(ajustes_escala_texto());
  assert(triBladeLayout());
  float s = ajustes_tamanho_ajustes();
  float x0 = triX0() * s, xf = triXFim() * s;
  assert(near(x0, 45.0f) && near(xf, NV_LAYOUT_REAL_W - 48.0f));

  // Factory default: AJ_TAMANHO_AJUSTES=2 (100%) x AJ_ESCALA_TEXTO=2 (100%) -> s = 1.0, G = 1.0
  assert(valor[AJ_TAMANHO_AJUSTES] == 2 && valor[AJ_ESCALA_TEXTO] == 2);
  assert(fabsf(s - 1.0f) < 1e-4f && fabsf(ajEscalaBase() - 1.0f) < 1e-4f);
  verifyDepthsPhysical(45.0f);

  // Full 3x6 scale matrix (AJ_TAMANHO_AJUSTES 0..2 x AJ_ESCALA_TEXTO 0..5), incl. 100%x100%.
  {
    int antesT = valor[AJ_TAMANHO_AJUSTES], antesE = valor[AJ_ESCALA_TEXTO];
    for (int t = 0; t < 3; t++) {
      for (int e = 0; e < 6; e++) {
        valor[AJ_TAMANHO_AJUSTES] = t; valor[AJ_ESCALA_TEXTO] = e;
        gfx_escala_txt_definir(ajustes_escala_texto());
        verifyDepthsPhysical(45.0f);
      }
    }
    // Fixed external rail geometry across Padrão & Moderna homes (100%x100%).
    int antesHome = valor[AJ_HOME_LAYOUT], antesRail = valor[AJ_RAIL], antesMod = valor[AJ_RAIL_MODERNA], antesTopo = valor[AJ_MENU_TOPO];
    valor[AJ_TAMANHO_AJUSTES] = 2; valor[AJ_ESCALA_TEXTO] = 2;
    gfx_escala_txt_definir(ajustes_escala_texto());
    valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_PADRAO; valor[AJ_MENU_TOPO] = 0; valor[AJ_RAIL] = 1; valor[AJ_RAIL_MODERNA] = 1;
    assert(ajustes_rail_largura_fixa() > 0.0f);
    verifyDepthsPhysical(fmaxf(45.0f, ajustes_conteudo_x()));
    valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_MODERNA; valor[AJ_MENU_TOPO] = 0; valor[AJ_RAIL_MODERNA] = 0;
    assert(ajustes_rail_largura_fixa() > 0.0f);
    verifyDepthsPhysical(fmaxf(45.0f, ajustes_conteudo_x()));
    valor[AJ_HOME_LAYOUT] = antesHome; valor[AJ_RAIL] = antesRail; valor[AJ_RAIL_MODERNA] = antesMod; valor[AJ_MENU_TOPO] = antesTopo;
    valor[AJ_TAMANHO_AJUSTES] = antesT; valor[AJ_ESCALA_TEXTO] = antesE;
    gfx_escala_txt_definir(ajustes_escala_texto());
  }

  // Index: no blade at all, the wide stage (476 x 1396 x 640) under the chips.
  triIrSecoes(); settle();
  assert(triProfundidade() == 0 && near(triSecR().w * s, 380.0f));
  stage(x0 + 431.0f, xf - x0 - 431.0f, 640.0f);

  // Section (depth 1): every block is a drill row, even the two-option ones.
  triEntrar(AJS_APARENCIA); settle();
  assert(triProfundidade() == 1 && triIlha == TRI_LISTA);
  int cores = block(AJS_APARENCIA, "Cores e vidro"), fileiras = block(AJS_HOME, "Fileiras");
  assert(cores >= 0 && fileiras >= 0 && triTopico(cores) && triTopico(fileiras));
  stage(x0 + 943.0f, xf - x0 - 943.0f, (xf - x0 - 943.0f) * 9.0f / 16.0f);

  // Open: Right on the block opens its blade (depth 2); the menu condenses to 104.
  focar(cores); key(SDLK_RIGHT); settle();
  assert(triSubmenu == cores && triProfundidade() == 2 && near(triSecR().w * s, 104.0f));
  stage(x0 + 1195.0f, xf - x0 - 1195.0f, (xf - x0 - 1195.0f) * 9.0f / 16.0f);

  // Depth 3: OK on the accent opens the palette blade. Moving inside it only
  // previews; Back cancels and lands on the opener row.
  focarOpcao(AJ_TEMA);
  int tema = valor[AJ_TEMA];
  key(SDLK_RETURN); settle();
  assert(uxEditor == 1 && uxOp == AJ_TEMA && triProfundidade() == 3);
  key(SDLK_RIGHT); settle();
  assert(valor[AJ_TEMA] == tema && uxPendente != tema);
  key(SDLK_ESCAPE); settle();
  assert(!uxEditor && triProfundidade() == 2 && focoOp == AJ_TEMA && valor[AJ_TEMA] == tema);

  // Back closes the topic: depth 1, focus on the block row that opened it.
  key(SDLK_ESCAPE); settle();
  assert(triSubmenu < 0 && focoItem == cores && triProfundidade() == 1);
  // Back again: the index, on the same section.
  key(SDLK_ESCAPE); settle();
  assert(triProfundidade() == 0 && triIlha == TRI_SECOES && triSecFoco == AJS_APARENCIA);

  // Measuring this two-value choice while editor state is active must not
  // recurse through list geometry, whether this host fits it inline or not.
  focarOpcao(AJ_TELA_ABERTURA);
  assert(nValores(AJ_TELA_ABERTURA) == 2);
  {
    int depth = triProfundidade() + !ajEmLinha(AJ_TELA_ABERTURA);
    uxAbrirEditor(AJ_TELA_ABERTURA);
    assert(uxEditor == 1 && uxOp == AJ_TELA_ABERTURA);
    assert(triProfundidade() == depth);
  }
  uxCancelar();
  triIrSecoes(); settle();

  // Values change only on OK: Right on a switch does nothing, OK flips it.
  triEntrar(AJS_REPRODUCAO);
  int durante = block(AJS_REPRODUCAO, "Painel e informações");
  assert(durante >= 0);
  focar(durante); key(SDLK_RIGHT); assert(triSubmenu == durante);
  int sw = -1;
  for (int i = durante + 1; i < secFim(secAtual) && TELA[i].tipo == IT_OPC; i++)
    if (focavel(i) && ajTipo(TELA[i].op) == AJL_TOG && !inativa(TELA[i].op) && !soLeitura(TELA[i].op)) { sw = i; break; }
  assert(sw >= 0);
  focar(sw);
  int op = focoOp, v = valor[op];
  key(SDLK_RIGHT); assert(valor[op] == v && !uxEditor);
  key(SDLK_RETURN); assert(valor[op] != v);
  key(SDLK_RETURN); assert(valor[op] == v);

  // A utility route (Presets) is one blade deep.
  triUtilAbrir(TRI_U_PRESETS); settle();
  assert(triProfundidade() == 1);
  printf("PASS: Palco blades: depth, drill rows, Back restores focus, OK-only values, physical scale matrix + rail geometry\n");
  return 0;
}
