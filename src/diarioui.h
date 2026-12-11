// DIARIO VISUAL ("Revista do Mes") — interface publica (Bloco 09, Onda 1).
#ifndef NV_DIARIOUI_H
#define NV_DIARIOUI_H
#include <SDL2/SDL.h>
#include <stddef.h>

void diarioui_abrir(void);
void diarioui_fechar(void);
int  diarioui_aberto(void);
int  diarioui_cobre_ilha(void);
void diarioui_evento(const SDL_Event *e);
void diarioui_atualizar(float dt, Uint32 agora);
void diarioui_desenhar(Uint32 agora);
int  diarioui_quer_sair(void);
int  diarioui_pediu_relogio(void);
int  diarioui_pediu_titulo(char *id, size_t tam, char *tipo);
int  diarioui_pediu_retomar(char *id, size_t tam, int *t, int *e, int *seg, int *dur);
int  diarioui_pediu_sync(void);
int  diarioui_teste_sync_foco(void);
int  diarioui_teste_sync_disponivel(void);

#endif
