// Ficha da pessoa no Cinema B com os dados das pranchas: Ryan Gosling
// (CF-06 a CF-11, CF-29, CF-30) e Adam Scott (CS-01 a CS-06, CS-11, CS-12), para comparar lado a lado.
// filmo.c no caminho do Cinema B, ficha de fixture (fixtures/filmocb), relogio
// parado em 21:33 e a cor de destaque pelo corviva.txt. Sem rede nem conta.
// Uso: <binario> <dir de saida>   PESSOA=gosling|scott  CINEMAB_ASSETS=<artes>
#define detail_cinema_b shot_cinema_b
#include "../src/filmo.c"
#undef detail_cinema_b
int shot_cinema_b(void) { return 1; }
#include "../src/filmodados.h"
#include "../src/pessoa.h"
#include "../src/dados.h"
#include "../src/catalogo.h"
#include "../src/corviva.h"
#include "../src/logoapp.h"
#include "../src/ilha.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
static FdFicha fixture;
void fd_abrir(void) {}
void fd_atualizar(void) {}
const FdFicha *fd_ficha(void) { return &fixture; }
void fd_enriquecer(int i) { (void)i; }
int fd_preparado(int i) { return i >= 0 && i < fixture.n; }
int fd_quiz(int i, FmQuiz *q) { (void)i; (void)q; return 0; }
int fd_tentativas(int i) { (void)i; return 2; }
void fd_falhou(int i) { (void)i; }
int fd_marcar(int i, int como, int release, int remover) { (void)i; (void)como; (void)release; (void)remover; return 0; }
void fd_seguir(void) { fixture.seguindo = !fixture.seguindo; }
void fd_sobre(void) {}
const char *fd_aviso(void) { return ""; }
time_t time(time_t *dst) { if (dst) *dst = (time_t)1796074380; return (time_t)1796074380; }

static const char *assets, *dirSaida;
static int falhas, scott;
static Uint32 agora;
#define CONF(c, m) do { if (c) printf("  ok: %s\n", m); else { printf("  FALHA: %s\n", m); falhas++; } } while (0)
static char *ler(const char *nome, const char *ext) {
  char c[300]; FILE *f; long n; char *s;
  snprintf(c, sizeof c, "tests/fixtures/filmocb/%s.%s", nome, ext);
  f = fopen(c, "rb"); assert(f);
  fseek(f, 0, SEEK_END); n = ftell(f); rewind(f);
  s = calloc(1, (size_t)n + 1); assert(s && fread(s, 1, (size_t)n, f) == (size_t)n); fclose(f);
  return s;
}
static FmCredito *credito(const char *titulo) {
  for (int i = 0; i < fixture.n; i++) if (!strcmp(fixture.c[i].titulo, titulo)) return &fixture.c[i];
  return NULL;
}
static void fundoDe(const char *titulo, const char *arqv) {
  FmCredito *c = credito(titulo);
  CONF(c != NULL, titulo);
  if (c) snprintf(c->fundo, sizeof c->fundo, "%s/%s", assets, arqv);
}
static void montar(void) {
  const char *nome = scott ? "scott" : "gosling";
  char *json = ler(nome, "json"), *tsv = ler(nome, "tsv"), *l;
  long id = scott ? 36801 : 30614;
  assert(pessoa_ler(id, json, "2026-12-01"));
  fixture.pessoa = id; fixture.n = pessoa_n_creditos(); fixture.pronto = 1;
  memcpy(fixture.c, pessoa_creditos(), (size_t)fixture.n * sizeof *fixture.c);
  snprintf((char *)pessoa_foto(), 200, "%s/%s", assets, scott ? "elenco-adam-scott-original.jpg" : "elenco-gosling-grande.jpg");
  for (int i = 0; i < fixture.n; i++) { fixture.c[i].poster[0] = fixture.c[i].fundo[0] = 0; fixture.st[i].estado = fixture.c[i].proximo ? FM_EM_BREVE : FM_NAO; }
  for (l = strtok(tsv, "\n"); l; l = strtok(NULL, "\n")) {
    long t; int est, pct, i; char po[160];
    if (sscanf(l, "%ld\t%d\t%d\t%159s", &t, &est, &pct, po) != 4) continue;
    for (i = 0; i < fixture.n && fixture.c[i].tmdb != t; i++) {}
    if (i >= fixture.n) continue;
    if (po[0] != '-') snprintf(fixture.c[i].poster, sizeof fixture.c[i].poster, "%s/%s", assets, po);
    if (!fixture.c[i].proximo) fixture.st[i].estado = est == 2 ? FM_VISTO : est == 1 ? FM_ANDA : FM_NAO;
    fixture.st[i].pct = est == 2 ? 100 : pct; fixture.st[i].como = est == 2 ? FM_COMO_QUIZ : 0;
    fixture.st[i].epsVistos = fixture.c[i].tv ? est == 2 ? fixture.c[i].eps : (fixture.c[i].eps * pct + 50) / 100 : -1;
  }
  // As parcerias, com foto: em producao vem do elenco no TMDB (parceria.c).
  { static const struct { const char *nome, *arq; int n; } PG[] = { { "Emma Stone", "emma-stone", 4 }, { "Marisa Tomei", "marisa-tomei", 2 }, { "Anthony Mackie", "anthony-mackie", 2 },
      { "Christina Hendricks", "christina-hendricks", 2 }, { "Steve Carell", "steve-carell", 2 }, { "Eva Mendes", "eva-mendes", 2 }, { "Ana de Armas", "ana-de-armas", 2 } },
      PS[] = { { "Amy Poehler", "amy-poehler", 5 }, { "Rashida Jones", "rashida-jones", 4 }, { "Seth Rogen", "seth-rogen", 4 }, { "Ken Marino", "ken-marino", 4 }, { "Paul Rudd", "paul-rudd", 4 }, { "Maya Rudolph", "maya-rudolph", 3 }, { "Clark Duke", "clark-duke", 3 } };
    static Parceiro pr[7];
    for (int k = 0; k < 7; k++) {
      pr[k].id = 1000 + k; pr[k].n = scott ? PS[k].n : PG[k].n;
      snprintf(pr[k].nome, sizeof pr[k].nome, "%s", scott ? PS[k].nome : PG[k].nome);
      snprintf(pr[k].foto, sizeof pr[k].foto, "%s/parceria-%s.jpg", assets, scott ? PS[k].arq : PG[k].arq);
      for (int i = 0, q = 0; i < fixture.n && q < pr[k].n; i++) if (!fixture.c[i].ruido && !fixture.c[i].proximo && fixture.c[i].poster[0]) { pr[k].tmdb[q] = fixture.c[i].tmdb; pr[k].tv[q++] = fixture.c[i].tv != 0; }
    }
    parceria_shot(id, pr, 7); }
  { FdLinha *p = &fixture.premios[fixture.np++];
    if (scott) { strcpy(p->nome, "Time 100"); p->ano = 2025; }
    else { strcpy(p->nome, "Globo de Ouro de melhor ator em comédia ou musical"); p->ano = 2017; strcpy(p->rel, "La La Land: Cantando Estações");
      strcpy(fixture.familia[0].nome, "Eva Mendes"); strcpy(fixture.familia[0].rel, "cônjuge"); fixture.nf = 1; } }
  // Os titulos em andamento e o de direcao unica, tambem no catalogo.
  { static CatItem ci[2]; FmCredito *c;
    if (scott) {
      c = credito("Ruptura"); assert(c); strcpy(c->imdb, "tt11280740");
      strcpy(ci[0].imdb, c->imdb); strcpy(ci[0].tipo, "series"); strcpy(ci[0].titulo, "Ruptura"); ci[0].temporada = 2; ci[0].episodio = 4; ci[0].progresso = 50;
      cat_definir_tudo(ci, 1, NULL, 0);
      fundoDe("Ruptura", "hero-1920.jpg");
    } else {
      c = credito("Blade Runner 2049"); assert(c); strcpy(c->imdb, "tt1856101");
      strcpy(ci[0].imdb, c->imdb); strcpy(ci[0].tipo, "movie"); strcpy(ci[0].titulo, "Blade Runner 2049"); ci[0].progresso = 56; ci[0].restanteMin = 72;
      c = credito("O Rio Perdido"); assert(c); strcpy(c->imdb, "tt2366608");
      strcpy(ci[1].imdb, c->imdb); strcpy(ci[1].tipo, "movie"); strcpy(ci[1].titulo, "O Rio Perdido"); strcpy(ci[1].meta, "2015 · 1h 35min");
      strcpy(ci[1].sinopse, "Numa cidade quase abandonada, uma mãe solteira entra num submundo macabro para salvar a casa, enquanto o filho descobre uma estrada que leva a uma cidade submersa.");
      cat_definir_tudo(ci, 2, NULL, 0);
      fundoDe("Blade Runner 2049", "fundo-elenco.jpg"); fundoDe("O Rio Perdido", "filmografia-fundo-o-rio-perdido.jpg");
    } }
  { FmResumo r; fm_resumo(fixture.c, fixture.st, fixture.n, &r); printf("  vistos %d de %d, andamento %d, creditos %d\n", r.visto, r.total, r.andamento, fixture.n); }
  free(json); free(tsv);
}
static void key(SDL_Keycode k) { SDL_Event e = { 0 }; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; filmo_evento(&e); }
static void quadro(float dt) {
  agora = SDL_GetTicks();
  SDL_PumpEvents(); tex_bombear(12);
  filmo_atualizar(dt);
  txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro();
  glViewport(0, 0, 1920, 1080); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  filmo_desenhar(1);
  ilha_relogio_visivel(1); ilha_posicionar(1); ilha_desenhar(agora);
}
static void so1(const char *nome) {
  static unsigned char px[1080][1920][4];
  char cam[900]; SDL_Surface *s;
  gfx_ambiente_descarregar();
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_ABGR8888); assert(s);
  for (int y = 0; y < 1080; y++) for (int x = 0; x < 1920; x++) {
    unsigned char *o = (unsigned char *)s->pixels + y * s->pitch + x * 4;
    memcpy(o, px[1079 - y][x], 3); o[3] = 255;
  }
  snprintf(cam, sizeof cam, "%s/%s.png", dirSaida, nome); assert(!IMG_SavePNG(s, cam)); SDL_FreeSurface(s);
  printf("gravado %s · aba %d zona %d\n", nome, filmo_aba(), fcZona);
}
static void gravar(const char *nome) { for (int i = 0; i < 90; i++) { quadro(1.f / 30); SDL_Delay(3); } so1(nome); }
int main(int argc, char **argv) {
  const char *cor;
  char t[600];
  GLuint tex, fbo;
  assert(argc > 1); dirSaida = argv[1];
  assets = getenv("CINEMAB_ASSETS"); scott = getenv("PESSOA") && !strcmp(getenv("PESSOA"), "scott");
  assert(assets); cor = scott ? "2D7CA4" : "CE470B";
  setenv("TZ", "UTC", 1); tzset();
  dados_iniciar(getenv("NUVIO_DADOS"));
  snprintf(t, sizeof t, "idioma %d\nselected_theme 12\n%s", IDIOMA_PT, getenv("CB_AJUSTES") ? getenv("CB_AJUSTES") : "");
  for (char *p = t; *p; p++) if (*p == ';') *p = '\n';
  assert(dados_gravar_leve("ajustes.txt", t)); ajustes_dir(dados_dir());
  snprintf(t, sizeof t, "cena 00000001 00000000\np3 00000001 1 0 %s 0d0d0d %s %s %s %s %s %s %s 0 0 0 0 0 0 0 000000\n", cor, cor, cor, cor, cor, cor, cor, cor);
  assert(dados_gravar_leve("corviva.txt", t)); corviva_carregar();
  for (int i = 0; i < 120; i++) corviva_quadro(1.f / 60, CORVIVA_SIMPLES, 0, 0);
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  { SDL_Window *w = SDL_CreateWindow("filmocb", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(w && SDL_GL_CreateContext(w)); }
  glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar()); ajustes_teste_vidro_env(); assert(txt_iniciar("deploy/app", 1)); tex_iniciar(128);
  gfx_icones_dir("deploy/app/art"); logoapp_iniciar("deploy/app/art"); extras_carregar("deploy/app/art");
  montar(); filmo_abrir();
  for (int i = 0; i < 60; i++) { quadro(1.f / 30); SDL_Delay(5); }
  gravar(scott ? "CS-01_destaques" : "CF-06_destaques");
  // Um passo na fila, no meio do caminho.
  key(SDLK_LEFT); for (int i = 0; i < 5; i++) quadro(1.f / 60); so1("passo");
  key(SDLK_RIGHT); key(SDLK_UP); CONF(fcZona == FZ_SEGUNDA, "↑ vai a Ver titulo"); key(SDLK_UP); CONF(fcZona == FZ_FILTRO, "↑ vai aos filtros");
  for (int i = 0; i < 6 && fcFil != FH_VOZ; i++) key(SDLK_RIGHT);
  CONF(fcFil == FH_VOZ, "filtro Voz"); gravar(scott ? "CS-04_voz" : "CF-09_voz");
  for (int i = 0; i < 6 && fcFil != FH_TODOS; i++) key(SDLK_LEFT);
  key(SDLK_DOWN); key(SDLK_DOWN); CONF(fcZona == FZ_REGUA, "↓ vai a regua"); key(SDLK_LEFT); gravar("historia-todos-regua");
  key(SDLK_UP); key(SDLK_UP); if (fcZona == FZ_SEGUNDA) key(SDLK_UP); key(SDLK_UP); CONF(fcZona == FZ_ABAS, "foco nas abas");
  key(SDLK_RIGHT); CONF(filmo_aba() == 1, "aba Filmografia"); key(SDLK_DOWN); CONF(fcZona == FZ_FILTRO, "foco nos papeis");
  gravar(scott ? "CS-02_grade" : "CF-07_grade");
  key(SDLK_DOWN); key(SDLK_RIGHT); key(SDLK_DOWN); gravar("grade-linha2");
  key(SDLK_UP); key(SDLK_UP);
  for (int i = 0; i < 8 && fcZona == FZ_FILTRO; i++) key(SDLK_RIGHT);
  key(SDLK_RIGHT); key(SDLK_RETURN); CONF(fcPa == 1, "folha Filtrar"); filtro.papel = 0; fcFolhaAbrir(1);
  for (int i = 0; i < 6 && fcPaC < 3; i++) key(SDLK_RIGHT);
  key(SDLK_RETURN); gravar(scott ? "CS-03_filtrar" : "CF-08_filtrar");
  { int t = fcPaTotal(&fixture); for (int i = 0; i < 5; i++) key(SDLK_DOWN); key(SDLK_RETURN); CONF(!fcPa && ni == t, "Ver N titulos aplica o filtro"); }
  gravar("grade-direcao"); filtro.papel = 0; preparar();
  key(SDLK_UP); key(SDLK_UP); CONF(fcZona == FZ_ABAS, "de volta as abas"); key(SDLK_RIGHT); CONF(filmo_aba() == 2, "aba Sobre"); key(SDLK_DOWN);
  gravar(scott ? "CS-05_sobre" : "CF-10_sobre");
  key(SDLK_DOWN); CONF(fcZona == FZ_PE, "↓ abre as parcerias"); gravar(scott ? "CS-11_parcerias" : "CF-29_parcerias");
  key(SDLK_RETURN); CONF(aba == 1 && fcParOn && ni == fcParF.n, "Filmografia so com a parceria"); gravar("grade-parceria");
  key(SDLK_UP); key(SDLK_UP); key(SDLK_RIGHT); key(SDLK_RIGHT); CONF(filmo_aba() == 3, "aba Conquistas"); key(SDLK_DOWN);
  gravar(scott ? "CS-06_conquistas" : "CF-11_conquistas");
  key(SDLK_LEFT); gravar("conquistas-visto"); key(SDLK_DOWN); key(SDLK_DOWN); CONF(fcZona == FZ_PE, "↓ ↓ vai as conquistas"); for (int i = 0; i < 5; i++) { static FcCq q; if (fcCqLer(&fixture, fcCqSel, &q) && q.curta) break; key(SDLK_RIGHT); }
  gravar(scott ? "CS-12_cinco" : "CF-30_cinco"); key(SDLK_RIGHT); gravar("conquista-ponta");
  key(SDLK_RIGHT); key(SDLK_RETURN); CONF(fcPa == 2, "Como conta"); gravar("como-conta");
  printf("filmocb_pessoa_shot: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
