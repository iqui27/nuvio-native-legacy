// A ARTE QUE CHEGA ACENDE, por endereco: a mesma entrada de revela_arte (revela.h)
// para telas em que o lugar nao tem indice fixo onde guardar o RevelaArte (folhas,
// pilhas de capas, dia da agenda). Quem ja estava no cache aparece pronto; quem foi
// visto esperando acende sobre o esqueleto, em vez de trocar num quadro so.
//
//   GLuint t = tex_obter_larg(url, w);
//   float r = arte_chega(url, t != 0, SDL_GetTicks());   // opacidade da arte
//
// Uma tabela por arquivo que inclui o cabecalho; cheia, sai o endereco menos usado.
// A mesma arte em dois lugares (o cartao e a ficha) tem tamanhos e esperas proprias:
// a linha de quem chama entra na chave, senao a que falta apagava a que ja estava la.
#ifndef NV_ARTECHEGA_H
#define NV_ARTECHEGA_H
#include <stdint.h>
#include "revela.h"

#define ARTE_CHEGA_N 64u

#define arte_chega(url, tem, agora) arte_chega_em(__LINE__, url, tem, agora)
static inline float arte_chega_em(int lugar, const char *url, int tem, Uint32 agora) {
  static struct { uint64_t k; Uint32 uso; RevelaArte r; } tab[ARTE_CHEGA_N];
  uint64_t k = 1469598103934665603ull ^ (uint64_t)lugar;
  unsigned i, velho = 0;
  if (!url || !url[0]) return tem ? 1.0f : 0.0f;
  for (const char *p = url; *p; p++) k = (k ^ (unsigned char)*p) * 1099511628211ull;
  for (i = 0; i < ARTE_CHEGA_N && tab[i].k != k; i++)
    if ((Sint32)(tab[i].uso - tab[velho].uso) < 0) velho = i;
  if (i == ARTE_CHEGA_N) {
    i = velho;
    tab[i].k = k;
    tab[i].r = (RevelaArte){ 0 };
  }
  tab[i].uso = agora;
  return revela_arte(&tab[i].r, tem, agora);
}
#endif
