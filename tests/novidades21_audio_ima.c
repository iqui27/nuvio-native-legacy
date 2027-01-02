// Teste focado do decoder IMA/WAV das Novidades: dados sintéticos em memória,
// sem dispositivo de áudio, rede, conta ou janela SDL.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "novidades21_audio_ima.h"

enum { CAB = 70, BLOCOS = 30, FRAMES = 30000 };
static Uint8 wav[CAB + BLOCOS * N21_BLOCO];

static void gravar(Uint8 *p, unsigned v, int n) {
  for (int i = 0; i < n; ++i) p[i] = (Uint8)(v >> (8*i));
}

// Blocos constantes, canais com sinais opostos, último bloco parcial.
// O chunk opcional ímpar exercita o alinhamento RIFF.
static void criar(void) {
  memcpy(wav, "RIFF", 4); gravar(wav + 4, sizeof wav - 8, 4);
  memcpy(wav + 8, "WAVEfmt ", 8); gravar(wav + 16, 20, 4);
  gravar(wav + 20, 17, 2); gravar(wav + 22, 2, 2);
  gravar(wav + 24, 24000, 4); gravar(wav + 28, 24165, 4);
  gravar(wav + 32, N21_BLOCO, 2); gravar(wav + 34, 4, 2);
  gravar(wav + 36, 2, 2); gravar(wav + 38, N21_AMOSTRAS, 2);
  memcpy(wav + 40, "fact", 4); gravar(wav + 44, 4, 4); gravar(wav + 48, FRAMES, 4);
  memcpy(wav + 52, "JUNK", 4); gravar(wav + 56, 1, 4);
  memcpy(wav + 62, "data", 4); gravar(wav + 66, sizeof wav - CAB, 4);
  for (int i = CAB; i < (int)sizeof wav; i += N21_BLOCO) {
    gravar(wav + i, 12000, 2);
    gravar(wav + i + 4, -6000, 2);
  }
}

static void validarMemoria(void) {
  N21Faixa f = {.wav = wav};
  assert(n21validar(&f, sizeof wav) && f.quadros == FRAMES && f.vezes == 2);
  for (size_t n = 0; n < sizeof wav; ++n) assert(!n21validar(&f, n));
  assert(!n21validar(&f, N21_LIMITE + 1));
  const int invalidos[] = {
    0, 4, 8, 12, 16, 20, 22, 24, 32, 34, 36, 38, 40, 44, 51, 59, 62, 66,
    CAB + 2, CAB + (BLOCOS - 1) * N21_BLOCO + 6
  };
  for (size_t i = 0; i < sizeof invalidos / sizeof *invalidos; ++i) {
    int j = invalidos[i];
    wav[j] ^= 255;
    assert(!n21validar(&f, sizeof wav));
    wav[j] ^= 255;
  }

  // Duas diferenças por byte, quatro bytes de cada lado.
  Uint8 *p = wav + CAB;
  memset(p + 8, 0x77, 4); memset(p + 12, 0xff, 4);
  n21decodificar(&f, 0);
  assert(f.pcm[1][0] == 12011 && f.pcm[1][1] == -6011);
  assert(f.pcm[2][0] == 12041 && f.pcm[2][1] == -6041);
  assert(f.pcm[8][0] == 17431);
  assert(f.pcm[N21_AMOSTRAS][0] == 12000);
  memset(p + 8, 0, 8);

  // O mesmo arquivo a 48 kHz sai quadro a quadro, sem interpolar.
  gravar(wav + 24, 48000, 4);
  N21Faixa f48 = {.wav = wav};
  assert(f.vezes == 2 && n21validar(&f48, sizeof wav) && f48.vezes == 1);
  gravar(wav + 24, 44100, 4);
  assert(!n21validar(&f48, sizeof wav));
  gravar(wav + 24, 24000, 4);
}

static void validarArquivo(const char *dir) {
  char caminho[1024];
  snprintf(caminho, sizeof caminho, "%s/novidades-ima.wav", dir);
  FILE *arq = fopen(caminho, "wb");
  assert(arq && fwrite(wav, 1, sizeof wav, arq) == sizeof wav);
  assert(!fclose(arq));

  N21Faixa f = {0};
  assert(n21ler(&f, caminho));
  assert(f.quadros == FRAMES && f.vezes == 2 && f.bloco == -1);
  n21decodificar(&f, 1);
  assert(f.bloco == 1 && f.pcm[0][0] == 12000 && f.pcm[0][1] == -6000);
  free(f.wav);
  assert(!n21ler(&f, "caminho-inexistente"));
}

int main(int argc, char **argv) {
  assert(argc == 2);
  criar();
  validarMemoria();
  validarArquivo(argv[1]);
  puts("novidades21_audio_ima: RIFF, blocos IMA, truncamento, 24/48 kHz e RWops OK");
  return 0;
}
