// Cinema B · todas as secoes do FILME (Blade Runner 2049, 56% visto) pelo
// fluxo de producao, para comparar com as pranchas CF do Fluxo02.pen.
// Abre o detalhe com detail_abrir, desce secao por secao com a tecla e grava
// um PNG 1920 x 1080 por estado (<specId>-app.png). Sem rede nem Trakt.
// Uso: bash tests/cinemab_filme_shot.sh <dir de saida>
#include "../src/detail.c"
#include "../src/dados.h"
#include "../src/ponteiro.h"
#include "../src/logoapp.h"
#include "../src/app.h"
#include "../src/vistoep.h"
#include "../src/cbartes.h"
#include "../src/musica.h"
#include <SDL2/SDL_image.h>
#include <assert.h>

#define W 1920
#define H 1080
#define ID "tt1856101"
static GLuint fbo, alvo;
static unsigned char px[H][W][4];
static const char *saida, *assets, *dir;
static int falhas;
#define CONF(c, m) do { if (c) printf("  ok: %s\n", m); else { printf("  FALHA: %s\n", m); falhas++; } } while (0)

time_t time(time_t *dst) { if (dst) *dst = (time_t)1796074380; return (time_t)1796074380; }

static void arq(char *o, size_t n, const char *f) { snprintf(o, n, "%s/%s", assets, f); }
static void despachar(SDL_Event *e) { if (!ponteiro_evento(e, app_evento)) app_evento(e); }
static void tecla(SDL_Keycode k) {
  SDL_Event e = { 0 };
  e.key.keysym.sym = k; e.key.keysym.scancode = SDL_GetScancodeFromKey(k);
  e.type = SDL_KEYDOWN; despachar(&e);
  e.type = SDL_KEYUP; despachar(&e);
}
static void quadro(float dt) {
  Uint32 agora = SDL_GetTicks();
  SDL_PumpEvents(); tex_bombear(12);
  detail_atualizar(dt, agora);
  txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); ponteiro_quadro(agora);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
  glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  detail_desenhar(agora);
  ilha_relogio_visivel(!detail_relogio_oculto()); ilha_posicionar(1);
  ilha_coberta(detail_cobre_ilha()); ilha_desenhar(agora);
}
static void quadros(int n) { while (n-- > 0) { quadro(1.f / 60); SDL_Delay(4); } }
static void assentar(void) { quadros(150); }
static void gravar(const char *nome) {
  char cam[1024];
  gfx_ambiente_descarregar();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ABGR8888);
  for (int y = 0; y < H; y++) memcpy((char *)s->pixels + (size_t)y * s->pitch, px[H - 1 - y], W * 4);
  snprintf(cam, sizeof cam, "%s/%s.png", saida, nome);
  assert(IMG_SavePNG(s, cam) == 0);
  SDL_FreeSurface(s);
  char f[256] = ""; detail_shot_foco(f, sizeof f);
  printf("gravado %s · secao %d · foco <%s>\n", nome, cbSecao(), f);
}

static void abrir(void) {
  CatItem ci = { 0 };
  char u[24][256];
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
  { const char *nomes[] = { "Ryan Gosling", "Harrison Ford", "Ana de Armas", "Dave Bautista", "Sylvia Hoeks", "Robin Wright", "Mackenzie Davis", "Jared Leto" };
    const char *papeis[] = { "K", "Rick Deckard", "Joi", "Sapper Morton", "Luv", "Tenente Joshi", "Mariette", "Niander Wallace" };
    const char *fotos[] = { "elenco-gosling.jpg", "elenco-ford.jpg", "elenco-armas.jpg", "elenco-bautista.jpg",
                            "elenco-hoeks.jpg", "elenco-wright.jpg", "elenco-davis.jpg", "elenco-leto.jpg" };
    ci.nElenco = 8;
    for (int i = 0; i < 8; i++) {
      snprintf(ci.elenco[i].nome, sizeof ci.elenco[i].nome, "%s", nomes[i]);
      snprintf(ci.elenco[i].papel, sizeof ci.elenco[i].papel, "%s", papeis[i]);
      arq(ci.elenco[i].foto, sizeof ci.elenco[i].foto, fotos[i]);
      ci.elenco[i].tmdb = 30614 + i;
    } }
  ci.nota = 76; ci.progresso = 56; ci.restanteMin = 72;
  cat_definir_tudo(&ci, 1, NULL, 0);
  { const char *f[] = { "fundo-aval.jpg", "fundo-sobre.jpg", "fundo-elenco.jpg", "fundo-resenhas.jpg", "fundo-citacoes.jpg", "fundo-detalhes.jpg", "colecao-fundo.jpg" };
    const char *p[7];
    for (int i = 0; i < 7; i++) { arq(u[i], sizeof u[i], f[i]); p[i] = u[i]; }
    cbartes_shot(cat_item(0), p, 7); }
  { char c[100], t[900];
    snprintf(c, sizeof c, "frases-%s.txt", ID);
    snprintf(t, sizeof t, "# nuvio seriefrases v1\n%lld\tBlade Runner 2049\t0\n"
             "Q\tNiander Wallace\tFazemos anjos a serviço da civilização.\n"
             "Q\tK\tEu sempre disse a mim mesmo que não era real.\n"
             "Q\tRick Deckard\tÀs vezes, para amar alguém, você precisa ser um estranho.\n"
             "F\tEstúdio\tAlcon Entertainment\n", (long long)time(NULL));
    assert(dados_gravar_leve(c, t)); }
  { const char *nomes[] = { "2049", "Sapper's Tree", "Flight to LAPD", "Summer Wind", "Rain", "Wallace", "Memory", "Mesa",
                            "Orphanage", "Furnace", "Someone Lived", "Joi", "Pink Building", "Hijack", "That's Why We Believe", "Her Eyes Were Green",
                            "Sea Wall", "All the Best Memories Are Hers", "Tears in the Rain", "Blade Runner", "Suspicious Minds", "Can't Help Falling in Love", "One for My Baby", "Almost Human" };
    char capa[256], json[9000];
    size_t off;
    arq(capa, sizeof capa, "capa-trilha-1000.jpg");
    off = (size_t)snprintf(json, sizeof json, "{\"album\":{\"titulo\":\"Blade Runner 2049 (Original Motion Picture Soundtrack)\",\"artista\":\"Hans Zimmer & Benjamin Wallfisch\",\"capa\":\"%s\"},\"faixas\":[", capa);
    for (int i = 0; i < 24; i++)
      off += (size_t)snprintf(json + off, sizeof json - off, "%s{\"n\":%d,\"titulo\":\"%s\",\"artista\":\"%s\",\"dur\":%d,\"previa\":\"\",\"arte\":\"%s\"}",
                              i ? "," : "", i + 1, nomes[i], i == 3 ? "Frank Sinatra" : "Hans Zimmer & Benjamin Wallfisch",
                              (int[]){ 216, 96, 107, 174 }[i < 4 ? i : 0] + (i >= 4 ? i : 0), capa);
    snprintf(json + off, sizeof json - off, "]}");
    assert(mus_shot_publicar(ID, 0, json)); }
  const HomeItem origem = { 0 };
  detail_abrir(&origem);
  { const char *tr[] = { "Official Trailer", "Trailer 2", "\"2036: Nexus Dawn\" Short", "Trailer Teaser", "\"2048: Nowhere to Run\" Short" };
    const char *f[] = { "fundo-trailers.jpg", "trailer-JUgbntoMyW8.jpg", "trailer-UgsS3nhRRzQ.jpg", "trailer-dZOaI_Fn5o4.jpg", "trailer-gCcx85zbxz4.jpg" };
    const char *mini[5];
    for (int i = 0; i < 5; i++) { arq(u[8 + i], sizeof u[8 + i], f[i]); mini[i] = u[8 + i]; }
    extras_shot_titulo(ID, NULL, 0, tr, 5, 0, 0);
    extras_shot_conteudo(ID,
      "[{\"id\":517593,\"username\":\"kreetchy\",\"language\":\"en\",\"created_at\":\"2026-12-05T12:00:00Z\",\"comment\":\"Roger Deakins' cinematography is absolutely breathtaking. Every frame looks like a futuristic painting, from the enormous holograms to the deserted orange landscapes of Las Vegas. Villeneuve takes his time, and that patience is the point.\",\"likes\":37,\"replies\":4,\"user_rating\":10},"
      "{\"id\":517594,\"username\":\"mayer\",\"language\":\"en\",\"created_at\":\"2026-11-30T12:00:00Z\",\"comment\":\"A slow, gorgeous sequel that earns its runtime.\",\"likes\":12,\"user_rating\":8}]", mini);
    { const char *colT[] = { "Blade Runner: O Caçador de Andróides", "Blade Runner 2049" }, *colA[] = { "1982", "2017" };
      const char *colS[] = { "O homem fabricou o seu igual... e agora ele é um problema.", "Trinta anos após os acontecimentos do primeiro filme, um novo blade runner, o oficial K da polícia de Los Angeles, desenterra um segredo há muito enterrado que tem o potencial de mergulhar..." };
      const char *colP[2]; const int colN[] = { 79, 76 }, colM[] = { 117, 164 }; const long colId[] = { 78, 335984 };
      const char *estN[] = { "Alcon Entertainment", "Columbia Pictures", "Scott Free Productions", "Torridon Films", "16:14 Entertainment", "Bud Yorkin Productions" };
      const char *estF[] = { "produtora-alcon-recorte.png", "produtora-columbia.png", "produtora-scottfree.png", "produtora-torridon-branco.png", "produtora-1614-recorte.png", "" };
      const char *estL[6]; const long estId[] = { 1088, 5, 1645, 82819, 108270, 9937 };
      const int notaF[] = { EX_IMDB, EX_TOMATOES, EX_METACRITIC, EX_AUDIENCE, EX_TMDB }, notaV[] = { 80, 880, 810, 890, 760 };
      arq(u[14], sizeof u[14], "colecao-poster-78.jpg"); colP[0] = u[14];
      arq(u[15], sizeof u[15], "filmografia-poster-blade-runner-2049.jpg"); colP[1] = u[15];
      arq(u[16], sizeof u[16], "colecao-capa.jpg"); arq(u[17], sizeof u[17], "colecao-fundo.jpg");
      for (int i = 0; i < 6; i++) { if (estF[i][0]) arq(u[18 + i < 24 ? 18 + i : 23], 256, estF[i]); estL[i] = estF[i][0] ? u[18 + i] : ""; }
      ExShotFilme fi = { .paises = "Canadá, Reino Unido, EUA", .cert = "14", .certPais = "BR", .lanc = "2017-10-05",
                         .idiomaOrig = "en", .frase = "A chave para o futuro é finalmente desenterrada.",
                         .roteiro = "Hampton Fancher, Michael Green", .musica = "Hans Zimmer, Benjamin Wallfisch",
                         .orcamento = 150e6, .bilheteria = 259e6, .dur = 164,
                         .colNome = "Blade Runner: Coleção", .colCapa = u[16], .colFundo = u[17],
                         .colSinopse = "Uma série de filmes de ficção científica neo-noir americana em uma distópica Los Angeles, retratando um futuro em que humanos sintéticos, conhecidos como replicantes, são bioengenharia da poderosa Tyrell Corporation, para trabalhar em colônias fora do mundo.",
                         .nCol = 2, .colTitulo = colT, .colAno = colA, .colPoster = colP, .colSinopseParte = colS,
                         .colNota = colN, .colMin = colM, .colTmdb = colId,
                         .nEst = 6, .estNome = estN, .estLogo = estL, .estTmdb = estId,
                         .nNotas = 5, .notaFonte = notaF, .notaValor = notaV };
      extras_shot_filme(ID, &fi); }
    { const char *t[] = { "Upgrade: Atualização", "A Batalha de Riddick", "Monstros do Homem", "Chappie", "O Exterminador do Futuro: A Salvação", "RoboCop 2", "Impostor", "O Exterminador do Futuro" };
      const char *a[] = { "2018", "2004", "2020", "2015", "2009", "1990", "2001", "1984" };
      const char *f[] = { "relacionado-poster-500664-upgrade-atualizacao.jpg", "relacionado-poster-2789-a-batalha-de-riddick.jpg", "relacionado-poster-733317-monstros-do-homem.jpg",
                          "relacionado-poster-198184-chappie.jpg", "relacionado-poster-534-o-exterminador-do-futuro-a-salvacao.jpg", "relacionado-poster-5549-robocop-2.jpg",
                          "relacionado-poster-4965-impostor.jpg", "relacionado-poster-218-o-exterminador-do-futuro.jpg" };
      static char pp[8][256]; const char *p[8];
      for (int i = 0; i < 8; i++) { arq(pp[i], sizeof pp[i], f[i]); p[i] = pp[i]; }
      extras_shot_relacionados(t, a, p, 8); } }
  int prontas = 0;
  { const char *imgs[] = { "fundo-hero.jpg", "logo-pt-laranja.png", "fundo-aval.jpg", "elenco-gosling.jpg", "capa-trilha-1000.jpg" };
    char v[5][256];
    for (int i = 0; i < 5; i++) arq(v[i], sizeof v[i], imgs[i]);
    for (int k = 0; k < 600 && prontas < 5; k++) {
      prontas = 0; tex_novo_quadro();
      for (int i = 0; i < 5; i++) prontas += tex_obter(v[i]) != 0;
      tex_bombear(12); SDL_Delay(5);
    } }
  CONF(prontas == 5, "arte de Blade Runner 2049 carregada");
  for (int i = 0; i < 240 && !detail_assentado(); i++) quadros(1);
  assentar();
  CONF(detail_assentado() && cbAtivo(), "Cinema B aberto pelo fluxo de producao");
}
int main(int argc, char **argv) {
  saida = argc > 1 ? argv[1] : ".";
  dir = getenv("NUVIO_DADOS"); assets = getenv("CINEMAB_ASSETS");
  assert(dir && assets);
  setenv("TZ", "America/Sao_Paulo", 1); tzset();
  dados_iniciar(dir);
  { char aj[200]; snprintf(aj, sizeof aj, "idioma %d\ntrailerHero 0\ntrailerAuto 0\nselected_theme 12\n", IDIOMA_PT);
    assert(dados_gravar_leve("ajustes.txt", aj)); ajustes_dir(dir); }
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_Window *win = SDL_CreateWindow("cinemab", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));
  glGenTextures(1, &alvo); glBindTexture(GL_TEXTURE_2D, alvo);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  gfx_tamanho_alvo(W, H); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(96);
  gfx_icones_dir("deploy/app/art"); logoapp_iniciar("deploy/app/art");
  app_shot_sessao_pronta(); ponteiro_teste_janela(W, H);
  CONF(!strcmp(idioma_iso(ajustes_idioma()), "pt"), "locale pt");

  abrir();
  gravar("S0qpxJ");                            // CF-01 Hero
  static const char *const PRANCHA[CB_NSEC] = { "epi", "IiIUs", "XQLF1", "nNJFD", "NYsxa", "XI03p",
                                                "rtLxj", "XjC19", "qN4h1", "LNm7m", "Che8Q" };
  for (int i = 0; i < CB_NSEC; i++) {
    int antes = cbSecao();
    tecla(SDLK_DOWN); assentar();
    if (cbSecao() == antes && antes == CB_COL) {   // CF-14: o Baixo entra em «Mais como este»
      gravar("ZhZ2N");
      tecla(SDLK_DOWN); assentar();
    }
    if (cbSecao() == antes || cbSecao() < 0) { printf("  secao parou em %d\n", antes); break; }
    if (getenv("CB_LONGO")) { assentar(); assentar(); assentar(); }
    gravar(PRANCHA[cbSecao()]);
  }
  printf("cinemab_filme_shot: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
