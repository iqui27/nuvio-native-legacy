// OK NA GRADE COM A PREVIA DESLIGADA (#1643). A folha de opcoes diz que o Guia
// "mostra a imagem do programa, sem video" e o cartao diz "Assistir": o OK tem
// de pedir o canal em tela cheia. Ele pedia o preview, que na TV toca em tela
// cheia ATRAS da grade, e a grade ficava por cima do video.
//
//   bash tests/guiav5_ok_previa.sh
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int test_clean_names, test_transparent = 1;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return test_clean_names; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { test_clean_names = v != 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return test_transparent; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { test_transparent = v != 0; }

#include "../src/guia.c"
#include "../src/guiav5ui.c"

static int failures;
#define CHECK(ok, name) do { \
  if (!(ok)) { fprintf(stderr, "FAIL: %s (line %d)\n", name, __LINE__); failures++; } \
  else puts("PASS: " name); \
} while (0)

static void semear(void) {
  stagingZerar();
  sTeto = 30000;
  int fonte = sFonte(LTV_M3U, "ok-previa", "OK", "");
  static const char *ids[] = {"alpha", "bravo", "charlie"};
  sGrupoInfo(fonte, "News", 1);
  for (int i = 0; i < 3; i++) {
    GCru c = {0};
    c.id = ids[i]; c.nome = ids[i]; c.grupo = "News";
    c.tvgNome = c.nome; c.epgId = c.logo = c.desc = c.url = c.ua = c.ref = "";
    sCanalAdd(fonte, &c);
    sLtvF[fonte].total++;
  }
  favLido = 1;
  nFav = 0;
  adotarStaging();
  estado = G_PRONTO;
  aberta = 1;
}

// O OK do controle (aperta e solta), com o foco na linha `lin` da grade.
static void okNaLinha(int lin) {
  snprintf(screen, sizeof screen, "grade");
  snprintf(gv_pagina, sizeof gv_pagina, "grade");
  gv_zone = 0; gv_lin = lin; gv_off = 0; gv_tfoc = 0; nav = -1;
  gv_snap_force = 1; gv_snapshot();
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
  guia_evento(&e);
  e.type = SDL_KEYUP;
  guia_evento(&e);
}

static void zerarPedidos(void) {
  CatItem it;
  while (guia_pediu_canal(&it)) {}
  while (guia_pediu_preview(&it)) {}
}

int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && dir[0]);
  dados_iniciar(dir);
  ajustes_dir(dir);
  context();
  semear();
  CatItem it;

  // Sem arquivo "preview" no perfil: e o padrao de quem acabou de instalar.
  CHECK(!guia_preview_ligado(), "live preview is off by default");
  okNaLinha(1);
  CHECK(guia_pediu_canal(&it) && !strcmp(it.imdb, "bravo"),
        "preview off: OK on the grid asks for full screen playback");
  CHECK(!guia_pediu_preview(&it), "preview off: OK does not start video behind the grid");

  zerarPedidos();
  gv_assistir("charlie");
  CHECK(guia_pediu_canal(&it) && !strcmp(it.imdb, "charlie"),
        "preview off: TV search result asks for full screen playback");
  CHECK(!guia_pediu_preview(&it), "preview off: TV search does not start a preview");

  // LIGADA, "Ao selecionar": o primeiro OK continua so pedindo a previa.
  zerarPedidos();
  guia_definir_preview(1);
  ajustes_definir_guia_previa_destacar(0);
  okNaLinha(0);
  CHECK(guia_pediu_preview(&it) && !strcmp(it.imdb, "alpha") && !guia_pediu_canal(&it),
        "preview on: first OK still starts the preview");
  zerarPedidos();
  gv_assistir("bravo");
  CHECK(guia_pediu_preview(&it) && !strcmp(it.imdb, "bravo") && !guia_pediu_canal(&it),
        "preview on: TV search still starts the preview");

  SDL_Quit();
  return failures ? 1 : 0;
}
