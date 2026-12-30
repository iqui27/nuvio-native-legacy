// LIVE TV SUBTITLES (owner, 03/10: "a legenda ta errada, ta pegando e uma de
// filmes"). The addon subtitle list in addons.c is GLOBAL: it holds whatever
// the last movie/episode asked for (detail open, player open). Opening a
// channel never asks for subtitles again (tocarCanal in app.c), so the
// Subtitles sheet of a live channel listed the previous movie's OpenSubtitles
// results. On a live channel only the stream's own tracks count.
void ajustes_modo_noite_definir(int nivel);
#include "../src/faixas.c"
#include <assert.h>
static Legenda filme[3];
static int nEmb;
static VideoFaixa emb[2];
static const char *canal = "";
int video_n_legenda(void) { return nEmb; }
const VideoFaixa *video_legenda(int i) { return i >= 0 && i < nEmb ? &emb[i] : NULL; }
int ajustes_audio_externo(void) { return 0; }
int audioext_tem_marca(void) { return 0; }
void ialegtrad_stats(IaLegTradStats *s) { *s = (IaLegTradStats){0}; }
int ialegtrad_disponibilidade(void) { assert(!canal[0]); return IALEGTRAD_DISPONIVEL; }
int audioext_tocando(void) { return 0; }
const char *audioext_url(void) { return ""; }
int audioext_carregando(void) { return 0; }
void ajustes_modo_noite_definir(int n) { (void)n; }
int video_legenda_atual(void) { return -1; }
void legendasui_id_addon(const Legenda *l, char out[24]) { (void)l; out[0] = 0; }
int mkvass_estado(void) { return 0; }
int video_n_audio(void) { return 1; }
int mkvass_varredura(void) { return 0; }
int addons_n_legendas(void) { return 3; }
const Legenda *addons_legenda(int i) { return i >= 0 && i < 3 ? &filme[i] : NULL; }
const char *player_id_canal(void) { return canal; }
const char *i18n(const char *s) { return s; }
static VideoLegendaEstilo estilo;
VideoLegendaEstilo *player_leg_estilo(void) { return &estilo; }
void player_leg_estilo_mudou(void) {}
void player_leg_estilo_tocou(int m) { (void)m; }
int assrender_ativo(void) { return 0; }
int assrender_texto_simples(void) { return 0; }
// The second-subtitle and option rows of the sheet (not exercised here).
int ajustes_leg2_op(int campo) { (void)campo; return 0; }
int ajustes_op_indice(int op) { (void)op; return 0; }
int ajustes_op_definir(int op, int v) { (void)op; (void)v; return 0; }
int ajustes_op_n(int op) { (void)op; return 1; }
int legenda2_traduzida(void) { return 0; }
Leg2Estado legenda2_estado(void) { return (Leg2Estado)0; }
int legenda2_offset_manual(void) { return 0; }
void legenda2_definir_offset_manual(int ms) { (void)ms; }
int main(void) {
  // #439: every 10% step is selectable up to 300%, no wrap (the slider clamps).
  estilo.tamanho = 250;
  for (int pct = 260; pct <= 300; pct += 10) {
    estPasso(0, 1, 0); assert(estilo.tamanho == pct);
  }
  estPasso(0, 1, 0); assert(estilo.tamanho == 300);
  // The delay slider shares the +-60 s bound: 0,1 s a tap, 0,5 s held.
  estPasso(7, 1, 0); assert(estilo.atrasoMs == 100);
  estPasso(7, 1, 1); assert(estilo.atrasoMs == 600);
  estGravar(7, 100000); assert(estilo.atrasoMs == LEGUI_ATRASO_MAX);
  estPasso(7, 1, 1); assert(estilo.atrasoMs == LEGUI_ATRASO_MAX);
  estGravar(7, -100000); assert(estilo.atrasoMs == -LEGUI_ATRASO_MAX);
  snprintf(filme[0].rotulo, sizeof filme[0].rotulo, "Portugues (OpenSubtitles)");
  // A movie: embedded + addon subtitles, as before.
  assert(nLegendas() == 3);
  nEmb = 1;
  assert(nLegendas() == 4 && nLinhas(1) == 5);
  // A live channel: the movie list left in memory must not show up.
  assert(trResumo());
  canal = "xtream:1:42";
  assert(!trResumo());  // nenhum pedido nem atalho de traducao em transmissao ao vivo
  nEmb = 0;
  assert(nLegendas() == 0 && nLinhas(1) == 1);   // only "Nenhuma"
  nEmb = 2;                                       // closed captions of the stream
  assert(nLegendas() == 2 && nLinhas(1) == 3);
  puts("live channel subtitles: only the stream's own tracks, no addon list ok");
  return 0;
}
