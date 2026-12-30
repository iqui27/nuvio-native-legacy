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

// Coleção Studio. Os índices coincidem com catalog.js. NvLook permanece
// separado porque a mesma posição no kit anterior tem outro significado.
// A expansão acrescenta rostos 12–15, armações 11–15 e brincos 7–15.
// Os totais de óculos e brincos incluem o índice zero (sem acessório).
typedef struct {
  int id, skin, cut, tint, iris, frame, lens, jewel, side, gesture, speed, pose;
} NvLook3D;

enum {
  AVATAR_3D_ROSTOS = 16, AVATAR_3D_CORTES = 4, AVATAR_3D_TONS = 8,
  AVATAR_3D_IRIS = 6, AVATAR_3D_OCULOS = 16, AVATAR_3D_LENTES = 5,
  AVATAR_3D_BRINCOS = 16, AVATAR_3D_REACOES = 4,
  AVATAR_3D_REPOUSO = 0, AVATAR_3D_SORRISO = 1, AVATAR_3D_PISCADA = 2,
  AVATAR_3D_ACENO = 3, // repouso com as duas pálpebras da piscada
  AVATAR_3D_QUADROS = 4
};

NvLook3D avatar_kit_exemplo_3d(int id);           // 0 = Ana, ... 15 = Yuna
NvLook3D avatar_kit_padrao_3d(int indicePerfil); // perfil 1 = Ana
// Apenas sugere um ponto de partida a partir do clássico, sem salvar.
NvLook3D avatar_kit_adaptar_3d(int indicePerfil, NvLook anterior);
int avatar_kit_valido_3d(NvLook3D v);
int avatar_kit_sem_cabelo_3d(NvLook3D v);
int avatar_kit_tecido_3d(NvLook3D v);
unsigned avatar_kit_paleta_3d(int paleta, int indice); // pele, cabelo, tecido, olhos

// Quadro do atlas original, 512 × 512 RGBA32. O chamador libera a superfície.
// Mantém só a última folha de rosto e os dois acessórios em uso até
// avatar_kit_liberar_cache(). Usar no fio da interface.
SDL_Surface *avatar_kit_compor_3d(const char *dirArte, NvLook3D v, int expressao);

// Imagens pequenas pré-compostas e véus do Studio. Sem abrir folhas de rosto.
enum { AVATAR_3D_MINI_ROSTO, AVATAR_3D_MINI_OCULOS, AVATAR_3D_MINI_BRINCO, AVATAR_3D_VEU };
SDL_Surface *avatar_kit_miniatura_3d(int tipo, int indice);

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
