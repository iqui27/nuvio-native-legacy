#include "dts_tv.h"
#include <stdio.h>
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)
int main(void) {
  /* C9 and older (webOS < 5) keep the native path; 2020+ always converts, since
     support (back on some 2023/24 models) can't be detected. Unknown keeps the old path. */
  CHECK(nv_dts_tv_decodifica(4)); CHECK(nv_dts_tv_decodifica(0)); CHECK(nv_dts_tv_decodifica(-1));
  CHECK(!nv_dts_converter_ja(4, 1, 1, 0)); CHECK(!nv_dts_converter_ja(0, 1, 1, 0));
  /* 2020+ LG (5, 6, 10, 11, webOS 26, marketing numbers): no DTS, convert now. */
  CHECK(!nv_dts_tv_decodifica(5)); CHECK(!nv_dts_tv_decodifica(6));
  CHECK(!nv_dts_tv_decodifica(10)); CHECK(!nv_dts_tv_decodifica(11));
  CHECK(!nv_dts_tv_decodifica(26)); CHECK(!nv_dts_tv_decodifica(99));
  CHECK(nv_dts_converter_ja(5, 1, 1, 0)); CHECK(nv_dts_converter_ja(26, 1, 1, 0));
  /* Not a DTS track, already tried, or no converter: do not start one. */
  CHECK(!nv_dts_converter_ja(26, 0, 1, 0));
  CHECK(!nv_dts_converter_ja(26, 1, 1, 1));
  CHECK(!nv_dts_converter_ja(26, 1, 0, 0));
  /* No DTS and no converter: say so instead of playing silent. */
  CHECK(nv_dts_sem_som(26, 1, 0)); CHECK(!nv_dts_sem_som(26, 1, 1));
  CHECK(!nv_dts_sem_som(26, 0, 0)); CHECK(!nv_dts_sem_som(4, 1, 0)); CHECK(!nv_dts_sem_som(0, 1, 0));
  CHECK(nv_dts_edid("{\"configs\":{\"tv.model.edidType\":\"TrueHD+dts\"},\"returnValue\":true}"));
  CHECK(nv_dts_edid("{\"tv.model.edidType\" : \"AC3+DTS\"}"));
  CHECK(!nv_dts_edid("{\"tv.model.edidType\":\"TrueHD\",\"x\":\"dts\"}"));
  CHECK(!nv_dts_edid("{\"errorText\":\"Not permitted to send to com.webos.service.config\"}"));
  CHECK(!nv_dts_edid(NULL));
  CHECK(nv_dts_native_agora(-1, 0, 40, 10, 50) == -1);
  CHECK(nv_dts_native_agora(-1, 0, 100, 10, 50) == 0);
  CHECK(nv_dts_native_agora(-1, 0, 60, 10, 50) == 0);
  CHECK(nv_dts_native_agora(-1, 0, 0, 0, 50) == -1);
  CHECK(nv_dts_native_agora(-1, 0, 49, 0, 50) == -1);
  CHECK(nv_dts_native_agora(-1, 0, 50, 0, 50) == 0);
  CHECK(nv_dts_native_agora(-1, 0, 10u, 0xfffffff0u, 50) == -1);
  CHECK(nv_dts_native_agora(-1, 0, 40u, 0xfffffff0u, 50) == 0);
  CHECK(nv_dts_native_agora(-1, 0, 0, 10, 50) == 0);
  CHECK(nv_dts_native_agora(-1, 0, 5, 5, 0) == 0);
  CHECK(nv_dts_native_agora(0, 0, 500, 10, 50) == 0);
  CHECK(nv_dts_native_agora(1, 0, 20, 10, 50) == 1);
  CHECK(nv_dts_native_agora(-1, 1, 20, 10, 50) == 1);
  CHECK(nv_dts_dv_nativo_vence(1, 0) == 1);
  CHECK(nv_dts_dv_nativo_vence(1, 1) == 0);   // Original + EDID: passthrough integral no DV
  CHECK(nv_dts_dv_nativo_vence(0, 1) == 1);
  CHECK(nv_dts_dv_nativo_vence(0, 0) == 0);
  CHECK(nv_dts_dv_nativo_estado(-1, 0, 40, 10, 50) == -1);
  CHECK(nv_dts_dv_nativo_estado(-1, 0, 60, 10, 50) == 0);
  CHECK(nv_dts_dv_nativo_estado(-1, 1, 40, 10, 50) == -1);
  CHECK(nv_dts_dv_nativo_estado(-1, 1, 60, 10, 50) == 1);
  CHECK(nv_dts_dv_nativo_estado(-1, 0, 10u, 0xfffffff0u, 50) == -1);
  CHECK(nv_dts_dv_nativo_estado(-1, 0, 40u, 0xfffffff0u, 50) == 0);
  if (!fails) puts("dts_tv ok");
  return fails != 0;
}
