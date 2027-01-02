// ligar: -Wl,--wrap=desc_chave_tmdb -Wl,--wrap=desc_estudio_total -Wl,--wrap=desc_vertudo_carregando -Wl,--wrap=desc_vertudo_erro -Wl,--wrap=desc_vertudo_fim -Wl,--wrap=desc_vertudo_fonte_desde -Wl,--wrap=desc_vertudo_item -Wl,--wrap=desc_vertudo_item_bruto -Wl,--wrap=desc_vertudo_mais -Wl,--wrap=desc_vertudo_n -Wl,--wrap=desc_vertudo_n_bruto -Wl,--wrap=desc_vertudo_pagina -Wl,--wrap=desc_vertudo_revisao -Wl,--wrap=desc_vertudo_servidor_total -Wl,--wrap=home_fileira_titulos -Wl,--wrap=ajustes_home_layout
// Cinema B · todas as telas da serie (Ruptura, T2:E4) desenhadas pelo fluxo de
// producao, com os mesmos dados das pranchas CB e CS do Fluxo02.pen, para
// comparar lado a lado. Abre o detalhe com detail_abrir, anda com as teclas e
// grava um PNG 1920 x 1080 por estado (<specId>.png). Sem rede nem conta.
// Uso: bash tests/cinemab_shot.sh <dir de saida>   (CB_SO=<parte> so aquela)
#include "cb_shot_comum.h"
#include "cb_estudio_fix.h"

#define ID "tt11280740"

// CB-23/CB-24: aberto do cartaz de uma fileira da Dinamica (so com CB_SO=carro).
static int shCarro;
extern int __real_ajustes_home_layout(void);
int __wrap_ajustes_home_layout(void) { return shCarro ? HOME_LAYOUT_DINAMICA : __real_ajustes_home_layout(); }
int __wrap_home_fileira_titulos(int *out, int max, int *pos) {
  if (!shCarro || max < 3) return 0;
  out[0] = 1; out[1] = 0; out[2] = 2; *pos = 1;
  return 3;
}
static void abrir(void) {
  static CatItem ci;
  memset(&ci, 0, sizeof ci);
  snprintf(ci.imdb, sizeof ci.imdb, "%s", ID); ci.tmdb = 95396;
  strcpy(ci.tipo, "series"); strcpy(ci.titulo, "Ruptura");
  strcpy(ci.genero, "Drama · Mistério · Sci-Fi & Fantasy"); strcpy(ci.meta, "2022–2025");
  strcpy(ci.classificacao, "16");
  strcpy(ci.direcao, "Ben Stiller");
  strcpy(ci.sinopse, "Mark lidera uma equipe de funcionários de escritório cujas memórias foram divididas cirurgicamente entre a vida no trabalho e a vida pessoal. Quando um colega de trabalho misterioso aparece fora do escritório, ele começa uma jornada para descobrir a verdade sobre seu trabalho.");
  arq(ci.backdrop, sizeof ci.backdrop, "hero-1920.jpg");
  arq(ci.backdropCatalogo, sizeof ci.backdropCatalogo, "hero-1920.jpg");
  arq(ci.poster, sizeof ci.poster, "poster.jpg");
  arq(ci.logo, sizeof ci.logo, "logo-oficial-1600.png");
  { const char *nomes[] = { "Adam Scott", "Britt Lower", "Tramell Tillman", "Zach Cherry", "Patricia Arquette", "John Turturro", "Christopher Walken", "Dichen Lachman", "Jen Tullock" };
    const char *papeis[] = { "Mark Scout", "Helly R.", "Seth Milchick", "Dylan G.", "Harmony Cobel", "Irving B.", "Burt G.", "Ms. Casey", "Devon" };
    const char *fotos[] = { "elenco-adam-scott-original.jpg", "elenco-britt-lower.jpg", "elenco-tramell-tillman.jpg", "elenco-zach-cherry.jpg",
                            "elenco-patricia-arquette.jpg", "elenco-john-turturro.jpg", "elenco-christopher-walken.jpg", "", "" };
    ci.nElenco = 9;
    for (int i = 0; i < 9; i++) {
      snprintf(ci.elenco[i].nome, sizeof ci.elenco[i].nome, "%s", nomes[i]);
      snprintf(ci.elenco[i].papel, sizeof ci.elenco[i].papel, "%s", papeis[i]);
      snprintf(ci.elenco[i].foto, sizeof ci.elenco[i].foto, "%s", arqs(fotos[i]));
    } }
  ci.nTemporadas = 3; ci.temporadas[0] = 1; ci.temporadas[1] = 2; ci.temporadas[2] = 0;
  ci.nota = 84; ci.temporada = 2; ci.episodio = 4; ci.progresso = 50; ci.restanteMin = 27;
  strcpy(ci.nomeEpisodio, "Vale da aflição");
  { static CatItem tres[3];   // CB-23: os vizinhos do cartao na fileira
    tres[0] = ci;
    strcpy(tres[1].imdb, "tt9000001"); strcpy(tres[1].tipo, "movie"); strcpy(tres[1].titulo, "Blade Runner 2049");
    arq(tres[1].backdrop, sizeof tres[1].backdrop, "../blade-runner-2049/fundo-hero.jpg"); strcpy(tres[1].backdropCatalogo, tres[1].backdrop);
    strcpy(tres[2].imdb, "tt9000002"); strcpy(tres[2].tipo, "series"); strcpy(tres[2].titulo, "Xógum");
    arq(tres[2].backdrop, sizeof tres[2].backdrop, "../xogum/s1e09-original.jpg"); strcpy(tres[2].backdropCatalogo, tres[2].backdrop);
    cat_definir_tudo(tres, shCarro ? 3 : 1, NULL, 0); }
  cbartes_ep_shot(cat_item(0), 2, 4, arqs("s2e04-fundo.jpg")); cbartes_ep_shot(cat_item(0), 2, 5, arqs("s2e05-fundo.jpg"));
  { const char *f[] = { "fundo-cabeca.jpg", "fundo-baia.jpg", "fundo-escritorio.jpg", "fundo-sala-reuniao.jpg", "fundo-elevador.jpg", "fundo-estacionamento.jpg", "t2-fundo.jpg", "fundo-mesa-relogio.jpg", "fundo-balao.jpg" };
    const char *p[9];
    for (int i = 0; i < 9; i++) p[i] = arqs(f[i]);
    cbartes_shot(cat_item(0), p, 9); }
  { const char *t1[] = { "Boas notícias sobre o inferno", "Meia volta", "Na perpetuidade", "A você que você é", "O grotesco e belo reino", "Esconde-esconde", "Jazz desafiador", "O que é o jantar?", "O que somos nós" };
    const char *t2[] = { "Olá, Ms. Cobel", "Adeus, Mrs. Selvig", "Quem está viva?", "Vale da aflição", "Cavalo de Troia",
                         "Átila", "Química", "Doce Vitriol", "O depois", "Cold Harbor" };
    const char *d1[] = { "2022-02-18", "2022-02-18", "2022-02-25", "2022-03-04", "2022-03-11", "2022-03-18", "2022-03-25", "2022-04-01", "2022-04-08" };
    const char *d2[] = { "2025-01-17", "2025-01-24", "2025-01-31", "2025-02-06", "2025-02-14", "2025-02-21", "2025-02-28", "2025-03-07", "2025-03-14", "2025-03-20" };
    const int m1[] = { 59, 57, 57, 47, 49, 50, 50, 50, 45 }, m2[] = { 56, 51, 53, 54, 50, 47, 49, 47, 55, 76 };
    const int n1[] = { 82, 80, 79, 81, 83, 84, 87, 86, 95 }, n2[] = { 84, 80, 79, 81, 83, 86, 88, 85, 90, 92 };
    static CatEp eps[20];
    memset(eps, 0, sizeof eps);
    for (int i = 0; i < 20; i++) {
      CatEp *e = &eps[i]; char f[64];
      int t = i < 9 ? 1 : i < 19 ? 2 : 0, k = i < 9 ? i : i - 9;
      e->temporada = t; e->episodio = t ? k + 1 : 1;
      if (!t) { strcpy(e->nome, "Por dentro da 2ª temporada"); strcpy(e->duracao, "12m"); continue; }
      e->nota = e->notaImdb = t == 1 ? n1[k] : n2[k];
      snprintf(e->nome, sizeof e->nome, "%s", t == 1 ? t1[k] : t2[k]);
      snprintf(e->dataIso, sizeof e->dataIso, "%s", t == 1 ? d1[k] : d2[k]);
      snprintf(e->duracao, sizeof e->duracao, "%dm", t == 1 ? m1[k] : m2[k]);
      if (t == 1) snprintf(f, sizeof f, k ? "s1e%02d-w300.jpg" : "s1e%02d-w780.jpg", k + 1);
      else if (k == 3) snprintf(f, sizeof f, "s2e04-original.jpg");
      else snprintf(f, sizeof f, "s2e%02d-w300.jpg", k + 1);
      arq(e->thumb, sizeof e->thumb, f);
    }
    strcpy(eps[0].sinopse, "Mark é promovido a líder de uma equipe de funcionários que tiveram as memórias divididas cirurgicamente entre o trabalho e a vida pessoal.");
    strcpy(eps[12].sinopse, "A equipe participa de uma atividade em grupo.");
    strcpy(eps[0].data, "18 de fevereiro de 2022"); strcpy(eps[12].data, "6 de fevereiro de 2025");
    cat_definir_episodios(0, eps, 20);
    for (int i = 1; i <= 9; i++) vistoep_definir(ID, 1, i, 1);
    for (int i = 1; i <= 3; i++) vistoep_definir(ID, 2, i, 1); }
  { char c[100], t[2400]; size_t k;
    static const char *const fala[] = { "Helly R.\tEu não sou uma pessoa. Sou uma prisioneira.", "Seth Milchick\tA diversão é obrigatória.",
      "Mark Scout\tEu não sei quem ela é, mas eu sei quem eu sou.", "Irving B.\tPor favor, aproveite cada fato igualmente.", "Harmony Cobel\tA dor é apenas um eco.",
      "Dylan G.\tEu quero um dedo de armadilha.", "Burt G.\tFoi bom conhecer você, Irving.", "Mark Scout\tNada é tão pesado quanto uma ausência.",
      "Helly R.\tQuem é você?", "Seth Milchick\tO sucesso de vocês é o meu sucesso.", "Mark Scout\tA gente trabalha, a gente vai embora, e no segundo seguinte a gente já está de volta: é como se o dia nunca tivesse acabado para nenhum de nós aqui embaixo." };
    snprintf(c, sizeof c, "frases-%s.txt", ID);
    k = (size_t)snprintf(t, sizeof t, "# nuvio seriefrases v1\n%lld\tRuptura\t0\nQ\tMark Scout\tO trabalho é misterioso e importante.\n", (long long)time(NULL));
    for (int i = 0; i < 11; i++) k += (size_t)snprintf(t + k, sizeof t - k, "Q\t%s\n", fala[i]);
    assert(dados_gravar_leve(c, t)); }
  { const char *nomes[] = { "Main Titles", "Labor of Love", "Kimono Hallway", "Hall of Eagans", "Note To Self", "Tokens", "Expiration Date", "The Interns",
                            "Music Dance Experience", "Overtime Contingency", "Perpetuity", "Break Room", "Labor of Love (Reprise)", "Waffle Party", "Optics", "The You You Are", "Shake Your Kier", "Night Gardener", "Severance" };
    const int dur[] = { 81, 124, 267, 139, 124, 107, 269, 150, 140, 160, 170, 180, 150, 140, 160, 170, 180, 130, 219 };
    static char json[9000]; size_t off;
    off = (size_t)snprintf(json, sizeof json, "{\"album\":{\"titulo\":\"Severance: Season 1\",\"artista\":\"Theodore Shapiro\",\"ano\":2022,\"apple\":\"https://music.apple.com/album/1\",\"credito\":\"℗ 2022 Endeavor Content\",\"copyright\":\"℗ 2022 Endeavor Content\",\"capa\":\"%s\"},\"faixas\":[", arqs("trilha-t1-capa.jpg"));
    for (int i = 0; i < 19; i++)
      off += (size_t)snprintf(json + off, sizeof json - off, "%s{\"n\":%d,\"titulo\":\"%s\",\"artista\":\"Theodore Shapiro\",\"dur\":%d,\"previa\":\"https://example.invalid/%d.m4a\",\"arte\":\"\"}",
                              i ? "," : "", i + 1, nomes[i], dur[i], i + 1);
    snprintf(json + off, sizeof json - off, "]}");
    assert(mus_shot_publicar(ID, 1, json)); mus_shot_publicar(ID, 0, json); mus_shot_publicar(ID, 2, json); }
  const HomeItem origem = { 0 };
  detail_abrir(&origem);
  { const int temps[] = { 1, 2, 0 };
    const char *tr[] = { "Trailer oficial", "Official Teaser", "Official Intro Title Sequence", "Mark and Helly: A Love Story", "Teste de elenco · Britt Lower", "Bastidores" };
    const char *f[] = { "fundo-corredor-vermelho.jpg", "video-teaser.jpg", "video-abertura.jpg", "video-mark-helly.jpg", "video-teste-britt-lower.jpg", "video-trailer-oficial.jpg" };
    const char *mini[6];
    for (int i = 0; i < 6; i++) mini[i] = arqs(f[i]);
    extras_shot_titulo(ID, temps, 3, tr, 6, 12, 19);
    extras_shot_conteudo(ID,
      "[{\"id\":417593,\"username\":\"Cortney\",\"language\":\"en\",\"created_at\":\"2022-04-26T12:00:00Z\",\"comment\":\"Give it time! This show is a slow burn and I have to admit, it almost lost me a couple of episodes in.\\n\\n[…] Wow, was I wrong.\",\"likes\":124,\"user_rating\":9},"
      "{\"id\":417594,\"username\":\"No\",\"language\":\"en\",\"created_at\":\"2022-04-30T12:00:00Z\",\"comment\":\"Not for me, the pace never picks up.\",\"likes\":37,\"user_rating\":2},"
      "{\"id\":417595,\"username\":\"mayer\",\"language\":\"en\",\"created_at\":\"2022-05-02T12:00:00Z\",\"comment\":\"The ending reveals who Ms. Casey really is.\",\"likes\":5,\"user_rating\":0,\"spoiler\":true}]", mini);
    { const char *estN[] = { "Apple TV", "Endeavor Content", "Red Hour", "Fifth Season", "Westward", "Animals & People" };
      const char *estL[] = { arqs("rede-apple-tv.png"), arqs("prod-endeavor-content.png"), arqs("prod-red-hour.png"), arqs("prod-fifth-season.png"), arqs("prod-westward.png"), "" };
      const long estId[] = { 2552, 1, 2, 3, 4, 5 }; const int rede[] = { 1, 0, 0, 0, 0, 0 };
      const int notaF[] = { EX_IMDB, EX_TOMATOES, EX_METACRITIC, EX_AUDIENCE, EX_TMDB }, notaV[] = { 86, 950, 850, 800, 840 };
      ExShotFilme fi = { .paises = "Estados Unidos", .cert = "16", .certPais = "BR", .lanc = "2022-02-17", .idiomaOrig = "en",
                         .frase = "Viver para trabalhar.", .dur = 53,
                         .nEst = 6, .estNome = estN, .estLogo = estL, .estTmdb = estId, .estRede = rede,
                         .nNotas = 5, .notaFonte = notaF, .notaValor = notaV };
      extras_shot_filme(ID, &fi); }
    // CB-07: a contagem de /tv/<id>/aggregate_credits, por pessoa.
    extras_shot_elenco_eps(ID, "{\"cast\":[{\"id\":36801,\"name\":\"Adam Scott\",\"roles\":[{\"character\":\"Mark Scout\",\"episode_count\":19}],\"total_episode_count\":19},"
      "{\"id\":1,\"name\":\"Britt Lower\",\"roles\":[],\"total_episode_count\":19},{\"id\":2,\"name\":\"Tramell Tillman\",\"roles\":[],\"total_episode_count\":19}]}");
    extras_shot_ficha(ID,
      "{\"first_air_date\":\"2022-02-17\",\"last_air_date\":\"2025-03-20\",\"tagline\":\"Viver para trabalhar.\",\"status\":\"Returning Series\","
      "\"created_by\":[{\"name\":\"Dan Erickson\"}],\"networks\":[{\"name\":\"Apple TV\"}],"
      "\"credits\":{\"cast\":[],\"crew\":[{\"name\":\"Ben Stiller\",\"job\":\"Director\"},{\"name\":\"Aoife McArdle\",\"job\":\"Director\"},{\"name\":\"Uta Briesewitz\",\"job\":\"Director\"},{\"name\":\"Theodore Shapiro\",\"job\":\"Original Music Composer\"}]},"
      "\"videos\":{\"results\":["
      "{\"name\":\"Trailer oficial\",\"key\":\"aaaaaaaaaa1\",\"site\":\"YouTube\",\"type\":\"Trailer\",\"official\":true,\"iso_639_1\":\"pt\",\"published_at\":\"2022-01-18T14:00:00.000Z\"},"
      "{\"name\":\"Official Teaser\",\"key\":\"aaaaaaaaaa2\",\"site\":\"YouTube\",\"type\":\"Teaser\",\"official\":true,\"iso_639_1\":\"en\",\"published_at\":\"2021-12-16T14:00:00.000Z\"}]}}");
    { const int n1[] = { 82, 80, 79, 81, 83, 84, 87, 86, 95 }, n2[] = { 84, 80, 79, 81, 83, 86, 88, 85, 90, 92 };
      extras_shot_notas_temporada(1, n1, 9); extras_shot_notas_temporada(2, n2, 10); }
    { const char *t[] = { "Emergence", "Sr. Mercedes", "O Instituto", "The Capture", "Rabbit Hole: Jogo de Mentiras", "XIII: The Series", "The Rook", "Guerra Fantasma", "Stitchers", "Blood Drive", "A Ilha da Fantasia", "Por Trás de Seus Olhos" };
      const char *a[] = { "2019", "2017", "2025", "2019", "2023", "2011", "2019", "2017", "2015", "2017", "2021", "2021" };
      const char *f[] = { "91962-emergence", "70485-sr-mercedes", "253372-o-instituto", "93166-the-capture", "156819-rabbit-hole-jogo-de-mentiras", "34639-xiii-the-series",
                          "79272-the-rook", "72752-guerra-fantasma", "62196-stitchers", "71693-blood-drive", "125116-a-ilha-da-fantasia", "97173-por-tras-de-seus-olhos" };
      const char *p[12]; char n[120];
      for (int i = 0; i < 12; i++) { snprintf(n, sizeof n, "relacionado-poster-%s.jpg", f[i]); p[i] = arqs(n); }
      extras_shot_relacionados(t, a, p, 12); } }
  { const char *imgs[] = { "hero-1920.jpg", "logo-oficial-1600.png", "s2e04-alt2-w1280.jpg", "s2e03-w300.jpg", "elenco-adam-scott-original.jpg", "fundo-cabeca.jpg", "trilha-t1-capa.jpg" };
    CONF(carregar(imgs, 7), "arte de Ruptura carregada"); }
  for (int i = 0; i < 240 && !detail_assentado(); i++) quadros(1);
  assentar();
  CONF(detail_assentado() && cbAtivo(), "Cinema B aberto pelo fluxo de producao");
}
static int quer(const char *p) { const char *s = getenv("CB_SO"); return !s || strstr(s, p) != NULL; }
static void ok(void) { tecla(SDLK_RETURN); }
static void vai(int *p, int n) { while (n-- > 0) { tecla(*p); quadros(12); } }

int main(int argc, char **argv) {
  shJuntos = 1;
  shot_iniciar(argc, argv, "2D7CA4");
  shCarro = getenv("CB_SO") && strstr(getenv("CB_SO"), "carro");
  abrir();
  if (shCarro) {
    const char *im[] = { "../blade-runner-2049/fundo-hero.jpg", "../xogum/s1e09-original.jpg" };
    CONF(carro && carregar(im, 2), "cartao do carrossel com os vizinhos");
    printf("vizinhos: [%s] [%s]\n", arteDe(1) ? arteDe(1) : "-", arteDe(2) ? arteDe(2) : "-");
    assentar(); assentar(); gravar("CB-23_aGUK0");
    // O primeiro Baixo estica o cartao ate o Hero (M-13): a janela a 50%.
    tecla(SDLK_DOWN);
    for (int i = 0; i < 400 && cartao > 0.5f; i++) quadro(1.f / 240);
    gravar("CB-24_r1BLFw");
    assentar(); CONF(carCheia && cartao < 0.01f, "cartao virou o Hero"); gravar("CB-24_hero");
    return falhas ? 1 : 0;
  }
  if (quer("hero")) {
    gravar("CB-01_OtT0u");
    tecla(SDLK_RIGHT); assentar(); gravar("CB-19_T6Sdw");
    { int d = SDLK_RIGHT; vai(&d, 12); } assentar(); gravar("CB-20_kuxDz");
    ok(); assentar(); gravar("CB-22_qIBtq");
    detmais_shot_mola(0.5f); quadro(0.0001f); gravar("CB-21_Neku7"); detmais_shot_mola(-1.0f);
    tecla(SDLK_ESCAPE); assentar();
    // Titulo tambem no Plex e no Jellyfin: o mesmo hero, com a disponibilidade.
    shServidores = 3; quadros(4); { int d = SDLK_LEFT; vai(&d, 5); } assentar(); gravar("TL-01_servidores-hero");
    { int d = SDLK_RIGHT; vai(&d, 12); } ok(); assentar(); gravar("TL-01_servidores-menu");
    tecla(SDLK_ESCAPE); assentar(); shServidores = 0; { int d = SDLK_LEFT; vai(&d, 5); }   // mais uma abriria a barra lateral assentar();
  }
  if (getenv("CB_SO") && quer("entra")) {   // CB_SO=entra: do Hero aos Episodios e a volta, quadro a quadro
    const char *im[] = { "s2e04-fundo.jpg" };
    char nm[64];
    CONF(carregar(im, 1), "cena do episodio"); assentar();
    for (int q = 0; q < 2; q++) {
      tecla(q ? SDLK_ESCAPE : SDLK_DOWN);
      for (int z = 0; z < 6; z++) { Uint32 t0 = SDL_GetTicks(); while (SDL_GetTicks() - t0 < 95u) quadros(1);
        snprintf(nm, sizeof nm, "entra-%d-%d", q, z); gravar(nm); }
      for (int z = 0; z < 8; z++) assentar();
    }
    return falhas ? 1 : 0;
  }
  CONF(ir_secao(CB_EPI), "secao Episodios");
  if (getenv("CB_SO") && quer("anda")) {   // CB_MOV=1 CB_SO=anda: ↓ na lista, quadro a quadro
    char nm[64];
    assentar(); tecla(SDLK_UP); ok(); assentar(); assentar();
    for (int v = 0; v < 2; v++) { tecla(v ? SDLK_UP : SDLK_DOWN); for (int z = 0; z < 16; z++) { quadro(1.f / 60); snprintf(nm, sizeof nm, "anda%d-%02d", v, z); if (z % 2 == 0) gravar(nm); } assentar(); }
    return falhas ? 1 : 0;
  }
  if (getenv("CB_SO") && quer("fio")) {   // CB_MOV=1 CB_SO=fio: o reflexo cruzando um cartaz da lista
    char nm[64];
    CONF(ir_secao(CB_REL), "secao Mais como este"); assentar(); cbFoAbrir(CB_REL); assentar(); assentar(); tecla(SDLK_RIGHT);
    for (int z = 0; z < 8; z++) { for (int j = 0; j < 7; j++) quadro(1.f / 60); snprintf(nm, sizeof nm, "fio-%d", z); gravar(nm); }
    return falhas ? 1 : 0;
  }
  if (getenv("CB_SO") && quer("folha")) {   // CB_MOV=1 CB_SO=folha: a folha abrindo, trocando de temporada, de pagina e fechando
    char nm[64];
    int col0;
    assentar();
    #define FILME(rot, n) for (int z = 0; z < (n); z++) { quadros(3); snprintf(nm, sizeof nm, "%s-%02d", rot, z); gravar(nm); }
    tecla(SDLK_UP); CONF(cbEpNaTemp == 2, "↑ chega em Ver todos"); assentar(); ok(); CONF(cbFo == CB_FO_EPI, "OK abre a lista"); FILME("abre", 9) assentar();
    tecla(SDLK_LEFT); CONF(cbFoZona == FO_LADO, "← vai as acoes do episodio"); FILME("foco", 4) tecla(SDLK_DOWN); CONF(cbFoZona == FO_LINHAS && cbEpCol == 4, "↓ volta a lista e anda"); assentar();
    col0 = cbAt;
    for (int i = 0; i < 20 && cbFo == CB_FO_EPI; i++) { tecla(SDLK_DOWN); quadros(1); }
    CONF(cbAt == col0 + 1 && !cbFo, "passar da ultima linha vai a pagina seguinte; sem lista, a folha recolhe"); FILME("sai", 5) assentar();
    for (int i = 0; i < 12 && cbSecao() != CB_ELENCO; i++) { tecla(SDLK_DOWN); assentar(); }
    CONF(cbFo == CB_FO_ELENCO, "Elenco ja abre em lista"); gravar("modo-elenco");
    tecla(SDLK_ESCAPE); CONF(!cbFo && !cbModo(), "Voltar volta aos cartoes e desliga o modo"); FILME("fecha", 5) assentar();
    return falhas ? 1 : 0;
  }
  if (quer("epi")) {
    CatItem *cx = (CatItem *)cat_item(0);
    cbEpTempo = 0.0f; quadros(6); gravar("CB-03_EZdGK");
    assentar(); tecla(SDLK_UP); assentar(); gravar("CB-25_ntxj5");
    for (int i = 1; i <= 9; i++) vistoep_definir(ID, 1, i, 0);
    vistoep_definir(ID, 1, 2, 1);   // na prancha so o E2 da fila esta em cor, a marca de ja visto
    tecla(SDLK_LEFT); assentar(); assentar(); gravar("CB-26_OmTiT");
    for (int i = 1; i <= 9; i++) vistoep_definir(ID, 1, i, 1);
    tecla(SDLK_RIGHT); assentar();
    for (int i = 0; i < 4 && cbEpNaTemp == 1; i++) { tecla(SDLK_LEFT); assentar(); }
    CONF(cbEpNaTemp == 2, "antes da primeira temporada fica Ver todos"); if (temporadaEm(temporada) != 2) { tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); cbEpTempAplicar(); assentar(); assentar(); } CONF(temporadaEm(temporada) == 2, "de volta a temporada 2"); cbEpNaTemp = 2; assentar(); gravar("CB-02_foco-lista"); ok(); assentar(); assentar(); gravar("CB-27_lista");
    tecla(SDLK_DOWN); assentar(); gravar("CB-27_foco-5"); tecla(SDLK_ESCAPE); assentar();
    // CB-02: o mesmo episodio, concluido.
    for (int q = 0; q < 20 && cbEpCol > 3; q++) { tecla(SDLK_LEFT); assentar(); }
    for (int q = 0; q < 20 && cbEpCol < 3; q++) { tecla(SDLK_RIGHT); assentar(); }
    cx->progresso = 0; vistoep_definir(ID, 2, 4, 1); assentar(); assentar(); gravar("CB-02_a7mk1");
    tecla(SDLK_LEFT); assentar(); tecla(SDLK_LEFT); assentar(); assentar(); assentar(); gravar("CB-02_fila-vista");
    tecla(SDLK_RIGHT); assentar(); tecla(SDLK_RIGHT); assentar();
    cx->progresso = 50; vistoep_definir(ID, 2, 4, 0); quadros(4);
  }
  if (getenv("CB_SO") && quer("cortina")) {   // CB_SO=cortina: a troca de secao e a de episodio, quadro a quadro
    char nm[64];
    int tec[] = { SDLK_DOWN, SDLK_UP, SDLK_RIGHT, SDLK_LEFT };
    const char *im[] = { "s2e04-fundo.jpg", "s2e05-fundo.jpg", "fundo-cabeca.jpg", "fundo-baia.jpg" };
    CONF(carregar(im, 4), "cenas da cortina");
    for (int q = 0; q < 4; q++) {
      if (q == 0) { ir_secao(CB_AVAL); }
      if (q == 2) { for (int z = 0; z < 8 && cbSecao() != CB_EPI; z++) { tecla(SDLK_UP); quadros(40); } assentar(); }
      for (int z = 0; z < 60; z++) quadros(1);
      tecla(tec[q]);
      for (int z = 0; z < 5; z++) { Uint32 t0 = SDL_GetTicks(); while (SDL_GetTicks() - t0 < (z ? 105u : 190u)) quadros(1);
        snprintf(nm, sizeof nm, "cortina-%d-%d", q, z); gravar(nm); }
      assentar(); assentar();
    }
    return falhas ? 1 : 0;
  }
  if (quer("prog")) { CONF(ir_secao(CB_PROG), "Progresso"); assentar(); gravar("CB-04_gKbVc");
    { int d = SDLK_RIGHT; vai(&d, 3); } assentar(); assentar(); gravar("CB-29_regua"); { int d = SDLK_LEFT; vai(&d, 3); } assentar(); }
  if (quer("aval")) { CONF(ir_secao(CB_AVAL), "Avaliacoes"); assentar(); gravar("CB-05_ylIQ8"); }
  if (quer("sobre")) { CONF(ir_secao(CB_SOBRE), "Sobre"); gravar("CB-06_pjEYS"); }
  if (quer("elenco")) {
    { static char eq[1800]; const char *n[] = { "ben-stiller", "aoife-mcardle", "jessica-lee-gagne", "uta-briesewitz" }, *nm[] = { "Ben Stiller", "Aoife McArdle", "Jessica Lee Gagné", "Uta Briesewitz" };
      const int e[] = { 11, 3, 1, 1 }; size_t o = (size_t)snprintf(eq, sizeof eq, "{\"crew\":[");
      (void)n;
      for (int i = 0; i < 4; i++) o += (size_t)snprintf(eq + o, sizeof eq - o, "%s{\"id\":%d,\"name\":\"%s\",\"department\":\"Directing\",\"jobs\":[{\"job\":\"Director\",\"episode_count\":%d}]}", i ? "," : "", 900 + i, nm[i], e[i]);
      snprintf(eq + o, sizeof eq - o, ",{\"id\":910,\"name\":\"Dan Erickson\",\"department\":\"Writing\",\"jobs\":[{\"job\":\"Writer\",\"episode_count\":6}]},{\"id\":911,\"name\":\"Theodore Shapiro\",\"department\":\"Sound\",\"jobs\":[{\"job\":\"Original Music Composer\",\"episode_count\":19}]}]}");
      equipe_shot(cat_item(0), eq); }
    CONF(ir_secao(CB_ELENCO), "Elenco"); gravar("CB-07_DdBCd");
    tecla(SDLK_RIGHT); quadros(14); gravar("CB-07_passo"); assentar(); tecla(SDLK_LEFT); assentar();
    tecla(SDLK_UP); assentar(); ok(); assentar(); assentar(); gravar("CB-30_lista");
    tecla(SDLK_UP); assentar(); tecla(SDLK_RIGHT); assentar(); tecla(SDLK_DOWN); assentar(); assentar(); gravar("CB-31_direcao"); tecla(SDLK_ESCAPE); assentar(); assentar();
  }
  if (quer("trail")) {
    CONF(ir_secao(CB_TRAIL), "Trailers"); gravar("CB-08_Ptpe3"); tecla(SDLK_UP); assentar(); ok(); assentar(); assentar(); gravar("CB-33_lista"); tecla(SDLK_ESCAPE); assentar();
    // A previa muda atras da pagina e a tela cheia: trailer falso do desktop.
    trailer_teste_falso(1); shVideoDur = 151; shVideoPos = 29;
    cbTrAbrir("falso", TRF_YOUTUBE, 0, 0); assentar();
    arq(shFundoVideo, sizeof shFundoVideo, "fundo-corredor-vermelho.jpg");
    gravar("CB-09_WkeG7");
    shVideoPos = 18; ok(); quadros(110); gravar("CB-10_xdqPY");
    shFundoVideo[0] = 0; tecla(SDLK_ESCAPE); assentar(); cbTrFechar(); trailer_teste_falso(-1); assentar();
  }
  if (quer("musica")) {
    int antesT = temporada;
    temporada = 0;   // a trilha das pranchas e a da Temporada 1
    CONF(ir_secao(CB_MUSICA), "Musica"); shPrevia = 12.0; shPreviaFaixa = 0; assentar(); gravar("CB-11_u2h42");
    { int d = SDLK_RIGHT; vai(&d, 2); } ok(); assentar(); assentar(); tecla(SDLK_DOWN); tecla(SDLK_DOWN); assentar(); assentar(); gravar("CB-12_OdDCo");
    cbFoQr = 1; assentar(); assentar(); gravar("CB-13_mNrxH"); tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE);
    shPrevia = -1.0; temporada = antesT; assentar();
  }
  if (quer("resen")) {
    CONF(ir_secao(CB_RESEN), "Resenhas"); gravar("CB-14_RnFut"); shTrilhoAberto = 1; assentar(); gravar("CB-18_I8mxJ"); shTrilhoAberto = 0; assentar();
    { int d = SDLK_RIGHT; vai(&d, 3); } ok(); assentar(); assentar(); gravar("CB-28_lista"); tecla(SDLK_DOWN); assentar(); gravar("CB-28_foco-2"); tecla(SDLK_ESCAPE); assentar();
    { int d = SDLK_LEFT; vai(&d, 3); } for (int q = 0; q < 9 && cbReFoco; q++) { tecla(SDLK_LEFT); assentar(); }
    ok(); assentar(); gravar("CB-14b_A8Tl2"); tecla(SDLK_ESCAPE); assentar();
    { int d = SDLK_RIGHT; vai(&d, 2); } shTrakt = 1; ok(); assentar(); cbRwNota = 9; assentar(); gravar("CB-14c_ogBNu"); tecla(SDLK_ESCAPE); assentar(); shTrakt = 0;
  }
  if (quer("cit")) {
    CONF(ir_secao(CB_CIT), "Citacoes"); gravar("CB-15_swaSq");
    shFrase = "Cada vez que você se encontra aqui, é porque escolheu voltar. A sua versão de fora quer que você continue trabalhando.";
    cbCiDe = -1; assentar(); gravar("CB-15_fala-longa"); shFrase = NULL; assentar();
  }
  if (quer("det")) {
    CONF(ir_secao(CB_DET), "Detalhes"); assentar(); gravar("CB-16_ftH4Y");
    ok(); assentar(); assentar(); gravar("CB-17_g3AyG8"); ok(); assentar();
    tecla(SDLK_DOWN); assentar(); assentar(); gravar("CS-08_dzcsV");
    // OK numa marca: a grade do canal e a do estudio.
    fxChave = 1; fxEst[2].id = 2552; fxEst[3].id = 2;
    ok(); assentar(); assentar(); gravar("CS-09_t6aAM"); tecla(SDLK_ESCAPE); assentar();
    { int d = SDLK_RIGHT; vai(&d, 2); } assentar(); gravar("CS-08_passo"); tecla(SDLK_LEFT); assentar();
  }
  if (quer("rel")) {
    CONF(ir_secao(CB_REL), "Mais como este"); assentar(); gravar("CS-07_IVoHb");
    tecla(SDLK_UP); assentar(); ok(); assentar(); assentar(); gravar("CB-32_lista");
  }
  printf("cinemab_shot: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
