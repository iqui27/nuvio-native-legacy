// As mesmas fronteiras simuladas da regressão do worker. A seleção, as
// filas e o preparo do próximo episódio vêm de streams.c, sem sondar a rede.
#define main teste_worker_original
#define streamfit_agora_ms tempo_worker_original
#include "fontefalha_worker.c"
#undef streamfit_agora_ms
#undef main

uint64_t streamfit_agora_ms(void) { return 1000; }
uint64_t redemarca_atual(void) { return 1; }

static void conferirFilas(const Stream *fontes, int pref, int esperado) {
  int fila[1], livres;
  pthread_mutex_lock(&verTrava);
  int nf = filaDoPlay(1, pref, fila, &livres);
  pthread_mutex_unlock(&verTrava);
  assert(nf == 1 && livres == 2 && fila[0] == esperado);
  FonteFalhaCandidata *c = NULL;
  assert(falhaCandidatas(stream_lista_geracao(), pref, 1, &c, NULL, &nf, NULL));
  assert(nf == 2 && c[0].indice == esperado && c[1].indice == 1 - esperado);
  for (int i = 0; i < nf; i++) free((void *)c[i].identidade);
  free(c);
  StreamPreparo *p = stream_preparo_criar_alvo(fontes, 2, pref, "tt123:1:2");
  assert(p && p->nc == 2 && p->candidatas[0].indice == esperado);
  stream_preparo_liberar(p);
  assert(!nPedidos && !nHttp);
}

int main(void) {
  resetar();
  FonteFalhaConfig c = cfg(0, 0, 3);
  Stream fontes[2] = {fonte(&c, 0, "", 0), fonte(&c, 0, "", 0)};
  for (int i = 0; i < 2; i++) {
    fontes[i].addonIdentidade = 777;
    fontes[i].tamanhoBytes = UINT64_C(5000000000);
    fontes[i].arquivoReal = 1;
    strcpy(fontes[i].arquivo, "Show.S01E02.1080p.mkv");
    snprintf(fontes[i].url, sizeof fontes[i].url, "https://cdn%d.invalid/2.mkv", i);
  }
  stream_definir_lista(fontes, 2);
  conferirFilas(fontes, -1, 0);
  for (int i = 0; i < 2; i++) for (int k = 0; k < 3; k++) {
    const Stream *s = stream_item(i);
    playhistorico_abrir(s, s->url);
    playhistorico_quadro(i == 0 ? 2400 : 900);
    playhistorico_resultado(1);
  }
  conferirFilas(fontes, -1, 1);
  conferirFilas(fontes, 0, 0);
  int ordem[] = {0, 1};
  const long pts[] = {12345, 12345};
  const signed char grupos[] = {0, 0};
  const unsigned char flags[] = {0, 0};
  for (int uso = FR_ORDEM_ESTRITA; uso >= FR_ORDEM_NAO; uso--) {
    historicoDesempatar(lista, ordem, 2, -1, pts, grupos, flags, flags, FONTEAUTO_MELHOR, uso);
    assert(ordem[0] == (uso == FR_ORDEM_NAO ? 1 : 0));
  }
  primeiraTeste = 1; conferirFilas(fontes, -1, 0);
  primeiraTeste = 0; prioridadeTeste = 3; conferirFilas(fontes, -1, 0);
  stream_definir_lista(NULL, 0);
  puts("playhistorico: filas reais, escolha explícita e ordem do add-on OK");
  return 0;
}
