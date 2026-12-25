// Fluxo 07 · A JORNADA SEMPRE INTEIRA (prancha TxX0j, fluxo07.pen). Nada rola:
// so a escala muda com o numero de filmes. Funcoes puras em 1920 x 1080.
//   1..5   palco   poster grande, trilho e nome embaixo de cada um
//   6..14  fileira o poster em foco abre e os vizinhos acompanham
//   15+    mural   10, 20 ou 32 colunas; o foco cresce por cima
#ifndef NV_F07_JORNADA_H
#define NV_F07_JORNADA_H
#include <math.h>

#define F07_JOR_X      96.0f     // borda esquerda da area dos filmes
#define F07_JOR_W      1130.0f   // o cristal ocupa a direita
#define F07_JOR_BASE   640.0f    // pe da fileira
#define F07_JOR_MEIO   446.0f    // meio do mural
#define F07_JOR_TOPO   200.0f    // abaixo do nome da jornada
#define F07_JOR_PE     696.0f    // acima da legenda do filme
enum { F07_JOR_PALCO = 0, F07_JOR_FILEIRA, F07_JOR_MURAL };
typedef struct { float x, y, w, h; } F07JorRect;

static inline int f07_jor_modo(int n) {
  return n <= 5 ? F07_JOR_PALCO : n <= 14 ? F07_JOR_FILEIRA : F07_JOR_MURAL;
}
static inline int f07_jor_colunas(int n) {
  return f07_jor_modo(n) != F07_JOR_MURAL ? n : n <= 24 ? 10 : n <= 120 ? 20 : 32;
}
// Quanto o vizinho a `d` posicoes do foco abre na fileira.
static inline float f07_jor_peso(int d) { return d == 1 || d == -1 ? 1.35f : d == 2 || d == -2 ? 1.12f : 1.0f; }

// O nivel de uma jornada pela contagem, a MESMA conta de conq_degraus
// (conquista.c): 1 comecou, 2 metade, 3 quase la, 4 completa.
static inline int f07_jor_nivel(int vistos, int total) {
  if (total <= 0 || vistos <= 0) return 0;
  if (vistos >= total) return 4;
  if (total - vistos <= 1 || (total > 10 && vistos * 5 >= total * 4)) return 3;
  return vistos * 2 >= total ? 2 : 1;
}
// Quantos filmes faltam para subir de nivel; 0 = nada a subir.
static inline int f07_jor_falta(int vistos, int total, int *proximo) {
  int nivel = f07_jor_nivel(vistos, total);
  for (int k = 1; vistos + k <= total; k++)
    if (f07_jor_nivel(vistos + k, total) > nivel) { *proximo = f07_jor_nivel(vistos + k, total); return k; }
  return 0;
}

// Retangulo do filme `i` com o foco em `foco`. O(n) so na fileira (n <= 14).
static inline F07JorRect f07_jor_rect(int n, int i, int foco) {
  F07JorRect r = { F07_JOR_X, 0, 0, 0 };
  if (n < 1 || i < 0 || i >= n) return r;
  if (foco < 0 || foco >= n) foco = 0;
  if (f07_jor_modo(n) == F07_JOR_PALCO) {
    // Passo entre centros; o poster em foco cresce 20 px sem empurrar ninguem.
    float passo = n > 3 ? (F07_JOR_W + 6.0f) / (float)n : 380.0f;
    float w = fminf(260.0f, n > 1 ? passo - 26.0f : 260.0f), cx;
    cx = F07_JOR_X + 10.0f + w * 0.5f + (float)i * passo;
    if (i == foco) w *= 280.0f / 260.0f;
    r.w = w; r.h = w * 1.5f; r.x = cx - w * 0.5f; r.y = 474.0f - r.h * 0.5f;
    return r;
  }
  if (f07_jor_modo(n) == F07_JOR_FILEIRA) {
    const float grande = 248.0f, vao = n > 9 ? 10.0f : 12.0f;
    float soma = 0, un;
    for (int k = 0; k < n; k++) if (k != foco) soma += f07_jor_peso(k - foco);
    un = fminf(grande / 1.35f, (F07_JOR_W - grande - vao * (float)(n - 1)) / soma);
    for (int k = 0; k <= i; k++) {
      r.w = k == foco ? grande : f07_jor_peso(k - foco) * un;
      if (k < i) r.x += r.w + vao;
    }
    r.h = r.w * 1.5f; r.y = F07_JOR_BASE - r.h;
    return r;
  }
  { int c = f07_jor_colunas(n), linhas = (n + c - 1) / c;
    float vao = c > 20 ? 4.0f : c > 12 ? 6.0f : 10.0f;
    float w = (F07_JOR_W - (float)(c - 1) * vao) / (float)c, h = w * 1.5f;
    float topo = F07_JOR_MEIO - ((float)linhas * (h + vao) - vao) * 0.5f;
    r.x += (float)(i % c) * (w + vao); r.y = topo + (float)(i / c) * (h + vao); r.w = w; r.h = h;
    if (i == foco) {
      // Cresce em volta do proprio lugar, sem sair da area dos filmes.
      float fw = c > 12 ? 150.0f : 176.0f, cx = r.x + w * 0.5f, cy = r.y + h * 0.5f;
      r.x = fmaxf(F07_JOR_X, fminf(F07_JOR_X + F07_JOR_W - fw, cx - fw * 0.5f));
      r.w = fw; r.h = fw * 1.5f;
      r.y = fmaxf(F07_JOR_TOPO, fminf(F07_JOR_PE - r.h, cy - r.h * 0.5f));
    } }
  return r;
}

// Para onde o D-pad leva. Devolve o indice novo, ou -1 quando sai dos filmes
// (para cima: nada; para baixo: as jornadas do rodape; lados: fim da jornada).
static inline int f07_jor_mover(int n, int foco, int dx, int dy) {
  if (n < 1 || foco < 0 || foco >= n) return -1;
  if (dx) return foco + dx >= 0 && foco + dx < n ? foco + dx : -1;   // o mural continua na outra linha
  if (dy && f07_jor_modo(n) == F07_JOR_MURAL) {
    int c = f07_jor_colunas(n), alvo = foco + dy * c;
    if (alvo >= 0 && alvo < n) return alvo;
    if (dy > 0 && foco / c < (n - 1) / c) return n - 1;              // ultima linha incompleta
  }
  return -1;
}
#endif
