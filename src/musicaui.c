// Ecra de musica removido (Lume). Versao vazia: nunca abre.
#include "musicaui.h"
void musicaui_abrir(const MusAlbum *a, const char *imdb, const char *titulo, int ano, int temp) {
  (void)a; (void)imdb; (void)titulo; (void)ano; (void)temp;
}
void musicaui_fechar(void) {}
int musicaui_aberta(void) { return 0; }
void musicaui_evento(const SDL_Event *e) { (void)e; }
void musicaui_atualizar(Uint32 agora) { (void)agora; }
void musicaui_desenhar(Uint32 agora) { (void)agora; }
