// "Mostrar todas" com a lista vazia por filtro dos Ajustes: revela as fontes
// deste titulo, deixa tocar a escolhida e nao grava nada no ajuste.
// A folha do player (F11) e a que tem o botao; o player em si nao entra aqui.
#define player_aberto teste_player_aberto
#define player_osd_novo teste_player_osd_novo
#include "../src/streams.c"
#undef player_osd_novo
#undef player_aberto
#include "dados.h"
#include <assert.h>

int teste_player_aberto(void) { return 1; }
int teste_player_osd_novo(void) { return 0; }  // A folha nova da TV substitui a F11.

static void fonte(Stream *s, int i, int altura) {
  memset(s, 0, sizeof *s);
  snprintf(s->provedor, sizeof s->provedor, "Comet");
  snprintf(s->addonChave, sizeof s->addonChave, "k_comet");
  snprintf(s->url, sizeof s->url, "https://cdn.invalid/%d.mkv", i);
  s->altura = altura; s->tamanhoMB = 9000 + i;
}

int main(void) {
  Stream v[2];
  FonteFiltroConfig cfg = {0}, depois;
  char url[256];
  fonte(&v[0], 0, 1080); fonte(&v[1], 1, 720);
  dados_iniciar(getenv("NUVIO_DADOS"));
  ajustes_dir(getenv("NUVIO_DADOS"));
  cfg.maxGB = 1;                                  // as duas passam de 1 GB
  fontefalha_filtro_definir(&cfg);
  stream_filtro_tipo("movie");
  stream_definir_alvo("tt1");
  stream_definir_lista(v, 2);
  layout_modo_definir(0);
  aberta = 1; grupo = 1; filtro = 0;
  folhaDados();
  assert(modoFontesF11());
  assert(stream_n() == 2 && stream_filtro_bloqueou() && folhaBloqueada && !nFiltrados());
  assert(folhaFiltrosCfgOcultos == 2 && vazioF11() == FV_FILTRO);
  assert(stream_resolver_escolhida(0, listaGeracao, url, sizeof url, NULL, 0, NULL) == 0);

  soMp4 = 1;
  assert(vazioF11Acao());
  assert(!soMp4 && nFiltrados() == 2 && vazioF11() == FV_NAO);
  assert(!folhaBloqueada && !folhaFiltrosCfgOcultos && folhaContagens[0] == 2);
  assert(stream_resolver_escolhida(0, listaGeracao, url, sizeof url, NULL, 0, NULL) == 1);
  assert(!strcmp(url, v[0].url));

  // A escolhida entra na fila da reproducao; a alternativa segue filtrada.
  FonteFalhaCandidata *c = NULL; Stream *f = NULL; int nc = 0;
  assert(falhaCandidatas(listaGeracao, 0, 1, 0, &c, &f, &nc, NULL) && nc > 0);
  for (int i = 0; i < nc; i++) {
    assert(fontefiltro_permite(&cfg, &c[i].filtro) == (c[i].indice == 0));
    free((void *)c[i].identidade);
  }
  free(c); free(f);

  // Nada gravado: o ajuste e o automatico continuam filtrando.
  fontefalha_filtro(&depois);
  assert(!memcmp(&cfg, &depois, sizeof cfg) && !stream_filtro_permite(&lista[0]));
  // 720p para 1080p seria seguro, mas "Mostrar todas" so libera a escolha manual.
  assert(stream_troca_sem_perda(listaGeracao, 1, 0));
  assert(!stream_proxima_sem_perda(1));
  // Outro titulo, ou outro filtro, volta a esconder.
  stream_definir_alvo("tt1"); folhaDados();
  assert(nFiltrados() == 2);
  stream_filtro_atualizar(); folhaDados();
  assert(!nFiltrados() && folhaBloqueada);
  mostrarTodas(); folhaDados();
  assert(nFiltrados() == 2);
  stream_definir_alvo("tt2"); stream_definir_lista(v, 2); folhaDados();
  assert(!nFiltrados() && folhaBloqueada);
  puts("fontes_mostrar_todas: ok");
  return 0;
}
