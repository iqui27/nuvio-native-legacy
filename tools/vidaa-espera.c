#include <assert.h>
#include <SDL.h>
#include "fio1.h"

static SDL_mutex *trava;
static SDL_cond *sinal;
static int mudou;

static int sinalizar(void *dados) {
  (void)dados;
  SDL_Delay(5);
  assert(SDL_LockMutex(trava) == 0);
  mudou = 1;
  assert(SDL_CondSignal(sinal) == 0);
  assert(SDL_UnlockMutex(trava) == 0);
  return 0;
}

int main(void) {
  trava = SDL_CreateMutex();
  sinal = SDL_CreateCond();
  assert(trava && sinal);
  assert(SDL_LockMutex(trava) == 0);
  assert(SDL_CondWaitTimeout(sinal, trava, 0) == SDL_MUTEX_TIMEDOUT);
  double inicio = fio1_agora();
  assert(SDL_CondWaitTimeout(sinal, trava, 20) == SDL_MUTEX_TIMEDOUT);
  assert(fio1_agora() - inicio >= 19);
  SDL_Thread *fibra = SDL_CreateThread(sinalizar, "sinal", NULL);
  assert(fibra);
  assert(SDL_CondWaitTimeout(sinal, trava, 1000) == 0);
  assert(mudou);
  assert(SDL_UnlockMutex(trava) == 0);
  SDL_WaitThread(fibra, NULL);
  SDL_DestroyCond(sinal);
  SDL_DestroyMutex(trava);
  return 0;
}
