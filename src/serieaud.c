// Audiencia da serie removida (Lume). Versao vazia: mesma interface, sem rede.
#include "serieaud.h"
void serieaud_abrir(const char *imdb, int temporada, const int *epNum, const int *notaDecimos, int n) {
  (void)imdb; (void)temporada; (void)epNum; (void)notaDecimos; (void)n;
}
void serieaud_fechar(void) {}
int  serieaud_carregando(void) { return 0; }
int  serieaud_pronto(void) { return 0; }
int  serieaud_n(void) { return 0; }
int  serieaud_temporada(void) { return 0; }
int  serieaud_ep(int i) { (void)i; return 0; }
int  serieaud_nota(int i) { (void)i; return 0; }
int  serieaud_tem_stats(int i) { (void)i; return 0; }
long serieaud_watchers(int i) { (void)i; return 0; }
long serieaud_plays(int i) { (void)i; return 0; }
int  serieaud_comentarios(int i) { (void)i; return 0; }
int  serieaud_votos(int i) { (void)i; return 0; }
int  serieaud_retencao(int i) { (void)i; return 0; }
int  serieaud_rever(int i) { (void)i; return 0; }
int  serieaud_rever_serie(void) { return 0; }
int  serieaud_nota_media(void) { return 0; }
int  serieaud_melhor(void) { return -1; }
int  serieaud_pior(void) { return -1; }
void serieaud_selecionar(int i) { (void)i; }
int  serieaud_selecionado(void) { return 0; }
float serieaud_bloco_altura(void) { return 0.0f; }
float serieaud_bloco(float x, float y, const SaBloco *b, float a) { (void)x; (void)b; (void)a; return y; }
void  serieaud_bloco_reiniciar(void) {}
