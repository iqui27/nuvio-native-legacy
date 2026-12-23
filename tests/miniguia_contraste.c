// O mini guia sobre o video: a UI e composta pelo alfa por cima do plano de
// video, entao o contraste depende do quadro que esta tocando. Aqui a faixa e
// desenhada sobre o furo real, composta sobre video branco e preto, e cada
// texto tem de passar de 4,5:1 nos dois. Com um argumento, grava as capturas
// 1920x1080 sobre um quadro claro e um escuro.
#include "epg.h"
// Metade das capturas mostra a grade que falhou, metade a que carrega.
static int gradeFalhou;
static int testeEstadoFonte(const char *k) { return gradeFalhou ? EPG_FALHOU : epg_fonte_estado(k); }
#define epg_fonte_estado(k) testeEstadoFonte(k)
#include "../src/guia.c"
#include "catalogo.h"
#include "tex_cache.h"
#include "video.h"
#include <SDL2/SDL_image.h>
#include <assert.h>

#define TW 1920
#define TH 1080
static unsigned char *ui, *quadro;
static int falhas;

static void hora(time_t t, char *d, size_t n) {
  struct tm g; gmtime_r(&t, &g); strftime(d, n, "%Y%m%d%H%M%S +0000", &g);
}
static void prog(char *x, size_t n, const char *canal, time_t i, time_t f, const char *tit) {
  char a[32], b[32]; size_t u = strlen(x);
  hora(i, a, sizeof a); hora(f, b, sizeof b);
  snprintf(x + u, n - u, "<programme start=\"%s\" stop=\"%s\" channel=\"%s\"><title>%s</title></programme>", a, b, canal, tit);
}
static void semear(void) {
  static const char *const N[] = { "TV Litoral", "Canal Serra", "TV Central", "Rede Norte", "TV Planalto" };
  time_t m = (time(NULL) / 1800) * 1800;
  static char xml[6000];
  stagingZerar(); sTeto = 30000;
  int f = sFonte(LTV_M3U, "ficticia", "Lista", "");
  for (int i = 0; i < 5; i++) {
    char id[16], epg[16]; GCru c = {0};
    snprintf(id, sizeof id, "f%d", i); snprintf(epg, sizeof epg, "x%d", i);
    c.id = id; c.nome = N[i]; c.numero = 131 + i; c.grupo = "Abertos";
    c.epgId = i == 0 || i == 4 ? "" : epg; c.logo = c.desc = c.tvgNome = c.url = c.ua = c.ref = "";
    sGrupoInfo(f, c.grupo, 1); sCanalAdd(f, &c); sLtvF[f].total++;
  }
  favLido = 1; adotarStaging(); estado = G_PRONTO;
  snprintf(xml, sizeof xml, "<tv><channel id=\"x1\"><display-name>a</display-name></channel><channel id=\"x2\">"
           "<display-name>b</display-name></channel><channel id=\"x3\"><display-name>c</display-name></channel>");
  prog(xml, sizeof xml, "x1", m - 1800, m + 2700, "Tarde na Serra");
  prog(xml, sizeof xml, "x1", m + 2700, m + 5400, "Jornal da Serra");
  prog(xml, sizeof xml, "x1", m + 5400, m + 9000, "Cinema em Casa");
  prog(xml, sizeof xml, "x2", m - 1800, m + 3600, "Sem Fronteiras");
  prog(xml, sizeof xml, "x2", m + 3600, m + 9000, "Especial de Natal");
  prog(xml, sizeof xml, "x3", m - 900, m + 1800, "Roda de Conversa");
  prog(xml, sizeof xml, "x3", m + 1800, m + 9000, "Festival de Inverno");
  strcat(xml, "</tv>");
  Uint32 w0 = SDL_GetTicks();
  while (epg_estado() == EPG_BAIXANDO && SDL_GetTicks() - w0 < 5000) { epg_passo(); SDL_Delay(1); }
  assert(epg_xml_processar(xml) == 7);
  guia_epg_manual_definir("f1", "", "x1"); guia_epg_manual_definir("f2", "", "x2"); guia_epg_manual_definir("f3", "", "x3");
}

static void desenhar(SDL_Window *w) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  for (int q = 0; q < 60; q++) {
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6); gfx_novo_quadro();
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_furo(tela);
    bandaUlt = SDL_GetTicks();
    guia_desenhar(SDL_GetTicks());
    if (q == 59) glReadPixels(0, 0, TW, TH, GL_RGBA, GL_UNSIGNED_BYTE, ui);
    SDL_GL_SwapWindow(w);
  }
}
// Um quadro de video sintetico: claro (estudio branco com formas) ou escuro.
static void quadroPixel(int claro, int x, int y, float *c) {
  float k = (float)(x + y) / (TW + TH), r1 = hypotf(x - 1300.0f, y - 620.0f), r2 = hypotf(x - 520.0f, y - 860.0f);
  if (claro) {
    c[0] = 245 - 18 * k; c[1] = 243 - 22 * k; c[2] = 236 - 30 * k;
    if (r1 < 300) { c[0] = 236; c[1] = 164; c[2] = 186; }
    if (r2 < 190) { c[0] = 250; c[1] = 226; c[2] = 70; }
    if (x > 1500 && y > 520) { c[0] = c[1] = c[2] = 255; }
  } else {
    c[0] = 14 + 18 * k; c[1] = 20 + 22 * k; c[2] = 34 + 30 * k;
    if (r1 < 300) { c[0] = 52; c[1] = 26; c[2] = 38; }
    if (r2 < 190) { c[0] = 18; c[1] = 48; c[2] = 52; }
  }
}
// O SurfaceFlinger soma a UI ja multiplicada pelo alfa: cor + (1 - alfa) x video.
static void compor(int modo) {   // 0 preto, 1 branco, 2 escuro, 3 claro
  for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
    const unsigned char *p = ui + ((TH - 1 - y) * TW + x) * 4;
    unsigned char *d = quadro + (y * TW + x) * 4;
    float v[3] = { 0, 0, 0 }, t = 1.0f - p[3] / 255.0f;
    if (modo == 1) v[0] = v[1] = v[2] = 255;
    else if (modo) quadroPixel(modo == 3, x, y, v);
    for (int i = 0; i < 3; i++) d[i] = (unsigned char)fminf(255.0f, p[i] + t * v[i] + 0.5f);
    d[3] = 255;
  }
}
static void salvar(const char *pre, const char *nome) {
  char arq[700]; SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(quadro, TW, TH, 32, TW * 4, SDL_PIXELFORMAT_RGBA32);
  snprintf(arq, sizeof arq, "%s-%s.png", pre, nome); assert(s && IMG_SavePNG(s, arq) == 0);
  SDL_FreeSurface(s); printf("captura: %s\n", arq);
}
static double linear(double c) { c /= 255.0; return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4); }
static int cmp(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
// Contraste do texto da caixa: a mediana e o fundo, os 1,5% mais claros a tinta.
static void medir(const char *onde, const char *que, float x, float y, float w, float h) {
  static double l[400 * 80]; int n = 0;
  for (int j = (int)y; j < (int)(y + h); j++) for (int i = (int)x; i < (int)(x + w) && n < (int)(sizeof l / sizeof *l); i++) {
    const unsigned char *p = quadro + (j * TW + i) * 4;
    l[n++] = 0.2126 * linear(p[0]) + 0.7152 * linear(p[1]) + 0.0722 * linear(p[2]);
  }
  qsort(l, (size_t)n, sizeof *l, cmp);
  double c = (l[(int)(n * 0.985)] + 0.05) / (l[n / 2] + 0.05);
  int ok = c >= 4.5; falhas += !ok;
  printf("%s %-28s %-18s %5.1f:1\n", ok ? "ok  " : "FORA", onde, que, c);
}
static void medirTudo(const char *onde) {
  float topo = NV_TELA_H - 36.0f - (float)G_B_LINHAS * G_B_ROW - 86.0f, yR = topo + 44.0f, y0 = yR + 42.0f;
  time_t agora = time(NULL), ini = janelaIni(agora);
  float ppm = G_L_FAIXA_W / (float)G_L_JANELA_MIN, agoraX = G_L_FAIXA_X + (float)(agora - ini) / 60.0f * ppm;
#define LIN(k) (y0 + (float)(k) * G_B_ROW)
  medir(onde, "titulo", G_AREA_X, topo, 200, 34);
  medir(onde, "hora 2", G_L_FAIXA_X + 60 * ppm + 8, yR + 2, 62, 24);
  medir(onde, "canal", G_AREA_X + 118, LIN(1), 130, 26);
  medir(onde, "numero do canal", G_AREA_X + 118, LIN(1) + G_B_CEL - 25, 40, 22);
  medir(onde, "canal em foco", G_AREA_X + 118, LIN(2), 130, 26);
  medir(onde, "no ar", G_L_FAIXA_X + 14, LIN(1) + 8, 150, G_B_CEL - 20);
  medir(onde, "no ar em foco", G_L_FAIXA_X + 14, LIN(2) + 8, 150, G_B_CEL - 20);
  medir(onde, "programa seguinte", G_L_FAIXA_X + 45 * ppm + 14, LIN(1) + 8, 150, G_B_CEL - 20);
  medir(onde, "seguinte, linha 4", G_L_FAIXA_X + 30 * ppm + 40, LIN(3) + 8, 150, G_B_CEL - 20);
  medir(onde, "sem grade", agoraX + 16, LIN(0) + 8, 200, G_B_CEL - 20);
  medir(onde, "iniciais", G_AREA_X + 40, LIN(0) + 10, 32, G_B_CEL - 20);
}

int main(int argc, char **argv) {
  char arq[1024], nome[80];
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  snprintf(arq, sizeof arq, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
  epg_so_provedores(1); dados_iniciar(getenv("NUVIO_DADOS"));
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  SDL_Window *w = SDL_CreateWindow("miniguia", 0, 0, TW, TH, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(w && SDL_GL_CreateContext(w)); IMG_Init(IMG_INIT_PNG);
  glViewport(0, 0, TW, TH); gfx_tamanho_alvo(TW, TH);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64); gfx_icones_dir("deploy/app/art");
  ui = malloc(TW * TH * 4); quadro = malloc(TW * TH * 4); assert(ui && quadro);
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar();
  semear();
  CatItem tv = { .tipo = "channel", .imdb = "f2", .titulo = "TV Central" };
  static const VideoSimulacao sim = { .aceita = 1, .pronto = 1, .tocando = 1 };
  cat_definir(&tv, 1); player_abrir(0, NULL); player_marcar_canal(&tv);
  video_simular(&sim); player_definir_fonte("https://example.invalid/c.m3u8");
  guia_overlay_abrir(); entrada = 1; guia_focar_id("f2");
  for (int vidro = 1; vidro >= 0; vidro--) for (int transp = 1; transp >= 0; transp--) {
    static const char *const V[] = { "preto", "branco", "escuro", "claro" };
    ajustes_shot_valor("vidroLocal", vidro ? 0 : 1);
    ajustes_definir_guia_transparente(transp);
    assert(ajustes_vidro() == vidro && ajustes_guia_transparente() == transp);
    entrada = 1; gradeFalhou = transp; desenhar(w);
    for (int m = 0; m < 4; m++) {
      compor(m);
      snprintf(nome, sizeof nome, "%s, %s, %s", vidro ? "vidro" : "solido", transp ? "translucido" : "opaco", V[m]);
      medirTudo(nome);
      snprintf(nome, sizeof nome, "%s-%s-%s", vidro ? "vidro" : "solido", transp ? "translucido" : "opaco", V[m]);
      if (argc > 1 && (transp || m == 3)) salvar(argv[1], nome);
    }
  }
  printf("miniguia_contraste: %d fora de 4,5:1\n", falhas);
  return falhas ? 1 : 0;
}
