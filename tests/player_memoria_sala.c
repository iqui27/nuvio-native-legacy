// Pouca memoria nao tira a pessoa do Assistir Juntos; ida ao fundo continua tirando.
// Compila o player_ciclo_evento de producao (extraido pelo .sh) com vizinhos falsos.
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>

static int aberto, comVideo, scrubbing, sala, duracoes, soltas, canceladas;
static float posSeg;
static int fontePrincipal(void) { return 1; }
static double video_pos(void) { return 42.0; }
static void gravarProgressoParcial(int conta, const char *porque) { (void)conta; (void)porque; duracoes++; }
static int juntos_no_player(void) { return sala; }
static void player_encerrar(void) { aberto = 0; }
static void player_descartar_retido(void) { soltas++; }
static void retomamorna_cancelar(void) { canceladas++; }
#ifdef NV_TPK
static int scrubToque, scrubTocava, scrubPassos, vooAtivo, tocando, mkvSoltas;
static double scrubInicio, vooAlvo;
static Uint32 vooRetryEm, fundoAlvoEm;
static double fundoAlvoTela = -1.0;
static int pfSegurando;   // ponto pela legenda: desligado aqui
static __attribute__((unused)) int pfDevido;
static __attribute__((unused)) void pfCancelar(void) {}
static __attribute__((unused)) void pfDesfeita(void) {}
static int ehCanal(void) { return 0; }
static int video_tpk_fundo(double alvo) { (void)alvo; return 1; }
static void mkvfix_memoria_soltar(const char *porque) { (void)porque; mkvSoltas++; }
#endif
#define playinicio_fundo(m, t) ((void)0)   // medicao do play, fora deste teste
static int amostras;
static void inicioEsperaSemQuadro(void) { amostras++; }
#include "player_ciclo.h"

static void evento(Uint32 tipo, int naSala, int continuaAberto) {
  aberto = comVideo = 1;
  sala = naSala;
  posSeg = 0;
  duracoes = soltas = canceladas = amostras = 0;
#ifdef NV_TPK
  mkvSoltas = 0;
#endif
  player_ciclo_evento(tipo);
  if (aberto != continuaAberto) {
    fprintf(stderr, "FAIL: evento 0x%x, sala %d: aberto=%d\n", (unsigned)tipo, naSala, aberto);
    assert(0);
  }
  // Progresso gravado e memoria solta nos dois casos.
  assert(posSeg == 42.0f && duracoes == 1 && soltas == 1 && canceladas == 1);
  assert(amostras == (tipo != SDL_APP_LOWMEMORY));   // so a saida do app solta a medicao
#ifdef NV_TPK
  assert(mkvSoltas == (tipo == SDL_APP_LOWMEMORY));
#endif
}

int main(void) {
  evento(SDL_APP_LOWMEMORY, 1, 1);
  evento(SDL_APP_LOWMEMORY, 0, 1);
  evento(SDL_APP_WILLENTERBACKGROUND, 1, 0);
  evento(SDL_APP_DIDENTERBACKGROUND, 1, 0);
  evento(SDL_APP_TERMINATING, 1, 0);
  evento(SDL_APP_WILLENTERBACKGROUND, 0, 1);
  puts("player_memoria_sala: PASS");
  return 0;
}
