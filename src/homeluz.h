// LUZ AMBIENTE DA HOME DINAMICA (Fluxo 01, piloto B, 15/12/2026).
// Pacote: docs/fluxos/fluxo01/luz-ambiente/README.md (fora do repo).
// A paleta (base, sombra, luz, botao) sai da grade 16x16 que o tex_cache ja
// guarda de cada arte (tex_cores): nada de download, decode ou leitura da GPU.
// So a Dinamica na TV, sem M6: Moderna, Padrao, mobile e desktop nao usam.
#ifndef HOMELUZ_H
#define HOMELUZ_H
#include <SDL.h>
#include "gfx.h"

typedef struct { float base[3], sombra[3], luz[3], botao[3]; } HomeLuzCor;

// Chamar uma vez por quadro com a arte do destaque (NULL = sem arte, neutro).
// A troca de paleta anda em 180 ms (120 ms com animacoes reduzidas).
void homeluz_alvo(const char *arte, Uint32 agora);
// O mesmo, com a mistura (0..1, ja suavizada) dada por quem anima a arte.
void homeluz_alvo_em(const char *arte, Uint32 agora, float mistura);
// As cores visiveis agora, ja interpoladas.
const HomeLuzCor *homeluz_cor(void);
// 0xRRGGBBAA de uma das cores com o alfa em bytes (0..255).
unsigned homeluz_rgba(const float c[3], unsigned alfa);
// Os tres veus B sobre a arte em cover (`r` = o retangulo da arte, 1920x1080
// em repouso; anda com ela na rolagem): lateral, vertical e a luz radial.
// `pFileira` 0 = foco no destaque, 1 = foco na fileira; `cxFileira` = centro
// do card em foco em fracao da largura (so vale com pFileira > 0).
void homeluz_fundo(GfxRect r, float pFileira, float cxFileira, float alfa);
// Pede/confere os veus assados desta paleta; 1 = prontos (gfx_hero_luz pode usar).
int  homeluz_veus(void);
// Antes da arte de tela cheia do destaque: pede os veus na passada dela. Se
// gfx_veu_luz_juntou() der 1 depois, homeluz_fundo nao e preciso neste quadro.
void homeluz_juntar(float alfa);

#endif
