// Reinicio com metadados localizados (#1212): abrir o detalhe em um idioma nao
// ingles traduz o item na memoria, mas o cache do catalogo continua sendo o da
// rede (ingles). Sem gravar esse texto/arte no cache localizado, a Home volta
// em ingles a cada abertura ate o detalhe ser aberto de novo.
//
//   bash tests/localizar_restart.sh
#define main detalheanime_main
#include "detalheanime.c"
#undef main

void nv_cat_teste_antes_trava(void) {}

static void limparLoc(void) {
  memset(locCache, 0, sizeof locCache);
  locProx = 0;
  __atomic_store_n(&locDiscoLido, 0, __ATOMIC_RELEASE);
}

int main(void) {
  char dir[NVT_MAX], arq[700];
  CatItem original;
  nvt_set(dir, sizeof dir, "/nuvio-loc-restart-XXXXXX");
  assert(mkdtemp(dir));
  fakeDados = dir;
  fakePerfil = 1;
  fakeMetaExterno = 0;
  fakeSoCinemeta = 0;
  fakeIdioma = "ar-SA";
  fakeTmdbBasico = 1;
  fakeTmdbArte = 1;
  fakeTmdbElenco = 0;
  nFake = 0; nRotas = 0; addonMeta = 0; addonResp = NULL;
  limparCacheMeta();
  limparLoc();
  desc_tmdb_definir("0123456789abcdef0123456789abcdef");
  tmdbFind = "{\"movie_results\":[{\"id\":278}]}";
  tmdbFilme =
    "{\"id\":278,\"title\":\"فيلم الاختبار\",\"overview\":\"وصف عربي للفيلم.\","
    "\"images\":{\"logos\":[{\"iso_639_1\":\"ar\",\"file_path\":\"/ar.png\"}]}}";

  memset(&original, 0, sizeof original);
  snprintf(original.imdb, sizeof original.imdb, "tt0000178");
  snprintf(original.tipo, sizeof original.tipo, "movie");
  snprintf(original.titulo, sizeof original.titulo, "Movie Without Cast");
  snprintf(original.sinopse, sizeof original.sinopse, "English plot.");
  snprintf(original.logo, sizeof original.logo,
           "https://images.metahub.space/logo/medium/tt0000178/img");
  original.poster[0] = 'x';
  // Entrada anterior do Continuar com fundo proprio: a fusao da ficha nao
  // pode apagar essa arte ao acrescentar titulo/sinopse/logo.
  locGuardar("movie/tt0000178/ar-SA/0/11", "", "", "",
             "https://img.test/fundo-cw.jpg", "", 1, LOC_LOGO_ADDON);
  cat_definir_tudo(&original, 1, NULL, 0);
  abrir();

  assert(pediu("language=ar-SA"));
  assert(!strcmp(cat_item(0)->titulo, "فيلم الاختبار"));
  assert(!strcmp(cat_item(0)->sinopse, "وصف عربي للفيلم."));
  assert(!strcmp(cat_item(0)->logo, "https://image.tmdb.org/t/p/w500/ar.png"));
  snprintf(arq, sizeof arq, "%s/loc-texto.txt", dir);
  FILE *f = fopen(arq, "r");
  if (!f) {
    fputs("FALHOU: detalhe localizado nao foi para loc-texto.txt\n", stderr);
    return 1;
  }
  fclose(f);

  // Nova abertura: memoria de trabalho zerada, catalogo lido do cache em
  // ingles e nenhuma rede. O texto/arte localizados precisam pintar já aqui.
  limparLoc();
  nPedidos = 0;
  cat_definir_tudo(&original, 1, NULL, 0);
  assert(desc_localizar_catalogo_cache() == 1);
  assert(nPedidos == 0);
  assert(!strcmp(cat_item(0)->titulo, "فيلم الاختبار"));
  assert(!strcmp(cat_item(0)->sinopse, "وصف عربي للفيلم."));
  assert(!strcmp(cat_item(0)->logo, "https://image.tmdb.org/t/p/w500/ar.png"));
  assert(!strcmp(cat_item(0)->backdrop, "https://img.test/fundo-cw.jpg"));

  // Desligou "Titulo e sinopse"/"Arte localizada" depois de abrir a ficha:
  // a mesma entrada nao pode voltar do disco no reinicio seguinte.
  fakeTmdbBasico = 0;
  fakeTmdbArte = 0;
  limparLoc();
  cat_definir_tudo(&original, 1, NULL, 0);
  assert(desc_localizar_catalogo_cache() == 0);
  assert(!strcmp(cat_item(0)->titulo, "Movie Without Cast"));
  assert(!strcmp(cat_item(0)->sinopse, "English plot."));

  // So a arte foi desligada: o texto gravado continua valendo; o logo nao.
  fakeTmdbBasico = 1;
  fakeTmdbArte = 0;
  limparLoc();
  cat_definir_tudo(&original, 1, NULL, 0);
  assert(desc_localizar_catalogo_cache() == 1);
  assert(!strcmp(cat_item(0)->titulo, "فيلم الاختبار"));
  assert(!strcmp(cat_item(0)->sinopse, "وصف عربي للفيلم."));
  assert(!strcmp(cat_item(0)->logo,
                "https://images.metahub.space/logo/medium/tt0000178/img"));

  // So o texto foi desligado: o logo gravado continua valendo; o texto nao.
  fakeTmdbBasico = 0;
  fakeTmdbArte = 1;
  limparLoc();
  cat_definir_tudo(&original, 1, NULL, 0);
  assert(desc_localizar_catalogo_cache() == 1);
  assert(!strcmp(cat_item(0)->titulo, "Movie Without Cast"));
  assert(!strcmp(cat_item(0)->sinopse, "English plot."));
  assert(!strcmp(cat_item(0)->logo, "https://image.tmdb.org/t/p/w500/ar.png"));

  // Com so a arte desligada, a traducao gravada com o texto ligado tem
  // prioridade sobre um texto de addon gravado quando o texto estava desligado.
  fakeTmdbBasico = 1;
  fakeTmdbArte = 0;
  limparLoc();
  locGuardar("movie/tt0000178/ar-SA/0/01", "عنوان الإضافة", "وصف الإضافة.",
             "", "", "", 1, LOC_LOGO_ADDON);
  locGuardar("movie/tt0000178/ar-SA/0/11", "عنوان TMDB", "وصف TMDB.",
             "", "", "", 1, LOC_LOGO_ADDON);
  cat_definir_tudo(&original, 1, NULL, 0);
  assert(desc_localizar_catalogo_cache() == 1);
  assert(!strcmp(cat_item(0)->titulo, "عنوان TMDB"));
  assert(!strcmp(cat_item(0)->sinopse, "وصف TMDB."));
  fakeTmdbBasico = 1;
  fakeTmdbArte = 1;

  // A ficha localizada do addon tambem entra: sem TMDB, o texto ja e trocado
  // antes da cauda de arte e a diferenca contra o catalogo em ingles basta.
  limparCacheMeta();
  limparLoc();
  tmdbChave[0] = 0;
  fakeMetaExterno = 1;
  addonMeta = 1;
  addonTipo = "/movie/";
  addonResp = "{\"meta\":{\"id\":\"tt0111161\",\"type\":\"movie\","
              "\"name\":\"فيلم الإضافة\",\"description\":\"وصف الإضافة.\","
              "\"logo\":\"https://img.test/addon-ar-logo.png\","
              "\"background\":\"https://img.test/addon-fundo.jpg\",\"videos\":[]}}";
  memset(&original, 0, sizeof original);
  snprintf(original.imdb, sizeof original.imdb, "tt0111161");
  snprintf(original.tipo, sizeof original.tipo, "movie");
  snprintf(original.titulo, sizeof original.titulo, "The Shawshank Redemption");
  original.poster[0] = 'x';
  cat_definir_tudo(&original, 1, NULL, 0);
  abrir();
  assert(!strcmp(cat_item(0)->titulo, "فيلم الإضافة"));
  assert(!strcmp(cat_item(0)->sinopse, "وصف الإضافة."));
  // Na MESMA sessao a entrada criada pela ficha nao finge ser a resposta
  // completa do Continuar: a proxima localizacao ainda busca a arte do addon.
  { char lt[160], ls[900], ll[512], lf[512];
    nPedidos = 0;
    assert(localizarTexto("movie", "tt0111161", lt, sizeof lt, ls, sizeof ls,
                          ll, sizeof ll, lf, sizeof lf));
    assert(!strcmp(lf, "https://img.test/addon-fundo.jpg")); }
  limparLoc();
  nPedidos = 0;
  cat_definir_tudo(&original, 1, NULL, 0);
  assert(desc_localizar_catalogo_cache() == 1);
  assert(nPedidos == 0);
  assert(!strcmp(cat_item(0)->titulo, "فيلم الإضافة"));
  assert(!strcmp(cat_item(0)->sinopse, "وصف الإضافة."));
  puts("ok  ficha localizada do addon tambem sobrevive ao reinicio");

  // Tipo incerto ("anime") que o /meta resolve como filme: a ficha grava com
  // o tipo resolvido, mas o cache do catalogo do reinicio ainda tem "anime".
  limparCacheMeta();
  limparLoc();
  fakeMetaExterno = 0;
  addonMeta = 0;
  addonResp = NULL;
  desc_tmdb_definir("0123456789abcdef0123456789abcdef");
  fakeTmdbBasico = 1;
  fakeTmdbArte = 1;
  cineSerie = "{\"meta\":{\"id\":\"tt13293588\",\"type\":\"series\","
              "\"name\":\"Mushoku Tensei\",\"videos\":[]}}";
  memset(&original, 0, sizeof original);
  snprintf(original.imdb, sizeof original.imdb, "tt13293588");
  snprintf(original.tipo, sizeof original.tipo, "anime");
  snprintf(original.titulo, sizeof original.titulo, "My Way Home");
  snprintf(original.sinopse, sizeof original.sinopse, "English uncertain plot.");
  original.poster[0] = 'x';
  cat_definir_tudo(&original, 1, NULL, 0);
  abrir();
  assert(pediu("/meta/series/tt13293588.json"));
  assert(pediu("/meta/movie/tt13293588.json"));
  assert(!strcmp(cat_item(0)->tipo, "movie"));
  assert(!strcmp(cat_item(0)->titulo, "فيلم الاختبار"));
  limparLoc();
  nPedidos = 0;
  cat_definir_tudo(&original, 1, NULL, 0);
  assert(desc_localizar_catalogo_cache() == 1);
  assert(nPedidos == 0);
  assert(!strcmp(cat_item(0)->titulo, "فيلم الاختبار"));
  puts("ok  tipo incerto resolvido como filme tambem sobrevive ao reinicio");

  // TMDB com titulo mas sem overview: o addon preferido completa a sinopse na
  // ficha. A atualizacao do Continuar nao pode gravar essa sinopse como vazia.
  limparCacheMeta();
  limparLoc();
  fakeMetaExterno = 1;
  addonMeta = 1;
  addonTipo = "/movie/";
  addonResp = "{\"meta\":{\"id\":\"tt0000179\",\"type\":\"movie\","
              "\"name\":\"عنوان الإضافة\",\"description\":\"وصف الإضافة الكامل.\",\"videos\":[]}}";
  tmdbFilme = "{\"id\":278,\"title\":\"عنوان TMDB فقط\",\"overview\":\"\"}";
  rota("v3-cinemeta.strem.io/meta/movie/tt0000179.json",
       "{\"meta\":{\"id\":\"tt0000179\",\"type\":\"movie\",\"name\":\"Partial Movie\",\"videos\":[]}}");
  snprintf(tmdbChave, sizeof tmdbChave, "%s", "0123456789abcdef0123456789abcdef");
  memset(&original, 0, sizeof original);
  snprintf(original.imdb, sizeof original.imdb, "tt0000179");
  snprintf(original.tipo, sizeof original.tipo, "movie");
  snprintf(original.titulo, sizeof original.titulo, "The Shawshank Redemption");
  original.poster[0] = 'x';
  cat_definir_tudo(&original, 1, NULL, 0);
  abrir();
  assert(!strcmp(cat_item(0)->titulo, "عنوان TMDB فقط"));
  assert(!strcmp(cat_item(0)->sinopse, "وصف الإضافة الكامل."));
  { char lt[160], ls[900], ll[512], lf[512];
    assert(localizarTexto("movie", "tt0000179", lt, sizeof lt, ls, sizeof ls,
                          ll, sizeof ll, lf, sizeof lf));
    assert(!strcmp(lt, "عنوان TMDB فقط"));
    assert(!strcmp(ls, "وصف الإضافة الكامل.")); }
  limparLoc();
  nPedidos = 0;
  cat_definir_tudo(&original, 1, NULL, 0);
  assert(desc_localizar_catalogo_cache() == 1);
  assert(nPedidos == 0);
  assert(!strcmp(cat_item(0)->titulo, "عنوان TMDB فقط"));
  assert(!strcmp(cat_item(0)->sinopse, "وصف الإضافة الكامل."));
  puts("ok  atualizacao parcial do Continuar nao apaga a sinopse do addon");

  puts("localizar_restart: PASS");
  desc_loc_apagar();
  rmdir(dir);
  fakeDados = "";
  return 0;
}
