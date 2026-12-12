/* Regression test for P3A Block C (#35 engine delta in src/dts/dts_engine.c):
 * - TrueHD 5.1 -> Stereo AAC (g_surround_ac3=0) requests 2ch downmix on the
 *   TrueHD decoder and outputs 2ch AAC.
 * - TrueHD 5.1 -> AC3 5.1 (g_surround_ac3=1) outputs 6ch AC3 (no downmix needed).
 * - TrueHD 7.1 -> AC3 5.1 (g_surround_ac3=1) and Stereo AAC (g_surround_ac3=0)
 *   request 6ch / 2ch downmix on the TrueHD decoder in both configure_audio and
 *   ext_configure_conv.
 * - AC3 5.1 on DV path with Original mode preserves passthrough=1.
 * - External donor TrueHD 5.1 -> Stereo AAC (ext_configure_conv) requests 2ch
 *   downmix before opening the decoder and produces valid audio packets.
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NV_DTS_FFMPEG 1
#include "../src/dts/dts_engine.c"

static int read_downmix_channels(AVCodecContext *dec) {
  AVChannelLayout mix = {0};
  int ch = 0;
  if (dec && dec->priv_data &&
      av_opt_get_chlayout(dec->priv_data, "downmix", 0, &mix) == 0) {
    ch = mix.nb_channels;
    av_channel_layout_uninit(&mix);
  }
  return ch;
}

static void run_main_case(const char *url, int dv, int truehd, int ac3, const char *expect_codec,
                          int expect_ch, int expect_pass, int expect_downmix) {
  dts_engine_set_ac3(ac3);
  DtsEngine *e = dts_engine_create();
  assert(e != NULL);
  if (dv) dts_engine_dv(e, 1);
  if (truehd) dts_engine_audio_route(e, 1, 0, 0);
  if (dts_engine_open(e, url, "", -1, 0, 0.0) != 0) {
    fprintf(stderr, "open failed: %s\n", dts_engine_error(e));
    assert(0);
  }
  assert(e->passthrough == expect_pass);
  assert(strcmp(e->info.audio_codec, expect_codec) == 0);
  assert(e->info.channels == expect_ch);
  if (!expect_pass) {
    int dm = read_downmix_channels(e->dec);
    printf("[p3a-motor] main ac3=%d dv=%d -> out=%s %dch downmix=%dch\n",
           ac3, dv, e->info.audio_codec, e->info.channels, dm);
    assert(dm == expect_downmix);
  } else {
    printf("[p3a-motor] main ac3=%d dv=%d -> passthrough=%s %dch\n",
           ac3, dv, e->info.audio_codec, e->info.channels);
  }
  int got_audio = 0;
  DtsFrame pkt;
  for (int i = 0; i < 64 && !got_audio; i++) {
    int r = dts_engine_next(e, &pkt);
    assert(r >= 0);
    if (r == 0) break;
    if (pkt.kind == DTS_AUDIO && pkt.size > 0) got_audio = 1;
  }
  assert(got_audio == 1);
  dts_engine_destroy(e);
}

static void run_ext_case(const char *main_url, const char *donor_url, int ac3,
                         const char *expect_codec, int expect_ch, int expect_downmix) {
  dts_engine_set_ac3(ac3);
  DtsEngine *e = dts_engine_create();
  assert(e != NULL);
  dts_engine_audio_route(e, 1, 0, 0);
  dts_engine_external_audio(e, donor_url, "", "eng", 0);
  if (dts_engine_open(e, main_url, "", -1, 0, 0.0) != 0) {
    fprintf(stderr, "ext open failed: %s\n", dts_engine_error(e));
    assert(0);
  }
  assert(e->ext != NULL && e->ext_conv == 1);
  assert(strcmp(e->enc->codec->name, expect_codec) == 0);
  assert(e->enc->ch_layout.nb_channels == expect_ch);
  int dm = read_downmix_channels(e->dec);
  printf("[p3a-motor] ext ac3=%d -> out=%s %dch downmix=%dch\n",
         ac3, e->enc->codec->name, e->enc->ch_layout.nb_channels, dm);
  assert(dm == expect_downmix);
  int got_audio = 0;
  DtsFrame pkt;
  for (int i = 0; i < 64 && !got_audio; i++) {
    int r = dts_engine_next(e, &pkt);
    assert(r >= 0);
    if (r == 0) break;
    if (pkt.kind == DTS_AUDIO && pkt.size > 0) got_audio = 1;
  }
  assert(got_audio == 1);
  dts_engine_destroy(e);
}

/* Unit test for 7.1 TrueHD input (8 channels) -> 5.1 AC3 (downmix=6) and 2.0 AAC (downmix=2)
 * in both configure_audio() and ext_configure_conv(). */
static void run_truehd_71_unit(const char *thd51_url) {
  for (int ac3 = 0; ac3 <= 1; ac3++) {
    int expect_ch = ac3 ? 6 : 2;
    dts_engine_set_ac3(ac3);
    DtsEngine *e = dts_engine_create();
    assert(e != NULL);
    assert(dts_engine_open_demux(e, thd51_url, "") == 0);
    int as = -1;
    for (unsigned i = 0; i < e->fmt->nb_streams; i++)
      if (e->fmt->streams[i]->codecpar->codec_id == AV_CODEC_ID_TRUEHD) as = (int)i;
    assert(as >= 0);
    AVStream *st = e->fmt->streams[as];
    av_channel_layout_uninit(&st->codecpar->ch_layout);
    av_channel_layout_default(&st->codecpar->ch_layout, 8);
    e->info.audio_stream = as;
    e->dv = 1;
    e->truehd = 1;

    /* configure_audio on 7.1 TrueHD */
    assert(configure_audio(e, 0) == 0);
    assert(e->info.channels == expect_ch);
    assert(read_downmix_channels(e->dec) == expect_ch);
    printf("[p3a-motor] 7.1 main unit ac3=%d -> out=%s %dch downmix=%dch\n",
           ac3, e->info.audio_codec, e->info.channels, read_downmix_channels(e->dec));
    avcodec_free_context(&e->dec); avcodec_free_context(&e->enc);
    av_audio_fifo_free(e->fifo); e->fifo = NULL;
    av_packet_free(&e->in); av_packet_free(&e->out);
    av_frame_free(&e->decoded); av_frame_free(&e->encoded);

    /* ext_configure_conv on 7.1 TrueHD */
    assert(ext_configure_conv(e, st) == 0);
    assert(e->enc->ch_layout.nb_channels == expect_ch);
    assert(read_downmix_channels(e->dec) == expect_ch);
    printf("[p3a-motor] 7.1 ext  unit ac3=%d -> out=%s %dch downmix=%dch\n",
           ac3, e->enc->codec->name, e->enc->ch_layout.nb_channels, read_downmix_channels(e->dec));

    dts_engine_destroy(e);
  }
}

int main(int argc, char **argv) {
  assert(argc == 3);
  const char *thd51 = argv[1];
  const char *ac3_51 = argv[2];

  dts_engine_set_http_workers(1);
  run_main_case(thd51, 1, 1, 0, "aac", 2, 0, 2);
  run_main_case(thd51, 1, 1, 1, "ac3", 6, 0, 0);
  run_main_case(ac3_51, 1, 0, 1, "ac3", 6, 1, 0);
  run_ext_case(ac3_51, thd51, 0, "aac", 2, 2);
  run_ext_case(ac3_51, thd51, 1, "ac3", 6, 0);
  run_truehd_71_unit(thd51);

  puts("dts_p3a_motor PASSED");
  return 0;
}
