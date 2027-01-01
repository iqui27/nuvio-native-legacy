// Run the production app failover path with Android signals and real policy.
#define NV_ANDROID 1
#define FONTEFALHA_TESTA_PROXIMA 1
#define main playback_tests_main
#include "fontefalha_playback.c"
#undef main
#include <stdlib.h>
// Este ensaio começa sem preparo. Qualquer acesso ao buffer seria uma regressão.
void player_precarregar_cancelar(unsigned token) { (void)token; abort(); }
int player_precarregar_estado(unsigned token) { (void)token; abort(); }
void player_precarregar_adotar(unsigned token) { (void)token; abort(); }
int video_n_audio(void) { return 0; }
int video_n_legenda(void) { return 0; }
static int redeLenta, temProxima = 1;
int video_rede_lenta(void) { return redeLenta; }
int video_quadro_visto(void) { return tocou; }
static int largadas;
void player_fonte_largada(void) { largadas++; }
int video_erro_decoder_codigo(void) { return 0; }
void stream_automatico_erro_decoder(int i, int c, int v) { (void)i; (void)c; (void)v; }
void video_estatisticas(VideoStats *s) { video_stats_vazio(s); }
void stream_contexto_guardado(const Stream *fonte) { assert(!fonte); }
int stream_proxima_mesma(int i) { (void)i; abort(); } // sem política: outra rota
int stream_falha_proxima_mesma(const FonteFalhaSessao *s, unsigned g) {
  assert(s == fonteFalha && g == lista); return temProxima;
}
int main(int argc, char **argv) {
  assert(argc == 2); fontefalha_dir(argv[1]);
  for (int flag = 1; flag <= 2; flag++) {
    resetar(); redeLenta = flag; temProxima = 1; posicao = 123.5; largadas = 0;
    tentarProximaFonteVOD();
    assert(worker && paradas == 1 && retomada == 123.5);
    assert(largadas == 1);   // a lenta nao volta pelo atalho
    assert(!legadas && !mortas && !irmas);
    concluirWorker(); processarFonteJob();
    assert(fonteEscolhida == 1 && fontefalha_tentativas(fonteFalha) == 2);
    resetar(); temProxima = 0; largadas = 0;
    tentarProximaFonteVOD();
    assert(!worker && !paradas && fonteVODAutomatica && !largadas);
  }
  limparFonteVOD(); puts("rebuffer policy: OK");
}
