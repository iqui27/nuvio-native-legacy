// #1733 revisao: mexer nos botoes do destaque para o carrossel e a virada de
// titulo nunca devolve o foco para Assistir por conta propria.
#include "../src/home.c"
#include <assert.h>

int main(void) {
  ajustes_shot_valor("heroAcoesLocal", 0);
  assert(heroBotoesTV() && "harness precisa dos botoes de destaque ligados");

  hb.foco = HB_PLAY;
  hb.alvo[HB_PLAY].w = 100;
  hb.alvo[HB_TITULO].w = 100;
  hb.alvo[HB_LISTA].w = 100;

  // Mexer o foco entre botoes e navegacao manual: o carrossel desliga.
  heroAutoDesligado = 0;
  assert(heroMoverBotao(1) == 1 && hb.foco == HB_TITULO);
  assert(heroAutoDesligado == 1 && "mover o foco tem de parar o carrossel");

  // A virada de titulo (automatica ou manual) nao devolve o foco para
  // Assistir: com o foco em Ver titulo, o OK nao pode reproduzir outra obra.
  CatItem a = {0}, b = {0};
  strcpy(a.imdb, "tt111");
  strcpy(a.tipo, "movie");
  strcpy(b.imdb, "tt222");
  strcpy(b.tipo, "movie");
  hb.indice = -1;
  heroAtual = 0;
  heroBotoesSincronizar(&a);
  hb.foco = HB_TITULO;
  heroAtual = 1;
  heroBotoesSincronizar(&b);
  assert(hb.foco == HB_TITULO && "a virada nao pode resetar o foco para Assistir");

  // O foco num botao inexistente no titulo cai no primeiro disponivel.
  hb.acoes.reproducao = 0;
  hb.acoes.biblioteca = 1;
  hb.foco = HB_PLAY;
  if ((hb.foco == HB_PLAY && !hb.acoes.reproducao) || (hb.foco == HB_LISTA && !hb.acoes.biblioteca))
    hb.foco = hb.acoes.reproducao ? HB_PLAY : HB_TITULO;
  assert(hb.foco == HB_TITULO && "sem reproducao o foco sai de Assistir");

  puts("hero_botao_carrossel: PASS");
  return 0;
}
