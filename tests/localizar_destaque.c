// TEXTO E LOGO NO IDIOMA PARA O TITULO EM DESTAQUE (#1393). As fileiras de
// addon ficavam no idioma do addon ate a pessoa abrir a ficha de cada titulo.
//
// O que este teste prova (respostas falsas, sem rede):
//   1. o titulo em foco ganha titulo, sinopse e logo do TMDB sem abrir a ficha,
//      e o fundo do catalogo fica;
//   2. repetir o pedido nao volta a rede;
//   3. o lote novo do addon (ingles de novo) sai ja traduzido, sem rede;
//   4. sem sinopse no idioma, o titulo original do TMDB nao entra;
//   5. falha nao repete o pedido;
//   6. foco e vizinhos saem com UMA revisao do catalogo, e o que ja estava
//      pronto sai mesmo quando o foco muda no meio do lote;
//   7. a gravacao do arquivo nao segura a trava que o fio de desenho pega;
//   8. em ingles, ou com texto e arte do TMDB desligados, nada acontece;
//   9. o logo que a Home ja escolheu e trocado pelo traduzido, so o do titulo;
//  10. o logo do addon guardado pelo Continuar nao dispensa o pedido ao TMDB, e
//      o Continuar nao desfaz depois o logo que veio;
//  11. com "Logo do addon", o logo do addon tambem sobrevive ao arranque.
//
//   bash tests/localizar_destaque.sh
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
static pthread_mutex_t *travaVista;   // locTrava, so quando o caso 7 liga
static int escritos, escritosComTrava;
static int fputcVigiado(int c, FILE *f) {
  if (travaVista) {
    escritos++;
    if (pthread_mutex_trylock(travaVista) == EBUSY) escritosComTrava++;
    else pthread_mutex_unlock(travaVista);
  }
  return putc(c, f);
}
#define fputc fputcVigiado
#include "artehero.h"
#define main detalheanime_main
#include "detalheanime.c"
#undef main

static void esperar(void) {
  int i;
  for (i = 0; i < 2000 && ldVivo; i++) usleep(5000);
  assert(!ldVivo);
}

static void item(CatItem *c, const char *imdb) {
  memset(c, 0, sizeof *c);
  snprintf(c->imdb, sizeof c->imdb, "%s", imdb);
  snprintf(c->tipo, sizeof c->tipo, "movie");
  snprintf(c->titulo, sizeof c->titulo, "English title");
  snprintf(c->sinopse, sizeof c->sinopse, "English plot.");
  snprintf(c->logo, sizeof c->logo, "https://a.test/en.png");
  snprintf(c->backdrop, sizeof c->backdrop, "https://a.test/fundo.jpg");
  c->poster[0] = 'x';
}

static void igualIngles(const CatItem *c) {
  assert(!strcmp(c->titulo, "English title"));
  assert(!strcmp(c->sinopse, "English plot."));
  assert(!strcmp(c->logo, "https://a.test/en.png"));
}

#define LOGO_PT "https://image.tmdb.org/t/p/w500/pt.png"
#define LOGO_PT_HERO "https://image.tmdb.org/t/p/w1280/pt.png"
#define LOGO_ADDON "https://a.test/en.png"

// Uma abertura nova: a memoria do cache some, o arquivo fica.
static void reabrir(void) { memset(locCache, 0, sizeof locCache); locDiscoLido = 0; }

static char sinopseNaRede[900];
static void verNaRede(const char *u) {
  if (strstr(u, "themoviedb")) snprintf(sinopseNaRede, sizeof sinopseNaRede, "%s", cat_item(0)->sinopse);
}

static void pedir(void) { int um[1] = { 0 }; desc_localizar_destaque(um, 1); esperar(); }

#define POSTER_PT "https://image.tmdb.org/t/p/w342/pt.jpg"
#define POSTER_FILME "https://image.tmdb.org/t/p/w342/filme.jpg"
#define POSTER_SERIE "https://image.tmdb.org/t/p/w342/serie.jpg"
static int estado, aquecimentos, optIn;
static int posterLigado(void) { return optIn && ajustes_tmdb_arte(); }
static int posterConhecido(const char *url) {
  return !strcmp(url, POSTER_PT) || !strcmp(url, POSTER_FILME) || !strcmp(url, POSTER_SERIE);
}
static int estadoPosterTeste(const char *url) {
  assert(posterConhecido(url));
  return estado;
}
int tex_poster_tmdb_pedir(const char *url, float largura) {
  assert(posterConhecido(url) && largura == 342.0f);
  aquecimentos++;
  return 1;
}

static const char *cartaz(const CatItem *c) {
  return posterprov_card_addon(c->origem, c->imdb, c->tmdb, c->tipo, c->poster);
}

static void testarCartazSerie(const CatItem *c) {
  const char *ep = "tt0000301:2:5";
  int antes = aquecimentos;
  posterprov_tmdb_guardar("series", "tt0000301", fakeIdioma, fakePerfilSessao, POSTER_PT);
  estado = 0;
  assert(posterprov_card_formato(c->origem, ep, 0, "series", c->backdrop, 1) == c->backdrop);
  assert(aquecimentos == antes);
  assert(posterprov_card_addon(c->origem, ep, 0, "series", c->poster) == c->poster);
  assert(aquecimentos == antes + optIn);
  estado = -1;
  assert(posterprov_card_formato(c->origem, ep, 0, "series", c->poster, 0) == c->poster);
  assert(aquecimentos == antes + optIn);
  estado = 1;
  const char *esperado = optIn ? POSTER_PT : c->poster;
  assert(!strcmp(posterprov_card_addon(c->origem, ep, 0, "series", c->poster), esperado));
  assert(!strcmp(posterprov_card_formato(c->origem, "tt0000301", 0, "series", c->poster, 0), esperado));
  assert(posterprov_card_formato(c->origem, ep, 0, "series", c->backdrop, 1) == c->backdrop);
  assert(posterprov_card_addon(c->origem, "tt0000301:extra", 0, "series", c->poster) == c->poster);
  posterprov_preferir_addon(1);
  assert(posterprov_card_formato(c->origem, ep, 0, "series", c->poster, 0) == c->poster);
  posterprov_preferir_addon(0);
}

static void testarCartaz(const CatItem *c) {
  int pedidos = nPedidos;
  posterprov_hook_estado(estadoPosterTeste);
  assert(cartaz(c) == c->poster);
  assert(aquecimentos == optIn);
  estado = -1;
  assert(cartaz(c) == c->poster && aquecimentos == optIn);
  estado = 1;
  if (optIn) {
    tmdbChave[0] = 0;
    assert(cartaz(c) == c->poster);
    desc_tmdb_definir("0123456789abcdef0123456789abcdef");
    fakeTmdbLigado = 0;
    assert(cartaz(c) == c->poster);
    fakeTmdbLigado = 1;
    optIn = 0;
    assert(cartaz(c) == c->poster);
    optIn = 1;
    assert(!strcmp(cartaz(c), POSTER_PT));
    fakeIdioma = "fr-FR";
    assert(cartaz(c) == c->poster);
    fakeIdioma = "pt-BR";
    fakePerfilSessao++;
    assert(cartaz(c) == c->poster);
    fakePerfilSessao--;
    assert(posterprov_card_addon(c->origem, "tt9999999", 0, c->tipo, c->poster) == c->poster);
    assert(posterprov_card_addon("", c->imdb, 0, c->tipo, c->poster) == c->poster);
    posterprov_preferir_addon(1);
    assert(cartaz(c) == c->poster);
    posterprov_preferir_addon(0);
    fakeTmdbArte = 0;
    assert(cartaz(c) == c->poster);
    fakeTmdbArte = 1;
    assert(!strcmp(cartaz(c), POSTER_PT));
  } else {
    assert(cartaz(c) == c->poster);
    // A resposta recebida sem opt-in nao publicou candidato.
    optIn = 1;
    assert(cartaz(c) == c->poster);
    optIn = 0;
  }
  assert(nPedidos == pedidos && !strcmp(c->poster, "https://a.test/original.jpg"));
  // Uma nova resposta sem correspondencia invalida o candidato do mesmo titulo.
  char tit[160], sin[900], logo[512];
  const char *anterior = tmdbFilme;
  tmdbFilme = "{\"overview\":\"Texto\",\"images\":{\"posters\":[]}}";
  assert(textoDoTmdb(c->tipo, c->imdb, tit, sizeof tit, sin, sizeof sin, logo, sizeof logo,
                     NULL, 0));
  assert(cartaz(c) == c->poster);
  tmdbFilme = anterior;
  testarCartazSerie(c);
  posterprov_hook_estado(NULL);
  printf("ok  cartaz local=%d, original preservado e sem candidato obsoleto\n", optIn);
}

int main(int argc, char **argv) {
  optIn = argc > 1 && !strcmp(argv[1], "--poster");
  desc_definir_poster_tmdb(posterLigado, posterprov_tmdb_guardar);
  posterprov_hook_tmdb(desc_poster_idioma, tex_poster_tmdb_pedir);
  static CatItem v[1];
  int antes;
  fakeMetaExterno = 0; fakeSoCinemeta = 0; fakeTmdbElenco = 0;
  fakeIdioma = "pt-BR"; fakeTmdbBasico = 1; fakeTmdbArte = 1;
  nFake = 0; nRotas = 0; addonMeta = 0; addonResp = NULL;
  desc_tmdb_definir("0123456789abcdef0123456789abcdef");
  tmdbFind = "{\"movie_results\":[{\"id\":278}]}";
  tmdbFilme = "{\"id\":278,\"title\":\"Titulo em portugues\",\"overview\":\"Sinopse em portugues.\","
              "\"images\":{\"logos\":[{\"iso_639_1\":\"pt\",\"file_path\":\"/pt.png\"}],"
              "\"posters\":[{\"iso_639_1\":\"en\",\"file_path\":\"/en.jpg\"},"
              "{\"iso_639_1\":\"pt\",\"file_path\":\"/pt.jpg\"}]}}";

  // O mesmo numero pode ser filme e serie. A serie sem resposta nao
  // bloqueia o filme vizinho, e nenhum dos dois passa pelo /find do IMDb.
  static CatItem linha[4];
  const char *ids[] = { "tmdb:278:1:2", "tmdb:278", "tmdb:t278", "tmdb:278x" };
  for (int i = 0; i < 4; i++) {
    item(&linha[i], ids[i]);
    strcpy(linha[i].origem, "org.addon");
  }
  strcpy(linha[0].tipo, "series");
  cat_definir_tudo(linha, 4, NULL, 0);
  desc_localizar_destaque((int[]){0, 1, 2, 3}, 4);
  esperar();
  assert(nPedidos == 2 && strstr(pedidos[0], "/tv/278?") && strstr(pedidos[1], "/movie/278?"));
  assert(strstr(pedidos[1], "language=pt-BR"));
  igualIngles(cat_item(0));
  igualIngles(cat_item(2));
  igualIngles(cat_item(3));
  assert(!strcmp(cat_item(1)->sinopse, "Sinopse em portugues."));
  assert(!strcmp(cat_item(1)->logo, LOGO_PT));
  posterprov_hook_estado(estadoPosterTeste);
  estado = 1;
  assert(!strcmp(cartaz(cat_item(1)), optIn ? POSTER_PT : "x"));
  posterprov_hook_estado(NULL);
  estado = 0;
  CatLocalizado atrasado = { .indice = 1, .imdb = "tmdb:278", .tipo = "series", .titulo = "Outra obra" };
  assert(!cat_aplicar_localizado_lote(&atrasado, 1));
  aplicarLocTexto(linha, 4);
  igualIngles(&linha[0]);
  assert(!strcmp(linha[1].sinopse, "Sinopse em portugues."));
  nPedidos = 0;

  // Filme e serie com o MESMO numero TMDB guardam candidatos separados: o id
  // normalizado dos dois e tmdb:279, entao so o tipo os distingue.
  rota("themoviedb.org/3/tv/279?",
       "{\"id\":279,\"name\":\"Serie localizada\",\"overview\":\"Sinopse da serie.\","
       "\"images\":{\"logos\":[],\"posters\":[{\"iso_639_1\":\"pt\",\"file_path\":\"/serie.jpg\"}]}}");
  rota("themoviedb.org/3/movie/279?",
       "{\"id\":279,\"title\":\"Filme localizado\",\"overview\":\"Sinopse do filme.\","
       "\"images\":{\"logos\":[],\"posters\":[{\"iso_639_1\":\"pt\",\"file_path\":\"/filme.jpg\"}]}}");
  static CatItem par[2];
  item(&par[0], "tmdb:279:1:2"); strcpy(par[0].tipo, "series"); strcpy(par[0].origem, "org.addon");
  item(&par[1], "tmdb:279"); strcpy(par[1].origem, "org.addon");
  cat_definir_tudo(par, 2, NULL, 0);
  desc_localizar_destaque((int[]){ 0, 1 }, 2);
  esperar();
  assert(nPedidos == 2 && strstr(pedidos[0], "/tv/279?") && strstr(pedidos[1], "/movie/279?"));
  assert(!strcmp(cat_item(0)->sinopse, "Sinopse da serie."));
  assert(!strcmp(cat_item(1)->sinopse, "Sinopse do filme."));
  posterprov_hook_estado(estadoPosterTeste);
  estado = 1;
  assert(!strcmp(cartaz(cat_item(0)), optIn ? POSTER_SERIE : "x"));
  assert(!strcmp(cartaz(cat_item(1)), optIn ? POSTER_FILME : "x"));
  posterprov_hook_estado(NULL);
  estado = 0;
  nPedidos = 0;

  item(&v[0], "tt0000201");
  strcpy(v[0].origem, "org.addon");
  strcpy(v[0].poster, "https://a.test/original.jpg");
  cat_definir_tudo(v, 1, NULL, 0);
  pedir();
  assert(nPedidos == 2);
  assert(strstr(pedidos[0], "/find/tt0000201?"));
  assert(strstr(pedidos[1], "/movie/278?"));
  assert(strstr(pedidos[1], "append_to_response=images&include_image_language=pt"));
  testarCartaz(cat_item(0));
  assert(!strcmp(cat_item(0)->titulo, "Titulo em portugues"));
  assert(!strcmp(cat_item(0)->sinopse, "Sinopse em portugues."));
  assert(!strcmp(cat_item(0)->logo, "https://image.tmdb.org/t/p/w500/pt.png"));
  assert(!strcmp(cat_item(0)->backdrop, "https://a.test/fundo.jpg"));
  puts("ok  titulo em foco traduzido sem abrir a ficha; fundo intacto");

  antes = nPedidos;
  pedir();
  assert(nPedidos == antes);
  puts("ok  repetir nao volta a rede");

  item(&v[0], "tt0000201");
  aplicarLocTexto(v, 1);
  assert(nPedidos == antes);
  assert(!strcmp(v[0].sinopse, "Sinopse em portugues."));
  assert(!strcmp(v[0].logo, "https://image.tmdb.org/t/p/w500/pt.png"));
  assert(!strcmp(v[0].backdrop, "https://a.test/fundo.jpg"));
  puts("ok  lote novo do addon ja sai traduzido");

  tmdbFilme = "{\"id\":278,\"title\":\"\xeb\x8d\x94 \xec\xa7\x80\",\"overview\":\"\",\"images\":{\"logos\":[]}}";
  item(&v[0], "tt0000202");
  cat_definir_tudo(v, 1, NULL, 0);
  pedir();
  igualIngles(cat_item(0));
  puts("ok  sem sinopse no idioma, o titulo original nao entra");

  tmdbFind = "{\"movie_results\":[]}";
  item(&v[0], "tt0000203");
  cat_definir_tudo(v, 1, NULL, 0);
  pedir();
  antes = nPedidos;
  pedir();
  igualIngles(cat_item(0));
  assert(nPedidos == antes);
  puts("ok  falha nao repete o pedido");

  { static CatItem w[4];
    int tres[3] = { 0, 1, 2 }, outro[1] = { 3 }, i;
    unsigned rev;
    char id[24];
    tmdbFind = "{\"movie_results\":[{\"id\":278}]}";
    tmdbFilme = "{\"id\":278,\"title\":\"Titulo em portugues\",\"overview\":\"Sinopse em portugues.\","
                "\"images\":{\"logos\":[{\"iso_639_1\":\"pt\",\"file_path\":\"/pt.png\"}]}}";
    for (i = 0; i < 4; i++) { snprintf(id, sizeof id, "tt000021%d", i); item(&w[i], id); }
    cat_definir_tudo(w, 4, NULL, 0);
    rev = cat_revisao_conteudo();
    desc_localizar_destaque(tres, 3); esperar();
    for (i = 0; i < 3; i++) assert(!strcmp(cat_item(i)->titulo, "Titulo em portugues"));
    igualIngles(cat_item(3));
    assert(cat_revisao_conteudo() == rev + 1);
    puts("ok  foco e vizinhos: uma revisao do catalogo");

    for (i = 0; i < 4; i++) { snprintf(id, sizeof id, "tt000022%d", i); item(&w[i], id); }
    cat_definir_tudo(w, 4, NULL, 0);
    antes = nPedidos;
    desc_localizar_destaque(tres, 3);
    for (i = 0; i < 2000 && nPedidos == antes; i++) usleep(1000);
    desc_localizar_destaque(outro, 1); esperar();
    assert(!strcmp(cat_item(0)->titulo, "Titulo em portugues"));
    assert(!strcmp(cat_item(3)->titulo, "Titulo em portugues"));
    puts("ok  foco que muda no meio do lote nao perde o texto pronto");
    antes = nPedidos; }

  { char dir[] = "/tmp/nuvio-loc-XXXXXX", arq[200], linha[2400];
    FILE *f;
    int linhas = 0;
    fakeDados = mkdtemp(dir); assert(fakeDados);
    travaVista = &locTrava; locSalvarDisco(); travaVista = NULL;
    assert(escritos > 0 && escritosComTrava == 0);
    snprintf(arq, sizeof arq, "%s/loc-texto.txt", dir);
    f = fopen(arq, "r"); assert(f);
    while (fgets(linha, sizeof linha, f)) linhas++;
    fclose(f);
    assert(linhas > 4);                       // identidade e os titulos traduzidos
    desc_loc_apagar();
    assert(access(arq, F_OK) != 0 && rmdir(dir) == 0);
    fakeDados = "";
    puts("ok  gravacao do arquivo fora da trava do cache"); }

  item(&v[0], "tt0000204");
  cat_definir_tudo(v, 1, NULL, 0);
  fakeIdioma = "en-US"; pedir();
  fakeIdioma = "pt-BR"; fakeTmdbBasico = fakeTmdbArte = 0; pedir();
  assert(nPedidos == antes);
  igualIngles(cat_item(0));
  puts("ok  ingles ou TMDB desligado: nada muda");
  { static CatItem w[2];
    const char *novo;
    fakeTmdbBasico = fakeTmdbArte = 1;
    item(&w[0], "tt0000231"); item(&w[1], "tt0000232");
    cat_definir_tudo(w, 2, NULL, 0);
    assert(!strcmp(artehero_logo_sessao_observar(cat_item(0)), LOGO_ADDON));
    assert(!artehero_logo_sessao_troca(cat_item(0)));
    { int dois[2] = { 0, 1 }; desc_localizar_destaque(dois, 2); esperar(); }
    assert(!strcmp(artehero_logo_sessao_observar(cat_item(0)), LOGO_ADDON));   // ate a textura chegar
    novo = artehero_logo_sessao_troca(cat_item(0));
    assert(novo && !strcmp(novo, LOGO_PT_HERO));
    assert(!artehero_logo_sessao_troca(cat_item(1)));                          // nao e o da tela
    artehero_logo_sessao_trocar(cat_item(0), novo);
    assert(!strcmp(artehero_logo_sessao_observar(cat_item(0)), LOGO_PT_HERO));
    assert(!artehero_logo_sessao_troca(cat_item(0)));
    puts("ok  o logo que a Home ja mostrava da lugar ao traduzido"); }

  { char dir[] = "/tmp/nuvio-loc-XXXXXX";
    CatItem cw;
    fakeDados = mkdtemp(dir); assert(fakeDados);
    addonMeta = 1; addonTipo = "/meta/movie/";
    tmdbFilme = "{\"id\":278,\"title\":\"Titulo em portugues\",\"overview\":\"Sinopse em portugues.\","
                "\"images\":{\"logos\":[{\"iso_639_1\":\"pt\",\"file_path\":\"/pt.png\"}],"
                "\"posters\":[{\"iso_639_1\":\"pt\",\"file_path\":\"/pt.jpg\"}]}}";
    addonResp = "{\"meta\":{\"id\":\"tt0000241\",\"type\":\"movie\",\"name\":\"Addon\",\"logo\":\"" LOGO_ADDON "\"}}";
    item(&v[0], "tt0000241");
    snprintf(v[0].logo, sizeof v[0].logo, "https://images.metahub.space/logo/medium/tt0000241/img");
    cat_definir_tudo(v, 1, NULL, 0);
    desc_localizar_indices((int[]){ 0 }, 1);
    while (locVivo) usleep(2000);
    assert(!strcmp(cat_item(0)->logo, LOGO_ADDON));             // #213: o do addon primeiro
    pedir();
    assert(!strcmp(cat_item(0)->logo, LOGO_PT));
    antes = nPedidos;
    pedir();
    assert(nPedidos == antes);
    puts("ok  logo do addon no cache nao dispensa o do idioma");

    // O texto que o Continuar guardou aparece antes de a rede responder pelo logo.
    item(&v[0], "tt0000243"); cat_definir_tudo(v, 1, NULL, 0);
    desc_localizar_indices((int[]){ 0 }, 1);
    while (locVivo) usleep(2000);
    item(&v[0], "tt0000243"); cat_definir_tudo(v, 1, NULL, 0);
    sinopseNaRede[0] = 0; pedidoMetaHook = verNaRede;
    pedir();
    pedidoMetaHook = NULL;
    assert(!strcmp(sinopseNaRede, "Sinopse em portugues.") && !strcmp(cat_item(0)->logo, LOGO_PT));
    puts("ok  o texto do cache nao espera o logo");

    // O logo que o Continuar trouxe tambem chega ao destaque que a Home mostra.
    addonResp = "{\"meta\":{\"id\":\"tt0000244\",\"type\":\"movie\",\"name\":\"Addon\",\"logo\":\"https://a.test/novo.png\"}}";
    item(&v[0], "tt0000244"); cat_definir_tudo(v, 1, NULL, 0);
    snprintf(v[0].logo, sizeof v[0].logo, "https://images.metahub.space/logo/medium/tt0000244/img");
    cat_definir_tudo(v, 1, NULL, 0);
    assert(artehero_logo_sessao_observar(cat_item(0)));
    desc_localizar_indices((int[]){ 0 }, 1);
    while (locVivo) usleep(2000);
    assert(!strcmp(cat_item(0)->logo, "https://a.test/novo.png") && artehero_logo_sessao_troca(cat_item(0)));
    puts("ok  o Continuar tambem avisa a Home do logo novo");
    item(&v[0], "tt0000241"); snprintf(v[0].logo, sizeof v[0].logo, "%s", LOGO_PT);
    snprintf(v[0].origem, sizeof v[0].origem, "org.addon");
    addonResp = "{\"meta\":{\"id\":\"tt0000241\",\"type\":\"movie\",\"name\":\"Addon\",\"logo\":\"" LOGO_ADDON "\"}}";

    reabrir();
    fakePerfilSessao++;       // simula o arranque: o candidato em posterprov expira
    cw = v[0];
    assert(aplicarLocCache(&cw, 1) == 1 && !strcmp(cw.logo, LOGO_PT));
    aplicarLocTexto(&cw, 1);  // sem rede: repoe o cartaz gravado com o texto
    posterprov_hook_estado(estadoPosterTeste);
    estado = 1;
    assert(!strcmp(cartaz(&cw), optIn ? POSTER_PT : "x"));
    posterprov_hook_estado(NULL);
    estado = 0;
    cat_definir_tudo(&cw, 1, NULL, 0);
    desc_localizar_indices((int[]){ 0 }, 1);                    // a rede refaz uma vez por sessao
    while (locVivo) usleep(2000);
    assert(!strcmp(cat_item(0)->logo, LOGO_PT));
    antes = nPedidos;
    pedir();
    assert(nPedidos == antes && !strcmp(cat_item(0)->logo, LOGO_PT));
    puts("ok  o Continuar nao desfaz o logo do idioma, nem noutra abertura");

    { const char *comLogo = tmdbFilme;
      tmdbFilme = "{\"id\":278,\"title\":\"Titulo em portugues\",\"overview\":\"Sinopse em portugues.\",\"images\":{\"logos\":[]}}";
      item(&v[0], "tt0000242");
      v[0].logo[0] = 0;
      cat_definir_tudo(v, 1, NULL, 0);
      desc_localizar_indices((int[]){ 0 }, 1);
      while (locVivo) usleep(2000);
      antes = nPedidos;
      pedir();
      assert(nPedidos > antes && !strcmp(cat_item(0)->logo, LOGO_ADDON));
      antes = nPedidos;
      pedir();
      assert(nPedidos == antes);
      tmdbFilme = comLogo; }
    puts("ok  TMDB sem logo no idioma: o do addon fica, e o pedido nao se repete");
    addonMeta = 0; addonResp = NULL;   // daqui em diante, so o addon da fileira

    fakeLogoAddon = 1;
    item(&v[0], "tt0000251");
    snprintf(v[0].origem, sizeof v[0].origem, "org.addon");
    cat_definir_tudo(v, 1, NULL, 0);
    pedir();
    assert(!strcmp(cat_item(0)->sinopse, "Sinopse em portugues.") && !strcmp(cat_item(0)->logo, LOGO_ADDON));
    reabrir();
    cat_definir_tudo(v, 1, NULL, 0);
    assert(desc_localizar_catalogo_cache() == 1);
    assert(!strcmp(cat_item(0)->sinopse, "Sinopse em portugues.") && !strcmp(cat_item(0)->logo, LOGO_ADDON));
    item(&v[0], "tt0000251");                                   // sem logo proprio: o do TMDB serve
    snprintf(v[0].origem, sizeof v[0].origem, "org.addon");
    v[0].logo[0] = 0;
    cat_definir_tudo(v, 1, NULL, 0);
    assert(desc_localizar_catalogo_cache() == 1 && !strcmp(cat_item(0)->logo, LOGO_PT));
    fakeLogoAddon = 0;
    { char limpa[64]; snprintf(limpa, sizeof limpa, "rm -rf '%s'", dir); assert(system(limpa) == 0); }
    fakeDados = "";
    puts("ok  com \"Logo do addon\", o arranque tambem mantem o dele"); }
  puts("localizar_destaque: PASS");
  return 0;
}
