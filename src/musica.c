// Musica do titulo removida (Lume). Versao vazia: mesma interface, sem rede.
#include "musica.h"
#include <string.h>
int mus_listar(MusSalva *out, int max) { (void)out; (void)max; return 0; }
int mus_pagina(int atual, int faixas, int direcao) { (void)faixas; (void)direcao; return atual; }
int mus_previa_iniciar(MusPrevia *p, const MusAlbum *a, int faixa, int shuffle,
                       unsigned seed, unsigned agora, int ocupado) {
  (void)a; (void)faixa; (void)shuffle; (void)seed; (void)agora; (void)ocupado;
  if (p) memset(p, 0, sizeof *p);
  return MUS_PREV_ERRO;
}
int mus_previa_passo(MusPrevia *p, unsigned agora, double segundos, int pronta, int evento) {
  (void)p; (void)agora; (void)segundos; (void)pronta; (void)evento; return MUS_PREV_FIM;
}
void mus_previa_parar(MusPrevia *p) { if (p) memset(p, 0, sizeof *p); }
void mus_cores(const unsigned char *px, int w, int h, int pitch, unsigned char *out) {
  (void)px; (void)w; (void)h; (void)pitch; if (out) memset(out, 0, 9);
}
void mus_pedir(const char *imdb, const char *titulo, int ano, int temp) {
  (void)imdb; (void)titulo; (void)ano; (void)temp;
}
MusEstado mus_estado(const char *imdb, int temp, MusAlbum *out) {
  (void)imdb; (void)temp; if (out) memset(out, 0, sizeof *out); return MUS_VAZIO;
}
int mus_interpretar(const char *json, MusAlbum *out) { (void)json; if (out) memset(out, 0, sizeof *out); return 0; }
void mus_url_celular(char *dst, unsigned tam, const char *imdb, const char *titulo, int ano, int temp) {
  (void)imdb; (void)titulo; (void)ano; (void)temp; if (dst && tam) dst[0] = 0;
}
int mus_guardado(const char *imdb, int temp) { (void)imdb; (void)temp; return 0; }
int mus_alternar_guardado(const char *imdb, int temp, const char *album, const char *artista) {
  (void)imdb; (void)temp; (void)album; (void)artista; return 0;
}
void mus_esquecer(void) {}
