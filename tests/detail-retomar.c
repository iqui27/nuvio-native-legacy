// Retomar e uma decisao para uma obra e um episodio, entre o gesto e o
// consumo pelo roteador. Exercita a ficha real com catalogo em memoria.
#define SDL_MAIN_HANDLED
#include "../src/detail.c"
#include <assert.h>

static CatItem tituloTeste;
static int escolha;
static uint64_t perfilTeste = 41;
uint64_t perfis_sessao_geracao(void) { return perfilTeste; }
int perfis_sessao_atual(uint64_t g) { return g == perfilTeste; }
const CatItem *cat_item(int i) { return i == 0 ? &tituloTeste : NULL; }
int cat_indice_por_imdb(const char *id) { return strcmp(id, tituloTeste.imdb) ? -1 : 0; }
int cat_acrescentar(const CatItem *c) { return -1; }
int cat_n_episodios(int i) { return 0; }
const CatEp *cat_episodio(int i, int n) { return NULL; }
const CatEp *cat_episodios(int i, int *n) { *n = 0; return NULL; }
int cat_episodio_fixado_item(int i, int *t, int *e, char *v, size_t n) { return 0; }
unsigned cat_revisao(void) { return 1; }
unsigned cat_versao_episodios(void) { return 1; }
int ajustes_cw_concluido(void) { return 90; }
int rewatch_ativa(const char *id) { return 0; }
int rewatch_alvo(const char *id, const CatEp *eps, int n, int *t, int *e, int *pct) { return 0; }
unsigned vistoep_revisao(void) { return 1; }
int vistoep_conhecido(const char *id) { return 0; }
int vistoep_estado(const char *id, int t, int e) { return 0; }
int vistoep_primeiro_nao_visto(const char *id, int *t, int *e) { return 0; }
long long prox_episodio_data_ms(const CatEp *ep) { return 0; }
int extras_ep_visto(int t, int e) { return 0; }
int extras_progresso_pronto(void) { return 0; }
int extras_proximo_episodio(int *t, int *e) { return 0; }
int extras_n_temporadas(void) { return 0; }
int extras_temporada_numero(int i) { return 0; }
int extras_n_eps(int i) { return 0; }
int extras_ep_numero(int i, int j) { return 0; }
int rewatchui_confirmar_pedido(void) { int p = escolha; escolha = 0; return p; }
int rewatchui_confirmar_alvo(char *id, size_t n, int *t, int *e) {
  snprintf(id, n, "%s", confObra.imdb);
  *t = confObra.t; *e = confObra.e;
  return 1;
}

static void ficha(const char *tipo, int progresso) {
  memset(&tituloTeste, 0, sizeof tituloTeste);
  strcpy(tituloTeste.imdb, "tt0000001"); strcpy(tituloTeste.tipo, tipo);
  tituloTeste.progresso = progresso;
  if (!strcmp(tipo, "series")) { tituloTeste.temporada = 2; tituloTeste.episodio = 4; }
  strcpy(idxImdb, tituloTeste.imdb); idxCopia = tituloTeste; idxTemCopia = 1;
  idx = nivel = saindo = pedReproduzir = pedDoInicio = pedReproduzirExterno = pedAlvoTem = 0;
  aberto = 1; ciclo++;
  detail_selecionar_episodio(0, 0);
}
static void curto(void) { armarPrimario(); pedirPlayPrimario(); }
static void descartado(void) {
  assert(!detail_retomar_explicito());
  assert(!detail_pedido_usuario_pendente());
  assert(!detail_pediu_reproduzir());
}
static void confirmar(int pedido, int episodio, int orbita) {
  confObra.tem = 1; confObra.ciclo = ciclo; confObra.orbita = orbita;
  strcpy(confObra.imdb, tituloTeste.imdb); strcpy(confObra.tipo, tituloTeste.tipo);
  confObra.t = tituloTeste.temporada; confObra.e = episodio;
  escolha = pedido;
  heroSpecConfirmacao();
}
int main(void) {
  ficha("movie", 40); curto();
  assert(detail_retomar_explicito() && detail_pedido_usuario_pendente());
  assert(detail_retomar_explicito() && detail_pediu_reproduzir());
  assert(!detail_retomar_explicito() && !detail_pediu_reproduzir());
  detail_pedir_reproduzir();
  assert(!detail_retomar_explicito() && detail_pediu_reproduzir());
  curto(); detail_pedir_reproduzir();
  assert(detail_retomar_explicito()); // pedido externo nao substitui o gesto
  detail_pedir_do_inicio();
  assert(!detail_retomar_explicito() && detail_pediu_do_inicio());
  assert(!detail_retomar_explicito() && detail_pediu_reproduzir());
  ficha("movie", 0); curto();
  assert(!detail_retomar_explicito() && detail_pediu_reproduzir());
  ficha("movie", 90); curto();
  assert(!detail_retomar_explicito() && detail_pediu_reproduzir());
  // A ficha pode ter recebido progresso antes do tipo ou dos episodios.
  const char *incertos[] = {"anime", "", "show"};
  for (int i = 0; i < 3; ++i) {
    ficha(incertos[i], 40); curto();
    assert(!detail_retomar_explicito() && detail_pedido_usuario_pendente());
    assert(detail_pediu_reproduzir() && !detail_pediu_reproduzir());
    ficha(incertos[i], 40); curto();
    assert(detail_pediu_reproduzir()); // consumo direto, sem consultar a intencao
  }
  ficha("movie", 20); armarPrimario(); strcpy(tituloTeste.tipo, "anime"); pedirPlayPrimario();
  descartado(); // uma retomada conhecida que perdeu o alvo nao vira Play comum
  ficha("movie", 0); armarPrimario(); tituloTeste.progresso = 30; pedirPlayPrimario();
  assert(!detail_retomar_explicito() && detail_pediu_reproduzir()); // Play comum continua valendo
  ficha("movie", 20); curto(); strcpy(tituloTeste.tipo, "series");
  descartado(); // id igual, outro tipo
  ficha("movie", 20); curto(); strcpy(tituloTeste.imdb, "tt0000002");
  descartado();
  ficha("movie", 20); curto(); ciclo++;
  descartado();
  ficha("movie", 20); armarPrimario(); ciclo++; pedirPlayPrimario();
  descartado(); // a troca durante o OK tambem nao vira Play
  ficha("movie", 20); curto(); perfilTeste++;
  descartado();
  ficha("movie", 20); curto();
  assert(detail_retomar_explicito()); perfilTeste++;
  assert(!detail_pediu_reproduzir()); // depois da consulta, antes do consumo
  ficha("movie", 20); armarPrimario(); perfilTeste++; pedirPlayPrimario();
  descartado();
  ficha("movie", 20); armarPrimario(); tituloTeste.progresso = 0; pedirPlayPrimario();
  tituloTeste.progresso = 20;
  descartado(); // um gesto invalidado no KEYUP nao ressuscita
  ficha("movie", 20); curto(); tituloTeste.progresso = 90;
  assert(!detail_pediu_reproduzir()); // consumidor direto, sem o getter
  ficha("movie", 20); curto(); saindo = 1;
  assert(!detail_retomar_explicito() && !detail_pediu_reproduzir());

  ficha("series", 35); curto();
  assert(detail_retomar_explicito());
  tituloTeste.episodio++; descartado();
  ficha("series", 35); curto(); tituloTeste.episodio++;
  assert(!detail_pediu_reproduzir()); // T2E4 nao abre T2E5 mesmo sem o getter
  curto();
  assert(detail_retomar_explicito() && detail_pediu_reproduzir()); // novo gesto para T2E5
  ficha("series", 35); curto(); tituloTeste.episodio++;
  assert(!detail_pedido_usuario_pendente()); // ordem do roteador
  tituloTeste.episodio--; descartado();
  ficha("series", 35); armarPrimario(); tituloTeste.temporada++; pedirPlayPrimario();
  descartado();
  ficha("series", 35); curto(); detail_selecionar_episodio(2, 5);
  descartado();
  ficha("series", 35); detail_selecionar_episodio(2, 5); curto();
  assert(!detail_retomar_explicito() && detail_pediu_reproduzir()); // Play comum de episodio
  ficha("series", 35); tituloTeste.temporada = 0; curto();
  assert(detail_retomar_explicito() && detail_pediu_reproduzir()); // especial T0

  ficha("series", 35); confirmar(RWC_RETOMAR, 4, 0);
  assert(detail_retomar_explicito() && detail_pediu_reproduzir());
  assert(!detail_retomar_explicito() && !detail_pediu_reproduzir());
  int tt, ee; unsigned c;
  assert(detail_pediu_alvo_travado(NULL, 0, &tt, &ee, &c) && tt == 2 && ee == 4 && c == ciclo);
  ficha("series", 35); confirmar(RWC_RETOMAR, 4, 0); tituloTeste.episodio = 5;
  assert(!detail_retomar_explicito() && detail_pediu_reproduzir());
  assert(detail_pediu_alvo_travado(NULL, 0, &tt, &ee, &c) && tt == 2 && ee == 4);
  ficha("series", 35); confirmar(RWC_RETOMAR, 4, 0); strcpy(tituloTeste.tipo, "movie");
  assert(!detail_retomar_explicito() && detail_pediu_reproduzir());
  char id[64], tipo[16];
  assert(detail_pediu_alvo_travado_obra(id, sizeof id, tipo, sizeof tipo, &tt, &ee, &c));
  assert(!strcmp(id, "tt0000001") && !strcmp(tipo, "series") && tt == 2 && ee == 4 && c == ciclo);
  ficha("series", 35); confirmar(RWC_RETOMAR, 7, 1);
  assert(detail_retomar_explicito());
  assert(detail_pediu_alvo_travado(NULL, 0, &tt, &ee, &c) && tt == 2 && ee == 7);
  assert(!detail_retomar_explicito());
  ficha("movie", 20); confirmar(RWC_RECOMECAR, 0, 0);
  assert(!detail_retomar_explicito() && detail_pediu_do_inicio());
  ficha("movie", 20); confirmar(RWC_RETOMAR, 0, 0);
  assert(detail_retomar_explicito());
  puts("detail-retomar: ok");
}
