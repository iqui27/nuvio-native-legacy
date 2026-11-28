// Seek thumbnails: black bars cut and the tile filled (miniatura_motor.c barEixo / reduzir, MiniConfig.corte).
// Synthetic decoded frames, no network, no container: each case builds the picture, runs the shrink and checks
// the bars found, how they were known, and that the 16:9 tile has no black band left. The last case runs the whole
// engine on letterboxed clips made by ffmpeg when its command line is installed (skipped otherwise).
//
//   bash tests/miniatura_corte.sh
#define NV_ANDROID 1
#define NV_MINI_FFMPEG 1
#include "../src/miniatura_motor.c"
#include <assert.h>

static int falhas = 0;
#define CONFERE(c, ...) do { if (!(c)) { falhas++; printf("FALHA %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

typedef struct { int w, h, prof, cheio; } Forma;
// Painted picture: bars (top, bottom, left, right) at black with +-2 noise, `brilho` = picture level, `subT`..`subB`
// = rows of bright subtitle text inside the bottom bar (0 = none).
static AVFrame *quadro(Forma fo, int t, int b, int l, int r, int base, int amp, int subT, int subB) {
  AVFrame *f = av_frame_alloc();
  f->format = fo.prof > 8 ? AV_PIX_FMT_YUV420P10LE : fo.cheio ? AV_PIX_FMT_YUVJ420P : AV_PIX_FMT_YUV420P;
  f->width = fo.w; f->height = fo.h;
  f->color_range = fo.cheio ? AVCOL_RANGE_JPEG : AVCOL_RANGE_MPEG;
  f->sample_aspect_ratio = (AVRational){1, 1};
  assert(av_frame_get_buffer(f, 32) == 0);
  int esc = 1 << (fo.prof - 8), preto = fo.cheio ? 0 : 16;
  unsigned semente = 7;
  for (int y = 0; y < fo.h; y++) for (int x = 0; x < fo.w; x++) {
    semente = semente * 1103515245u + 12345u;
    int barra = y < t || y >= fo.h - b || x < l || x >= fo.w - r;
    int v = barra ? preto + (int)((semente >> 16) % 3) : base + ((x * 7 + y * 3) % (amp > 0 ? amp : 1));
    if (subT && y >= fo.h - subB && y < fo.h - subT && x > fo.w / 3 && x < fo.w * 2 / 3 && (x / 6) % 2) v = 235;
    v *= esc;
    if (fo.prof > 8) ((uint16_t *)(f->data[0] + (ptrdiff_t)y * f->linesize[0]))[x] = (uint16_t)v;
    else f->data[0][(ptrdiff_t)y * f->linesize[0] + x] = (uint8_t)v;
  }
  for (int p = 1; p < 3; p++) for (int y = 0; y < fo.h / 2; y++) for (int x = 0; x < fo.w / 2; x++) {
    if (fo.prof > 8) ((uint16_t *)(f->data[p] + (ptrdiff_t)y * f->linesize[p]))[x] = (uint16_t)(128 * esc);
    else f->data[p][(ptrdiff_t)y * f->linesize[p] + x] = 128;
  }
  return f;
}
static MiniMotor *motor(int corte) {
  MiniMotor *m = calloc(1, sizeof *m);
  m->outW = MINI_W; m->outH = MINI_H; m->cfg.corte = corte;
  m->saida = av_frame_alloc();
  return m;
}
static void soltar(MiniMotor *m) { av_frame_free(&m->saida); free(m); }
// Average luma of one output row / column of the tile.
static double linhaSaida(const MiniMotor *m, int y) {
  long s = 0; for (int x = 0; x < m->outW; x++) s += m->saida->data[0][(ptrdiff_t)y * m->saida->linesize[0] + x];
  return (double)s / m->outW;
}
static double colunaSaida(const MiniMotor *m, int x) {
  long s = 0; for (int y = 0; y < m->outH; y++) s += m->saida->data[0][(ptrdiff_t)y * m->saida->linesize[0] + x];
  return (double)s / m->outH;
}
static int semFaixa(const MiniMotor *m) {
  return linhaSaida(m, 0) > 30 && linhaSaida(m, m->outH - 1) > 30 && colunaSaida(m, 0) > 30 && colunaSaida(m, m->outW - 1) > 30;
}
static MiniQuadro rodar(MiniMotor *m, AVFrame *f) {
  MiniQuadro q; memset(&q, 0, sizeof q);
  m->quadro = f;
  CONFERE(reduzir(m, &q) == 0, "reduzir failed");
  return q;
}
static int perto(int v, int alvo, int tol) { return abs(v - alvo) <= tol; }

static long lerArquivo(void *u, int64_t ini, int64_t fim, unsigned char *dst) {
  FILE *fp = u;
  if (fseek(fp, (long)ini, SEEK_SET)) return -1;
  return (long)fread(dst, 1, (size_t)(fim - ini + 1), fp);
}
// Decodes the tile JPEG and counts its edges (top, bottom, left, right rows/columns) that are black (average < 30).
static int jpegBandas(const unsigned char *jpg, int n) {
  const AVCodec *dc = avcodec_find_decoder(AV_CODEC_ID_MJPEG);
  AVCodecContext *c = avcodec_alloc_context3(dc);
  AVPacket *p = av_packet_alloc(); AVFrame *f = av_frame_alloc();
  int bandas = -1;
  if (avcodec_open2(c, dc, NULL) == 0 && av_new_packet(p, n) == 0) {
    memcpy(p->data, jpg, (size_t)n);
    if (avcodec_send_packet(c, p) == 0 && avcodec_receive_frame(c, f) == 0) {
      MiniMotor t; memset(&t, 0, sizeof t); t.saida = f; t.outW = f->width; t.outH = f->height;
      bandas = (linhaSaida(&t, 0) < 30) + (linhaSaida(&t, f->height - 1) < 30) + (colunaSaida(&t, 0) < 30) + (colunaSaida(&t, f->width - 1) < 30);
    }
  }
  av_frame_free(&f); av_packet_free(&p); avcodec_free_context(&c);
  return bandas;
}

int main(int argc, char **argv) {
  Forma hd = {1920, 1080, 8, 0}, hd10 = {3840, 2160, 10, 0}, cheio = {1920, 1080, 8, 1};
  // Margin cut inside an edge: ext / 200 (5 px at 1080, 9 at 1920 wide, 10 at 2160).
  { // 1. 2.39:1 painted into 1920x1080: bars cut, filled.
    MiniMotor *m = motor(1); AVFrame *f = quadro(hd, 140, 140, 0, 0, 60, 150, 0, 0);
    MiniQuadro q = rodar(m, f);
    CONFERE(perto(q.barras[0], 145, 1) && perto(q.barras[1], 145, 1) && !q.barras[2] && !q.barras[3],
            "2.39 bars %d/%d/%d/%d", q.barras[0], q.barras[1], q.barras[2], q.barras[3]);
    CONFERE(q.corteFonte == 1, "2.39 source %d", q.corteFonte);
    CONFERE(semFaixa(m), "2.39 tile still has a black band (top %.0f bottom %.0f)", linhaSaida(m, 0), linhaSaida(m, MINI_H - 1));
    av_frame_free(&f); soltar(m);
  }
  { // 2. A frame that fills 16:9: nothing cut, the tile is byte for byte today's.
    MiniMotor *a = motor(1), *b = motor(0); AVFrame *f = quadro(hd, 0, 0, 0, 0, 60, 150, 0, 0);
    MiniQuadro q = rodar(a, f); rodar(b, f);
    CONFERE(!q.barras[0] && !q.barras[1] && !q.barras[2] && !q.barras[3] && q.corteFonte == 1, "full frame cut");
    int igual = 1;
    for (int y = 0; y < MINI_H && igual; y++)
      igual = !memcmp(a->saida->data[0] + (ptrdiff_t)y * a->saida->linesize[0], b->saida->data[0] + (ptrdiff_t)y * b->saida->linesize[0], MINI_W);
    CONFERE(igual, "full frame tile differs from the fitted one");
    av_frame_free(&f); soltar(a); soltar(b);
  }
  { // 3. A 1920x800 file (already cropped): today letterboxed by us; now filled (sides trimmed).
    Forma f800 = {1920, 800, 8, 0};
    MiniMotor *m = motor(1), *v = motor(0); AVFrame *f = quadro(f800, 0, 0, 0, 0, 60, 150, 0, 0);
    rodar(v, f);
    CONFERE(linhaSaida(v, 0) < 2, "fit mode should letterbox a 1920x800 file");
    MiniQuadro q = rodar(m, f);
    CONFERE(!q.barras[0] && !q.barras[2] && semFaixa(m), "1920x800 not filled");
    av_frame_free(&f); soltar(m); soltar(v);
  }
  { // 4. 4:3 painted into 16:9 (pillarbox): side bars cut, filled (owner 27/11: 4:3 fills too).
    MiniMotor *m = motor(1); AVFrame *f = quadro(hd, 0, 0, 240, 240, 60, 150, 0, 0);
    MiniQuadro q = rodar(m, f);
    CONFERE(perto(q.barras[2], 249, 1) && perto(q.barras[3], 249, 1) && !q.barras[0], "4:3 bars %d/%d/%d/%d",
            q.barras[0], q.barras[1], q.barras[2], q.barras[3]);
    CONFERE(semFaixa(m), "4:3 tile still has a band");
    av_frame_free(&f); soltar(m);
  }
  { // 5. Dark frames: before the title knows its bars they are not cut; after two clear 2.39 frames they take
    //    those bars (their own rows there are black too).
    MiniMotor *m = motor(1);
    AVFrame *escuro = quadro(hd, 140, 140, 0, 0, 18, 4, 0, 0);   // picture at 18..21: dim, never "lit"
    MiniQuadro q = rodar(m, escuro);
    CONFERE(q.corteFonte == 4 && !q.barras[0], "dark first: source %d bars %d", q.corteFonte, q.barras[0]);
    AVFrame *claro = quadro(hd, 140, 140, 0, 0, 60, 150, 0, 0);
    rodar(m, claro); rodar(m, claro);
    q = rodar(m, escuro);
    CONFERE(q.corteFonte == 3 && perto(q.barras[0], 145, 2) && perto(q.barras[1], 145, 2), "dark after memory: source %d bars %d/%d",
            q.corteFonte, q.barras[0], q.barras[1]);
    // 6. Mixed-ratio film: a bright full-frame scene is never cut for the 2.39 scenes.
    AVFrame *imax = quadro(hd, 0, 0, 0, 0, 60, 150, 0, 0);
    q = rodar(m, imax);
    CONFERE(q.corteFonte == 1 && !q.barras[0] && !q.barras[1], "full-frame scene cut: %d/%d", q.barras[0], q.barras[1]);
    // 7. ...nor a dark full-frame scene whose edge lines are dim picture, not black.
    AVFrame *imaxEscuro = quadro(hd, 0, 0, 0, 0, 24, 8, 0, 0);
    q = rodar(m, imaxEscuro);
    CONFERE(!q.barras[0] && !q.barras[1], "dark full-frame scene cut: %d/%d (source %d)", q.barras[0], q.barras[1], q.corteFonte);
    av_frame_free(&escuro); av_frame_free(&claro); av_frame_free(&imax); av_frame_free(&imaxEscuro); soltar(m);
  }
  { // 8. Subtitles burned into the bottom bar: the larger bar on both sides.
    MiniMotor *m = motor(1); AVFrame *f = quadro(hd, 140, 140, 0, 0, 60, 150, 50, 90);
    MiniQuadro q = rodar(m, f);
    CONFERE(q.corteFonte == 2 && perto(q.barras[0], 145, 1) && perto(q.barras[1], 145, 1), "subtitle bar: source %d bars %d/%d",
            q.corteFonte, q.barras[0], q.barras[1]);
    av_frame_free(&f); soltar(m);
  }
  { // 9. 4K 10-bit (black 64) and 10. full range (black 0).
    MiniMotor *m = motor(1); AVFrame *f = quadro(hd10, 280, 280, 0, 0, 60, 150, 0, 0);
    MiniQuadro q = rodar(m, f);
    CONFERE(perto(q.barras[0], 290, 1) && perto(q.barras[1], 290, 1) && semFaixa(m), "10-bit bars %d/%d", q.barras[0], q.barras[1]);
    // cost of finding the bars alone, both axes, on this 4K frame
    int t, b, l, r; unsigned t0 = agoraMs(); int N = 200;
    for (int i = 0; i < N; i++) { barEixo(m, f, 1, 0, 64, 4, &t, &b); barEixo(m, f, 1, 1, 64, 4, &l, &r); }
    printf("4K 10-bit with bars: %.3f ms to find them\n", (double)(agoraMs() - t0) / N);
    av_frame_free(&f); soltar(m);
    m = motor(1); f = quadro(cheio, 140, 140, 0, 0, 60, 150, 0, 0);
    q = rodar(m, f);
    CONFERE(perto(q.barras[0], 145, 1) && perto(q.barras[1], 145, 1) && semFaixa(m), "full-range bars %d/%d", q.barras[0], q.barras[1]);
    av_frame_free(&f); soltar(m);
  }
  { // 11. Off (MiniConfig.corte 0): today's fit, bars kept, nothing reported.
    MiniMotor *m = motor(0); AVFrame *f = quadro(hd, 140, 140, 0, 0, 60, 150, 0, 0);
    MiniQuadro q = rodar(m, f);
    CONFERE(!q.corteFonte && !q.barras[0] && linhaSaida(m, 0) < 20, "corte 0 changed the tile");
    av_frame_free(&f); soltar(m);
  }
  // 12. The whole engine on clips made by ffmpeg (argv: clip paths; the .sh makes them when ffmpeg is installed):
  //     a 2.40:1 picture painted into 1920x1080 (H.264 8-bit and HEVC 10-bit PQ). The JPEG must have no black band.
  for (int i = 1; i < argc; i++) {
    FILE *fp = fopen(argv[i], "rb");
    if (!fp) { CONFERE(0, "clip %s missing", argv[i]); continue; }
    fseek(fp, 0, SEEK_END); int64_t tam = ftell(fp);
    char erro[128] = "";
    MiniMotor *m = mini_motor_abrir(lerArquivo, fp, tam, erro, sizeof erro);
    CONFERE(m != NULL, "%s: %s", argv[i], erro);
    if (!m) { fclose(fp); continue; }
    MiniConfig c; mini_motor_config_padrao(&c); c.corte = 1; mini_motor_config(m, &c);
    unsigned char *jpg = NULL; int nj = 0; MiniQuadro q;
    int r = mini_motor_quadro(m, 6000, 3000, 1, NULL, &jpg, &nj, &q, erro, sizeof erro);
    CONFERE(r == 0, "%s: frame failed: %s", argv[i], erro);
    if (r == 0) {
      int bandas = jpegBandas(jpg, nj);
      printf("%s: %s %d-bit, bars %d/%d/%d/%d of %dx%d, source %d, %u ms\n", argv[i], mini_motor_info(m)->codec,
             mini_motor_info(m)->bits, q.barras[0], q.barras[1], q.barras[2], q.barras[3], q.srcW, q.srcH, q.corteFonte, q.totalMs);
      CONFERE(perto(q.barras[0], 145, 4) && perto(q.barras[1], 145, 4) && q.corteFonte == 1, "%s: bars %d/%d source %d",
              argv[i], q.barras[0], q.barras[1], q.corteFonte);
      CONFERE(bandas == 0, "%s: the JPEG still has a black band (%d)", argv[i], bandas);
    }
    free(jpg); mini_motor_fechar(m); fclose(fp);
  }
  printf(falhas ? "%d FAILURE(S)\n" : "miniatura_corte: all passed\n", falhas);
  return falhas != 0;
}
