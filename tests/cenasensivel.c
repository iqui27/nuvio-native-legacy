#include "cenasensivel.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  // Fixture sintetica normalizada, sem depender da API de um provedor.
  CenaIntervalo cenas[] = {{10000, 15555}, {15555, 19000}, {30000, 35000}};
  CenaMapa mapa = {{"tt12345678", "cinema"}, cenas, 3};
  CenaReproducao atual = {.edicao = mapa.edicao, .duracaoMs = 40000, .posicaoMs = 10000};
  CenaCartao tela, outro;
  assert(!cenasensivel_oferecer(&mapa, &atual, &tela));
  atual.habilitado = 1;
  assert(!cenasensivel_oferecer(NULL, &atual, &tela));
  atual.posicaoMs = 9999;
  assert(!cenasensivel_oferecer(&mapa, &atual, &tela));
  atual.posicaoMs = 10000;
  assert(cenasensivel_oferecer(&mapa, &atual, &tela));
  assert(!cenasensivel_confirmar(&mapa, &atual, NULL));
  atual.posicaoMs = 15554;
  assert(cenasensivel_confirmar(&mapa, &atual, &tela) == 15555);
  atual.habilitado = 0;
  assert(!cenasensivel_confirmar(&mapa, &atual, &tela));
  atual.habilitado = 1;

  // Ignorar o primeiro cartao e chegar ao proximo nao redireciona o OK.
  atual.posicaoMs = 15555;
  assert(!cenasensivel_confirmar(&mapa, &atual, &tela));
  assert(cenasensivel_oferecer(&mapa, &atual, &outro));
  assert(cenasensivel_confirmar(&mapa, &atual, &outro) == 19000);
  atual.posicaoMs = 19000;
  assert(!cenasensivel_oferecer(&mapa, &atual, &outro));
  assert(outro.intervalo.fimMs == 0);

  atual.posicaoMs = 12000;
  atual.edicao = (CenaEdicao){"tt1234567", "cinema"};
  assert(!cenasensivel_oferecer(&mapa, &atual, &outro));
  atual.edicao = (CenaEdicao){"tt12345678", "estendido"};
  assert(!cenasensivel_oferecer(&mapa, &atual, &outro));
  mapa.edicao = atual.edicao;
  assert(!cenasensivel_confirmar(&mapa, &atual, &tela));
  mapa.edicao.corte[0] = 0;
  atual.edicao = mapa.edicao;
  assert(!cenasensivel_oferecer(&mapa, &atual, &outro));
  mapa.edicao = tela.edicao;
  memset(mapa.edicao.imdb + 2, '1', sizeof mapa.edicao.imdb - 2);
  atual.edicao = mapa.edicao;
  assert(!cenasensivel_oferecer(&mapa, &atual, &outro));

  mapa.edicao = atual.edicao = tela.edicao;
  cenas[0].fimMs = 15000;
  assert(!cenasensivel_confirmar(&mapa, &atual, &tela));
  cenas[2] = (CenaIntervalo){11000, 14000};
  assert(!cenasensivel_oferecer(&mapa, &atual, &outro));
  mapa.quantidade = 1;
  CenaIntervalo invalidas[] = {{-1, 15000}, {10000, 0}, {12000, 12000},
                               {13000, 11000}, {10000, 40001}};
  for (size_t i = 0; i < sizeof invalidas / sizeof invalidas[0]; ++i) {
    cenas[0] = invalidas[i];
    assert(!cenasensivel_oferecer(&mapa, &atual, &outro));
  }

  // Temporizador do cartao: some em 10 s se ignorado, como o botao de pular.
  cenas[0] = (CenaIntervalo){10000, 15555};
  cenas[1] = (CenaIntervalo){15555, 19000};
  mapa.quantidade = 2;
  mapa.edicao = atual.edicao = (CenaEdicao){"tt12345678", "cinema"};
  atual.duracaoMs = 40000;
  atual.habilitado = 1;
  atual.posicaoMs = 12000;
  CenaQuadro quadro = {0};
  CenaCartao visto;
  assert(!cenasensivel_quadro(NULL, &mapa, &atual, 0, 0, 0, &visto));
  assert(!cenasensivel_ok(&quadro, &mapa, &atual));
  assert(cenasensivel_quadro(&quadro, &mapa, &atual, 1000, 0, 0, &visto));
  assert(visto.intervalo.fimMs == 15555);
  assert(cenasensivel_ok(&quadro, &mapa, &atual) == 15555);
  assert(cenasensivel_quadro(&quadro, &mapa, &atual, 10999, 0, 0, &visto));
  assert(!cenasensivel_quadro(&quadro, &mapa, &atual, 11000, 0, 0, &visto));
  assert(visto.intervalo.fimMs == 0);
  assert(!cenasensivel_ok(&quadro, &mapa, &atual));

  // Foco segura o cartao e reinicia o prazo, como o botao de pular.
  assert(cenasensivel_quadro(&quadro, &mapa, &atual, 11000, 0, 1, &visto));
  assert(cenasensivel_ok(&quadro, &mapa, &atual) == 15555);
  assert(cenasensivel_quadro(&quadro, &mapa, &atual, 20999, 0, 1, &visto));
  assert(cenasensivel_quadro(&quadro, &mapa, &atual, 30998, 0, 0, &visto));
  assert(!cenasensivel_quadro(&quadro, &mapa, &atual, 30999, 0, 0, &visto));
  // Controles abertos reapresentam o cartao depois do prazo, sem novo prazo.
  assert(cenasensivel_quadro(&quadro, &mapa, &atual, 30999, 1, 0, &visto));
  assert(cenasensivel_ok(&quadro, &mapa, &atual) == 15555);
  assert(!cenasensivel_quadro(&quadro, &mapa, &atual, 31000, 0, 0, &visto));

  // Sair do intervalo zera; voltar abre outra janela de 10 s.
  atual.posicaoMs = 19000;
  assert(!cenasensivel_quadro(&quadro, &mapa, &atual, 32000, 0, 0, &visto));
  atual.posicaoMs = 12000;
  assert(cenasensivel_quadro(&quadro, &mapa, &atual, 33000, 0, 0, &visto));
  assert(cenasensivel_quadro(&quadro, &mapa, &atual, 42999, 0, 0, &visto));
  assert(!cenasensivel_quadro(&quadro, &mapa, &atual, 43000, 0, 0, &visto));

  // Cena seguinte tem aparicao propria; o OK antigo nao atravessa o corte.
  atual.posicaoMs = 15555;
  assert(cenasensivel_quadro(&quadro, &mapa, &atual, 44000, 0, 0, &visto));
  assert(visto.intervalo.fimMs == 19000);
  assert(cenasensivel_ok(&quadro, &mapa, &atual) == 19000);
  atual.habilitado = 0;
  assert(!cenasensivel_quadro(&quadro, &mapa, &atual, 44001, 0, 0, &visto));
  assert(!cenasensivel_ok(&quadro, &mapa, &atual));
  puts("cenasensivel OK");
}
