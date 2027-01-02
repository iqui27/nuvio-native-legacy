// Coto do que o player.c com NV_ANDROID usa e so existe no video_android.c ou
// atras de NV_ANDROID no faixas.c (o resto do src/ compila sem NV_ANDROID).
#include "video.h"

// Fonte largada: a prova (streams.c) e o destino do CDN (video_android.c).
void stream_prova_esquecer(void);
void stream_prova_esquecer(void) {}
void video_android_destino_esquecer(void);
void video_android_destino_esquecer(void) {}
void faixas_reiniciar_preparada(void) {}
int video_precarregar(const char *url, const char *cab, double seg, double pct, int buffer,
                      int cacheMb, unsigned token, const char *idiomaAudio, int kbps) {
  (void)kbps; (void)url; (void)cab; (void)seg; (void)pct; (void)buffer; (void)cacheMb; (void)token; (void)idiomaAudio;
  return 0;
}
int video_precarregar_proximo(const char *url, const char *cab, double seg, double pct, int buffer,
                              int cacheMb, unsigned token, const char *idiomaAudio, int kbps) {
  return video_precarregar(url, cab, seg, pct, buffer, cacheMb, token, idiomaAudio, kbps);
}
int video_precarregar_estado(unsigned token) { (void)token; return 0; }
void video_precarregar_cancelar(unsigned token) { (void)token; }
void video_precarregar_adotar(unsigned token) { (void)token; }
int video_erro_identificado(void) { return 0; }
__attribute__((weak)) int video_erro_decoder_codigo(void) { return 0; }
int video_mudo(void) { return 0; }
void extplayer_atualizar_apps(void) {}
int extplayer_n_apps(void) { return 0; }
int extplayer_forcar(const char *url, const char *titulo, const char *cabs,
                     void (*interno)(const char *url), void (*sair)(void)) {
  (void)url; (void)titulo; (void)cabs; (void)interno; (void)sair;
  return 0;
}
// player.c com NV_ANDROID liga a queima (NV_TB_QUEIMA) e o relogio carimbado da
// legenda; o tbqueima.c e o video.c desta montagem sao os de desktop.
__attribute__((weak)) int video_tpk_queimar_tardio_ok(void) { return 0; }
__attribute__((weak)) int video_relogio_amostra(double *pos, double *carimbo, double *incerteza, unsigned *seq) {
  (void)pos; (void)carimbo; (void)incerteza; (void)seq;
  return 0;
}
