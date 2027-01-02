#include "video_apple_util.h"
#include "video_reconexao.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int eqd(double a, double b) { return fabs(a - b) < 1e-6; }

int main(void) {
  char name[32], value[64], url[128], small[10];
  NvAppleRect r;
  int useCrop = -1;
  VideoFaixa f;
  NvReconexao rec;

  assert(nv_apple_clamp_pct(-5) == 0);
  assert(nv_apple_clamp_pct(101) == 100);
  assert(nv_apple_clamp_pct(42) == 42);

  /* Native resume takes precedence over a percentage. A manual source change
     or reconnect may legitimately target the first two minutes. */
  assert(eqd(nv_apple_start_target(15.5, 50, 900, 120), 15.5));
  assert(eqd(nv_apple_start_target(240, 0, NAN, 120), 240));
  assert(eqd(nv_apple_start_target(901, 0, 900, 120), 0));
  assert(eqd(nv_apple_start_target(900, 0, 900, 120), 0));
  assert(eqd(nv_apple_start_target(0, 25, 900, 120), 225));
  assert(eqd(nv_apple_start_target(0, 20, 600, 120), 0));
  assert(eqd(nv_apple_start_target(0, 15, 600, 120), 0));
  assert(eqd(nv_apple_start_target(0, 100, 900, 120), 0));
  assert(eqd(nv_apple_start_target(0, 25, INFINITY, 120), 0));
  assert(eqd(nv_apple_start_target(NAN, NAN, 900, 120), 0));

  assert(nv_apple_header_line("Referer: https://example.test/watch\r",
                              name, sizeof name, value, sizeof value));
  assert(!strcmp(name, "Referer"));
  assert(!strcmp(value, "https://example.test/watch"));
  assert(nv_apple_header_line("  User-Agent \t: \tNuvio/2.1  \r\n",
                              name, sizeof name, value, sizeof value));
  assert(!strcmp(name, "User-Agent"));
  assert(!strcmp(value, "Nuvio/2.1"));
  assert(!nv_apple_header_line("missing separator", name, sizeof name, value, sizeof value));
  assert(!nv_apple_header_line("Empty:   \r", name, sizeof name, value, sizeof value));
  assert(!nv_apple_header_line("A: 0123456789", name, sizeof name, small, sizeof small));

  r = nv_apple_dest_rect(0, 0, 0, 0, 1920.0, 1080.0, 844.0, 390.0, 1);
  assert(eqd(r.x, 0.0) && eqd(r.y, 0.0) && eqd(r.w, 844.0) && eqd(r.h, 390.0));
  r = nv_apple_dest_rect(960, 540, 480, 270, 1920.0, 1080.0, 1000.0, 500.0, 1);
  assert(eqd(r.x, 500.0) && eqd(r.y, 250.0) && eqd(r.w, 250.0) && eqd(r.h, 125.0));
  r = nv_apple_dest_rect(960, 0, 480, 270, 1920.0, 1080.0, 1000.0, 500.0, 0);
  assert(eqd(r.x, 500.0) && eqd(r.y, 375.0) && eqd(r.w, 250.0) && eqd(r.h, 125.0));

  r = nv_apple_source_frame(0, 0, 0, 0, 1920, 1080, 400.0, 200.0, &useCrop);
  assert(useCrop == 0 && eqd(r.x, 0.0) && eqd(r.y, 0.0) && eqd(r.w, 400.0) && eqd(r.h, 200.0));
  r = nv_apple_source_frame(480, 135, 960, 810, 1920, 1080, 400.0, 200.0, &useCrop);
  assert(useCrop == 1 && eqd(r.x, -200.0) && eqd(r.y, -33.333333) && eqd(r.w, 800.0) && eqd(r.h, 266.666667));

  assert(nv_apple_bufferando_ms(0, 500) == 0u);
  assert(nv_apple_bufferando_ms(1000, 900) == 0u);
  assert(nv_apple_bufferando_ms(1000, 4250) == 3250u);

  nv_apple_normalizar_url_legenda("https://subs.test/file/123?tok=1", url, sizeof url);
  assert(!strcmp(url, "https://subs.test/file/123.srt?tok=1"));
  nv_apple_normalizar_url_legenda("https://subs.test/a.VTT?tok=1", url, sizeof url);
  assert(!strcmp(url, "https://subs.test/a.VTT?tok=1"));
  nv_apple_normalizar_url_legenda(NULL, url, sizeof url);
  assert(url[0] == 0);
  nv_apple_normalizar_url_legenda("https://x.test/sub", small, sizeof small);
  assert(!strcmp(small, "https://x"));

  memset(&f, 0, sizeof f);
  snprintf(f.codec, sizeof f.codec, "Audio/DTS-HD MA");
  assert(nv_apple_faixa_dts(&f) == 2);
  snprintf(f.codec, sizeof f.codec, "DCA");
  snprintf(f.rotulo, sizeof f.rotulo, "English");
  assert(nv_apple_faixa_dts(&f) == 1);
  snprintf(f.codec, sizeof f.codec, "dts:x");
  assert(nv_apple_faixa_dts(&f) == 3);
  snprintf(f.codec, sizeof f.codec, "aac");
  snprintf(f.rotulo, sizeof f.rotulo, "English 5.1");
  assert(nv_apple_faixa_dts(&f) == 0);

  nv_recon_zerar(&rec);
  assert(!nv_recon_erro(&rec, 0, 1000u, 50.0));
  assert(nv_recon_erro(&rec, 1, 1000u, 50.0));
  assert(rec.tentativa == 1 && nv_recon_ativa(&rec));
  assert(nv_recon_vencida(&rec, 4000u));
  nv_recon_progresso(&rec, 65.0);
  assert(rec.tentativa == 0 && !nv_recon_ativa(&rec));
  assert(nv_recon_erro(&rec, 1, 5000u, 70.0));
  assert(nv_recon_vencida(&rec, 8000u));
  assert(nv_recon_erro(&rec, 1, 9000u, 70.0));
  assert(nv_recon_vencida(&rec, 19000u));
  assert(nv_recon_erro(&rec, 1, 20000u, 70.0));
  assert(nv_recon_vencida(&rec, 45000u));
  assert(!nv_recon_erro(&rec, 1, 46000u, 70.0));
  assert(!nv_recon_ativa(&rec));

  /* Ready playback must hide reconnect state and suppress timeout expiration. */
  nv_recon_zerar(&rec);
  assert(nv_recon_erro(&rec, 1, 1000u, 50.0));
  assert(nv_apple_recon_visivel(&rec, 0) == 1);
  assert(nv_apple_recon_pode_expirar(0, 0, 0, 0) == 1);
  assert(nv_recon_vencida(&rec, 4000u));
  assert(nv_apple_recon_visivel(&rec, 0) == 1);
  assert(nv_apple_recon_visivel(&rec, 1) == 0);
  assert(nv_apple_recon_pode_expirar(1, 0, 0, 0) == 0);
  assert(nv_apple_recon_pode_expirar(1, 0, 1, 0) == 0);
  assert(nv_apple_recon_pode_expirar(1, 0, 1, 1) == 0);
  assert(nv_apple_recon_pode_expirar(1, 1, 1, 0) == 1);
  assert(nv_apple_recon_pode_expirar(1, 0, 0, 1) == 1);

  puts("video_apple_contract: ok");
  return 0;
}
