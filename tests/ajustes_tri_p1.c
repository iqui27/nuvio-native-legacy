// Three-island Settings, review P1s (2.1): the portrait section rail, pointer
// targets on the utility routes, utility lists that scroll with the focus and
// the parental chooser without the inspector. Hidden GL window, real draw,
// isolated storage, no network. Every check prints PASS/FAIL; exit 1 on FAIL.

#include "../src/ajustes.c"
#include "nvtmp.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <unistd.h>

static int falhas;
static const char *dirPng;   // argv[1]: saves a PNG per scene (review evidence)
static SDL_Window *win;
static int telaW = 1920, telaH = 1080;
static Uint32 relogio = 1000;
static Uint32 agora(void) { return relogio; }
static void confere(int ok, const char *msg) { printf("%s: %s\n", ok ? "PASS" : "FAIL", msg); falhas += !ok; }
static void key(SDL_Keycode k) { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; ajustes_evento(&e); }
static void quadros(int n) {
  for (int i = 0; i < n; i++) {
    SDL_PumpEvents(); txt_novo_quadro(); gfx_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    glClearColor(.025f, .025f, .03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    ponteiro_quadro(relogio);
    ajustes_atualizar(1.0f / 60, relogio); ajustes_desenhar(relogio);
    ponteiro_desenhar(); relogio += 16;
  }
}
static void png(const char *nome) {
  unsigned char *px; SDL_Surface *sf; char path[1024];
  if (!dirPng) return;
  px = malloc((size_t)telaW * telaH * 4); sf = SDL_CreateRGBSurfaceWithFormat(0, telaW, telaH, 32, SDL_PIXELFORMAT_RGBA32);
  assert(px && sf);
  glReadPixels(0, 0, telaW, telaH, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int y = 0; y < telaH; y++) memcpy((char *)sf->pixels + y * sf->pitch, px + (size_t)(telaH - 1 - y) * telaW * 4, (size_t)telaW * 4);
  snprintf(path, sizeof path, "%s/%s.png", dirPng, nome);
  assert(IMG_SavePNG(sf, path) == 0); SDL_FreeSurface(sf); free(px);
}
// One square hidden window (1920 x 1920): the layout only moves the viewport,
// so portrait draws on a 1080 x 1920 target without resizing the window
// (SDL applies a resize of a hidden window late and the scissor lagged).
static void tela(int w, int h) {
  telaW = w; telaH = h;
  layout_tela_definir(w, h);   // first: gfx_tamanho_alvo reads NV_TELA_W/H for its projection
  glViewport(0, 0, w, h); gfx_tamanho_alvo(w, h); ponteiro_teste_janela(w, h);
}
static void clique(float x, float y) {
  SDL_Event e; SDL_zero(e);
  e.type = SDL_MOUSEBUTTONDOWN; e.button.button = SDL_BUTTON_LEFT; e.button.x = (int)x; e.button.y = (int)y;
  ponteiro_evento(&e, ajustes_evento);
  e.type = SDL_MOUSEBUTTONUP; relogio += 60;
  ponteiro_evento(&e, ajustes_evento);
  quadros(8);
}
static void clicar(const PonteiroAlvo *a) { clique(a->x + a->w * 0.5f, a->y + a->h * 0.5f); }
// A finger drag through the pointer (Mobile: captured by the registered scroll region).
static void dedo(Uint32 tipo, float x, float y) {
  SDL_Event e; SDL_zero(e);
  e.type = tipo; e.tfinger.touchId = 1; e.tfinger.fingerId = 1;
  e.tfinger.x = x / NV_TELA_W; e.tfinger.y = y / NV_TELA_H;
  ponteiro_evento(&e, ajustes_evento);
}
static void arrastar(float x0, float y0, float x1, float y1) {
  dedo(SDL_FINGERDOWN, x0, y0); relogio += 40;
  for (int i = 1; i <= 20; i++) { dedo(SDL_FINGERMOTION, x0 + (x1 - x0) * i / 20.0f, y0 + (y1 - y0) * i / 20.0f); relogio += 40; }
  dedo(SDL_FINGERUP, x1, y1); relogio += 40;
  quadros(40);
}
static const PonteiroAlvo *secao(int a) {
  const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) if ((v[i].focar == triPontSecao || v[i].ativar == triPontSecaoAbrir) && v[i].a == a) return &v[i];
  return NULL;
}
static int visivelEm(const PonteiroAlvo *a, float topo, float base) { return a && a->y >= topo - 1.0f && a->y + a->h <= base + 1.0f; }
// Targets whose centre lies inside a virtual rect of the screen (real = virtual x scale).
static int dentro(const PonteiroAlvo *v, GfxRect r) {
  float s = ajustes_tamanho_ajustes(), cx = v->x + v->w * 0.5f, cy = v->y + v->h * 0.5f;
  return cx >= r.x * s && cx <= (r.x + r.w) * s && cy >= r.y * s && cy <= (r.y + r.h) * s;
}
// So alvos que fazem alguma coisa: o anteparo (focar e ativar NULL) nao conta.
static int listar(GfxRect r, const PonteiroAlvo **out, int max) {
  const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v), k = 0;
  for (int i = 0; i < n && k < max; i++) if ((v[i].focar || v[i].ativar) && dentro(&v[i], r)) out[k++] = &v[i];
  // by y then x, so "the 3rd from the top" means something
  for (int i = 1; i < k; i++) for (int j = i; j > 0 && (out[j]->y < out[j-1]->y || (out[j]->y == out[j-1]->y && out[j]->x < out[j-1]->x)); j--) { const PonteiroAlvo *t = out[j]; out[j] = out[j-1]; out[j-1] = t; }
  return k;
}
static const PonteiroAlvo *linha(GfxRect r, int a) {
  const PonteiroAlvo *v[64]; int n = listar(r, v, 64);
  for (int i = 0; i < n; i++) if (v[i]->a == a && v[i]->focar != triPontChip && v[i]->focar != triPontSecao && v[i]->focar != ajPonteiroItem) return v[i];
  return NULL;
}

// Na TV os utilitarios sao a folha: os alvos dela cobrem a tela e a linha em foco
// tem de caber inteira na janela que rola, acima das acoes.
static GfxRect folhaTela(void) { float s = ajustes_tamanho_ajustes(); return (GfxRect){ 0, 0, NV_TELA_W / s, NV_TELA_H / s }; }
// The sheet box in virtual units (it scales by its own factor, tfEscala).
static GfxRect folhaCaixa(void) {
  float k = tfEscala(&ajFolha, tfCena(&ajFolha)) / ajustes_tamanho_ajustes();
  return (GfxRect){ ajFolha.cx.x * k, ajFolha.cx.y * k, ajFolha.cx.w * k, ajFolha.cx.h * k };
}
static int focoNaFolha(void) {
  const TfCena *c = tfCena(&ajFolha); const TfCmd *r; float y;
  if (!ajFolha.aberta || c->rola < 0 || !c->ft || !c->fRola) return 0;
  r = &c->c[c->rola]; y = c->f.y - r->r.y;
  return y >= ajFolha.rol - 1.0f && y + c->f.h <= ajFolha.rol + r->r.h + 1.0f;
}

// Portrait uses a grouped section list and opens each section as a page.
static void retrato(void) {
  const PonteiroAlvo *v; int n, secoes = 0; float y0 = -1; int mesmaLinha = 1;
  layout_modo_definir(1); tela(1080, 1920);
  assert(ajRetrato());
  triIniciar(); triSecFoco = 0; focarSecao(0);
  quadros(30); png("p1-retrato-faixa");
  n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) if (v[i].ativar == triPontSecaoAbrir) { secoes++; if (y0 < 0) y0 = v[i].y; else if (v[i].y != y0) mesmaLinha = 0; }
  confere(secoes >= 3 && !mesmaLinha, "Portrait: sections register vertical list targets");
  key(SDLK_DOWN); confere(triIlha == TRI_SECOES && triSecFoco == 1 && secAtual == 1, "Portrait: Down selects next section");
  key(SDLK_UP); confere(triIlha == TRI_SECOES && triSecFoco == 0 && !sair, "Portrait: Up selects previous section");
  key(SDLK_RETURN); confere(triIlha == TRI_LISTA && secAtual == 0 && focoOp >= 0, "Portrait: OK opens section page");   // c526959cc: Right no longer opens on the phone
  quadros(30); png("p1-retrato-lista");
  key(SDLK_UP); confere(triIlha == TRI_SECOES && triSecFoco == 0, "Retrato: Cima da 1a linha volta a faixa");
  key(SDLK_UP); confere(triIlha == TRI_CHIPS, "Retrato: Cima da faixa vai aos chips");
  key(SDLK_DOWN); confere(triIlha == TRI_SECOES, "Retrato: Baixo dos chips volta a faixa");
  quadros(30);
  n = ponteiro_teste_lista(&v);
  // A click focuses and the pointer delivers OK right after (ponteiro.c): one click opens.
  { const PonteiroAlvo *alvo = NULL; for (int i = 0; i < n; i++) if (v[i].ativar == triPontSecaoAbrir && v[i].a == 2) alvo = &v[i];
    confere(alvo != NULL, "Retrato: a 3a secao tem alvo");
    if (alvo) { clicar(alvo); confere(triIlha == TRI_LISTA && secAtual == 2 && triSecFoco == 2, "Retrato: toque na secao abre a lista dela"); } }
  // The grouped list scrolls vertically to its last section.
  triIrSecoes(); for (int i = 0; i < nSecoes; i++) key(SDLK_DOWN); quadros(40); png("p1-retrato-faixa-fim");
  n = ponteiro_teste_lista(&v);
  { const PonteiroAlvo *alvo = NULL; for (int i = 0; i < n; i++) if (v[i].ativar == triPontSecaoAbrir && v[i].a == nSecoes) alvo = &v[i];
    confere(triSecFoco == nSecoes && alvo && alvo->y + alvo->h <= TRI_BASE * ajustes_tamanho_ajustes(), "Portrait: grouped list scrolls to last section"); }
  layout_modo_definir(0); tela(1920, 1080);
  sair = 0;
}

// P1-2: presets, review and parental rows, pills and the parental choices are targets.
static void alvosUtil(void) {
  const PonteiroAlvo *v[64], *a; int n;
  triIniciar(); triUtilAbrir(TRI_U_PRESETS); quadros(30); png("p1-presets");
  n = listar(folhaTela(), v, 64);
  confere(n >= TRI_PRESET_N + 1, "Presets: linhas e pilula registram alvos");
  valor[AJ_DET_BLUR_NAO_VISTOS] = 1; valor[AJ_PAUSA_ELENCO] = 1; valor[AJ_HERO_TRAILER] = 1;
  a = linha(folhaTela(), 2);
  confere(a != NULL, "Presets: a 3a linha tem alvo");
  if (a) { clicar(a); confere(triUtilLinhaVolta == 2 && triUtil == TRI_U_REVISAO, "Presets: toque na linha abre a previa desse preset"); }
  // Review: a pergunta da TV so tem as duas acoes como alvo (FA15K); as linhas so rolam.
  if (triUtil != TRI_U_REVISAO) { assert(triPresetPreparar(2)); triUtilAbrir(TRI_U_REVISAO); triUtilVolta = TRI_U_PRESETS; }
  quadros(30);
  n = listar(folhaTela(), v, 64);
  confere(n == 2, "Revisao: so as duas acoes registram alvo");
  if (n >= 2) { clicar(v[n - 1]); confere(triUtil == TRI_U_PRESETS && valor[AJ_HERO_TRAILER] == 1, "Revisao: toque em Manter volta sem mudar nada"); }
  assert(triPresetPreparar(2)); triUtilAbrir(TRI_U_REVISAO); triUtilVolta = TRI_U_PRESETS; quadros(30);
  n = listar(folhaTela(), v, 64);
  if (n >= 2) { clicar(v[n - 2]); confere(triUtil == TRI_U_PRESETS && valor[AJ_HERO_TRAILER] == 0, "Revisao: toque em Aplicar aplica o preset"); }
  quadros(20);
  n = listar(folhaTela(), v, 64);
  if (n) { clicar(v[n - 1]); confere(ajPenSaveKeyboard, "Presets: toque na pilula abre o nome do preset novo"); }
  key(SDLK_ESCAPE); quadros(5); key(SDLK_ESCAPE); quadros(5); if (triUtil) key(SDLK_ESCAPE); assert(!triUtil);
  // Parental rows and the chooser in the inspector
  perfil_regras_amostra(); triSecFoco = nSecoes; triEntrar(nSecoes); quadros(30);
  // 22/12/2026 (IpV4e, f5mqg): two entries; the time rules live in "Limites".
  confere(pgParGrupo == -1 && linha(triIlha2R(), -21) != NULL, "Parental: a entrada Limites tem alvo");
  a = linha(triIlha2R(), -21); if (a) clicar(a);
  confere(pgParGrupo == 1, "Parental: toque em Limites abre os limites");
  quadros(60);
  a = linha(triIlha2R(), -40 - TRI_P_TEMPO);
  confere(a != NULL, "Parental: a linha Tempo de tela tem alvo");
  if (a) { clicar(a); confere(triLinha == TRI_P_TEMPO && ajPenParentEditor == PR_TEMPO, "Parental: toque na linha abre a escolha dela"); }
  if (ajPenParentEditor != PR_TEMPO) ajPenParentOpen(PR_TEMPO);
  quadros(30); png("p1-parental-escolha");
  n = listar(triInspR(), v, 64);
  confere(n >= 7, "Parental: as escolhas na ilha 3 registram alvos");
  if (n >= 7) { clicar(v[2]); confere(ajPenParentEditor < 0 && perfil_regra(ajPenParentProfile(), PR_TEMPO) == 60, "Parental: toque na 3a escolha grava 60 min"); }
  if (ajPenParentEditor >= 0) key(SDLK_ESCAPE);
  key(SDLK_ESCAPE); confere(triUtil == TRI_U_PARENTAL && pgParGrupo == -1, "Parental: Voltar dos limites devolve as duas entradas");
  key(SDLK_ESCAPE); assert(!triUtil);
}

// P1-3: a long review list scrolls so the focused row stays visible.
static void rolagem(void) {
  triIniciar(); rvN = 0;
  for (int op = 0; op < AJ_N && rvN < 30; op++)
    if (triMutavel(op) && ajOpcaoDisponivel(op)) { rvOps[rvN] = op; rvAntes[rvN] = valor[op]; rvDepois[rvN] = valor[op]; rvN++; }
  assert(rvN == 30);
  triUtilAbrir(TRI_U_REVISAO); triUtilVolta = 0; triLinha = 29; quadros(120); png("p1-revisao-rolada");
  confere(focoNaFolha(), "Revisao longa: a ultima linha em foco e visivel, acima das acoes");
  confere(ajFolha.rol > 100.0f, "Revisao longa: a lista rolou ate o foco");
  triLinha = 0; quadros(120);
  confere(ajFolha.rol < 1.0f, "Revisao longa: volta ao topo com a 1a linha em foco");
  confere(focoNaFolha(), "Revisao longa: a 1a linha volta a ser visivel");
  key(SDLK_ESCAPE); triUtil = 0; triIlha = TRI_SECOES; rvN = 0;
}

// P1-4: in "Lista" (22/12/2026: same islands on the TV) the parental chooser still
// appears, in the inspector.
static void escolhaSemInspetor(void) {
  const PonteiroAlvo *v[64]; int n;
  valor[AJ_LAYOUT_AJUSTES] = 1; assert(triBladeLayout() && pgLista() && triTemInsp());
  triIniciar(); triSecFoco = nSecoes; triEntrar(nSecoes); pgParGrupo = 1; triLinha = TRI_P_TEMPO; quadros(20);
  ajPenParentOpen(PR_TEMPO); assert(ajPenParentEditor == PR_TEMPO); quadros(30); png("p1-lista-parental-escolha");
  n = listar(triInspR(), v, 64);
  confere(n >= 7, "Lista: a escolha parental aparece no inspetor (7 alvos)");
  if (n >= 7) { clicar(v[3]); confere(ajPenParentEditor < 0 && perfil_regra(ajPenParentProfile(), PR_TEMPO) == 90, "Lista: toque na 4a escolha grava 90 min"); }
  confere(triLinha == TRI_P_TEMPO && triUtil == TRI_U_PARENTAL, "Lista: a linha parental por baixo nao recebe o toque");
  if (ajPenParentEditor >= 0) key(SDLK_ESCAPE);
  key(SDLK_ESCAPE); key(SDLK_ESCAPE); assert(!triUtil); valor[AJ_LAYOUT_AJUSTES] = 0;
}

// Re-review P1 (a): the portrait rail and the long route lists scroll by finger;
// the last section and the last control are reached by touch alone.
static void toque(void) {
  const PonteiroAlvo *a, *v[64]; int n;
  layout_modo_definir(1); tela(1080, 1920); assert(ajRetrato() && ajTelaCheia());
  triIniciar(); triSecRolY = triSecRolYAlvo = 0; triSecFoco = 0; focarSecao(0); quadros(30);
  a = secao(nSecoes);
  confere(!a || a->y > secao(0)->y, "Touch: sections run vertically before dragging");
  a = secao(0); assert(a);
  // Swipe the grouped list until its final section is visible.
  { int k;
    for (k = 0; k < 8; k++) { a = secao(nSecoes); if (a && a->y + a->h <= TRI_BASE * ajustes_tamanho_ajustes()) break; arrastar(540.0f, 1500.0f, 540.0f, 500.0f); } }
  png("p1-retrato-faixa-arrastada");
  a = secao(nSecoes);
  confere(a && a->y >= 0.0f && a->y + a->h <= TRI_BASE * ajustes_tamanho_ajustes(), "Touch: vertical drag reveals last section");
  if (a) { clicar(a); confere(triUtil == TRI_U_PARENTAL, "Toque: a ultima secao abre pelo toque"); }
  // parental: the last control by touch
  quadros(20);
  a = linha(triIlha2R(), TRI_P_N - 1);
  confere(a != NULL, "Toque: a ultima linha parental tem alvo");
  if (a) { clicar(a); /* 22/12/2026: o perfil e a 1a linha dos limites */ confere(ajPenParentEditor == PR_FILMES, "Toque: a ultima linha parental abre pelo toque"); key(SDLK_ESCAPE); quadros(5); }
  key(SDLK_ESCAPE); quadros(5); if (triUtil) key(SDLK_ESCAPE); quadros(5);
  // a 30-row review: the last row only by dragging the list
  rvN = 0;
  for (int op = 0; op < AJ_N && rvN < 30; op++)
    if (triMutavel(op) && ajOpcaoDisponivel(op)) { rvOps[rvN] = op; rvAntes[rvN] = valor[op]; rvDepois[rvN] = valor[op]; rvN++; }
  assert(rvN == 30);
  triUtilAbrir(TRI_U_REVISAO); triUtilVolta = 0; quadros(40);
  n = listar(triIlha2R(), v, 64); assert(n >= 2);
  { float pilula = v[n - 1]->y, topo = v[0]->y;
    a = linha(triIlha2R(), 29);
    confere(!visivelEm(a, topo, pilula), "Toque: antes do arrasto a linha 30 da previa esta fora da janela");
    arrastar(540.0f, 1500.0f, 540.0f, 200.0f); arrastar(540.0f, 1500.0f, 540.0f, 200.0f);
    png("p1-retrato-revisao-arrastada");
    a = linha(triIlha2R(), 29);
    confere(visivelEm(a, topo, pilula), "Toque: o arrasto na previa traz a linha 30 para a janela");
    if (a) { clicar(a); confere(triUtil == TRI_U_REVISAO && triLinha == 29 && triAcao == 1, "Toque: a linha 30 responde ao toque (seleciona Aplicar, nao aplica)"); } }
  rvN = 0; triUtil = 0; triIlha = TRI_SECOES;
  layout_modo_definir(0); tela(1920, 1080); sair = 0;
}
// Re-review P1 (b): "Different from the standard" keeps the focused row inside the
// island, above the action pills, at 100% Settings scale.
static void difJanela(void) {
  const PonteiroAlvo *v[64], *a; int n, antes[AJ_N], feitos = 0;
  memcpy(antes, valor, sizeof antes);
  valor[AJ_TAMANHO_AJUSTES] = 2; valor[AJ_ESCALA_TEXTO] = 2;
  gfx_escala_txt_definir(ajustes_escala_texto());
  ajEscalaTestePct = 100; assert(ajustes_tamanho_ajustes() == 1.0f);   // the supported 100%x100% scale
  for (int i = secIni[0] + 1; i < secFim(0) && feitos < 16; i++) {
    int op = TELA[i].tipo == IT_OPC ? TELA[i].op : -1;
    if (op < 0 || !triMutavel(op) || !ajOpcaoDisponivel(op) || uxDiferente(op) || OPCOES[op].tipo != OP_ESCOLHA || nValores(op) < 2) continue;
    valor[op] = (valorPadrao[op] + 1) % nValores(op); if (uxDiferente(op)) feitos++;
  }
  assert(feitos == 16);
  triIniciar(); triUtilAbrir(TRI_U_DIF); quadros(30);
  assert(uxNDifs >= 16);
  for (int i = 0; i < 12; i++) key(SDLK_DOWN);
  quadros(60); png("p1-diferentes-linha13");
  n = listar(folhaTela(), v, 64); assert(n >= 2);
  { float pilula = v[n - 1]->y;
    a = NULL; for (int i = 0; i < n; i++) if (v[i]->focar == afPontFocar && !v[i]->b && v[i]->a == uxDifFoco) a = v[i];
    confere(uxDifFoco == 12 && a != NULL, "Diferentes: a 13a linha em foco tem alvo");
    confere(focoNaFolha() && a && a->y + a->h <= pilula + 1.0f, "Diferentes: a linha em foco fica dentro da folha, acima das acoes");
    for (int i = 0; i < 12; i++) key(SDLK_UP);
    quadros(60);
    n = listar(folhaTela(), v, 64);
    a = NULL; for (int i = 0; i < n; i++) if (v[i]->focar == afPontFocar && !v[i]->b && v[i]->a == 0) a = v[i];
    confere(uxDifFoco == 0 && focoNaFolha() && a && a->y + a->h <= pilula + 1.0f, "Diferentes: de volta ao topo a 1a linha esta visivel"); }
  key(SDLK_ESCAPE); quadros(5);
  memcpy(valor, antes, sizeof antes); ajEscalaTestePct = 0;
  gfx_escala_txt_definir(ajustes_escala_texto());
}
// A real finger tap on a target (FINGERDOWN/UP through the pointer).
static void tocar(const PonteiroAlvo *a) {
  float x = a->x + a->w * 0.5f, y = a->y + a->h * 0.5f;
  dedo(SDL_FINGERDOWN, x, y); relogio += 60; dedo(SDL_FINGERUP, x, y); relogio += 60; quadros(10);
}
static const PonteiroAlvo *alvoInline(int op, int diferenteDe) {
  const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) if (v[i].ativar == ajToqueInlineValor && v[i].b == op && v[i].a != diferenteDe) return &v[i];
  return NULL;
}
static const PonteiroAlvo *alvoAtivar(PonteiroFn fn) {
  const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) if (v[i].ativar == fn) return &v[i];
  return NULL;
}
// Re-review 3, P1 (a): on the phone the values of an inline editor (palette,
// segmented choice) are touch targets; a tap changes the draft, Confirm saves.
static void inlineToque(void) {
  int ops[2] = { AJ_TEMA, -1 }, antes[AJ_N];
  memcpy(antes, valor, sizeof antes);
  layout_modo_definir(1); tela(1080, 1920); assert(ajTelaCheia());   // pick the op in the layout under test
  for (int i = 0; i < AJ_N_TELA && ops[1] < 0; i++)
    if (TELA[i].tipo == IT_OPC && TELA[i].op != AJ_TEMA && ajSegmentada(TELA[i].op) && triDisponivel(TELA[i].op) && !inativa(TELA[i].op)) ops[1] = TELA[i].op;
  assert(ops[1] >= 0);
  for (int k = 0; k < 2; k++) {
    int op = ops[k], salvo; const PonteiroAlvo *a;
    char msg[160];
    triIniciar(); focarOpcao(op); triFocar(op); quadros(30);
    key(SDLK_RETURN); quadros(40);
    snprintf(msg, sizeof msg, "Inline %s: OK abre a edicao na linha", CHAVE[op]); confere(uxEditor == 1 && ajEditandoLinha(op), msg);
    salvo = valor[op];
    a = alvoInline(op, uxPendente);
    snprintf(msg, sizeof msg, "Inline %s: cada valor tem alvo de toque", CHAVE[op]); confere(a != NULL, msg);
    if (!a) { if (uxEditor) key(SDLK_ESCAPE); continue; }
    { int v = a->a;
      if (k == 0) png("p1-inline-paleta");
      if (k == 0) {   // PR #880 r5: Confirmar/Cancelar inside the portrait margins (triXFim mirrors triX0)
        const PonteiroAlvo *lv; int nv = ponteiro_teste_lista(&lv), botoes = 0, dentroOk = 1;
        float sc = ajustes_tamanho_ajustes(), x0 = triX0() * sc, xf = triXFim() * sc, maisDir = 0.0f;
        for (int i = 0; i < nv; i++) if (lv[i].ativar == ajToqueConfirmar || lv[i].ativar == ajToqueCancelar) {
          botoes++;
          if (lv[i].x < x0 - 1.0f || lv[i].x + lv[i].w > xf + 1.0f) dentroOk = 0;
          if (lv[i].x + lv[i].w > maisDir) maisDir = lv[i].x + lv[i].w;
        }
        printf("r5: retrato: botoes inline %d, borda direita %.1f, triXFim %.1f, margem direita %.1f, esquerda %.1f\n",
               botoes, maisDir, xf, NV_TELA_W - maisDir, x0);
        confere(botoes >= 2 && dentroOk && fabsf(maisDir - xf) < 1.0f && fabsf((NV_TELA_W - maisDir) - x0) < 1.0f,
                "r5: retrato: Confirmar/Cancelar terminam em triXFim (margem direita = esquerda)");
      }
      tocar(a);
      snprintf(msg, sizeof msg, "Inline %s: toque no valor muda o rascunho, nao grava", CHAVE[op]); confere(uxPendente == v && valor[op] == salvo && uxEditor == 1, msg);
      a = alvoAtivar(ajToqueConfirmar);
      snprintf(msg, sizeof msg, "Inline %s: Confirmar tem alvo de toque", CHAVE[op]); confere(a != NULL, msg);
      if (a) { tocar(a); snprintf(msg, sizeof msg, "Inline %s: Confirmar grava o valor tocado", CHAVE[op]); confere(!uxEditor && valor[op] == v, msg); } }
    if (uxEditor) key(SDLK_ESCAPE);
    quadros(5);
  }
  memcpy(valor, antes, sizeof antes);
  layout_modo_definir(0); tela(1920, 1080); sair = 0;
}
// Re-review 3, P1 (b): a preview row only previews/selects; only Apply applies.
static void previaNaoAplica(void) {
  valor[AJ_DET_BLUR_NAO_VISTOS] = 1; valor[AJ_PAUSA_ELENCO] = 1; valor[AJ_HERO_TRAILER] = 1;
  triIniciar(); assert(triPresetPreparar(2)); triUtilAbrir(TRI_U_REVISAO); triUtilVolta = TRI_U_PRESETS; quadros(30);
  // remote: OK on a row
  key(SDLK_RETURN);
  confere(triUtil == TRI_U_REVISAO && valor[AJ_HERO_TRAILER] == 1, "Previa: OK numa linha nao aplica nada");
  confere(triAcao == 1, "Previa: OK numa linha leva o foco a Aplicar");
  // Na folha da TV as linhas nao sao alvo: um clique nelas cai no anteparo (FA15K).
  triAcao = 0; triLinha = 0; quadros(20);
  { const PonteiroAlvo *v[64]; PonteiroAlvo linhas; int n = listar(folhaTela(), v, 64);
    confere(n == 2, "Previa: so Aplicar e Manter tem alvo");
    if (n) { linhas = *v[0]; linhas.y -= linhas.h * 2.0f; tocar(&linhas);
      confere(triUtil == TRI_U_REVISAO && valor[AJ_HERO_TRAILER] == 1 && valor[AJ_PAUSA_ELENCO] == 1, "Previa: toque numa linha nao aplica nada"); } }
  // only Apply applies
  quadros(10);
  { const PonteiroAlvo *v[64]; int n = listar(folhaTela(), v, 64);
    if (n >= 2) { tocar(v[n - 2]); confere(triUtil == TRI_U_PRESETS && valor[AJ_HERO_TRAILER] == 0, "Previa: so o toque em Aplicar aplica"); } }
  key(SDLK_ESCAPE); quadros(5); if (triUtil) key(SDLK_ESCAPE);
}
// Re-review 4, P1: at every supported Settings size (80/90/100%) x text size
// (85..130%) every section of the sections island is reachable and fully
// visible: by D-pad (the island follows the focus) and by touch (drag, tap).
static const PonteiroAlvo *secaoVisivel(int j) {
  const PonteiroAlvo *a = secao(j);
  float lado = TRI_SEC_LN * ajustes_tamanho_ajustes();
  if (!a || a->y < 0.0f || a->y + a->h > NV_LAYOUT_REAL_H + 0.5f || a->h < lado - 1.0f) return NULL;
  return a;
}
static void escalas(void) {
  int antesT = valor[AJ_TAMANHO_AJUSTES], antesE = valor[AJ_ESCALA_TEXTO];
  char msg[200];
  for (int t = 0; t < 3; t++) for (int e = 0; e < 6; e++) {
    int pct = 80 + 10 * t, txt = (int)(ajustes_escala_texto() * 100.0f + 0.5f), pad = 1, toque = 0;
    valor[AJ_TAMANHO_AJUSTES] = t; valor[AJ_ESCALA_TEXTO] = e; gfx_escala_txt_definir(ajustes_escala_texto());
    txt = (int)(ajustes_escala_texto() * 100.0f + 0.5f);
    // D-pad on the TV: Down from the first section to Parental control
    layout_modo_definir(0); tela(1920, 1080);
    triIniciar(); triFocarSecao(0); quadros(15);
    for (int j = 0; j <= nSecoes; j++) {
      if (triSecFoco != j || !secaoVisivel(j)) { pad = 0; printf("  Ajustes %d%% texto %d%%: secao %d em foco fora da tela\n", pct, txt, j); break; }
      key(SDLK_DOWN); quadros(15);
    }
    if (pct == 100 && txt == 130) png("p1-secoes-130");
    snprintf(msg, sizeof msg, "Escalas %d%% x texto %d%%: D-pad alcanca e mostra todas as secoes", pct, txt); confere(pad, msg);
    // Touch on a landscape phone: drag the island until Parental control shows, tap it
    layout_modo_definir(1); tela(2340, 1080); assert(!ajRetrato() && ajTelaCheia());
    triIniciar(); triFocarSecao(0); quadros(15);
    { const PonteiroAlvo *a0 = secao(0), *a;
      for (int k = 0; k < 8 && !(a = secaoVisivel(nSecoes)) && a0; k++) {
        float x = a0->x + a0->w * 0.5f;
        arrastar(x, NV_LAYOUT_REAL_H - 140.0f, x, 300.0f);
      }
      a = secaoVisivel(nSecoes);
      if (a) { tocar(a); toque = triUtil == TRI_U_PARENTAL; }
      if (triUtil) { key(SDLK_ESCAPE); quadros(5); } }
    snprintf(msg, sizeof msg, "Escalas %d%% x texto %d%%: toque alcanca Controle parental", pct, txt); confere(toque, msg);
  }
  valor[AJ_TAMANHO_AJUSTES] = antesT; valor[AJ_ESCALA_TEXTO] = antesE; gfx_escala_txt_definir(ajustes_escala_texto());
  layout_modo_definir(0); tela(1920, 1080); sair = 0;
}
// Review 6, P1-a: in the Palco (TV, blade stack) short 2-3 value choices are
// "segmented": the row shows the rolling value + pips and OK cycles inline
// (no depth-3 blade). The old rule measured the v2 pill bar against the blade.
static void palcoSegmentada(void) {
  int antes[AJ_N], op = AJ_ESTAT_LADO, prof, v, esperado;
  char msg[160];
  memcpy(antes, valor, sizeof antes);
  layout_modo_definir(0); tela(1920, 1080);
  confere(triBladeLayout(), "Palco: 1920x1080 TV is the blade layout");
  triIniciar(); focarOpcao(op); triFocar(op); quadros(40);
  // 22/12/2026: short choices no longer cycle on the row; OK opens the inspector editor,
  // the arrows move the draft and OK applies it.
  prof = triProfundidade(); v = valor[op]; esperado = v + 1 < nValores(op) ? v + 1 : v - 1;
  key(SDLK_RETURN); quadros(40);
  confere(uxEditor == 1 && uxOp == op && triEditorBlade() && triProfundidade() == prof + 1 && valor[op] == v,
          "Palco: OK opens the choice in the inspector without changing it");
  key(esperado > v ? SDLK_DOWN : SDLK_UP); quadros(4);
  confere(uxPendente == esperado && valor[op] == v, "Palco: the arrow moves the draft only");
  key(SDLK_RETURN); quadros(40);
  snprintf(msg, sizeof msg, "Palco %s: OK applies the draft (%d -> %d) and closes the editor", CHAVE[op], v, valor[op]);
  confere(valor[op] == esperado && !uxEditor && triProfundidade() == prof, msg);
  png("p1-palco-segmentada");
  if (uxEditor) { key(SDLK_ESCAPE); quadros(20); }
  memcpy(valor, antes, sizeof antes);
  triIniciar(); quadros(5);
}
// Review 6, P1-b, nas colunas da rodada 2 (secao > submenu > grupo > funcao): a
// escolha abre dentro da propria linha. A linha que abriu continua inteira na
// coluna com as opcoes embaixo dela, mesmo quando a lista precisa subir.
// A linha em foco (com as opcoes, se abertas) dentro da coluna das funcoes.
static GfxRect palcoLinha(GfxRect *janela) {
  GfxRect c[4]; float vista;
  r2Colunas(3, c);
  vista = c[2].h - R2_LN_INI - 12.0f;
  *janela = (GfxRect){ c[2].x + 12.0f, c[2].y + R2_LN_INI, c[2].w - 24.0f, vista };
  return (GfxRect){ janela->x, janela->y + yDoItem(focoItem) - scrollY - r2EscolhaSobe(vista), janela->w, R2_LN_H + r2EscolhaAltura() };
}
static int palcoDentro(GfxRect r, GfxRect j) { return r.h > 0 && r.y >= j.y - 1.0f && r.y + r.h <= j.y + j.h + 1.0f; }
// Um alvo de verdade, desenhado inteiro (a borda da coluna cortaria a altura dele).
static int palcoAlvo(PonteiroFn focar, int a, float altura) {
  const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) if (v[i].focar == focar && v[i].a == a) return v[i].h >= altura * ajustes_tamanho_ajustes() - 1.0f;
  return 0;
}
// A escolha mais funda que, sem a lista andar, ficaria fora da coluna: a linha
// (rolada = 1) ou so as opcoes dela (rolada = 0).
static int palcoAbridorFundo(int rolada) {
  int melhor = -1; float fundo = 0;
  for (int i = 0; i < AJ_N_TELA; i++) {
    int op = TELA[i].tipo == IT_OPC ? TELA[i].op : -1; GfxRect c[4]; float vista, y; RpForma f;
    if (op < 0 || OPCOES[op].tipo != OP_ESCOLHA || ajPaleta(op) || !visivel(i) || !ajOpcaoDisponivel(op) || inativa(op) || soLeitura(op)) continue;
    focarOpcao(op);
    if (focoOp != op || !r2PopupServe(op)) continue;
    r2Colunas(3, c); vista = c[2].h - R2_LN_INI - 12.0f; y = yDoItem(focoItem); rpForma(op, &f);
    if (rolada ? y + R2_LN_H <= vista + 4.0f : y + R2_LN_H > vista || y + R2_LN_H + f.h <= vista + 4.0f) continue;
    if (y > fundo) { fundo = y; melhor = op; }
  }
  return melhor;
}
static void palcoAbrirNoFundo(int rolada) {
  const char *quando = rolada ? "texto 130%, lista rolada" : "100%, ultimas linhas";
  int op = palcoAbridorFundo(rolada), prof, v; GfxRect j, r; float rol;
  char msg[300];
  snprintf(msg, sizeof msg, "Palco: %s: ha uma escolha que so cabe com a lista subindo", quando);
  confere(op >= 0, msg);
  if (op < 0) return;
  triIniciar(); focarOpcao(op); quadros(120);
  r = palcoLinha(&j); prof = triProfundidade(); v = valor[op]; rol = scrollY;
  snprintf(msg, sizeof msg, "Palco: %s: %s inteira na coluna antes de abrir (y %.0f..%.0f de %.0f..%.0f, rolagem %.0f)",
           quando, CHAVE[op], r.y, r.y + r.h, j.y, j.y + j.h, rol);
  confere(focoOp == op && palcoDentro(r, j) && palcoAlvo(ajPonteiroItem, focoItem, R2_LN_H) && (rolada ? rol > 1.0f : rol < 1.0f), msg);
  key(SDLK_RETURN); quadros(120);
  r = palcoLinha(&j);
  snprintf(msg, sizeof msg, "Palco: %s: OK abre %s um nivel abaixo; a linha e as opcoes cabem na coluna (y %.0f..%.0f)", quando, CHAVE[op], r.y, r.y + r.h);
  confere(uxEditor == 1 && uxOp == op && r2PopupAberto() && triProfundidade() == prof + 1 && focoOp == op &&
          r2EscolhaSobe(j.h) > 1.0f && r.h > R2_LN_H + 60.0f && palcoDentro(r, j), msg);
  snprintf(msg, sizeof msg, "Palco: %s: a opcao em foco de %s e desenhada inteira", quando, CHAVE[op]);
  confere(palcoAlvo(rpPontValor, uxPendente, 50.0f), msg);
  if (rolada) png("p1-palco-prof4-rolado");
  key(SDLK_ESCAPE); quadros(120);
  r = palcoLinha(&j);
  snprintf(msg, sizeof msg, "Palco: %s: Voltar devolve %s no mesmo lugar, sem gravar", quando, CHAVE[op]);
  confere(!uxEditor && focoOp == op && valor[op] == v && triProfundidade() == prof && fabsf(scrollY - rol) < 1.0f &&
          palcoDentro(r, j) && palcoAlvo(ajPonteiroItem, focoItem, R2_LN_H), msg);
}
static void palcoProfundoRolado(void) {
  int antesT = valor[AJ_TAMANHO_AJUSTES], antesE = valor[AJ_ESCALA_TEXTO], antesA = valor[AJ_AVANCADAS]; GfxRect r, j;
  valor[AJ_TAMANHO_AJUSTES] = 2; valor[AJ_ESCALA_TEXTO] = 2; gfx_escala_txt_definir(1.0f);
  layout_modo_definir(0); tela(1920, 1080);
  triIniciar(); focarOpcao(AJ_AMIGOS_ESTILO); triFocar(AJ_AMIGOS_ESTILO); quadros(120);
  r = palcoLinha(&j);
  confere(focoOp == AJ_AMIGOS_ESTILO && triPai >= 0 && triSubmenu >= 0 && triProfundidade() == 3 && palcoDentro(r, j) &&
          palcoAlvo(ajPonteiroItem, focoItem, R2_LN_H), "Palco: a funcao de um grupo (nivel 3) esta inteira na coluna antes de abrir");
  key(SDLK_RETURN); quadros(60);
  r = palcoLinha(&j);
  confere(uxEditor == 1 && uxOp == AJ_AMIGOS_ESTILO && triProfundidade() == 4, "Palco: OK abre a escolha no nivel 4");
  confere(focoOp == AJ_AMIGOS_ESTILO && r2PopupAberto() && palcoDentro(r, j) && r.h > R2_LN_H + 60.0f && palcoAlvo(rpPontValor, uxPendente, 50.0f),
          "Palco: nivel 4: a linha que abriu continua em foco, inteira, com as opcoes embaixo");
  png("p1-palco-prof4");
  key(SDLK_ESCAPE); quadros(20);
  // Menus compridos: as Avancadas ligadas, a 100% e com o texto a 130%.
  valor[AJ_AVANCADAS] = 0;
  palcoAbrirNoFundo(0);
  gfx_escala_txt_definir(1.3f); tela(1920, 1080);
  confere(triBladeLayout() && r2Vale(), "Palco: a 130% continua nas colunas");
  palcoAbrirNoFundo(1);
  valor[AJ_TAMANHO_AJUSTES] = antesT; valor[AJ_ESCALA_TEXTO] = antesE; valor[AJ_AVANCADAS] = antesA; gfx_escala_txt_definir(ajustes_escala_texto());
  tela(1920, 1080); triIniciar();
  quadros(5);
}
static void palcoChoiceEditorRender(void) {
  int salvo = valor[AJ_TELA_ABERTURA];
  int antesT = valor[AJ_TAMANHO_AJUSTES], antesE = valor[AJ_ESCALA_TEXTO];
  valor[AJ_TAMANHO_AJUSTES] = 2; valor[AJ_ESCALA_TEXTO] = 2; gfx_escala_txt_definir(1.0f);
  layout_modo_definir(0); tela(1920, 1080);
  triIniciar(); focarOpcao(AJ_TELA_ABERTURA); triFocar(AJ_TELA_ABERTURA);
  confere(nValores(AJ_TELA_ABERTURA) == 2, "Palco: video-opening choice has two values");
  // Abertura e fim > Tela de abertura: a funcao mora no nivel 3 e a escolha abre no 4.
  confere(triPai >= 0 && triSubmenu >= 0 && triProfundidade() == 3, "Palco: video-opening row is at depth 3 (submenu > group)");
  uxAbrirEditor(AJ_TELA_ABERTURA);
  quadros(4);
  confere(uxEditor == 1 && uxOp == AJ_TELA_ABERTURA && triProfundidade() == 4,
          "Palco: video-opening editor renders without recursive geometry");
  key(SDLK_ESCAPE); quadros(20);
  confere(!uxEditor && focoOp == AJ_TELA_ABERTURA && valor[AJ_TELA_ABERTURA] == salvo,
          "Palco: Back cancels choice editor and restores opener");
  uxAbrirEditor(AJ_TELA_ABERTURA); quadros(4);
  key(SDLK_ESCAPE); quadros(20);
  confere(!uxEditor && focoOp == AJ_TELA_ABERTURA && triProfundidade() == 3, "Palco: repeated choice open and Back remain stable");
  valor[AJ_TELA_ABERTURA] = salvo;
  triIniciar();
  valor[AJ_TAMANHO_AJUSTES] = antesT; valor[AJ_ESCALA_TEXTO] = antesE; gfx_escala_txt_definir(ajustes_escala_texto());
  quadros(5);
}
static unsigned long long cenaHash(int op, float t) {
  static unsigned char px[960 * 540 * 4];
  unsigned long long h = 1469598103934665603ull;
  glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  ajustes_teste_cena_desenhar(op, t, 0, 0, 960);
  glReadPixels(0, 540, 960, 540, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (size_t i = 0; i < sizeof px; i++) h = (h ^ px[i]) * 1099511628211ull;
  return h;
}
static void openingPreviews(void) {
  static const int opts[] = { AJ_TELA_ABERTURA, AJ_ABERTURA_ADDON, AJ_ABERTURA_FUNDO, AJ_ABERTURA_ESTILO, AJ_BUFFER };
  static const int base[] = { 0, 1, 1, 0, 0 }, changed[] = { 1, 0, 0, 1, 3 };
  static const char *const names[] = { "opening mode", "opening addon", "opening background", "opening layout", "player buffer" };
  int saved[5];
  for (int i = 0; i < 5; i++) saved[i] = valor[opts[i]];
  for (int i = 0; i < 5; i++) {
    unsigned long long a, b;
    for (int j = 0; j < 5; j++) valor[opts[j]] = base[j];
    ajMovReiniciar(); a = cenaHash(opts[i], 1.4f);
    valor[opts[i]] = changed[i];
    ajMovReiniciar(); b = cenaHash(opts[i], 1.4f);
    confere(a != b, names[i]);
    if (opts[i] == AJ_ABERTURA_FUNDO) {
      unsigned long long blurred;
      valor[AJ_ABERTURA_FUNDO] = 2;
      ajMovReiniciar(); blurred = cenaHash(AJ_TELA_ABERTURA, 1.4f);
      confere(a != blurred && b != blurred, "opening blurred background differs from Art and Off");
    }
  }
  for (int j = 0; j < 5; j++) valor[opts[j]] = base[j];
  valor[AJ_TELA_ABERTURA] = 1;
  ajMovReiniciar();
  unsigned long long detailedAddonOff = cenaHash(AJ_TELA_ABERTURA, 1.4f);
  valor[AJ_ABERTURA_ADDON] = 0;
  ajMovReiniciar();
  unsigned long long detailedAddonOn = cenaHash(AJ_TELA_ABERTURA, 1.4f);
  confere(detailedAddonOff == detailedAddonOn, "Detailed opening keeps source/add-on step regardless of Cinema label toggle");
  for (int i = 0; i < 5; i++) valor[opts[i]] = saved[i];
  ajMovReiniciar(); ajustes_teste_cena_t(-1.0f);
  if (dirPng) {
    triIniciar(); focarOpcao(AJ_TELA_ABERTURA); ajustes_teste_cena_t(1.4f);
    valor[AJ_TELA_ABERTURA] = 0; ajMovReiniciar(); quadros(40); png("video-abertura-cinema");
    valor[AJ_TELA_ABERTURA] = 1; ajMovReiniciar(); quadros(40); png("video-abertura-detalhada");
    ajustes_teste_cena_t(-1.0f); valor[AJ_TELA_ABERTURA] = saved[0]; ajMovReiniciar();
  }
}
static float palcoX(void) { return pgMenuR().w; }   // what moves with depth: the menu width (400 -> 104)
static void palcoFrameAssert(int *edgeOk, int *widthOk, int *plateOk, int *ghostOk) {
  float s = ajustes_tamanho_ajustes(), R = NV_LAYOUT_REAL_W - 48.0f;
  GfxRect p = pgInspIlha(), m = pgMenuR(), il = pgListaIlha();
  if (fabsf((p.x + p.w) * s - R) > 1.0f) *edgeOk = 0;
  if (m.w <= 0.0f || il.w <= 0.0f || p.w <= 0.0f || m.x + m.w > il.x + il.w) *widthOk = 0;
  if (triIlha == TRI_LISTA && triProfundidade() > 0 && (pgV.n < 1 || pgV.foco < 0 || pgV.foco >= pgV.n)) *plateOk = 0;
  { // Row targets only inside the list island; none while it is leaving to the root.
    const PonteiroAlvo *t; int nt = ponteiro_teste_lista(&t);
    for (int i = 0; i < nt; i++)
      if (t[i].focar == ajPonteiroItem &&
          (triProfundidade() == 0 || t[i].x + t[i].w * 0.5f > (il.x + il.w) * s || t[i].x + t[i].w * 0.5f < il.x * s)) *ghostOk = 0;
  }
}
static void palcoRetorno(void) {
  int edgeOk = 1, widthOk = 1, plateOk = 1, ghostOk = 1;
  layout_modo_definir(0); tela(1920, 1080);
  triIniciar(); triEntrar(AJS_REPRODUCAO); quadros(60);
  float inicial = palcoX();
  triIrSecoes(); quadros(4);
  confere(pgP > 0.05f && pgP < 0.99f && palcoX() > inicial && palcoX() < inicial + 290.0f,
          "returning: the menu opens from the very first frames");
  quadros(4);
  confere(pgP > 0.05f && pgP < 0.95f && pgListaA > 0.0f && pgListaA < 1.0f && palcoX() > inicial + 10.0f,
          "returning: the Playback list fades while the menu opens, as one motion");
  triIniciar(); triEntrar(AJS_REPRODUCAO); quadros(4);
  float antes = palcoX();
  triIrSecoes();
  int continuo = 1;
  for (int i = 0; i < 20; i++) {
    quadros(1);
    if (fabsf(palcoX() - antes) >= 90.0f) continuo = 0;
    antes = palcoX();
    palcoFrameAssert(&edgeOk, &widthOk, &plateOk, &ghostOk);
  }
  confere(continuo, "reversing entry keeps stage position continuous on every frame");

  // Full 0 -> 1 -> 2 -> 3 -> 2 -> 1 -> 0 traversal + dt == 0 reversal + mid-flight reversals (25/50/75%).
  triIniciar(); quadros(5);
  int sec = AJS_IDIOMAS;
  triEntrar(sec); quadros(3);   // ~25% toward depth 1
  int bloco0 = -1, bloco1 = -1;
  for (int i = secIni[sec] + 1; i < secFim(sec); i++)
    if (triTopico(i)) { if (bloco0 < 0) bloco0 = i; else if (bloco1 < 0) { bloco1 = i; break; } }
  assert(bloco0 >= 0 && bloco1 >= 0);
  key(SDLK_RETURN); quadros(5); // ~50% into depth 2
  focarOpcao(AJ_AUD_LINGUA); int edOp = AJ_AUD_LINGUA; uxAbrirEditor(edOp); quadros(8); // ~75% into depth 3
  antes = palcoX();
  float profAntes = pgP;
  key(SDLK_ESCAPE);
  ajustes_atualizar(0.0f, relogio);
  confere(pgP == profAntes && palcoX() == antes, "Palco: dt == 0 reversal causes zero displacement");
  // Step 3 -> 2 -> 1 -> 0 with mid-flight checks + ghost pointer isolation.
  for (int i = 0; i < 25; i++) {
    quadros(1);
    if (fabsf(palcoX() - antes) >= 90.0f) continuo = 0;
    antes = palcoX();
    palcoFrameAssert(&edgeOk, &widthOk, &plateOk, &ghostOk);
  }
  key(SDLK_ESCAPE);
  for (int i = 0; i < 5; i++) { quadros(1); palcoFrameAssert(&edgeOk, &widthOk, &plateOk, &ghostOk); }
  // Reopen the SAME topic mid-flight, then cancel and switch to a DIFFERENT topic mid-flight.
  key(SDLK_RETURN);
  for (int i = 0; i < 4; i++) { quadros(1); palcoFrameAssert(&edgeOk, &widthOk, &plateOk, &ghostOk); }
  key(SDLK_ESCAPE);
  for (int i = 0; i < 4; i++) { quadros(1); palcoFrameAssert(&edgeOk, &widthOk, &plateOk, &ghostOk); }
  focar(bloco1); key(SDLK_RETURN);
  for (int i = 0; i < 20; i++) { quadros(1); palcoFrameAssert(&edgeOk, &widthOk, &plateOk, &ghostOk); }
  // Verify Back from topic restores parent scroll and caller row.
  key(SDLK_ESCAPE); quadros(30);
  confere(triSubmenu < 0 && focoItem == bloco1, "Palco: Back restores caller topic row");
  key(SDLK_ESCAPE); quadros(30);
  confere(edgeOk && widthOk && plateOk && ghostOk,
          "Palco: stage right=R, positive widths, visible focus plate, zero ghost pointer targets on reversals");

  // Caller scroll restoration inside scrolled section when returning from topic.
  {
    triEntrar(AJS_REPRODUCAO); quadros(20);
    int ultTop = -1;
    for (int i = secIni[AJS_REPRODUCAO] + 1; i < secFim(AJS_REPRODUCAO); i++)
      if (triTopico(i)) ultTop = i;
    assert(ultTop >= 0);
    focar(ultTop); quadros(40);
    float paiScroll = scrollY;
    key(SDLK_RETURN); quadros(30);
    key(SDLK_DOWN); quadros(10);
    key(SDLK_ESCAPE); quadros(20);
    confere(focoItem == ultTop && fabsf(scrollY - paiScroll) < 2.0f,
            "Palco: Back from topic restores exact caller row and parent scroll");
  }

  triIniciar(); triEntrar(AJS_REPRODUCAO); quadros(60);
  int bloco = -1;
  for (int i = secIni[secAtual] + 1; i < secFim(secAtual); i++)
    if (triTopico(i)) { bloco = i; break; }
  assert(bloco >= 0);
  triSubmenu = bloco; quadros(4);
  antes = palcoX(); triSubmenu = -1; continuo = 1;
  for (int i = 0; i < 20; i++) { quadros(1); if (fabsf(palcoX() - antes) >= 90.0f) continuo = 0; antes = palcoX(); }
  confere(continuo, "reversing nested entry keeps stage position continuous on every frame");
  valor[AJ_ANIM] = 1;
  triEntrar(AJS_REPRODUCAO); quadros(1);
  confere(pgP == 1.0f, "reduced motion opens section immediately");
  triIrSecoes(); quadros(1);
  confere(pgP == 0.0f && fabs(palcoX() * ajustes_tamanho_ajustes() - 400.0f) < 1.5f,
          "reduced motion returns the stage immediately");
  valor[AJ_ANIM] = 0;
}
// PR #880 r2 (P1): numeric editors opened from contextual sheets have no list
// row, so they must use the editor panel; Mobile never edits an ordered value
// on the visual-only rail.
static void r2EditoresFolha(void) {
  triIniciar(); quadros(5);
  uxAbrirEditor(AJ_FILTRO_TAM_MAX); quadros(4);
  confere(uxEditor == 1 && uxOp == AJ_FILTRO_TAM_MAX && aj2EditorPainel() == 1 && !ajEmLinha(AJ_FILTRO_TAM_MAX),
          "r2: AJ_FILTRO_TAM_MAX (folha de filtros) abre no painel do editor, nao inline");
  key(SDLK_ESCAPE); quadros(4);
  if (uxEditor) uxCancelar();
  frAberta = 4; faRetornarFolha = 0; faMontar(); quadros(2);
  assert(faN > 0 && faItem[0].servico >= 0);
  faAbrirLimite(0); quadros(4);
  confere(uxEditor == 1 && uxOp == AJ_FALHA_RD_LIMITE + faItem[0].servico && faRetornarFolha == 4 &&
          aj2EditorPainel() == 1 && !ajEmLinha(uxOp),
          "r2: faAbrirLimite (folha de provedores) abre o limite no painel do editor, nao inline");
  key(SDLK_ESCAPE); quadros(4);
  if (uxEditor) uxCancelar();
  frAberta = 0; faRetornarFolha = 0; quadros(4);
  assert(ajOrdenada(AJ_LEG1_TAMANHO) && !ajSegmentada(AJ_LEG1_TAMANHO));
  confere(!ajEmLinha(AJ_LEG1_TAMANHO), "r2: TV: AJ_LEG1_TAMANHO edita no inspetor, nunca na linha");
  layout_modo_definir(1); tela(1080, 1920); quadros(4);
  confere(layout_modo_mobile() && !ajEmLinha(AJ_LEG1_TAMANHO),
          "r2: Mobile: valor ordenado (AJ_LEG1_TAMANHO) abre o painel tatil, nao o trilho");
  layout_modo_definir(0); tela(1920, 1080); quadros(4);
}
// PR #880 r2 (P1): a click on another section while an inline draft is open
// must not reach the rail (ponteiro.c turns a click on a target into OK).
// AJ_HOME_LAYOUT since 22/12/2026: the text scale left Settings on 14/12.
static void r2CliqueSecaoNaoGrava(void) {
  int salvo, sec, alvo = -1, alvos = 0;
  const PonteiroAlvo *v; int n;
  GfxRect r;
  triIniciar(); focarOpcao(AJ_HOME_LAYOUT); triFocar(AJ_HOME_LAYOUT); quadros(30);
  sec = secAtual; salvo = valor[AJ_HOME_LAYOUT];
  key(SDLK_RETURN); quadros(30);
  confere(uxEditor == 1 && uxOp == AJ_HOME_LAYOUT && triEditorBlade(), "r2: AJ_HOME_LAYOUT edita no inspetor");
  key(uxPendente > 0 ? SDLK_UP : SDLK_DOWN); quadros(10);
  confere(uxPendente != salvo && valor[AJ_HOME_LAYOUT] == salvo, "r2: o rascunho mudou sem gravar");
  n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) if (v[i].focar == triPontSecao || v[i].ativar == triPontSecaoAbrir || v[i].focar == triPontChip) alvos++;
  confere(alvos == 0, "r2: sem alvos de secao/chips durante a edicao");
  for (int j = 0; j <= nSecoes && alvo < 0; j++) if (j != sec && !triParental(j)) alvo = j;
  // Nas colunas a secao e o icone do trilho (r2SecoesEm); triSecRowRect e da ilha antiga.
  if (alvo >= 0 && r2Vale()) { GfxRect t = triSecR(); float h, y = r2SecaoY(alvo, t, &h); r = (GfxRect){ t.x + 12.0f, t.y + y, t.w - 24.0f, h }; }
  if (alvo >= 0 && (r2Vale() || triSecRowRect(triSecR(), alvo, &r, NULL, NULL, NULL))) {
    float s = ajustes_tamanho_ajustes();
    float cx = (r.x + r.w * 0.5f) * s, cy = (r.y + r.h * 0.5f) * s;
    int i;
    n = ponteiro_teste_lista(&v);
    i = ponteiro_achar(v, n, cx, cy);
    printf("r2: alvo sob o clique na secao %d: %d de %d (%.0f,%.0f)\n", alvo, i, n, cx, cy);
    // Um alvo com `focar` vira OK (ponteiro.c). Fora do bloco so vale o anteparo
    // inerte ou o que cancela a escolha aberta na lista (rpPontFora).
    confere(i >= 0 && !v[i].focar && (r2PopupAberto() ? v[i].ativar == rpPontFora : !v[i].ativar),
            "r2: sob o clique na secao ha um anteparo (o clique fora nao vira OK)");
    clique(cx, cy);
    confere(!uxEditor && uxOp == AJ_HOME_LAYOUT && focoOp == AJ_HOME_LAYOUT && triIlha == TRI_LISTA && valor[AJ_HOME_LAYOUT] == salvo,
            "r2: o clique fora fecha a escolha e descarta o rascunho, com o foco na mesma linha");
    // No mesmo ponto, com a escolha fechada, o trilho volta a ser da secao: o ponto clicado era mesmo ela.
    quadros(30); n = ponteiro_teste_lista(&v); i = ponteiro_achar(v, n, cx, cy);
    confere(i >= 0 && v[i].ativar == triPontSecao && v[i].a == alvo, "r2: sem edicao o mesmo ponto e a secao do trilho");
    // Editor que mora no inspetor: o anteparo e inerte, o rascunho continua aberto.
    { int antes = valor[AJ_FILTRO_TAM_MAX], pend;
      uxAbrirEditor(AJ_FILTRO_TAM_MAX); quadros(4); pend = uxPendente;
      n = ponteiro_teste_lista(&v); i = ponteiro_achar(v, n, cx, cy);
      confere(uxEditor == 1 && !r2PopupAberto() && i >= 0 && !v[i].focar && !v[i].ativar,
              "r2: com o editor no inspetor o anteparo sob a secao e inerte");
      clique(cx, cy);
      confere(uxEditor == 1 && uxOp == AJ_FILTRO_TAM_MAX && uxPendente == pend && valor[AJ_FILTRO_TAM_MAX] == antes && secAtual == sec,
              "r2: clicar fora do inspetor nao confirma, nao grava e nao troca de secao");
      key(SDLK_ESCAPE); quadros(4); if (uxEditor) uxCancelar(); }
  }
  else confere(0, "r2: ha outra secao com retangulo para clicar");
  confere(valor[AJ_HOME_LAYOUT] == salvo && secAtual == sec,
          "r2: clicar em outra secao durante a edicao nao confirma nem grava o rascunho");
  if (uxEditor) key(SDLK_ESCAPE);
  quadros(10);
  valor[AJ_HOME_LAYOUT] = salvo;
}
// PR #880 r2 (P1): the pointer moving inside the open topic keeps the parent's
// saved scroll; Back restores it.
static void r2RolagemDoPai(void) {
  int bloco = -1, outro = -1;
  triIniciar(); triEntrar(AJS_REPRODUCAO); quadros(20);
  for (int i = secIni[AJS_REPRODUCAO] + 1; i < secFim(AJS_REPRODUCAO) && bloco < 0; i++)
    if (triTopico(i)) bloco = i;
  assert(bloco >= 0);
  focar(bloco); quadros(10);
  key(SDLK_RETURN); quadros(30);
  confere(triSubmenu == bloco, "r2: topico aberto");
  for (int i = bloco + 1; i < secFim(AJS_REPRODUCAO) && outro < 0; i++)
    if (i != focoItem && triDono(i) == bloco && focavel(i)) outro = i;
  if (outro < 0) { confere(0, "r2: o topico tem uma segunda linha focavel"); key(SDLK_ESCAPE); return; }
  triRolSalva[0] = 120.0f;
  ajPonteiroItem(outro, 0);
  confere(triSubmenu == bloco && focoItem == outro && triRolSalva[0] == 120.0f,
          "r2: ponteiro dentro do topico aberto preserva a rolagem salva do pai");
  triSubVoltar();
  confere(triSubmenu < 0 && fabsf(scrollY - 120.0f) < 0.01f, "r2: Voltar restaura a rolagem salva do pai");
  quadros(10);
}
// PR #880 r2 (P1): "Testar conexao" against an offline server must end in
// "Falhou" (3) and never "Conexao OK" (2), even after the old 1.5 s fallback.
static void r2TesteConexaoFalha(void) {
  char nome[64], txt[256];
  int viu2 = 0;
  snprintf(nome, sizeof nome, "jellyfin-p%d.txt", perfis_ativo());
  snprintf(txt, sizeof txt, "base=http://127.0.0.1:9\nsid=srv-teste\nuid=usr-teste\ntoken=tok-teste\nlibs=\n");
  assert(dados_gravar(nome, txt));
  jellyfin_carregar();
  confere(jellyfin_conectado(), "r2: conta Jellyfin (servidor offline) carregada como conectada");
  triIniciar(); quadros(4);
  triSrvTestarConexao(AJ_JF_ENTRAR);
  confere(triSrvTesteRes == 1, "r2: Testar conexao comeca em Testando");
  for (int i = 0; i < 400 && triSrvTesteRes == 1; i++) {
    relogio += 50; ajustes_atualizar(0.05f, relogio);
    if (triSrvTesteRes == 2) viu2 = 1;
    usleep(10000);
  }
  relogio += 2000; ajustes_atualizar(0.05f, relogio);
  if (triSrvTesteRes == 2) viu2 = 1;
  confere(!viu2 && triSrvTesteRes == 3, "r2: falha de recarga apos 1,5 s devolve Falhou (3), nunca Conexao OK (2)");
  triSrvTesteOp = -1; triSrvTesteRes = 0;
  dados_apagar(nome); jellyfin_carregar();
}
// PR #880 r2 (P1): a Spotlight sub-action into a locked kids profile stays on
// the lock screen and never opens AG_CONECTAR / the key test / the sheet.
static void r2TravaInfantil(void) {
  static const char *const nomes[] = { "Ana", "Bia", "Cris" };
  perfis_teste_definir(nomes, NULL, 3, 3);
  assert(perfil_infantil_definir(3, 1) && perfil_ajustes_travar(3, 1));
  ajustes_abrir_opcao_acao(AJ_DEBRID_RD + 10000, 0);
  ajustes_iniciar(); quadros(10);
  confere(pfTela == PF_BLOQUEIO, "r2: perfil infantil travado abre em PF_BLOQUEIO");
#ifdef AJUSTES_TESTE_DEBRID_LEGADO
  int debridFechado = atomic_load(&adTeste) != 1;
#else
  int debridFechado = !debFolhaOp && !debTesteSlot[DEBRID_RD].fioVivo &&
                      atomic_load(&debTesteSlot[DEBRID_RD].est) != 1;
#endif
  confere(!addonguia_aberto() && debridFechado && triBuscaAuthOp < 0 && triSheetModo == 0,
          "r2: Spotlight AJ_DEBRID_RD+10000 no perfil travado nao abre AG_CONECTAR, teste, folha nem autorizacao");
  triBuscaAuthOp = AJ_DEBRID_RD; triBuscaAuthSub = 1;
  triBuscaAutorizarExecutar(); quadros(4);
  confere(!addonguia_aberto() && triBuscaAuthOp < 0 && pfTela == PF_BLOQUEIO,
          "r2: triBuscaAutorizarExecutar nao age com a trava infantil");
  confere(!ajustes_debrid_celular(DEB_SERV[0], "chave-do-celular"),
          "r2: o celular (Companion) nao grava chave Debrid no perfil travado");
  if (addonguia_aberto()) addonguia_fechar();
  perfil_ajustes_travar(3, 0); perfil_infantil_definir(3, 0); perfil_infantil_esquecer();
  perfis_teste_definir(nomes, NULL, 3, 1);
}
// PR #880 r3 (P1): the Guide (from the 1.8.0 card, Spotlight or the Farol
// button) never opens over PF_BLOQUEIO, and the OpenSeek wait dies there too.
static void r3GuiaTravado(void) {
  static const char *const nomes[] = { "Ana", "Bia", "Cris" };
  int farol = -1, b, bs[3], nb, tela0 = pediuTela, lig0 = valor[AJ_SEEKR_LIGADO], prov0 = valor[AJ_PREVIA_PROVEDOR];
  for (int e = 0; e < GUIA_NENT && farol < 0; e++) if (GUIA_ENT[e].tela == GT_FAROL) farol = e;
  assert(farol >= 0);
  perfis_teste_definir(nomes, NULL, 3, 3);
  assert(perfil_infantil_definir(3, 1) && perfil_ajustes_travar(3, 1));
  ajustes_abrir_no_guia(1);
  ajustes_iniciar(); quadros(6);
  confere(pfTela == PF_BLOQUEIO && !guiaAberto && focoOp == AJ_GUIA && !abrirNoGuia && !guiaDaNovidades,
          "r3: \"Abrir o guia\" no perfil travado foca a linha do Guia, sem abrir o guia sobre PF_BLOQUEIO");
  ajustes_guia_ir(farol); quadros(4);
  confere(!guiaAberto && focoOp == AJ_GUIA, "r3: ajustes_guia_ir (Spotlight) no perfil travado nao abre o guia");
  guiaAbrir(0);
  confere(!guiaAberto, "r3: guiaAbrir recusa o perfil travado");
  gv.ent = farol; nb = guiaBotoes(farol, bs);
  for (b = 0; b < nb && bs[b] != GB_TELA; b++) {}
  assert(b < nb);
  guiaAgir(b); quadros(4);
  confere(!resolver_aberto() && !guiaAberto && focoOp == AJ_FAROL && pediuTela == tela0,
          "r3: \"Abrir o Farol\" do Guia no perfil travado foca AJ_FAROL sem abrir o Farol");
  valor[AJ_PREVIA_PROVEDOR] = 1; valor[AJ_SEEKR_LIGADO] = 1;
  ajSeekrAtivarDepois = 1; ajSeekrAtivarPerfil = perfis_ativo();
  quadros(2);
  confere(!ajSeekrAtivarDepois && ajSeekrAtivarPerfil < 0 && valor[AJ_SEEKR_LIGADO] == 1,
          "r3: a espera do pareamento OpenSeek morre com a trava infantil, sem ligar as miniaturas");
  if (resolver_aberto()) resolver_fechar();
  perfil_ajustes_travar(3, 0); perfil_infantil_definir(3, 0); perfil_infantil_esquecer();
  perfis_teste_definir(nomes, NULL, 3, 1);
  ajustes_iniciar(); quadros(4);
  ajustes_abrir_no_guia(0); ajustes_iniciar(); quadros(4);
  confere(guiaAberto && pfTela != PF_BLOQUEIO, "r3: sem trava, \"Abrir o guia\" abre o guia (controle)");
  guiaFechar(); quadros(2);
  valor[AJ_SEEKR_LIGADO] = lig0; valor[AJ_PREVIA_PROVEDOR] = prov0; previaAplicar();
}
// PR #880 r3 (P1): with thumbnails saved as Off and no credential, the chosen
// provider's credential row stays reachable; test/strip/tuning/state stay
// hidden; changing provider drops the "turn on when the credential arrives".
static void r3MiniaturasDesligadas(void) {
  int lig0 = valor[AJ_SEEKR_LIGADO], prov0 = valor[AJ_PREVIA_PROVEDOR], av0 = valor[AJ_AVANCADAS];
  assert(!seekrChave[0] && !openseek_pareado());
  valor[AJ_AVANCADAS] = 0; valor[AJ_SEEKR_LIGADO] = 1;
  assert(definirValorDireto(AJ_PREVIA_PROVEDOR, 0) || valor[AJ_PREVIA_PROVEDOR] == 0);
  confere(!lig(AJ_SEEKR_LIGADO) && !uxDepOculta(AJ_PREVIA_PROVEDOR) && !uxDepOculta(AJ_SEEKR_CHAVE),
          "r3: Seekr, miniaturas desligadas e sem chave: a chave do Seekr fica visivel");
  confere(uxDepOculta(AJ_SEEKR_TESTAR) && uxDepOculta(AJ_SEEKR_FITA) && uxDepOculta(AJ_SEEKR_AJUSTE) &&
          uxDepOculta(AJ_OPENSEEK_SERVIDOR),
          "r3: Seekr desligado: teste, fita, ajuste e o OpenSeek seguem ocultos");
  assert(definirValorDireto(AJ_PREVIA_PROVEDOR, 1));
  assert(openseek_definir_endereco(""));
  confere(!uxDepOculta(AJ_OPENSEEK_SERVIDOR) && uxDepOculta(AJ_OPENSEEK_PAREAR) && uxDepOculta(AJ_SEEKR_CHAVE),
          "r3: OpenSeek desligado e sem endereco: o endereco do servidor fica visivel");
  assert(openseek_definir_endereco("192.168.1.5:8787") && openseek_endereco()[0]);
  confere(!uxDepOculta(AJ_OPENSEEK_SERVIDOR) && !uxDepOculta(AJ_OPENSEEK_PAREAR) &&
          uxDepOculta(AJ_OPENSEEK_ESTADO) && uxDepOculta(AJ_OPENSEEK_COMPART) && uxDepOculta(AJ_OPENSEEK_ULT),
          "r3: OpenSeek desligado com endereco: pareamento visivel, estado e compartilhamento ocultos");
  ajSeekrAtivarDepois = 1; ajSeekrAtivarPerfil = perfis_ativo();
  assert(definirValorDireto(AJ_PREVIA_PROVEDOR, 0));
  confere(!ajSeekrAtivarDepois && ajSeekrAtivarPerfil < 0 && valor[AJ_SEEKR_LIGADO] == 1,
          "r3: trocar o provedor (definirValorDireto) cancela a ativacao pendente");
  assert(definirValorDireto(AJ_PREVIA_PROVEDOR, 1));
  ajSeekrAtivarDepois = 1; ajSeekrAtivarPerfil = perfis_ativo();
  valor[AJ_PREVIA_PROVEDOR] = 0;   // o provedor mudou por fora (reset, sync)
  quadros(2);
  confere(!ajSeekrAtivarDepois && ajSeekrAtivarPerfil < 0 && valor[AJ_SEEKR_LIGADO] == 1,
          "r3: o poll do pareamento OpenSeek desiste quando o provedor deixou de ser o OpenSeek");
  assert(openseek_definir_endereco(""));
  valor[AJ_SEEKR_LIGADO] = lig0; valor[AJ_PREVIA_PROVEDOR] = prov0; valor[AJ_AVANCADAS] = av0; previaAplicar();
}
// PR #880 r3 (P1): a number and a choice reached from "Diferentes do padrao"
// must show their editor (it was invisible) and Back must return to the route.
static void r3DifEditor(void) {
  static const int ops[2] = { AJ_PROXIMO_CONTAGEM, AJ_TELA_ABERTURA };
  int antes[AJ_N];
  memcpy(antes, valor, sizeof antes);
  valor[AJ_TAMANHO_AJUSTES] = 2; valor[AJ_ESCALA_TEXTO] = 2; gfx_escala_txt_definir(ajustes_escala_texto());
  layout_modo_definir(0); tela(1920, 1080);
  valor[AJ_PROXIMO_CONTAGEM] = valorPadrao[AJ_PROXIMO_CONTAGEM] == 20 ? 30 : 20;
  valor[AJ_TELA_ABERTURA] = (valorPadrao[AJ_TELA_ABERTURA] + 1) % nValores(AJ_TELA_ABERTURA);
  for (int k = 0; k < 2; k++) {
    int op = ops[k], idx = -1, t[4], v[4], p[4], n, alvos, salvo = valor[op], p0;
    const PonteiroAlvo *lv[64];
    char msg[200];
    triIniciar(); triUtilAbrir(TRI_U_DIF); quadros(30);
    for (int i = 0; i < uxNDifs; i++) if (uxDifs[i] == op) idx = i;
    snprintf(msg, sizeof msg, "r3: %s esta em Diferentes do padrao", rotuloOpcao(op));
    confere(idx >= 0, msg);
    if (idx < 0) continue;
    for (int i = 0; i < idx; i++) key(SDLK_DOWN);
    // The TV sheet takes the row to the option's own page (board Lv4UN); the
    // editor opens there and Back walks page -> sheet with the row kept.
    key(SDLK_RETURN); quadros(40);
    snprintf(msg, sizeof msg, "r3: %s aberto de Diferentes leva a pagina dele com a linha em foco", rotuloOpcao(op));
    confere(triBladeLayout() && triUtil == TRI_U_NADA && !uxEditor && focoOp == op && triIlha == TRI_LISTA && valor[op] == salvo, msg);
    key(SDLK_RETURN); quadros(40);
    n = triPilha(t, v, p);
    snprintf(msg, sizeof msg, "r3: %s: o editor abre sobre a pagina (n=%d)", rotuloOpcao(op), n);
    confere(uxEditor == 1 && uxOp == op && n >= 1 && t[n - 1] == TRI_PG_ED && v[n - 1] == op, msg);
    alvos = listar(pgInspIlha(), lv, 64);
    snprintf(msg, sizeof msg, "r3: o editor de %s e desenhado com alvos de ponteiro (%d)", rotuloOpcao(op), alvos);
    confere(alvos > 0 && ajPontEditor, msg);
    p0 = uxPendente;
    // A number moves with LEFT/RIGHT (UP/DOWN go to the "Restaurar" footer);
    // a choice list moves with UP/DOWN (RIGHT goes to the footer).
    { int numero = OPCOES[op].tipo == OP_NUMERO;
      key(numero ? SDLK_RIGHT : SDLK_UP); quadros(4);
      if (uxPendente == p0) { key(numero ? SDLK_LEFT : SDLK_DOWN); quadros(4); } }
    confere(uxEditor == 1 && uxPendente != p0 && valor[op] == salvo, "r3: as setas mudam o rascunho do editor sem gravar");
    key(SDLK_ESCAPE); quadros(30);
    confere(!uxEditor && triUtil == TRI_U_NADA && focoOp == op && valor[op] == salvo,
            "r3: Voltar fecha o editor e fica na pagina, sem gravar");
    key(SDLK_ESCAPE); quadros(30);
    confere(triUtil == TRI_U_DIF && uxNDifs && uxDifs[uxDifFoco] == op && valor[op] == salvo && triProfundidade() == 0,
            "r3: o segundo Voltar devolve Diferentes do padrao na mesma linha");
    key(SDLK_RETURN); quadros(40); key(SDLK_RETURN); quadros(40);
    alvos = listar(pgInspIlha(), lv, 64);
    { const PonteiroAlvo *outro = NULL;
      int pAntes = uxPendente;
      for (int i = 0; i < alvos && !outro; i++) if ((lv[i]->ativar || lv[i]->focar) && lv[i]->a != pAntes) outro = lv[i];
      if (outro) clicar(outro);
      confere(outro && (uxPendente != pAntes || valor[op] != salvo || !uxEditor),
              "r3: o editor responde ao ponteiro"); }
    if (uxEditor) key(SDLK_ESCAPE);
    quadros(20);
    valor[op] = salvo;
    triIniciar(); quadros(4);
  }
  memcpy(valor, antes, sizeof antes);
  gfx_escala_txt_definir(ajustes_escala_texto());
}
// Bright pixels (text) of the drawn frame inside the virtual rect `r`, minus `fora`.
static int luzEm(GfxRect r, GfxRect fora) {
  float sc = ajustes_tamanho_ajustes();
  int x0 = (int)fmaxf(0.0f, r.x * sc), x1 = (int)fminf((float)telaW, (r.x + r.w) * sc);
  int y0 = (int)fmaxf(0.0f, r.y * sc), y1 = (int)fminf((float)telaH, (r.y + r.h) * sc), n = 0;
  unsigned char *px;
  if (x1 <= x0 || y1 <= y0) return 0;
  px = malloc((size_t)telaW * telaH * 4); assert(px);
  glReadPixels(0, 0, telaW, telaH, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
    const unsigned char *c = px + ((size_t)(telaH - 1 - y) * telaW + x) * 4;
    float vx = x / sc, vy = y / sc;
    if (vx >= fora.x && vx < fora.x + fora.w && vy >= fora.y && vy < fora.y + fora.h) continue;
    if (c[0] > 150 && c[1] > 150 && c[2] > 150) n++;
  }
  free(px);
  return n;
}
// A luz media de um retangulo do quadro desenhado (o aviso sob o veu da folha).
static float luzMedia(GfxRect r) {
  float sc = ajustes_tamanho_ajustes(); double soma = 0; int n;
  int x0 = (int)fmaxf(0.0f, r.x * sc), x1 = (int)fminf((float)telaW, (r.x + r.w) * sc);
  int y0 = (int)fmaxf(0.0f, r.y * sc), y1 = (int)fminf((float)telaH, (r.y + r.h) * sc);
  unsigned char *px;
  if (x1 <= x0 || y1 <= y0) return 0;
  n = (x1 - x0) * (y1 - y0) * 4; px = malloc((size_t)n); assert(px);
  glReadPixels(x0, telaH - y1, x1 - x0, y1 - y0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int i = 0; i < n; i += 4) soma += px[i] + px[i + 1] + px[i + 2];
  free(px);
  return (float)(soma / (n / 4 * 3));
}
// Rodada 2: "Ajuste salvo" sai pela Ilha, no canto do relogio. A folha nasce nesse
// canto e o cobre inteiro, entao com ela na tela o aviso e do rodape; e o rodape
// aparece e apaga mesmo com a pagina de tras parada na copia (ajPisoPronto).
static void r5AvisoIlhaOuRodape(void) {
  GfxRect fo = folhaCaixa(), av; TxtLinha t; float com, sem; int parada;
  const float cantoD = NV_TELA_W - REL_MARGEM_D, topoI = REL_TOPO, baseI = REL_TOPO + REL_H, s = ajustes_tamanho_ajustes();
  confere(ajFolha.aberta && (fo.x + fo.w) * s > cantoD - 1.0f && fo.x * s < cantoD - 200.0f && fo.y * s <= topoI + 1.0f && (fo.y + fo.h) * s >= baseI,
          "r5: a folha ocupa o canto da Ilha (um aviso la cobriria o cabecalho dela)");
  confere(!ilha_tem("ajustes-salvo") && triRodapeAviso(), "r5: com a folha aberta \"Ajuste salvo\" nao vai para a Ilha");
  t = ajTxtC(TXT_V2_24, uxAviso, 700.0f);
  av = (GfxRect){ triAvisoFim(triXFim(), NV_VTELA_H - 46.0f) - t.w - 34.0f, NV_VTELA_H - 46.0f - 14.0f, t.w + 34.0f, 28.0f };
  uxAviso[0] = 0; quadros(20); SDL_Delay(200); quadros(4); SDL_Delay(200); quadros(4);
  parada = ajFolha.piso == 2; sem = luzMedia(av);
  uxNotificar("Ajuste salvo nesta TV."); uxAvisoAte = relogio + 600000; quadros(20);
  com = luzMedia(av);
  SDL_Delay(200); quadros(4); SDL_Delay(200); quadros(4);
  printf("r5: rodape sob a folha: luz %.2f sem aviso, %.2f com, %.2f com a pagina parada (copia em uso %d)\n", sem, com, luzMedia(av), parada);
  confere(parada && com > sem + 1.0f && luzMedia(av) > sem + 1.0f, "r5: o aviso do rodape aparece com a pagina parada atras da folha");
  uxAviso[0] = 0; quadros(20);
  confere(fabsf(luzMedia(av) - sem) < 0.5f, "r5: e apaga quando vence, sem ficar preso na copia");
  // Sem a folha: a Ilha diz, o rodape nao repete. Abrir a folha por cima tira o aviso do canto.
  key(SDLK_ESCAPE); quadros(60); triIniciar(); quadros(60);
  confere(!ajFolhaVisivel() && !ilha_tem("ajustes-salvo"), "r5: folha fechada");
  uxNotificar("Ajuste salvo nesta TV."); quadros(2);
  confere(ilha_tem("ajustes-salvo") && !uxAviso[0], "r5: sem folha \"Ajuste salvo\" sai pela Ilha");
  // O prazo do aviso conta em SDL_GetTicks: o relogio do teste volta para ele, senao venceria no ato.
  { Uint32 r0 = relogio, ja = SDL_GetTicks();
    if ((Sint32)(relogio - ja) > 0) relogio = ja;
    triUtilAbrir(TRI_U_DIF); quadros(3); relogio = (Sint32)(r0 - relogio) > 0 ? r0 : relogio; uxAvisoAte = relogio + 600000; quadros(2); }
  confere(ajFolhaVisivel() && !ilha_tem("ajustes-salvo") && triRodapeAviso(), "r5: a folha aberta por cima leva o aviso da Ilha para o rodape");
  quadros(60); key(SDLK_ESCAPE); quadros(60);
  confere(!ajFolhaVisivel() && !ilha_tem("ajustes-salvo"), "r5: o que o rodape ja disse a Ilha nao repete ao fechar a folha");
  uxAviso[0] = 0; ilha_retirar("ajustes-salvo");
  triUtilAbrir(TRI_U_DIF); quadros(5);   // quem chamou fecha a folha com Voltar
}
// PR #880 r5 (P1 visual): the "Ajuste salvo nesta TV." toast of the footer must
// never sit on Diferentes do padrao. The sheet (board Lv4UN) has no hint chips,
// so the contract is: toast and sheet do not cross, and the sheet does not
// change a pixel when the toast shows up or leaves.
static void r5DifAvisoSemDicas(void) {
  GfxRect fo = folhaCaixa(), aviso, nada = { -1, -1, 0, 0 };
  TxtLinha t = ajTxtC(TXT_V2_24, uxAviso, 700.0f);
  int cruza, comAviso, semAviso;
  char msg[240];
  aviso = (GfxRect){ triAvisoFim(triXFim(), NV_VTELA_H - 46.0f) - t.w - 34.0f - 4.0f, NV_VTELA_H - 46.0f - 22.0f, t.w + 34.0f + 8.0f, 44.0f };
  cruza = aviso.x < fo.x + fo.w && fo.x < aviso.x + aviso.w && aviso.y < fo.y + fo.h && fo.y < aviso.y + aviso.h;
  confere(triBladeLayout() && triUtil == TRI_U_DIF && ajFolha.aberta && uxAviso[0] && triRodapeAviso(),
          "r5: 130%: \"Ajuste salvo nesta TV.\" ativo no rodape com a folha Diferentes do padrao");
  comAviso = luzEm(fo, nada);
  uxAviso[0] = 0; quadros(2);
  semAviso = luzEm(fo, nada);
  snprintf(msg, sizeof msg, "r5: 130%%: o aviso nao toca a folha Diferentes "
           "(cruzam: %d; luz sem aviso %d, com aviso %d)", cruza, semAviso, comAviso);
  confere(!triRodapeAviso() && !cruza && semAviso > 200 && comAviso == semAviso, msg);
  uxNotificar("Ajuste salvo nesta TV."); uxAvisoAte = relogio + 600000; quadros(2);
  confere(triRodapeAviso() && luzEm(fo, nada) == comAviso, "r5: 130%: o aviso de volta nao muda a folha (sem sobreposicao)");
}
// PR #880 r3 (P2): at 130% text, "Restaurar tudo" / "Desfazer" stay whole inside
// the sheet, without crossing, and the list of differences stops above both.
static void r3DifPilulas130(void) {
  static const char *const rot[] = { "Restaurar tudo", "Desfazer" };
  const PonteiroAlvo *v; int n, antes[AJ_N], feitos = 0, undo0 = rvUndoN, linhas = 0, acoes = 0, acoesOk = 1;
  float s, topoPil, base, topoAc = 1e6f, fimAc = 0;
  const TfCena *c; const TfCmd *rl; GfxRect fo; float e;
  float ultimo = 0;
  memcpy(antes, valor, sizeof antes);
  valor[AJ_TAMANHO_AJUSTES] = 2; valor[AJ_ESCALA_TEXTO] = 5;
  gfx_escala_txt_definir(ajustes_escala_texto());
  layout_modo_definir(0); tela(1920, 1080);
  for (int i = secIni[0] + 1; i < secFim(0) && feitos < 16; i++) {
    int op = TELA[i].tipo == IT_OPC ? TELA[i].op : -1;
    if (op < 0 || !triMutavel(op) || !ajOpcaoDisponivel(op) || uxDiferente(op) || OPCOES[op].tipo != OP_ESCOLHA || nValores(op) < 2) continue;
    valor[op] = (valorPadrao[op] + 1) % nValores(op); if (uxDiferente(op)) feitos++;
  }
  rvUndoN = 1;
  triIniciar(); triUtilAbrir(TRI_U_DIF); quadros(30);
  for (int i = 0; i + 1 < uxNDifs; i++) key(SDLK_DOWN);
  // PR #880 r5: the "saved" toast on screen in the 130% capture.
  uxNotificar("Ajuste salvo nesta TV."); uxAvisoAte = relogio + 600000;
  quadros(60); png("r3-diferentes-130");
  r5DifAvisoSemDicas();
  s = ajustes_tamanho_ajustes();
  topoPil = triPilulasTopo(pgListaIlha(), rot, 2);
  base = triDifBase(pgListaIlha());
  confere(fabsf(base - (topoPil - 16.0f)) < 0.01f, "r3: triDifBase = topo das pilulas - 16");
  fo = folhaCaixa(); e = tfEscala(&ajFolha, tfCena(&ajFolha));
  n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) if (v[i].focar == afPontFocar) {
    if (!v[i].b) { linhas++; if (v[i].y + v[i].h > ultimo) ultimo = v[i].y + v[i].h; continue; }
    acoes++;
    if (v[i].x < fimAc - 0.5f || v[i].x < fo.x * s || v[i].x + v[i].w > (fo.x + fo.w) * s ||
        v[i].y + v[i].h > (fo.y + fo.h) * s) acoesOk = 0;
    fimAc = v[i].x + v[i].w; topoAc = fminf(topoAc, v[i].y);
  }
  // The text scale is fixed at 100% (ajustes_escala_texto returns 1.0f, before
  // this branch too), so the 130% the option stores does not reach the layout.
  confere(triBladeLayout() && acoes == 2 && acoesOk,
          "r3: 130%: Restaurar tudo / Desfazer inteiros dentro da folha, sem se cruzar");
  c = tfCena(&ajFolha); rl = c->rola >= 0 ? &c->c[c->rola] : NULL;
  confere(linhas > 0 && ultimo > 0 && ultimo <= topoAc + 0.5f, "r3: 130%: nenhuma linha de Diferentes invade as acoes");
  confere(uxDifFoco == uxNDifs - 1 && rl && focoNaFolha() && (ajFolha.cx.y + rl->r.y + rl->r.h) * e <= topoAc + 0.5f,
          "r3: 130%: a ultima linha em foco termina acima das acoes");
  uxNotificar("Ajuste salvo nesta TV."); uxAvisoAte = relogio + 600000; quadros(2);
  r5AvisoIlhaOuRodape();
  key(SDLK_ESCAPE); quadros(5);
  rvUndoN = undo0;
  memcpy(valor, antes, sizeof antes);
  gfx_escala_txt_definir(ajustes_escala_texto());
}
// PR #880 r3 (P2): txt_bloco_corta_bruto wraps and ellipsizes like
// txt_bloco_corta but never runs i18n again on an already localized text.
static void r3TextoBruto(void) {
  int id0 = valor[AJ_IDIOMA];
  const char *s = uxResumo(AJ_PREVIA_PROVEDOR);
  float corta, cortaBruto, bruto, traduzido;
  valor[AJ_IDIOMA] = IDIOMA_EN + 1;
  assert(strcmp(i18n(s), s));
  corta = txt_bloco_corta(TXT_V2_24, s, 255, 255, 255, 0, 0, 260.0f, 34.0f, 0.0f, 0);
  traduzido = txt_bloco(TXT_V2_24, s, 255, 255, 255, 0, 0, 260.0f, 34.0f, 0.0f, 0);
  cortaBruto = txt_bloco_corta_bruto(TXT_V2_24, s, 255, 255, 255, 0, 0, 260.0f, 34.0f, 0.0f, 0);
  bruto = txt_bloco_bruto(TXT_V2_24, s, 255, 255, 255, 0, 0, 260.0f, 34.0f, 0.0f, 0);
  printf("r3: bloco 260px: corta %.0f traduzido %.0f corta_bruto %.0f bruto %.0f\n", corta, traduzido, cortaBruto, bruto);
  confere(corta == traduzido && cortaBruto == bruto && cortaBruto != corta,
          "r3: txt_bloco_corta_bruto mede o texto como veio (sem i18n); txt_bloco_corta traduz");
  confere(txt_bloco_corta_bruto(TXT_V2_24, s, 255, 255, 255, 0, 0, 260.0f, 34.0f, 0.0f, 2) <= 2 * 34.0f + 1.0f,
          "r3: txt_bloco_corta_bruto respeita maxLinhas (corta com reticencias)");
  valor[AJ_IDIOMA] = id0;
}
// PR #880 r3 (P2): ajUtf8Aparar drops a lone lead byte left at the end.
static void r3Utf8Aparar(void) {
  static const struct { const char *in, *out; } casos[] = {
    { "abc\xC3", "abc" }, { "abc\xE2", "abc" }, { "abc\xF0", "abc" }, { "\xC3", "" },
    { "abc\xE2\x82", "abc" }, { "abc\xF0\x9F\x98", "abc" },
    { "abc\xC3\xA9", "abc\xC3\xA9" }, { "abc\xE2\x82\xAC", "abc\xE2\x82\xAC" }, { "abc", "abc" }, { "", "" },
  };
  int ok = 1;
  for (size_t i = 0; i < sizeof casos / sizeof casos[0]; i++) {
    char b[16];
    snprintf(b, sizeof b, "%s", casos[i].in);
    ajUtf8Aparar(b);
    if (strcmp(b, casos[i].out)) { ok = 0; printf("  ajUtf8Aparar caso %zu: \"%s\"\n", i, b); }
  }
  confere(ok, "r3: ajUtf8Aparar corta o byte lider isolado no fim (0xC3/0xE2/0xF0) e preserva o UTF-8 inteiro");
}
// PR #880 r4: the real keyboard path (text, then the action row's OK, then one
// Settings frame reads the result) for the field `campo` (0: no stCampo).
void teclado_teste_texto(const char *t);
void teclado_teste_foco(int f, int c);
int teclado_teste_fileira(void);
static int r4Digitar(int campo, const char *alfa, const char *t) {
  SDL_Event e; SDL_zero(e);
  stCampo = campo;
  teclado_abrir_com("R4", "", 200, alfa, NULL);
  teclado_teste_texto(t); teclado_teste_foco(0, 0);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_DOWN;
  for (int i = 0; i < 20; i++) teclado_evento(&e);
  // The TV sheet keeps the phone and voice row under the grid: Concluir is the
  // last key of the last grid row.
  if (teclado_teste_fileira() < 0) { e.key.keysym.sym = SDLK_UP; teclado_evento(&e); }
  e.key.keysym.sym = SDLK_RIGHT;
  for (int i = 0; i < 13; i++) teclado_evento(&e);
  e.key.keysym.sym = SDLK_RETURN; teclado_evento(&e);
  int fechou = !teclado_aberto();
  quadros(1);
  return fechou;
}
static void r4FecharTeclado(void) {
  if (teclado_aberto()) { SDL_Event e; SDL_zero(e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE; teclado_evento(&e); }
  quadros(1); teclado_esquecer(); stCampo = 0;
}
// PR #880 r4 (P1): with the kids lock on, nothing typed on the keyboard is saved
// (credential, font URL, preset, any other field) and the "turn on thumbnails
// when the credential arrives" wait dies even while the keyboard is still open
// (ajSeekrAtivarPerfil == -1). P2: the Guide's "Ver exemplo" obeys the lock too.
static void r4TecladoTravado(void) {
  static const char *const nomes[] = { "Ana", "Bia", "Cris" };
  int lig0 = valor[AJ_SEEKR_LIGADO], prov0 = valor[AJ_PREVIA_PROVEDOR], n0, ex = -1, b, bs[3], nb, ok;
  seekrDefinir(""); assert(!seekrChave[0] && openseek_definir_endereco(""));
  perfis_teste_definir(nomes, NULL, 3, 3);
  // P2: the Guide open, then the lock arrives before any frame (pfVigiar).
  assert(perfil_infantil_definir(3, 1));
  ajustes_iniciar(); quadros(4);
  for (int e = 0; e < GUIA_NENT && ex < 0; e++) if (GUIA_ENT[e].exemplo) ex = e;
  assert(ex >= 0);
  guiaAbrir(0); assert(guiaAberto);
  gv.ent = ex; nb = guiaBotoes(ex, bs);
  for (b = 0; b < nb && bs[b] != GB_EXEMPLO; b++) {}
  assert(b < nb);
  assert(perfil_ajustes_travar(3, 1) && pfBloqueado());
  guiaAgir(b);
  confere(!guiaExemplo && !guiaAberto, "r4: \"Ver exemplo\" do Guia com a trava infantil fecha o Guia, sem abrir o exemplo");
  quadros(4);
  assert(pfTela == PF_BLOQUEIO);

  valor[AJ_SEEKR_LIGADO] = 1; valor[AJ_PREVIA_PROVEDOR] = 0;
  ok = !previaAbrirFluxoCredencial();
  confere(ok && !ajSeekrAtivarDepois && !teclado_aberto(),
          "r4: previaAbrirFluxoCredencial recusa a trava infantil (sem espera, sem teclado)");
  ajSeekrAtivarDepois = 1; ajSeekrAtivarPerfil = -1; stCampo = AJ_SEEKR_CHAVE;
  teclado_abrir_com("R4", "", 90, SEEKR_ALFA, NULL);
  quadros(1);
  confere(!ajSeekrAtivarDepois && ajSeekrAtivarPerfil < 0,
          "r4: a espera ajSeekrAtivarDepois com perfil -1 (teclado aberto) morre com a trava infantil");
  r4FecharTeclado();
  ok = r4Digitar(AJ_SEEKR_CHAVE, SEEKR_ALFA, "abc123def456");
  confere(ok && !seekrChave[0] && !stCampo && valor[AJ_SEEKR_LIGADO] == 1,
          "r4: chave do Seekr digitada com a trava infantil e descartada (nada gravado, miniaturas seguem desligadas)");
  valor[AJ_PREVIA_PROVEDOR] = 1;
  ok = r4Digitar(AJ_OPENSEEK_SERVIDOR, ST_ALFA_PORTAL, "192.168.1.9:8787");
  confere(ok && !openseek_endereco()[0] && !stCampo,
          "r4: endereco OpenSeek digitado com a trava infantil e descartado");
  ok = ajFonteAplicar(AJ_FONTE_UI, ajFonteBase(AJ_FONTE_UI) + legfontes_n());
  confere(!ok && !ajFonteUrlOp && !teclado_aberto(), "r4: importar fonte por URL nao abre o teclado com a trava infantil");
  ajFonteUrlOp = AJ_FONTE_UI; ajFonteUrlSessao = nv_perfil_sessao_ler();
  teclado_abrir_com("R4", "", TECLADO_LONGO, CUR_ALFA_URL, NULL);
  quadros(1);
  confere(!ajFonteUrlOp && !teclado_aberto(), "r4: ajFonteUrlOp pendente e descartado (teclado fechado) com a trava infantil");
  r4FecharTeclado();
  n0 = ajPenSavedCount;
  ajPenSaveKeyboard = 1; ajPenSaveProfile = perfis_ativo();
  ok = r4Digitar(0, ST_ALFA_PORTAL, "Preset R4");
  confere(ok && ajPenSavedCount == n0 && !ajPenSaveKeyboard, "r4: preset digitado com a trava infantil nao e salvo");
  confere(pfTela == PF_BLOQUEIO && !guiaAberto, "r4: PF_BLOQUEIO segue na tela depois dos teclados descartados");
  png("r4-trava-teclado-descartado");
  perfil_ajustes_travar(3, 0); perfil_infantil_definir(3, 0); perfil_infantil_esquecer();
  perfis_teste_definir(nomes, NULL, 3, 1);
  ajustes_iniciar(); quadros(4);
  assert(openseek_definir_endereco(""));
  valor[AJ_SEEKR_LIGADO] = lig0; valor[AJ_PREVIA_PROVEDOR] = prov0; previaAplicar();
}
// PR #880 r4 (P1): a credential typed for one thumbnail provider is only taken
// while that provider is the chosen one (Seekr key; OpenSeek address/pairing).
static void r4CredencialProvedor(void) {
  int lig0 = valor[AJ_SEEKR_LIGADO], prov0 = valor[AJ_PREVIA_PROVEDOR], ok;
  seekrDefinir(""); assert(!seekrChave[0] && openseek_definir_endereco(""));
  assert(!pfBloqueado());
  valor[AJ_SEEKR_LIGADO] = 1;
  valor[AJ_PREVIA_PROVEDOR] = 1;
  ok = r4Digitar(AJ_SEEKR_CHAVE, SEEKR_ALFA, "abc123def456");
  confere(ok && !seekrChave[0] && !stCampo, "r4: chave do Seekr com o OpenSeek escolhido e descartada (seekrDefinir nao roda)");
  valor[AJ_PREVIA_PROVEDOR] = 0;
  ok = r4Digitar(AJ_OPENSEEK_SERVIDOR, ST_ALFA_PORTAL, "192.168.1.9:8787");
  confere(ok && !openseek_endereco()[0] && !stCampo,
          "r4: endereco OpenSeek com o Seekr escolhido e descartado (openseek_definir_endereco nao roda)");
  uxAviso[0] = 0;
  ok = r4Digitar(AJ_OPENSEEK_PAREAR, ST_ALFA_PORTAL, "zz");
  confere(ok && !uxAviso[0] && openseek_status(NULL, 0) != OSU_PAREANDO && !stCampo,
          "r4: codigo de pareamento com o Seekr escolhido e descartado (openseek_parear nao roda)");
  valor[AJ_PREVIA_PROVEDOR] = 1; uxAviso[0] = 0;
  ok = r4Digitar(AJ_OPENSEEK_PAREAR, ST_ALFA_PORTAL, "zz");
  confere(ok && strstr(uxAviso, "inválido") != NULL, "r4: com o OpenSeek escolhido o pareamento e tentado (controle)");
  valor[AJ_PREVIA_PROVEDOR] = 0;
  ok = r4Digitar(AJ_SEEKR_CHAVE, SEEKR_ALFA, "abc123def456");
  confere(ok && seekrChave[0], "r4: com o Seekr escolhido a chave do Seekr e gravada (controle)");
  seekrDefinir("");
  valor[AJ_PREVIA_PROVEDOR] = 0; valor[AJ_SEEKR_LIGADO] = 1;
  triBuscaAuthOp = AJ_OPENSEEK_SERVIDOR; triBuscaAuthSub = 0;
  triBuscaAutorizarExecutar();
  confere(triBuscaAuthOp < 0 && ajOpcaoDisponivel(AJ_OPENSEEK_SERVIDOR) && valor[AJ_PREVIA_PROVEDOR] == 1,
          "r4: triBuscaAutorizarExecutar escolhe o OpenSeek em runtime (ajOpcaoDisponivel), sem #ifdef");
  r4FecharTeclado();
  confere(!ajSeekrAtivarDepois, "r4: cancelar o teclado da credencial encerra a espera");
  assert(openseek_definir_endereco(""));
  valor[AJ_SEEKR_LIGADO] = lig0; valor[AJ_PREVIA_PROVEDOR] = prov0; previaAplicar();
}
// PR #880 r5 (P1 visual): portrait 1080 x 1920 keeps the same margin on both
// sides (the right one was 0: everything touched x = 1079).
static int simetrico(GfxRect r) { return fabsf((NV_VTELA_W - (r.x + r.w)) - r.x) < 1.0f; }
static void r5RetratoMargens(void) {
  const PonteiroAlvo *v; int n, alvos = 0, dentroOk = 1;
  GfxRect a, b, l;
  char msg[220];
  float sc, xf;
  layout_modo_definir(1); tela(1080, 1920);
  assert(ajRetrato());
  triIniciar(); triIrSecoes(); triSecFoco = 0; focarSecao(0); quadros(20);
  assert(triIlha == TRI_SECOES);
  b = triSecR();
  snprintf(msg, sizeof msg, "r5: retrato: triSecR simetrica (esq %.1f, dir %.1f)", b.x, NV_VTELA_W - (b.x + b.w));
  confere(simetrico(b) && b.x > 1.0f, msg);
  confere(fabsf(triXFim() - (NV_VTELA_W - triX0())) < 0.01f, "r5: retrato: triXFim = NV_VTELA_W - triX0");
  sc = ajustes_tamanho_ajustes(); xf = triXFim() * sc;
  n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) if (v[i].ativar == triPontSecaoAbrir) {
    alvos++;
    if (v[i].x + v[i].w > xf + 1.0f || v[i].x < triX0() * sc - 1.0f) {
      dentroOk = 0;
      printf("  secao %d: x %.1f..%.1f fora de %.1f..%.1f\n", v[i].a, v[i].x, v[i].x + v[i].w, triX0() * sc, xf);
    }
  }
  confere(alvos > 0 && dentroOk, "r5: retrato: alvos da faixa de secoes dentro de triX0..triXFim");
  key(SDLK_RETURN); quadros(30);
  assert(triIlha == TRI_LISTA);
  a = triIlha2R(); l = triListaR();
  snprintf(msg, sizeof msg, "r5: retrato: triIlha2R simetrica (esq %.1f, dir %.1f)", a.x, NV_VTELA_W - (a.x + a.w));
  confere(simetrico(a) && a.x > 1.0f, msg);
  snprintf(msg, sizeof msg, "r5: retrato: triListaR simetrica e dentro da tela (esq %.1f, dir %.1f)", l.x, NV_VTELA_W - (l.x + l.w));
  confere(simetrico(l) && l.x >= 0.0f && l.x + l.w <= NV_VTELA_W, msg);
  n = ponteiro_teste_lista(&v); alvos = 0; dentroOk = 1;
  for (int i = 0; i < n; i++) if (v[i].focar == ajPonteiroItem || v[i].ativar == ajPonteiroItem) {
    alvos++;
    if (v[i].x < l.x * sc - 1.0f || v[i].x + v[i].w > (l.x + l.w) * sc + 1.0f) dentroOk = 0;
  }
  confere(dentroOk, "r5: retrato: linhas da lista nao vazam a direita de triListaR");
  layout_modo_definir(0); tela(1920, 1080);
  sair = 0;
}
// PR #880 r6 (P1 visual): the portrait header subtracted triX0() again after
// triXFim() already did, so the header's round buttons ended ~74 px from the
// right edge instead of the ~37 px of the main card and Confirmar.
static void r6RetratoCabecalho(void) {
  int antesT = valor[AJ_TAMANHO_AJUSTES], antesE = valor[AJ_ESCALA_TEXTO];
  static const int escalas[] = { 2, 5 };
  char msg[260];
  assert(nv_inset_d == 0.0f);
  for (int k = 0; k < 2; k++) {
    const PonteiroAlvo *v; int n, chips = 0, txt;
    float sc, xf, x0, maisDir = 0.0f;
    valor[AJ_TAMANHO_AJUSTES] = 2; valor[AJ_ESCALA_TEXTO] = escalas[k]; gfx_escala_txt_definir(ajustes_escala_texto());
    txt = (int)(ajustes_escala_texto() * 100.0f + 0.5f);
    layout_modo_definir(1); tela(1080, 1920);
    assert(ajRetrato());
    triIniciar(); triIrSecoes(); triSecFoco = 0; focarSecao(0); quadros(30);
    sc = ajustes_tamanho_ajustes(); xf = triXFim() * sc; x0 = triX0() * sc;
    n = ponteiro_teste_lista(&v);
    for (int i = 0; i < n; i++) if (v[i].focar == triPontChip) {
      chips++;
      if (v[i].x + v[i].w > maisDir) maisDir = v[i].x + v[i].w;
    }
    snprintf(msg, sizeof msg, "r6: retrato texto %d%%: botoes do cabecalho %d, borda direita %.1f, triXFim %.1f, "
             "margem direita %.1f (esquerda %.1f), alinhada ao cartao e ao Confirmar", txt, chips, maisDir, xf, NV_TELA_W - maisDir, x0);
    confere(chips == TRI_C_N && fabsf(maisDir - xf) < 2.0f && fabsf((NV_TELA_W - maisDir) - x0) < 2.0f
            && NV_TELA_W - maisDir < 1.5f * x0, msg);
  }
  valor[AJ_TAMANHO_AJUSTES] = antesT; valor[AJ_ESCALA_TEXTO] = antesE; gfx_escala_txt_definir(ajustes_escala_texto());
  layout_modo_definir(0); tela(1920, 1080);
  sair = 0;
}
// PR #880 r5 (P1 C): an option this platform leaves out (foraDestaPlataforma,
// e.g. OpenSeek and the provider picker on the .wgt) is never indexed by the
// search, never opened from Spotlight, never asks for authorization and never
// runs it: Advanced, the thumbnail provider and the prerequisites stay as they are.
static void r5ForaDaPlataforma(void) {
  static AjusteBuscaResultado res[32];
  int antes[AJ_N], fora = 0, avancadas = 0, indexadas = 0, abriu = 0, pediu = 0, mudou = 0;
  int av0 = valor[AJ_AVANCADAS], foco0, controle = -1;
  assert(!pfBloqueado());
  layout_modo_definir(0); tela(1920, 1080);
  triIniciar(); quadros(4);
  valor[AJ_AVANCADAS] = 0;
  for (int op = 0; op < AJ_N; op++) {
    int nr;
    if (!foraDestaPlataforma(op)) continue;
    fora++;
    if (uxAvancada(op) || uxRequisito(op) >= 0) avancadas++;
    nr = ajustes_buscar(rotuloOpcao(op), res, 32);
    for (int i = 0; i < nr; i++) if (res[i].op == op) { indexadas++; printf("  indexada fora da plataforma: %s\n", CHAVE[op]); }
    nr = ajustes_buscar(CHAVE[op], res, 32);
    for (int i = 0; i < nr; i++) if (res[i].op == op) { indexadas++; printf("  indexada (chave) fora da plataforma: %s\n", CHAVE[op]); }
    uxAbrirOp = -1; ajustes_abrir_opcao(op);
    if (uxAbrirOp >= 0 && uxAbrirOp == op) { abriu++; printf("  Spotlight abre fora da plataforma: %s\n", CHAVE[op]); }
    uxAbrirOp = -1; uxAbrirSubacao = 0; uxVeioBusca = 0;
    triBuscaAuthOp = -1; triAbrirBuscaAutorizacao(op, 0);
    if (triBuscaAuthOp >= 0) { pediu++; printf("  autorizacao aberta fora da plataforma: %s\n", CHAVE[op]); }
    memcpy(antes, valor, sizeof antes); foco0 = focoOp;
    triBuscaAuthOp = op; triBuscaAuthSub = 0;
    triBuscaAutorizarExecutar();
    if (memcmp(antes, valor, sizeof antes) || focoOp != foco0 || teclado_aberto() || triBuscaAuthOp >= 0 || triSheetModo > 0) {
      mudou++; printf("  autorizacao executada fora da plataforma: %s\n", CHAVE[op]);
    }
    memcpy(valor, antes, sizeof antes);
    if (teclado_aberto()) r4FecharTeclado();
    triSheetModo = 0;
  }
  printf("r5: %d opcoes fora desta plataforma (%d avancadas ou com requisito)\n", fora, avancadas);
  confere(fora > 0 && avancadas > 0, "r5: ha opcoes fora desta plataforma com Avancadas/requisito para provar a guarda");
  confere(!indexadas, "r5: ajustes_buscar nunca indexa uma opcao fora desta plataforma");
  confere(!abriu, "r5: ajustes_abrir_opcao (Spotlight) recusa uma opcao fora desta plataforma");
  confere(!pediu, "r5: triAbrirBuscaAutorizacao recusa uma opcao fora desta plataforma");
  confere(!mudou, "r5: triBuscaAutorizarExecutar sai antes de Avancadas/provedor/requisitos fora desta plataforma");
  // Control: an advanced option that exists here still turns Advanced on.
  for (int i = 0; i < AJ_N_TELA && controle < 0; i++) {
    int op = TELA[i].tipo == IT_OPC ? TELA[i].op : -1;
    if (op >= 0 && uxAvancada(op) && uxRequisito(op) < 0 && ajOpcaoDisponivel(op) && !foraDestaPlataforma(op)) controle = op;
  }
  assert(controle >= 0);
  valor[AJ_AVANCADAS] = 0;
  triBuscaAuthOp = controle; triBuscaAuthSub = 0;
  triBuscaAutorizarExecutar();
  confere(lig(AJ_AVANCADAS) && focoOp == controle, "r5: controle: opcao avancada desta plataforma liga Avancadas e recebe o foco");
  // OpenSeek (only out of the .wgt): here it is in, so the search may switch the provider.
  if (!foraDestaPlataforma(AJ_OPENSEEK_SERVIDOR) && !foraDestaPlataforma(AJ_PREVIA_PROVEDOR)) {
    int prov0 = valor[AJ_PREVIA_PROVEDOR], lig0 = valor[AJ_SEEKR_LIGADO];
    valor[AJ_PREVIA_PROVEDOR] = 0; valor[AJ_SEEKR_LIGADO] = 1;
    triBuscaAuthOp = AJ_OPENSEEK_SERVIDOR; triBuscaAuthSub = 0;
    triBuscaAutorizarExecutar();
    confere(valor[AJ_PREVIA_PROVEDOR] == 1, "r5: OpenSeek desta plataforma: a busca escolhe o provedor OpenSeek (controle)");
    r4FecharTeclado();
    valor[AJ_PREVIA_PROVEDOR] = prov0; valor[AJ_SEEKR_LIGADO] = lig0; previaAplicar();
  }
  valor[AJ_AVANCADAS] = av0;
  triIniciar(); quadros(4);
}
int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  char dir[1024];
  int palcoOnly = argc > 1 && !strcmp(argv[1], "--palco");
  if (argc > 1 + palcoOnly) dirPng = argv[1 + palcoOnly];
  snprintf(dir, sizeof dir, "%s/nuvio-ajustes-tri-p1-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  win = SDL_CreateWindow("Settings P1", 0, 0, 1920, 1920, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win)); glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64); IMG_Init(IMG_INIT_PNG);
  gfx_icones_dir("deploy/app/art"); ajustes_recursos("deploy/app/art");
  dados_iniciar(dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", dir); player_dir(dir); fontefalha_dir(dir);
  ajustes_iniciar(); assert(gravar());
  layout_modo_definir(0); layout_tela_definir(1920, 1080);
  ponteiro_iniciar(); ponteiro_teste_toque(1); ponteiro_teste_relogio(agora); ponteiro_teste_janela(1920, 1080);
  quadros(5);
  if (palcoOnly) {
    palcoRetorno(); palcoSegmentada(); palcoProfundoRolado(); palcoChoiceEditorRender(); openingPreviews();
    return falhas ? 1 : 0;
  }
  retrato();
  alvosUtil();
  rolagem();
  escolhaSemInspetor();
  toque();
  difJanela();
  inlineToque();
  palcoSegmentada();
  palcoProfundoRolado();
  palcoChoiceEditorRender();
  openingPreviews();
  previaNaoAplica();
  escalas();
  r2EditoresFolha();
  r2CliqueSecaoNaoGrava();
  r2RolagemDoPai();
  r2TesteConexaoFalha();
  r2TravaInfantil();
  r3GuiaTravado();
  r3MiniaturasDesligadas();
  r3DifEditor();
  r3DifPilulas130();
  r3TextoBruto();
  r3Utf8Aparar();
  r4TecladoTravado();
  r4CredencialProvedor();
  r5RetratoMargens();
  r6RetratoCabecalho();
  r5ForaDaPlataforma();
  if (!falhas) puts("PASS: three-island Settings P1s: portrait rail, utility targets, scrolling, parental chooser");
  return falhas ? 1 : 0;
}
