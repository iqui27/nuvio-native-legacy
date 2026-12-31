// As duas URLs estão vencidas. O backend simulado não sinaliza sucesso
// nem falha. O relógio do vigia é injetado, sem esperar trinta segundos.
#define main laboratorio_sem_espera
#include "roteador.c"
#undef main

static int recua(unsigned ms, int falhou) {
  FontevoltaSinais g = {.carregando = 1, .desdeMs = ms, .falhou = falhou,
                        .conferencia = fontevolta_conferencia()};
  int d = fontevolta_decidir(&g, NULL);
  assert(d == FV_ESPERAR || d == FV_RECUAR);
  return d == FV_RECUAR;
}

int main(int argc, char **argv) {
  assert(argc == 4);
  fase = "volta"; caso = "erro"; porta = atoi(argv[1]);
  int modo = atoi(argv[2]), maxima = atoi(argv[3]);
  configurar(maxima, 0);
  assert(ler() == RV_RECUO_HD);
  abrir_ficha();
  rv150.porta = porta; rv150.habilitada = modo;
  acionar();
  assert(rv150.viva == modo);
  Uint32 t = SDL_GetTicks();
  while ((!entregas || rv150.viva) && SDL_GetTicks() - t < 3000) {
    SDL_Delay(1);
    app_atualizar(0, SDL_GetTicks());
  }
  assert(!rv150.viva && altura() == 1080 && entregas == 1 && voltaAtiva);
  sonda(modo ? FV_NADA : FV_FALHOU);
  if (modo) assert(rv150.status == 404);
  assert(recua(150, 0) == !modo && recua(30000, 0) == !modo);
  assert(recua(30001, 0) && recua(150, 1));
  printf("RESERVA %s,%d,%d,%d,%d,%d,%d\n", maxima ? "maxima" : "equilibrio",
         modo ? 150 : 0, fontevolta_conferencia(), recua(150, 0), recua(30000, 0),
         recua(30001, 0), recua(150, 1));
  return 0;
}
