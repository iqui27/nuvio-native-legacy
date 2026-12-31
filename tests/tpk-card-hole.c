// Real crop, video plane and gfx_furo; only GL calls are instrumented.
#define main old_roi_main
#include "tpk-roi.c"
#undef main
#include "gfx.h"
#include "layout.h"
#include "trailer.h"
#include <math.h>

static int telaW=1920, telaH=1080, dinPendente, ambPendente, ambIntacta;
static int recorteAtivo, recorteBox[4], scissor[4], scissorOn;
static float escAtiva=1.0f, subAtual[4]={0,0,1,1}, clearAlpha;
int gfx_n_rect, gfx_n_cheio, gfx_rastro_grandes;
double gfx_fill, gfx_fill_modo[GFX_NMODOS];
unsigned long long gfx_modos_desligados;
static unsigned char alpha[1080][1920];
unsigned gfx_furo_assin;
static int cenaModo, somas, limpezas;
static GfxRect somado;
// Record what the real gfx_furo submits to scene bookkeeping. Mode 1 must
// measure the hole without clearing the display before the draw pass.
static void cenaSomar(GfxRect r, GLuint tex, GfxModo modo, float foco, float px, float py,
                      float raio, float cr, float cg, float cb, float ca) {
  assert(!tex && modo == GFX_COR && foco == 0 && px == 0 && py == 0 && raio == -1.0f);
  assert(cr == 0 && cg == 0 && cb == 0 && ca == 0);
  somado = r;
  somas++;
}
static void dinDescarregar(void) {}
void gfx_ambiente_descarregar(void) {}
static void probeEnable(GLenum cap) { assert(cap==GL_SCISSOR_TEST); scissorOn=1; }
static void probeDisable(GLenum cap) { assert(cap==GL_SCISSOR_TEST); scissorOn=0; }
static void probeScissor(int x,int y,int w,int h) {
  scissor[0]=x; scissor[1]=y; scissor[2]=w; scissor[3]=h;
}
static void probeColor(float r,float g,float b,float a) { (void)r;(void)g;(void)b;clearAlpha=a; }
static void probeClear(GLbitfield mask) {
  assert(mask==GL_COLOR_BUFFER_BIT && scissorOn);
  limpezas++;
  for (int y=0;y<1080;y++) for (int x=0;x<1920;x++)
    if (x>=scissor[0] && x<scissor[0]+scissor[2] && y>=scissor[1] && y<scissor[1]+scissor[3])
      alpha[1079-y][x]=(unsigned char)(clearAlpha*255);
}
#define glEnable probeEnable
#define glDisable probeDisable
#define glScissor probeScissor
#define glClearColor probeColor
#define glClear probeClear
#define GFX_TR_RECT(...) ((void)0)
#define GFX_OUTRO_INI() ((void)0)
#define GFX_OUTRO_FIM() ((void)0)
static void vidroDesenho(GfxRect r, GLuint t, GfxModo m, float f, float px, float py, float raio, float cr, float cg, float cb, float a, int ambiente) {
  (void)ambiente;
  (void)r;(void)t;(void)m;(void)f;(void)px;(void)py;(void)raio;(void)cr;(void)cg;(void)cb;(void)a;
}
static void vidroFuro(GfxRect r) { (void)r; }
#include "tpk-card-hole-real.h"

int main(void) {
  nv_tpk_video_registrar(hAbrir,hParar,hInt,hInt,hInt,hJanela,hPos);
  cartaoExpandido(); // Round 5: the 606x340 final plane still determines the hole.
  video_tocar("http://x/apple-card.m3u8");
  video_tpk_trailer_marcar(1); video_tpk_cartao_marcar(1);
  video_tpk_tizen_definir("6.0");
  nv_tpk_video_evento(6,1920,804);
  int sx,sy,sw,sh;
  trailer_recorte(1920,804,1.0f,606,341,&sx,&sy,&sw,&sh);
  video_janela_fonte(sx,sy,sw,sh,40,300,606,341);
  confere("Apple cover plane may extend beyond the card",-63,300,815,341);
  GfxRect hole;
  video_tpk_cartao_furo(40,300,606,341,&hole.x,&hole.y,&hole.w,&hole.h);
  memset(alpha,255,sizeof alpha);
  gfx_furo(hole);
  int opaque=alpha[470][20]==255;
  printf("%s Apple cover: pixel (20,470) stays opaque\n",opaque ? "ok  " : "FALHA");
  assert(opaque);
  assert(hole.x==40 && hole.y==300 && hole.w==606 && hole.h==341);
  assert(alpha[470][300]==0);
  assert(somas == 0 && limpezas == 1 && !scissorOn);
  memset(alpha,255,sizeof alpha);
  int antes = gfx_n_rect;
  cenaModo = 1;
  gfx_furo(hole);
  assert(somas == 1 && limpezas == 1 && gfx_n_rect == antes && !scissorOn);
  assert(somado.x == hole.x && somado.y == hole.y && somado.w == hole.w && somado.h == hole.h);
  assert(alpha[470][300] == 255);
  cenaModo = 2;
  gfx_furo(hole);
  assert(somas == 2 && limpezas == 2 && gfx_n_rect == antes + 1 && !scissorOn);
  assert(alpha[470][39] == 255 && alpha[470][40] == 0);
  assert(alpha[470][645] == 0 && alpha[470][646] == 255);
  assert(alpha[299][300] == 255 && alpha[300][300] == 0);
  assert(alpha[640][300] == 0 && alpha[641][300] == 255);
  cenaModo = 0;
  puts("ok  scene measurement preserves pixels until the card draw");
  video_recorte_reaplicar();
  confere("Apple cover replay keeps its plane",-63,300,815,341);
  assert(falhas==0);
  puts("tpk-card-hole: PASS");
  return 0;
}
