// A ordem das linhas que montar() monta no menu do cartao de Continuar, com o
// "Adiar por 7 dias": serie no meio, "a seguir", filme, reassistida e o menu
// comum (fora do Continuar). Sem GL: so o vetor de opcoes.
#include "ilhaacao.h"
// Sem texto nem GL: a acao feita para aqui, e nao na ilha.
static char folhaAlvo[64];
static int folhaDesfaz;
static void feitaTeste(const IlhaAcao *a) {
  snprintf(folhaAlvo, sizeof folhaAlvo, "%s", a->alvo);
  folhaDesfaz = a->desfazer != NULL && a->abre == ILHAACAO_ABRE_TITULO;
}
#define ilhaacao_feita feitaTeste
#include "../src/ctxmenu.c"
#include "cwordem.h"
#include "dados.h"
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
  dados_iniciar("");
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
  // Adiar um id que nao e IMDb: o item fica no catalogo, com o ponto, e
  // "Detalhes" da folha o acha pelo tipo (filme e serie com o mesmo numero).
  snprintf(v[0].imdb, sizeof v[0].imdb, "tmdb:550"); v[0].retomadoMs = 1000;
  snprintf(v[2].imdb, sizeof v[2].imdb, "tmdb:550");
  { CtxAdiado a;
    CatFileira cw;
    memset(&cw, 0, sizeof cw);
    snprintf(cw.chave, sizeof cw.chave, "continue_watching"); cw.n = 5;
    cat_definir_tudo(v, 5, &cw, 1);
    adiarContinuar(cat_item(2));
    assert(folhaDesfaz && !strcmp(folhaAlvo, "tmdb:550"));
    assert(cat_fileira(0)->n == 5 && cat_item(2)->progresso == 40);
    assert(!strcmp(ctx_adiado_tipo("tmdb:550"), "movie") && !ctx_adiado_tipo("tt0000002"));
    assert(ctx_pediu_adiado(&a) && !strcmp(a.imdb, "tmdb:550") && !ctx_pediu_adiado(&a));
    assert(prog_adiado_vence("tmdb:550", "movie", 0) && !prog_adiado_vence("tmdb:550", "series", 1000));
    desfazerAdiado(&a);
    assert(!prog_adiado_vence("tmdb:550", "movie", 0)); }
  puts("cwadiado_menu: ok");
  return 0;
}
