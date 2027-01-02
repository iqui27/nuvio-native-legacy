// Ponte da barra da Busca com o leitor de tela (src/leitor_busca.c), sem JNI.
//   bash tests/leitor_busca.sh
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "busca.h"
#include "leitor_busca.h"
#include "layout.h"

static int nBotoes, consultas, acoes, ultimoAlvo, ultimaAtivacao, publicacoes;
static const char *valor = "abc";
static char publicado[1024];

int busca_botoes_acessiveis(BuscaBotao out[3]) {
  consultas++;
  if (nBotoes > 0)
    out[0] = (BuscaBotao){ BUSCA_CAMPO, "Buscar", valor,
                           { 0, 0, NV_TELA_W * 0.5f, NV_TELA_H * 0.25f }, 1 };
  if (nBotoes > 1)
    out[1] = (BuscaBotao){ BUSCA_FALAR, "Falar", NULL,
                           { NV_TELA_W * 0.75f, 0, NV_TELA_W * 0.25f, NV_TELA_H }, 0 };
  return nBotoes;
}
int busca_acao_acessivel(BuscaAlvo alvo, int ativar) {
  acoes++; ultimoAlvo = alvo; ultimaAtivacao = ativar; return 1;
}
static void publicar(const char *dados) {
  publicacoes++;
  snprintf(publicado, sizeof publicado, "%s", dados);
}

int main(void) {
  nBotoes = 2;
  // Sem leitor de tela nada e consultado, publicado nem acionado.
  assert(!leitor_busca_assinado());
  assert(!leitor_busca_pedir(BUSCA_CAMPO, 1));
  assert(!leitor_busca_quadro(1, publicar));
  assert(!consultas && !publicacoes && !acoes);

  leitor_busca_assinar(1);
  assert(leitor_busca_assinado());
  assert(!leitor_busca_pedir(BUSCA_CAMPO, 1));   // nada publicado ainda
  assert(!leitor_busca_quadro(1, publicar));
  assert(publicacoes == 1);
  assert(!strcmp(publicado, "1\t1\t0\t0\t50000\t25000\tBuscar\tabc\n"
                            "2\t0\t75000\t0\t100000\t100000\tFalar\t\n"));
  leitor_busca_quadro(1, publicar);
  assert(publicacoes == 1);                       // quadro igual nao republica

  // Separadores no texto digitado nao quebram o registro.
  valor = "a\tb\nc";
  leitor_busca_quadro(1, publicar);
  assert(publicacoes == 2 && strstr(publicado, "\tBuscar\ta b c\n"));

  // Foco e OK: so IDs publicados, e so no quadro do fio SDL.
  assert(!leitor_busca_pedir(BUSCA_CELULAR, 1));
  assert(!leitor_busca_pedir(0, 1));
  assert(!leitor_busca_pedir(99, 1));
  assert(leitor_busca_pedir(BUSCA_FALAR, 0));
  assert(!acoes);
  assert(leitor_busca_quadro(1, publicar));
  assert(acoes == 1 && ultimoAlvo == BUSCA_FALAR && !ultimaAtivacao);
  assert(!leitor_busca_quadro(1, publicar) && acoes == 1);

  // Um pedido de foco que chega depois nao apaga o OK pendente.
  assert(leitor_busca_pedir(BUSCA_CAMPO, 1));
  assert(!leitor_busca_pedir(BUSCA_FALAR, 0));
  assert(leitor_busca_quadro(1, publicar));
  assert(acoes == 2 && ultimoAlvo == BUSCA_CAMPO && ultimaAtivacao);

  // Fora da frente: arvore vazia e o pedido pendente e descartado.
  assert(leitor_busca_pedir(BUSCA_CAMPO, 1));
  assert(!leitor_busca_quadro(0, publicar));
  assert(acoes == 2 && !publicado[0]);
  assert(!leitor_busca_pedir(BUSCA_CAMPO, 1));
  int n = publicacoes;
  leitor_busca_quadro(0, publicar);
  assert(publicacoes == n);

  // Religar o leitor republica mesmo com a barra igual.
  leitor_busca_quadro(1, publicar);
  n = publicacoes;
  leitor_busca_assinar(0);
  assert(!leitor_busca_pedir(BUSCA_CAMPO, 1));
  leitor_busca_quadro(1, publicar);
  assert(publicacoes == n);
  leitor_busca_assinar(1);
  leitor_busca_quadro(1, publicar);
  assert(publicacoes == n + 1 && publicado[0]);

  puts("PASS: ponte da Busca com o leitor de tela");
  return 0;
}
