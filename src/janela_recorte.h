#ifndef NV_JANELA_RECORTE_H
#define NV_JANELA_RECORTE_H
// RECORTE DE FONTE PELO RETANGULO DE DESTINO AMPLIADO (video_android.c). Regra
// pura, para o teste poder medir a mesma conta que vai para a tela:
//   escala = dw/sw, dh/sh;  W,H = quadro * escala;  X,Y = d - s * escala.
typedef struct { int x, y, w, h; } NvJanela;

static inline NvJanela nv_janela_recorte(double qw, double qh, int sx, int sy, int sw, int sh,
                                         int dx, int dy, int dw, int dh) {
  // Quadro INTEIRO num destino que o chamador ja calculou: o destino e exato.
  if (sx <= 0 && sy <= 0 && sw >= (int)qw && sh >= (int)qh) return (NvJanela){ dx, dy, dw, dh };
  double ex = (double)dw / (double)sw, ey = (double)dh / (double)sh;
  double x = dx - sx * ex, y = dy - sy * ey;
  return (NvJanela){ (int)(x + (x < 0 ? -0.5 : 0.5)), (int)(y + (y < 0 ? -0.5 : 0.5)),
                     (int)(qw * ex + 0.5), (int)(qh * ey + 0.5) };
}

// A janela prevista antes do tamanho do video serve para a medida? O recorte e
// arredondado para numero par na FONTE, entao 1280x720 e 1920x1080 dao janelas
// que diferem em poucos pixels para a mesma imagem.
#define NV_JANELA_FOLGA 6
static inline int nv_janela_serve(NvJanela a, NvJanela b) {
  int d[4] = { a.x - b.x, a.y - b.y, (a.x + a.w) - (b.x + b.w), (a.y + a.h) - (b.y + b.h) };
  for (int i = 0; i < 4; i++) if (d[i] > NV_JANELA_FOLGA || d[i] < -NV_JANELA_FOLGA) return 0;
  return 1;
}
#endif
