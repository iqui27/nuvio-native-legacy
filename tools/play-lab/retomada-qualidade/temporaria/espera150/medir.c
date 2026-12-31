#include <errno.h>
#define main laboratorio_sem_espera
#include "roteador.c"
#undef main

// A disputa começa depois da criação do par de processos da linha de base.
// O cartao entrega uma única ação por processo. O laço imita 60 Hz ou uma
// consulta mais frequente para separar o prazo de I/O do próximo quadro.
static void proximo(uint64_t alvo) {
  struct timespec t = {(time_t)(alvo/1000000), (long)(alvo%1000000)*1000};
  while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, NULL) == EINTR) {}
}
int main(int argc, char **argv) {
  assert(argc == 6);
  fase = "volta"; caso = argv[1]; porta = atoi(argv[2]);
  int modo = atoi(argv[3]), intervalo = atoi(argv[4]), maxima = atoi(argv[5]);
  assert((modo == 0 || modo == 1) && intervalo > 0 && intervalo <= 20000);
  configurar(maxima, 0);
  int sair = eh("voltar");
  if (eh("manual")) assert(fontepref_guardar(filme, &fontes[0]));
  assert(ler() == RV_RECUO_HD);
  if (eh("antigo")) fontevolta_guardar(filme, lab_conta(), 1, &salva, 0, SDL_GetTicks());
  abrir_ficha();
  rv150.porta = porta; rv150.habilitada = modo;
  int controle = eh("manual") || eh("antigo") || eh("edicao") || eh("sem_4k") || eh("marcada");
  uint64_t t0 = rv_micros(), entrega = 0, abandono = 0;
  int atualizada = 0;
  acionar();
  if (entregas) entrega = rv_micros();
  int usou = rv150.viva;
  assert(usou == (modo && !controle));
  uint64_t proxima = t0 + intervalo;
  while ((rv150.viva || (!entregas && !abandono) || (sair && !abandono)) &&
         rv_micros() - t0 < 3000000) {
    proximo(proxima);
    proxima = rv_micros() + intervalo;
    if (usou && eh("atualizada") && !atualizada && rv_micros() - t0 >= 40000) {
      stream_definir_lista(fontes, qtd);
      atualizada = 1;
    }
    if (sair && !abandono && rv_micros() - t0 >= 40000) {
      abandono = rv_micros();
      abertoLab = 0; limparFonteVOD();
    }
    if (!abandono) app_atualizar(0, SDL_GetTicks());
    else rv_acompanhar();
    if (!entrega && entregas) entrega = rv_micros();
    if (abandono) assert(!entrega || entrega < abandono);
  }
  assert(!rv150.viva);
  if (!usou) {
    assert(entregas == 1 && altura() == 1080);
    sonda(FV_OK);
  } else if (sair) {
    assert(!entregas && !entrega && abandono && rv150.cancelou);
  } else {
    assert(entrega && entregas == 1 && (altura() == 1080 || altura() == 2160));
    if (eh("erro") || eh("aviso") || eh("atualizada")) assert(altura() == 1080);
    if (altura() == 2160) assert(rv150.ok && rv150.terminou-rv150.inicio < 150000);
  }
  assert((!entrega && !rv_entrega) || (entrega && rv_entrega >= t0 && entrega >= rv_entrega));
  long dt = rv_entrega ? (long)(rv_entrega-t0) : -1;
  long fronteira = entrega ? (long)(entrega-t0) : -1;
  long io = usou ? (long)(rv150.terminou-rv150.inicio) : -1;
  long volta = abandono ? (long)(abandono-t0) : -1;
  long cancelar = rv150.cancelou ? (long)rv150.terminou-(long)rv150.cancelou : -1;
  printf("PRAZO %d,%d,%ld,%ld,%ld,%ld,%d,%d,%ld\n", altura(), entregas, dt, io,
         volta, cancelar, rv150.status, rv150.erro, fronteira);
  return 0;
}
