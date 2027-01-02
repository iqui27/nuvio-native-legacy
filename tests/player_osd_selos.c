// Fluxo 11, estudo 08. Mede as peças enviadas ao desenho, sem criar uma janela.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "ajustes.h"
#include "audioinfo.h"
#include "badges.h"
#include "estatvivoui.h"
#include "plrilha.h"
#include "plrui.h"
#include "relogiocap.h"
#include "selotoca.h"

#define NV_VTELA_W 1920.0f
#define PLR_BARRA_Y 900.0f
#define FORMATO_PIL_H 56.0f
static int pos = PLR_POS_CANTO, estilo = PLR_FMT_MARCAS, codec = 1, largura = 3840;
static int atmos = 1, estat, esquerda, alternativo, n, divisores, pronto = 1, anunciou = 1, recortes;
static const char *hdr = "DolbyVision";
static VideoFaixa faixa = { .canais = 6, .codec = "eac3" };
static double fps;
static GfxRect grupo, ilha;
static char nomes[4][40];
int ajustes_plr_formato(void) { return estilo; }
int ajustes_plr_formato_pos(void) { return pos; }
int ajustes_plr_codec(void) { return codec; }
int ajustes_estat_lado(void) { return esquerda; }
int video_pronto(void) { return pronto; }
int video_decoder_anunciou(void) { return anunciou; }
const char *video_hdr(void) { return hdr; }
int video_tem_atmos(void) { return atmos; }
int video_audio_atual(void) { return 0; }
const VideoFaixa *video_audio(int i) { return i == 0 ? &faixa : NULL; }
void video_informacoes(VideoInfo *info) { info->fps = fps; }
int estatvivo_aberto(void) { return 0; }
int estatvivo_fixado(void) { return estat; }
void estatvivo_retangulo_atual(float *r) { r[0] = esquerda ? 64 : 1256; r[1] = 32; r[2] = 600; r[3] = 300; }
int plrilha_rect(GfxRect *r) { *r = ilha; return r->w > 0; }
void plrui_material_plano(GfxRect r, float raio, float a) { assert(raio == 28 && a == 1); grupo = r; }
void plrui_sep(float x, float y, float a) { (void)x; (void)y; (void)a; divisores++; }
void plrui_decimal(char *s) { char *p = strchr(s, '.'); if (p) *p = ','; }
int txt_largura(TxtEstilo t, const char *s) { (void)t; return (int)strlen(s) * 14; }
static int marcaDtsAtual(void) { return -1; }
static int formatoImagem(FormatoMarca *marcas) {
  int r = selotoca_resolucao(largura, 0), m = selotoca_hdr(hdr, hdr && !strcmp(hdr, "DolbyVision"), -1), k = 0;
  if (r >= 0) marcas[k++] = (FormatoMarca)r;
  if (m >= 0) marcas[k++] = (FormatoMarca)m;
  return k;
}
static float fileiraFormato(Uint32 t, float x, float y, float a, int medir, float *w) {
  (void)t; (void)x; (void)y; (void)a;
  if (medir) *w = 1000; else alternativo++;
  return 42;
}
static void registrar(const char *s, float x, float cy, float w) {
  assert(n < 4 && cy == grupo.y + 28 && x >= grupo.x + 22 && x + w <= grupo.x + grupo.w - 20);
  snprintf(nomes[n++], sizeof nomes[0], "%s", s);
}
#define osdnTexto(t,s,x,y,w,d,a) registrar((s),(x),(y),(w))
#define marca_formato_largura(f,h) ((f) == FMT_HDR10 ? 2.5f * (h) : 62.0f)
#define marca_formato(f,x,y,h,...) registrar(marca_formato_nome(f),(x),(y)+(h)/2,marca_formato_largura(f,h))
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  assert(x == 64 && y == 824 && x + w <= 960 && h == 56);
  recortes++;
  return (GfxRecorteAnt){ .ativo = 1 };
}
void gfx_recorte_voltar(GfxRecorteAnt ant) { assert(ant.ativo); recortes--; }
#include "../src/player_osd_selos.inc"

static void quadro(void) {
  n = divisores = alternativo = 0; grupo = (GfxRect){0};
  osdnSelos(1200, 1);
}
int main(void) {
  quadro();
  assert(grupo.x == 64 && grupo.y == 35 && grupo.h == 56 && grupo.w == 228);
  assert(n == 3 && !strcmp(nomes[0], "4K") && !strcmp(nomes[1], "Dolby Vision") && !strcmp(nomes[2], "Dolby Atmos"));
  estat = 1; fps = 23.976; quadro();
  assert(n == 4 && divisores == 1 && !strcmp(nomes[3], "23,98 fps"));
  estat = 0; atmos = 0; hdr = "HDR10"; largura = 1920; quadro();
  assert(n == 3 && !strcmp(nomes[0], "1080p") && !strcmp(nomes[1], "HDR10") && !strcmp(nomes[2], "Dolby Digital+"));
  assert(grupo.w == 42 + 70 + 17 + 74 + 17 + 62);
  // Pronto sem videoInfo: "none" ainda não quer dizer SDR.
  codec = 0; hdr = "none"; anunciou = 0; quadro();
  assert(n == 2 && !strcmp(nomes[0], "1080p") && !strcmp(nomes[1], "5.1"));
  anunciou = 1; quadro();
  assert(n == 3 && !strcmp(nomes[1], "SDR") && !strcmp(nomes[2], "5.1"));
  hdr = "desconhecido"; quadro(); assert(n == 2);
  estat = 1; esquerda = 1; fps = NAN; quadro(); assert(n == 2 && !divisores && grupo.x == 680);
  estat = 0; pos = PLR_POS_ABAIXO; quadro(); assert(grupo.x == 64 && grupo.y == 824);
  pos = PLR_POS_CANTO; ilha = (GfxRect){200, 31, 1672, 64}; quadro(); assert(n == 1 && grupo.x + grupo.w <= 184);
  ilha.x = 106; quadro(); assert(!n && !grupo.w);
  ilha.w = 0; hdr = "none"; pronto = largura = faixa.canais = 0; quadro(); assert(!n && !grupo.w);
  pos = PLR_POS_ABAIXO;
  for (estilo = PLR_FMT_TEXTO; estilo <= PLR_FMT_SELOS; estilo++) if (estilo != PLR_FMT_MARCAS) {
    quadro(); assert(alternativo == 1 && !n && !recortes);
  }
  estilo = PLR_FMT_OFF; quadro(); assert(!alternativo && !grupo.w && !n);
  puts("player_osd_selos: ok");
  return 0;
}
