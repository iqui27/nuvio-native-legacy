// Gerenciar fontes: Remover pergunta com o foco em Manter, Editar muda os dados da
// conta e Atualizar pede so a fonte da linha. Tela e teclas de verdade; pictures go
// to argv[1] when given.
#include "guia.h"
static int nFontes = 2, removida = -1, recarregada = -1, recarregouTudo, contaTipo;
static const char *CH[] = { "xt", "mlista" }, *NO[] = { "IPTV da sala", "Lista da praia" };
static int tSaude(int i, GuiaFonteSaude *s) {
  if (i < 0 || i >= nFontes) return 0;
  memset(s, 0, sizeof *s); s->nome = NO[i]; s->chave = CH[i]; s->canais = i ? 212 : 1419; s->comGuia = i ? 0 : 1392; s->atualizada = 1; return 1;
}
static int tLigada(int i) { return i >= 0 && i < nFontes; }
static int tRemover(int i) { removida = i; nFontes--; return 1; }
static int tRecarregar(int i) { recarregada = i; return 1; }
static void tRecarregarTudo(int l) { (void)l; recarregouTudo++; }
static int tConta(int i, IptvConta *c) { if (i || !contaTipo) return 0; memset(c, 0, sizeof *c); c->tipo = contaTipo; return 1; }
static int tUrl(int i, char *u, size_t n) { if (i != 1) return 0; snprintf(u, n, "http://praia.example/lista.m3u?k=segredo"); return 1; }
#define guia_fonte_saude tSaude
#define guia_fonte_ligada tLigada
#define guia_fonte_remover tRemover
#define guia_fonte_recarregar tRecarregar
#define guia_recarregar tRecarregarTudo
#define guia_fonte_conta_ler tConta
#define guia_fonte_url_ler tUrl
#include "../src/guiav5ui.c"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <sys/stat.h>
static const char *dir;
static SDL_Window *janela;
static void quadros(int n) {
  while (n--) {
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8); gfx_novo_quadro();
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); num_focus = 0; g5ui_draw(); SDL_GL_SwapWindow(janela); SDL_Delay(6);
  }
}
static void foto(const char *nome) {
  char p[1024]; quadros(70); if (!dir) return;
  unsigned char *px = malloc(1920 * 1080 * 4); SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  g5ui_draw(); glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, px + (1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(p, sizeof p, "%s/%s.png", dir, nome); assert(!IMG_SavePNG(s, p)); SDL_FreeSurface(s); free(px);
}
static void tecla(SDL_Keycode k) { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; g5ui_event(&e); e.type = SDL_KEYUP; g5ui_event(&e); mn_ok_rodar(); quadros(2); }
#define OK() tecla(SDLK_RETURN)
int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  dir = argc > 1 ? argv[1] : NULL; if (dir) mkdir(dir, 0755);
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  janela = SDL_CreateWindow("fontes", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN); assert(janela && SDL_GL_CreateContext(janela));
  SDL_GL_SetSwapInterval(0); glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64); gfx_icones_dir("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS"));
  { char aj[200]; const char *l = getenv("FONTES_IDIOMA"); snprintf(aj, sizeof aj, "idioma %s\nidiomaAutoLocal 0\nselected_theme 2\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n", l ? l : "0"); dados_gravar("ajustes.txt", aj); }
  ajustes_dir(getenv("NUVIO_DADOS")); gfx_escala_txt_definir(ajustes_escala_texto()); ajustes_definir_vidro(!getenv("FONTES_SOLIDO"));
  context();
  g5ui_open("fontes-gerenciar"); quadros(3); foto("fontes");
  assert(fn_pagina() == 1 && focus == 100);

  // 1. Atualizar: so a linha escolhida.
  focus = 105; OK(); assert(recarregada == 1 && !recarregouTudo);

  // 2. Remover: OK repetido nunca apaga.
  focus = 103; OK(); assert(fn_pagina() == 4 && focus == FA_ID); foto("remover");
  OK(); assert(removida < 0 && fn_pagina() == 1 && focus == 103);
  OK(); tecla(SDLK_DOWN); assert(focus == FA_ID + 1); tecla(SDLK_DOWN); assert(focus == FA_ID + 1); foto("remover-foco");
  tecla(SDLK_ESCAPE); assert(removida < 0 && fn_pagina() == 1 && focus == 103);
  focus = 107; OK(); tecla(SDLK_DOWN); OK(); assert(removida == 1 && fn_pagina() == 1 && focus == 100);
  nFontes = 2;

  // 3. Editar a conta Xtream: servidor e usuario mudam, a senha em branco fica.
  contaTipo = IPTV_XTREAM; assert(xtream_conta_definir("http://velho.example:80", "marina", "segredo"));
  recarregada = -1; focus = 102; OK(); assert(fn_pagina() == 5 && focus == FA_ID + 1 && !fe.v[FE_SEGREDO][0]);
  assert(!strcmp(fe.v[FE_USUARIO], "marina")); foto("editar-xtream");
  OK(); assert(teclado_aberto() && edit == FE_CAMPO + FE_ENDERECO); foto("editar-teclado");
  tecla(SDLK_ESCAPE); assert(!teclado_aberto() && fn_pagina() == 5);
  fe_digitado(FE_ENDERECO, "http://novo.example:8080"); assert(focus == FA_ID + 2);
  fe_digitado(FE_SEGREDO, ""); assert(!fe.v[FE_SEGREDO][0]);
  focus = FA_ID + 4; OK();
  { char s[256], u[96], p[96]; xtream_dados_copiar(s, sizeof s, u, sizeof u, p, sizeof p);
    assert(!strcmp(s, "http://novo.example:8080") && !strcmp(u, "marina") && !strcmp(p, "segredo")); }
  assert(fn_pagina() == 1 && recarregada == 0 && !recarregouTudo && !fe.v[FE_ENDERECO][0]);

  // Campo vazio nao grava e leva a ele; Voltar descarta.
  focus = 102; OK(); fe.v[FE_USUARIO][0] = 0; focus = FA_ID + 4; OK(); assert(fn_pagina() == 5 && focus == FA_ID + 2); foto("editar-falta");
  fe_digitado(FE_SEGREDO, "outra"); tecla(SDLK_ESCAPE); assert(fn_pagina() == 1 && !fe.v[FE_SEGREDO][0]);
  { char s[256], u[96], p[96]; xtream_dados_copiar(s, sizeof s, u, sizeof u, p, sizeof p); assert(!strcmp(p, "segredo") && !strcmp(u, "marina")); }

  // 4. Lista por URL: a linha mostra so o servidor, nunca a chave do link.
  focus = 106; OK(); assert(fn_pagina() == 5 && fe.tipo == FE_URL && fe_linhas() == 3);
  { char b[200]; assert(!strcmp(fe_mostra(FE_ENDERECO, b, sizeof b), "praia.example")); } foto("editar-lista");
  tecla(SDLK_ESCAPE);

  // 5. Stalker e addon.
  contaTipo = IPTV_STALKER; assert(stalker_conta_definir("http://portal.example", "00:1a:79:11:22:33"));
  focus = 102; OK(); assert(fe.tipo == FE_STALKER && fe_linhas() == 4 && fe_campo(2) == FE_SEGREDO); foto("editar-portal");
  fe_digitado(FE_ENDERECO, "http://outro.example"); fe_salvar(); assert(fn_pagina() == 1);
  { char p[256]; stalker_fonte_dados(0, p, sizeof p); assert(!strcmp(p, "http://outro.example") && stalker_configurado()); }
  contaTipo = 0; recarregada = -1; focus = 102; OK(); assert(fe.tipo == FE_OUTRA && fe_linhas() == 2); foto("editar-addon");
  fe_digitado(FE_NOME, "Canais do addon"); fe_salvar(); assert(ltv_pref("xt", 0) && !strcmp(ltv_pref("xt", 0)->nome, "Canais do addon") && recarregada < 0);
  puts("PASS: fontes: remover, editar e atualizar"); fflush(NULL); _Exit(0);
}
