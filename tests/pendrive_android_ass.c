// O30 Android: quem desenha a legenda embutida. Arquivo do aparelho nunca vai ao
// mkvass (ele colhe pela rede e recusa o endereco): fica com o Media3.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define NV_ANDROID
#include "video.h"
#include "rede.h"
#include "faixasmkv.h"
#define FX_TEXTO_OVERLAY 0
static const char *url;
const char *video_url_atual(void) { return url; }
static int ehPgs(const VideoFaixa *f) { return f && faixasmkv_imagem_overlay(f->codec); }
#include "vaiOverlay.inc"
int main(void) {
  VideoFaixa f; memset(&f, 0, sizeof f);
  snprintf(f.codec, sizeof f.codec, "S_TEXT/ASS"); f.stream_id = 6;
  url = "https://exemplo.invalid/filme.mkv"; assert(vaiOverlay(&f));
  url = "file:///storage/1234-ABCD/filme.mkv"; assert(!vaiOverlay(&f));
  url = "/storage/1234-ABCD/filme.mkv"; assert(!vaiOverlay(&f));
  snprintf(f.codec, sizeof f.codec, "S_HDMV/PGS"); assert(!vaiOverlay(&f));
  url = "https://exemplo.invalid/filme.mkv"; assert(vaiOverlay(&f));
  f.stream_id = -1; assert(!vaiOverlay(&f));
  puts("pendrive_android_ass: tudo ok");
  return 0;
}
