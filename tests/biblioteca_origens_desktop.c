// Regressão desktop do painel de origem da Biblioteca (PR 994): clique nas
// abas após escolher uma origem, clique fora do painel modal e roda do mouse
// até a última origem. Inclui biblioteca.c de produção para inspecionar o
// estado interno; todo o input passa por ponteiro.c de produção.
#ifndef BIB_FONTE
#define BIB_FONTE "../src/biblioteca.c"
#endif
#define perfis_ativo biborig_desktop_perfis_ativo
#define tex_obter_larg biborig_desktop_tex_obter_larg
#include BIB_FONTE
#undef perfis_ativo
#undef tex_obter_larg
#include <assert.h>
#include <sys/stat.h>

static int perfilTeste = 1;
int biborig_desktop_perfis_ativo(void) { return perfilTeste; }
GLuint biborig_desktop_tex_obter_larg(const char *url, float width) { (void)url; (void)width; return 0; }

#ifdef NV_DESKTOP_NATIVE_CONTROLS
unsigned desktop_native_sources(const DesktopSourceControl *controls, int count, void (*activate)(int),
                                float x, float y, float w, float h, float scale, float alpha) {
  (void)controls; (void)count; (void)activate; (void)x; (void)y; (void)w; (void)h; (void)scale; (void)alpha;
  return 0;
}
void desktop_native_profile_text(const char *text, float cx, float y, float size, int bold, float ink, float alpha) {
  (void)text; (void)cx; (void)y; (void)size; (void)bold; (void)ink; (void)alpha;
}
void desktop_native_profile_button(GfxRect rect, const char *title, int enabled, int selected, float alpha,
                                  void (*activate)(int, int), int tag, int slot) {
  (void)rect; (void)title; (void)enabled; (void)selected; (void)alpha; (void)activate; (void)tag; (void)slot;
}
int desktop_native_control(int slot, int kind, const char *title, int state, int enabled,
                           float x, float y, float w, float h, float alpha) {
  (void)slot; (void)kind; (void)title; (void)state; (void)enabled; (void)x; (void)y; (void)w; (void)h; (void)alpha;
  return 0;
}
int desktop_native_menu(const DesktopMenuItem *items, int count, float x, float y) {
  (void)items; (void)count; (void)x; (void)y; return -1;
}
void desktop_native_init(SDL_Window *window) { (void)window; }
void desktop_native_sidebar(float fraction, float reveal) { (void)fraction; (void)reveal; }
int desktop_native_search(const char *query, float x, float y, float w, float h) {
  (void)query; (void)x; (void)y; (void)w; (void)h; return 0;
}
void desktop_native_finish(void) {}
void desktop_native_appearance(const char *name) { (void)name; }
int desktop_native_fullscreen(void) { return 0; }
void desktop_native_capture_fullscreen(int width, int height) { (void)width; (void)height; }
int desktop_native_dark(void) { return 1; }
int desktop_native_swipes(void) { return 1; }
int desktop_native_alert(const char *title, const char *message, const char *const *buttons, int count,
                         int destructive, const char *text, int secure) {
  (void)title; (void)message; (void)buttons; (void)count; (void)destructive; (void)text; (void)secure; return 0;
}
int desktop_native_alert_result(char *text, int size) {
  if (text && size > 0) text[0] = 0;
  return -2;
}
#endif

static Uint32 relogio = 1000;
static Uint32 testeAgora(void) { return relogio; }
static int falhas;
static void check(int ok, const char *msg) {
  if (ok) return;
  falhas++;
  printf("FAIL %s\n", msg);
}
static void entregar(const SDL_Event *e) { biblioteca_evento(e); }
static void frame(int n) {
  for (int i = 0; i < n; i++) {
    SDL_PumpEvents();
    tex_novo_quadro();
    glClear(GL_COLOR_BUFFER_BIT);
    ponteiro_quadro(relogio);
    biblioteca_atualizar_(1.0f / 60.0f, relogio);
    biblioteca_desenhar(relogio);
    ponteiro_desenhar();
    relogio += 16;
  }
}
static void mouseButton(Uint32 type, float x, float y) {
  SDL_Event e; SDL_zero(e);
  e.type = type; e.button.button = SDL_BUTTON_LEFT; e.button.x = (int)x; e.button.y = (int)y;
  ponteiro_evento(&e, entregar);
}
static void mouseMove(float x, float y) {
  SDL_Event e; SDL_zero(e);
  e.type = SDL_MOUSEMOTION; e.motion.x = (int)x; e.motion.y = (int)y;
  ponteiro_evento(&e, entregar);
}
static void wheel(float x, float y, float amount) {
  SDL_Event e; SDL_zero(e);
  mouseMove(x, y);
  e.type = SDL_MOUSEWHEEL;
  e.wheel.x = 0; e.wheel.y = amount < 0 ? -1 : 1;
  e.wheel.preciseX = 0; e.wheel.preciseY = amount;
  e.wheel.mouseX = (int)x; e.wheel.mouseY = (int)y;
  ponteiro_evento(&e, entregar);
}
static const PonteiroAlvo *target(PonteiroFn fn, int a, int useA) {
  const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++)
    if ((v[i].focar == fn || v[i].ativar == fn) && (!useA || v[i].a == a)) return &v[i];
  return NULL;
}
static const PonteiroAlvo *targetActivate(PonteiroFn fn) {
  const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) if (v[i].ativar == fn) return &v[i];
  return NULL;
}
static void clickAt(float x, float y) {
  mouseMove(x, y); frame(1);
  mouseButton(SDL_MOUSEBUTTONDOWN, x, y); relogio += 40;
  mouseButton(SDL_MOUSEBUTTONUP, x, y); frame(4);
}
static void clickTarget(const PonteiroAlvo *t) {
  clickAt(t->x + t->w * .5f, t->y + t->h * .5f);
}
static int serverRowsFake(int i, const char **name, const char **sub, int *count) {
  static const char *names[] = {"Plex", "Jellyfin", "Emby", "Servidor extra"};
  if (i < 0 || i >= 4) return 0;
  *name = names[i]; *sub = "1 servidor"; *count = 1;
  return 1;
}
static int visibleOriginMax(int *count) {
  const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v), max = -1, c = 0;
  for (int i = 0; i < n; i++) if (v[i].focar == ponteiroOrigem) {
    c++; if (v[i].a > max) max = v[i].a;
  }
  if (count) *count = c;
  return max;
}
static void settleClosedPanel(void) {
  origensAbertas = 0; focoOrigem = 0; animOrig = flipDe = velOrig = 0.0f;
  frame(3);
}
static void openPanel(void) {
  settleClosedPanel();
  const PonteiroAlvo *t = targetActivate(desktopOrigemAbrir);
  if (!t) { check(0, "setup: pílula de origem sem alvo"); return; }
  clickTarget(t);
  frame(3);
}

int main(void) {
  mkdir(getenv("NUVIO_DADOS"), 0700);
  dados_iniciar(getenv("NUVIO_DADOS"));
  assert(SDL_Init(SDL_INIT_VIDEO) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_Window *window = SDL_CreateWindow("biborig", 0, 0, 1920, 1200, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(window);
  SDL_GLContext context = SDL_GL_CreateContext(window);
  assert(context && gfx_iniciar() && txt_iniciar("deploy/app", 1));
  layout_janela_definir(1920, 1200); layout_tela_definir(1920, 1200);
  glViewport(0, 0, 1920, 1200); gfx_tamanho_alvo(1920, 1200);
  ponteiro_teste_janela((int)NV_TELA_W, (int)NV_TELA_H);
  ponteiro_teste_relogio(testeAgora);

  static CatItem items[8];
  for (int i = 0; i < 8; i++) {
    snprintf(items[i].imdb, sizeof items[i].imdb, "tt990%02d", i);
    snprintf(items[i].tipo, sizeof items[i].tipo, "movie");
    snprintf(items[i].titulo, sizeof items[i].titulo, "Titulo %d", i);
    snprintf(items[i].origem, sizeof items[i].origem, "addon.%d", i);
    items[i].naLista = 1;
    items[i].listaFontes = 1u << AJ_SALVOS_LOCAL;
  }
  cat_definir(items, 8);
  biblioteca_origens_servidores(serverRowsFake, NULL);
  biblioteca_iniciar();
  modo = MODO_PARAVER; tipo = TIPO_TODOS; ordem = ORD_ADICIONADOS; origem = ORIG_TODAS;
  exibicao = VIS_CARTAZ; animTela = animVista = 1.0f;
  reconstruir();
  montarOrigensVisiveis();
  check(origensOverlay() && layout_desktop_ativo(), "setup: precisa do overlay desktop");
  check(nOrigVis >= 12, "setup: origens insuficientes para rolagem");

  // 1. Selecionar uma origem e depois clicar numa aba escolhe a aba; não
  // reabre o painel porque o foco da pílula ficou para trás.
  openPanel();
  check(origensAbertas && focoOrigem, "T1 setup: painel não abriu");
  const PonteiroAlvo *row = target(ponteiroOrigem, 1, 1);
  check(row != NULL, "T1 setup: linha de origem ausente");
  if (row) clickTarget(row);
  check(!origensAbertas && focoPilula, "T1 setup: escolha não voltou à pílula");
  settleClosedPanel();
  int modeBefore = modo;
  const PonteiroAlvo *tab = target(ponteiroModo, MODO_ASSISTIDOS, 1);
  if (!tab) tab = target(ponteiroModo, MODO_ANDAMENTO, 1);
  check(tab != NULL, "T1 setup: aba ausente");
  if (tab) clickTarget(tab);
  printf("T1 mode=%d before=%d open=%d focusPill=%d\n", modo, modeBefore, origensAbertas, focoPilula);
  check(modo != modeBefore, "T1: clique na aba não trocou o modo");
  check(!origensAbertas, "T1: clique na aba reabriu o painel de origem");

  // 2. Com o painel modal aberto, o clique no lugar do primeiro cartaz não
  // pode atravessar para a grade. No comportamento corrigido o véu fecha o painel.
  modo = MODO_PARAVER; origem = ORIG_TODAS; serverFilter = -1; exibicao = VIS_CARTAZ; reconstruir();
  frame(2);
  const PonteiroAlvo *cell = target(ponteiroCelula, 0, 1);
  check(cell != NULL, "T2 setup: cartaz ausente");
  float cellX = cell ? cell->x + cell->w * .5f : -1.0f, cellY = cell ? cell->y + cell->h * .5f : -1.0f;
  openPanel();
  check(origensAbertas, "T2 setup: painel não abriu");
  frame(2);
  pedido = -1;
  if (cell) clickAt(cellX, cellY);
  printf("T2 pedido=%d open=%d focusOrigin=%d focusRow=%d\n", pedido, origensAbertas, focoOrigem, foco.fileira);
  check(pedido < 0, "T2: clique atravessou o painel e abriu o cartaz");
  check(!origensAbertas, "T2: clique no véu não fechou o painel");
  pedido = -1;

  // 3. A janela inicial mostra só parte das origens. A roda precisa rolar o
  // painel até a última sem mover a grade por baixo.
  modo = MODO_PARAVER; origem = ORIG_TODAS; serverFilter = -1; exibicao = VIS_CARTAZ; reconstruir();
  openPanel();
  frame(2);
  int count0 = 0, max0 = visibleOriginMax(&count0);
  const PonteiroAlvo *bottom = target(ponteiroOrigem, max0, 1);
  check(bottom != NULL, "T3 setup: última linha visível ausente");
  check(max0 >= 0 && max0 < nOrigVis - 1, "T3 setup: painel já mostra todas as origens");
  if (bottom) { mouseMove(bottom->x + bottom->w * .5f, bottom->y + bottom->h * .5f); frame(3); }
  float scrollBefore = scrollY;
  float wheelX = bottom ? bottom->x + bottom->w * .5f : 0.0f;
  float wheelY = bottom ? bottom->y + bottom->h * .5f : 0.0f;
  // Um entalhe comum de mouse no desktop é uma unidade SDL. Entalhes a
  // intervalos reais de clique precisam avançar o painel sem exigir um gesto
  // longo de trackpad.
  if (bottom) {
    for (int i = 0; i < 3; i++) {
      wheel(wheelX, wheelY, -1.0f);
      frame(5);
    }
  }
  int countNotches = 0, maxNotches = visibleOriginMax(&countNotches);
  printf("T3A notchMax=%d initialMax=%d\n", maxNotches, max0);
  check(maxNotches >= max0 + 2, "T3A: entalhes espaçados da roda não rolaram o painel");
  // Completa com entalhes fortes até o fim e espera a inércia parar; depois o
  // hover sobre uma linha acima da última não pode rebobinar o painel nem
  // mover o alvo sob o cursor.
  if (bottom) {
    for (int i = 0; i < 5; i++) {
      wheel(wheelX, wheelY, -8.0f);
      frame(10);
    }
    frame(80);
  }
  int countWheel = 0, maxWheel = visibleOriginMax(&countWheel);
  const PonteiroAlvo *aboveBottom = target(ponteiroOrigem, maxWheel - 2, 1);
  if (aboveBottom) {
    mouseMove(aboveBottom->x + aboveBottom->w * .5f, aboveBottom->y + aboveBottom->h * .5f);
    frame(3);
  }
  int countAfterHover = 0, maxAfterHover = visibleOriginMax(&countAfterHover);
  printf("T3 nOrigVis=%d visible0=%d/%d wheelMax=%d hoverMax=%d sel=%d gridScroll=%.1f delta=%.1f\n",
         nOrigVis, count0, max0, maxWheel, maxAfterHover, origemSel, scrollY, scrollY - scrollBefore);
  check(maxWheel == nOrigVis - 1, "T3: roda não alcançou a última origem");
  check(maxAfterHover == maxWheel, "T3B: hover acima da última linha desfez a rolagem");
  check(fabsf(scrollY - scrollBefore) < 0.001f, "T3: roda moveu a grade por baixo do painel");

  txt_encerrar(); gfx_encerrar();
  SDL_GL_DeleteContext(context); SDL_DestroyWindow(window); SDL_Quit();
  if (falhas) { printf("biblioteca_origens_desktop: FAIL %d\n", falhas); return 1; }
  printf("biblioteca_origens_desktop: PASS\n");
  return 0;
}
