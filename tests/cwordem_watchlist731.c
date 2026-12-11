// #731: bancada ficticia do fluxo watchlist -> progresso do player -> fileira
// Continuar Assistindo. Compila a descoberta/catalogo/progresso reais pelos
// dublês offline de tests/cwordem_desc.c; nenhuma conta, servico ou hardware real.
#define main cwordem_regression_main
#include "cwordem_desc.c"
#undef main

#ifdef NV_ANDROID
const char *nv_android_cache_dir(void) { return ""; }
#endif

static long long agora731;
static long long relogio731(void) { return agora731; }

static void itemCatalogo(CatItem *it, const char *id, const char *titulo, const char *tipo) {
  memset(it, 0, sizeof *it);
  snprintf(it->imdb, sizeof it->imdb, "%s", id);
  snprintf(it->titulo, sizeof it->titulo, "%s", titulo);
  snprintf(it->tipo, sizeof it->tipo, "%s", tipo);
  snprintf(it->poster, sizeof it->poster, "https://fixture.invalid/%s.jpg", id);
  snprintf(it->origem, sizeof it->origem, "fixture.watchlist");
}

static void assistir(const char *id, const char *tipo, int t, int e,
                     long long ms, double pos, double dur) {
  agora731 = ms;
  assert(cat_salvar_progresso_id(id, tipo, pos, dur, t, e, -1));
}

static void publicarPeloFioReal(void) {
  uint64_t *arg = malloc(sizeof *arg);
  assert(arg);
  *arg = 0;
  fioContinuar(arg);
}

static int fileiraVisivel(CatItem *lote, int max) {
  publicarPeloFioReal();
  return cat_copiar_fileira("continue_watching", lote, max, NULL);
}

static void imprimirFileira(const char *rotulo, CatItem *lote, int n) {
  printf("%s n=%d", rotulo, n);
  for (int i = 0; i < n; i++)
    printf(" [%d]=%s titulo='%s' T%dE%d prog=%d ms=%lld",
           i, lote[i].imdb, lote[i].titulo, lote[i].temporada,
           lote[i].episodio, lote[i].progresso, lote[i].retomadoMs);
  printf("\n");
}

int main(void) {
  static CatItem catalogo[2], lote[CONT_MAX];
  prog_definir_relogio(relogio731);
  prog_esquecer_tudo();
  fonteTeste = AJ_CWF_AMBAS;
  traktAtivoTeste = 0;
  simklAtivoTeste = 0;
  traktFalhouTeste = 0;
  contaSementesTeste = 0;       // sem "a seguir" sintetico: a prova e so progresso visto
  cat_trocar_continuar(NULL, 0);

  itemCatalogo(&catalogo[0], "ttWatch", "Serie da Watchlist", "series");
  itemCatalogo(&catalogo[1], "ttOther", "Outra Serie", "series");
  cat_definir(catalogo, 2);

  // O usuario ja tinha um episodio antigo da mesma serie em progresso; outro
  // titulo era mais recente e encabecava a fileira antes da nova sessao.
  assistir("ttWatch", "series", 1, 1, 1000, 120, 240);
  assistir("ttOther", "series", 2, 4, 2000, 120, 240);
  int n = fileiraVisivel(lote, CONT_MAX);
  imprimirFileira("antes-do-episodio-watchlist", lote, n);
  assert(n == 2);
  assert(!strcmp(lote[0].imdb, "ttOther:2:4"));
  assert(!strcmp(lote[1].imdb, "ttWatch:1:1"));

  // O player sai gravando pela identidade da sessao, como no caminho real de
  // TV. O usuario deveria ver a serie assistida subir ao topo e aparecer uma
  // unica vez, agora no episodio novo — nao o cartao antigo nem duplicado.
  assistir("ttWatch", "series", 1, 2, 3000, 132, 240);
  // Antes de qualquer refacao: o caminho real da saida do player chama
  // desc_continuar_otimista com o indice do item e a Home ve essa fileira.
  { int idx = cat_indice_por_imdb("ttWatch");
    assert(idx >= 0);
    desc_continuar_otimista(idx);
    n = cat_copiar_fileira("continue_watching", lote, CONT_MAX, NULL);
    imprimirFileira("otimista-apos-sair-player", lote, n);
    assert(n == 2 && !strcmp(lote[0].imdb, "ttWatch:1:2")); }
  n = fileiraVisivel(lote, CONT_MAX);
  imprimirFileira("depois-do-episodio-watchlist", lote, n);
  assert(n == 2);
  assert(!strcmp(lote[0].imdb, "ttWatch:1:2"));
  assert(!strcmp(lote[0].titulo, "Serie da Watchlist"));
  assert(lote[0].temporada == 1 && lote[0].episodio == 2);
  assert(lote[0].progresso == 55 && lote[0].retomadoMs == 3000);
  assert(!strcmp(lote[1].imdb, "ttOther:2:4"));

  // Um registro mais antigo do episodio anterior nao pode derrubar o cartao
  // novo nem reordenar a serie para tras em uma refacao posterior.
  n = fileiraVisivel(lote, CONT_MAX);
  imprimirFileira("refacao-posterior", lote, n);
  assert(n == 2 && !strcmp(lote[0].imdb, "ttWatch:1:2"));

  // 2. Merge final com um Trakt ficticio: o remoto ainda aponta o episodio
  //    antigo e outro titulo esta na frente. Depois da sessao nova, o registro
  //    local mais recente substitui o episodio velho do remoto e ganha o topo.
  prog_esquecer_tudo();
  cat_trocar_continuar(NULL, 0);
  cat_definir(catalogo, 2);
  { static const Falso REMOTO731[] = {
      { "ttOther:2:4", 0, 50, 3500, 0 },
      { "ttWatch:1:1", 0, 40, 2500, 0 },
    };
    tabela = REMOTO731;
    nTabela = (int)(sizeof REMOTO731 / sizeof *REMOTO731);
  }
  traktAtivoTeste = 1;
  traktFalhouTeste = 0;
  fonteTeste = AJ_CWF_AMBAS;
  assistir("ttWatch", "series", 1, 1, 1000, 120, 240);
  n = fileiraVisivel(lote, CONT_MAX);
  imprimirFileira("com-remoto-antes", lote, n);
  assert(n == 2);
  assert(!strcmp(lote[0].imdb, "ttOther:2:4"));
  assert(!strcmp(lote[1].imdb, "ttWatch:1:1"));

  assistir("ttWatch", "series", 1, 2, 4000, 132, 240);
  n = fileiraVisivel(lote, CONT_MAX);
  imprimirFileira("com-remoto-depois", lote, n);
  assert(n == 2);
  assert(!strcmp(lote[0].imdb, "ttWatch:1:2"));
  assert(lote[0].retomadoMs == 4000);
  assert(!strcmp(lote[1].imdb, "ttOther:2:4"));
  { int repeticoes = 0;
    for (int i = 0; i < n; i++) if (!strncmp(lote[i].imdb, "ttWatch", 7)) repeticoes++;
    assert(repeticoes == 1); }

  prog_esquecer_tudo();
  cat_trocar_continuar(NULL, 0);
  puts("issue731 watchlist ordering: PASS");
  return 0;
}
