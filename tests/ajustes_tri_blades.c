// Palco columns contract (Fluxo 08, round 2): four fixed columns, depth read
// from state, Back restores the opener row, values change only on OK. Measured
// in physical pixels across factory default, 3x6 scale matrix, and fixed
// external rail. Isolated storage, no window, no network.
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
    if (triTopico(i) && !strcmp(TELA[i].titulo, title)) return i;
  return -1;
}
// Columns touch neither each other nor the margins, and the inspector keeps
// room for the preview. With room to spare the widths are the spec's.
static void columns(int nivel, float expectX0) {
  static const float W[2][3] = { { 400, 0, 640 }, { 88, 372, 604 } };
  float s = ajustes_tamanho_ajustes(), g = ajEscalaBase(), vao = 24.0f, x = expectX0;
  GfxRect c[4];
  int justo;
  r2Colunas(nivel, c);
  justo = c[3].w * s > 480.0f + 1.5f;   // the middle columns only yield to keep 480
  assert(c[3].w * s > 480.0f - 1.5f);
  for (int i = 0; i < 4; i++) {
    if (!nivel && i == 1) continue;
    assert(near(c[i].x * s, x));
    if (i < 3 && justo) assert(near(c[i].w * s, W[!!nivel][i] * g));
    assert(near(c[i].y * s, c[0].y * s) && near(c[i].h * s, c[0].h * s));
    x += c[i].w * s + vao;
  }
  assert(near((c[3].x + c[3].w) * s, NV_LAYOUT_REAL_W - 48.0f));
  assert((c[0].y + c[0].h) * s < 1080.0f);
}
static void verifyDepths(float expectX0) {
  assert(triBladeLayout() && near(triX0() * ajustes_tamanho_ajustes(), expectX0));
  triIrSecoes(); settle();
  assert(triProfundidade() == 0 && r2Nivel() == 0); columns(0, expectX0);
  triEntrar(AJS_REPRODUCAO); settle();
  assert(r2Nivel() == 1); columns(1, expectX0);
  int fonte = block(AJS_REPRODUCAO, "Escolha da fonte"), regras = block(AJS_REPRODUCAO, "Regras principais");
  assert(fonte >= 0 && regras > fonte && TELA[fonte].tipo == IT_SUB);
  focar(fonte); key(SDLK_RIGHT); settle();
  assert(triPai == fonte && r2Nivel() == 2 && focoItem == regras); columns(2, expectX0);
  key(SDLK_RIGHT); settle();
  assert(triSubmenu == regras && r2Nivel() == 3); columns(3, expectX0);
  key(SDLK_ESCAPE); assert(r2Nivel() == 2 && focoItem == regras);
  key(SDLK_ESCAPE); assert(r2Nivel() == 1 && focoItem == fonte);
  triIrSecoes(); settle();
}
// The focus plate: 95% in 119 ms, no overshoot, snaps on OK and when reduced.
static void placa(void) {
  int anim = valor[AJ_ANIM];
  valor[AJ_ANIM] = 0;
  for (int hz = 30; hz <= 120; hz *= 2) {
    float ini, alvo, ant, dt = 1.0f / hz;
    triIrSecoes(); triSecFoco = 0; settle();
    ini = r2Placa; key(SDLK_DOWN); r2AlvoPlaca(&alvo, &(int){0});
    assert(alvo > ini);
    ant = ini;
    for (int i = 0; i < (int)ceilf(0.119f * hz); i++) {
      ajustes_atualizar(dt, 0);
      assert(r2Placa >= ant && r2Placa <= alvo); ant = r2Placa;
    }
    assert((r2Placa - ini) / (alvo - ini) > 0.94f);
    key(SDLK_DOWN); r2AlvoPlaca(&alvo, &(int){0});
    assert(r2Placa < alvo); r2PlacaChegar(); assert(r2Placa == alvo);
  }
  valor[AJ_ANIM] = 1;
  key(SDLK_UP); ajustes_atualizar(1.0f / 60, 0);
  { float alvo; int d; r2AlvoPlaca(&alvo, &d); assert(r2Placa == alvo); }
  valor[AJ_ANIM] = anim;
}

static void movimento(void) {
  int anim = valor[AJ_ANIM], atmos = valor[AJ_ATMOS];
  valor[AJ_ANIM] = 0;
  for (int hz = 30; hz <= 120; hz *= 2) {
    triIniciar();
    float dt = 1.0f / hz;
    ajMovReiniciar();
    valor[AJ_ATMOS] = 1;
    assert(aj2PilulaOn(AJ_ATMOS, 0) == 0);
    valor[AJ_ATMOS] = 0;
    for (int i = 0; i < hz/10; ++i) ajMovAtualizar(dt);
    float antes = aj2PilulaOn(AJ_ATMOS, 1);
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
  triModalAvancar(1, .16f, 0);
  assert(triModalTempo == .5f);
  triModalAvancar(0, .045f, 0);
  assert(triModalTempo == .25f);
  triModalAvancar(1, 0, 1);
  assert(triModalTempo == 1);
  triModalAvancar(0, .18f, 0);
  assert(triModalTempo == 0);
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
  placa();
  gfx_escala_txt_definir(ajustes_escala_texto());
  assert(triBladeLayout());
  float s = ajustes_tamanho_ajustes();
  float x0 = triX0() * s, xf = triXFim() * s;
  assert(near(x0, 48.0f) && near(xf, NV_LAYOUT_REAL_W - 48.0f));

  // Factory default: AJ_TAMANHO_AJUSTES=2 (100%) x AJ_ESCALA_TEXTO=2 (100%) -> s = 1.0, G = 1.0
  assert(valor[AJ_TAMANHO_AJUSTES] == 2 && valor[AJ_ESCALA_TEXTO] == 2);
  assert(fabsf(s - 1.0f) < 1e-4f && fabsf(ajEscalaBase() - 1.0f) < 1e-4f);
  verifyDepths(48.0f);

  // Full 3x6 scale matrix (AJ_TAMANHO_AJUSTES 0..2 x AJ_ESCALA_TEXTO 0..5), incl. 100%x100%.
  {
    int antesT = valor[AJ_TAMANHO_AJUSTES], antesE = valor[AJ_ESCALA_TEXTO];
    for (int t = 0; t < 3; t++) {
      for (int e = 0; e < 6; e++) {
        valor[AJ_TAMANHO_AJUSTES] = t; valor[AJ_ESCALA_TEXTO] = e;
        gfx_escala_txt_definir(ajustes_escala_texto());
        verifyDepths(48.0f);
      }
    }
    // Fixed external rail geometry across Padrão & Moderna homes (100%x100%).
    int antesHome = valor[AJ_HOME_LAYOUT], antesRail = valor[AJ_RAIL], antesMod = valor[AJ_RAIL_MODERNA], antesTopo = valor[AJ_MENU_TOPO];
    valor[AJ_TAMANHO_AJUSTES] = 2; valor[AJ_ESCALA_TEXTO] = 2;
    gfx_escala_txt_definir(ajustes_escala_texto());
    valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_PADRAO; valor[AJ_MENU_TOPO] = 0; valor[AJ_RAIL] = 1; valor[AJ_RAIL_MODERNA] = 1;
    assert(ajustes_rail_largura_fixa() > 0.0f);
    verifyDepths(fmaxf(48.0f, ajustes_conteudo_x()));
    valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_MODERNA; valor[AJ_MENU_TOPO] = 0; valor[AJ_RAIL_MODERNA] = 0;
    assert(ajustes_rail_largura_fixa() > 0.0f);
    verifyDepths(fmaxf(48.0f, ajustes_conteudo_x()));
    valor[AJ_HOME_LAYOUT] = antesHome; valor[AJ_RAIL] = antesRail; valor[AJ_RAIL_MODERNA] = antesMod; valor[AJ_MENU_TOPO] = antesTopo;
    valor[AJ_TAMANHO_AJUSTES] = antesT; valor[AJ_ESCALA_TEXTO] = antesE;
    gfx_escala_txt_definir(ajustes_escala_texto());
  }

  // Section (depth 1): every block is a drill row, even the two-option ones.
  triEntrar(AJS_APARENCIA); settle();
  assert(triProfundidade() == 1 && triIlha == TRI_LISTA);
  int cores = block(AJS_APARENCIA, "Cores e vidro"), fileiras = block(AJS_HOME, "Fileiras");
  assert(cores >= 0 && fileiras >= 0 && triTopico(cores) && triTopico(fileiras));

  // Open: Right on the block opens its functions (depth 2).
  focar(cores); key(SDLK_RIGHT); settle();
  assert(triSubmenu == cores && triProfundidade() == 2);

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
