// DESFAZER A RETOMADA com o cursor: com a oferta no ar o movimento nao acorda
// os controles; depois dela o proximo movimento acorda. Player real, desenho
// real e SDL_MOUSEMOTION/clique passando por ponteiro_evento.
// O video e de mentira so no que decide a entrada da oferta.
#include "../src/video.h"
static int simPronto = 1;
static double simPos = 1122;
#define video_pronto() (simPronto)
#define video_pos() (simPos)
#define video_bufferando_ms() 0
#include "../src/player.c"
#include <assert.h>
#include <unistd.h>

static Uint32 relogioPont = 1000;
static Uint32 relogio(void) { return relogioPont; }
static void entregar(const SDL_Event *e) { player_evento(e); }

static void quadros(int n) {
  while (n-- > 0) {
    relogioPont += 200;   // passa do assentamento do hover
    ponteiro_quadro(relogioPont);   // o mesmo relogio do hover
    player_desenhar(SDL_GetTicks());
    ponteiro_desenhar();
  }
}
static void mover(int x) {
  SDL_Event e; SDL_zero(e);
  e.type = SDL_MOUSEMOTION; e.motion.x = x; e.motion.y = 400;
  assert(ponteiro_evento(&e, entregar));
  quadros(1);
}
static void botaoMouse(Uint32 tipo, int x) {
  SDL_Event e; SDL_zero(e);
  e.type = tipo; e.button.button = SDL_BUTTON_LEFT; e.button.x = x; e.button.y = 400;
  assert(ponteiro_evento(&e, entregar));
}
static void ofertar(void) {
  visivel = 0;
  desfazer.estado = 2; desfazer.ponto = 1122; desfazer.daqui = 0;
  desfazer.ate = SDL_GetTicks() + 60000;
}

int main(void) {
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_Window *w = SDL_CreateWindow("desfazer", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && SDL_GL_CreateContext(w));
  gfx_opacidade_grupo = 0;
  assert(txt_iniciar("deploy/app", 1));
  ponteiro_iniciar();
  ponteiro_teste_relogio(relogio);
  ponteiro_teste_janela((int)NV_TELA_W, (int)NV_TELA_H);

  aberto = 1; entrada = anim = cheio = 1;
  comVideo = 0; canalSessao = 0; duracaoSeg = 3600; duracaoReal = 1; posSeg = 1122;

  // Durante: nem o primeiro movimento nem os seguintes acordam.
  ofertar(); quadros(3);
  for (int i = 0; i < 4; i++) {
    mover(600 + i * 40);
    assert(!visivel && desfazerNoAr(SDL_GetTicks()));
  }
  // O alvo do video esta sob o cursor: o "nao acordou" nao e por falta dele.
  assert(ponteiro_teste_hit(900, 400) >= 0);
  // Depois: o cursor segue no mesmo video e o proximo movimento acorda.
  desfazer.estado = 0; quadros(2);
  mover(900);
  assert(visivel);
  puts("depois da oferta o movimento acorda: PASS");

  // Fora da oferta, como antes: no mesmo alvo o movimento nao refoca.
  visivel = 0; quadros(2);
  mover(940);
  assert(!visivel);
  puts("fora da oferta nada muda: PASS");

  // O clique no video durante a oferta continua valendo, mesmo se ela acaba
  // entre o aperto e a soltura.
  ponteiro_abrir_sessao(); ofertar(); quadros(3);
  mover(700);
  assert(!visivel);
  { int antes = tocando;
    botaoMouse(SDL_MOUSEBUTTONDOWN, 700);
    desfazer.estado = 0; quadros(1);
    botaoMouse(SDL_MOUSEBUTTONUP, 700);
    assert(tocando != antes && visivel); }
  puts("clique no video: PASS");

  // O cursor ja andava no video durante o carregamento: a oferta entra por
  // desfazerPasso de verdade e, depois dela, o movimento volta a acordar.
  ponteiro_abrir_sessao();
  visivel = 0; desfazer.estado = desfazer.nao = 0;
  comVideo = 1; simPronto = 0; tocando = 0; retomadaAplicada = 0;
  desfazerArmar(1122, 3600);
  quadros(3);
  for (int i = 0; i < 3; i++) mover(600 + i * 40);
  assert(player_carregando() && visivel);   // o hover ja focou o video
  desfazerPasso(SDL_GetTicks());
  assert(desfazer.estado == 1);             // sem imagem, nao entra
  simPronto = 1; tocando = 1; retomadaAplicada = 1;
  quadros(1);
  desfazerPasso(SDL_GetTicks());
  assert(desfazerNoAr(SDL_GetTicks()) && !visivel);
  quadros(2);
  for (int i = 0; i < 3; i++) {
    mover(760 + i * 40);
    assert(!visivel && desfazerNoAr(SDL_GetTicks()));
  }
  desfazer.ate = SDL_GetTicks();            // os 8 s acabam
  desfazerPasso(SDL_GetTicks());
  assert(!desfazer.estado);
  quadros(2);
  mover(900);
  assert(visivel);
  puts("cursor em movimento desde o carregamento: PASS");

  // Sem SDL_Quit: ele as vezes nao volta com o contexto GL vivo.
  puts("player_desfazer_ponteiro: ok");
  fflush(stdout);
  _exit(0);
}
