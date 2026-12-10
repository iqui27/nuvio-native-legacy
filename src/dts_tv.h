#ifndef NV_DTS_TV_H
#define NV_DTS_TV_H
#include <stdio.h>
#include <string.h>
/* Does this TV decode DTS itself? Decided from the starfish release major
 * (/etc/starfish-release, "release 11.2" -> 11), never from the TV's answer:
 * newer LGs play the DTS track SILENT instead of raising errorCode 200 (#285,
 * webOS 26), so waiting for the error never converts anything.
 * LG dropped DTS in 2020-2022, brought it back on some 2023/2024 models
 * (OLED, QNED85 and up) and dropped it again in 2025, and gives no reliable
 * way to detect it (a webOS 23 update has been reported to leave DTS silent).
 * So every 2020+ LG (release major >= 5, including marketing-numbered ones
 * such as 26) converts DTS before playing, even 2023/24 models that have DTS.
 * Only the C9 and older (release < 5), or an unknown release (<= 0), keep the
 * native path and the errorCode 200 fallback. */
#define NV_DTS_TV_PRIMEIRA_SEM_DTS 5
static inline int nv_dts_tv_decodifica(int release_major) {
  return release_major <= 0 || release_major < NV_DTS_TV_PRIMEIRA_SEM_DTS;
}
/* configd getConfigs reply: does tv.model.edidType mention DTS ("TrueHD+dts")? */
static inline int nv_dts_edid(const char *json) {
  const char *k = json ? strstr(json, "\"tv.model.edidType\"") : NULL;
  char v[32] = "";
  if (k) sscanf(k + 19, " : \"%31[^\"]", v);
  return strstr(v, "dts") || strstr(v, "DTS");
}
/* 0 = convert, 1 = native (EDID or Original), -1 = still waiting.
 * Elapsed is unsigned, so a 32-bit tick wrap stays inside the wait. */
static inline int nv_dts_native_agora(int edid_dts, int original,
                                      unsigned agora_ms, unsigned desde_ms,
                                      unsigned espera_ms) {
  if (original || edid_dts > 0) return 1;
  if (edid_dts == 0) return 0;
  return (agora_ms - desde_ms) >= espera_ms ? 0 : -1;
}
/* Dolby Vision x DTS nativo. Retorno: 1 = o DTS nativo vence e o caminho DV
 * nao deve converter/escolher DTS; 0 = o DTS pode alimentar o DV. Excecao:
 * EDID positivo + "Original" usa o passthrough integral dentro do DV, entao
 * manter o DV e melhor que cair para HDR10. */
static inline int nv_dts_dv_nativo_vence(int edid_dts, int original) {
  if (edid_dts > 0 && original) return 0;
  return edid_dts > 0 || original;
}
/* Mesma decisao com EDID pendente: -1 = ainda esperando; ao estourar a espera,
 * vale sem DTS. Diferente de nv_dts_native_agora, "Original" tambem espera aqui:
 * se a TV declarar DTS, o passthrough integral preserva DV e a faixa exata. */
static inline int nv_dts_dv_nativo_estado(int edid_dts, int original,
                                          unsigned agora_ms, unsigned desde_ms,
                                          unsigned espera_ms) {
  if (edid_dts < 0) {
    if ((agora_ms - desde_ms) < espera_ms) return -1;
    edid_dts = 0;
  }
  return nv_dts_dv_nativo_vence(edid_dts, original);
}
/* Convert now (before any native play) a DTS track on a TV with no DTS. */
static inline int nv_dts_converter_ja(int release_major, int faixa_dts,
                                      int conversao_disponivel, int ja_tentou) {
  return faixa_dts && conversao_disponivel && !ja_tentou &&
         !nv_dts_tv_decodifica(release_major);
}
/* Silent playback is certain: no DTS on this TV and no conversion to run. */
static inline int nv_dts_sem_som(int release_major, int faixa_dts,
                                 int conversao_disponivel) {
  return faixa_dts && !conversao_disponivel && !nv_dts_tv_decodifica(release_major);
}
#endif
