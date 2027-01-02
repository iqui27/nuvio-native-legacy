// #1083 (S7): o "a seguir" de Continuar assistindo que AINDA NAO FOI AO AR diz
// quando estreia tambem na Home M6 de TV, no selo do cartao e na linha do
// destaque, com a mesma decisao do card classico (continuar_estreia).
//
// Home real (home.c + homem6.c + continuar.c, todas as fontes linkadas), FBO
// GLES2 1920x1080, sem rede e sem credenciais, relogio FIXO (--wrap=time).
// Cenarios (argv[2]):
//   normal  pt, 12/12/2026: "Estreia 17 dez" no selo 150x32 aprovado.
//   virada  pt, 28/12/2026: "Estreia 2 jan 2027" (data com ano que ainda cabe
//           nos 150) e "Estreia 23 jan 2027" (que ja nao cabe).
//   longo   lituano, 28/12/2026: "Transliuojama 2027 saus. 2" / "... 23".
// Em todos:
//   - decisao (continuar_estreia direto): data conhecida e ESTRITAMENTE futura
//     nos dois caminhos (futuro publicado e "a seguir"); futuro publicado com
//     data vencida, igual a agora ou ausente nao e estreia; progresso, rewatch
//     e item fora dos dois caminhos tambem nao.
//   - M6 real (m6_ativo de verdade, Moderna): o selo e conferido DEPOIS do
//     desenho e do corte reais (txt_linha_corta, gfx_cor, txt_desenhar_alpha):
//     texto inteiro, sem reticencias; 150x32 quando cabe; mais largo pela
//     medida da fonte quando nao cabe, dentro das margens de 18 do cartao; o
//     selo de tempo restante segue 150 com o mesmo corte.
//   - The Bear: "a seguir" ja exibido E ainda na lista de futuros publicada
//     (classificacao velha): sem estreia no M6, "A seguir" no card classico.
// Com um diretorio em argv[1], grava os PNG 1920x1080 do cenario.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include "addons.h"
#include "ajustes.h"
#include "artehero.h"
#include "badges.h"
#include "catalogo.h"
#include "continuar.h"
#include "corviva.h"
#include "cwordem.h"
#include "dados.h"
#include "gfx.h"
#include "home.h"
#include "homem6.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ilha.h"
#include "layout.h"
#include "menu.h"
#include "nv_tokens.h"
#include "posterprov.h"
#include "tex_cache.h"
#include "text.h"

#define W 1920
#define H 1080
#define DIA_MS 86400000LL

// --- relogio fixo -------------------------------------------------------------
static time_t relogio;   // 0 = o de verdade
time_t __real_time(time_t *t);
time_t __wrap_time(time_t *t) {
  if (!relogio) return __real_time(t);
  if (t) *t = relogio;
  return relogio;
}

// --- registro dos textos pedidos -------------------------------------------
#define REG_MAX 4096
static char reg[REG_MAX][96];
static int regTipo[REG_MAX], nReg;
enum { R_CORTA = 1, R_TRACK = 2, R_BADGE = 3 };
static void registrar(int tipo, const char *s) {
  if (!s || !s[0] || nReg >= REG_MAX) return;
  snprintf(reg[nReg], sizeof reg[nReg], "%s", s);
  regTipo[nReg++] = tipo;
}
static int registrou(int tipo, const char *s) {
  for (int i = 0; i < nReg; i++) if (regTipo[i] == tipo && !strcmp(reg[i], s)) return 1;
  return 0;
}
static void listar(const char *fase) {
  printf("[%s] textos com Estreia/ESTREIA/A seguir/Restantes/Transliuojama:\n", fase);
  for (int i = 0; i < nReg; i++)
    if (strstr(reg[i], "streia") || strstr(reg[i], "STREIA") || strstr(reg[i], "A seguir") ||
        strstr(reg[i], "Restantes") || strstr(reg[i], "ransliuojama") || strstr(reg[i], "RANSLIUOJAMA"))
      printf("  %d \"%s\"\n", regTipo[i], reg[i]);
}

// --- o selo como foi DESENHADO ------------------------------------------------
// selo()/seloEstreia() em homem6.c: txt_linha_corta(rotulo) -> gfx_cor(placa)
// -> txt_desenhar_alpha(rotulo). A capa do cartao (gfx_arte_cover) vem antes.
typedef struct {
  char txt[96];
  int visto, cortou, wCheia, wLinha;
  float maxW, lx, ly;
  GfxRect cartao, placa;
} Selo;
#define SELO_MAX 8
static Selo selos[SELO_MAX];
static int nSelos, medindo, seloPend = -1, seloEtapa;
static GLuint seloTex;
static GfxRect ultimaCapa;
static Selo *seloDe(const char *txt) {
  for (int i = 0; i < nSelos; i++) if (!strcmp(selos[i].txt, txt)) return &selos[i];
  assert(nSelos < SELO_MAX);
  memset(&selos[nSelos], 0, sizeof selos[nSelos]);
  snprintf(selos[nSelos].txt, sizeof selos[nSelos].txt, "%s", txt);
  return &selos[nSelos++];
}

void __real_gfx_arte_cover(GfxRect r, GLuint tex, float asp, float raio, int soTopo, float a);
void __wrap_gfx_arte_cover(GfxRect r, GLuint tex, float asp, float raio, int soTopo, float a) {
  ultimaCapa = r;
  __real_gfx_arte_cover(r, tex, asp, raio, soTopo, a);
}
TxtLinha __real_txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW);
TxtLinha __wrap_txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) {
  registrar(R_CORTA, s);
  TxtLinha l = __real_txt_linha_corta(e, s, r, g, b, a, maxW);
  if (medindo && s && e == TXT_M6_CAP_FORTE) {
    for (int i = 0; i < nSelos; i++) {
      if (strcmp(selos[i].txt, s)) continue;
      TxtLinha cheia = __real_txt_linha_corta(e, s, r, g, b, a, 100000.0f);
      Selo *k = &selos[i];
      k->visto = 1; k->wCheia = cheia.w; k->wLinha = l.w; k->cortou = l.w < cheia.w;
      k->maxW = maxW; k->cartao = ultimaCapa;
      seloPend = i; seloEtapa = 0; seloTex = l.tex;
      break;
    }
  }
  return l;
}
void __real_gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca);
void __wrap_gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  if (seloPend >= 0 && seloEtapa == 0) { selos[seloPend].placa = r; seloEtapa = 1; }
  __real_gfx_cor(r, raio, cr, cg, cb, ca);
}
void __real_txt_desenhar_alpha(TxtLinha l, float x, float y, float al);
void __wrap_txt_desenhar_alpha(TxtLinha l, float x, float y, float al) {
  if (seloPend >= 0 && seloEtapa == 1 && l.tex == seloTex) {
    selos[seloPend].lx = x; selos[seloPend].ly = y;
    seloPend = -1;
  }
  __real_txt_desenhar_alpha(l, x, y, al);
}
float __real_txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float al, float t);
float __wrap_txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float al, float t) {
  registrar(R_TRACK, s);
  return __real_txt_tracking(e, s, r, g, b, x, y, al, t);
}
float __real_badge_desenhar(float x, float y, const char *texto, BadgeEstilo estilo, float a);
float __wrap_badge_desenhar(float x, float y, const char *texto, BadgeEstilo estilo, float a) {
  registrar(R_BADGE, texto);
  return __real_badge_desenhar(x, y, texto, estilo, a);
}
static int forcarClassico;
int __real_m6_ativo(void);
int __wrap_m6_ativo(void) { return forcarClassico ? 0 : __real_m6_ativo(); }

// --- fixture ----------------------------------------------------------------
static const char *const ANDOR = "tt9253284", *const RUPTURA = "tt11280740",
                         *const URSO = "tt14452776", *const PULP = "tt0110912";
// So para a decisao (nao estao na Home).
static const char *const FUT_VENC = "tt0000101", *const FUT_AGORA = "tt0000102",
                         *const FUT_SEM = "tt0000103", *const FUT_OK = "tt0000104",
                         *const SEG_AGORA = "tt0000105", *const SEG_SEM = "tt0000106",
                         *const SEG_OK = "tt0000107", *const SOLTO = "tt0000108";

static void item(CatItem *it, const char *imdb, const char *titulo, const char *tipo, int art) {
  memset(it, 0, sizeof *it);
  snprintf(it->imdb, sizeof it->imdb, "%s", imdb);
  snprintf(it->titulo, sizeof it->titulo, "%s", titulo);
  snprintf(it->tipo, sizeof it->tipo, "%s", tipo);
  snprintf(it->genero, sizeof it->genero, "%s", !strcmp(tipo, "series") ? "Serie · Drama" : "Filme · Crime");
  snprintf(it->meta, sizeof it->meta, "2022");
  snprintf(it->sinopse, sizeof it->sinopse, "Fixture sem rede do Continuar assistindo.");
  snprintf(it->poster, sizeof it->poster, "deploy/app/art/poster/%02d.jpg", art);
  snprintf(it->backdrop, sizeof it->backdrop, "deploy/app/art/%02d.jpg", art);
  snprintf(it->backdropCatalogo, sizeof it->backdropCatalogo, "%s", it->backdrop);
  snprintf(it->logo, sizeof it->logo, "deploy/app/art/logo/%02d.png", art);
  it->nota = 84;
}

static void popular(long long agoraMs, int diasRuptura) {
  static CatItem v[16];
  static CatFileira f[2];
  memset(f, 0, sizeof f);
  item(&v[0], ANDOR, "Andor", "series", 7);       v[0].temporada = 2; v[0].episodio = 1;
  item(&v[1], RUPTURA, "Ruptura", "series", 8);   v[1].temporada = 2; v[1].episodio = 5;
  item(&v[2], URSO, "O Urso", "series", 5);       v[2].temporada = 3; v[2].episodio = 2;
  item(&v[3], PULP, "Pulp Fiction", "movie", 9);  v[3].progresso = 40; v[3].restanteMin = 92;
  snprintf(f[0].chave, sizeof f[0].chave, "continue_watching");
  snprintf(f[0].titulo, sizeof f[0].titulo, "Continuar assistindo");
  snprintf(f[0].tipo, sizeof f[0].tipo, "movie");
  f[0].ini = 0; f[0].n = 4;
  static const char *const filmes[6] = { "tt15239678", "tt15398776", "tt0816692", "tt2543164", "tt1856101", "tt13238346" };
  for (int i = 0; i < 6; i++) item(&v[4 + i], filmes[i], "Filme", "movie", i);
  snprintf(f[1].chave, sizeof f[1].chave, "destaques");
  snprintf(f[1].titulo, sizeof f[1].titulo, "Em alta");
  snprintf(f[1].tipo, sizeof f[1].tipo, "movie");
  snprintf(f[1].base, sizeof f[1].base, "https://addon.invalid/x");
  snprintf(f[1].catId, sizeof f[1].catId, "destaques");
  f[1].ini = 4; f[1].n = 6;
  cat_definir_tudo(v, 10, f, 2);

  const char *conta[6] = { ANDOR, RUPTURA, URSO, SEG_AGORA, SEG_SEM, SEG_OK };
  cwo_conta_definir(conta, 6);                     // "a seguir" da conta Nuvio
  // Lista de futuros publicada pela montagem, VELHA para o The Bear e os FUT_*.
  const char *futuros[5] = { URSO, FUT_VENC, FUT_AGORA, FUT_SEM, FUT_OK };
  cwo_publicar_futuros(futuros, 5);
  cwo_marcar_estreia(ANDOR, agoraMs + 5 * DIA_MS);
  cwo_marcar_estreia(RUPTURA, agoraMs + diasRuptura * DIA_MS);
  cwo_marcar_estreia(URSO, agoraMs - 3 * DIA_MS);  // ja foi ao ar
  cwo_marcar_estreia(FUT_VENC, agoraMs - 2 * DIA_MS);
  cwo_marcar_estreia(FUT_AGORA, agoraMs);
  cwo_marcar_estreia(FUT_OK, agoraMs + 1);
  cwo_marcar_estreia(SEG_AGORA, agoraMs);
  cwo_marcar_estreia(SEG_OK, agoraMs + 1);
  cwo_marcar_estreia(SOLTO, agoraMs + 5 * DIA_MS);
}

static void gravarAjustes(const char *dir, int idioma) {
  char cam[700];
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dir);
  FILE *a = fopen(cam, "w");
  assert(a);
  // Valores sao o indice da opcao: 0 = ligado (destaque ligado; trailer,
  // vidro, Amigos e relogio desligados).
  fprintf(a, "idioma %d\nidiomaAutoLocal 0\ntrailerHero 1\nhomeLayoutLocal %d\nmodernSidebar 0\nmenuTopoLocal 1\n"
             "vidroLocal 1\nsocialLocal 1\nheroSectionEnabled 0\nanimacoes 0\n"
             "relogioTelaLocal 1\nescalaTextoVersaoLocal 1\nperformanceAutoVersaoLocal 1\n"
             "vidroOpacVersaoLocal 1\n", idioma, HOME_LAYOUT_MODERNA);
  fclose(a);
  ajustes_dir(dir);
  gfx_escala_txt_definir(ajustes_escala_texto());
  artehero_fundo_addon(ajustes_fundo_addon());
  posterprov_preferir_addon(ajustes_poster_addon());
}

static void quadro(Uint32 agora) {
  SDL_PumpEvents();
  tex_bombear(32);
  home_atualizar(1.0f / 60.0f, agora);
  corviva_quadro(1.0f / 60.0f, ajustes_cor_viva(), ajustes_cor_logo(), ajustes_animacoes_reduzidas());
  menu_atualizar(1.0f / 60.0f, agora);
  txt_novo_quadro();
  tex_novo_quadro();
  gfx_novo_quadro();
  gfx_ambiente_preparar();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);
  home_desenhar(agora);
  menu_desenhar(agora);
  ilha_relogio_visivel(0);
  ilha_desenhar(agora);
}

static void salvarPng(const char *dir, const char *nome) {
  if (!dir || !dir[0]) return;
  char cam[800];
  snprintf(cam, sizeof cam, "%s/%s", dir, nome);
  unsigned char *px = malloc((size_t)W * H * 4);
  assert(px);
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  for (int y = 0; y < H; y++) {
    unsigned char *l = (unsigned char *)s->pixels + y * s->pitch;
    memcpy(l, px + (size_t)(H - 1 - y) * W * 4, W * 4);
    for (int x = 0; x < W; x++) l[x * 4 + 3] = 255;
  }
  assert(IMG_SavePNG(s, cam) == 0);
  SDL_FreeSurface(s);
  free(px);
  printf("PNG %s\n", cam);
}

static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  home_evento(&e);
  e.type = SDL_KEYUP;
  home_evento(&e);
}

// Foco no primeiro cartao do Continuar assistindo (Andor): o destaque do M6
// passa a mostrar o titulo em foco.
// Foco no primeiro cartao do Continuar assistindo (Andor): o destaque do M6
// passa a mostrar o titulo em foco.
static void cena(Uint32 *agora) {
  home_teste_carrossel_parado(1);
  home_abrir_sessao();
  home_ir_topo();
  for (int i = 0; i < 30; i++) { *agora += 16; quadro(*agora); }
  tecla(SDLK_DOWN);
  for (int i = 0; i < 239; i++) { *agora += 16; quadro(*agora); SDL_Delay(4); }
  // So o ultimo quadro conta: os textos e os selos como ficaram na tela.
  nReg = 0;
  for (int i = 0; i < nSelos; i++) selos[i].visto = 0;
  medindo = 1;
  *agora += 16; quadro(*agora);
  medindo = 0; seloPend = -1;
  printf("foco: %s\n", home_rastro_foco());
}

static void rotulo(const char *imdb, int maiusc, long long agoraMs, char *out, size_t n) {
  char quando[48];
  assert(cwo_data_curta(cwo_estreia(imdb), agoraMs, ajustes_idioma(), maiusc, quando, sizeof quando));
  snprintf(out, n, maiusc ? i18n("ESTREIA %s") : i18n("Estreia %s"), quando);
}

static int falhas;
#define CHECA(c, ...) do { char m_[256]; snprintf(m_, sizeof m_, __VA_ARGS__); \
  if (c) printf("PASS: %s\n", m_); else { printf("FAIL: %s\n", m_); falhas++; } } while (0)

static int decide(const char *imdb, int progresso, int rewatch) {
  CatItem it;
  char out[64] = "x";
  memset(&it, 0, sizeof it);
  snprintf(it.imdb, sizeof it.imdb, "%s", imdb);
  snprintf(it.tipo, sizeof it.tipo, "series");
  it.progresso = progresso; it.rewatch = rewatch;
  int r = continuar_estreia(&it, 0, out, sizeof out);
  if (r) printf("  continuar_estreia(%s) = \"%s\"\n", imdb, out);
  return r;
}

// O selo de estreia desenhado: inteiro, 150 quando cabe, alargado pela medida
// real quando nao cabe, sempre dentro das margens de 18 do cartao.
static void checaSeloEstreia(const char *nome, const char *txt) {
  Selo *k = seloDe(txt);
  CHECA(k->visto, "M6 selo %s: \"%s\" desenhado", nome, txt);
  if (!k->visto) return;
  float teto = k->cartao.w - 36.0f, preciso = (float)k->wCheia + 16.0f;
  float esperada = preciso <= 150.0f ? 150.0f : (preciso > teto ? teto : preciso);
  printf("  %s: cartao (%.1f,%.1f %.1fx%.1f) placa (%.1f,%.1f %.1fx%.1f) rotulo x=%.1f w=%d/%d corte=%.1f\n",
         nome, k->cartao.x, k->cartao.y, k->cartao.w, k->cartao.h, k->placa.x, k->placa.y,
         k->placa.w, k->placa.h, k->lx, k->wLinha, k->wCheia, k->maxW);
  if (preciso <= teto)
    CHECA(!k->cortou, "M6 selo %s: texto inteiro, sem reticencias (%d de %d)", nome, k->wLinha, k->wCheia);
  else
    CHECA(k->cortou && fabsf(k->placa.w - teto) < 0.51f, "M6 selo %s: nao cabe nem no cartao, corta no teto", nome);
  CHECA(fabsf(k->placa.w - esperada) < 1.01f && fabsf(k->placa.h - 32.0f) < 0.01f,
        "M6 selo %s: placa %.1fx%.1f (esperada %.1fx32)", nome, k->placa.w, k->placa.h, esperada);
  CHECA(k->placa.x >= k->cartao.x + 18.0f - 0.51f &&
        k->placa.x + k->placa.w <= k->cartao.x + k->cartao.w - 18.0f + 0.51f &&
        fabsf(k->placa.y - (k->cartao.y + 18.0f)) < 0.51f,
        "M6 selo %s: dentro das margens de 18 do cartao", nome);
  CHECA(k->lx >= k->placa.x - 0.51f && k->lx + (float)k->wLinha <= k->placa.x + k->placa.w + 0.51f,
        "M6 selo %s: rotulo dentro da placa", nome);
}

int main(int argc, char **argv) {
  const char *saida = argc > 1 ? argv[1] : "";
  const char *cenario = argc > 2 ? argv[2] : "normal";
  int idioma = IDIOMA_PT;
  if (!strcmp(cenario, "normal")) relogio = 1797076800;        // 2026-12-12 12:00 UTC
  else if (!strcmp(cenario, "virada")) relogio = 1798459200;   // 2026-12-28 12:00 UTC
  else if (!strcmp(cenario, "longo")) { relogio = 1798459200; idioma = IDIOMA_LT; }
  else { fprintf(stderr, "cenario: normal | virada | longo\n"); return 2; }
  const long long agoraMs = (long long)relogio * 1000LL;
  setvbuf(stdout, NULL, _IONBF, 0);
  printf("== cenario %s\n", cenario);
  char cache[700], eAndor[96], eRup[96], eUrso[96], hAndor[96], nome[160];
  dados_iniciar("deploy/app/art");
  const char *dir = dados_dir();
  assert(dir && dir[0]);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
#endif
  SDL_Window *janela = SDL_CreateWindow("Nuvio: CW estreia M6", SDL_WINDOWPOS_CENTERED,
                                        SDL_WINDOWPOS_CENTERED, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(janela);
  SDL_GLContext gl = SDL_GL_CreateContext(janela);
  assert(gl);
  GLuint fbo = 0, fboTex = 0;
  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(256);
  gfx_borrao_iniciar(480, 270);
  artehero_definir_falhou(tex_falhou);
  snprintf(cache, sizeof cache, "%s/cache", dir);
  tex_cache_dir(cache);
  gfx_icones_dir("deploy/app/art");
  gravarAjustes(dir, idioma);
  assert(ajustes_idioma() == idioma);
  menu_iniciar();
  assert(home_iniciar("deploy/app/art"));
  AddonRemoto addon = { .nome = "Fixture", .url = "http://127.0.0.1:1/manifest.json", .ativo = 1 };
  assert(addons_definir_lista(&addon, 1));
  popular(agoraMs, strcmp(cenario, "normal") ? 26 : 12);
  assert(time(NULL) == relogio);

  // 0. A decisao, com o relogio no lugar.
  CHECA(!decide(FUT_VENC, 0, 0), "decisao: futuro publicado com data VENCIDA nao e estreia");
  CHECA(!decide(FUT_AGORA, 0, 0), "decisao: futuro publicado com data IGUAL a agora nao e estreia");
  CHECA(!decide(FUT_SEM, 0, 0), "decisao: futuro publicado SEM data nao e estreia");
  CHECA(decide(FUT_OK, 0, 0), "decisao: futuro publicado 1 ms a frente e estreia");
  CHECA(!decide(URSO, 0, 0), "decisao: a seguir ja exibido (e na lista velha de futuros) nao e estreia");
  CHECA(!decide(SEG_AGORA, 0, 0), "decisao: a seguir com data IGUAL a agora nao e estreia");
  CHECA(!decide(SEG_SEM, 0, 0), "decisao: a seguir SEM data nao e estreia");
  CHECA(decide(SEG_OK, 0, 0), "decisao: a seguir 1 ms a frente e estreia");
  CHECA(!decide(FUT_OK, 30, 0) && !decide(SEG_OK, 30, 0), "decisao: com progresso nao e estreia");
  CHECA(!decide(FUT_OK, 0, 1) && !decide(SEG_OK, 0, 1), "decisao: rewatch nao e estreia");
  CHECA(!decide(SOLTO, 0, 0), "decisao: data futura fora de futuros e de a seguir nao e estreia");

  rotulo(ANDOR, 0, agoraMs, eAndor, sizeof eAndor);
  rotulo(RUPTURA, 0, agoraMs, eRup, sizeof eRup);
  rotulo(URSO, 0, agoraMs, eUrso, sizeof eUrso);   // passado: "Estreia" com esta data nao pode sair
  rotulo(ANDOR, 1, agoraMs, hAndor, sizeof hAndor);
  printf("rotulos: \"%s\" \"%s\" \"%s\" | destaque \"%s\"\n", eAndor, eRup, eUrso, hAndor);
  if (!strcmp(cenario, "normal"))
    CHECA(!strcmp(eAndor, "Estreia 17 dez") && !strcmp(eRup, "Estreia 24 dez") && !strcmp(hAndor, "ESTREIA 17 DEZ"),
          "rotulos pt sem ano");
  else if (!strcmp(cenario, "virada"))
    CHECA(!strcmp(eAndor, "Estreia 2 jan 2027") && !strcmp(eRup, "Estreia 23 jan 2027") &&
          !strcmp(hAndor, "ESTREIA 2 JAN 2027"), "rotulos pt com o ano (virada de ano)");
  else
    CHECA(!strncmp(eAndor, "Transliuojama 2027 ", 19) && !strncmp(eRup, "Transliuojama 2027 ", 19),
          "rotulos lituanos longos com o ano");
  seloDe(eAndor); seloDe(eRup);
  char restam[96];
  snprintf(restam, sizeof restam, i18n("%dh %dmin Restantes"), 1, 32);
  seloDe(restam);

  // 1. M6 real.
  Uint32 agora = 1000;
  forcarClassico = 0;
  cena(&agora);
  listar("m6");
  CHECA(__real_m6_ativo() == 1 && !m6_dinamica(), "Home de TV com M6 real ativo (Moderna)");
  checaSeloEstreia("Andor", eAndor);
  checaSeloEstreia("Ruptura", eRup);
  { Selo *ka = seloDe(eAndor), *kr = seloDe(eRup);
    if (!strcmp(cenario, "normal"))
      CHECA(ka->placa.w == 150.0f && kr->placa.w == 150.0f, "M6 selo: o visual aprovado (150x32) nas datas sem ano");
    else if (!strcmp(cenario, "virada"))
      CHECA(ka->placa.w == 150.0f && kr->placa.w > 150.0f,
            "M6 selo: com ano fica 150 enquanto cabe (Andor) e alarga quando nao cabe (Ruptura %.1f)", kr->placa.w);
    else
      CHECA(ka->placa.w > 150.0f && kr->placa.w > 150.0f, "M6 selo: traducao longa alarga (%.1f / %.1f)",
            ka->placa.w, kr->placa.w); }
  CHECA(registrou(R_TRACK, hAndor), "M6 destaque: Andor mostra \"%s\" na linha do hero", hAndor);
  CHECA(!registrou(R_CORTA, eUrso) && !registrou(R_TRACK, eUrso), "M6: The Bear (ja exibido, futuro velho) sem estreia");
  { Selo *k = seloDe(restam);
    CHECA(k->visto && fabsf(k->placa.w - 150.0f) < 0.01f && fabsf(k->maxW - 134.0f) < 0.01f,
          "M6 selo de tempo restante intacto: \"%s\" placa %.1f, corte em %.1f%s", restam, k->placa.w,
          k->maxW, k->cortou ? " (com reticencias, como antes)" : ""); }
  snprintf(nome, sizeof nome, "m6-%s.png", cenario);
  salvarPng(saida, nome);

  // 2. Card classico (o caminho do par 10).
  forcarClassico = 1;
  cena(&agora);
  listar("classico");
  CHECA(registrou(R_BADGE, eAndor) && registrou(R_BADGE, eRup), "classico: Andor e Ruptura com a estreia");
  CHECA(registrou(R_BADGE, i18n("A seguir")) && !registrou(R_BADGE, eUrso),
        "classico: The Bear (futuro velho) segue com A seguir");
  snprintf(nome, sizeof nome, "classico-%s.png", cenario);
  salvarPng(saida, nome);

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  if (falhas) { printf("FAIL: %s: %d verificacao(oes)\n", cenario, falhas); return 1; }
  printf("PASS: %s: estreia do CW no M6 real (decisao, selo desenhado, destaque) e no card classico\n", cenario);
  return 0;
}
