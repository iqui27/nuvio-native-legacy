// Ensaio sintético do agendador de fontes. Somente os dublês têm barreiras.
// O código da aplicação, a escolha de prioridade e o pthread_join são reais.
#include <assert.h>
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#ifdef NDEBUG
#error "A prova exige assertivas"
#endif

enum Ponto { NORMAL, SONDA, CONTEXTO, INTERFACE, DESTRUTOR, CANCELADO };
static enum Ponto ponto;
static sem_t bloqueou, liberar, publicado;
static pthread_key_t fioDados;
static int reunioes;
static atomic_int nMarcas;
static char marcas[32];

static void marcar(char qual) {
  int i = atomic_fetch_add(&nMarcas, 1);
  assert(i >= 0 && i + 1 < (int)sizeof marcas);
  marcas[i] = qual;
}

static void esperar(sem_t *sem) {
  int ret;
  do ret = sem_wait(sem); while (ret == -1 && errno == EINTR);
  assert(ret == 0);
}

static void pausarEm(enum Ponto etapa) {
  if (ponto != etapa) return;
  assert(sem_post(&bloqueou) == 0);
  esperar(&liberar);
}

static void dSonda(void) {
  assert(pthread_setspecific(fioDados, &fioDados) == 0);
  marcar('L');
  pausarEm(SONDA);
  marcar('W');
}

static void dFechar(void) {
  pausarEm(CONTEXTO);
  marcar('P');
}

static int dJuntar(pthread_t fio, void **resposta);

#define pthread_join dJuntar
#include "fixture.inc"
#undef pthread_join

static int estadoFila(void) {
  return atomic_load_explicit(&fonteJob.estado, memory_order_acquire);
}

// POSIX executa o destrutor após o retorno do worker. DONE deve estar visível.
static void destructor(void *valor) {
  assert(valor == &fioDados && estadoFila() == FJOB_DONE);
  marcar('D');
  if (ponto == DESTRUTOR) {
    assert(sem_post(&publicado) == 0);
    esperar(&liberar);
    marcar('X');
  } else {
    marcar('X');
    assert(sem_post(&publicado) == 0);
  }
}

static int dJuntar(pthread_t fio, void **resposta) {
  assert(pthread_equal(fio, fioFonte) && estadoFila() == FJOB_DONE);
  assert(fonteEscolhida == -2 && fioFonteVivo);
  assert(++reunioes == 1);
  marcar('A');
  if (ponto == DESTRUTOR) assert(sem_post(&liberar) == 0);
  int ret = pthread_join(fio, resposta);
  assert(ret == 0);
  marcar('B');
  return ret;
}

static void ensaiar(enum Ponto caso, const char *nome, const char *ordem) {
  assert(!fioFonteVivo);
  limpar_cenario();
  ponto = caso;
  reunioes = 0;
  memset(marcas, 0, sizeof marcas);
  atomic_store(&nMarcas, 0);
  unsigned g = novo_pedido("");
  assert(pedirFonteJob(FJOB_ADDON, g, NULL, 0) == 0);
  assert(fonteJob.tipo == FJOB_ADDON && fioFonteVivo);

  if (ponto == SONDA || ponto == CONTEXTO) {
    esperar(&bloqueou);
    assert(estadoFila() == FJOB_RUNNING);
    processarFonteJob();
    assert(estadoFila() == FJOB_RUNNING && fonteEscolhida == -2 && reunioes == 0);
    marcar('R');
    assert(sem_post(&liberar) == 0);
  }

  esperar(&publicado);
  assert(estadoFila() == FJOB_DONE && fonteEscolhida == -2);
  marcar('M');
  if (ponto == INTERFACE) {
    // Duas oportunidades simuladas sem drenar. Nenhuma chamada extra à rede.
    for (int i = 0; i < 2; i++) {
      assert(estadoFila() == FJOB_DONE && fonteEscolhida == -2);
      assert(fioFonteVivo && reunioes == 0 && addonChamadas == 1);
      marcar('U');
    }
  } else if (ponto == CANCELADO) {
    assert(novaGeracaoFonte() != g);
    marcar('G');
  }
  processarFonteJob();
  assert(estadoFila() == FJOB_IDLE && !fioFonteVivo && reunioes == 1);
  int esperado = ponto == CANCELADO ? -2 : 7;
  assert(fonteEscolhida == esperado);
  marcar(ponto == CANCELADO ? 'V' : 'C');
  processarFonteJob();
  assert(reunioes == 1 && addonChamadas == 1 && fonteEscolhida == esperado);
  assert(!strcmp(marcas, ordem));
  printf("%s,%s,%d,%d,%d\n", nome, marcas, addonChamadas, reunioes, fonteEscolhida);
}

int main(void) {
  assert(sem_init(&bloqueou, 0, 0) == 0);
  assert(sem_init(&liberar, 0, 0) == 0);
  assert(sem_init(&publicado, 0, 0) == 0);
  assert(pthread_key_create(&fioDados, destructor) == 0);
  puts("controle,ordem,chamadas,joins,indice");
  ensaiar(NORMAL, "normal", "LWPDXMABC");
  ensaiar(SONDA, "sonda", "LRWPDXMABC");
  ensaiar(CONTEXTO, "contexto", "LWRPDXMABC");
  ensaiar(INTERFACE, "interface", "LWPDXMUUABC");
  ensaiar(DESTRUTOR, "destrutor", "LWPDMAXBC");
  ensaiar(CANCELADO, "cancelado", "LWPDXMGABV");
  assert(pthread_key_delete(fioDados) == 0);
  assert(sem_destroy(&bloqueou) == 0);
  assert(sem_destroy(&liberar) == 0);
  assert(sem_destroy(&publicado) == 0);
  return 0;
}
