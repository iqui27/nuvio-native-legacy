#include "ramoverlay.h"
#include "memlog.h"
#include "gfx.h"
#include "text.h"
#include "idioma.h"
#include "pausao.h"
#include "plrilha.h"
#define NV_ESCALA_TELA
#include "escala.h"
#include <stdio.h>

void ramoverlay_desenhar(uint32_t now, int enabled) {
  static int sampled;
  static uint32_t sampled_at;
  static MemlogInfo memory;
  static char line1[160], line2[160];
  if (!enabled) { sampled = 0; return; }
  if (!sampled || (uint32_t)(now - sampled_at) >= 1000u) {
    memlog_ler(&memory);
    sampled_at = now; sampled = 1;
    if (memory.rss_kib >= 0 && memory.peak_kib >= 0)
      snprintf(line1, sizeof line1, i18n("RAM do app (RSS): %.1f MiB | pico: %.1f MiB"),
               memory.rss_kib / 1024.0, memory.peak_kib / 1024.0);
    else snprintf(line1, sizeof line1, "%s", i18n("RAM do app (RSS): indisponível"));
    if (memory.available_kib >= 0 && memory.total_kib > 0)
      snprintf(line2, sizeof line2, i18n("Memória livre da TV: %.0f / %.0f MiB"),
               memory.available_kib / 1024.0, memory.total_kib / 1024.0);
    else snprintf(line2, sizeof line2, "%s", i18n("Memória livre da TV: indisponível"));
  }
  ESCALA_INI();
  TxtLinha l1 = txt_linha(TXT_G19M, line1, 240, 240, 240, 255);
  TxtLinha l2 = txt_linha(TXT_G19M, line2, 220, 220, 220, 255);
  float width = (l1.w > l2.w ? l1.w : l2.w) + 2.0f * (float)NV_SP_ITEMS;
  float height = l1.h + l2.h + 28.0f;
  float x = NV_ILHA_MARGEM_D;
  float y = NV_ILHA_Y + 72.0f;
  if (pausao_visivel()) {
    GfxRect ir;
    x = NV_TELA_W - NV_ILHA_MARGEM_D - width;
    if (plrilha_rect(&ir)) y = ir.y + ir.h + 14.0f;
    if (y + height > NV_TELA_H - 160.0f) y = NV_ILHA_Y + 72.0f;
  }
  gfx_cor((GfxRect){x, y, width, height}, (float)NV_R_COMPACT / height, 0.055f, 0.059f, 0.071f, 0.80f);
  txt_desenhar_alpha(l1, x + (float)NV_SP_ITEMS, y + 12.0f, 1.0f);
  txt_desenhar_alpha(l2, x + (float)NV_SP_ITEMS, y + (float)NV_SP_ITEMS + (float)l1.h, 1.0f);
  ESCALA_FIM();
}
