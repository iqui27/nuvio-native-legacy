// Prova CPU da politica da capsula. A mistura da GPU e o movimento com
// rolagem precisam de captura em separado. Executar com hero_contraste.sh.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "herocontraste.h"

static const float ganhos[] = {0.94f, 1.0f, 1.11f, 1.22f};

static unsigned rgb(const float c[3]) {
  unsigned v = 0;
  for (int i = 0; i < 3; ++i) v = (v << 8) | (unsigned)(c[i] * 255.0f + 0.5f);
  return (v << 8) | 255u;
}

static void foco(void) {
  Acetinado amarelo = acetinado(250/255.f, 203/255.f, 57/255.f, 1, 1);
  Acetinado azul = acetinado(40/255.f, 92/255.f, 1, 0, 1);
  const unsigned escura = rgb(amarelo.tinta), clara = rgb(azul.tinta);
  assert(escura >> 24 < 128 && clara >> 24 == 255);
  for (int k = 0; k < 4; ++k) for (int ida = 0; ida < 2; ++ida) {
    float anterior = (float)ida;
    int trocas = 0;
    for (int i = 0; i <= 1000; ++i) {
      float bf = (ida ? 1000 - i : i) / 1000.0f;
      float luz = anim_suave((bf - 0.30f) / 0.40f);
      unsigned mistura = (unsigned)i; // sentinela, nao e nenhum extremo
      HeroPintura p = hero_pintura(luz, bf, ganhos[k], mistura, NV_C_GLASS_FG, escura, &amarelo);
      assert(ida ? p.luz <= anterior : p.luz >= anterior);
      assert(p.luz >= 0 && p.luz <= 1);
      if (luz < .5f) {
        assert(p.luz <= 0.07f && (p.tinta & 255u) == 255u && (p.seta & 255u) == 255u);
        if (bf <= .22f) assert(p.tinta == NV_C_GLASS_FG && p.seta == p.tinta);
        // O texto recebe o ganho de text.c. A seta nao recebe.
        if (bf >= .36f) for (int d = 8; d <= 24; d += 8) {
          double t = ((p.tinta >> d) & 255u) * ganhos[k];
          double s = (p.seta >> d) & 255u;
          assert(fabs(t - s) < 1.1);
        }
      } else {
        assert(p.luz >= luz && p.tinta == escura && p.seta == escura);
      }
      if (bf == 0 || bf == 1) assert(p.luz == bf);
      trocas += (p.luz < 0.5f) != (anterior < 0.5f);
      anterior = p.luz;
      p = hero_pintura(luz, bf, ganhos[k], mistura, NV_C_GLASS_FG, clara, &azul);
      assert(p.luz == luz && p.tinta == mistura && p.seta == mistura);
    }
    assert(trocas == 1);
  }
}

static double linear(double c) {
  return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4);
}

static const double pesos[] = {0.2126, 0.7152, 0.0722};

// Conferencia independente por varredura dos 256 niveis de placa e dos
// 52 valores de alfa do reflexo. Procura preservar ao maximo os dois.
static int referencia(unsigned cima, unsigned baixo, HeroRotulo linha, float altura, int *escala) {
  double y = fmax(0, (altura - linha.h - 4) / (2 * altura));
  double branco = floor(255 * fmin(1, linha.brilho));
  for (int s = 255; s >= 0; --s) {
    for (int m = s == 255 ? 51 : 0; m >= 0; --m) {
      double yp = 0, yt = 0;
      for (int j = 0; j < 3; ++j) {
        int d = 24 - 8 * j;
        double a = round(((cima >> d) & 255) * s / 255.);
        double b = round(((baixo >> d) & 255) * s / 255.);
        double topo = fmax(a, b) * (1-y) + fmin(a, b) * y;
        double p = fmin(255, topo * (255-m) / 255 + m + 1);
        yp += pesos[j] * linear(p / 255);
        yt += pesos[j] * linear(((230 * branco + 25 * p) / 255 - 1) / 255);
      }
      if ((yt + 0.05) / (yp + 0.05) >= 4.55) { *escala = s; return m; }
    }
  }
  assert(0);
  return -1;
}

static void faixa(void) {
  const float cores[][3] = {{40/255.f,92/255.f,1}, {254/255.f,107/255.f,34/255.f},
                             {203/255.f,220/255.f,33/255.f}};
  int limitou = 0, preservou = 0;
  for (int n = 0; n < 3; ++n) {
    const Acetinado mat = acetinado(cores[n][0], cores[n][1], cores[n][2], 0, 1);
    assert(mat.tinta[0] == 1);
    unsigned cima = rgb(mat.cima), baixo = rgb(mat.baixo);
    for (int k = 0; k < 5; ++k)
      for (int h = 24; h <= 64; h += 8) {
        HeroRotulo r = {54, 117, (float)h, ganhos[k % 4]};
        int escala = -1, m = referencia(cima, baixo, r, 64, &escala);
        HeroFaixa a = hero_faixa(cima, baixo, 64, r);
        assert(a.escala == escala && lroundf(a.teto * 255) == m);
        HeroFaixa b = hero_faixa(cima ^ 127u, baixo ^ 32u, 64, r);
        assert(a.teto == b.teto && a.escala == b.escala);
        assert((hero_atenuar(cima ^ 67u, a.escala / 255.f) & 255u) == (255u ^ 67u));
        for (int x = -40; x <= 280; ++x) {
          float d = hero_reflexo(0.2f, (float)x, 80, a.teto, r);
          assert(d >= 0 && d <= 0.2f);
          if (x <= -29 || x >= 254) { assert(d == 0.2f); ++preservou; }
          if (x >= 51 && x <= 174) { assert(d == a.teto); limitou += d < 0.2f; }
          float distancia = fmaxf(0, fmaxf(51.f - x, x - 174.f));
          assert(d * fmaxf(0, 1 - distancia / 80) <= a.teto + 1e-6f);
        }
        assert(hero_reflexo(0, 75, 80, a.teto, r) == 0);
        r.w = 0;
        assert(hero_reflexo(0.2f, 75, 80, a.teto, r) == 0.2f);
      }
  }
  assert(limitou && preservou);
}

static void piso(void) {
  double pior = 100;
  int total = 0;
  for (int viva = 0; viva <= 1; ++viva)
    for (int r = 0; r <= 10; ++r) for (int g = 0; g <= 10; ++g) for (int b = 0; b <= 10; ++b) {
      Acetinado o = acetinado(r / 10.f, g / 10.f, b / 10.f, 1, viva);
      if (o.tinta[0] > 0.5f) continue;
      float f = hero_piso(&o);
      assert(f > 0.5f && f < 1.0f);
      for (int ponta = 0; ponta <= 1; ++ponta) {
        double yp = 0, yt = 0;
        for (int i = 0; i < 3; ++i) {
          double p = round(round((ponta ? o.cima[i] : o.baixo[i]) * 255) * f);
          yp += pesos[i] * linear(p / 255);
          yt += pesos[i] * linear(round((230 * round(o.tinta[i] * 255) + 25 * p) / 255) / 255);
        }
        pior = fmin(pior, (yp + .05) / (yt + .05));
        total++;
      }
    }
  assert(pior >= 4.5 && total > 2600);
  printf("Tinta escura sobre placa com base preta: %d pontas, minimo %.3f\n", total, pior);
}

int main(void) {
  foco();
  faixa();
  piso();
  puts("Home Dinamica: par de tinta e placa, brilho, reflexo e cache OK");
  return 0;
}
