// Mesmo servidor em memória de syncordem. Só o progresso muda de resposta.
#include <assert.h>
#define main syncordem_main
#define ajustes_hist_conta hist_padrao
#define syncprog_puxar_sessao puxar_padrao
#define syncprog_empurrar_sessao empurrar_padrao
#include "syncordem.c"
#undef main
#undef ajustes_hist_conta
#undef syncprog_puxar_sessao
#undef syncprog_empurrar_sessao

static int habilitado = 1, leitura, envio;
int ajustes_hist_conta(void) { return habilitado; }
int syncprog_puxar_sessao(int p, uint64_t s) { (void)s; return p == 1 ? leitura : 0; }
int syncprog_empurrar_sessao(int p, uint64_t s) { (void)s; return p == 1 ? envio : 0; }

int main(void) {
  escolher(1);
  ciclo();
  assert(sync_perfil_pronto() && !sync_historico_pendente());  // conta vazia
  leitura = -1;
  ciclo();
  assert(sync_perfil_pronto() && sync_historico_pendente());
  leitura = 0;
  segurar = 1;
  sync_iniciar();
  esperarPuxando();
  assert(!sync_perfil_pronto() && sync_historico_pendente()); // tentar não quita
  soltar();
  ateTerminar();
  assert(sync_perfil_pronto() && !sync_historico_pendente());
  envio = -1;
  ciclo();
  assert(sync_historico_pendente());
  habilitado = 0;
  assert(!sync_historico_pendente());
  leitura = -1;
  ciclo();
  assert(!sync_historico_pendente());  // envio desativado
  habilitado = 1;
  ciclo();
  assert(sync_historico_pendente());
  sync_abrir_sessao(1);
  assert(!sync_historico_pendente());

  // Troca enquanto a resposta do perfil 1 está em trânsito.
  segurarCol = 1;
  sync_iniciar();
  pthread_mutex_lock(&trava);
  while (!puxandoCol) pthread_cond_wait(&sinal, &trava);
  pthread_mutex_unlock(&trava);
  escolher(2);
  sync_trocar_perfil(1);
  sync_iniciar();
  assert(!sync_historico_pendente());
  pthread_mutex_lock(&trava);
  segurarCol = 0;
  pthread_cond_broadcast(&sinal);
  pthread_mutex_unlock(&trava);
  ateTerminar();
  ateTerminar();
  assert(sync_perfil_pronto() && !sync_historico_pendente());
  escolher(1);
  sync_trocar_perfil(2);
  ciclo();
  assert(sync_historico_pendente());
  sync_esquecer_usuario();
  assert(!sync_historico_pendente());
  puts("estreia21_biblioteca_sync: ok");
  return 0;
}
