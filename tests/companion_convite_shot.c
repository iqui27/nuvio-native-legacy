/* SDL e shaders nativos. O único pedido de permissão é uma amostra local. */
#include "fluxo07_visual.c"
#include "companionui.h"

static void quadro(Fluxo00Shot s, Uint32 t) {
  companionui_atualizar(1.0f / 60, t);
  int tentativas = 0;
  do {
    assert(++tentativas < 40);
    f07v_begin(s, t);
    companionui_desenhar(t);
  } while (!f07v_ready("companion"));
}

static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  assert(!companionui_gesto(&e) && companionui_evento(&e));
  e.type = SDL_KEYUP;
  assert(!companionui_gesto(&e));
}

int main(int argc, char **argv) {
  char base[4096], dados[4096];
  const char *privado = getenv("NUVIO_DADOS");
  assert(argc == 2 && privado && realpath(privado, base));
  /* tests/farol_shot.sh cria um diretório de dados temporário vazio. */
  int n = snprintf(dados, sizeof dados, "%s/companion.XXXXXX", base);
  assert(n > 0 && (size_t)n < sizeof dados && mkdtemp(dados));
  assert(!setenv("NUVIO_DADOS", dados, 1) && !setenv("NV_F07_TEST_DIR", dados, 1));
  Fluxo00Shot s = f07v_start("Companion");
  assert(companion_iniciar());
  CompEstadoTela tela = { .tela = "home", .perfil = 1, .perfilNome = "Ana" };
  companion_publicar_estado(&tela);
  for (int i = 0; i < 2; ++i) {
    f07v_mode(!i, i ? "en" : "pt", i);
    companionui_abrir_convite();
    assert(companionui_aberta() && !companionui_mostra_relogio());
    for (int frame = 0; frame <= 104; ++frame) {
      int t = frame * 1000 / 60;
      if (frame == 62) tecla(SDLK_RIGHT);
      quadro(s, 1000 + t);
      const char *foco = frame < 62 ? "parear" : "depois";
      if (frame == 55 || frame == 104)
        f07v_save(s, argv[1], !i, frame == 55 ? "convite.png" : "depois.png", foco, t);
      if (!i && getenv("NV_COMPANION_VIDEO"))
        f07v_video(s, argv[1], "convite", t, frame == 62 ? "right" : "", foco);
    }
    f07v_video_end();
    tecla(SDLK_RETURN);
    for (int frame = 0; frame < 30; ++frame) companionui_atualizar(1.0f/60, 2800 + frame * 17);
    assert(!companionui_aberta());
    CompPareamentoInfo par;
    assert(!companion_estado_pareamento(&par));
    CompConfirmacao pedido = { .celId = "teste", .celNome = "Pixel 8", .escopoCasa = i };
    companionui_abrir_confirmacao(&pedido);
    for (int frame = 0; frame < 30; ++frame) quadro(s, 3500 + frame * 17);
    f07v_save(s, argv[1], !i, "consentimento.png", "recusar", 510);
    tecla(SDLK_RIGHT);
    for (int frame = 0; frame < 20; ++frame) quadro(s, 4050 + frame * 17);
    f07v_save(s, argv[1], !i, "permitir.png", "permitir", 890);
    companionui_fechar_imediato();
  }
  companion_encerrar();
  f07v_end(s);
  return 0;
}
