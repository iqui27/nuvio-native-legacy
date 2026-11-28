#ifndef NV_AIOSTREAMSUI_H
#define NV_AIOSTREAMSUI_H
#include <SDL2/SDL.h>
#include "aiostreams.h"
void aioui_arte(const char *dir);
void aioui_abrir(int addon);
void aioui_inspecionar(const char *id, const char *tipo);
int aioui_aberto(void);
int aioui_opaco(void);
void aioui_evento(const SDL_Event *e);
void aioui_atualizar(float dt, Uint32 agora);
void aioui_desenhar(Uint32 agora);
void aioui_addons_desenhar(int foco);
int aioui_addons_mover(int foco, int dx, int dy);
int aioui_detectar(int addon);
// Multi-instance selection & safe redacted labels (for Fontes & Hub).
int aioui_instancias(int *indices, int max);
int aioui_instancia_ativa(void);
int aioui_selecionar_instancia(int addon);
int aioui_instancia_rotulo(int addon, char *dst, size_t n);
void aioui_inspecionar_em(int addon, const char *id, const char *tipo);
#ifdef NV_SHOT_HOOKS
void aioui_shot(int pagina, const AioSnapshot *s);
void aioui_shot_connect(int state);
#endif
#endif
