/* Medida da marca dentro do arquivo de logo (dono, 25/12/2026: a logo ocupa o
 * quadrado todo, sem contorno). Os pacotes de IPTV trazem margem transparente ou
 * um azulejo proprio com a marca pequena no meio; aqui se acha a marca, a cor do
 * fundo dela e se ela e clara ou escura. Puro: sem GL, sem alocar. */
#ifndef NV_LOGOMEDIDA_H
#define NV_LOGOMEDIDA_H
enum { LOGO_NADA = 0, LOGO_RECORTE, LOGO_FUNDO, LOGO_ARTE };
typedef struct {
  int tipo;                 /* LOGO_* */
  float x, y, w, h;         /* a marca, em fracao da textura */
  unsigned char cor[3];     /* a cor do fundo do arquivo (media da borda) */
  unsigned char escura, clara, croma, aspecto;  /* % de pixels escuros e claros; croma medio */
} LogoMedida;

static inline int logom_lum(const unsigned char *q) { return (q[0] * 299 + q[1] * 587 + q[2] * 114) / 1000; }
static inline int logom_dif(const unsigned char *q, const int *c) {
  int m = 0;
  for (int k = 0; k < 3; k++) { int d = q[k] - c[k]; if (d < 0) d = -d; if (d > m) m = d; }
  return m;
}
/* `px` RGBA, 4 bytes. */
static inline LogoMedida logo_medir(const unsigned char *px, int W, int H, int pitch) {
  LogoMedida r = {0};
  if (!px || W < 8 || H < 8) return r;
  int lado = W > H ? W : H, p = lado > 320 ? lado / 320 : 1;
  int x0 = W, y0 = H, x1 = -1, y1 = -1;
#define LOGOM_PX(X, Y) (px + (size_t)(Y) * (size_t)pitch + (size_t)(X) * 4)
  for (int y = 0; y < H; y += p) for (int x = 0; x < W; x += p)
    if (LOGOM_PX(x, y)[3] >= 48) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
  if (x1 - x0 < 4 || y1 - y0 < 4) return r;
  /* O anel logo por dentro da borda, sem os cantos: opaco e de uma cor so = o
   * arquivo traz o proprio fundo. */
  int aw = x1 - x0 + 1, ah = y1 - y0 + 1, menor = aw < ah ? aw : ah, dentro = menor * 3 / 100 + 1;
  int soma[3] = {0}, n = 0, tot = 0, c[3], iguais = 0;
  for (int v = 0; v < 2; v++) {
    for (int i = 0; i < 160; i++) {
      float t = 0.2f + 0.6f * (float)(i / 4) / 39.0f;
      int X = i % 4 < 2 ? x0 + (int)(t * (float)(aw - 1)) : i % 4 == 2 ? x0 + dentro : x1 - dentro;
      int Y = i % 4 >= 2 ? y0 + (int)(t * (float)(ah - 1)) : i % 4 == 0 ? y0 + dentro : y1 - dentro;
      const unsigned char *q = LOGOM_PX(X, Y);
      if (!v) { tot++; if (q[3] >= 225) { n++; for (int k = 0; k < 3; k++) soma[k] += q[k]; } }
      else if (q[3] >= 225 && logom_dif(q, c) <= 30) iguais++;
    }
    if (!v) { if (!n) break; for (int k = 0; k < 3; k++) c[k] = soma[k] / n; }
  }
  r.tipo = n * 100 < tot * 96 ? LOGO_RECORTE : iguais * 100 >= n * 84 ? LOGO_FUNDO : LOGO_ARTE;
  if (n) for (int k = 0; k < 3; k++) r.cor[k] = (unsigned char)c[k];
  if (r.tipo == LOGO_FUNDO) {
    int in = menor * 5 / 100, bx0 = W, by0 = H, bx1 = -1, by1 = -1;
    for (int y = y0 + in; y <= y1 - in; y += p) for (int x = x0 + in; x <= x1 - in; x += p) {
      const unsigned char *q = LOGOM_PX(x, y);
      if (q[3] < 128 || logom_dif(q, c) < 52) continue;
      if (x < bx0) bx0 = x;
      if (x > bx1) bx1 = x;
      if (y < by0) by0 = y;
      if (y > by1) by1 = y;
    }
    if ((bx1 - bx0) * 10 < aw || (by1 - by0) * 25 < ah) r.tipo = LOGO_ARTE;   /* fundo liso sem marca */
    else { x0 = bx0; x1 = bx1; y0 = by0; y1 = by1; }
  }
  long esc = 0, cla = 0, cro = 0, m = 0;
  for (int y = y0; y <= y1; y += p) for (int x = x0; x <= x1; x += p) {
    const unsigned char *q = LOGOM_PX(x, y);
    if (q[3] < 160 || (r.tipo == LOGO_FUNDO && logom_dif(q, c) < 52)) continue;
    int l = logom_lum(q), mx = q[0] > q[1] ? q[0] : q[1], mn = q[0] < q[1] ? q[0] : q[1];
    if (q[2] > mx) mx = q[2];
    if (q[2] < mn) mn = q[2];
    m++; esc += l < 72; cla += l > 176; cro += mx - mn;
  }
  if (m) { r.escura = (unsigned char)(esc * 100 / m); r.clara = (unsigned char)(cla * 100 / m); r.croma = (unsigned char)(cro / m); }
  r.x = (float)x0 / (float)W; r.y = (float)y0 / (float)H;
  r.w = (float)(x1 - x0 + p) / (float)W; r.h = (float)(y1 - y0 + p) / (float)H;
#undef LOGOM_PX
  return r;
}
#endif
