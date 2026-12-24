// CAPTURAS DA AGENDA DA TV (Fluxo 02, AG-01 a AG-11), sem conta e sem rede.
//
// Os dados sao SINTETICOS e iguais aos das pranchas de 22/12 (mesmos titulos,
// datas, notas e manchetes), para a captura se sobrepor a elas. As telas sao
// alcancadas pelas TECLAS do controle, o mesmo caminho do aparelho.
//
// Uso: bash tests/f02_agenda_shot.sh <pasta de saida>
//   NUVIO_SHOT_ARTES  pasta com dexter/silo/severance/foundation/beef/bluelights
//                     (.png), silo-cartaz e silo-capa; sem ela, a arte do pacote
//   NUVIO_SHOT_VIDRO=0  material solido
#include "agenda.h"
#include "agendaui.h"
#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "gfx.h"
#include "ilha.h"
#include "layout.h"
#include "noticia.h"
#include "noticias.h"
#include "perfis.h"
#include "ponteiro.h"
#include "shot_arte.h"
#include "tex_cache.h"
#include "text.h"
#include "vistoep.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo);

static SDL_Window *win;
static const char *saida;
static int semTexto;

static const char *arte(const char *nome, int reserva) {
  static char cam[8][300];
  static int k;
  const char *d = getenv("NUVIO_SHOT_ARTES");
  k = (k + 1) % 8;
  if (d && *d) {
    snprintf(cam[k], sizeof cam[k], "%s/%s.png", d, nome);
    if (access(cam[k], R_OK) == 0) return cam[k];
  }
  snprintf(cam[k], sizeof cam[k], "deploy/app/art/%02d.jpg", reserva);
  return cam[k];
}

static void gravar(const char *nome) {
  char cam[600];
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  int y;
  assert(pix && s);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  for (y = 0; y < 1080 * 1920; y++) pix[y * 4 + 3] = 255;
  for (y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(cam, sizeof cam, "%s/%s.png", saida, nome);
  assert(IMG_SavePNG(s, cam) == 0);
  printf("captura: %s\n", cam);
  SDL_FreeSurface(s); free(pix);
}

static double gasto;
static void quadros(int n, const char *nome) {
  int i;
  gasto = 0;
  for (i = 0; i < n; i++) {
    Uint32 agora = SDL_GetTicks();
    Uint64 t0;
    SDL_PumpEvents();
    ponteiro_quadro(agora);
    txt_novo_quadro(); tex_novo_quadro(); tex_bombear(32); gfx_novo_quadro();
    agendaui_atualizar(1.0f / 60.0f, agora);
    // No Mesa por software um quadro custa segundos com a maquina cheia: as
    // molas andam em todos, o desenho so nos que pedem arte e texto e no fim.
    if (i >= 4 && i % 8 && i < n - 6) continue;
    glClearColor(0.051f, 0.051f, 0.051f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    t0 = SDL_GetPerformanceCounter();
    agendaui_desenhar(agora);
    if (i >= n - 5) gasto += (double)(SDL_GetPerformanceCounter() - t0) * 1000.0 / (double)SDL_GetPerformanceFrequency();
    ilha_relogio_visivel(1);
    ilha_posicionar(ILHA_POS_AGENDA);
    ilha_coberta(agendaui_menu_aberto());
    ilha_desenhar(agora);
    if (i == n - 1 && nome) gravar(nome);   // antes do cursor
    ponteiro_desenhar();
    SDL_GL_SwapWindow(win);
  }
  if (nome) {
    int it, pend, q; long b, bq;
    tex_estatisticas(&it, &pend, &b, &q, &bq);
    printf("[vidro] fosco %d, qualidade %d, com fonte %d, chapados %d, capturas %d\n", ajustes_vidro_fosco(), ajustes_vidro_qualidade(),
           gfx_vidro_com_fonte, gfx_vidro_chapados, gfx_vidro_capturas);
    printf("[custo] %s: desenho %.2f ms/quadro de CPU, %d texturas quentes, %ld KB\n", nome, gasto / 5.0, q, bq / 1024);
  }
}

static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  agendaui_evento(&e);
  e.type = SDL_KEYUP;
  agendaui_evento(&e);
}

static void entregar(const SDL_Event *e) { agendaui_evento((SDL_Event *)e); }
// O gesto que devolve o cursor depois das setas (movimento continuo) e a parada
// em cima do alvo.
static void aponta(int x, int y) {
  SDL_Event e;
  int i;
  memset(&e, 0, sizeof e);
  e.type = SDL_MOUSEMOTION;
  SDL_Delay(420);
  for (i = 6; i >= 0; i--) {
    e.motion.x = x + i * 40; e.motion.y = y;   // de lado: na diagonal ele passaria pelos dias
    ponteiro_evento(&e, entregar);
    SDL_Delay(40);
  }
  SDL_Delay(420);
  e.motion.x = x + 2;
  ponteiro_evento(&e, entregar);
}

static void ajustes(int reduz) {
  char cam[600];
  FILE *f;
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dados_dir());
  f = fopen(cam, "w");
  assert(f);
  fprintf(f, "performanceAutoVersaoLocal 1\nidioma %d\nanimacoes %d\n", getenv("NUVIO_SHOT_IDIOMA") ? atoi(getenv("NUVIO_SHOT_IDIOMA")) : 0, reduz);
  shot_arte_material(f);
  fclose(f);
  ajustes_dir(dados_dir());
  // O veto do vidro fosco e por GPU, e o llvmpipe do Xvfb nao entra na lista
  // das TVs: NUVIO_SHOT_VIDRO_FOSCO=1 (o .sh poe) liga o material das pranchas.
  ajustes_teste_vidro_env();
}

static void poe(char *dst, size_t tam, const char *imdb, const char *titulo, const char *poster, int sit, int t, int e,
                const char *prox, const char *ult, const char *sinopse, const char *tipo, const char *rede, int dur,
                const char *fundo) {
  size_t n = strlen(dst);
  snprintf(dst + n, tam - n, "%s\t%s\t%s\t%d\t%d\t%d\t%s\t%s\t%s\t%lld\t%s\t%s\t%s\t%d\t%d\t%s\t%s\n", imdb, titulo,
           poster, sit, t, e, "", prox, ult, 4000000000LL, sinopse, tipo, rede, dur, t, "Drama", fundo);
}

// `silo` = o id da serie do modal: outro id e outra pagina de noticia em cache.
static void dados(const char *silo, int comDados, const char *lembretes) {
  static char cache[60000];
  static CatItem ci[64];
  int i, n = 0;
  char nome[120], txt[4096], linha[80];
  long long agora = (long long)time(NULL);
  cache[0] = 0;
  memset(ci, 0, sizeof ci);
  if (comDados) {
    const char *S[6][3] = { { "tt31000001", "Dexter: Resurrection", "dexter" }, { silo, "Silo", "silo" },
                            { "tt31000003", "Severance", "severance" }, { "tt31000004", "Foundation", "foundation" },
                            { "tt31000005", "BEEF", "beef" }, { "tt31000006", "Blue Lights", "bluelights" } };
    static const char *const SIN[2] = {
      "Navegando pela sua crise de meia-idade, Dexter não encontra alívio nem no seu passado "
      "enquanto novos crimes assolam a sua comarca.",
      "Num futuro tóxico, milhares de pessoas vivem num silo subterrâneo, sob regras que ninguém pode questionar." };
    static const char *const PROX[6] = { "2026-11-08", "2026-11-14", "2026-11-19", "2026-11-26", "", "" };
    static const char *const ULT[6] = { "2026-11-01", "2026-09-03", "2025-03-21", "2025-09-12", "2026-04-16", "2026-11-03" };
    static const int T[6] = { 2, 4, 3, 4, 0, 0 }, E[6] = { 3, 1, 1, 1, 0, 0 }, D[6] = { 58, 49, 0, 0, 0, 0 };
    for (i = 0; i < 6; i++) {
      char cz[40];
      snprintf(cz, sizeof cz, "%s-cartaz", S[i][2]);
      poe(cache, sizeof cache, S[i][0], S[i][1], arte(cz, i), AG_VOLTANDO, T[i], E[i], PROX[i], ULT[i],
          i < 2 ? SIN[i] : "", i == 0 ? "standard" : i < 4 ? "premiere" : "finale",
          i == 0 ? "Paramount+" : i < 4 ? "Apple TV+" : "", D[i], arte(S[i][2], i));
      snprintf(ci[n].imdb, sizeof ci[n].imdb, "%s", S[i][0]);
      snprintf(ci[n].titulo, sizeof ci[n].titulo, "%s", S[i][1]);
      snprintf(ci[n].tipo, sizeof ci[n].tipo, "series");
      snprintf(ci[n].poster, sizeof ci[n].poster, "%s", arte(cz, i));
      ci[n].naLista = 1;
      if (i == 1) {
        snprintf(ci[n].provNome, sizeof ci[n].provNome, "Apple TV+");
        snprintf(ci[n].alugNome, sizeof ci[n].alugNome, "Prime Video");
      }
      n++;
    }
    for (i = 0; i < 48; i++) {
      char id[24], t[40];
      snprintf(id, sizeof id, "tt32%06d", i);
      snprintf(t, sizeof t, "Uma série sem data %02d", i + 1);
      poe(cache, sizeof cache, id, t, arte("beef-cartaz", 7), AG_VOLTANDO, 0, 0, "", "2025-01-10", "", "", "", 0, "");
      snprintf(ci[n].imdb, sizeof ci[n].imdb, "%s", id);
      snprintf(ci[n].titulo, sizeof ci[n].titulo, "%s", t);
      snprintf(ci[n].tipo, sizeof ci[n].tipo, "series");
      ci[n++].naLista = 1;
    }
  }
  dados_gravar("agenda-p1.txt", cache);
  dados_gravar("lembretes-p1.txt", lembretes);
  { static const char *const M[4][2] = {
      { "Collider", "3 Seasons Later, 'Silo's Best Line Still Defines Apple TV's Sci-Fi Masterpiece" },
      { "MacRumors", "Apple TV Reportedly Planning 'Silo' Spinoff" },
      { "Apple World Today", "The final season of Apple TV's 'Silo' may be followed by a new series set in the same world" },
      { "Religion Unplugged", "TV Series 'Silo' Is More Than Dystopia, But A Theology Of Truth And Its Keepers" } };
    static const int H[4] = { 2, 8, 19, 24 * 37 };
    size_t u = (size_t)snprintf(txt, sizeof txt, "%lld\n", agora);
    for (i = 0; i < 4; i++)
      u += (size_t)snprintf(txt + u, sizeof txt - u, "%ld\t%s\t%s\t%s\t%lld\t%s\n", 20261108L - i, "2 out", M[i][0], M[i][1],
                            agora - (long long)H[i] * 3600LL, i || !semTexto ? "https://worker.test/arc" : "https://collider.com/silo-best-line/");
    snprintf(nome, sizeof nome, "noticias2-%s-pt.txt", silo);
    dados_gravar_leve(nome, txt);
    snprintf(linha, sizeof linha, "20261107\t7 nov\tCollider\t");
    snprintf(txt, sizeof txt, "%lld\n%s'Dexter: Resurrection' Star Jack Alcott Teases Harrison's Next Chapter\t%lld\t%s\n", agora, linha,
             agora - 7200LL, "https://worker.test/arc");
    dados_gravar_leve("noticias2-tt31000001-pt.txt", txt); }
  // A ida e volta ao perfil 2 e o caminho publico para reler o disco.
  perfis_definir_ativo(2); agenda_iniciar();
  perfis_definir_ativo(1); agenda_iniciar();
  cat_definir_tudo(ci, n, NULL, 0);
  agendaui_iniciar();
}

static SDL_atomic_t redeParada;   // 1 = o Cinemeta ainda nao respondeu
static char *cinemeta(const char *url, int seg, const char *const *cab, int *st) {
  static const struct { int e; const char *nome, *dia, *nota; } V[6] = {
    { 5, "Memory", "2026-07-30", "8.6" },  { 6, "The Drive", "2026-08-06", "8.9" }, { 7, "Radio", "2026-08-13", "8.3" },
    { 8, "Gray Goo", "2026-08-20", "9.0" }, { 9, "Farewell", "2026-08-27", "9.3" }, { 10, "Troy", "2026-09-03", "9.5" } };
  char js[2400];
  size_t u;
  int i;
  (void)seg; (void)cab;
  *st = 404;
  while (SDL_AtomicGet(&redeParada)) SDL_Delay(20);
  if (!strstr(url, "/meta/series/tt3100")) return NULL;
  u = (size_t)snprintf(js, sizeof js, "{\"meta\":{\"name\":\"Silo\",\"videos\":[");
  for (i = 0; i < 6; i++)
    u += (size_t)snprintf(js + u, sizeof js - u, "%s{\"season\":3,\"episode\":%d,\"name\":\"%s\",\"rating\":\"%s\",\"released\":\"%sT07:00:00.000Z\"}",
                          i ? "," : "", V[i].e, V[i].nome, V[i].nota, V[i].dia);
  snprintf(js + u, sizeof js - u, "]}}");
  *st = 200;
  return strdup(js);
}
static char *pagina(const char *url, const char *corpo, int *st) {
  char js[4096];
  (void)corpo;
  if (!strstr(url, "/v1/noticia?u=")) { *st = strstr(url, "collider.com") ? 202 : 404; return *st == 202 ? strdup("") : NULL; }
  snprintf(js, sizeof js,
    "{\"url\":\"https://collider.com/silo-best-line/\",\"titulo\":\"3 Seasons Later, 'Silo's Best Line Still Defines Apple TV's Sci-Fi Masterpiece\","
    "\"resumo\":\"Three seasons in, one line from the first hour still frames every choice the people of Silo make, and the final season is about to test it.\","
    "\"imagem\":\"%s\",\"site\":\"Collider\",\"paragrafos\":["
    "\"In its first hour, Silo hands the audience a single line about what people are allowed to ask, and then spends three seasons testing it. The series returns to that idea every time a character reaches for the truth.\","
    "\"Set in an underground community of ten thousand people, the story follows the rules that hold the place together and the cost of questioning them. Each season widens the frame without letting go of that first premise.\","
    "\"With the final season on the way, the line reads less like a warning and more like a promise, and the people of the silo have to choose what to do with what they have learned.\","
    "\"Whatever happens next, the series earned its place by trusting one simple sentence to carry the weight of a whole world, and by letting the answers cost something.\"]}",
    arte("silo-capa", 12));
  *st = 200;
  return strdup(js);
}

int main(int argc, char **argv) {
  SDL_GLContext gl;
  AgEp h[8];
  int k, est;
  const char *S = "tt31000002", *suf = getenv("NUVIO_SHOT_SUFIXO") ? getenv("NUVIO_SHOT_SUFIXO") : "";
  char nome[80];
#define FOTO(n, q) do { snprintf(nome, sizeof nome, "%s%s", n, suf); quadros(q, nome); } while (0)
  saida = argc > 1 ? argv[1] : ".";
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  win = SDL_CreateWindow("Agenda", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win);
  ponteiro_iniciar();
  ponteiro_teste_janela(1920, 1080);
  gl = SDL_GL_CreateContext(win);
  assert(gl);
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(160);
  gfx_icones_dir("deploy/app/art");
  dados_iniciar(".");
  if (!getenv("NUVIO_DADOS") || strcmp(dados_dir(), getenv("NUVIO_DADOS"))) {
    printf("FALHA: dados_dir() e [%s]. Rode por tests/f02_agenda_shot.sh.\n", dados_dir());
    return 1;
  }
  { const char *n[1] = { "Marina" }; perfis_teste_definir(n, NULL, 1, 1); }
  agenda_definir_hoje("2026-11-08");
  agenda_rede_teste(cinemeta);
  noticia_rede_teste(pagina);
  ajustes(0);

  dados(S, 0, "");
  FOTO("QTVwT", 90);
  tecla(SDLK_UP); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  FOTO("x-mes-sem-series", 60);

  dados(S, 1, "tt31000003\t2026-11-19\t0\t2026-10-20\n");
  FOTO("rBjFX", 90);
  tecla(SDLK_UP);
  FOTO("pNnVT", 60);
  // Filme do foco: a linha que cresce, quadro a quadro.
  tecla(SDLK_DOWN);
  quadros(40, NULL);
  tecla(SDLK_DOWN);
  for (k = 1; k <= 4; k++) { char f[24]; snprintf(f, sizeof f, "filme-foco-%d", k); FOTO(f, 2); }
  for (k = 0; k < 9; k++) tecla(SDLK_DOWN);
  FOTO("x-lista-rolada", 90);
  for (k = 0; k < 60; k++) tecla(SDLK_DOWN);
  FOTO("x-lista-fim", 120);

  agendaui_iniciar();
  tecla(SDLK_UP); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  FOTO("l8m0R", 90);
  // O controle por ponteiro (LG) poe o foco na barra sem tirar o dia 8 da
  // escolha; pelas setas o caminho do dia 8 passa antes pelo dia 1.
  aponta(1070, 241);   // acorda o cursor: os alvos so entram com ele a vista
  quadros(8, NULL);
  aponta(1070, 241);
  FOTO("vKJTM", 60);
  ponteiro_ocultar();
  agendaui_iniciar();
  tecla(SDLK_UP); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); tecla(SDLK_UP); tecla(SDLK_UP);
  FOTO("x-barra-setas", 60);
  agendaui_iniciar();
  tecla(SDLK_UP); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); tecla(SDLK_RETURN);
  FOTO("TeO8y", 60);
  tecla(SDLK_RETURN);
  FOTO("x-modal-titulo-longo", 60);
  tecla(SDLK_BACKSPACE);
  quadros(40, NULL);
  tecla(SDLK_BACKSPACE); tecla(SDLK_RIGHT);
  FOTO("x-dia-vazio", 60);

  agendaui_iniciar();
  SDL_AtomicSet(&redeParada, 1);
  tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  FOTO("x-modal-carregando", 60);
  SDL_AtomicSet(&redeParada, 0);
  for (k = 0; k < 300; k++) { agenda_historico(S, h, 8, &est); if (est == AG_HIST_PRONTO) break; SDL_Delay(10); }
  for (k = 0; k < 6; k++) vistoep_definir(S, 3, 5 + k, 0);
  FOTO("P6BzA", 90);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  FOTO("x-modal-foco3", 40);
  tecla(SDLK_RETURN);
  quadros(40, NULL);
  SDL_Delay(400);
  quadros(20, NULL);
  SDL_Delay(300);
  FOTO("iiiPf", 90);
  tecla(SDLK_DOWN);
  quadros(40, NULL);
  SDL_Delay(400);
  FOTO("x-manchete-2", 60);
  tecla(SDLK_UP);
  tecla(SDLK_RETURN);
  FOTO("wV6ul", 90);
  for (k = 0; k < 3; k++) tecla(SDLK_DOWN);
  FOTO("x-artigo-rolado", 60);
  for (k = 0; k < 20; k++) tecla(SDLK_DOWN);
  FOTO("x-artigo-fim", 90);

  dados(S, 1, "tt31000003\t2026-11-19\t0\t2026-10-20\ntt31000002\t2026-11-14\t0\t2026-11-02\n");
  tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  FOTO("XBhaf", 90);

  semTexto = 1;
  dados("tt31000012", 1, "tt31000003\t2026-11-19\t0\t2026-10-20\n");
  tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  quadros(30, NULL);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  quadros(20, NULL);
  tecla(SDLK_RETURN);
  SDL_Delay(500);
  FOTO("FguK1", 120);

  ajustes(1);
  dados(S, 1, "tt31000003\t2026-11-19\t0\t2026-10-20\n");
  quadros(20, NULL);
  tecla(SDLK_DOWN);
  FOTO("x-reduzido-1-quadro", 1);
  printf("PASS\n");
  return 0;
}
