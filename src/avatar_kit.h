// Kit de avatares v1 (OPa2d): compositor C99 por camadas 512x512 RGBA,
// cache incremental para o Studio e encoder PNG portatil via zlib.
#ifndef NV_AVATAR_KIT_H
#define NV_AVATAR_KIT_H

#include <SDL2/SDL.h>

#define AVATAR_KIT_LADO       512
#define AVATAR_KIT_SKIN_N     9
#define AVATAR_KIT_CUT_N      5
#define AVATAR_KIT_HAIR_N     9
#define AVATAR_KIT_GEAR_N     4
#define AVATAR_KIT_ACCENT_N   9
#define AVATAR_KIT_FACE_N     3
#define AVATAR_KIT_EXEMPLOS_N 8

typedef struct {
  int skin, cut, hair, gear, accent, face;
} NvLook;

// Define e consulta o diretorio base de arte (ex.: deploy/app/art).
void        avatar_kit_dir(const char *dirArte);
const char *avatar_kit_dir_atual(void);

// 1 quando todos os seis indices estao dentro das faixas validas do kit v1.
int    avatar_kit_valido(NvLook v);

// As mesmas cores orientam as amostras do Studio e a composicao das novas
// variantes. Indices de 0 a 4 de cada paleta correspondem aos PNGs originais.
unsigned avatar_kit_cor_pele(int id);
unsigned avatar_kit_cor_cabelo(int id);
unsigned avatar_kit_cor_acento(int id);

// Devolve um dos 8 presets oficiais OPa2d (indice reduzido modulo 8).
NvLook avatar_kit_exemplo(int idx);

// Compõe as 9 camadas em uma nova superficie RGBA32 512x512 (pertence ao chamador).
// Se dirArte == NULL, usa avatar_kit_dir_atual(). Retorna NULL sem crash em erro
// ou quando as camadas nao existem no pacote (ex.: TPK .so-only).
SDL_Surface *avatar_kit_compor(const char *dirArte, NvLook v);

// Mesma composicao mantendo cache das ultimas camadas RGBA32 decodificadas,
// recarregando apenas as camadas cujo (parte, id) mudou (ideal para o Studio).
SDL_Surface *avatar_kit_compor_cache(const char *dirArte, NvLook v);

// Libera todas as superficies mantidas no cache incremental de camadas.
void avatar_kit_liberar_cache(void);

// Grava uma superficie como PNG 8-bit RGBA (RFC 2083) via zlib com flush/fsync.
// Retorna 0 em sucesso ou -1 em erro, sem deixar arquivo parcial/corrompido.
int avatar_kit_salvar_png(const SDL_Surface *s, const char *caminho);

#endif
