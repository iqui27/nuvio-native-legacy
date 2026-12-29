#ifndef NV_LOCALIZARFALA_H
#define NV_LOCALIZARFALA_H
#include "legenda.h"
#include <string.h>
// Espaços nas duas pontas impedem casar palavras parciais.
static int falaNormalizar(char *out, size_t tam, const char *s) {
  size_t n = 1;
  int fecha = 0, palavras = 0;
  out[0] = ' ';
  for (; *s; ++s) {
    unsigned char c = *s;
    if (fecha) { if (c == fecha) fecha = 0; continue; }
    if (c == '<' || c == '{') { fecha = c == '<' ? '>' : '}'; continue; }
    if (c == 39) continue;
    if (c == 0xe2 && (unsigned char)s[1] == 0x80 && s[2]) {
      unsigned char fim = s[2]; s += 2;
      if (fim == 0x99 || fim == 0x98) continue;
      c = ' ';
    }
    if (c >= 'A' && c <= 'Z') c += 32;
    if (n + 2 >= tam) return -1;
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c >= 128) {
      palavras += out[n-1] == ' '; out[n++] = c;
    } else if (out[n-1] != ' ') out[n++] = ' ';
  }
  if (out[n-1] != ' ') out[n++] = ' ';
  out[n] = 0;
  return palavras;
}
// Só um trecho único e contínuo, inclusive quando passa de uma cartela à outra.
static double localizarFala(const char *texto, const LegendaCue *v, int n) {
  char alvo[512], bloco[2048], linha[800];
  double achou = -1;
  if (falaNormalizar(alvo, sizeof alvo, texto) < 3) return -1;
  size_t tam = strlen(alvo);
  for (int i = 0; i < n; i++) {
    if (falaNormalizar(bloco, sizeof bloco, v[i].texto) < 1) continue;
    size_t primeira = strlen(bloco) - 1, usados = primeira + 1;
    for (int j = i + 1; j < n && usados < primeira + tam; ++j) {
      if (v[j].inicio - v[j-1].fim > 5 || v[j].inicio - v[i].inicio > 45) break;
      if (falaNormalizar(linha, sizeof linha, v[j].texto) < 0) break;
      size_t extra = strlen(linha + 1);
      if (usados + extra >= sizeof bloco) break;
      memcpy(bloco + usados, linha + 1, extra + 1); usados += extra;
    }
    char *p = strstr(bloco, alvo);
    if (!p || p >= bloco + primeira) continue;
    if (achou >= 0) return -1;
    achou = v[i].inicio;
  }
  return achou;
}
#endif
