// #579: interrupt horizontal scrolling with vertical navigation. The old
// row must finish its spring instead of freezing with a nonzero velocity
// (which also permanently disables the Home's idle artwork lookahead).
#include "../src/text.h"

// Observe the rendered year and first ranking panel independently of navigation.
static GLuint yearTexture;
static float yearX;
static GfxRect firstPanel;
static void observeText(TxtLinha line, float x, float y, float r, float g, float b, float a) {
  if (yearTexture && line.tex == yearTexture) yearX = x;
  txt_desenhar_tom(line, x, y, r, g, b, a);
}
static void observePanel(GfxRect rect, float radius, float r, float g, float b, float a) {
  if (!firstPanel.w && a == 0.94f && rect.h > 0 && fabsf(radius * rect.h - 18) < .01f)
    firstPanel = rect;
  gfx_cor(rect, radius, r, g, b, a);
}
#define txt_desenhar_tom observeText
#define gfx_cor observePanel
#include "../src/home.c"
#undef gfx_cor
#undef txt_desenhar_tom
#include "../src/menu.h"
#include <SDL2/SDL_image.h>
#include <assert.h>

static SDL_Window *window;
static Uint32 now = 1000;
static int failures;

static void key(SDL_Keycode code) {
  SDL_Event event = {.type = SDL_KEYDOWN};
  event.key.keysym.sym = code;
  home_evento(&event);
  event.type = SDL_KEYUP;
  home_evento(&event);
}

static void frames(int count) {
  for (int i = 0; i < count; i++) {
    now += 16;
    SDL_PumpEvents();
    tex_bombear(16);
    tex_novo_quadro(); txt_novo_quadro(); gfx_novo_quadro();
    gfx_sem_recorte();
    glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    home_atualizar(1.f / 60, now);
    home_desenhar(now);
    gfx_ambiente_descarregar();
  }
}

static void shot(const char *prefix, int layout, const char *phase) {
  char path[1024];
  unsigned char *pixels = malloc(1920 * 1080 * 4);
  SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(pixels && surface);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  for (int y = 0; y < 1080; y++)
    memcpy((char *)surface->pixels + y * surface->pitch,
           pixels + (size_t)(1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(path, sizeof path, "%s-L%d-%s.png", prefix, layout, phase);
  assert(IMG_SavePNG(surface, path) == 0);
  SDL_FreeSurface(surface);
  free(pixels);
}

static float scrollTarget(void) {
  TXT_INI();
  float target = alvoScrollFil(0, foco.coluna, scrollX[0], 0);
  TXT_FIM();
  return target;
}

static void check(int ok, const char *label, int layout) {
  printf("%s L%d: %s\n", ok ? "PASS" : "FAIL", layout, label);
  failures += !ok;
}

static GfxRect target(int row, int col) {
  for (int i = 0; i < navigationCount; i++)
    if (navigation[i].row == row && navigation[i].col == col) return navigation[i].rect;
  assert(0 && "missing card target");
  return (GfxRect){0};
}

// #260: NUVIO_TEST_HOME_RTL=1 captures both directions in the same scene.
static void checkDirection(const char *prefix) {
  assert(menu_iniciar());
  assert(!homeRtl() && !ajustes_menu_topo());
  GfxRect first = target(0, 0), next = target(0, 1);
  assert(first.w > next.w && first.x + first.w < next.x);
  shot(prefix, 0, "LTR");
  key(SDLK_LEFT);
  assert(home_pediu_menu() == 1);
  assert(ajustes_op_definir(ajustes_rapido_op("homeRtlLocal"), 0));
  ponteiro_iniciar();
  ponteiro_teste_toque(1);
  ponteiro_quadro(now);
  frames(1);
  ponteiro_desenhar();
  GfxRect mirrored = target(0, 0), neighbor = target(0, 1);
  assert(fabsf(first.x + first.w + mirrored.x - homeConteudoX() - homeConteudoDireita()) < 1);
  assert(neighbor.x + neighbor.w < mirrored.x);
  assert(fabsf(ancoraFoco.x - mirrored.x) < 1 && foco.coluna == 0);
  shot(prefix, 0, "RTL");
  const PonteiroAlvo *targets;
  int count = ponteiro_teste_lista(&targets);
  for (int col = 1; col >= 0; col--) {
    GfxRect rect = target(0, col);
    int hit = ponteiro_teste_hit(rect.x + rect.w / 2, rect.y + rect.h / 2);
    assert(hit >= 0 && hit < count && targets[hit].focar == ponteiroCard);
    targets[hit].focar(targets[hit].a, targets[hit].b);
    assert(foco.fileira == 0 && foco.coluna == col);
  }
  ponteiro_teste_toque(0);
  key(SDLK_RIGHT);
  assert(home_pediu_menu() == HOME_MENU_RTL);
  menu_abrir_rtl();
  SDL_Event event = {.type = SDL_KEYDOWN};
  event.key.keysym.sym = SDLK_RIGHT;
  menu_evento(&event);
  assert(menu_aberto());
  event.key.keysym.sym = SDLK_LEFT;
  menu_evento(&event);
  assert(!menu_aberto() && foco.coluna == 0);
  key(SDLK_LEFT);
  assert(foco.coluna == 1);
  key(SDLK_RIGHT);
  assert(foco.coluna == 0);
  for (int i = 0; i < 9; i++) key(SDLK_LEFT);
  frames(50);
  assert(scrollX[0] > 0 && foco.coluna == 9);
  assert(target(0, 9).x < target(0, 8).x);
  key(SDLK_DOWN);
  frames(20);
  assert(foco.fileira == 1 && fileiras[1].tipo == FILEIRA_POSTER);
  GfxRect row1First = target(1, 0), row1Next = target(1, 1);
  assert(row1Next.x + row1Next.w < row1First.x);
  for (int i = 0; i < 30 && foco.coluna > 0; i++) key(SDLK_RIGHT);
  assert(foco.coluna == 0);
  key(SDLK_RIGHT);
  assert(home_pediu_menu() == HOME_MENU_RTL);
  key(SDLK_LEFT);
  assert(foco.coluna == 1 && !home_pediu_menu());
  key(SDLK_RIGHT);
  assert(foco.coluna == 0);
  key(SDLK_DOWN);
  frames(20);
  assert(foco.fileira == 2 && fileiras[2].tipo == FILEIRA_POSTER);
  GfxRect row2First = target(2, 0), row2Next = target(2, 1);
  assert(row2Next.x + row2Next.w < row2First.x);
  key(SDLK_LEFT);
  assert(foco.coluna == 1 && !home_pediu_menu());
  puts("PASS Home RTL: bounds, menu return, scroll and later poster rows");
}

// #260: formas com larguras diferentes na mesma cena.
static const int styles[] = { FIL_TIPO_LARGA, FIL_TIPO_LINHA_TEMPO, FIL_TIPO_FICHA };

static TipoFileira expectedStyle(int r) {
  if (getenv("NUVIO_TEST_HOME_RTL_STYLES")) return tipoDaEscolha(styles[r]);
  if (ajustes_home_layout() == HOME_LAYOUT_DINAMICA && r == 1) return FILEIRA_LARGA;
  return FILEIRA_NORMAL;
}

static void checkDirectionAuto(const char *prefix, int landscape) {
  assert(menu_iniciar());
  assert(!homeRtl() && !ajustes_menu_topo());
  assert(fileiras[0].tipo == expectedStyle(0) && ajustes_posteres_deitados() == landscape);
  GfxRect first = target(0, 0), next = target(0, 1);
  assert(first.x + first.w < next.x);
  shot(prefix, ajustes_home_layout(), "AUTO-LTR");
  key(SDLK_LEFT);
  assert(home_pediu_menu() == 1);
  assert(ajustes_op_definir(ajustes_rapido_op("homeRtlLocal"), 0));
  ponteiro_iniciar();
  ponteiro_teste_toque(1);
  ponteiro_quadro(now);
  frames(1);
  ponteiro_desenhar();
  GfxRect mirrored = target(0, 0), neighbor = target(0, 1);
  shot(prefix, ajustes_home_layout(), "AUTO-RTL");
  assert(neighbor.x + neighbor.w < mirrored.x);
  assert(fabsf(ancoraFoco.x - mirrored.x) < 1 && foco.coluna == 0);
  const PonteiroAlvo *targets;
  int count = ponteiro_teste_lista(&targets);
  for (int col = 1; col >= 0; col--) {
    GfxRect rect = target(0, col);
    int hit = ponteiro_teste_hit(rect.x + rect.w / 2, rect.y + rect.h / 2);
    assert(hit >= 0 && hit < count && targets[hit].focar == ponteiroCard);
    targets[hit].focar(targets[hit].a, targets[hit].b);
    assert(foco.fileira == 0 && foco.coluna == col);
  }
  ponteiro_teste_toque(0);
  key(SDLK_RIGHT);
  assert(home_pediu_menu() == HOME_MENU_RTL);
  menu_abrir_rtl();
  SDL_Event event = {.type = SDL_KEYDOWN};
  event.key.keysym.sym = SDLK_RIGHT;
  menu_evento(&event);
  assert(menu_aberto());
  event.key.keysym.sym = SDLK_LEFT;
  menu_evento(&event);
  assert(!menu_aberto() && foco.coluna == 0);
  key(SDLK_LEFT);
  assert(foco.coluna == 1);
  key(SDLK_RIGHT);
  assert(foco.coluna == 0);
  for (int i = 0; i < 9; i++) key(SDLK_LEFT);
  frames(50);
  assert(scrollX[0] > 0 && foco.coluna == 9);
  assert(target(0, 9).x < target(0, 8).x);
  key(SDLK_DOWN);
  frames(20);
  assert(foco.fileira == 1 && fileiras[1].tipo == expectedStyle(1));
  GfxRect row1First = target(1, 0), row1Next = target(1, 1);
  assert(row1Next.x + row1Next.w < row1First.x);
  for (int i = 0; i < 30 && foco.coluna > 0; i++) key(SDLK_RIGHT);
  assert(foco.coluna == 0);
  key(SDLK_RIGHT);
  assert(home_pediu_menu() == HOME_MENU_RTL);
  key(SDLK_LEFT);
  assert(foco.coluna == 1 && !home_pediu_menu());
  key(SDLK_RIGHT);
  assert(foco.coluna == 0);
  key(SDLK_DOWN);
  frames(20);
  assert(foco.fileira == 2 && fileiras[2].tipo == expectedStyle(2));
  GfxRect row2First = target(2, 0), row2Next = target(2, 1);
  assert(row2Next.x + row2Next.w < row2First.x);
  key(SDLK_LEFT);
  assert(foco.coluna == 1 && !home_pediu_menu());
  if (ajustes_home_layout() == HOME_LAYOUT_DINAMICA) {
    home_ir_topo();
    frames(60);
    assert(focoHero && heroNLista() > 1);
    for (int i = 0; i < heroNLista() && heroPosDe(heroIntencao()) > 0; i++) key(SDLK_RIGHT);
    key(SDLK_RIGHT);
    assert(home_pediu_menu() == HOME_MENU_RTL);
    key(SDLK_LEFT);
    assert(heroPosDe(heroIntencao()) == 1);
    key(SDLK_RIGHT);
    assert(heroPosDe(heroIntencao()) == 0);
  }
  puts("PASS Home RTL: catalogue rows");
}

static void checkRowDetails(const char *prefix) {
  const float bounds = homeConteudoX() + homeConteudoDireita();
  fileiras[0].tipo = FILEIRA_LINHA_TEMPO;
  frames(70);
  TxtLinha year = txt_linha(TXT_ROW_TITULO, "2024", 255, 255, 255, 255);
  yearTexture = year.tex;
  assert(yearTexture);
  frames(1);
  float right = yearX;
  assert(right > NV_TELA_W / 2);
  assert(ajustes_op_definir(ajustes_rapido_op("homeRtlLocal"), 0));
  frames(1);
  check(fabsf(yearX + year.w + right - bounds) < 1, "year mirrors with plain title", 0);
  fileiras[0].vistosOcultos = 1;
  frames(1);
  check(fabsf(yearX - right) < 1, "year stays right with compound title", 0);
  shot(prefix, 0, "YEAR-RTL");

  assert(ajustes_op_definir(ajustes_rapido_op("homeRtlLocal"), 1));
  fileiras[0].vistosOcultos = 0;
  fileiras[0].tipo = FILEIRA_TOP10;
  fileiras[0].stackN = fileiras[0].n;
  fileiras[0].n = (fileiras[0].stackN + 2) / 3;
  fileiras[0].escala = 1.15f;
  frames(70);
  firstPanel = (GfxRect){0};
  frames(1);
  GfxRect panel = firstPanel;
  assert(panel.w > 0 && fabsf(target(0, 0).w - panel.w) > 1);
  shot(prefix, 0, "STACK-LTR");
  assert(ajustes_op_definir(ajustes_rapido_op("homeRtlLocal"), 0));
  firstPanel = (GfxRect){0};
  frames(1);
  check(firstPanel.w == panel.w && fabsf(firstPanel.x + panel.w + panel.x - bounds) < 1,
        "scaled Top 10 panel mirrors at focus", 0);
  shot(prefix, 0, "STACK-RTL");
}

int main(int argc, char **argv) {
  assert(argc == 2);
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  window = SDL_CreateWindow("Home scroll #579", 0, 0, 1920, 1080,
                            SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(window && SDL_GL_CreateContext(window));
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1));
  dados_iniciar("deploy/app/art");
  tex_iniciar(64); gfx_icones_dir("deploy/app/art");
  artehero_definir_falhou(tex_falhou);
  assert(home_iniciar("deploy/app/art"));
  AddonRemoto addon = {.nome = "Offline", .url = "local", .ativo = 1};
  assert(addons_definir_lista(&addon, 1));
  enum { ROWS = 3, ITEMS = 24 };
  static CatItem items[ROWS * ITEMS];
  static CatFileira rows[ROWS];
  const int landscape = getenv("NUVIO_TEST_HOME_RTL_LANDSCAPE") != NULL;
  const int dynamic = getenv("NUVIO_TEST_HOME_RTL_DYNAMIC") != NULL;
  const int details = getenv("NUVIO_TEST_HOME_RTL_DETAILS") != NULL;
  const int testStyles = getenv("NUVIO_TEST_HOME_RTL_STYLES") != NULL;
  const int testRtlAuto = dynamic || testStyles || landscape || getenv("NUVIO_TEST_HOME_RTL_AUTO") != NULL;
  for (int r = 0; r < ROWS; r++) {
    snprintf(rows[r].chave, sizeof rows[r].chave, "scroll_%d_movie", r);
    snprintf(rows[r].titulo, sizeof rows[r].titulo, "Catalogue %d", r + 1);
    snprintf(rows[r].tipo, sizeof rows[r].tipo, "movie");
    rows[r].ini = r * ITEMS; rows[r].n = ITEMS;
    fil_registrar(rows[r].chave, rows[r].titulo, "Offline", "Filmes", ITEMS);
    if (testStyles) assert(fil_definir_tipo(rows[r].chave, styles[r]));
    else if (!testRtlAuto)
      assert(fil_definir_tipo(rows[r].chave, FIL_TIPO_CARTAZ));
  }
  for (int i = 0; i < ROWS * ITEMS; i++) {
    if (details) snprintf(items[i].meta, sizeof items[i].meta, "2024");
    snprintf(items[i].imdb, sizeof items[i].imdb, "tt90%05d", i);
    snprintf(items[i].tipo, sizeof items[i].tipo, "movie");
    snprintf(items[i].titulo, sizeof items[i].titulo, "Offline movie %d", i + 1);
    snprintf(items[i].sinopse, sizeof items[i].sinopse, "Local catalogue scroll regression fixture.");
    snprintf(items[i].poster, sizeof items[i].poster, "deploy/app/art/poster/%02d.jpg", i % 8);
    snprintf(items[i].backdrop, sizeof items[i].backdrop, "deploy/app/art/%02d.jpg", i % 8);
  }
  cat_definir_tudo(items, ROWS * ITEMS, rows, ROWS);
  const int testRtl = details || getenv("NUVIO_TEST_HOME_RTL") != NULL || testRtlAuto;
  for (int layout = dynamic ? HOME_LAYOUT_DINAMICA : 0; layout < HOME_LAYOUT_N; layout++) {
    char path[1024];
    snprintf(path, sizeof path, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
    FILE *file = fopen(path, "w"); assert(file);
    fprintf(file, "homeLayoutLocal %d\nvidroLocal 1\nanimacoes 0\n"
                  "focusedPosterBackdropExpandEnabled %d\ntrailerHero 1\nsocialLocal 1\nidioma 0\n", layout, !testRtl);
    if (testRtl) fprintf(file, "focusedPosterBackdropExpandDelaySeconds 1\n");
    if (testRtlAuto) fprintf(file, "modernLandscapePostersEnabled %d\nformaCartoesLocal 0\n", !landscape);
    fclose(file); ajustes_dir(getenv("NUVIO_DADOS"));
    if (dynamic) assert(ajustes_home_layout() == HOME_LAYOUT_DINAMICA);
    home_ir_topo(); frames(120);
    key(SDLK_DOWN); frames(90);
    assert(nFileiras == ROWS && foco.fileira == 0 && !focoHero);
    if (details) { checkRowDetails(argv[1]); break; }
    if (testRtlAuto) { checkDirectionAuto(argv[1], landscape); break; }
    if (testRtl) { checkDirection(argv[1]); break; }
    for (int i = 0; i < 12; i++) { key(SDLK_RIGHT); frames(2); }
    printf("L%d: rapid right row=%d column=%d type=%d x=%.2f velocity=%.2f\n",
           layout, foco.fileira, foco.coluna, fileiras[0].tipo, scrollX[0], velX[0]);
    fflush(stdout);
    assert(foco.coluna >= 10 && velX[0] > 120);
    int remembered = foco.coluna;
    float target = scrollTarget();
    assert(target - scrollX[0] > 10);
    key(SDLK_DOWN);
    assert(foco.fileira == 1 && foco.colunaLembrada[0] == remembered);
    Uint64 start = SDL_GetPerformanceCounter();
    frames(180);
    printf("L%d: interrupted row x=%.2f target=%.2f velocity=%.2f; %.2f ms/frame\n",
           layout, scrollX[0], target, velX[0],
           (SDL_GetPerformanceCounter() - start) * 1000.0 / SDL_GetPerformanceFrequency() / 180);
    check(fabsf(scrollX[0] - target) < .25f && fabsf(velX[0]) < .25f,
          "departed row settles at remembered column; idle lookahead unblocked", layout);
    shot(argv[1], layout, "departed");
    key(SDLK_UP); frames(18);
    shot(argv[1], layout, "return");
    // Interrupt in the opposite direction too, then alternate rows rapidly.
    frames(90);
    for (int i = 0; i < 7; i++) { key(SDLK_LEFT); frames(2); }
    target = scrollTarget();
    key(SDLK_DOWN); frames(1); key(SDLK_UP); frames(1); key(SDLK_DOWN);
    frames(180);
    check(fabsf(scrollX[0] - target) < .25f && fabsf(velX[0]) < .25f,
          "left scroll survives rapid row switches", layout);
  }
  tex_encerrar(); SDL_Quit();
  return failures ? 1 : 0;
}
