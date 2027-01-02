// ligar: -Wl,--wrap=desc_chave_tmdb -Wl,--wrap=desc_estudio_total -Wl,--wrap=desc_vertudo_carregando -Wl,--wrap=desc_vertudo_erro -Wl,--wrap=desc_vertudo_fim -Wl,--wrap=desc_vertudo_fonte_desde -Wl,--wrap=desc_vertudo_item -Wl,--wrap=desc_vertudo_item_bruto -Wl,--wrap=desc_vertudo_mais -Wl,--wrap=desc_vertudo_n -Wl,--wrap=desc_vertudo_n_bruto -Wl,--wrap=desc_vertudo_pagina -Wl,--wrap=desc_vertudo_revisao -Wl,--wrap=desc_vertudo_servidor_total
// Cinema B · todas as telas do FILME (Blade Runner 2049, 56% visto) pelo fluxo
// de producao, com os mesmos dados das pranchas CF do Fluxo02.pen, para
// comparar lado a lado. Abre o detalhe com detail_abrir, anda com as teclas e
// grava um PNG 1920 x 1080 por estado (<specId>.png). Sem rede nem conta.
// Uso: bash tests/cinemab_filme_shot.sh <dir de saida>   (CB_SO=<parte> so aquela)
#include "cb_shot_comum.h"
#include "cb_estudio_fix.h"

#define ID "tt1856101"

static void abrir(void) {
  CatItem ci = { 0 };
  snprintf(ci.imdb, sizeof ci.imdb, "%s", ID); ci.tmdb = 335984;
  strcpy(ci.tipo, "movie"); strcpy(ci.titulo, "Blade Runner 2049");
  strcpy(ci.genero, "Ficção científica · Drama"); strcpy(ci.meta, "2017");
  strcpy(ci.classificacao, "14");
  strcpy(ci.direcao, "Denis Villeneuve");
  strcpy(ci.sinopse, "Trinta anos após os acontecimentos do primeiro filme, um novo blade runner, o oficial K da polícia de Los Angeles, desenterra um segredo há muito enterrado que tem o potencial de mergulhar o que resta da sociedade no caos. A descoberta de K o leva a uma busca para encontrar Rick Deckard, um ex-blade runner do LAPD que está desaparecido há 30 anos.");
  arq(ci.backdrop, sizeof ci.backdrop, "fundo-hero.jpg");
  arq(ci.backdropCatalogo, sizeof ci.backdropCatalogo, "fundo-hero.jpg");
  arq(ci.poster, sizeof ci.poster, "filmografia-poster-blade-runner-2049.jpg");
  arq(ci.logo, sizeof ci.logo, "logo-pt-laranja.png");
  { const char *nomes[] = { "Ryan Gosling", "Harrison Ford", "Ana de Armas", "Dave Bautista", "Sylvia Hoeks", "Robin Wright", "Mackenzie Davis", "Jared Leto", "Edward James Olmos", "Carla Juri" };
    const char *papeis[] = { "K", "Rick Deckard", "Joi", "Sapper Morton", "Luv", "Tenente Joshi", "Mariette", "Niander Wallace", "Gaff", "Ana Stelline" };
    const char *fotos[] = { "elenco-gosling-grande.jpg", "elenco-ford.jpg", "elenco-armas.jpg", "elenco-bautista.jpg",
                            "elenco-hoeks.jpg", "elenco-wright.jpg", "elenco-davis.jpg", "elenco-leto.jpg", "", "" };
    ci.nElenco = 10;
    for (int i = 0; i < 10; i++) {
      snprintf(ci.elenco[i].nome, sizeof ci.elenco[i].nome, "%s", nomes[i]);
      snprintf(ci.elenco[i].papel, sizeof ci.elenco[i].papel, "%s", papeis[i]);
      snprintf(ci.elenco[i].foto, sizeof ci.elenco[i].foto, "%s", arqs(fotos[i]));
      ci.elenco[i].tmdb = 30614 + i;
    } }
  ci.nota = 76; ci.progresso = 56; ci.restanteMin = 72;
  cat_definir_tudo(&ci, 1, NULL, 0);
  { const char *f[] = { "fundo-aval.jpg", "fundo-sobre.jpg", "fundo-elenco.jpg", "fundo-resenhas.jpg", "fundo-citacoes.jpg", "fundo-detalhes.jpg", "colecao-fundo.jpg" };
    const char *p[7];
    for (int i = 0; i < 7; i++) { p[i] = arqs(f[i]); }
    cbartes_shot(cat_item(0), p, 7); }
  { char c[100], t[2000]; size_t k;
    snprintf(c, sizeof c, "frases-%s.txt", ID);
    k = (size_t)snprintf(t, sizeof t, "# nuvio seriefrases v1\n%lld\tBlade Runner 2049\t0\n"
             "Q\tNiander Wallace\tFazemos anjos a serviço da civilização.\n"
             "Q\tK\tEu sempre disse a mim mesmo que não era real.\n"
             "Q\tRick Deckard\tÀs vezes, para amar alguém, você precisa ser um estranho.\n", (long long)time(NULL));
    for (int i = 0; i < 9; i++) k += (size_t)snprintf(t + k, sizeof t - k, "Q\tJoi\tFala de apoio número %d.\n", i + 4);
    assert(dados_gravar_leve(c, t)); }
  { const char *nomes[] = { "2049", "Sapper's Tree", "Flight to LAPD", "Summer Wind", "Rain", "Wallace", "Memory", "Mesa",
                            "Orphanage", "Furnace", "Someone Lived", "Joi", "Pink Building", "Hijack", "That's Why We Believe", "Her Eyes Were Green",
                            "Sea Wall", "All the Best Memories Are Hers", "Tears in the Rain", "Blade Runner", "Suspicious Minds", "Can't Help Falling in Love", "One for My Baby", "Almost Human" };
    char capa[256], json[9000];
    size_t off;
    arq(capa, sizeof capa, "capa-trilha-1000.jpg");
    off = (size_t)snprintf(json, sizeof json, "{\"album\":{\"titulo\":\"Blade Runner 2049 (Original Motion Picture Soundtrack)\",\"artista\":\"Hans Zimmer & Benjamin Wallfisch\",\"capa\":\"%s\"},\"faixas\":[", capa);
    for (int i = 0; i < 24; i++)
      off += (size_t)snprintf(json + off, sizeof json - off, "%s{\"n\":%d,\"titulo\":\"%s\",\"artista\":\"%s\",\"dur\":%d,\"previa\":\"https://example.invalid/b.m4a\",\"arte\":\"%s\"}",
                              i ? "," : "", i + 1, nomes[i], i == 3 ? "Frank Sinatra" : "Hans Zimmer & Benjamin Wallfisch",
                              (int[]){ 216, 96, 107, 174 }[i < 4 ? i : 0] + (i >= 4 ? i : 0), capa);
    snprintf(json + off, sizeof json - off, "]}");
    assert(mus_shot_publicar(ID, 0, json)); }
  const HomeItem origem = { 0 };
  detail_abrir(&origem);
  { const char *tr[10] = { "Official Trailer", "Trailer 2", "“2036: Nexus Dawn” Short", "Trailer Tease", "“2048: Nowhere to Run” Short", "Bastidores 1", "Bastidores 2", "Bastidores 3", "Bastidores 4", "Bastidores 5" };
    const char *f[10] = { "fundo-trailers.jpg", "trailer-dZOaI_Fn5o4.jpg", "trailer-UgsS3nhRRzQ.jpg", "trailer-JUgbntoMyW8.jpg", "trailer-gCcx85zbxz4.jpg", "trailer-xGwe7D0RKWc.jpg", "", "", "", "" };
    const char *mini[10];
    static char com[6000];
    size_t k;
    for (int i = 0; i < 10; i++) mini[i] = arqs(f[i]);
    extras_shot_titulo(ID, NULL, 0, tr, 10, 0, 0);
    k = (size_t)snprintf(com, sizeof com, "[{\"id\":517593,\"username\":\"kreetchy\",\"language\":\"en\",\"created_at\":\"2026-12-05T12:00:00Z\",\"comment\":\"%s\",\"likes\":37,\"replies\":4,\"user_rating\":10},"
      "{\"id\":517594,\"username\":\"mayer\",\"language\":\"en\",\"created_at\":\"2026-11-30T12:00:00Z\",\"comment\":\"A slow, gorgeous sequel that earns its runtime.\",\"likes\":12,\"user_rating\":8}",
      "Roger Deakins' cinematography is absolutely breathtaking. Every frame looks like a futuristic painting, from the enormous holograms to the deserted orange landscapes of Las Vegas.\\n\\n"
      "Villeneuve takes his time, and that patience is the point. The film lets silence and scale do the work: K walking through a dead city, the snow on the steps, the hum of Zimmer and Wallfisch's score filling every empty space.\\n\\n"
      "Ryan Gosling gives a quiet, wounded performance that grows on you. His scenes with Ana de Armas are the emotional core — a love story between two people who may not be people at all, and the film never makes that cheap.\\n\\n"
      "Harrison Ford's return could have been fan service, but it arrives late and lands hard. The questions the first film left open are answered just enough, and new ones replace them.\\n\\n"
      "It is long, and some viewers will feel every minute of the 2h44. I didn't. This is one of those rare sequels that earns its existence and expands its world instead of repeating it.\\n\\n"
      "The production design is just as strong. Wallace's golden rooms, the orphanage of scrap, the endless grey farms: each place says something about who owns this world and who is left to work in it.\\n\\n"
      "If you loved the original for its mood rather than its plot, this is the sequel you were hoping for. If you wanted an action film, you may leave frustrated.");
    for (int i = 0; i < 13; i++) k += (size_t)snprintf(com + k, sizeof com - k, ",{\"id\":%d,\"username\":\"leitor%d\",\"language\":\"en\",\"created_at\":\"2026-11-01T12:00:00Z\",\"comment\":\"Short note.\",\"likes\":1,\"user_rating\":7}", 517600 + i, i + 1);
    snprintf(com + k, sizeof com - k, "]");
    extras_shot_conteudo(ID, com, mini);
    extras_shot_ficha(ID,
      "{\"videos\":{\"results\":[{\"name\":\"Official Trailer\",\"key\":\"bbbbbbbbbb1\",\"site\":\"YouTube\",\"type\":\"Trailer\",\"official\":true,\"iso_639_1\":\"en\",\"published_at\":\"2017-05-08T14:00:00.000Z\"}]}}");
    { const char *colT[] = { "Blade Runner: O Caçador de Andróides", "Blade Runner 2049" }, *colA[] = { "1982", "2017" };
      const char *colS[] = { "O homem fabricou o seu igual... e agora ele é um problema.", "Trinta anos após os acontecimentos do primeiro filme, um novo blade runner, o oficial K da polícia de Los Angeles, desenterra um segredo há muito enterrado que tem o potencial de mergulhar…" };
      const char *colP[2]; const int colN[] = { 79, 76 }, colM[] = { 117, 164 }; const long colId[] = { 78, 335984 };
      const char *estN[] = { "Alcon Entertainment", "Columbia Pictures", "Scott Free Productions", "Torridon Films", "16:14 Entertainment", "Bud Yorkin Productions" };
      const char *estF[] = { "produtora-alcon-recorte.png", "produtora-columbia.png", "produtora-scottfree.png", "produtora-torridon-branco.png", "produtora-1614-recorte.png", "" };
      const char *estL[6]; const long estId[] = { 1088, 5, 1645, 82819, 108270, 9937 };
      const int notaF[] = { EX_IMDB, EX_TOMATOES, EX_METACRITIC, EX_AUDIENCE, EX_TMDB }, notaV[] = { 80, 880, 810, 890, 760 };
      colP[0] = arqs("colecao-poster-78.jpg");
      colP[1] = arqs("filmografia-poster-blade-runner-2049.jpg");
      
      for (int i = 0; i < 6; i++) estL[i] = arqs(estF[i]);
      ExShotFilme fi = { .paises = "Canadá, Reino Unido, EUA", .cert = "14", .certPais = "BR", .lanc = "2017-10-05",
                         .idiomaOrig = "en", .frase = "A chave para o futuro é finalmente desenterrada.",
                         .roteiro = "Hampton Fancher, Michael Green", .musica = "Hans Zimmer, Benjamin Wallfisch",
                         .orcamento = 150e6, .bilheteria = 259e6, .dur = 164,
                         .colNome = "Blade Runner: Coleção", .colCapa = arqs("colecao-capa.jpg"), .colFundo = arqs("colecao-fundo.jpg"),
                         .colSinopse = "Uma série de filmes de ficção cientifica neo-noir americana em uma distópica Los Angeles, retratando um futuro em que humanos sintéticos, conhecidos como replicantes, são bioengenharia da poderosa Tyrell Corporation, para trabalhar em colônias fora do mundo.",
                         .nCol = 2, .colTitulo = colT, .colAno = colA, .colPoster = colP, .colSinopseParte = colS,
                         .colNota = colN, .colMin = colM, .colTmdb = colId,
                         .nEst = 6, .estNome = estN, .estLogo = estL, .estTmdb = estId,
                         .nNotas = 5, .notaFonte = notaF, .notaValor = notaV };
      extras_shot_filme(ID, &fi); }
    { const char *t[] = { "Upgrade: Atualização", "A Batalha de Riddick", "Monstros do Homem", "Chappie", "O Exterminador do Futuro: A Salvação", "RoboCop 2", "Impostor", "O Exterminador do Futuro", "Titulo 9", "Titulo 10", "Titulo 11", "Titulo 12" };
      const char *a[] = { "2018", "2004", "2020", "2015", "2009", "1990", "2001", "1984", "2001", "2002", "2003", "2004" };
      const char *f[] = { "relacionado-poster-500664-upgrade-atualizacao.jpg", "relacionado-poster-2789-a-batalha-de-riddick.jpg", "relacionado-poster-733317-monstros-do-homem.jpg",
                          "relacionado-poster-198184-chappie.jpg", "relacionado-poster-534-o-exterminador-do-futuro-a-salvacao.jpg", "relacionado-poster-5549-robocop-2.jpg",
                          "relacionado-poster-4965-impostor.jpg", "relacionado-poster-218-o-exterminador-do-futuro.jpg", "", "", "", "" };
      const char *p[12];
      for (int i = 0; i < 12; i++) p[i] = arqs(f[i]);
      extras_shot_relacionados(t, a, p, 12); } }
  { const char *imgs[] = { "fundo-hero.jpg", "logo-pt-laranja.png", "fundo-aval.jpg", "elenco-gosling-grande.jpg", "capa-trilha-1000.jpg", "colecao-fundo.jpg" };
    CONF(carregar(imgs, 6), "arte de Blade Runner 2049 carregada"); }
  for (int i = 0; i < 240 && !detail_assentado(); i++) quadros(1);
  assentar();
  CONF(detail_assentado() && cbAtivo(), "Cinema B aberto pelo fluxo de producao");
}
static int quer(const char *p) { const char *s = getenv("CB_SO"); return !s || strstr(s, p) != NULL; }
static void ok(void) { tecla(SDLK_RETURN); }
static void vai(SDL_Keycode k, int n) { while (n-- > 0) { tecla(k); quadros(12); } }

int main(int argc, char **argv) {
  shJuntos = 1;
  shot_iniciar(argc, argv, "CE470B");
  abrir();
  if (quer("hero")) {
    // A prancha do hero traz a sinopse resumida; as outras secoes, a inteira.
    CatItem *cx = (CatItem *)cat_item(0);
    static char inteira[sizeof cx->sinopse];
    memcpy(inteira, cx->sinopse, sizeof inteira);
    strcpy(cx->sinopse, "Trinta anos após os acontecimentos do primeiro filme, um novo blade runner, o oficial K da polícia de Los Angeles, desenterra um segredo há muito enterrado que pode mergulhar o que resta da sociedade no caos.");
    assentar(); gravar("CF-01_S0qpxJ");
    memcpy(cx->sinopse, inteira, sizeof inteira);
  }
  if (quer("prog")) { CONF(ir_secao(CB_PROG), "Progresso"); assentar(); gravar("CF-02_IiIUs"); }
  if (quer("aval")) { CONF(ir_secao(CB_AVAL), "Avaliacoes"); assentar(); gravar("CF-03_XQLF1"); }
  if (quer("sobre")) { CONF(ir_secao(CB_SOBRE), "Sobre"); assentar(); gravar("CF-04_nNJFD"); }
  if (quer("elenco")) { CONF(ir_secao(CB_ELENCO), "Elenco"); assentar(); gravar("CF-05_NYsxa"); }
  if (quer("col")) {
    CONF(ir_secao(CB_COL), "Colecao"); assentar(); gravar("CF-12_XI03p");
    tecla(SDLK_RIGHT); assentar(); assentar(); gravar("CF-12_outro"); tecla(SDLK_LEFT); assentar();
    tecla(SDLK_UP); assentar(); ok(); assentar(); assentar(); gravar("CF-13_OFHVl"); tecla(SDLK_ESCAPE); assentar();
  }
  if (quer("trail")) { CONF(ir_secao(CB_TRAIL), "Trailers");
    trailer_teste_falso(1); shVideoDur = 151; shVideoPos = 29; cbTrAbrir("falso", TRF_YOUTUBE, 0, 0); assentar();
    arq(shFundoVideo, sizeof shFundoVideo, "fundo-trailers.jpg"); gravar("CF-15_rtLxj");
    shFundoVideo[0] = 0; cbTrFechar(); trailer_teste_falso(-1); assentar(); }
  if (quer("musica")) { CONF(ir_secao(CB_MUSICA), "Musica"); shPrevia = 12.0; assentar(); gravar("CF-16_XjC19"); shPrevia = -1.0; }
  if (quer("resen")) {
    CONF(ir_secao(CB_RESEN), "Resenhas"); gravar("CF-17_qN4h1");
    ok(); assentar(); gravar("CF-17b_R9cy40"); tecla(SDLK_ESCAPE); assentar();
    vai(SDLK_RIGHT, 2); shTrakt = 1; ok(); assentar(); cbRwNota = 9; assentar(); gravar("CF-17c_n5m1P"); tecla(SDLK_ESCAPE); assentar(); shTrakt = 0;
  }
  if (quer("cit")) { CONF(ir_secao(CB_CIT), "Citacoes"); assentar(); gravar("CF-18_LNm7m"); }
  if (quer("det")) { fxChave = 1; fxEst[0].id = extras_estudio_tmdb(0); fxEst[1].id = extras_estudio_tmdb(2);
    CONF(ir_secao(CB_DET), "Detalhes"); assentar(); gravar("CF-19_Che8Q");
    // OK na placa da produtora: Alcon (a primeira) e Scott Free (a terceira).
    tecla(SDLK_DOWN); assentar(); assentar(); gravar("CF-19_quem-fez");
    ok(); assentar(); assentar(); gravar("CF-20_oyMvJ"); tecla(SDLK_ESCAPE); assentar();
    vai(SDLK_RIGHT, 2); ok(); assentar(); assentar(); gravar("CF-21_uI1HV"); tecla(SDLK_ESCAPE); assentar(); }
  if (quer("rel")) { CONF(ir_secao(CB_REL), "Mais como este"); assentar(); gravar("CF-14_ZhZ2N"); }
  printf("cinemab_filme_shot: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
