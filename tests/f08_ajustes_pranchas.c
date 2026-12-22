// Fluxo 08 · Ajustes contra as pranchas de 22/12: chega a cada tela pelas
// teclas (o caminho de quem usa), grava o PNG e mede o custo do quadro.
// So dados sinteticos, numa pasta temporaria.
//   f08_ajustes_pranchas <roteiro> <pasta-saida>
// Roteiro, uma ordem por linha:
//   novo                 volta ao indice, tudo parado
//   k UP DOWN OK VOLTAR  teclas
//   f 30                 30 quadros de 1/60 s
//   op chave             anda pelas teclas ate a opcao (chave do disco)
//   topico Nome          anda pelas teclas ate o topico
//   secao Nome           anda no indice ate a secao
//   val chave n          grava um valor direto (estado sintetico)
//   png nome             captura
//   perf nome n          n quadros medidos: retangulos, preenchimento, CPU
//   material 0|1         vidro ou solido
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <time.h>
#include <SDL2/SDL_image.h>
extern int gfx_n_rect, gfx_n_text, gfx_n_outros;
extern double gfx_fill, gfx_fill_vis;
static SDL_Window *win;
static Uint32 relogio = 1000;
static const char *saida = ".";
static int erros;
static Uint32 agoraTeste(void) { return relogio; }
static void tecla(SDL_Keycode k) { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; ajustes_evento(&e); }
static void quadros(int n) {
  while (n-- > 0) {
    SDL_PumpEvents(); txt_novo_quadro(); gfx_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    glClearColor(.025f, .025f, .03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    ponteiro_quadro(relogio);
    ajustes_atualizar(1.0f / 60, relogio); ajustes_desenhar(relogio);
    ponteiro_desenhar(); relogio += 16;
  }
}
static double cpuMs(clockid_t c) { struct timespec t; clock_gettime(c, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void perf(const char *nome, int n) {
  double r = 0, tx = 0, ou = 0, fi = 0, fv = 0, fp = 0, c0, m0, w0; int i;
  glFinish();
  c0 = cpuMs(CLOCK_PROCESS_CPUTIME_ID); m0 = cpuMs(CLOCK_THREAD_CPUTIME_ID); w0 = cpuMs(CLOCK_MONOTONIC);
  for (i = 0; i < n; i++) {
    quadros(1); glFinish();
    r += gfx_n_rect; tx += gfx_n_text; ou += gfx_n_outros; fi += gfx_fill; fv += gfx_fill_vis;
    if (gfx_fill > fp) fp = gfx_fill;
  }
  printf("PERF %-26s ret %6.1f txt %5.1f outros %5.1f fill %5.2f (pico %5.2f) vis %5.2f cpu_total %7.1f ms cpu_app %6.2f ms parede %7.1f ms\n",
         nome, r / n, tx / n, ou / n, fi / n, fp, fv / n, (cpuMs(CLOCK_PROCESS_CPUTIME_ID) - c0) / n,
         (cpuMs(CLOCK_THREAD_CPUTIME_ID) - m0) / n, (cpuMs(CLOCK_MONOTONIC) - w0) / n);
}
static void png(const char *nome) {
  unsigned char *px = malloc(1920 * 1080 * 4); char p[1024]; int y;
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, px + (size_t)(1079 - y) * 1920 * 4, 1920 * 4);
  for (y = 0; y < 1920 * 1080; y++) ((unsigned char *)s->pixels)[y * 4 + 3] = 255;
  snprintf(p, sizeof p, "%s/%s.png", saida, nome); IMG_SavePNG(s, p); SDL_FreeSurface(s); free(px);
}
static int opChave(const char *c) {
  int i, op = ajustes_teste_op_por_chave(c);
  if (op >= 0) return op;
  for (i = 0; i < AJ_N; i++) if (CHAVE[i] && (!strcmp(CHAVE[i], c) || (CHAVE[i][0] == '-' && !strcmp(CHAVE[i] + 1, c)))) return i;
  if (c[0] == '#') return atoi(c + 1);
  return -1;
}
static void novo(void) {
  uxCancelar(); stCampo = 0; triIniciar(); focarSecao(0); triIniciar(); triIlha = TRI_SECOES; focoIndice = 1; triSecFoco = 0; quadros(30);
}
static int irSecao(int s) {
  int g = 40;
  while (triIlha != TRI_SECOES && g--) { tecla(SDLK_ESCAPE); quadros(30); if (sair) { sair = 0; break; } }
  g = 40;
  while (triSecFoco != s && g--) { tecla(triSecFoco < s ? SDLK_DOWN : SDLK_UP); quadros(2); }
  return triSecFoco == s;
}
static int irLinha(int alvo) {   // anda ↓ ou ↑ ate o item
  int g = 300;
  while (focoItem != alvo && g--) {
    int a = focoItem; tecla(focoItem < alvo ? SDLK_DOWN : SDLK_UP); quadros(1);
    if (focoItem == a && triIlha == TRI_LISTA) break;
  }
  return focoItem == alvo;
}
static int irItem(int i) {
  int dono = triDono(i), s = secDoItem[i];
  if (triIlha == TRI_LISTA && !triUtil && focoItem == i) return 1;
  if (!(triIlha == TRI_LISTA && !triUtil && secAtual == s && triSubmenu == dono)) {
    if (!irSecao(s)) return 0;
    quadros(20); tecla(SDLK_RIGHT); quadros(40);
    if (dono >= 0) {
      if (!irLinha(dono)) return 0;
      tecla(SDLK_RETURN); quadros(40);
      if (triSubmenu != dono) return 0;
    }
  }
  return irLinha(i);
}
static void ordem(char *l) {
  char *cmd = strtok(l, " \t"), *a; int i;
  if (!cmd || cmd[0] == '#') return;
  if (!strcmp(cmd, "novo")) novo();
  else if (!strcmp(cmd, "k")) while ((a = strtok(NULL, " "))) {
    SDL_Keycode k = !strcmp(a, "UP") ? SDLK_UP : !strcmp(a, "DOWN") ? SDLK_DOWN : !strcmp(a, "LEFT") ? SDLK_LEFT :
                    !strcmp(a, "RIGHT") ? SDLK_RIGHT : !strcmp(a, "OK") ? SDLK_RETURN : SDLK_ESCAPE;
    tecla(k); quadros(1);
  }
  else if (!strcmp(cmd, "f")) quadros(atoi(strtok(NULL, " ")));
  else if (!strcmp(cmd, "secao")) {
    a = strtok(NULL, "");
    for (i = 0; i < nSecoes; i++) if (!strcmp(TELA[secIni[i]].titulo, a)) break;
    if (!irSecao(i)) { printf("ERRO secao %s\n", a); erros++; }
  } else if (!strcmp(cmd, "topico")) {
    a = strtok(NULL, "");
    for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_ROT && !strcmp(TELA[i].titulo, a)) break;
    if (i == AJ_N_TELA || !irItem(i)) { printf("ERRO topico %s\n", a); erros++; }
  } else if (!strcmp(cmd, "op")) {
    a = strtok(NULL, " "); { int op = opChave(a);
    for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) break;
    if (op < 0 || i == AJ_N_TELA || !irItem(i)) { printf("ERRO op %s (%d)\n", a, op); erros++; } }
  } else if (!strcmp(cmd, "val")) {
    a = strtok(NULL, " "); { int op = opChave(a); a = strtok(NULL, " "); if (op < 0) { printf("ERRO val\n"); erros++; } else { valor[op] = atoi(a); telaMontada = 0; montarTela(); } }
  } else if (!strcmp(cmd, "material")) { valor[AJ_VIDRO] = atoi(strtok(NULL, " ")) ? 1 : 0; ajustes_teste_vidro_env(); }
  else if (!strcmp(cmd, "png")) png(strtok(NULL, " "));
  else if (!strcmp(cmd, "perf")) { a = strtok(NULL, " "); { char *n = strtok(NULL, " "); perf(a, n ? atoi(n) : 10); } }
  else if (!strcmp(cmd, "lista")) {   // inventario: item, opcao, chave, rotulo
    for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC) printf("OP %d %d %s | %s | vis %d\n", i, TELA[i].op, CHAVE[TELA[i].op] ? CHAVE[TELA[i].op] : "-", rotuloOpcao(TELA[i].op), visivel(i));
      else printf("IT %d t%d %s vis %d\n", i, TELA[i].tipo, TELA[i].titulo ? TELA[i].titulo : "", visivel(i));
  }
#ifdef F08_EXTRA
  else if (f08Extra(cmd)) ;
#endif
  else { printf("ERRO ordem %s\n", cmd); erros++; }
}
int main(int argc, char **argv) {
  char dir[1024], l[512]; FILE *f;
  setvbuf(stdout, NULL, _IONBF, 0);
  assert(argc > 2); saida = argv[2];
  snprintf(dir, sizeof dir, "%s/nuvio-f08-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  win = SDL_CreateWindow("F08", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win)); SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art"); ajustes_recursos("deploy/app/art"); badges_carregar("deploy/app/art");
  dados_iniciar(dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", dir); player_dir(dir); fontefalha_dir(dir);
  ajustes_iniciar(); assert(gravar());
  layout_modo_definir(0); layout_tela_definir(1920, 1080);
  ponteiro_iniciar(); (void)agoraTeste;
  novo();
  f = fopen(argv[1], "r"); assert(f);
  while (fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; ordem(l); }
  fclose(f);
  printf("FIM erros=%d\n", erros);
  return erros ? 1 : 0;
}
