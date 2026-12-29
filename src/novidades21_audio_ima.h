// Um bloco estéreo IMA/WAV do guia de cada vez. O WAV de 96 s ocupa
// ~2,3 MB a 24 kHz e o de 54 s, ~2,6 MB a 48 kHz. Manter o PCM inteiro
// de 96 s a 48 kHz custaria mais 18,4 MB na TV.
#ifndef NOVIDADES21_AUDIO_IMA_H
#define NOVIDADES21_AUDIO_IMA_H

#include <SDL2/SDL.h>
#include <stdlib.h>
#include <string.h>

enum { N21_BLOCO = 1024, N21_AMOSTRAS = 1017, N21_LIMITE = 5 * 1024 * 1024 };

typedef struct {
  Uint8 *wav;
  const Uint8 *dados;
  int quadros, bloco;
  int vezes; // quadros de saída por quadro do arquivo: 2 em 24 kHz, 1 em 48 kHz
  Sint16 pcm[N21_AMOSTRAS + 1][2]; // última casa antecipa o bloco seguinte
} N21Faixa;

static Uint32 n21le16(const Uint8 *p) {
  return p[0] | (Uint32)p[1] << 8;
}

static Uint32 n21le32(const Uint8 *p) {
  return n21le16(p) | n21le16(p + 2) << 16;
}

// Aceita apenas o formato empacotado. Nunca indexa um bloco parcial nem
// interpreta os bytes de alinhamento do último bloco como duração real.
static int n21validar(N21Faixa *f, size_t n) {
  const Uint8 *p = f->wav, *dados = NULL;
  Uint32 blocos = 0, quadros = 0;
  int formato = 0, vezes = 0;
  if (n < 12 || n > N21_LIMITE || memcmp(p, "RIFF", 4) ||
      n21le32(p + 4) != n - 8 || memcmp(p + 8, "WAVE", 4)) return 0;

  for (size_t i = 12; i < n;) {
    if (n - i < 8) return 0;
    const Uint8 *tag = p + i, *v = tag + 8;
    Uint32 tam = n21le32(tag + 4);
    i += 8;
    if (tam > n - i || tam + (tam & 1) > n - i) return 0;
    if (!memcmp(tag, "fmt ", 4)) {
      if (formato || tam < 20 || n21le16(v) != 0x11 || n21le16(v + 2) != 2 ||
          (n21le32(v + 4) != 24000 && n21le32(v + 4) != 48000) || n21le16(v + 12) != N21_BLOCO ||
          n21le16(v + 14) != 4 || n21le16(v + 16) != 2 ||
          n21le16(v + 18) != N21_AMOSTRAS) return 0;
      formato = 1;
      vezes = n21le32(v + 4) == 24000 ? 2 : 1;
    } else if (!memcmp(tag, "fact", 4)) {
      if (quadros || tam < 4 || !(quadros = n21le32(v))) return 0;
    } else if (!memcmp(tag, "data", 4)) {
      if (dados || !tam || tam % N21_BLOCO) return 0;
      dados = v;
      blocos = tam / N21_BLOCO;
      for (Uint32 j = 0; j < tam; j += N21_BLOCO)
        if (v[j + 2] > 88 || v[j + 6] > 88) return 0;
    }
    i += tam + (tam & 1);
  }
  if (!formato || !blocos || quadros > blocos * N21_AMOSTRAS ||
      quadros <= (blocos - 1) * N21_AMOSTRAS) return 0;
  f->dados = dados;
  f->quadros = (int)quadros;
  f->bloco = -1;
  f->vezes = vezes;
  return 1;
}

// RWops também lê assets no Android. O webOS 2.0.4 só expõe os métodos
// via ponteiros. O fio de abertura libera wav em todas as saídas.
static int n21ler(N21Faixa *f, const char *caminho) {
  SDL_RWops *arq = SDL_RWFromFile(caminho, "rb");
  if (!arq) return 0;
  Sint64 n = arq->size(arq);
  int ok = n > 0 && n <= N21_LIMITE && (f->wav = malloc((size_t)n)) &&
           arq->read(arq, f->wav, 1, (size_t)n) == (size_t)n;
  arq->close(arq);
  return ok && n21validar(f, (size_t)n);
}

static void n21decodificar(N21Faixa *f, int bloco) {
  static const int passos[89] = {
    7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,
    50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,
    279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,
    1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,
    4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,
    13899,15289,16818,18500,20350,22385,24623,27086,29794,32767
  };
  static const int ajuste[8] = {-1,-1,-1,-1,2,4,6,8};
  const Uint8 *p = f->dados + bloco * N21_BLOCO;
  for (int c = 0; c < 2; ++c) {
    int valor = (Sint16)n21le16(p + 4*c), indice = p[4*c + 2];
    f->pcm[0][c] = (Sint16)valor;
    // Oito diferenças de quatro bits do canal L, depois oito do R.
    for (int i = 0; i < N21_AMOSTRAS - 1; ++i) {
      int par = p[8 + (i & ~7) + 4*c + (i & 7)/2];
      int d = (i & 1) ? par >> 4 : par & 15;
      int passo = passos[indice], delta = passo >> 3;
      if (d & 4) delta += passo;
      if (d & 2) delta += passo >> 1;
      if (d & 1) delta += passo >> 2;
      valor += (d & 8) ? -delta : delta;
      if (valor < -32768) valor = -32768;
      if (valor > 32767) valor = 32767;
      indice += ajuste[d & 7];
      if (indice < 0) indice = 0;
      if (indice > 88) indice = 88;
      f->pcm[i + 1][c] = (Sint16)valor;
    }
    f->pcm[N21_AMOSTRAS][c] = (bloco + 1) * N21_AMOSTRAS < f->quadros ?
      (Sint16)n21le16(p + N21_BLOCO + 4*c) : (Sint16)valor;
  }
  f->bloco = bloco;
}

#endif
