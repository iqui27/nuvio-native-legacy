// Exerce a ponte e a ficha reais. O relógio de despacho é independente do
// carimbo que o SDL colocou no evento quando este entrou na fila.
#include <SDL2/SDL.h>
#include <stdlib.h>
#include "tpkteclas.h"
#if !defined(NV_TPK) || defined(NDEBUG)
#error "O ensaio exige a ficha TPK com assercoes ativas"
#endif

static Uint32 despacho;
static Uint32 relogioFicha(void) { return despacho; }
#define SDL_GetTicks relogioFicha
#define main mainDetail21
#include "detail21.c"
#undef main
#undef SDL_GetTicks

// Filme sem trailer. As pontes de vídeo exclusivas da TV ficam fora do
// executável Linux. Nenhuma ação neste ensaio pode abrir um trailer.
int extras_tpk_youtube_disponivel(void) { return 0; }
int extras_tpk_youtube_resultado_disponivel(void) { return 0; }
int extras_tpk_youtube_abrir_trailer(int i, int pedido) {
  (void)i; (void)pedido; abort();
}
#ifdef NV_TRAILERIO
int trailerio_id(const char *id, const char *tipo) { (void)id; (void)tipo; return 0; }
int trailer_abrir_trailerio(const char *id, const char *tipo, GfxRect r, int som, int autoPlay) {
  (void)id; (void)tipo; (void)r; (void)som; (void)autoPlay; abort();
}
#endif

enum { TOQUE, LONGO, SEM_ACAO };
enum { NORMAL, OUTRA_TECLA, REPETE, PERDE_FOCO, CANCELA };

static void tecla(const char *nome, int apertou, Uint32 fila, Uint32 agora) {
  SDL_Event e;
  assert(tpkteclas_evento(nome, apertou, &e));
  assert(e.key.keysym.sym == SDLK_RETURN);
  e.key.timestamp = fila;
  despacho = agora;
  detail_evento(&e);
}

static int caso(const char *nome, const char *ok, Uint32 filaDown, Uint32 filaUp,
                Uint32 down, Uint32 up, int acao, int meio) {
  assert(!detail_ok_tecla_armada() && focoPrimario() && !temInicio());
  pedReproduzir = pedFontes = 0;
  tecla(ok, 1, filaDown, down);
  int armada = detail_ok_tecla_armada();
  assert(armada > 0 && okAcaoArmada == ACAO_PRIMARIO);
  assert(okAlvo.tem && !okAlvo.cicloRetomar && !pedReproduzir && !pedFontes);
  if (meio == OUTRA_TECLA)
    tecla("KP_Enter", 0, 1009, down + 5);
  else if (meio == REPETE)
    tecla(ok, 1, 1600, 1605); // o controle pode repetir com repeat=0
  else if (meio == PERDE_FOCO) {
    SDL_Event e = {0};
    e.type = SDL_WINDOWEVENT;
    e.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    detail_evento(&e);
  } else if (meio == CANCELA)
    detail_ok_cancelar();
  assert(detail_ok_tecla_armada() == (acao == SEM_ACAO ? 0 : armada));
  assert(!pedReproduzir && !pedFontes);
  tecla(ok, 0, filaUp, up);
  int passou = pedReproduzir == (acao == TOQUE ? PED_PLAY : 0) &&
               pedFontes == (acao == LONGO) && !pedReproduzirExterno;
  printf("%s %s fila=%u/%u despacho_ms=%u play=%d fontes=%d\n",
         passou ? "PASS" : "FAIL", nome, filaDown, filaUp, up - down,
         pedReproduzir, pedFontes);
  assert(!detail_ok_tecla_armada());
  pedReproduzir = pedFontes = 0;
  tecla(ok, 0, filaUp, up + 1); // a soltura duplicada não dispara outra ação
  assert(!pedReproduzir && !pedFontes);
  return !passou;
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar("deploy/app/art");
  ajustes_iniciar();
  ajustes_dir(dados_dir());
  CatItem filme = {0};
  strcpy(filme.tipo, "movie");
  strcpy(filme.imdb, "tt9000011");
  cat_definir_tudo(&filme, 1, NULL, 0);
  aberto = 1;
  idx = nivel = botao = 0;
  focoServidor = -1;
  assert(heroSpecAtivo() && !ehSerie() && NV_HOLD_MS == 700);

  // G49LC teve 13 ms entre eventos e 1033 ms entre os dois despachos.
  int falhas = caso("G49LC", "Return", 1000, 1013, 1005, 2038, TOQUE, NORMAL);
  falhas += caso("outra-tecla", "Select", 1000, 1013, 1005, 2038, TOQUE, OUTRA_TECLA);
  falhas += caso("699", "KP_Enter", 1000, 1699, 1005, 1704, TOQUE, NORMAL);
  falhas += caso("700", "Return", 1000, 1700, 1005, 1705, LONGO, NORMAL);
  falhas += caso("700-em-fila", "Select", 1000, 1700, 1800, 1801, LONGO, NORMAL);
  falhas += caso("longo-real", "Return", 1000, 2200, 1005, 2205, LONGO, REPETE);
  falhas += caso("sem-marcas", "Return", 0, 0, 1005, 2038, LONGO, NORMAL);
  falhas += caso("sem-marca-up", "Return", 1000, 0, 1005, 2038, LONGO, NORMAL);
  falhas += caso("perda-foco", "Return", 1000, 1013, 1005, 2038, SEM_ACAO, PERDE_FOCO);
  falhas += caso("cancelamento", "Select", 1000, 1013, 1005, 2038, SEM_ACAO, CANCELA);
  falhas += caso("novo-ok", "KP_Enter", 3000, 3086, 3005, 3091, TOQUE, NORMAL);
  SDL_Quit();
  return falhas != 0;
}
