// O29: sem rota informada, o teste de canais só cai como "saída mudou" se um
// aparelho saiu ou entrou; a ordem da lista não conta. Ver tests/equip_sem_rota.sh.
#include "../src/ajustes.c"
#include <assert.h>
#include <unistd.h>

static void lista(const int *t, int n, int rota) {
  const char *nomes[8];   // o nome segue o aparelho, não a posição
  for (int i = 0; i < n; i++) nomes[i] = t[i] == 2 ? "tv" : t[i] == 29 ? "barra" : "fone";
  som_lista_definir(t, nomes, n, rota);
  eqAtualizar(0);
}

static void tocar(void) {
  equip_teste_preparar(&eqEst, EQUIP_TESTE_51, 0, 0);
  assert(equip_teste_comecar(&eqEst));
  eqModal = EQ_MOD_TESTE;
}

static int mudou(void) {
  return eqEst.teste.estado == EQUIP_TS_INTERROMPIDO && eqEst.teste.motivo == EQUIP_INT_SAIDA_MUDOU;
}

// O conjunto de saídas muda sem o sistema informar a rota nova (rota 29 no começo).
static void semRotaNova(const int *antes, int na, const int *depois, int nd) {
  lista(antes, na, 29);
  tocar();
  som_lista_definir(antes, NULL, 0, 0);   // esquece a rota
  lista(depois, nd, 0);
  assert(!eqEmUso() && mudou() && !eqEst.resN);
}

int main(void) {
  char dir[] = "/tmp/nuvio-eq-rota.XXXXXX";
  const int duas[] = { 29, 2 }, soTv[] = { 2 }, tvAntes[] = { 2, 29 }, tres[] = { 2, 29, 8 }, semTv[] = { 29, 8 };
  const int comFone[] = { 2, 8 }, comBarra[] = { 2, 29 };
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

  // Começado sem rota: trocar a ordem não interrompe.
  const int tresOutra[] = { 8, 2, 29 };
  lista(tres, 3, 0);
  tocar();
  assert(!eqEst.teste.saidaIniChave[0]);
  lista(tresOutra, 3, 0);
  assert(!som_rota() && eqEst.teste.estado == EQUIP_TS_TOCANDO);
  // Um aparelho sair interrompe.
  lista(semTv, 2, 0);
  assert(!som_rota() && mudou());
  // Um novo entrar também.
  tocar();
  lista(tres, 3, 0);
  assert(!som_rota() && mudou());

  // Sobrou um aparelho só: a rota passa a ser conhecida e interrompe.
  tocar();
  lista(soTv, 1, 0);
  assert(som_rota() == 2 && mudou());

  // Começado com rota: o aparelho sai, outro entra no lugar, ou entra mais um.
  semRotaNova(duas, 2, comFone, 2);   // a barra sai, o fone entra
  semRotaNova(comBarra, 2, tres, 3);   // entra mais um
  semRotaNova(tres, 3, semTv, 2);     // um sai
  // Mudou já no aviso de volume baixo: cai assim que começar.
  lista(duas, 2, 29);
  equip_teste_preparar(&eqEst, EQUIP_TESTE_51, 0, 0);
  eqModal = EQ_MOD_TESTE;
  som_lista_definir(duas, NULL, 0, 0);
  lista(comFone, 2, 0);
  assert(equip_teste_comecar(&eqEst));
  eqAtualizar(0);
  assert(mudou());

  // OK no mesmo quadro da troca, antes de ajustes_atualizar: não grava nada,
  // nem com uma detecção ainda em andamento.
  for (int det = 0; det < 2; det++) {
    lista(duas, 2, 29);
    tocar();
    while (eqEst.teste.canalIdx < eqEst.teste.canaisTotal - 1) eqModalEvento(SDLK_RETURN);
    eqEst.detectando = det;
    som_lista_definir(duas, NULL, 0, 0);
    som_lista_definir(comFone, (const char *const[]){ "tv", "fone" }, 2, 0);
    eqModalEvento(SDLK_RETURN);
    assert(mudou() && !eqEst.resN);
    eqEst.detectando = 0;
  }

  // Com rota, trocar de saída continua interrompendo.
  lista(duas, 2, 29);
  tocar();
  lista(duas, 2, 2);
  assert(eqEst.teste.estado == EQUIP_TS_INTERROMPIDO && eqEst.teste.motivo == EQUIP_INT_SAIDA_MUDOU);

  puts("equip_sem_rota: ok");
  return 0;
}
