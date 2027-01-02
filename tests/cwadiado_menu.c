// A ordem das linhas que montar() monta no menu do cartao de Continuar, com o
// "Adiar por 7 dias": serie no meio, "a seguir", filme, reassistida e o menu
// comum (fora do Continuar). Sem GL: so o vetor de opcoes.
#include "../src/ctxmenu.c"
#include "cwordem.h"
#include <assert.h>

static int pos(int acao) {
  int i;
  for (i = 0; i < nOps; i++) if (ops[i].acao == acao) return i;
  return -1;
}
static void abrir(int indice, int continuar) {
  aberto = 0; holdCancelado = 0;
  if (continuar) ctx_abrir_continuar(indice); else ctx_abrir(indice);
  assert(aberto);
}

int main(void) {
  CatItem v[5];
  const char *aSeguir[] = { "tt0000002" };
  int i;
  memset(v, 0, sizeof v);
  for (i = 0; i < 5; i++) {
    snprintf(v[i].imdb, sizeof v[i].imdb, "tt000000%d", i + 1);
    snprintf(v[i].tipo, sizeof v[i].tipo, "%s", i == 2 ? "movie" : "series");
    snprintf(v[i].titulo, sizeof v[i].titulo, "Obra %d", i + 1);
    v[i].temporada = i == 2 ? 0 : 1; v[i].episodio = i == 2 ? 0 : 3;
    v[i].progresso = i == 1 ? 0 : 40;
  }
  v[3].rewatch = 1;
  cat_definir_tudo(v, 5, NULL, 0);
  cwo_conta_definir(aSeguir, 1);
  for (i = 0; i < 3; i++) {   // serie no meio, "a seguir", filme
    abrir(i, 1);
    assert(pos(OP_DETALHES) >= 0 && pos(OP_ADIAR) == pos(OP_DETALHES) + 1);
    assert(pos(OP_TIRAR_CONTINUAR) == pos(OP_ADIAR) + 1);
    assert(!strcmp(ops[pos(OP_ADIAR)].rot, "Adiar por 7 dias"));
  }
  abrir(3, 1);   // reassistida: nem Adiar nem Tirar
  assert(pos(OP_ADIAR) < 0 && pos(OP_TIRAR_CONTINUAR) < 0 && pos(OP_REWATCH) >= 0);
  abrir(0, 0);   // outro cartao: Tirar sem Adiar
  assert(pos(OP_TIRAR_CONTINUAR) >= 0 && pos(OP_ADIAR) < 0);
  puts("cwadiado_menu: ok");
  return 0;
}
