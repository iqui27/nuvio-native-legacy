/* Fluxo 06: a Biblioteca real (biblioteca.c inteiro, menus, teclado, Ver tudo)
 * com os titulos e os numeros das pranchas, para comparar lado a lado.
 * Offline: rede, conta e relogio sao trocados por wrappers do linker. O foco e
 * os menus chegam por TECLA, pelo mesmo caminho do app.
 *
 * Uso: NUVIO_DADOS=<dir> f06_pranchas <saida> <arte> [id...]
 */
#include "../src/biblioteca.c"

#include "avisos.h"
#include "colecoes.h"
#include "home.h"
#include "ilha.h"
#include "vertudo.h"
#include "gl_compat.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <sys/stat.h>
#include "f06_pranchas_dados.h"

#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* ---- o que vem de fora ---- */
static int gTrakt = 1, gMdb, gReduz, gLstCarrega, gItensCarrega, gVt, gVtN;
static DescWatchlistEstado gWl = DESC_WATCHLIST_OK;
static int gWlHttp;
static LstLista gListas[80];
static LstPrevia gPrev[80];
static int gNListas;
static CatItem gVtItens[50];

int __wrap_trakt_ativo(void) { return gTrakt; }
int __wrap_trakt_recusada(void) { return 0; }
int __wrap_extras_mdblist_tem_chave(void) { return gMdb; }
int __wrap_ajustes_animacoes_reduzidas(void) { return gReduz; }
time_t __wrap_time(time_t *t) { time_t v = 1798069320; if (t) *t = v; return v; } /* 23:42 */
const ContaPerfil *__wrap_perfis_item_ativo(void) {
  static ContaPerfil p; snprintf(p.nome, sizeof p.nome, "Ana"); return &p;
}
DescWatchlistEstado __wrap_desc_watchlist_estado(unsigned *ok, unsigned long long *pedido, int *http) {
  /* B9-03: a ultima sincronia foi ha 2 h (relogio de 32 bits do SDL, com volta). */
  if (ok) *ok = gWl == DESC_WATCHLIST_OK ? 60000u : gWl == DESC_WATCHLIST_FALHOU ? SDL_GetTicks() - 7200000u : 0; if (pedido) *pedido = 1; if (http) *http = gWlHttp;
  return gWl;
}
void __wrap_desc_repetir_silencioso(void) {}
int __wrap_lst_n(void) { return gNListas; }
const LstLista *__wrap_lst_lista(int i) { return i >= 0 && i < gNListas ? &gListas[i] : NULL; }
int __wrap_lst_n_fonte(LstFonte f) { static const int n[] = { 6, 5, 48, 0, 0 }; return (int)f < 5 ? n[f] : 0; }
int __wrap_lst_carregando(void) { return gLstCarrega; }
const char *__wrap_lst_aviso(void) { return ""; }
int __wrap_lst_previa(const LstLista *l, LstPrevia *o) {
  for (int i = 0; i < gNListas; i++) if (l && !strcmp(l->titulo, gListas[i].titulo)) { *o = gPrev[i]; return 1; }
  memset(o, 0, sizeof *o); return 0;
}
int __wrap_lst_n_fixadas(void) { return 2; }
int __wrap_desc_genero_opcoes(const char *b, const char *t, const char *id, char (*out)[128], int max) {
  static const char *const g[] = { "Drama", "Documentary", "Animation", "Crime", "Sci-Fi" };
  (void)b; (void)id; if (strcmp(t, "series")) return 0;
  int n = 0; for (; n < 5 && n < max; n++) snprintf(out[n], 128, "%s", g[n]);
  return n;
}
static int semServidores(int i, const char **n, const char **s, int *q) {
  static const char *const N3[] = { "Plex", "Jellyfin", "Emby" };
  if (i > 2) return 0; *n = N3[i]; *s = "servidor local"; *q = -1; return 1;
}
void __wrap_lst_pedir(int f) { (void)f; }
void __wrap_lst_pedir_fixadas(void) {}
void __wrap_lst_abrir(const LstLista *l, const char *m) { (void)l; (void)m; }
void __wrap_lst_buscar(const char *t) { (void)t; }
int __real_lst_itens_carregando(void);
int __wrap_lst_itens_carregando(void) { return gItensCarrega ? 1 : __real_lst_itens_carregando(); }
int __wrap_desc_vertudo_n(void) { return gVt ? gVtN : 0; }
int __wrap_desc_vertudo_n_bruto(void) { return gVt ? gVtN : 0; }
int __wrap_desc_vertudo_item(int i, CatItem *d) { if (!gVt || i < 0 || i >= gVtN) return 0; *d = gVtItens[i]; return 1; }
int __wrap_desc_vertudo_carregando(void) { return 0; }
int __wrap_desc_vertudo_fim(void) { return 1; }
int __wrap_desc_vertudo_erro(void) { return 0; }
unsigned __wrap_desc_vertudo_revisao(void) { return 7; }
void __wrap_desc_vertudo_filtro_desde(const char *b, const char *t, const char *c, const char *g, int p) { (void)b;(void)t;(void)c;(void)g;(void)p; }
void __wrap_desc_vertudo_fonte_desde(const ColSource *s, int p) { (void)s;(void)p; }
void __wrap_desc_vertudo_mais(void) {}

/* ---- janela e quadro ---- */
static SDL_Window *win;
static Uint32 rel = 200000u;
static const char *saida, *arte;
static int conta[BIB_N_MODOS] = { 22, 51, 3, 11, 64 };

/* O relogio como app.c o desenha: por cima da tela, apagado pelo mesmo veu. */
static void relogioNoAlto(int visivel, float luz) {
  float op = gfx_opacidade_grupo;
  ilha_relogio_visivel(visivel); ilha_posicionar(ILHA_POS_BIBLIOTECA); biblioteca_ancorar_relogio(); ilha_coberta(!visivel);
  gfx_opacidade_grupo *= luz; ilha_desenhar(rel); gfx_opacidade_grupo = op;
}
static void quadro(int ctx, int salvar, const char *nome) {
  rel += 16u;
  biblioteca_atualizar(1.0f / 60.0f, rel);
  ctx_atualizar(1.0f / 60.0f, rel);
  if (teclado_aberto()) teclado_atualizar(1.0f / 60.0f, rel);
  for (int i = 0; i < MODO_LISTAS; i++) contaModo[i] = conta[i];
  // Mesa por software: entre as fotos basta desenhar um quadro a cada cinco.
  static int pula; if (!salvar && ++pula % 5) return;
  SDL_PumpEvents(); tex_bombear(16); txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); gfx_sem_recorte();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1); glClear(GL_COLOR_BUFFER_BIT);
  biblioteca_desenhar(rel);
  if (ctx) ctx_desenhar(rel);
  relogioNoAlto(!teclado_aberto(), (1.0f - biblioteca_veu()) * (1.0f - ctx_veu()));
  if (salvar == 1) {
    char path[1024];
    unsigned char *pix = malloc(1920 * 1080 * 4);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
    glFinish(); glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
    for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
    snprintf(path, sizeof path, "%s/%s.png", saida, nome);
    assert(IMG_SavePNG(s, path) == 0); SDL_FreeSurface(s); free(pix);
    printf("%s foco=%d,%d est=%d celulas=%d origem=%d pil=%d\n", nome, foco.fileira, foco.coluna, estadoFoco, nCelulas, focoOrigem, focoPilula);
    fflush(stdout);
  }
  SDL_GL_SwapWindow(win);
}
static void roda(int n) { while (n--) quadro(1, 0, NULL); }
static void foto(const char *id) { roda(20); for (int i = 0; i < 30; i++) { SDL_Delay(25); quadro(1, 2, id); } roda(60); for (int i = 0; i < 4; i++) quadro(1, 2, id); quadro(1, 1, id); }
static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  int comCtx = ctx_aberto();
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  if (comCtx) ctx_evento(&e); else biblioteca_evento(&e);
  e.type = SDL_KEYUP;
  if (comCtx) ctx_evento(&e); else biblioteca_evento(&e);
  roda(3);
}
static void teclas(SDL_Keycode k, int n) { while (n--) tecla(k); }
static void sobeAte(int fil) {
  for (int i = 0; i < 12 && (foco.fileira != fil || estadoFoco || focoOrigem || focoPilula); i++) tecla(SDLK_UP);
  if (foco.fileira != fil) printf("NAO SUBIU a %d: %d,%d est=%d origem=%d pil=%d\n", fil, foco.fileira, foco.coluna, estadoFoco, focoOrigem, focoPilula);
}
/* Solta o OK que o menu espera quando abre pela tecla Menu. */
static void soltaOk(void) { SDL_Event e = {0}; e.type = SDL_KEYUP; e.key.keysym.sym = SDLK_RETURN; ctx_evento(&e); }
static void digita(const char *s) {
  SDL_Event e = {0};
  roda(40);   // o teclado so aceita texto depois de abrir
  e.type = SDL_TEXTINPUT; snprintf(e.text.text, sizeof e.text.text, "%s", s);
  biblioteca_evento(&e); roda(3);
}

/* ---- dados ---- */
static void poeArte(char *dst, size_t n, int img) { if (img) snprintf(dst, n, "%s/%d.jpg", arte, img); else snprintf(dst, n, "%s/sem-capa.jpg", arte); }
/* Titulos fora da tela, so para a contagem do resumo bater com a da prancha. */
static void completa(int ate);
static void item(CatItem *c, int k, const char *titulo, int img, const char *meta, const char *selo) {
  memset(c, 0, sizeof *c);
  snprintf(c->imdb, sizeof c->imdb, "tt%07d", 9000000 + k);
  snprintf(c->tipo, sizeof c->tipo, "movie");
  snprintf(c->titulo, sizeof c->titulo, "%s", titulo);
  snprintf(c->meta, sizeof c->meta, "%s", meta);
  snprintf(c->genero, sizeof c->genero, "Drama");
  poeArte(c->poster, sizeof c->poster, img);
  c->fontes = !strcmp(selo, "Trakt") ? CAT_FONTE_TRAKT : !strcmp(selo, "Simkl") ? CAT_FONTE_SIMKL : CAT_FONTE_NUVIO;
}
static CatItem itens[64];
static int nItens;
static void publica(void) {
  static CatFileira f;
  memset(&f, 0, sizeof f);
  snprintf(f.chave, sizeof f.chave, "x"); snprintf(f.titulo, sizeof f.titulo, "x"); f.n = nItens;
  salvos_esquecer();
  cat_definir_tudo(itens, nItens, &f, 1);
}
static void completa(int ate) {
  for (int i = nItens; i < ate; i++) {
    itens[i] = itens[nItens - 1];
    snprintf(itens[i].imdb, sizeof itens[i].imdb, "tt%07d", 9000000 + i);
    snprintf(itens[i].titulo, sizeof itens[i].titulo, "Title %d", i + 1);
  }
  if (ate > nItens) nItens = ate;
}
static void semear(const PrTit *v, int n, int m) {
  nItens = 0;
  for (int i = 0; i < n; i++) {
    CatItem *c = &itens[nItens++];
    item(c, i, v[i].titulo, v[i].img, "2026", v[i].selo);
    if (m == MODO_PARAVER) c->naLista = 1;
    if (m == MODO_COLECOES) c->naColecao = 1;
    if (m == MODO_ANDAMENTO) { c->progresso = 20 + (i * 17) % 70; c->restanteMin = 12 + i * 5; }
  }
  if (m == MODO_ANDAMENTO) {
    snprintf(itens[0].tipo, sizeof itens[0].tipo, "series");
    itens[0].temporada = 1; itens[0].episodio = 9; itens[0].restanteMin = 24; itens[0].progresso = 62;
    { static const int p[] = { 62, 30, 85, 12, 45, 70, 20 }; for (int i = 0; i < 7; i++) itens[i].progresso = p[i]; }
  }
  completa(m == MODO_PARAVER ? 22 : m == MODO_ANDAMENTO ? 51 : n);
  publica();
}
static void listas(const PrLista *v, int n, int fonteL, int propria, int ate) {
  gNListas = 0;
  memset(gPrev, 0, sizeof gPrev);
  for (int i = 0; i < n; i++) {
    LstLista *l = &gListas[gNListas];
    LstPrevia *p = &gPrev[gNListas++];
    const char *por = strstr(v[i].meta, "by ");
    memset(l, 0, sizeof *l);
    l->fonte = strstr(v[i].meta, "Nuvio") ? LST_NUVIO : strstr(v[i].meta, "Simkl") ? LST_SIMKL : LST_TRAKT;
    if (fonteL >= 0) l->fonte = fonteL;
    snprintf(l->titulo, sizeof l->titulo, "%s", v[i].nome);
    snprintf(l->colId, sizeof l->colId, "col%d", i);
    snprintf(l->midia, sizeof l->midia, "MOVIE");
    if (por) sscanf(por + 3, "%63[^ ]", l->autor);
    if (strstr(v[i].meta, "lish408")) snprintf(l->autor, sizeof l->autor, "lish408");
    { const char *s = v[i].meta; const char *q = NULL; while ((s = strstr(s, " · "))) { s += 4; if (*s >= '0' && *s <= '9') q = s; } l->itens = q ? atoi(q) : -1; }
    l->propria = propria; l->privada = strstr(v[i].meta, "public") ? 0 : 1;
    if (!propria && l->fonte == LST_TRAKT) l->privada = 0;
    l->traktId = l->fonte == LST_TRAKT ? 100 + i : 0;
    snprintf(l->slug, sizeof l->slug, "horror-anos-80"); snprintf(l->autorSlug, sizeof l->autorSlug, "ana");
    for (int k = 0; k < 4; k++) if (v[i].capa[k]) { poeArte(p->poster[p->n], sizeof p->poster[0], v[i].capa[k]); p->n++; }
    p->vistos = -1;
  }
  for (int k = 0; gNListas < ate; k++, gNListas++) {
    gListas[gNListas] = gListas[0]; gPrev[gNListas] = gPrev[0]; gPrev[gNListas].n = 4;
    snprintf(gListas[gNListas].titulo, sizeof gListas[0].titulo, "List %d", gNListas + 1);
    snprintf(gListas[gNListas].colId, sizeof gListas[0].colId, "col%d", gNListas);
    for (int c = 0; c < 4; c++) poeArte(gPrev[gNListas].poster[c], sizeof gPrev[0].poster[0], PR_FILA3[k % 4][c]);
  }
}
static void naListaAte(const PrTit *v, int n, int ate) {
  static CatItem it[64]; static DescItemLista ex[64];
  for (int i = 0; i < n; i++) {
    char m[40]; snprintf(m, sizeof m, "%s", v[i].meta[0] ? "" : "2023 · 106 min");
    if (v[i].meta[0]) snprintf(m, sizeof m, "%s", strstr(v[i].meta, " · ") + 4);
    item(&it[i], 100 + i, v[i].titulo, v[i].img, m, v[i].selo);
    memset(&ex[i], 0, sizeof ex[i]); ex[i].itemId = 1001 + i; ex[i].rank = i + 1;
  }
  for (int i = n; i < ate; i++) {
    it[i] = it[n - 1]; ex[i] = ex[n - 1]; ex[i].itemId = 1001 + i; ex[i].rank = i + 1;
    snprintf(it[i].imdb, sizeof it[i].imdb, "tt%07d", 9000100 + i);
  }
  if (ate < n) ate = n;
  lst_teste_itens(it, ate); if (ate) lst_teste_extras(ex, ate);
}
static void naLista(const PrTit *v, int n) { naListaAte(v, n, n); }
static void ajustar(int vidro) {
  char b[512];
  snprintf(b, sizeof b, "idioma 1\nidiomaAutoLocal 0\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\nhomeLayoutLocal 2\n"
           "vidroLocal %d\nvidroFoscoLocal 1\nvidroQualidadeLocal 2\nvidroContornoLocal 1\n", vidro);
  assert(dados_gravar("ajustes.txt", b));
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_definir_vidro(vidro); gfx_escala_txt_definir(ajustes_escala_texto());
}
static void entrar(int m) {
  ctx_abrir_sessao(); if (teclado_aberto()) teclado_fechar_imediato();
  biblioteca_abrir_sessao(); biblioteca_iniciar();
  if (m == MODO_PARAVER) { tipo = TIPO_FILME; reconstruir(); focoInicialPendente = 1; }
  roda(6);
  if (m != MODO_PARAVER) {
    sobeAte(BIB_FIL_MODO);
    teclas(SDLK_RIGHT, m); tecla(SDLK_RETURN); roda(30);
  }
}
/* Listas pela pilula da fonte, com o painel real. */
static void entrarListas(int f) {
  entrar(MODO_LISTAS);
  fonte = f; listaTab = f == FONTE_PUB ? 2 : f == FONTE_FIXADAS ? 1 : 0; focoListaPendente = 1; remapear(0); roda(30);
}
static int quer(int argc, char **argv, const char *id) {
  if (argc < 4) return 1;
  for (int i = 3; i < argc; i++) if (!strcmp(argv[i], id)) return 1;
  return 0;
}
#define SE(id) if (quer(argc, argv, id))

static int gFontes(const CatItem *c, int *alt, int *hdr) {
  static const struct { const char *t; int alt, n; } q[] = {
    { "Godzilla Minus Zero", 2160, 3 }, { "Coyote vs. Acme", 1080, 2 }, { "Tiny Fugitives", 1080, 1 },
    { "Hope", 2160, 4 }, { "Remain Calm", 0, 0 }, { "Mayday", 1080, 2 }, { "The Mandalorian and Grogu", 2160, 1 } };
  *hdr = 0;
  for (int i = 0; i < N(q); i++) if (!strcmp(c->titulo, q[i].t)) { *alt = q[i].alt; return q[i].n; }
  return 0;
}
static int sgDe(const CatItem *c, long *id, char *nome, size_t n) {
  int g = (atoi(c->imdb + 2) - 9000700) / 10;
  if (g < 0 || g >= N(PR_SAGAS)) return 0;
  *id = g + 1; snprintf(nome, n, "%s", PR_SAGAS[g].nome); return 1;
}
static void sgPedir(const CatItem *c) { (void)c; }
static unsigned sgRev(void) { return 1; }
static void sgAbrir(long id, const char *n) { printf("abriu saga %ld %s\n", id, n); }
static const BibSagas gSagas = { sgDe, sgPedir, sgRev, sgAbrir };
static void vtItens(const PrTit *v, int n, const char *tipo) {
  gVtN = n;
  for (int i = 0; i < n; i++) {
    item(&gVtItens[i], 300 + i, v[i].titulo, v[i].img, "2014", "Nuvio");
    snprintf(gVtItens[i].tipo, sizeof gVtItens[i].tipo, "%s", tipo);
    if (i > 1) continue;
    const char *fundo = !i ? (tipo[0] == 's' ? "55b.jpg" : "65b.jpg") : "planet.jpg", *marca = !i ? (tipo[0] == 's' ? "cosmos.png" : "ironman.png") : "planet.png";
    CatItem *c = &gVtItens[i];
    snprintf(c->backdrop, sizeof c->backdrop, "%s/%s", arte, fundo);
    snprintf(c->logo, sizeof c->logo, "%s/%s", arte, marca);
    snprintf(c->meta, sizeof c->meta, "%s", tipo[0] == 's' ? (i ? "2016 · 1 season" : "2014 · 1 season") : "2008 · 126 min");
    c->nota = tipo[0] == 's' ? (i ? 0 : 93) : 79;
    snprintf(c->sinopse, sizeof c->sinopse, "%s", tipo[0] == 's'
      ? i ? "From isolated islands to crowded cities, David Attenborough follows animals as they find food, raise their young and adapt to a changing world." : "Neil deGrasse Tyson guides a journey through space and time, from the origins of the universe to the future of life."
      : "After escaping captivity, engineer Tony Stark builds an armored suit and decides to use it to protect the world.");
    snprintf(c->genero, sizeof c->genero, "%s", tipo[0] == 's' ? (i ? "Documentary · Nature · Wildlife" : "Documentary · Science · Space") : "Action · Sci-Fi · Superhero");
  }
  for (int i = n; i < 50; i++) { gVtItens[i] = gVtItens[n - 1]; snprintf(gVtItens[i].imdb, sizeof gVtItens[i].imdb, "tt%07d", 9000300 + i); }
  gVtN = 50;
}
static void vtQuadro(const char *id) {
  rel += 16; vertudo_atualizar(1.0f / 60.0f, rel);
  SDL_PumpEvents(); tex_bombear(16); txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); gfx_sem_recorte();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1); glClear(GL_COLOR_BUFFER_BIT);
  vertudo_desenhar(rel);
  relogioNoAlto(1, 1.0f);
  if (id) {
    char path[1024]; unsigned char *pix = malloc(1920 * 1080 * 4);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
    glFinish(); glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
    for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
    snprintf(path, sizeof path, "%s/%s.png", saida, id); assert(IMG_SavePNG(s, path) == 0); SDL_FreeSurface(s); free(pix);
    printf("%s\n", id);
  }
  SDL_GL_SwapWindow(win);
}
static void vtFoto(const char *id) {
  for (int i = 0; i < 60; i++) { if (i < 30) SDL_Delay(25); vtQuadro(i == 59 ? id : NULL); }
}
static void vtTecla(SDL_Keycode k) { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; vertudo_evento(&e); e.type = SDL_KEYUP; vertudo_evento(&e); }

int main(int argc, char **argv) {
  assert(argc > 2);
  saida = argv[1]; arte = argv[2]; mkdir(saida, 0755);
  setenv("NUVIO_SHOT_SYNC_MIN", "1", 1); setenv("NUVIO_SHOT_SYNC_SO", "AIOStreams Stable", 1);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  win = SDL_CreateWindow("f06", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN); assert(win);
  assert(SDL_GL_CreateContext(win)); SDL_GL_SetSwapInterval(0); glViewport(0, 0, 1920, 1080);
  layout_modo_definir(0); layout_tela_definir(1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar()); assert(gfx_snap_iniciar(1920, 1080)); assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(160); gfx_icones_dir("deploy/app/art"); dados_iniciar(getenv("NUVIO_DADOS"));
  biblioteca_origens_servidores(semServidores, NULL);
  ajustar(getenv("SOLIDO") ? 0 : 1); gReduz = getenv("REDUZIDO") != NULL; salvos_iniciar();

  listas(PR_B301, N(PR_B301), LST_NUVIO, 0, 64);

  SE("B1-01") { semear(PR_B101, N(PR_B101), MODO_PARAVER); entrar(MODO_PARAVER); foto("B1-01"); }
  SE("B1-03") { semear(PR_B103, N(PR_B103), MODO_ANDAMENTO); entrar(MODO_ANDAMENTO); tecla(SDLK_DOWN); tecla(SDLK_DOWN); foto("B1-03"); }
  SE("B1-02") {
    static const struct { int i; const char *m; int prog, resta; } L[] = { { 0, "2026", 0, 0 }, { 1, "2026 · 98 min", 42, 57 }, { 2, "2026 · 104 min", 0, 0 }, { 3, "2026", 0, 0 }, { 4, "2026 · 92 min", 15, 78 }, { 5, "2026", 0, 0 }, { 6, "2026 · 132 min", 0, 0 } };
    semear(PR_B101, N(PR_B101), MODO_PARAVER);
    incluirAndamentoHome = 1;
    for (int i = 0; i < 7; i++) { snprintf(itens[i].meta, sizeof itens[i].meta, "%s", L[i].m); itens[i].progresso = L[i].prog; itens[i].restanteMin = L[i].resta; }
    publica(); cat_historico_definir_id("tt9000002", "movie", 1);
    biblioteca_servidores_qualidade(gFontes);
    entrar(MODO_PARAVER); incluirAndamentoHome = 1; reconstruir(); focoInicialPendente = 1; roda(8);
    sobeAte(BIB_FIL_PICK);
    teclas(SDLK_RIGHT, 6); tecla(SDLK_RETURN); roda(30); tecla(SDLK_DOWN); incluirAndamentoHome = 1; reconstruir();
    foco.fileira = gradeIni(); foco.coluna = 0; foto("B1-02");
    exibicao = VIS_CARTAZ; gravarPref(); biblioteca_servidores_qualidade(NULL); SDL_Delay(200);
    cat_historico_definir_id("tt9000002", "movie", 0);   // so a B1-02 mostra este visto
  }
  SE("B1-04") {
    nItens = 3;
    item(&itens[0], 50, "The Shawshank Redemption", 27, "1994 · 142 min", "Trakt"); itens[0].fontes = CAT_FONTE_TRAKT | CAT_FONTE_NUVIO;
    item(&itens[1], 51, "Tiny Fugitives", 3, "2026 · 104 min", ""); itens[1].fontes = 0;
    item(&itens[2], 52, "Severance", 175, "2022", "Trakt"); snprintf(itens[2].tipo, 8, "series"); itens[2].nTemporadas = 2;
    publica();
    cat_historico_definir_tempo("tt9000050", "movie", 1, 1795874400000LL);
    cat_historico_definir_tempo("tt9000051", "movie", 1, 1795269600000LL);
    cat_historico_definir_tempo("tt9000052", "series", 1, 1794232800000LL);
    entrar(MODO_ASSISTIDOS); tecla(SDLK_DOWN); tecla(SDLK_DOWN); foto("B1-04");
  }
  SE("B1-05") { nItens = 0; publica(); gTrakt = 0; conta[MODO_COLECOES] = 0; entrar(MODO_COLECOES); foto("B1-05"); gTrakt = 1; conta[MODO_COLECOES] = 11; }
  SE("B1-06") {
    biblioteca_sagas(&gSagas);
    nItens = 0;
    for (int g = 0; g < N(PR_SAGAS); g++)
      for (int k = 0; k < PR_SAGAS[g].n; k++) {
        char meta[16]; snprintf(meta, sizeof meta, "%d", 1990 + k);
        CatItem *c = &itens[nItens];
        item(c, 700 + g * 10 + k, PR_SAGAS[g].nome, k < 4 ? PR_SAGAS[g].capa[k] : 0, meta, "Trakt");
        c->naColecao = 1; nItens++;
      }
    publica();
    for (int g = 0; g < N(PR_SAGAS); g++)
      for (int k = 0; k < PR_SAGAS[g].vistos; k++) {
        char id[16]; snprintf(id, sizeof id, "tt%07d", 9000700 + g * 10 + k); cat_historico_definir_id(id, "movie", 1);
      }
    entrar(MODO_COLECOES); tecla(SDLK_DOWN); foto("B1-06"); tecla(SDLK_RETURN);
    biblioteca_sagas(NULL);
  }
  semear(PR_B101, N(PR_B101), MODO_PARAVER);
  SE("B2-01") { entrar(MODO_PARAVER); tecla(SDLK_UP); teclas(SDLK_RIGHT, 2); tecla(SDLK_RETURN); foto("B2-01"); }
  SE("B2-02") { entrar(MODO_PARAVER); sobeAte(BIB_FIL_MODO); teclas(SDLK_RIGHT, 5); tecla(SDLK_RETURN); foto("B2-02"); }
  SE("B2-03") {
    /* Tiny Fugitives visto some da grade; Nosferatu passa a ser o terceiro. */
    semear(PR_B101, N(PR_B101), MODO_PARAVER);
    memmove(&itens[4], &itens[3], (size_t)(nItens - 4) * sizeof itens[0]);
    item(&itens[3], 40, "Nosferatu", 150, "2024", "Nuvio"); itens[3].naLista = 1;
    publica(); cat_historico_definir_id("tt9000002", "movie", 1);
    conta[0] = 21; entrar(MODO_PARAVER); tecla(SDLK_UP); teclas(SDLK_RIGHT, 3); tecla(SDLK_RETURN); foto("B2-03"); conta[0] = 22;
    cat_historico_definir_id("tt9000002", "movie", 0);
  }
  SE("B9-01") { nItens = 0; publica(); gWl = DESC_WATCHLIST_CARREGANDO; entrar(MODO_PARAVER); foto("B9-01"); gWl = DESC_WATCHLIST_OK; }
  SE("B9-02") { nItens = 0; publica(); gWl = DESC_WATCHLIST_FALHOU; entrar(MODO_PARAVER); foto("B9-02"); gWl = DESC_WATCHLIST_OK; }
  semear(PR_B101, N(PR_B101), MODO_PARAVER);
  SE("B9-03") { gWl = DESC_WATCHLIST_FALHOU; entrar(MODO_PARAVER); foto("B9-03"); gWl = DESC_WATCHLIST_OK; }

  SE("B3-01") { listas(PR_B301, N(PR_B301), LST_NUVIO, 0, 64); entrarListas(FONTE_NUVIO); foto("B3-01"); }
  SE("B3-02") { listas(PR_B301, N(PR_B301), LST_NUVIO, 0, 64); entrarListas(FONTE_NUVIO); sobeAte(BIB_FIL_MODO); teclas(SDLK_RIGHT, 5); tecla(SDLK_RETURN); foto("B3-02"); }
  SE("B3-05") { listas(PR_B305, N(PR_B305), LST_TRAKT, 1, 0); entrarListas(FONTE_TRAKT); foto("B3-05"); }
  SE("B3-06") { listas(PR_B306, N(PR_B306), LST_SIMKL, 0, 0); entrarListas(FONTE_SIMKL); foto("B3-06"); }
  SE("B3-07") { listas(PR_B307, N(PR_B307), LST_TRAKT, 0, 12); entrarListas(FONTE_PUB); foto("B3-07"); }
  SE("B3-09") { listas(PR_B309, N(PR_B309), -1, 0, 0); entrarListas(FONTE_FIXADAS); foto("B3-09"); }
  gNListas = 0;
  SE("B3-03") { entrarListas(FONTE_MDBLIST); foto("B3-03"); }
  SE("B3-04") { entrarListas(FONTE_PLEX); foto("B3-04"); }
  SE("B3-10") { entrarListas(FONTE_JELLYFIN); foto("B3-10"); }
  SE("B3-11") { entrarListas(FONTE_EMBY); foto("B3-11"); }
  SE("B3-08") { entrarListas(FONTE_PUB); snprintf(listaBusca, sizeof listaBusca, "70s horror"); focoListaPendente = 1; remapear(0); foto("B3-08"); listaBusca[0] = 0; }

  listas(PR_B301, N(PR_B301), LST_NUVIO, 0, 64);
  naLista(PR_B401, N(PR_B401));
  SE("B4-01") { naListaAte(PR_B401, N(PR_B401), 50); entrarListas(FONTE_NUVIO); tecla(SDLK_RETURN); roda(60); foto("B4-01"); }
  SE("B4-03") { naLista(PR_B401, 0); gItensCarrega = 1; entrarListas(FONTE_NUVIO); tecla(SDLK_MENU); foto("B4-03"); gItensCarrega = 0; naLista(PR_B401, N(PR_B401)); }
  SE("B4-04") { entrarListas(FONTE_NUVIO); tecla(SDLK_MENU); foto("B4-04"); }
  SE("B4-02") { snprintf(gListas[0].titulo, sizeof gListas[0].titulo, "Watch later"); gListas[0].itens = 0; naLista(PR_B401, 0); entrarListas(FONTE_NUVIO); tecla(SDLK_RETURN); roda(60); foto("B4-02"); }
  listas(PR_B305, N(PR_B305), LST_TRAKT, 1, 0);
  naLista(PR_B406, N(PR_B406));
  SE("B4-05") { entrarListas(FONTE_TRAKT); tecla(SDLK_RETURN); roda(60); foto("B4-05"); }
  SE("B4-07") { entrarListas(FONTE_TRAKT); tecla(SDLK_RETURN); roda(60); tecla(SDLK_MENU); foto("B4-07"); }
  SE("B4-08") { entrarListas(FONTE_TRAKT); tecla(SDLK_RETURN); roda(60); tecla(SDLK_UP); teclas(SDLK_RIGHT, 3); tecla(SDLK_RETURN); foto("B4-08"); }
  SE("B4-09") { entrarListas(FONTE_TRAKT); tecla(SDLK_RETURN); roda(60); tecla(SDLK_UP); teclas(SDLK_RIGHT, 2); tecla(SDLK_RETURN); foto("B4-09"); }
  SE("B4-10") { entrarListas(FONTE_TRAKT); tecla(SDLK_RETURN); roda(60); tecla(SDLK_UP); teclas(SDLK_RIGHT, 3); tecla(SDLK_RETURN); roda(20); teclas(SDLK_DOWN, 4); tecla(SDLK_RETURN); foto("B4-10"); }
  SE("B4-06") { entrarListas(FONTE_TRAKT); tecla(SDLK_RETURN); roda(60); tecla(SDLK_MENU); roda(20); soltaOk(); tecla(SDLK_DOWN); tecla(SDLK_RETURN); roda(30); tecla(SDLK_RETURN); foto("B4-06"); tecla(SDLK_ESCAPE); }
  SE("B4-11") { naListaAte(PR_B411, N(PR_B411), 34); entrarListas(FONTE_TRAKT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); roda(60); tecla(SDLK_UP); teclas(SDLK_RIGHT, 2); tecla(SDLK_RETURN); foto("B4-11"); }
  SE("B5-01") { entrarListas(FONTE_TRAKT); abrirBuscaListas(); digita("70s horr"); teclas(SDLK_UP, 2); teclas(SDLK_RIGHT, 7); foto("B5-01"); teclado_fechar_imediato(); }
  SE("B5-02") { entrarListas(FONTE_TRAKT); tecla(SDLK_UP); teclas(SDLK_RIGHT, 3); tecla(SDLK_RETURN); digita("For the week"); foto("B5-02"); teclado_fechar_imediato(); }
  SE("B5-03") { entrarListas(FONTE_TRAKT); abrirTecladoDescricao(&gListas[0]); digita("Short movies for Saturday night"); foto("B5-03"); teclado_fechar_imediato(); }

  naLista(PR_B406, N(PR_B406));
  SE("B5-04") { entrarListas(FONTE_TRAKT); tecla(SDLK_RETURN); roda(60); tecla(SDLK_MENU); roda(20); soltaOk(); teclas(SDLK_DOWN, 2); tecla(SDLK_RETURN); roda(20); digita("Watch with Ana"); foto("B5-04"); teclado_fechar_imediato(); }

  gVt = 1;
  SE("B8-01") { vtItens(PR_B801, N(PR_B801), "series"); vertudo_abrir("https://x.example", "series", "top", "Top rated"); vtFoto("B8-01"); vertudo_fechar_seco(); }
  SE("B8-03") { vtItens(PR_B803, N(PR_B803), "series"); vertudo_abrir("https://x.example", "series", "top", "Top rated"); vtFoto("B8-01x"); vtTecla(SDLK_RIGHT); vtFoto("B8-03"); vertudo_fechar_seco(); }
  // B8-M1 nao tem prancha: a troca do painel quadro a quadro (16 ms cada).
  SE("B8-M1") {
    vtItens(PR_B803, N(PR_B803), "series"); vertudo_abrir("https://x.example", "series", "top", "Top rated");
    vtFoto("B8-M1-0"); vtTecla(SDLK_RIGHT); vtFoto("B8-M1-x"); vtTecla(SDLK_LEFT); vtFoto("B8-M1-x"); vtTecla(SDLK_RIGHT);
    for (int q = 1; q <= 13; q++) {
      char id[24]; snprintf(id, sizeof id, "B8-M1-%d", q * 16);
      vtQuadro(q % 3 == 1 ? id : NULL);
    }
    vertudo_fechar_seco();
  }
  SE("B8-02") {
    static ColFolder c; static ColSource s[6];
    static const char *const T[] = { "Marvel Studios", "Marvel Animation", "Marvel Television", "Sony Pictures", "20th Century", "Netflix" };
    vtItens(PR_B802, N(PR_B802), "movie");
    c.sources = s; c.nSources = 6; snprintf(c.title, sizeof c.title, "Marvel");
    for (int k = 0; k < 6; k++) {
      snprintf(s[k].title, sizeof s[k].title, "%s", T[k]); snprintf(s[k].type, sizeof s[k].type, "movie");
      snprintf(s[k].base, sizeof s[k].base, "https://x.example"); snprintf(s[k].catId, sizeof s[k].catId, "m%d", k);
    }
    vertudo_colecao(&c); vtFoto("B8-02"); vertudo_fechar_seco();
  }
  return 0;
}
