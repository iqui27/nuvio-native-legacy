// A vaga de um perfil removido sai inteira do disco, e SO ela: outra vaga, outra
// conta e os arquivos sem perfil ficam. Usa dados.c de verdade numa pasta nova.
#include "perfilvaga.h"
#include "dados.h"
#include "diario.h"
#include "perfis.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ContaPerfil lista[2] = {{.indice = 1, .primario = 1}, {.indice = 2}};
static int nLista = 2;
int perfis_ativo(void) { return 1; }
int perfis_n(void) { return nLista; }
const ContaPerfil *perfis_item(int i) { return i >= 0 && i < nLista ? &lista[i] : NULL; }
const char *sessao_usuario(void) { return "ab"; }   // hex 6162

static int existe(const char *n) { char *b = dados_ler(n); free(b); return b != NULL; }
static void por(const char *n) { assert(dados_gravar(n, "x")); }

static const char *const SAEM[] = {
  "trakt-p2.txt", "notas-p2.txt", "ltv-indice-p2.txt", "farol-cena-p2.json", "m3u-p2-s7.txt",
  "epg-x-geral-p2.bin", "simkl-history-p2-abc", "conquistas-6162-p2.txt", "conquistas-6162-p2-completed.txt",
};
static const char *const FICAM[] = {
  "trakt-p1.txt", "notas-p21.txt", "perfis.txt", "p2.txt", "conquistas-6263-p2.txt",
  "diario-u00-p2.txt", "avatar-v1-6263-p2.txt",
};
#define N(v) (sizeof v / sizeof *v)

int main(void) {
  DiarioEntrada e = {0};
  dados_iniciar(getenv("HOME"));
  for (size_t i = 0; i < N(SAEM); i++) por(SAEM[i]);
  for (size_t i = 0; i < N(FICAM); i++) por(FICAM[i]);
  diario_dono("ab");
  snprintf(e.id, sizeof e.id, "tt0111161"); e.tipo = DIARIO_FILME; e.origem = DIARIO_ORIG_PLAYER;
  e.quando = 1790000000; e.hora = -1;
  assert(diario_adicionar(1, &e) == 1 && diario_adicionar(2, &e) == 1);
  diario_gravar_agora();
  diario_esquecer();
  assert(diario_n(2) == 1);                    // esta no disco: a vaga guarda a pessoa

  perfil_vaga_removida(2);
  for (size_t i = 0; i < N(SAEM); i++) if (existe(SAEM[i])) { printf("ficou %s\n", SAEM[i]); return 1; }
  for (size_t i = 0; i < N(FICAM); i++) if (!existe(FICAM[i])) { printf("sumiu %s\n", FICAM[i]); return 1; }
  diario_esquecer();
  assert(diario_n(2) == 0 && diario_n(1) == 1);

  // O perfil ativo removido regravou algo depois da limpeza: sai no arranque.
  nLista = 1; por("notas-p2.txt");
  perfil_vagas_arranque();
  assert(!existe("notas-p2.txt") && !existe("perfis-vagos.txt"));

  // Vaga reocupada antes do arranque: os arquivos ja sao do dono novo.
  perfil_vaga_removida(2);
  nLista = 2; por("notas-p2.txt");
  perfil_vagas_arranque();
  assert(existe("notas-p2.txt"));

  // Criar limpa o que a remocao feita em outro aparelho deixou aqui.
  assert(diario_adicionar(2, &e) == 1);
  perfil_vaga_ocupada(2);
  assert(!existe("notas-p2.txt") && diario_n(2) == 0 && diario_n(1) == 1);
  printf("perfilvaga: ok\n");
  return 0;
}
