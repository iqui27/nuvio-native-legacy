// Watchdog real do app: trilhas chegam aos 14 s, antes do primeiro quadro.
// Como stalker_scheduler.c, inclui app.c e descarta as telas no linker.
#define SDL_MAIN_HANDLED
#include "../src/app.c"
#include "stub_m3u.h"
#include "stub_outro_corte.h"

static int audios, legendas, prontoTeste, tocouTeste, dvTeste;
static int proximaBoa = 1, falhas, previsoes;
static unsigned revisao = 1, geracao = 1;
static Stream fonteTeste;
static double bufferTeste;
#define CHECK(c) do { if (!(c)) { printf("FALHOU %d: %s\n", __LINE__, #c); falhas++; } } while (0)

int player_carregando(void) { return 1; }
int video_fonte_tocou(void) { return tocouTeste; }
int video_dv_ativo(void) { return dvTeste; }
int video_pronto(void) { return prontoTeste; }
double video_buffer_fim(void) { return bufferTeste; }
int video_n_audio(void) { return audios; }
int video_n_legenda(void) { return legendas; }
int stream_atual(void) { return 0; }
int stream_n(void) { return 2; }
unsigned stream_lista_geracao(void) { return geracao; }
unsigned stream_lista_revisao(void) { return revisao; }
int addons_busca_parcial(void) { return 0; }
int stream_proxima_sem_perda(int i) { CHECK(i == 0); previsoes++; return proximaBoa; }
int stream_falha_proxima_sem_perda(const FonteFalhaSessao *s, unsigned g) {
  (void)s; (void)g; return 0;
}
int ajustes_fonte_repor(void) { return 1; }
const Stream *stream_item(int i) { return i == 0 ? &fonteTeste : NULL; }
uint64_t badges_bit(const char *id) {
  return !strcmp(id, "r-4k") ? 1 : !strcmp(id, "v-dv") ? 2 : 0;
}
#ifdef NV_ANDROID
int video_quadro_visto(void) { return 0; }
#endif

int main(void) {
  CHECK(!aberturaVencida(14000));
  CHECK(!aberturaVencida(15000));
  CHECK(!previsoes);
  CHECK(aberturaVencida(15004)); // fonte realmente muda: continua no curto
  // Mesmo índice e quantidade em outro título não reutilizam a decisão.
  proximaBoa = 0; geracao++;
  CHECK(!aberturaVencida(15004));
  proximaBoa = 1; geracao++;
  CHECK(aberturaVencida(15004)); // geracao mudou sem mudar a revisao
  fonteFalha = (FonteFalhaSessao *)&geracao;
  CHECK(!aberturaVencida(15004)); // a rota da política não confirmou a qualidade
  fonteFalha = NULL; geracao++;
  int extras = previsoes - 1;
  proximaBoa = 0;
  revisao++; // mesmo indice e numero de linhas, mas a lista mudou
  CHECK(!aberturaVencida(15005));
  CHECK(!aberturaVencida(29999));
  CHECK(!aberturaVencida(30000));
  CHECK(previsoes - extras == 2); // uma negativa por abertura e revisao
  proximaBoa = 1;
  revisao++;
  CHECK(aberturaVencida(15001));
  CHECK(previsoes - extras == 3);
  fonteFalhaManual = 0;
  CHECK(!aberturaVencida(15001));
  CHECK(aberturaVencida(30001));
  CHECK(previsoes - extras == 3);
  fonteFalhaManual = -1;
  for (int bit = 1; bit <= 2; bit++) {
    fonteTeste.badges = bit;
    CHECK(!aberturaVencida(15001));
    CHECK(!aberturaVencida(30001));
    CHECK(!aberturaVencida(60000));
    CHECK(aberturaVencida(60001));
  }
  fonteTeste.badges = 0;
  fonteTeste.usenet = 1;
  CHECK(!aberturaVencida(25000));
  CHECK(previsoes - extras == 3);
  CHECK(aberturaVencida(25001));
  fonteTeste.usenet = 0;

  audios = 4; legendas = 4; // trilhas publicadas aos 14 s, nenhum quadro/buffer
  CHECK(!aberturaVencida(14000));
#if defined(NV_ANDROID) || defined(NV_TPK)
  CHECK(!aberturaVencida(15004)); // primeira fonte medida na TCL
  audios = 1; legendas = 2;
  CHECK(!aberturaVencida(15013)); // segunda fonte medida
  CHECK(!aberturaVencida(30000));
  CHECK(aberturaVencida(30001)); // progresso nao vira espera infinita
  audios = 0;
  CHECK(!aberturaVencida(15004)); // legenda conhecida tambem prova resposta
  legendas = 0; audios = 1;
  CHECK(!aberturaVencida(15004)); // audio conhecido, sem legenda
#else
  CHECK(aberturaVencida(15004)); // LG/webOS conserva a regra anterior
#endif
  audios = legendas = 0; fonteVODTentativas++;
  CHECK(aberturaVencida(15004)); // nova fonte sem trilhas: volta ao curto
  prontoTeste = 1;
  CHECK(!aberturaVencida(15004));
  prontoTeste = 0; bufferTeste = 0.6;
  CHECK(!aberturaVencida(15004));
  bufferTeste = 0; fonteVODTentativas++;
  int antes = previsoes;
  CHECK(!aberturaVencida(15004) && previsoes == antes); // cota esgotada
  proximaBoa = 0; fonteVODTentativas--;
  revisao++;
  CHECK(!aberturaVencida(15004)); // nunca baixar qualidade por pressa
  CHECK(aberturaVencida(30001));
  tocouTeste = 1;
  CHECK(!aberturaVencida(40000));
  tocouTeste = 0; dvTeste = 1;
  CHECK(!aberturaVencida(40000)); // caminho video_dv_ativo preservado
  printf("inicio_trilhas: %s (%d falhas)\n", falhas ? "FALHOU" : "ok", falhas);
  return falhas ? 1 : 0;
}
