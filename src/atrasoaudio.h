// #845: atraso local do Android. A escolha de idioma continua independente.
#ifndef NV_ATRASOAUDIO_H
#define NV_ATRASOAUDIO_H
#ifdef NV_ANDROID
#include <stdio.h>

static inline void atrasoArquivo(char nome[48], int perfil) {
  snprintf(nome, 48, "atraso-audio-p%d.txt", perfil);
}
#endif

#if defined(NV_ANDROID) && defined(NV_ANDROID_AUDIO_DELAY_EXPERIMENT) && NV_ANDROID_AUDIO_DELAY_EXPERIMENT
#define NV_ATRASO_MEM 1
#include <stdint.h>
#include "video.h"

// FNV-1a. Inclui o terminador para separar os campos.
static inline uint64_t atrasoHash(uint64_t h, const char *s) {
  do {
    h ^= (unsigned char)*s;
    h *= UINT64_C(1099511628211);
  } while (*s++);
  return h;
}

static inline uint64_t atrasoIdFaixa(const VideoFaixa *f) {
  if (!f || f->numero < 0) return 0;
  char numeros[32];
  snprintf(numeros, sizeof numeros, "%d:%d", f->numero, f->canais);
  uint64_t h = atrasoHash(UINT64_C(14695981039346656037), numeros);
  h = atrasoHash(h, f->idioma);
  h = atrasoHash(h, f->codec);
  return atrasoHash(h, f->nome);
}

uint64_t video_audio_atraso_faixa(void);
#endif
#endif
