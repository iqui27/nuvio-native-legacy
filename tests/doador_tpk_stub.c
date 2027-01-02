#include <stddef.h>
__attribute__((weak)) int  ajustes_audio_externo_auto(void) { return 1; }
__attribute__((weak)) int  ajustes_audio_externo_seguir(void) { return 0; }
__attribute__((weak)) long memlog_livre_mb(void) { return -1; }
// tpk45.c's watchdog log reads the converter's queues (dts_remux.c / dts_engine.c).
#include <string.h>
#include "../src/dts/dts_engine.h"
__attribute__((weak)) int dts_remux_available(void) { return 0; }
__attribute__((weak)) size_t dts_remux_queued_bytes(void) { return 0; }
__attribute__((weak)) int dts_remux_queue_budget_mib(void) { return 0; }
__attribute__((weak)) void dts_engine_rings(DtsEngineRings *out, int reset_peak) { (void)reset_peak; if (out) memset(out, 0, sizeof *out); }
__attribute__((weak)) const char *ling_original(void) { return ""; }
__attribute__((weak)) int video_taxa_efetiva(void) { return 100; }
