// O29: sem rota informada, a saída que sai da lista não interrompe o teste de
// canais como "saída mudou". Ver tests/equip_sem_rota.sh.
#include "../src/ajustes.c"
#include <assert.h>
#include <unistd.h>

static void lista(const int *t, int n, int rota) {
  const char *nomes[] = { "um", "dois", "tres" };
  som_lista_definir(t, nomes, n, rota);
  eqAtualizar(0);
}

static void tocar(void) {
  equip_teste_preparar(&eqEst, EQUIP_TESTE_51, 0, 0);
  assert(equip_teste_comecar(&eqEst));
  eqModal = EQ_MOD_TESTE;
}

int main(void) {
  char dir[] = "/tmp/nuvio-eq-rota.XXXXXX";
  const int duas[] = { 29, 2 }, soTv[] = { 2 }, tvAntes[] = { 2, 29 }, tres[] = { 2, 29, 8 }, semTv[] = { 29, 8 };
  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  assert(setenv("NUVIO_EQUIP_SEM_AUDIO", "1", 1) == 0);
  dados_iniciar(dir);
  player_dir(dir);
  ajustes_dir(dir);

  lista(duas, 2, 29);
  eqGarantir(1);
  tocar();
  assert(eqEst.teste.saidaIniChave[0]);
  som_lista_definir(duas, NULL, 0, 0);   // esquece a rota
  lista(tvAntes, 2, 0);                  // a primeira da lista passa a ser outra
  assert(!som_rota() && eqEst.sonda.saidasN == 2 && !eqEmUso());
  assert(eqEst.teste.estado == EQUIP_TS_TOCANDO);

  // Começado sem rota: o primeiro aparelho sair também não interrompe.
  lista(tres, 3, 0);
  tocar();
  assert(!eqEst.teste.saidaIniChave[0]);
  lista(semTv, 2, 0);
  assert(!som_rota() && eqEst.teste.estado == EQUIP_TS_TOCANDO);

  // Sobrou um aparelho só: a rota passa a ser conhecida e interrompe, o teste não era dela.
  lista(soTv, 1, 0);
  assert(som_rota() == 2);
  assert(eqEst.teste.estado == EQUIP_TS_INTERROMPIDO && eqEst.teste.motivo == EQUIP_INT_SAIDA_MUDOU);

  // Com rota, trocar de saída continua interrompendo.
  lista(duas, 2, 29);
  tocar();
  lista(duas, 2, 2);
  assert(eqEst.teste.estado == EQUIP_TS_INTERROMPIDO && eqEst.teste.motivo == EQUIP_INT_SAIDA_MUDOU);

  puts("equip_sem_rota: ok");
  return 0;
}
