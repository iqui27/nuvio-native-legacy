// The LG donor (src/dts/doador_webos.c) at the end of the converted session:
// what the converter opened (both files) is answered while it plays, and
// nothing of it survives doaw_limpar (video.c pararSessao); the generation
// keeps counting, so the next opening is a new pair for video.c dlBombear.
#include "../src/dts/doador_tpk.h"
#include "../src/dts/doador_webos.h"
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

static AVStream *faixa(AVFormatContext *ic, enum AVMediaType tipo, enum AVCodecID id, const char *lingua, int canais) {
  AVStream *st = avformat_new_stream(ic, NULL);
  assert(st);
  st->codecpar->codec_type = tipo;
  st->codecpar->codec_id = id;
  st->time_base = (AVRational){ 1, 1000 };
  if (canais) av_channel_layout_default(&st->codecpar->ch_layout, canais);
  if (lingua) av_dict_set(&st->metadata, "language", lingua, 0);
  return st;
}
static void legenda(AVFormatContext *ic, const char *lingua, int pontos, int passoMs) {
  AVStream *st = faixa(ic, AVMEDIA_TYPE_SUBTITLE, AV_CODEC_ID_SUBRIP, lingua, 0);
  for (int i = 0; i < pontos; i++)
    assert(av_add_index_entry(st, i * 100, (int64_t)(i + 1) * passoMs, 0, 0, AVINDEX_KEYFRAME) >= 0);
}
static AVFormatContext *arquivo(double fps, int64_t duracaoUs, int64_t inicioUs) {
  AVFormatContext *ic = avformat_alloc_context();
  AVStream *v;
  assert(ic);
  v = faixa(ic, AVMEDIA_TYPE_VIDEO, AV_CODEC_ID_H264, NULL, 0);
  v->avg_frame_rate = av_d2q(fps, 100000);
  ic->duration = duracaoUs; ic->start_time = inicioUs;
  return ic;
}

int main(void) {
  AVFormatContext *m = arquivo(23.976, 2400000000LL, 0), *d = arquivo(23.976, 2405000000LL, 1000000);
  DoaRendicao r[8];
  DoaLegInfo li[DOA_LEG_MAX];
  double t[64];
  int corte = 0, vel = 0, ppm = 0, ms = 0;
  unsigned g0 = doaw_geracao(), g1;

  faixa(m, AVMEDIA_TYPE_AUDIO, AV_CODEC_ID_EAC3, "eng", 6);
  faixa(m, AVMEDIA_TYPE_AUDIO, AV_CODEC_ID_AAC, "por", 2);
  legenda(m, "eng", 40, 2000);
  legenda(d, "por", 30, 2000);

  // Nothing opened yet: no answer.
  assert(doa_faixas_arquivo(r, 8) == 0 && doa_legendas(0, li, DOA_LEG_MAX) == 0);
  assert(!doa_diferenca(&corte, &vel, &ppm) && !doaw_ms(1.0, 0, &ms));

  // The converter opened both: the file's tracks, the subtitle indexes, the lengths.
  doaw_fontes_abertas(m, d, 0);
  g1 = doaw_geracao();
  assert(g1 == g0 + 1);
  assert(doa_faixas_arquivo(r, 8) == 2 && !strcmp(r[0].lingua, "eng") && r[0].canais == 6 && !strcmp(r[1].lingua, "por"));
  assert(doaw_faixa_si("por", "aac", 2) == 2 && doaw_faixa_si("eng", "", 0) == 1);
  assert(doa_legendas(0, li, DOA_LEG_MAX) == 1 && li[0].n == 40 && doa_legendas(1, li, DOA_LEG_MAX) == 1);
  assert(doa_legenda_tempos(0, 0, t, 64) == 40 && t[0] > 1.9 && t[0] < 2.1);
  assert(doa_diferenca(&corte, &vel, &ppm) && corte == 5 && !vel);
  assert(doaw_ms(1.0, 3.0, &ms) && ms == 4000);   // file = donor + 3 s, the donor starts 1 s later

  // The session ends (stop, next episode, back to the original audio).
  doaw_limpar();
  assert(doa_faixas_arquivo(r, 8) == 0 && doaw_faixa_si("por", "aac", 2) == -1);
  assert(doa_legendas(0, li, DOA_LEG_MAX) == 0 && doa_legendas(1, li, DOA_LEG_MAX) == 0);
  assert(doa_legenda_tempos(0, 0, t, 64) == 0);
  assert(!doa_diferenca(&corte, &vel, &ppm));
  ms = 77; assert(!doaw_ms(1.0, 3.0, &ms) && ms == 77);
  assert(doaw_geracao() == g1);   // not back to an old number: dlBombear sees the next pair as new

  // The same pair opened again (a resume): a new generation, all answered again.
  doaw_fontes_abertas(m, d, 1);
  assert(doaw_geracao() == g1 + 1 && doa_faixas_arquivo(r, 8) == 2 && doa_legendas(1, li, DOA_LEG_MAX) == 1);
  doaw_limpar(); doaw_limpar();   // twice: harmless
  assert(doa_faixas_arquivo(r, 8) == 0);

  avformat_free_context(m); avformat_free_context(d);
  puts("PASS doador webos fim: answers while the converter plays, nothing after the session ends, the generation keeps counting");
  return 0;
}
