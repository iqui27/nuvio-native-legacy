// Cinema B · todas as secoes da serie (Ruptura, T2:E4) desenhadas pelo fluxo
// de producao, para comparar com as pranchas do Fluxo02.pen lado a lado.
// Abre o detalhe com detail_abrir, desce secao por secao com a tecla e grava
// um PNG 1920 x 1080 por estado (<specId>-app.png). Sem rede nem Trakt.
// Uso: bash tests/cinemab_shot.sh <dir de saida>
#include "../src/detail.c"
#include "../src/dados.h"
#include "../src/ponteiro.h"
#include "../src/logoapp.h"
#include "../src/app.h"
#include "../src/vistoep.h"
#include <SDL2/SDL_image.h>
#include <assert.h>

#define W 1920
#define H 1080
#define ID "tt11280740"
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
  snprintf(ci.imdb, sizeof ci.imdb, "%s", ID);
  strcpy(ci.tipo, "series"); strcpy(ci.titulo, "Ruptura");
  strcpy(ci.genero, "Drama · Mistério"); strcpy(ci.meta, "2022–2025");
  strcpy(ci.direcao, "Ben Stiller");
  strcpy(ci.sinopse, "Mark lidera uma equipe de funcionários de escritório cujas memórias foram divididas cirurgicamente entre a vida pessoal e o trabalho.");
  arq(ci.backdrop, sizeof ci.backdrop, "hero-1920.jpg");
  arq(ci.backdropCatalogo, sizeof ci.backdropCatalogo, "hero-1920.jpg");
  arq(ci.logo, sizeof ci.logo, "logo-oficial-1600.png");
  { const char *nomes[] = { "Adam Scott", "Britt Lower", "Tramell Tillman", "Zach Cherry", "Patricia Arquette", "John Turturro", "Christopher Walken" };
    const char *papeis[] = { "Mark Scout", "Helly R.", "Seth Milchick", "Dylan G.", "Harmony Cobel", "Irving B.", "Burt G." };
    const char *fotos[] = { "elenco-adam-scott-original.jpg", "elenco-britt-lower.jpg", "elenco-tramell-tillman.jpg", "elenco-zach-cherry.jpg",
                            "elenco-patricia-arquette.jpg", "elenco-john-turturro.jpg", "elenco-christopher-walken.jpg" };
    ci.nElenco = 7;
    for (int i = 0; i < 7; i++) {
      snprintf(ci.elenco[i].nome, sizeof ci.elenco[i].nome, "%s", nomes[i]);
      snprintf(ci.elenco[i].papel, sizeof ci.elenco[i].papel, "%s", papeis[i]);
      arq(ci.elenco[i].foto, sizeof ci.elenco[i].foto, fotos[i]);
    } }
  ci.nTemporadas = 2; ci.temporadas[0] = 1; ci.temporadas[1] = 2;
  ci.nota = 84; ci.temporada = 2; ci.episodio = 4; ci.progresso = 50; ci.restanteMin = 27;
  strcpy(ci.nomeEpisodio, "Vale da aflição");
  cat_definir_tudo(&ci, 1, NULL, 0);
  { const char *t2[] = { "Olá, Ms. Cobel", "Adeus, Mrs. Selvig", "Quem é vivo sempre aparece", "Vale da aflição", "Cavalo de Troia",
                         "Atacama", "Química", "Doce Vitriol", "O depois", "Cold Harbor" };
    const char *datas[] = { "2025-01-17", "2025-01-24", "2025-01-31", "2025-02-06", "2025-02-14", "2025-02-21", "2025-02-28", "2025-03-07", "2025-03-14", "2025-03-21" };
    const int dur[] = { 56, 51, 49, 54, 50, 47, 49, 53, 55, 76 };
    const int nota[] = { 84, 80, 79, 81, 83, 86, 88, 85, 90, 92 };
    const char *img[] = { "s2e03-w300.jpg", "s2e03-w300.jpg", "s2e03-w300.jpg", "s2e04-1920.jpg", "s2e05-w300-pb.jpg", "s2e06-w300-pb.jpg" };
    CatEp eps[19] = { 0 };
    for (int i = 0; i < 9; i++) { eps[i].temporada = 1; eps[i].episodio = i + 1; vistoep_definir(ID, 1, i + 1, 1); }
    for (int i = 0; i < 10; i++) {
      CatEp *e = &eps[9 + i];
      e->temporada = 2; e->episodio = i + 1; e->nota = e->notaImdb = nota[i];
      snprintf(e->nome, sizeof e->nome, "%s", t2[i]);
      snprintf(e->dataIso, sizeof e->dataIso, "%s", datas[i]);
      snprintf(e->duracao, sizeof e->duracao, "%dm", dur[i]);
      if (i < 6) arq(e->thumb, sizeof e->thumb, img[i]);
    }
    strcpy(eps[12].sinopse, "A equipe participa de uma atividade em grupo.");
    cat_definir_episodios(0, eps, 19);
    for (int i = 1; i <= 3; i++) vistoep_definir(ID, 2, i, 1); }
  { char c[100], t[900];
    snprintf(c, sizeof c, "frases-%s.txt", ID);
    snprintf(t, sizeof t, "# nuvio seriefrases v1\n%lld\tRuptura\t0\n"
             "Q\tMark Scout\tEu não sei quem ela é, mas eu sei quem eu sou.\n"
             "Q\tHelly R.\tEu não sou uma pessoa. Sou uma prisioneira.\n"
             "Q\tSeth Milchick\tA diversão é obrigatória.\n"
             "F\tEmissora\tApple TV+\n", (long long)time(NULL));
    assert(dados_gravar_leve(c, t)); }
  const HomeItem origem = { 0 };
  detail_abrir(&origem);
  { const int temps[] = { 1, 2 };
    const char *tr[] = { "Trailer oficial da 2ª temporada", "Teaser", "Por trás das câmeras", "Bastidores", "Abertura" };
    char a[5][256]; const char *mini[5];
    const char *f[] = { "s2e04-alt2-w1280.jpg", "hero-1920.jpg", "fundo-corredor-vermelho.jpg", "fundo-elevador.jpg", "fundo-escritorio.jpg" };
    for (int i = 0; i < 5; i++) { arq(a[i], sizeof a[i], f[i]); mini[i] = a[i]; }
    extras_shot_titulo(ID, temps, 2, tr, 5, 16, 24);
    extras_shot_conteudo(ID,
      "[{\"id\":417593,\"username\":\"Cortney\",\"language\":\"en\",\"created_at\":\"2022-04-26T12:00:00Z\",\"comment\":\"Give it time! This show is a slow burn and I have to admit, it almost lost me a couple of episodes in. Wow, was I wrong.\",\"likes\":124,\"user_rating\":9},"
      "{\"id\":417594,\"username\":\"mayer\",\"language\":\"en\",\"created_at\":\"2022-04-30T12:00:00Z\",\"comment\":\"No spoilers here, but the finale is excellent.\",\"likes\":37,\"user_rating\":8},"
      "{\"id\":417595,\"username\":\"no\",\"language\":\"en\",\"created_at\":\"2022-05-02T12:00:00Z\",\"comment\":\"The ending reveals who Ms. Casey really is.\",\"likes\":5,\"user_rating\":0,\"spoiler\":true}]", mini);
    extras_shot_ficha(ID,
      "{\"first_air_date\":\"2022-02-18\",\"last_air_date\":\"2025-03-21\",\"tagline\":\"Viver para trabalhar.\","
      "\"created_by\":[{\"name\":\"Dan Erickson\"}],\"networks\":[{\"name\":\"Apple TV+\"}]}"); }
  int prontas = 0;
  { const char *imgs[] = { "hero-1920.jpg", "logo-oficial-1600.png", "s2e04-1920.jpg", "s2e03-w300.jpg", "elenco-adam-scott-original.jpg" };
    char u[5][256];
    for (int i = 0; i < 5; i++) arq(u[i], sizeof u[i], imgs[i]);
    for (int k = 0; k < 600 && prontas < 5; k++) {
      prontas = 0; tex_novo_quadro();
      for (int i = 0; i < 5; i++) prontas += tex_obter(u[i]) != 0;
      tex_bombear(12); SDL_Delay(5);
    } }
  CONF(prontas == 5, "arte de Ruptura carregada");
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
  gravar("OtT0u-app");                         // CB-01 Hero
  // A prancha de cada secao pelo id dela (CB_NOME), nao pela ordem: a amostra
  // nao tem Avaliacoes nem Musica, e a ordem desalinhava as capturas.
  static const char *const PRANCHA[CB_NSEC] = { "a7mk1", "gKbVc", "ylIQ8", "pjEYS", "DdBCd", "colecao-XI03p",
                                                "Ptpe3", "u2h42", "RnFut", "swaSq", "ftH4Y" };
  for (int i = 0; i < CB_NSEC; i++) {
    int antes = cbSecao();
    tecla(SDLK_DOWN); assentar();
    if (cbSecao() == antes || cbSecao() < 0) { printf("  secao parou em %d\n", antes); break; }
    if (getenv("CB_LONGO")) { assentar(); assentar(); assentar(); }
    gravar(PRANCHA[cbSecao()]);
    if (cbSecao() == 0) {   // CB-02 com o episodio visto: T2 E3 concluido
      tecla(SDLK_LEFT); assentar(); gravar("a7mk1-visto");
      tecla(SDLK_RIGHT); assentar();
    }
  }
  printf("cinemab_shot: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
