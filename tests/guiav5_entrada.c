// Live TV front door: add-source steps and the guide without channels.
// Real drawing and key handler; pictures go to argv[1] when given.
#include "guia.h"
static int nFontes, fontesOn, carregandoTeste;
static int tFonteSaude(int i, GuiaFonteSaude *s) {
  static const char *N[] = { "IPTV da sala", "Canais abertos", "Lista da familia" };
  if (i < 0 || i >= nFontes) return 0;
  memset(s, 0, sizeof *s); s->nome = N[i]; s->canais = i ? 86 : 1419; return 1;
}
static int tFonteLigada(int i) { return fontesOn >> i & 1; }
static int tCarregando(void) { return carregandoTeste; }
#define guia_fonte_saude tFonteSaude
#define guia_fonte_ligada tFonteLigada
#define guia_busca_carregando tCarregando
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
  char p[1024]; if (!dir) { quadros(4); return; }
  quadros(70); g5ui_draw();
  unsigned char *px = malloc(1920 * 1080 * 4); SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, px + (1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(p, sizeof p, "%s/%s.png", dir, nome); assert(!IMG_SavePNG(s, p)); SDL_FreeSurface(s); free(px);
}
static void tecla(SDL_Keycode k) { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; g5ui_event(&e); e.type = SDL_KEYUP; g5ui_event(&e); mn_ok_rodar(); quadros(1); }
static int registrado(int id) { for (int i = 0; i < num_focus; i++) if (next_focus[i] == id) return 1; return 0; }
// Every control is on screen, inside the sheet, and reachable with the arrows.
static void alcanca(const char *tela, int ini) {
  static const SDL_Keycode K[] = { SDLK_DOWN, SDLK_UP, SDLK_LEFT, SDLK_RIGHT };
  int visto[1024] = {0}, ids[1024], n;
  quadros(2); focus = ini; quadros(1); n = num_focus; assert(n > 0 && n < 1024);
  for (int i = 0; i < n; i++) {
    GfxRect q = focus_rect[i]; ids[i] = next_focus[i];
    if (!(q.x >= 0 && q.y >= 0 && q.x + q.w <= 1921 && q.y + q.h <= 1050)) { printf("FORA %s id=%d %.0f,%.0f %.0fx%.0f\n", tela, ids[i], q.x, q.y, q.w, q.h); assert(0); }
    for (int j = 0; j < i; j++) { GfxRect o = focus_rect[j];
      if (q.x < o.x + o.w - 1 && o.x < q.x + q.w - 1 && q.y < o.y + o.h - 1 && o.y < q.y + q.h - 1) { printf("SOBREPOE %s %d %d\n", tela, ids[i], next_focus[j]); assert(0); } }
  }
  int fila[4096], a = 0, b = 0; static unsigned char na[4096]; memset(na, 0, sizeof na);
  fila[b++] = ini; na[ini] = 1;
  while (a < b) { int de = fila[a++];
    for (int i = 0; i < n; i++) if (ids[i] == de) visto[i] = 1;
    for (int k = 0; k < 4; k++) { focus = de; nav = -1; if (!strcmp(tela, "xtream")) credential_field = 0;   /* http:// so existe no endereco */
      quadros(1); tecla(K[k]); assert(nav < 0 && registrado(focus) && focus >= 0 && focus < 4096);
      if (!na[focus]) { na[focus] = 1; fila[b++] = focus; } } }
  for (int i = 0; i < n; i++) if (!visto[i]) { printf("INALCANCAVEL %s id=%d\n", tela, ids[i]); assert(0); }
}
int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  dir = argc > 1 ? argv[1] : NULL; if (dir) mkdir(dir, 0755);
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  janela = SDL_CreateWindow("entrada", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN); assert(janela && SDL_GL_CreateContext(janela));
  SDL_GL_SetSwapInterval(0); glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64); gfx_icones_dir("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS"));
  { char aj[200]; const char *l = getenv("ENTRADA_IDIOMA"); snprintf(aj, sizeof aj, "idioma %s\nidiomaAutoLocal 0\nselected_theme 2\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n", l ? l : "0"); dados_gravar("ajustes.txt", aj); }
  ajustes_dir(getenv("NUVIO_DADOS")); gfx_escala_txt_definir(ajustes_escala_texto()); ajustes_definir_vidro(!getenv("ENTRADA_SOLIDO"));
  context();
  // 1. The guide without channels.
  g5ui_open("grade"); quadros(3); foto("g09-vazio"); assert(!gv_total_n && registrado(1703) && registrado(1700) && focus == 1703);
  tecla(SDLK_RIGHT); assert(focus == 1701); tecla(SDLK_RIGHT); assert(focus == 1700);
  tecla(SDLK_UP); assert(focus >= 1100 && focus < 1104); tecla(SDLK_DOWN); assert(focus >= 1700);
  focus = 1701; tecla(SDLK_RETURN); assert(!strcmp(screen, "setup-credenciais") && draft.type == 0);
  tecla(SDLK_ESCAPE); assert(gv_is(screen)); quadros(3);
  nFontes = 3; fontesOn = 0; focus = -1; gv_zone = 0; quadros(3); foto("g20-desligadas"); assert(focus == 4000 && registrado(4002) && registrado(1799));
  nFontes = 2; fontesOn = 3; focus = -1; quadros(3); foto("g21-sem-resposta"); assert(focus == 1710 && registrado(1799));
  carregandoTeste = 1; foto("g10-carregando"); assert(!registrado(1710)); carregandoTeste = 0; nFontes = 0;
  // 2. The seven steps.
  memset(&draft, 0, sizeof draft); draft.live = draft.movies = draft.series = draft.epg = 1;
  go("setup-tipo"); foto("s01-tipo"); alcanca("tipo", 0); focus = 1; foto("s01-lista"); focus = 3; foto("s01-celular");
  go("setup-arquivo"); foto("s04-arquivo"); alcanca("arquivo", 0);
  go("setup-credenciais"); credential_field = 6; focus = 110; tecla(SDLK_RETURN); assert(!strcmp(draft.name, "Q"));
  snprintf(draft.name, sizeof draft.name, "IPTV da sala"); credential_field = 0; focus = 114; snprintf(draft.server, sizeof draft.server, "http://iptv.exemplo.ne");
  foto("s02-xtream"); alcanca("xtream", 0);
  credential_field = 2; focus = 100; snprintf(draft.password, sizeof draft.password, "segredo"); foto("s02-senha"); focus = 1; draft.user[0] = 0; foto("s02f-ilha"); assert(credential_field == 1); credential_field = 2; focus = 110;
  // OK on a field goes to the keys of the sheet, never to a second keyboard.
  { static const int C[] = { 6, 0, 1, 2 };
    for (int i = 0; i < 4; i++) { focus = C[i]; tecla(SDLK_RETURN); assert(credential_field == C[i] && focus == 110 && edit < 0 && !teclado_aberto()); }
    draft.user[0] = 0; focus = 1; tecla(SDLK_RETURN); tecla(SDLK_RETURN); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); assert(!strcmp(draft.user, "qw") && !teclado_aberto());
    // Symbols and accents: every character an M3U link needs, and accented capitals.
    draft.user[0] = 0; focus = 141; tecla(SDLK_RETURN); foto("s02s-simbolos"); alcanca("simbolos", 110); credential_field = 1; draft.user[0] = 0;
    { static const int S[] = { 112, 113, 114, 110, 111, 115 }; for (int i = 0; i < 6; i++) { focus = S[i]; tecla(SDLK_RETURN); } }
    assert(!strcmp(draft.user, "?=&-_%")); draft.user[0] = 0;
    // Next walks the fields and ends on Test; a bad address goes back to http:// (S-22).
    credential_field = 6; focus = 146; tecla(SDLK_RETURN); assert(credential_field == 0 && focus == 110);
    focus = 146; tecla(SDLK_RETURN); assert(credential_field == 1); focus = 146; tecla(SDLK_RETURN); assert(credential_field == 2);
    focus = 146; tecla(SDLK_RETURN); assert(focus == 3);
    { char sv[600]; snprintf(sv, sizeof sv, "%s", draft.server); snprintf(draft.server, sizeof draft.server, "iptv.exemplo.net"); draft.user[0] = 0;
      focus = 3; tecla(SDLK_RETURN); assert(!strcmp(screen, "setup-credenciais") && credential_field == 0 && focus == 142 && en_erro); foto("s22-erro");
      assert(!en_completo("http://ipt") && !en_completo("iptv.a.b") && en_completo("http://iptv.a.b:80/x")); snprintf(draft.server, sizeof draft.server, "http://iptv.exemplo.net");
      focus = 3; tecla(SDLK_RETURN); assert(credential_field == 1 && focus == 110); snprintf(draft.server, sizeof draft.server, "%s", sv); credential_field = 1; en_erro = 0; }
    // The left edge of the keys goes to the field and Right comes back to the same key.
    focus = 120; tecla(SDLK_LEFT); assert(focus == 1); tecla(SDLK_RIGHT); assert(focus == 120);
    en_simbolos = 1; focus = 141; tecla(SDLK_RETURN); assert(!en_simbolos); tecla(SDLK_RETURN); assert(en_simbolos);
    focus = 122; tecla(SDLK_RETURN); focus = 140; tecla(SDLK_RETURN); focus = 122; tecla(SDLK_RETURN); assert(!strcmp(draft.user, "ãÃ"));
    focus = 145; tecla(SDLK_RETURN); assert(!strcmp(draft.user, "ã")); focus = 140; tecla(SDLK_RETURN); focus = 141; tecla(SDLK_RETURN);
    draft.user[0] = 0; activate(142); activate(143); assert(!strcmp(draft.user, "http://.com")); draft.user[0] = 0; }
  draft.type = 1; credential_field = 0; snprintf(draft.playlist, sizeof draft.playlist, "https://user:pass@exemplo.net/uma/pasta/bem/comprida/lista-da-sala.m3u?output=ts");
  foto("s03-lista"); alcanca("m3u", 0);
  { char h[200]; assert(!strcmp(en_host(h, sizeof h), "exemplo.net")); }
  draft.type = 0; go("setup-teste"); atomic_store(&busy, 1); foto("s05-testando"); atomic_store(&busy, 0);
  test_ok = 0; foto("s07-falha"); test_ok = 1; tested.conexoes = 1; tested.maxConexoes = 2; tested.expira = 1830297600; tested.temM3u8 = 1; foto("s06-ok"); alcanca("teste", 0);
  go("setup-importar"); focus = 0; foto("s08-importar"); alcanca("importar", 0); focus = 1; tecla(SDLK_RETURN); assert(!draft.movies); foto("s08-sem-filmes"); draft.movies = 1;
  { static const char *G[] = { "Canais abertos", "Esportes", "Notícias", "Filmes 24h", "Internacionais", "Infantil", "Documentários", "Música", "Variedades", "Religiosos", "Culinária", "Séries 24h", "Regionais", "Adultos", "4K", "Rádios", "Novelas", "Lutas", "Eventos", "Natureza" };
    group_count = 20; for (int i = 0; i < 20; i++) { snprintf(groups[i], sizeof groups[i], "%s", G[i]); group_on[i] = i % 5 != 4; } }
  go("setup-categorias"); query[0] = 0; focus = 3; foto("s09-categorias"); alcanca("categorias", 2);
  focus = 2; for (int i = 0; i < 19; i++) { tecla(SDLK_DOWN); assert(focus == 3 + i); } foto("s09-fim"); tecla(SDLK_DOWN); assert(focus == 22);
  tecla(SDLK_DOWN); assert(focus == 23);
  inventory = calloc(30, sizeof *inventory); count = 24;
  { static const char *N[] = { "HBO HD", "Sky Sports", "BBC One", "TNT Sports", "ESPN", "SporTV" };
    for (int i = 0; i < 24; i++) { inventory[i].kind = i < 6 ? G5_LIVE : i < 16 ? G5_MOVIE : G5_SERIES; snprintf(inventory[i].name, sizeof inventory[i].name, "%s", N[i % 6]); } }
  go("setup-epg"); focus = 0; foto("s10-guia"); alcanca("epg", 0);
  go("setup-pronto"); phone_stage = 0; focus = 0; foto("s11-pronto"); alcanca("pronto", 0);
  go("setup-celular-tv"); foto("s14-celular"); alcanca("celular", 4); phone(); foto("s12-celular"); alcanca("qr", 4); phone_stage = 1; foto("s13-celular"); phone_stage = 0;
  // 3. Back walks the steps.
  g5ui_open("grade"); go("setup-tipo"); focus = 1; go("setup-credenciais"); tecla(SDLK_ESCAPE); assert(!strcmp(screen, "setup-tipo") && focus == 1);
  tecla(SDLK_ESCAPE); assert(gv_is(screen));
  puts("PASS: live TV front door: empty guide, seven steps, every control reachable"); return 0;
}
