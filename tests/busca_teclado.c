// Search: gap under the top menu pill at every text scale, and the ?!# page
// typing accents and punctuation (UTF-8) into the live query.
#include <assert.h>
#include <stdio.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
// The pill sits at fixed REAL px (what the TCL shows at 80%), the Search screen
// measures in virtual px (real / text scale).
static int pilula_falsa(float *x, float *y, float *w, float *h) {
  *x = 34; *y = 35; *w = 150; *h = 45;
  return 1;
}
#define menu_pilula_rect pilula_falsa
#ifndef BUSCA_C
#define BUSCA_C "../src/busca.c"
#endif
#define NV_BUSCA_TESTE_CURSOR 1
#include BUSCA_C

#define GAP_MIN 20.0f
static int busca_teclado_gap(void) {
  static const float escalas[] = { 0.8f, 1.0f, 1.3f };
  int bad = 0;
  for (int i = 0; i < 3; i++) {
    float x, y, w, h, gap;
    gfx_escala_txt_definir(escalas[i]);
    TXT_INI();
    pilula_falsa(&x, &y, &w, &h);
    gap = buTopoEsq() - (y + h) / gfx_escala_txt();
    printf("%s gap pilula->campo %.0f%%: %.1f px (min %.0f)\n", gap >= GAP_MIN ? "PASS" : "FAIL",
           escalas[i] * 100, gap, GAP_MIN);
    bad |= gap < GAP_MIN;
    TXT_FIM();
  }
  gfx_escala_txt_definir(1.0f);
  return bad;
}

#ifndef SO_GAP
static void mistoReset(void) {
  layoutKb = KB_LAYOUT_ARABE;
  snprintf(consulta, sizeof consulta, "%s", "ab \xd8\xa7\xd8\xa8\xd8\xaa");   // ab ابت
  nConsulta = (int)strlen(consulta);
  cursorApp = -1; cursorVisual = -1;
  campoFoco = 1; painel = 0; sair = 0;
}
static void teclaCampo(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  busca_evento(&e);
}

static void tocar(const char *tecla) {
  for (int f = 0; f < kbFil; f++)
    for (int c = 0; c < KB_COLUNAS[f]; c++)
      if (!strcmp(kbTeclas[f * BU_KB_COLS + c], tecla)) {
        focoKb.fileira = f; focoKb.coluna = c; aplicarTecla(); return;
      }
  printf("FAIL tecla %s ausente\n", tecla); assert(0);
}
static int busca_teclado_simbolos(void) {
  static const char *esperadas[] = { "\xc3\xa1", "\xc3\xa0", "\xc3\xa2", "\xc3\xa3", "\xc3\xa9", "\xc3\xaa",
    "\xc3\xad", "\xc3\xb3", "\xc3\xb4", "\xc3\xb5", "\xc3\xba", "\xc3\xa7", "\xc3\xb1", "\xc3\xbc",
    ".", ",", ":", ";", "'", "\"", "!", "?", "-", "_", "&", "(", ")", "/", "@", "#", "+", "=", "*" };
  layoutKb = KB_LAYOUT_LATINO; pagSim = 0; nConsulta = 0; consulta[0] = 0;
  kbMontar();
  focus_iniciar(&focoKb, kbFil + 1, KB_COLUNAS);
  focoKb.fileira = kbFil; focoKb.coluna = 3; aplicarTecla();     // ?!#
  assert(pagSim == 1);
  for (unsigned i = 0; i < sizeof esperadas / sizeof *esperadas; i++) {
    int ach = 0;
    for (int k = 0; k < kbN; k++) ach |= !strcmp(kbTeclas[k], esperadas[i]);
    if (!ach) { printf("FAIL falta a tecla %s\n", esperadas[i]); return 1; }
  }
  tocar("\xc3\xa9"); tocar(":");
  assert(!strcmp(busca_consulta(), "\xc3\xa9:"));
  { char n[16]; busca_normalizar("Am\xc3\xa9lie", n, sizeof n); assert(!strcmp(n, "amelie")); }
  focoKb.fileira = kbFil; focoKb.coluna = 3; aplicarTecla();     // abc
  assert(pagSim == 0 && kbN == 36 && !strcmp(kbTeclas[0], "a"));
  puts("PASS pagina ?!# digita \"é\" e \":\" (UTF-8) e volta para abc");
  return 0;
}

static int busca_teclado_arabe(void) {
  layoutKb = KB_LAYOUT_LATINO; pagSim = 0; nConsulta = 0; consulta[0] = 0;
  kbMontar();
  focus_iniciar(&focoKb, kbFil + 1, KB_COLUNAS);
  assert(KB_COLUNAS[kbFil] == 5);
  focoKb.fileira = kbFil; focoKb.coluna = 4; aplicarTecla();
  assert(layoutKb == KB_LAYOUT_ARABE && kbN == 36 && kbFil == 6);
  assert(!strcmp(kbTeclas[0], "\xd8\xa7") && !strcmp(kbTeclas[35], "\xd9\x89"));
  assert(retanguloTecla(0, 0).x > retanguloTecla(0, 1).x);
  tocar("\xd8\xa7"); tocar("\xd8\xa8");
  assert(!strcmp(busca_consulta(), "\xd8\xa7\xd8\xa8"));
  focoKb.fileira = kbFil; focoKb.coluna = 1; aplicarTecla();
  assert(!strcmp(busca_consulta(), "\xd8\xa7"));
  focoKb.fileira = kbFil; focoKb.coluna = 4; aplicarTecla();
  assert(layoutKb == KB_LAYOUT_CIRILICO && !strcmp(kbTeclas[0], "\xd0\xb0"));
  focoKb.fileira = kbFil; focoKb.coluna = 4; aplicarTecla();
  assert(layoutKb == KB_LAYOUT_LATINO && !strcmp(kbTeclas[0], "a"));

  if (!TTF_WasInit()) {
    assert(SDL_Init(0) == 0);
    assert(txt_iniciar("deploy/app", 1));
  }
  layoutKb = KB_LAYOUT_ARABE;
  snprintf(consulta, sizeof consulta, "%s", "\xd8\xa7\xd8\xa8");   // اب
  nConsulta = (int)strlen(consulta);
  cursorApp = -1;
  { float xFim = campoCursorPosicaoX(TXT_CALLOUT, 2);
    float xInicio = campoCursorPosicaoX(TXT_CALLOUT, 0);
    float cheia = (float)txt_largura_familia(TXT_CALLOUT, consulta, txt_fonte_interface());
    assert(xFim <= 1.5f);
    assert(xInicio > cheia * 0.75f);
    assert(!campoCursorMover(TXT_CALLOUT, -1));       // fim RTL ja esta na ponta esquerda
    assert(campoCursorMover(TXT_CALLOUT, 1) && cursorApp == 1);
    assert(campoCursorMover(TXT_CALLOUT, 1) && cursorApp == 0);
    assert(!campoCursorMover(TXT_CALLOUT, 1));
    campoApagar();                                    // no comeco logico nao apaga nada
    assert(!strcmp(consulta, "\xd8\xa7\xd8\xa8"));
    cursorApp = 1; campoApagar();                     // apaga ا e preserva ب
    assert(!strcmp(consulta, "\xd8\xa8"));
  }
  mistoReset();
  { float p2 = campoCursorPosicaoX(TXT_CALLOUT, 2);
    float p3 = campoCursorPosicaoX(TXT_CALLOUT, 3);
    float p4 = campoCursorPosicaoX(TXT_CALLOUT, 4);
    float p5 = campoCursorPosicaoX(TXT_CALLOUT, 5);
    float p6 = campoCursorPosicaoX(TXT_CALLOUT, 6);
    assert(p6 < p5 && p5 < p4);                       // dentro do trecho arabe, recuar anda para a direita
    assert(p2 > 0.0f && p3 > 0.0f);                     // fronteira mensuravel nos dois lados
  }
  // Eventos reais do campo: a ordem visual de "ab ابت" e
  // [0,1,2,3,6,5,4,3]; o limite logico 3 aparece nas duas pontas do trecho
  // arabe e cursorVisual distingue em qual delas a navegacao esta.
  { float xArabe = -1.0f, xLatino = -1.0f;
    assert(cursorApp == -1);                            // 6, ponta esquerda do arabe
    teclaCampo(SDLK_RIGHT); assert(cursorApp == 5);
    teclaCampo(SDLK_RIGHT); assert(cursorApp == 4);
    teclaCampo(SDLK_RIGHT); assert(cursorApp == 3);
    xArabe = campoCursorPosicaoX(TXT_CALLOUT, cursorApp);
    teclaCampo(SDLK_LEFT);  assert(cursorApp == 4);
    teclaCampo(SDLK_LEFT);  assert(cursorApp == 5);
    teclaCampo(SDLK_LEFT);  assert(cursorApp == -1);    // 6
    teclaCampo(SDLK_LEFT);  assert(cursorApp == 3);     // cruzou para a ponta latina da fronteira
    xLatino = campoCursorPosicaoX(TXT_CALLOUT, cursorApp);
    assert(xLatino > 0.0f && xArabe > xLatino);         // o desenho tambem troca de lado na fronteira
    teclaCampo(SDLK_LEFT);  assert(cursorApp == 2);
    teclaCampo(SDLK_RIGHT); assert(cursorApp == 3);
    teclaCampo(SDLK_RIGHT); assert(cursorApp == -1);    // voltou ao arabe pela fronteira
    assert(!strcmp(busca_consulta(), "ab \xd8\xa7\xd8\xa8\xd8\xaa"));
  }

  mistoReset();
  teclaCampo(SDLK_BACKSPACE);                         // fim logico: apaga ت inteira
  assert(!strcmp(busca_consulta(), "ab \xd8\xa7\xd8\xa8"));
  mistoReset();
  teclaCampo(SDLK_RIGHT); teclaCampo(SDLK_RIGHT);     // cursor 4, depois de ا
  teclaCampo(SDLK_BACKSPACE);
  assert(!strcmp(busca_consulta(), "ab \xd8\xa8\xd8\xaa"));
  mistoReset();
  teclaCampo(SDLK_RIGHT); teclaCampo(SDLK_RIGHT); teclaCampo(SDLK_RIGHT);
  assert(cursorApp == 3);                              // lado arabe da mesma fronteira logica
  teclaCampo(SDLK_BACKSPACE);                         // apagar continua logico: sai o espaco inteiro
  assert(!strcmp(busca_consulta(), "ab\xd8\xa7\xd8\xa8\xd8\xaa"));
  mistoReset();
  teclaCampo(SDLK_LEFT);                              // cruza visualmente para o lado latino da fronteira
  assert(cursorApp == 3);
  teclaCampo(SDLK_BACKSPACE);                         // o outro lado preserva a mesma consulta UTF-8
  assert(!strcmp(busca_consulta(), "ab\xd8\xa7\xd8\xa8\xd8\xaa"));
  assert(nConsulta == (int)strlen(consulta));
  puts("PASS fronteira mista navega nos dois sentidos e apaga sem corromper a consulta");
  cursorApp = -1;
  buscasrec_limpar();
  snprintf(consulta, sizeof consulta, "%s", "\xd8\xa7");
  nConsulta = (int)strlen(consulta);
  sugestao = 1; nFil = 1;
  registrarConsulta();
  assert(buscasrec_n() == 0);
  assert(!buscasrec_registrar(consulta));
  snprintf(consulta, sizeof consulta, "%s", "\xd8\xa7\xd8\xa8");
  nConsulta = (int)strlen(consulta);
  sugestao = 0; nFil = 1;
  registrarConsulta();
  assert(buscasrec_n() == 1);
  buscasrec_limpar();
  assert(buscasrec_n() == 0);
  puts("PASS uma letra arabe nao vira busca recente");
  puts("PASS cursor RTL fica na ponta esquerda, navega visualmente e apaga o caractere logico");
  puts("PASS teclado arabe digita UTF-8, apaga um caractere e cicla layouts");
  return 0;
}
#endif

static SDL_Window *captureWindow;
static void captureNative(const char *name) {
  const char *dir = getenv("NUVIO_BUSCA_PNGS");
  if (!dir) return;
  if (!captureWindow) {
    assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    captureWindow = SDL_CreateWindow("Native Search regression", 0, 0, 1920, 1080,
                                    SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
    assert(captureWindow && SDL_GL_CreateContext(captureWindow));
    SDL_GL_SetSwapInterval(0);
    gfx_tamanho_alvo(1920, 1080); glViewport(0, 0, 1920, 1080);
    assert(gfx_iniciar() && txt_iniciar("deploy/app", 1));
    char art[1024]; assert(realpath("deploy/app/art", art));
    gfx_icones_dir(art); tex_iniciar(32);
  }
  double elapsed = 0, draw = 0, fill = 0; int rects = 0, full = 0;
  for (int i = 0; i < 180; i++) {
    Uint64 start = SDL_GetPerformanceCounter();
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(12); gfx_novo_quadro();
    busca_atualizar(1.0f / 60.0f, SDL_GetTicks());
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    Uint64 drawing = SDL_GetPerformanceCounter();
    busca_desenhar(SDL_GetTicks());
    glFinish();
    double ms = 1000.0 / SDL_GetPerformanceFrequency();
    if (i >= 60) {
      draw += (SDL_GetPerformanceCounter() - drawing) * ms;
      elapsed += (SDL_GetPerformanceCounter() - start) * ms;
      fill += gfx_fill; rects += gfx_n_rect; full += gfx_n_cheio;
    }
    if (i == 179) {
      SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
      unsigned char *pixels = malloc(1920 * 1080 * 4);
      assert(s && pixels);
      glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
      for (int y = 0; y < 1080; y++)
        memcpy((char *)s->pixels + y * s->pitch, pixels + (1079-y) * 1920 * 4, 1920 * 4);
      char path[1024]; snprintf(path, sizeof path, "%s/%s.png", dir, name);
      assert(IMG_SavePNG(s, path) == 0);
      SDL_FreeSurface(s); free(pixels);
    }
    SDL_GL_SwapWindow(captureWindow);
  }
  printf("[quadro] capture=%s host=Mac-native frames=120 FPS=%.1f des=%.2fms tela=busca\n",
         name, 120000.0 / elapsed, draw / 120);
  printf("[quadro-des] capture=%s rects=%.1f fill=%.2fx cheias=%.1f tela=busca\n",
         name, rects / 120.0, fill / 120, full / 120.0);
}

static int busca_teclado_nativo(void) {
  CatItem item = {0};
  CatFileira row = {0};
  strcpy(item.imdb, "tt0133093"); strcpy(item.titulo, "Matrix");
  strcpy(item.tipo, "movie");
  strcpy(item.poster, "deploy/app/art/poster/19.jpg");
  strcpy(row.chave, "native-search"); strcpy(row.titulo, "Movies"); row.n = 8;
  CatItem items[8];
  for (int i = 0; i < 8; i++) {
    items[i] = item;
    snprintf(items[i].imdb, sizeof items[i].imdb, "tt%07d", 133093+i);
    snprintf(items[i].titulo, sizeof items[i].titulo, "Matrix %d", i+1);
    char poster[1024]; snprintf(poster, sizeof poster, "deploy/app/art/poster/%d.jpg", 19+i);
    assert(realpath(poster, items[i].poster));
  }
  cat_definir_tudo(items, 8, &row, 1); cat_quadro();
  st_teste_ligar(1);
  busca_iniciar();
  assert(st_estado() == ST_DIGITANDO && busca_foco_campo() == 1);
  st_teste_evento("Tmatrix");
  busca_atualizar(1.0f / 60.0f, SDL_GetTicks());
  assert(!strcmp(busca_consulta(), "matrix"));
  captureNative("typing");
  st_teste_evento("Dmatrix");
  busca_atualizar(1.0f / 60.0f, SDL_GetTicks());
  int bad = st_estado() != ST_PARADO || painel != 1 || !buUmaColuna() ||
            BU_RES_Y > buTopoEsq();
  printf("%s: native submit hides keyboard and results use full page\n", bad ? "FAIL" : "PASS");
  captureNative("results-full-page");
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_AC_BACK;
  busca_evento(&e);
  int backBad = busca_quer_sair() || busca_foco_campo() != 1 || st_estado() != ST_DIGITANDO;
  printf("%s: Back restores focused search home and keyboard\n", backBad ? "FAIL" : "PASS");
  captureNative("back-search-home");
  // Submit before a network response, including an empty result set.
  st_fechar(ST_BUSCA); st_ime_abrir(ST_BUSCA, "", BU_MAX_CONSULTA - 1);
  st_teste_evento("Dunmatchedquery");
  busca_atualizar(1.0f / 60.0f, SDL_GetTicks());
  int emptyBad = painel != 1 || BU_RES_Y > buTopoEsq();
  printf("%s: delayed/empty native results keep full page\n", emptyBad ? "FAIL" : "PASS");
  busca_evento(&e);
  busca_evento(&e);
  assert(busca_quer_sair());
  busca_encerrar(); st_teste_ligar(0);
  return bad | backBad | emptyBad;
}

int main(void) {
  int bad = busca_teclado_gap();
  bad |= busca_teclado_nativo();
  unsigned content = cat_revisao_conteudo(), all = cat_revisao_itens();
  CatItem extra = {0}; strcpy(extra.imdb, "tt9999999");
  assert(cat_acrescentar_lote(&extra, 1, NULL) == 1);
  assert(cat_revisao_itens() != all && cat_revisao_conteudo() == content);
  puts("PASS: Search append notifies readers without invalidating built Home rows");
  extra.naLista = 1;
  assert(cat_acrescentar_lote(&extra, 1, NULL) == 1);
  assert(cat_revisao_conteudo() != content);
  puts("PASS: Account imports still invalidate Home Library contents");
#ifndef SO_GAP
  bad |= busca_teclado_simbolos();
  bad |= busca_teclado_arabe();
#endif
  return bad;
}
