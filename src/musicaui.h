#ifndef NV_MUSICAUI_H
#define NV_MUSICAUI_H
#include "musica.h"
#include "gfx.h"
#include <SDL2/SDL.h>
void musicaui_abrir(const MusAlbum *a, const char *imdb, const char *titulo, int ano, int temp);
void musicaui_fechar(void);
void musicaui_origem(GfxRect origem);
GLuint musicaui_ambiente(const char *capa);
// On-screen rect of the modal island this frame (card rect -> centred modal).
GfxRect musicaui_painel(void);
int musicaui_visivel(void);
int musicaui_aberta(void);
// Call from update on entering Music; drawing only reads the cached capability.
void musicaui_preparar_previa(void);
int musicaui_previa_disponivel(void);
int musicaui_previa_faixa(const MusAlbum *a, const char *imdb, int temp, int faixa);
void musicaui_previa_sair(void);
int musicaui_previa_em_curso(const char *imdb, int temp, int faixa);
void musicaui_evento(const SDL_Event *e);
void musicaui_atualizar(Uint32 agora);
void musicaui_desenhar(Uint32 agora);
// Cinema B (CB-11 a CB-13): estilo do modal, previa da secao pelo album com
// pausa, QR direto e o campo de cor da capa desfocada (textura opaca).
void musicaui_estilo_cb(int sim);
int musicaui_previa_album(const MusAlbum *a, const char *imdb, int temp, int faixa);
int musicaui_previa_atual(void);
int musicaui_previa_pausada(void);
double musicaui_previa_pos(void);
void musicaui_previa_pausar(int sim);
void musicaui_mostrar_qr(void);
void musicaui_temporadas(const int *temporadas, int n);
GLuint musicaui_campo(int vaga, const char *capa, GfxRect campo, GfxRect brilho, float sigma, float alfa,
                      unsigned base, int veuModal);
#endif
