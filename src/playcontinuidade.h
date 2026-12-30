#ifndef NV_PLAYCONTINUIDADE_H
#define NV_PLAYCONTINUIDADE_H

#include <string.h>

// Só evidência declarada pela fonte. A falta de um selo não prova SDR.
enum { PLAY_FAIXA_INCERTA, PLAY_FAIXA_SDR, PLAY_FAIXA_HDR, PLAY_FAIXA_DV };
enum { PLAY_TROCA_PERDA = -1, PLAY_TROCA_INCERTA, PLAY_TROCA_COMPATIVEL };
enum { PLAY_AUDIO_OUTRO = -1, PLAY_AUDIO_INCERTO, PLAY_AUDIO_PRESENTE };
typedef struct {
  int altura, faixa;
  const char *corte;  // nome canônico estático. NULL quando ainda não houve escolha.
  char idioma[16];   // cópia da preferência efetiva ou da faixa escolhida
  int audio;         // evidência para esse idioma na fonte
} PlayContinuidade;

// Uma tentativa intermediária sem metadados não deve apagar a qualidade
// conhecida. Uma escolha explícita ou outra lista começa do zero.
static inline PlayContinuidade playcontinuidade_reter(PlayContinuidade anterior,
                                                    PlayContinuidade nova) {
  if (anterior.altura > nova.altura) nova.altura = anterior.altura;
  if (anterior.faixa > nova.faixa) nova.faixa = anterior.faixa;
  if (anterior.corte) nova.corte = anterior.corte;
  if (anterior.audio == PLAY_AUDIO_PRESENTE && !strcmp(anterior.idioma, nova.idioma))
    nova.audio = PLAY_AUDIO_PRESENTE;
  return nova;
}

// As duas fontes são avaliadas contra o mesmo idioma. Sem confirmação na
// origem, outra língua não prova perda. Só a presença autoriza antecipar.
static inline int playcontinuidade_audio(PlayContinuidade a, PlayContinuidade b) {
  if (!a.idioma[0] || b.audio == PLAY_AUDIO_PRESENTE) return PLAY_TROCA_COMPATIVEL;
  if (a.audio == PLAY_AUDIO_PRESENTE && b.audio == PLAY_AUDIO_OUTRO) return PLAY_TROCA_PERDA;
  return PLAY_TROCA_INCERTA;
}

// Outra resolução ou faixa dinâmica da mesma obra: o corte e o idioma
// conhecidos permanecem.
static inline int playcontinuidade_mesma_versao(PlayContinuidade a, PlayContinuidade b) {
  return !(a.corte && b.corte && strcmp(a.corte, b.corte)) &&
         playcontinuidade_audio(a, b) != PLAY_TROCA_PERDA;
}

// Incerteza permite recuperação após erro, mas não justifica encurtar o
// prazo de uma abertura saudável. Preserva tanto DV quanto HDR e resolução.
static inline int playcontinuidade_comparar(PlayContinuidade a, PlayContinuidade b) {
  if (a.corte && b.corte && strcmp(a.corte, b.corte)) return PLAY_TROCA_PERDA;
  if ((b.altura > 0 && b.altura < a.altura) ||
      (b.faixa > PLAY_FAIXA_INCERTA && b.faixa < a.faixa))
    return PLAY_TROCA_PERDA;
  int audio = playcontinuidade_audio(a, b);
  if (audio == PLAY_TROCA_PERDA) return PLAY_TROCA_PERDA;
  if (!a.altura || !b.altura || a.faixa == PLAY_FAIXA_INCERTA ||
      b.faixa == PLAY_FAIXA_INCERTA) return PLAY_TROCA_INCERTA;
  return audio;
}

#endif
